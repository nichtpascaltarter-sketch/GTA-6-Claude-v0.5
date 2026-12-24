"""Our own files as the checks need them: text without comments, words, includes, modules and their include folders."""
import os
import re

SOURCE_ENDINGS = (".h", ".hpp", ".inl", ".cpp", ".c", ".cc")
TOKEN = re.compile(r"""//(?:\\\n|[^\n])*|/\*.*?(?:\*/|\Z)|(?:u8|[uUL])?R"([^\s()\\]{0,16})\(.*?\)\1"|"""
                   r""""(?:\\.|[^"\\\n])*"|(?<![0-9A-Za-z_])'(?:\\.|[^'\\\n])*'""", re.S)
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>)', re.M)


def blank(text, texts=True):
    """The same text with spaces instead of comments and, if wanted, instead of what stands in quotes."""
    def spaces(match):
        found = match.group(0)
        if found[0] == "/" or texts:
            hidden = re.sub(r"[^\n]", " ", found)
            return hidden if found[0] == "/" else found[0] + hidden[1:-1] + found[-1]
        return found
    return TOKEN.sub(spaces, text)


def line_of(text, position):
    return text.count("\n", 0, position) + 1


def includes(text):
    """[(line, path, in quotes)] of a file whose comments are blanked."""
    return [(line_of(text, m.start(0)) + m.group(0).count("\n"), m.group(1) or m.group(2), bool(m.group(1)))
            for m in INCLUDE.finditer(text)]


def words(text):
    """All names in a text from blank()."""
    return set(re.findall(r"[A-Za-z_]\w*", text))


class File:
    """One of our C++ files."""

    def __init__(self, path, module):
        self.path = path
        self.module = module
        with open(path, encoding="utf-8-sig", errors="replace") as f:
            self.text = f.read()
        self.plain = blank(self.text)
        self.includes = includes(blank(self.text, texts=False))
        self.words = words(self.plain)
        self.is_header = path.endswith((".h", ".hpp"))


class Module:
    """What a Build.cs file says."""

    def __init__(self, path):
        self.file = path
        self.folder = os.path.dirname(path)
        self.name = os.path.basename(path)[:-len(".Build.cs")]
        with open(path, encoding="utf-8-sig", errors="replace") as f:
            text = blank(f.read(), texts=False)
        self.names = {}         # module name -> line; public and private ones
        self.public_names = {}
        self.not_understood = []
        values = {"ModuleDirectory": self.folder}
        for m in re.finditer(r"\b(?:string|var)\s+(\w+)\s*=\s*([^;]+);", text):
            value = path_value(m.group(2), values)
            if value is not None:
                values[m.group(1)] = value
        self.public_folders, self.private_folders = [], []
        for m in re.finditer(r"\b(\w+)\s*\.\s*(Add|AddRange)\s*\(", text):
            inside = text[m.end():closing(text, m.end() - 1)]
            line = line_of(text, m.start())
            if m.group(1) in ("PublicDependencyModuleNames", "PrivateDependencyModuleNames"):
                for name in re.findall(r'"([^"]+)"', inside):
                    self.names.setdefault(name, line)
                    if m.group(1).startswith("Public"):
                        self.public_names.setdefault(name, line)
            elif m.group(1) in ("PublicIncludePaths", "PrivateIncludePaths", "PublicSystemIncludePaths"):
                items = [inside]
                many = re.match(r"\s*new\s+(?:string|List<string>)\s*(?:\[\s*\]|\(\s*\))?\s*\{(.*)\}\s*$", inside, re.S)
                if many:
                    items = split_arguments(many.group(1))
                for item in items:
                    folder = path_value(item, values)
                    if folder is None:
                        self.not_understood.append((line, item.strip()))
                    elif m.group(1) == "PrivateIncludePaths":
                        self.private_folders.append(absolute(folder, self.folder))
                    else:
                        self.public_folders.append(absolute(folder, self.folder))
        for name in ("Public", "Classes", "Internal"):
            if os.path.isdir(os.path.join(self.folder, name)):
                self.public_folders.append(os.path.join(self.folder, name))
        if os.path.isdir(os.path.join(self.folder, "Private")):
            self.private_folders.append(os.path.join(self.folder, "Private"))
        self.private_folders.append(self.folder)


def absolute(folder, start):
    return os.path.normpath(os.path.join(start, folder))


def closing(text, start):
    """Where the bracket at start closes; the end of the text when it does not."""
    pairs = {"(": ")", "{": "}", "[": "]"}
    depth = 0
    quoted = False
    for i in range(start, len(text)):
        c = text[i]
        if c == '"' and text[i - 1] != "\\":
            quoted = not quoted
        elif quoted:
            continue
        elif c in pairs:
            depth += 1
        elif c in ")}]":
            depth -= 1
            if not depth:
                return i
    return len(text)


def split_arguments(text):
    parts, depth, start, quoted = [], 0, 0, False
    for i, c in enumerate(text):
        if c == '"':
            quoted = not quoted
        elif quoted:
            continue
        elif c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        elif c == "," and not depth:
            parts.append(text[start:i])
            start = i + 1
    parts.append(text[start:])
    return [p.strip() for p in parts if p.strip()]


def path_value(text, values):
    """What a simple C# expression for a path gives, None when it is more than that."""
    text = text.strip()
    sides = re.split(r'\+(?=(?:[^"]*"[^"]*")*[^"]*$)', text)
    if len(sides) > 1:
        parts = [path_value(side, values) for side in sides]
        return None if None in parts else "".join(parts)
    if re.fullmatch(r'\$?@?"[^"{}]*"', text):
        return text[text.index('"') + 1:-1].replace("\\\\", "/")
    if text in values:
        return values[text]
    call = re.fullmatch(r"(?:System\.IO\.)?Path\.(Combine|GetFullPath|GetDirectoryName)\s*\((.*)\)", text, re.S)
    if not call:
        return None
    parts = [path_value(part, values) for part in split_arguments(call.group(2))]
    if None in parts or not parts:
        return None
    if call.group(1) == "Combine":
        return os.path.join(*parts)
    return os.path.normpath(parts[0]) if call.group(1) == "GetFullPath" else os.path.dirname(parts[0])


def read(source):
    """({module name: Module}, [File]) of a Source folder."""
    modules, files = {}, []
    for folder, below, names in os.walk(source):
        below.sort()
        for name in sorted(names):
            if name.endswith(".Build.cs"):
                module = Module(os.path.join(folder, name))
                modules[module.name] = module
    for folder, below, names in os.walk(source):
        below.sort()
        owner = [m for m in modules.values() if folder == m.folder or folder.startswith(m.folder + os.sep)]
        owner = max(owner, key=lambda m: len(m.folder)) if owner else None
        for name in sorted(names):
            if name.endswith(SOURCE_ENDINGS):
                files.append(File(os.path.join(folder, name), owner))
    return modules, files
