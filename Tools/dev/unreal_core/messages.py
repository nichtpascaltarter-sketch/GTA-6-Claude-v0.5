"""Turns what clang says about our files into messages that name the documented function, the missing header or the module."""
import os
import re

from header_tool import Problem

DEFAULT = re.compile(r"^default: (.*)$")
UNCHECKED = re.compile(r"^not checked: (.*)$")
NAMELESS = r"(?:use of undeclared identifier|unknown type name|no template named|unknown class name|expected class name|undeclared identifier)"
QUIET_NOTES = re.compile(r"(?:expanded from macro|in instantiation of|while substituting|requested here|declared here|previous definition|"
                         r"forward declaration|implicitly declared|template is declared here)")


class Messages:
    def __init__(self, check):
        self.check = check
        self.stand_ins = check.stand_ins

    # ---- places

    def ours(self, finding):
        """The first place in our own files that a finding or one of its notes names."""
        for place in [finding] + finding.notes:
            if self.check.is_ours(place.path):
                return place
        return None

    def documented_line(self, note):
        """The declaration that a note points to, as the documentation has it."""
        name = os.path.relpath(note.path, self.check.folder).replace(os.sep, "/")
        text = self.check.texts.get(name)
        if text is None:
            try:
                with open(note.path, encoding="utf-8") as f:
                    text = f.read()
            except OSError:
                return ""
        lines = text.split("\n")
        if not 0 < note.line <= len(lines):
            return ""
        line = re.sub(r"\s+", " ", re.sub(r"\s*UNREAL_NOTE\(\"[^\"]*\"\)|, int = 0(?=>)|template<int = 0>\s*", "", lines[note.line - 1])).strip()
        return re.split(r"\s*\{", line)[0].rstrip(";")

    # ---- one finding

    def problem(self, finding, file):
        """The Problem to tell, or None when a finding is not worth one."""
        place = self.ours(finding)
        text = finding.text
        if finding.kind == "warning" and finding.flag == "-Wuser-defined-warnings":
            return self._marker(finding, place)
        if place is None:
            return Problem(finding.path, finding.line, text, "tool")
        text = self._words(finding, file)
        return Problem(place.path, place.line, text)

    def _marker(self, finding, place):
        if place is None:
            return None
        default, unchecked = DEFAULT.match(finding.text), UNCHECKED.match(finding.text)
        if default:
            line = self.check.line_text(place.path, place.line)
            if re.search(r"&\s*(?:\w+::)+$", line[:place.column - 1]):
                return Problem(place.path, place.line, "a pointer to %s needs a type with all its parameters; defaults do not count" % default.group(1))
            return Problem(place.path, place.line, default.group(1), "default")
        if unchecked:
            return Problem(place.path, place.line, unchecked.group(1), "unchecked")
        return None

    def _words(self, finding, file):
        text = finding.text
        wrong = next((n for n in finding.notes if "Error_" in n.text), None)
        if wrong or "Error_" in text:
            name = re.search(r"Error_(\w+)", wrong.text if wrong else text).group(1).replace("_", " ")
            return "the text and its arguments: " + name.replace("percent ", "%")
        failed = re.match(r"static assertion failed(?: due to requirement .*?)?: (.*)$", text)
        if failed:
            return failed.group(1)
        if finding.flag == "-Wdeprecated-declarations":
            return text
        if finding.flag.startswith("-Wshadow"):
            return text + "; Unreal's compiler settings make this an error"
        hints = []
        member = re.search(r"no (?:member|type) named '([^']+)' in '([^']+)'", text)
        nameless = re.search(NAMELESS + r" '([^']+)'", text)
        if member:
            hints += self._no_member(member.group(1), member.group(2))
        elif nameless:
            hints += self._nameless(nameless.group(1), file)
        if re.search(r"incomplete|undefined template|forward", text) or re.search(r"(?:cannot|no matching|no viable|invalid operands|not derived|"
                                                                                r"non-class|is not a base|subscripted)", text):
            hints += self._only_declared(finding, file)
        if re.search(r"no matching|too (?:few|many) arguments|marked 'override'|does not match|no viable|ambiguous|deleted function", text):
            hints += self._candidates(finding)
        return text + "".join("; " + h for h in dict.fromkeys(hints))

    def _no_member(self, name, kind):
        bare = re.sub(r"<.*", "", kind).split("::")[-1].strip()
        bare = {"TVector": "TVector", "TVector2": "TVector2"}.get(bare, bare)
        members = self.stand_ins.documented_members(bare)
        if not members:
            return []
        if name in members:
            return ["the documentation has %s::%s, but it is not public or cannot be used here" % (members[name], name)]
        alike = self.stand_ins.alike(name, members)
        page = next((e["slug"] for e in self.stand_ins.index.entries(bare, "type")), "")
        return ["the documentation%s has no %s::%s%s" % (" (%s)" % page if page else "", bare, name,
                                                       "; similar: " + ", ".join(alike) if alike else "")]

    def _nameless(self, name, file):
        where = self.check.where_is(name)
        if where:
            return [self._include(name, where, file)]
        names = [n for n in self.stand_ins.index.names if n[:1] == name[:1]] + list(self.stand_ins.layer.names) + list(self.check.own_names)
        alike = [n for n in self.stand_ins.alike(name, set(names)) if n != name]
        return ["the documentation of the listed modules does not know it" + ("; similar: " + ", ".join(alike) if alike else "")]

    def _include(self, name, where, file):
        path, module = where
        missing = file.module and module and module not in file.module.names and module != file.module.name
        return '%s needs #include "%s"%s' % (name, path, ", and the module %s in %s.Build.cs" % (module, file.module.name) if missing else "")

    def _only_declared(self, finding, file):
        """Which types in the message are only declared, because their header is not included."""
        hints = []
        text = " ".join([finding.text] + [n.text for n in finding.notes if "forward declaration" in n.text or "candidate" in n.text])
        complete = self.check.complete_types(file)
        for name in dict.fromkeys(re.findall(r"\b[UAFEIT][A-Z]\w+", text)):
            stand = self.check.stand_of(name)
            if stand and stand.kind == "class" and stand.include and stand.file() not in complete:
                hints.append(self._include(name, (stand.include, stand.module), file))
        return hints[:3]

    def _candidates(self, finding):
        """The documented functions that clang looked at."""
        found = []
        for note in finding.notes:
            if QUIET_NOTES.search(note.text) and "candidate" not in note.text and "hidden" not in note.text:
                continue
            if "Error_" in note.text or "template argument" in note.text and len(found) > 1:
                continue
            line = self.documented_line(note)
            why = re.sub(r"^(?:candidate (?:function|template|constructor)[^:]*?(?:not viable|ignored)?: |candidate )", "", note.text)
            why = re.sub(r"^function (?:template )?not viable: ", "", why)
            if line and line not in [f[0] for f in found]:
                found.append((line, why))
        texts = ["%s (%s)" % f if len(f[1]) < 160 else f[0] for f in found]
        return ["documented: " + " | ".join(t[:260] for t in texts[:3])] if texts else []
