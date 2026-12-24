#!/usr/bin/env python3
"""Finds most compile errors of the Unreal C++ in Source/ on a machine without Unreal.

Every .cpp file is compiled with clang against stand-in headers: a small hand-written layer in unreal_core/include and
headers made on demand from Epic's API documentation. Then come the rules of Unreal's header tool and what Build.cs implies.
Downloaded pages and made headers stay in a cache folder outside of the repository. How it works: unreal_core/README.md.

Exit code: 0 no errors, 1 errors, 2 the check itself could not work."""
import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
CORE = os.path.join(HERE, "unreal_core")
sys.path.insert(0, CORE)
sys.dont_write_bytecode = True

import compiler                                 # noqa: E402
import header_tool                              # noqa: E402
import known                                    # noqa: E402
import sources                                  # noqa: E402
import stand_ins                                # noqa: E402
from header_tool import Problem                 # noqa: E402
from messages import Messages                   # noqa: E402
from pages import NoDocumentation, Pages, write_whole   # noqa: E402

ALWAYS = ["Core", "CoreUObject", "Engine"]
KEEP = 8                                        # sets of made headers that stay in the cache
EDITOR_WORDS = {"WITH_EDITOR", "WITH_EDITORONLY_DATA", "UE_EDITOR"}


class CannotWork(Exception):
    """The check cannot be done here."""


class Check:
    def __init__(self, source, cache, version="5.9", offline=False, search_all=False, say=None, pages=None):
        self.source = os.path.abspath(source)
        self.root = os.path.dirname(self.source)
        self.say = say or (lambda text: None)
        self.pages = pages or Pages(cache, version, offline, self.say)
        self.search_all = search_all
        self.problems = []
        self.clang = compiler.clang()
        if not self.clang:
            raise CannotWork("no clang++ on this machine")
        if not os.path.isdir(self.source):
            raise CannotWork("no folder %s" % self.source)
        self.modules, self.files = sources.read(self.source)
        self.by_path = {f.path: f for f in self.files}
        self.layer = stand_ins.Layer(os.path.join(CORE, "include"))
        self.index = stand_ins.Index(self.pages)
        if not self.index.slugs:
            raise CannotWork("the documentation lists no modules")
        self.own_names = set()
        for file in self.files:
            self.own_names.update(re.findall(
                r"\b(?:class|struct|enum(?:\s+class)?|namespace|using|union)\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?=[:{=])", file.plain))
            self.own_names.update(re.findall(r"\bDECLARE_\w*(?:DELEGATE|EVENT)\w*\s*\(\s*(\w+)", file.plain))
        self.missing = set()        # include paths that lead nowhere
        self.folder = ""            # of the made headers
        self.texts, self.labels = {}, {}
        self.closures = {}

    # ---- questions that the messages ask

    def is_ours(self, path):
        return path.startswith(self.root + os.sep) and not path.startswith((CORE + os.sep, self.folder + os.sep if self.folder else "\0"))

    def line_text(self, path, line):
        try:
            with open(path, encoding="utf-8-sig", errors="replace") as f:
                lines = f.read().split("\n")
        except OSError:
            return ""
        return lines[line - 1] if 0 < line <= len(lines) else ""

    def stand_of(self, name):
        if name in self.layer.names or name in self.own_names:
            return None
        return self.stand_ins.find(name)

    def where_is(self, name):
        """(include path, module) of a name that a file uses without knowing it."""
        if name in self.own_names:
            for file in self.files:
                if file.is_header and re.search(r"\b(?:class|struct|enum(?:\s+class)?)\s+(?:\w+_API\s+)?%s\s*(?:final\s*)?[:{]" % name, file.plain):
                    folder = next((d for d in file.module.public_folders if file.path.startswith(d + os.sep)), file.module.folder)
                    return os.path.relpath(file.path, folder).replace(os.sep, "/"), file.module.name
            return None
        if name in self.layer.names:
            path = self.layer.names[name]
            return None if path in self.layer.always else (path, self.layer.headers[path][0])
        for wide in (False, True):
            if wide:
                self.index.load(known.MODULES)
            stand = self.stand_ins.find(name)
            if stand and stand.include:
                return stand.include, stand.module
            for entry in self.index.entries(name, "function", "variable", "constant"):
                if entry["include"]:
                    return entry["include"], entry["module"]
        return None

    def complete_types(self, file):
        """The files of made headers that a file reaches through its includes."""
        if file.path not in self.closures:
            seen, ends = set(), [("ours", file.path)]
            while ends:
                kind, path = ends.pop()
                if (kind, path) in seen:
                    continue
                seen.add((kind, path))
                if kind == "ours":
                    f = self.by_path.get(path)
                    for _, asked, _ in f.includes if f else ():
                        where, found = self.resolve(f, asked)
                        ends.append(("ours", found) if where == "own" else ("made", "include/" + asked))
                else:
                    for asked in re.findall(r'#include(?:_next)? "([^"]+)"', self.texts.get(path, "")):
                        ends.append(("made", asked if asked.startswith("types/") else "include/" + asked))
            self.closures[file.path] = {path for kind, path in seen if kind == "made"}
        return self.closures[file.path]

    # ---- modules and includes

    def modules_of(self, module):
        """Our own modules that a module can include from: itself, those that it lists and their public ones."""
        found, ends = [], [module]
        while ends:
            m = ends.pop(0)
            if m and m not in found:
                found.append(m)
                ends += [self.modules[n] for n in (m.names if m is module else m.public_names) if n in self.modules]
        return found

    def include_folders(self, module):
        folders = list(module.private_folders) if module else []
        for m in self.modules_of(module):
            folders += m.public_folders
        return list(dict.fromkeys(folders))

    def resolve(self, file, path):
        """What an include leads to: ("own", file), ("made", ""), ("layer", ""), ("generated", "") or ("missing", "")."""
        if path.endswith(".generated.h"):
            return "generated", ""
        for folder in [os.path.dirname(file.path)] + self.include_folders(file.module):
            full = os.path.normpath(os.path.join(folder, path))
            if os.path.isfile(full):
                return "own", full
        if path in self.layer.headers:
            return "layer", ""
        if self.stand_ins.header(path):
            return "made", ""
        return "missing", ""

    def check_modules(self):
        listed = dict.fromkeys(ALWAYS)
        for module in self.modules.values():
            for name, line in module.names.items():
                if name in self.modules:
                    continue
                listed[name] = None
                if name not in self.index.slugs:
                    alike = [n for n in self.index.slugs if n.lower() == name.lower()]
                    self.problems.append(Problem(module.file, line, "there is no module %s; its name is %s" % (name, alike[0]))
                                         if alike else Problem(module.file, line, "the module %s has no page" % name, "unchecked"))
            for line, text in module.not_understood:
                self.problems.append(Problem(module.file, line, "the include path %s" % text, "unchecked"))
        self.index.load(listed)

    def check_includes(self):
        """Does each include exist, and is its module listed?"""
        for file in self.files:
            if file.module is None:
                self.problems.append(Problem(file.path, 1, "this file belongs to no module: no Build.cs file above it"))
                continue
            first = file.includes[0][1].split("/")[-1] if file.includes else ""
            own = os.path.basename(file.path).rsplit(".", 1)[0] + ".h"
            if not file.is_header and first != own and any(os.path.basename(f.path) == own and f.module is file.module for f in self.files):
                self.problems.append(Problem(file.path, file.includes[0][0] if file.includes else 1,
                                             "Unreal's build tool wants %s as the first include here" % own))
            for line, path, quoted in file.includes:
                kind, found = self.resolve(file, path)
                if kind == "missing" and quoted or kind == "missing" and "/" in path and path.endswith(".h"):
                    self._missing(file, line, path)
                elif kind in ("made", "layer"):
                    modules = self.modules_with(path)
                    if modules and not modules & (set(file.module.names) | {file.module.name}):
                        self.problems.append(Problem(file.path, line, 'the header "%s" belongs to the module %s, which %s.Build.cs does not list' % (
                            path, " or ".join(sorted(modules)), file.module.name)))
                elif kind == "own" and found in self.by_path and not path.startswith("."):
                    other = self.by_path[found].module
                    if other is not file.module and other and other.name not in file.module.names:
                        self.problems.append(Problem(file.path, line, 'the header "%s" belongs to the module %s, which %s.Build.cs does not list' % (
                            path, other.name, file.module.name)))

    def modules_with(self, path):
        found = {s.module for s in self.stand_ins.paths.get(path, ()) if s.module}
        if not found:
            found = {e["module"] for entries in self.index.names.values() for e in entries if e.get("include") == path}
        if path in self.layer.headers:
            found.add(self.layer.headers[path][0])
        return found

    def _missing(self, file, line, path):
        for m in self.modules.values():     # a header of a module of ours that is not listed
            for folder in m.public_folders:
                if os.path.isfile(os.path.join(folder, path)):
                    self.problems.append(Problem(file.path, line, 'the header "%s" belongs to the module %s, which %s.Build.cs does not list' % (
                        path, m.name, file.module.name)))
                    self.found_in[path] = os.path.join(folder, path)
                    return
        name = path.split("/")[-1]
        alike = sorted({p for p in list(self.stand_ins.paths) + list(self.layer.headers) if p.split("/")[-1].lower() == name.lower()}
                       | {os.path.relpath(f.path, f.module.folder).replace(os.sep, "/") for f in self.files
                          if f.module and f.is_header and os.path.basename(f.path).lower() == name.lower()})
        self.problems.append(Problem(file.path, line, 'no page of the documentation names the include path "%s", and it is no file of ours%s' % (
            path, "; it may be " + " or ".join('"%s"' % p for p in alike[:3]) if alike else "")))
        self.missing.add(path)

    # ---- stand-in headers

    def make_stand_ins(self):
        """Makes the headers that our files need, and tests them alone; what does not compile gets weaker."""
        base = os.path.join(self.pages.folder, "made")
        first = self._build(set())
        key = self._digest(first)
        record = os.path.join(base, key + ".json")
        try:
            with open(record, encoding="utf-8") as f:
                weak = set(json.load(f))
            if weak:
                self._build(weak)
            self.folder = os.path.join(base, self._digest((self.texts, self.labels)))
            if os.path.isdir(self.folder):
                os.utime(self.folder)
                return
        except (OSError, ValueError):
            weak = set()
        for _ in range(12):
            part = tempfile.mkdtemp(prefix="part", dir=self._made(base))
            stand_ins.write_out(self.texts, part)
            wrong = compiler.Headers(self.clang, part, self.layer).test(self.texts, self.labels)
            fresh = {label for label in wrong if label} - weak
            if not fresh:
                if wrong:
                    shutil.rmtree(part, ignore_errors=True)
                    raise CannotWork("stand-in headers do not compile: " + "; ".join(wrong.values())[:3000])
                self.folder = os.path.join(base, self._digest((self.texts, self.labels)))
                shutil.rmtree(self.folder, ignore_errors=True)
                os.replace(part, self.folder)
                write_whole(record, json.dumps(sorted(weak)).encode())
                self._prune(base)
                return
            shutil.rmtree(part, ignore_errors=True)
            weak |= fresh
            for label in sorted(fresh):
                self.say("not usable as documented: %s: %s" % (label, wrong[label][:300]))
            self._build(weak)
        raise CannotWork("the stand-in headers do not settle")

    def _made(self, base):
        os.makedirs(base, exist_ok=True)
        return base

    def _prune(self, base):
        folders = sorted((os.path.join(base, n) for n in os.listdir(base) if os.path.isdir(os.path.join(base, n))), key=os.path.getmtime)
        for folder in folders[:-KEEP]:
            shutil.rmtree(folder, ignore_errors=True)

    def _digest(self, built):
        return hashlib.sha1(repr((stand_ins.GENERATOR, self.layer.digest, sorted(built[0].items()))).encode()).hexdigest()[:20]

    def _build(self, weak):
        s = stand_ins.StandIns(self.pages, self.layer, self.index, self.say)
        s.weak = weak
        s.paths = self.stand_ins.paths
        s.stands = self.stand_ins.stands
        for stand in s.stands.values():
            if stand:
                stand.made, stand.nested = False, set()
        for file in self.files:
            s.words |= file.words
            s.overridden |= {name for name, _, _, _ in overrides(file)}
            s.pointed |= set(re.findall(r"&\s*(?:\w+\s*::\s*)+(\w+)", file.plain))
            for left, right in re.findall(r"\b(\w+)\s*::\s*(\w+)", file.plain):
                s.pairs.setdefault(left, set()).add(right)
            for _, path, _ in file.includes:
                if self.resolve(file, path)[0] in ("made", "layer"):
                    s.requests.append(path)
        s.words -= self.own_names
        self.stand_ins = s
        self.texts, self.labels = s.build()
        self.closures = {}
        return self.texts, self.labels

    # ---- the header tool

    def kind_of(self, name):
        """What the engine has under a name, in the words of HeaderTool."""
        hand = {"UObject", "UClass", "UField", "UStruct", "UEnum", "UScriptStruct", "UFunction", "UInterface"}
        if name in hand:
            return "class"
        if not re.match(r"[UAFEIT][A-Z0-9]", name):
            return None
        stand = self.stand_ins.find(name)
        if stand is None:
            return "plain struct" if name in self.layer.names else None
        if stand.kind in ("enum", "delegate"):
            return "plain enum" if stand.kind == "enum" else "delegate"
        if stand.kind == "typedef":
            return "plain struct"
        syntax = stand.page["syntax"]
        if name[0] == "I" and not re.search(r"\bUCLASS\b", syntax):
            return "interface"
        chain = [b for line in stand.page["chain"] for b, _ in line]
        if name[0] in "UA" and (re.search(r"\bUCLASS\b", syntax) or "UObject" in chain):
            return "class"
        return "struct" if re.search(r"\bUSTRUCT\b", syntax) else "plain struct"

    # ---- compiling

    def compile(self):
        """Compiles our files; [Problem]."""
        messages, problems = Messages(self), []
        with tempfile.TemporaryDirectory(prefix="unreal_check") as scratch:
            for file in self.files:
                types = self.tool.by_file[file.path]
                if file.is_header:
                    name = os.path.basename(file.path).rsplit(".", 1)[0] + ".generated.h"
                    write_whole(os.path.join(scratch, name), header_tool.generated(file, types).encode())
                for _, path, _ in file.includes:
                    if path.endswith(".generated.h") and not os.path.exists(os.path.join(scratch, path)):
                        write_whole(os.path.join(scratch, path), header_tool.generated(file, types).encode())
            for path in self.missing:
                write_whole(os.path.join(scratch, path), b"#pragma once\n")
            for path, real in self.found_in.items():
                write_whole(os.path.join(scratch, path), ('#include "%s"\n' % real).encode())
            search = compiler.Headers(self.clang, self.folder, self.layer).search
            firsts = {self.resolve(f, f.includes[0][1])[1] for f in self.files if not f.is_header and f.includes}
            jobs = []
            for file in self.files:
                if file.module is None or file.is_header and file.path in firsts or not file.path.endswith((".cpp", ".h", ".cc", ".hpp")):
                    continue
                command = [self.clang] + compiler.FLAGS + ["-D%s_API=" % m.upper() for m in self.modules]
                for folder in self.include_folders(file.module):
                    command += ["-I", folder]
                command += ["-I", scratch] + search
                jobs.append((file, command + [file.path]))
                if self.is_runtime(file.module):
                    jobs.append((file, command + ["-DWITH_EDITOR=0", file.path]))
            results = compiler.many([lambda command=command: compiler.run(command, scratch) for _, command in jobs])
            for (file, command), (findings, rest) in zip(jobs, results):
                if rest:
                    problems.append(Problem(file.path, 1, rest, "tool"))
                errors = [f for f in findings if f.kind != "note"]
                for finding in errors:
                    problem = messages.problem(finding, file)
                    if problem:
                        problem.path = problem.path.replace(scratch + os.sep, "")
                        if "-DWITH_EDITOR=0" in command:
                            problem.without_editor = True
                        problems.append(problem)
        return problems

    def is_runtime(self, module):
        """Is the module part of the packaged game? Its files must compile without the editor too."""
        if module.name not in self.runtime:
            files = [f for f in self.files if f.module is module]
            kind = "Runtime"
            for name in sorted(os.listdir(self.root)):
                if name.endswith(".uproject"):
                    with open(os.path.join(self.root, name), encoding="utf-8-sig") as f:
                        for entry in json.load(f).get("Modules", []):
                            if entry.get("Name") == module.name:
                                kind = entry.get("Type", kind)
            editor = EDITOR_WORDS | known.EDITOR_ONLY
            self.runtime[module.name] = kind.startswith("Runtime") and any(f.words & editor for f in files)
        return self.runtime[module.name]

    # ---- all of it

    def run(self):
        self.found_in, self.runtime = {}, {}
        self.stand_ins = stand_ins.StandIns(self.pages, self.layer, self.index, self.say)
        self.check_modules()
        unknown = [path for f in self.files if f.module for _, path, quoted in f.includes if quoted and self.resolve(f, path)[0] == "missing"]
        if unknown:
            self.say("looking for %s in more modules" % ", ".join(sorted(set(unknown))))
            self.index.load(self.index.slugs if self.search_all else known.MODULES)
        self.check_includes()
        self.make_stand_ins()
        self.tool = header_tool.HeaderTool(self.files, self.kind_of)
        self.problems += self.tool.check()
        self.problems += self.compile()
        self._assumed()
        return self.result()

    def _assumed(self):
        """What the documentation leaves open about the functions that our classes override."""
        for file in self.files:
            for name, params, const, line in overrides(file):
                for label, why in self.stand_ins.unchecked.items():
                    if label.startswith("virtual ") and label.endswith("::" + name):
                        self.problems.append(Problem(file.path, line, why, "unchecked"))

    def result(self):
        """The problems without repetitions, in order; errors that the compiler explains better are told once."""
        unique = {}
        for p in self.problems:
            unique.setdefault(p.key() + (p.kind,), p)
        problems = sorted(unique.values(), key=lambda p: (p.path, p.line, p.text))
        told = {(p.path, p.line): p.text for p in problems if p.kind == "error" and re.search(r"unknown type name|undeclared identifier", p.text)}
        return [p for p in problems if not (p.kind == "error" and "the header tool does not know the type" in p.text and (p.path, p.line + 1) in told)]


def overrides(file):
    """[(name, parameters, const, line)] of the functions in a file that say override."""
    pattern = re.compile(r"(~?\w+)\s*\(((?:[^(){};]|\([^()]*\))*)\)\s*(const\b)?[^;{}()]*\boverride\b")
    return [(m.group(1), m.group(2), bool(m.group(3)), sources.line_of(file.plain, m.start(1))) for m in pattern.finditer(file.plain)]


def report(check, problems, verbose, out):
    """Writes the lines and gives the exit code."""
    def place(p):
        path = os.path.relpath(p.path, check.root) if os.path.isabs(p.path) else p.path
        return "%s:%d" % (path.replace(os.sep, "/"), p.line)

    errors = [p for p in problems if p.kind == "error"]
    broken = [p for p in problems if p.kind == "tool"]
    for p in errors:
        out("%s: error: %s" % (place(p), p.text))
    for p in broken:
        out("%s: the check itself failed here: %s" % (place(p), p.text))
    defaults = {}
    for p in problems:
        if p.kind == "default":
            defaults.setdefault(p.text, []).append(p)
        elif p.kind == "note":
            out("%s: note: %s" % (place(p), p.text))
    for text, places in sorted(defaults.items(), key=lambda item: (item[1][0].path, item[1][0].line)):
        out("%s: note: relies on a default argument: %s" % (place(places[0]), text))
    unchecked = {}
    for p in problems:
        if p.kind == "unchecked":
            unchecked.setdefault(p.text, p)
    if verbose:
        for text, p in sorted(unchecked.items()):
            why = check.stand_ins.unchecked.get(text, "")
            out("%s: not checked: %s%s" % (place(p), text, " (%s)" % why if why else ""))
    types = sum(1 for s in check.stand_ins.stands.values() if s and s.made)
    out("%d files, %d errors, %d notes; %d types from the documentation, %d names not checked%s" % (
        len(check.files), len(errors), len(defaults) + sum(p.kind == "note" for p in problems), types, len(unchecked),
        "" if verbose or not unchecked else " (--verbose lists them)"))
    return 1 if errors else 2 if broken else 0


def main(arguments=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--source", default=os.path.join(os.path.dirname(os.path.dirname(HERE)), "Source"), help="the folder with the modules")
    parser.add_argument("--cache", default=os.path.join(os.path.expanduser("~"), ".cache", "borderline-unreal"), help="where pages and made headers stay")
    parser.add_argument("--unreal", default="5.9", help="the version of the documentation")
    parser.add_argument("--offline", action="store_true", help="use only pages that are in the cache")
    parser.add_argument("--search-all", action="store_true", help="look for unknown headers in every documented module (slow the first time)")
    parser.add_argument("--verbose", action="store_true", help="tell what could not be checked, and what the check is doing")
    options = parser.parse_args(arguments)
    start = time.time()

    def say(text):
        if options.verbose:
            print("  " + text, file=sys.stderr, flush=True)
    try:
        check = Check(options.source, options.cache, options.unreal, options.offline, options.search_all, say)
        problems = check.run()
    except (NoDocumentation, CannotWork) as why:
        print("unreal_check cannot work: %s" % why, file=sys.stderr)
        return 2
    code = report(check, problems, options.verbose, print)
    say("%.1f seconds, %d pages fetched" % (time.time() - start, check.pages.fetched))
    return code


if __name__ == "__main__":
    sys.exit(main())
