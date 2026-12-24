"""Runs clang over a file against the stand-in headers and reads what it says."""
import collections
import concurrent.futures
import os
import re
import shutil
import subprocess

AT_ONCE = 3
FLAGS = ["-x", "c++", "-std=c++20", "-fsyntax-only", "-fshort-wchar", "-ferror-limit=0", "-fno-caret-diagnostics",
         "-fdiagnostics-absolute-paths", "-ftemplate-backtrace-limit=0", "-fno-spell-checking",
         "-Wall", "-Wshadow-field", "-Woverloaded-virtual", "-Wno-pragma-once-outside-header", "-Wno-unused",
         "-Wno-undefined-inline", "-Wno-undefined-internal", "-Wno-undefined-var-template", "-Wno-unknown-pragmas", "-Wno-mismatched-tags",
         "-Wno-inconsistent-missing-override", "-Wno-invalid-offsetof", "-Wno-unused-value", "-Wno-nonportable-include-path"]
LINE = re.compile(r"^(.+?):(\d+):(\d+): (fatal error|error|warning|note): (.*)$")


class Finding:
    """One thing clang says, with the notes that belong to it."""

    def __init__(self, path, line, column, kind, text):
        self.path, self.line, self.column, self.kind, self.text = path, line, column, kind, text
        self.flag = ""
        self.notes = []
        flag = re.search(r" \[(-W[^\]]+)\]$", text)
        if flag:
            self.flag = flag.group(1)
            self.text = text[:flag.start()]


def clang():
    """The newest clang++ on this machine, None without one."""
    for name in ["clang++"] + ["clang++-%d" % n for n in range(25, 15, -1)]:
        if shutil.which(name):
            return name
    return None


def run(command, folder, text=None):
    """[Finding] of one run of clang, and what it wrote besides."""
    done = subprocess.run(command, cwd=folder, input=text, capture_output=True, text=True, errors="replace")
    findings, rest = [], []
    for line in done.stderr.split("\n"):
        m = LINE.match(line)
        if m:
            finding = Finding(os.path.normpath(os.path.join(folder, m.group(1))), int(m.group(2)), int(m.group(3)),
                              m.group(4).replace("fatal ", ""), m.group(5))
            if finding.kind == "note" and findings:
                findings[-1].notes.append(finding)
            else:
                findings.append(finding)
        elif line.strip() and not re.match(r"In file included from|\s+from |\d+ (?:error|warning)", line):
            rest.append(line)
    if done.returncode and not any(f.kind == "error" for f in findings):
        rest.append("clang ended with code %d" % done.returncode)
    return findings, "\n".join(rest) if done.returncode and not any(f.kind == "error" for f in findings) else ""


def many(jobs):
    """Runs functions, a few at a time, and gives their results in order."""
    with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
        return list(pool.map(lambda job: job(), jobs))


class Headers:
    """The include folders of the stand-ins in one place, and a test of the headers alone."""

    def __init__(self, compiler, folder, layer):
        self.compiler = compiler
        self.folder = folder            # with include/, types/ and more/
        self.layer = layer
        self.search = ["-I", os.path.join(folder, "include"), "-I", folder]
        for module in sorted({module for module, _ in layer.headers.values()}):
            self.search += ["-I", os.path.join(layer.folder, module)]

    def test(self, texts, labels):
        """Compiles every stand-in alone. {label: what clang says}; the label "" stands for what cannot be left out."""
        wrong = collections.OrderedDict()
        start = os.path.join(self.folder, "start.h")
        with open(start, "w", encoding="utf-8") as f:
            f.write('#include "CoreMinimal.h"\n#include "UObject/Object.h"\n')
        names = ["#include \"%s\"\n" % path for path in sorted(self.layer.headers) if path not in ("EngineUtils.h", "Misc/AutomationTest.h")]
        findings, rest = run([self.compiler] + FLAGS + self.search + ["-DUNREAL_FILE=x", "-"], self.folder, "".join(names))
        self._sort(findings, rest, labels, wrong)
        if wrong:
            return wrong
        done = subprocess.run([self.compiler, "-x", "c++-header"] + [f for f in FLAGS[2:] if f != "-fsyntax-only"] + self.search +
                              ["-DUNREAL_FILE=x", start, "-o", start + ".pch"], cwd=self.folder, capture_output=True, text=True)
        ready = ["-include-pch", start + ".pch"] if not done.returncode else ["-include", start]
        files = [name for name in texts if not name.startswith("more/")]
        for findings, rest in many([lambda name=name: run([self.compiler] + FLAGS + self.search + ready + ["-DUNREAL_FILE=x", "-"], self.folder,
                                                          '#include "%s"\n' % name.replace("include/", "", 1)) for name in files]):
            self._sort(findings, rest, labels, wrong)
        for name in ("start.h", "start.h.pch"):
            if os.path.exists(os.path.join(self.folder, name)):
                os.remove(os.path.join(self.folder, name))
        return wrong

    def _sort(self, findings, rest, labels, wrong):
        if rest:
            wrong.setdefault("", rest)
        for f in findings:
            if f.kind != "error":
                continue
            label = ""
            for place in [f] + f.notes:
                name = os.path.relpath(place.path, self.folder).replace(os.sep, "/")
                if name in labels and 0 < place.line <= len(labels[name]) and labels[name][place.line - 1]:
                    label = labels[name][place.line - 1]
                    break
            text = "%s:%d: %s" % (f.path, f.line, f.text)
            if label:
                wrong.setdefault(label, text)
            else:
                wrong[""] = wrong.get("", "") + "\n" + text
