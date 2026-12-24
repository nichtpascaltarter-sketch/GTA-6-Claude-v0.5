"""Headers that stand in for Unreal's own: the hand-written layer in include/, and headers made from the documentation
pages of the types, functions and variables that our code names, with only the members whose names our code uses."""
import collections
import difflib
import hashlib
import os
import re

import known
from cpp_text import BUILTIN, can_be_left_out, split_param, squeezed, uses
from pages import split_top, write_whole
from sources import blank, closing

GENERATOR = 1       # goes up when the same pages give other headers
FLAG_OPERATOR = "operator|"
TYPE_NAME = re.compile(r"^[FUAEIS][A-Z0-9]\w*$|^T[A-Z][a-z]\w*$")


def last(name):
    return name.split("::")[-1]


def key_of(name):
    """What our code writes for a documented name: EReason for the enum EReason::Type, FThing for Chaos::FThing."""
    parts = [p for p in name.split("::") if p]
    if len(parts) > 1 and re.match(r"E[A-Z]", parts[-2]):
        return parts[-2]
    return parts[-1] if parts else name


class Layer:
    """The hand-written headers: which names they define, and where."""

    def __init__(self, folder):
        self.folder = folder
        self.headers = {}       # include path -> (module, file)
        self.names = {}         # name -> include path of its definition
        self.bodies = {}        # class -> the words in its definition
        self.params = {}        # class -> its template parameters
        self.more = []          # classes whose documented members are added when our code uses them
        texts = {}
        for module in sorted(os.listdir(folder)):
            for below, _, files in os.walk(os.path.join(folder, module)):
                for name in sorted(files):
                    file = os.path.join(below, name)
                    path = os.path.relpath(file, os.path.join(folder, module)).replace(os.sep, "/")
                    self.headers[path] = (module, file)
                    with open(file, encoding="utf-8") as f:
                        texts[path] = blank(f.read(), texts=False)
        self.digest = hashlib.sha1(repr(sorted(texts.items())).encode()).hexdigest()
        for path, text in texts.items():
            self._scan(path, text)
        self.always = self._closure("CoreMinimal.h", texts)
        self.asks = {path: re.findall(r'#include "([^"]+)"', text) for path, text in texts.items()}

    def _scan(self, path, text):
        whole = re.compile(r"^(?:template\s*<.*>\s*)?(?:requires .*\s)?(?:class|struct|union|enum(?: class)?)\s+(?:alignas\(\w+\)\s*)?"
                           r"(\w+)(<[^;{]*>)?[^;{()]*\{", re.M)
        for m in whole.finditer(text):
            if m.group(2):
                continue
            self.names[m.group(1)] = path
            self.params[m.group(1)] = template_names(m.group(0))
            end = text.find("\n}", m.end())
            body = text[m.end():end if end > 0 else len(text)]
            self.bodies.setdefault(m.group(1), set()).update(re.findall(r"[A-Za-z_]\w*", body))
        for pattern in (r"^typedef\s[^;]*?(\w+);", r"^(?:template\s*<.*>\s*)?using\s+(\w+)\s*=",
                        r"^#define\s+(\w+)", r"^(?:template\s*<.*>\s*)?(?:requires .*\s)?[\w:<>,&*\s\[\]]*?\b(\w+)\(",
                        r"^namespace\s+(\w+)\s*\n", r"^DECLARE_\w+\((\w+)"):
            for m in re.finditer(pattern, text, re.M):
                self.names.setdefault(m.group(1), path)
        for m in re.finditer(r"^UNREAL_MATH_NAMES\((\w+), \w+\)", text, re.M):
            for ending in ("", "3d", "3f"):
                self.names.setdefault(m.group(1) + ending, path)
        for m in re.finditer(r"^UNREAL_DELEGATE_ALIASES\((\w+)\)", text, re.M):
            for start in ("TBaseDelegate_", "TMulticastDelegate_", "TBaseMulticastDelegate_"):
                self.names.setdefault(start + m.group(1), path)
        self.more += [m for m in re.findall(r'#include "more/(\w+)\.inl"', text) if m not in self.more]

    def _closure(self, start, texts):
        seen, open_ends = set(), [start]
        while open_ends:
            path = open_ends.pop()
            if path in texts and path not in seen:
                seen.add(path)
                open_ends += re.findall(r'#include "([^"]+)"', texts[path])
        return seen


class Index:
    """Which module documents which name."""

    def __init__(self, pages):
        self.pages = pages
        self.slugs = {}             # module -> slug of its page
        self.names = {}             # name -> [entry of a module page, with its module]
        self.loaded = {}
        self.pages.load(["Runtime", "Plugins", "Editor", "Developer"])
        for group in ("Developer", "Editor", "Plugins", "Runtime"):
            page = self.pages.get(group)
            for name, slug in (page or {"links": {}})["links"].items():
                self.slugs[name] = slug

    def load(self, modules):
        fresh = [m for m in modules if m in self.slugs and m not in self.loaded]
        self.pages.load([self.slugs[m] for m in fresh])
        for module in fresh:
            page = self.pages.get(self.slugs[module])
            self.loaded[module] = page
            for entry in (page or {"members": []})["members"]:
                entry["module"] = module
                self.names.setdefault(key_of(entry["name"]), []).append(entry)
                if key_of(entry["name"]) != last(entry["name"]) != "Type":
                    self.names.setdefault(last(entry["name"]), []).append(entry)

    def entries(self, name, *what):
        return [e for e in self.names.get(name, ()) if e["what"] in what]

    def flag_enums(self):
        """The enums that have the operators of flags."""
        return {last(split_param(e["params"][0])[0].replace("const ", "").rstrip("& ")) for e in self.entries(FLAG_OPERATOR, "function")
                if e["params"]}


class Stand:
    """One generated piece: a documented type, or what stands loose in a header."""

    def __init__(self, name, slug, module, include, kind):
        self.name = last(name) if kind != "enum" else key_of(name)
        self.full = name
        self.spaces = [p for p in name.split("::")[:-1] if p] if kind != "enum" else []
        self.slug, self.module, self.include, self.kind = slug, module, include, kind
        self.page = None
        self.lines = []             # (C++ text, what it stands for in messages)
        self.hand, self.before, self.after = set(), {}, {}
        self.forward = {}
        self.nested = set()         # nested types that others name
        self.unknown_bases = []
        self.made = False

    def file(self):
        return "types/%s/%s.h" % (self.module, re.sub(r"\W+", "_", self.full))


class Scope:
    """Where a declaration stands: whose page tells its names, and which names are its own."""

    def __init__(self, stand, page, own=()):
        self.stand = stand
        self.links = page["links"] if page else {}
        self.own = set(own)                 # template parameters
        self.inner = {}                     # nested types of the class: name -> entry
        self.wanted = []                    # the nested ones that a declaration needs


class StandIns:
    def __init__(self, pages, layer, index, say=None):
        self.pages, self.layer, self.index = pages, layer, index
        self.say = say or (lambda text: None)
        self.words = set()          # names in our code
        self.overridden = set()     # functions that our classes override
        self.pointed = set()        # functions whose address our code takes
        self.pairs = {}             # A -> the names that our code writes behind A::
        self.requests = []          # include paths that our code names
        self.stands = {}            # slug or name -> Stand
        self.queue = collections.deque()
        self.loose = {}             # include path -> Stand of its functions and variables
        self.paths = {}             # include path -> [Stand]
        self.unchecked = {}         # what could not be checked -> why; only told when our code uses it
        self.weak = set()           # members that do not compile: replaced by ones that take everything
        self.plain_enums = set(known.PLAIN_ENUMS)
        self.flags = set()

    # ---- finding

    def find(self, name, links=None):
        """The documented type behind a name, as Stand; None when no page is known."""
        name = name.lstrip(":")
        parts = name.split("::")
        for tries in (name, key_of(name), parts[0]):
            slug = (links or {}).get(tries)
            if slug and slug.count("/") >= 2:
                return self._stand(slug)
        for part in (name, parts[-1], parts[0]):
            found = self.index.entries(key_of(part), "type", "typedef")
            if len(parts) > 1 and part != parts[0]:
                found = [e for e in found if e["name"].endswith(name)] or found
            if found and (part != parts[-1] or len(parts) == 1 or re.match(r"[a-zA-Z]+$", parts[0]) and not TYPE_NAME.match(parts[0])):
                kinds = [e for e in found if e["what"] == "type"]
                return self._stand(kinds[0]["slug"]) if kinds else self._typedef(found[0])
        return None

    def _stand(self, slug):
        if slug not in self.stands:
            page = self.pages.get(slug)
            stand = None
            if page and page["name"] and page["kind"] not in ("function", "Module", "Plugin"):
                kind = "enum" if page["kind"] == "enum" else "class"
                if kind == "class" and self._is_delegate(page):
                    kind = "delegate"
                stand = Stand(page["name"], slug, module_of(page), page["include"], kind)
                stand.page = page
            self.stands[slug] = stand
            if stand and stand.include:
                self.paths.setdefault(stand.include, []).append(stand)
        return self.stands[slug]

    def _typedef(self, entry):
        key = "typedef " + entry["name"]
        if key not in self.stands:
            stand = Stand(entry["name"], self.index.slugs[entry["module"]], entry["module"], entry["include"], "typedef")
            stand.entry = entry
            self.stands[key] = stand
            for other in self.index.entries(key_of(entry["name"]), "typedef"):
                self.paths.setdefault(other["include"], []).append(stand)
        return self.stands[key]

    def _is_delegate(self, page):
        if page["name"] in known.DELEGATES:
            return True
        bases = [b[0] for line in page["chain"] for b in line]
        if any(re.match(r"T(?:SparseDynamicDelegate|DynamicMulticastDelegate|BaseDynamic\w*|\w*ScriptDelegate)$", b) for b in bases):
            return True
        return (page["kind"] == "class" and re.match(r"F[A-Z]", page["name"]) and not page["members"] and not bases
                and " : " not in page["syntax"] and "template" not in page["syntax"])

    def names_in(self, path):
        """What the documentation places in a header, as far as its pages were read."""
        found = {s.name for s in self.paths.get(path, ())}
        found.update(key_of(e["name"]) for entries in self.index.names.values() for e in entries if e.get("include") == path)
        return found

    def header(self, path):
        """Is this include path documented? Looks for the type that the file name leads to."""
        if path in self.paths:
            return True
        if path in known.HEADERS:
            self.find(known.HEADERS[path])
        stem = re.sub(r"\.\w+$", "", path.split("/")[-1])
        for name in [prefix + stem for prefix in ("U", "A", "F", "I", "E", "T", "S", "")]:
            for entry in self.index.entries(name, "type"):
                self._stand(entry["slug"])
            if path in self.paths:
                return True
        lower = {n.lower(): n for n in self.index.names} if path not in self.paths else {}
        for prefix in ("u", "a", "f", "i", "e", "t", "s", ""):
            for entry in self.index.entries(lower.get(prefix + stem.lower(), ""), "type"):
                self._stand(entry["slug"])
        if path in self.paths:
            return True
        return any(e.get("include") == path for entries in self.index.names.values() for e in entries)

    # ---- which types to make

    def need(self, stand):
        if stand and not stand.made and stand not in self.queue:
            self.queue.append(stand)

    def settle(self, text, scope, member=False):
        """Makes ready what a declaration names. Gives the names that nothing explains."""
        stand, unknown = scope.stand, []
        for name, whole in uses(text):
            first = name.split("::")[0]
            if first in BUILTIN or first == "std" or first in scope.own or name == stand.name:
                continue
            if first in scope.inner:
                scope.wanted.append(first)
                continue
            if first in self.layer.names and (name in self.layer.names or first not in ("UE",)):
                self._by_hand(self.layer.names[first], stand)
                continue
            if last(name) in self.layer.names and "::" in name and TYPE_NAME.match(last(name)):
                self._by_hand(self.layer.names[last(name)], stand)
                continue
            other = self.find(name, scope.links)
            if other is None:
                unknown.append((name, whole))
                continue
            if other is stand:
                continue
            if other.name in self.layer.names:
                self._by_hand(self.layer.names[other.name], stand)
                continue
            if "::" in name and other.kind == "class" and last(name) != other.name:
                rest = name.split("::")[name.split("::").index(other.name) + 1:] if other.name in name.split("::") else []
                if rest and rest[0] not in other.nested:
                    other.nested.add(rest[0])
                    if other.made:
                        other.made = False
                stand.before[other.slug + other.full] = other
            elif other.kind != "class":
                stand.before[other.slug + other.full] = other
            elif whole:
                (stand.before if member and re.fullmatch(r"(?:const |struct |class )*[\w:]+", text.strip())
                 else stand.after)[other.slug] = other
            else:
                stand.forward[other.slug] = other
                continue
            if "TEnumAsByte" in text and other.kind == "enum":
                self.plain_enums.add(other.name)
            self.need(other)
        return unknown

    def _by_hand(self, path, stand):
        if path not in self.layer.always:
            stand.hand.add(path)

    # ---- functions and variables

    def merged(self, functions, page):
        """The functions with what their own pages add: template lines, const, long parameters."""
        done = []
        for f in functions:
            own = self.pages.get(f["slug"]) if f.get("slug") and self._ask(f, page) else None
            if own:
                f = dict(f, asked=True)
                shapes = [s for s in own["signatures"] if s["name"] == f["name"] and s["template"] != "template<>"
                          and len(s["params"]) == len(f["params"])]
                names = [split_param(p)[1] for p in f["params"]]
                fits = [s for s in shapes if all(split_param(a)[1] == b or cut(p) for a, b, p in zip(s["params"], names, f["params"]))]
                exact = [s for s in fits if all(alike(p, q) for p, q in zip(s["params"], f["params"]))]
                returned = [s for s in exact or fits if squeezed(s["returns"]) == squeezed(f["returns"])]
                for s in (returned or exact or fits)[:1]:
                    params = [q if cut(p) else p for p, q in zip(f["params"], s["params"])]
                    f.update(template=s["template"], const=s["const"] if s["const"] else (f["const"] or False), params=params,
                             static=f["static"] or s["static"], virtual=f["virtual"] or s["virtual"])
            done.append(f)
        # of T Get() and bool Get() the second is a specialization
        groups = collections.defaultdict(list)
        for f in done:
            groups[f["name"], tuple(squeezed(p) for p in f["params"]), f["static"], f["const"]].append(f)
        for same in groups.values():
            if len(same) > 1:
                keep = [f for f in same if f["template"]] or [f for f in same if re.match(r"(?:const )?T\b", f["returns"])] or same[:1]
                for f in same:
                    if f is not keep[0]:
                        done.remove(f)
        return done

    def _ask(self, f, page):
        """Does the function's own page tell something that the table does not?"""
        if not f["params"] or any(cut(p) for p in f["params"]):
            return True
        text = " ".join([f["returns"]] + [split_param(p)[0] for p in f["params"]])
        for name, _ in uses(text):
            if name not in BUILTIN and name.split("::")[0] not in self.layer.names and name not in (page["links"] if page else ()) \
                    and not self.index.entries(key_of(name), "type", "typedef"):
                return True
        return False

    def function(self, f, scope, label, owner=None, functions=()):
        """[(text, label)] for one documented function: in full, then once for each number of arguments it can do with."""
        stand = scope.stand
        made = owner is not None and f["name"] == last(owner.name)
        returns, params = "" if made else f["returns"], [p for p in f["params"] if p != "void"]
        if made and any("FVTableHelper" in p for p in params):
            return []
        kinds = [split_param(p) for p in params]
        template = f["template"]
        if template and template.count("<") != template.count(">"):
            template = ""
        own = set(template_names(template))
        saved, scope.own = scope.own, scope.own | own
        unknown = []
        for text in [returns] + [k[0] for k in kinds]:
            unknown += self.settle(text, scope)
        scope.own = saved
        guessed = []
        for name, whole in unknown:
            if TYPE_NAME.match(name) and not whole and not template:
                stand.forward["class " + name] = name       # a type without a page: declared, never made
            elif "::" not in name and not template and not TYPE_NAME.match(name) or name in ("FuncType", "FArg"):
                guessed.append(name)
            else:
                self.unchecked[label] = "the documentation does not tell what %s is" % name
                return [(self.permissive(f, label, made), label)]
        if guessed and not template:
            template = "template<%s>" % ", ".join(
                ("typename... " if any(re.search(r"\b%s\b\s*(?:&&|&)?\s*\.\.\." % n, p) for p in params) else "typename ") + n
                for n in dict.fromkeys(guessed))
        if label in self.weak:
            return [(self.permissive(f, label, made), label)]

        virtual = f["virtual"] and not template
        if owner is not None and not virtual and not template and not made and f["name"] in self.overridden and not f["static"]:
            virtual = True          # a pure virtual function looks like an ordinary one in the documentation
            self.unchecked.setdefault("virtual " + label, "whether %s is virtual" % label)
        front = ("[[deprecated(%s)]] " % quoted(f["deprecated"]) if f.get("deprecated") else "") + \
            ("static " if f["static"] and owner is not None else "")
        back = " const" if f["const"] and owner is not None and not f["static"] and not made else ""
        shape = "%s%s%%s(%%s)%s" % (front, "" if made else returns + " ", back)
        name = f["name"] if not made else last(owner.name)
        texts = [" ".join((k[0], k[1])).strip() + k[2] if "(" not in k[0] or not k[1] else p for k, p in zip(kinds, params)]
        head = template + " " if template else ""
        lines = ["%s%s%s;" % (head, "virtual " if virtual else "", shape % (name, ", ".join(texts)))]
        if f["const"] is None and not f["static"] and not made and owner is not None and not (returns == "void" and virtual) \
                and f["name"] not in self.pointed:
            note = "not checked: whether %s is const" % label
            lines.append("%s%s%s const UNREAL_NOTE(\"%s\");" % (head, "virtual " if virtual else "", shape % (name, ""), note))

        least, sure = self.least(label, params, kinds)
        others = {tuple(squeezed(split_param(p)[0]) for p in o["params"]) for o in functions if o["name"] == f["name"]}
        more = template[:-1].rstrip() + ", int = 0>" if template else "template<int = 0>"
        for count in range(len(params) - 1, least - 1, -1):
            key = tuple(squeezed(k[0]) for k in kinds[:count])
            taken = self.shortened.setdefault((stand.slug, label, bool(template)), set())
            if key in taken or (key in others and not template):
                continue
            taken.add(key)
            note = "" if sure or (made and stand.is_struct and not count) else " UNREAL_NOTE(\"default: %s\")" % label
            short = shape % (name, ", ".join(texts[:count]))
            lines.append("%s%s%s;" % ("" if made and not count and not template else more + " ", short, note))
        return [(line, label) for line in lines]

    def least(self, label, params, kinds):
        """(the least number of arguments, is that known?)"""
        if any("..." in k[0] for k in kinds) or "::operator" in label:
            return len(params), True
        floor = max([i + 1 for i, k in enumerate(kinds) if not can_be_left_out(k[0])] or [0])
        rule = known.DEFAULTS.get(label)
        if rule is None:
            return floor, False
        if isinstance(rule, int):
            return min(rule, len(params)), True
        if isinstance(rule, dict):
            return rule.get(len(params), len(params)), True
        least = len(params)
        while least and squeezed(params[least - 1]) in [squeezed(r) for r in rule]:
            least -= 1
        return least, True

    def permissive(self, f, label, made=False):
        """A declaration that takes everything and tells that nothing was checked."""
        if f["name"].startswith("operator") or not re.fullmatch(r"\w+", f["name"]):
            return ""
        self.unchecked.setdefault(label, "its documented declaration cannot be used")
        if made:
            return "template<class First, class... A> explicit %s(First&&, A&&...) UNREAL_NOTE(\"not checked: %s\");" % (f["name"], label)
        return "template<class... A> %s::UnrealStandIn::FUnknown %s(A&&...)%s UNREAL_NOTE(\"not checked: %s\");" % (
            "static " if f["static"] else "", f["name"], "" if f["static"] else " const", label)

    def variable(self, m, scope, label, static=False):
        stand = scope.stand
        kind = re.sub(r"^(?:static|constexpr|inline|mutable|const static)\s+", "", m["type"])
        array = re.search(r"((?:\s*\[[^\]]*\])+)$", kind)
        behind = array.group(1).strip() if array else ""
        kind = kind[:array.start()] if array else kind
        unknown = self.settle(kind, scope, member=True)
        front = "[[deprecated(%s)]] " % quoted(m["deprecated"]) if m.get("deprecated") else ""
        bad = [n for n, whole in unknown if whole or not TYPE_NAME.match(n)]
        for n, whole in unknown:
            if n not in bad:
                stand.forward["class " + n] = n
        if bad or label in self.weak or "union" in kind.split():
            self.unchecked[label] = "the documentation does not tell what %s is" % bad[0] if bad else "its declaration cannot be used"
            return [("%s%s::UnrealStandIn::FUnknown %s;" % (front, "static " if static else "", m["name"]), label)]
        if re.search(r"\bBlueprintAssignable\b", m.get("specifiers", "")):
            for other in stand.before.values():
                if other.name == kind.strip() and other.kind == "class":
                    other.kind = "delegate"
        bits = " : 1" if re.fullmatch(r"u?int(?:8|32)", kind) and re.match(r"b[A-Z]", m["name"]) and not static else ""
        if static:
            return [("%sstatic const %s %s%s;" % (front, re.sub(r"^const\s+", "", kind), m["name"], behind), label)]
        return [("%s%s %s%s%s;" % (front, kind, m["name"], behind, bits), label)]

    # ---- whole types

    def make(self, stand):
        stand.made = True
        stand.lines, stand.hand, stand.before, stand.after, stand.forward = [], set(), {}, {}, {}
        for key in [k for k in self.shortened if k[0] == stand.slug]:
            del self.shortened[key]
        getattr(self, "_make_" + stand.kind)(stand)

    def _make_typedef(self, stand):
        scope = Scope(stand, self.index.loaded.get(stand.module))
        kind = stand.entry["type"]
        bad = [n for n, whole in self.settle(kind, scope) if whole]
        if bad or "typedef " + stand.full in self.weak or not kind:
            self.unchecked[stand.name] = "the documentation does not tell what it is"
            kind = "::UnrealStandIn::FUnknown"
        stand.lines = [("using %s = %s;" % (stand.name, kind), "typedef " + stand.full)]

    def _make_delegate(self, stand):
        """A dynamic delegate; its parameters come from our own table."""
        name = re.sub(r"_MCSignature$", "", stand.name)
        if name not in known.DELEGATES:
            text = "class %s : public ::UnrealStandIn::FUnknownDynamicDelegate {};" % stand.name
        else:
            params = known.DELEGATES[name]
            self.settle(params, Scope(stand, None))
            for other in list(stand.after.values()):        # a declared type is enough here
                if other.kind == "class":
                    stand.after.pop(other.slug)
                    stand.forward[other.slug] = other
            text = "%s(%s);" % ("UNREAL_DYNAMIC" if name in known.SINGLE_DELEGATES else "UNREAL_DYNAMIC_MULTICAST",
                                ", ".join([stand.name] + (["void"] if name in known.SINGLE_DELEGATES else []) + split_top(params)))
        stand.lines = [(text, stand.name)]

    def _make_enum(self, stand):
        stand.lines = [(line, stand.name) for line in self.enum_text(stand.page)]

    def enum_text(self, page):
        syntax = page["syntax"]
        space = re.search(r"namespace\s+([\w:]+)", syntax)
        body = re.search(r"\benum\s+(?:class\s+|struct\s+)?([\w:]*)[^{]*\{(.*?)\}", syntax, re.S)
        if not body:
            return []
        names, items = [], []
        text = without_meta(body.group(2))
        if "UMETA" in text:         # some pages have lost the names of the values
            own = last(body.group(1))
            items = known.ENUMS.get(own) or sorted(self.pairs.get(own, ()))
            if own not in known.ENUMS:
                self.unchecked[own] = "the documentation has lost the names of its values"
            text = ", ".join(items)
            items = []
        for item in split_top(text):
            m = re.match(r"([A-Za-z_]\w*)\s*(?:=\s*(.*))?$", item.strip(), re.S)
            if m:
                value = " ".join((m.group(2) or "").split())
                usable = value and all(w in names or re.match(r"0[xXbB]|\d", w) or w in ("uint8", "int32", "uint32", "u", "U", "L")
                                       for w in re.findall(r"[A-Za-z_0-9]\w*", value)) and value.count("(") == value.count(")")
                items.append(m.group(1) + (" = " + value if usable else ""))
                names.append(m.group(1))
        name = last(body.group(1)) or "Type"
        big = any(re.search(r"0x[0-9A-Fa-f]{3,}|<<\s*(?:[89]|\d\d)", i) for i in items) or len(items) > 255
        kind = "uint32" if big else "uint8"
        plain = bool(space) or name in self.plain_enums or name not in known.SCOPED_ENUMS and prefixed(names)
        line = "enum %s%s : %s { %s };" % ("" if plain else "class ", name, kind, ", ".join(items))
        lines = ["namespace %s { %s }" % (space.group(1), line) if space else line]
        if name in self.flags and not space:
            lines.append("ENUM_CLASS_FLAGS(%s)" % name)
        return lines

    def _make_class(self, stand):
        self.class_lines(stand, stand.page, stand)

    def class_lines(self, stand, page, owner, nested_in=None):
        """Fills in the definition of a class from its page."""
        syntax = " ".join(page["syntax"].split())
        name = last(page["name"])
        head = re.search(r"(template\s*<.*>\s*)?\b(class|struct|union)\s+(?:[A-Z_]+_API\s+)?([\w:]+(?:\s*<[^:]*>)?)\s*(?:final\s*)?(?:: (.*))?$", syntax)
        template = (known.TEMPLATES.get(name) or (head.group(1) or "").strip()) if head else ""
        word = head.group(2) if head else "class"
        reflected = "UCLASS" in syntax.split("class")[0] or "UINTERFACE" in syntax
        stand.is_struct = "USTRUCT" in syntax
        scope = Scope(stand, page, template_names(template))
        for m in page["members"]:
            if m["what"] in ("type", "typedef"):
                scope.inner.setdefault(last(m["name"]), m)

        # base classes
        bases, sure_bases = [], []
        for base in split_top(head.group(4)) if head and head.group(4) else []:
            access = re.match(r"(?:virtual\s+)?(public|protected|private)?\s*(?:virtual\s+)?(.*)$", base)
            base_name = access.group(2).strip()
            if access.group(1) == "private":
                continue
            unknown = self.settle(re.sub(r"<.*", "", base_name), scope, member=True)
            if "<" in base_name:
                unknown += self.settle(base_name[base_name.index("<") + 1:base_name.rindex(">")], scope)
            if unknown:
                stand.unknown_bases.append(base_name)
                self.unchecked[name] = "its base class %s has no page" % base_name
                continue
            bases.append((access.group(1) or "public", base_name))
            sure_bases.append(re.sub(r"<.*", "", base_name))
        is_object = reflected or name[:1] in "UA" and re.match(r"[UA][A-Z]", name) and bool(sure_bases) and page["chain"]

        # members
        members = [m for m in page["members"] if m["what"] in ("function", "variable", "constant") and self._chosen(m, name)]
        functions = self.merged([m for m in members if m["what"] == "function"], page)
        out = {"public": [], "protected": []}
        for i, f in enumerate(functions):
            f = self._inherited(f, page)
            label = "%s::%s" % (name, f["name"])
            if re.match(r"~", f["name"]):
                if f["virtual"]:
                    out["public"].append(("virtual ~%s();" % name, label))
                continue
            made = self.function(f, scope, label, stand, functions)
            if f["name"] in known.EDITOR_ONLY:
                made = [("#if WITH_EDITOR", label)] + made + [("#endif", label)]
            out[f["access"]] += made
        for m in members:
            if m["what"] != "function":
                out[m["access"]] += self.variable(m, scope, "%s::%s" % (name, m["name"]), static=m["what"] == "constant")
        for access, line in known.ADDITIONS.get(name, ()):
            self.settle(re.sub(r"\s*\w+;$", "", line), scope, member=True)
            out[access].append((line, name))

        # nested types that our code, others or the declarations above name
        inner, done = [], set()
        wanted = [n for n in scope.inner if n in stand.nested or n in self.words] + scope.wanted
        for n in wanted:
            self._nested(n, scope, stand, inner, done)

        base_text = " : " + ", ".join("%s %s" % b for b in bases) if bases else ""
        lines = [("%s%s %s%s" % (template + " " if template else "", word, name, base_text), name), ("{", name)]
        lines.append(("public:", name))
        if is_object:
            lines.append(("typedef %s Super; typedef %s ThisClass; static UClass* StaticClass();" % (
                bases[0][1] if bases else "UObject", name), name))
            made = [f for f in functions if f["name"] == name]
            if not made:
                lines.append(("%s(); %s(const FObjectInitializer& ObjectInitializer);" % (name, name), name))
        elif stand.is_struct:
            lines.append(("static UScriptStruct* StaticStruct();", name))
            made = [f for f in functions if f["name"] == name]
            if made and all(f["params"] for f in made) and not any(t.startswith("%s()" % name) for t, _ in out["public"]):
                lines.append(("%s();" % name, name))
        lines += inner + out["public"]
        if out["protected"]:
            lines += [("protected:", name)] + out["protected"]
        lines.append(("};", name))
        stand.lines += [(text, label) for text, label in lines if text]
        if not nested_in:
            for e in self.index.entries("GetTypeHash", "function"):
                if len(e["params"]) == 1 and [n for n, _ in uses(split_param(e["params"][0])[0])] == [name]:
                    stand.lines.append(("uint32 GetTypeHash(const %s& Key);" % name, name))
                    break
            if stand.kind == "class" and name in self.flags:
                stand.lines.append(("ENUM_CLASS_FLAGS(%s)" % name, name))

    def _nested(self, name, scope, stand, inner, done):
        if name in done or name not in scope.inner:
            return
        done.add(name)
        entry = scope.inner[name]
        label = "%s::%s" % (stand.name, name)
        if entry["what"] == "typedef":
            scope.wanted = []
            bad = [n for n, whole in self.settle(entry["type"], scope) if whole]
            for other in scope.wanted:
                self._nested(other, scope, stand, inner, done)
            text = entry["type"]
            if bad or label in self.weak:
                self.unchecked[label] = "the documentation does not tell what it is"
                text = "::UnrealStandIn::FUnknown"
            inner.append(("using %s = %s;" % (name, text), label))
            return
        page = self.pages.get(entry["slug"])
        if not page:
            return
        if page["kind"] == "enum":
            inner += [(re.sub(r"^ENUM_CLASS_FLAGS", "FRIEND_ENUM_CLASS_FLAGS", line), label) for line in self.enum_text(page)]
            return
        part = Stand(page["name"], entry["slug"], stand.module, stand.include, "class")
        self.class_lines(part, page, part, nested_in=stand)
        stand.hand |= part.hand
        for mine, theirs in ((stand.before, part.before), (stand.after, part.after), (stand.forward, part.forward)):
            mine.update({k: v for k, v in theirs.items() if v is not stand})
        inner += part.lines

    def _chosen(self, m, owner):
        name = m["name"]
        if m["what"] == "function":
            if name == owner or name.startswith("~"):
                return True
            if name.startswith("operator"):
                return not re.match(r"operator\s*(?:new|delete|\"\")", name)
            return name in self.words or name in ("begin", "end")
        return name in self.words and re.fullmatch(r"\w+", name) and not name.startswith("Z_") and bool(m["type"]) \
            and m["type"] != "friend"

    def _inherited(self, f, page):
        """An override says const like the function that it overrides."""
        if f["const"] is None and f.get("from"):
            for line in page["chain"]:
                for base, slug in line:
                    if base == f["from"] and (base_page := self.pages.get(slug)):
                        same = [b for b in base_page["members"] if b["what"] == "function" and b["name"] == f["name"] and not b["params"]]
                        same = self.merged(same, base_page)
                        if same and same[0]["const"] is not None:
                            return dict(f, const=same[0]["const"])
        return f

    def _make_loose(self, stand):
        """The functions and variables of a header that belong to no class."""
        for name in sorted(self.words):
            functions = [e for e in self.index.entries(name, "function") if e["include"] == stand.include and "::" not in e["name"]]
            page = self.index.loaded.get(functions[0]["module"]) if functions else None
            scope = Scope(stand, page)
            for f in self.merged(functions, page):
                stand.lines += self.function(f, scope, name, None, functions)
            for m in self.index.entries(name, "variable", "constant"):
                if m["include"] == stand.include and "::" not in m["name"] and m["type"]:
                    scope = Scope(stand, self.index.loaded[m["module"]])
                    for text, label in self.variable(m, scope, name):
                        stand.lines.append(("extern " + re.sub(r"^extern ", "", text), label))

    # ---- all of it

    def build(self):
        """{file: text} for everything that our includes and names ask for; {file: [label of each line]}"""
        self.shortened = {}
        self.flags = self.index.flag_enums()
        for name in sorted(self.words):
            if name not in self.layer.names and TYPE_NAME.match(name):
                self.need(self.find(name))
        asked, paths = collections.deque(self.requests), []
        while asked:
            path = asked.popleft()
            if path in paths:
                continue
            paths.append(path)
            asked.extend(self.layer.asks.get(path, ()))
        for path in paths:
            if path not in self.layer.headers and self.header(path):
                stand = self.loose[path] = Stand(path, "loose " + path, "", path, "loose")
                self.need(stand)
        while self.queue:
            waiting = [s for s in self.queue if not s.made and s.kind == "class"]
            self.pages.load([f["slug"] for s in waiting for f in s.page["members"] if f["what"] == "function" and f.get("slug")
                             and self._chosen(f, last(s.page["name"])) and self._ask(f, s.page)])
            self.make(self.queue.popleft())
        return self._texts(paths)

    def _texts(self, paths):
        texts, labels = {}, {}
        made = [s for s in self.stands.values() if s and s.made and s.name not in self.layer.names]
        for stand in made:
            texts[stand.file()], labels[stand.file()] = self._file(stand)
        # a header holds its documented types; the base classes' headers come with them
        for path in set(paths) | {s.include for s in made if s.include}:
            stands = [s for s in self.paths.get(path, ()) if s in made]
            if path in self.layer.headers and not stands:
                continue
            if path not in self.layer.headers and not stands and path not in self.loose:
                continue
            out = ["// made by unreal_check.py", "#pragma once"]
            if path in self.layer.headers:
                out.append('#include_next "%s"' % path)
            out += ['#include "%s"' % s.file() for s in stands]
            marks = [""] * len(out)
            if path in self.loose:
                more, more_labels = self._file(self.loose[path])
                out += more.split("\n")[2:-1]
                marks += more_labels[2:]
            texts["include/" + path], labels["include/" + path] = "\n".join(out) + "\n", marks
        for name in self.layer.more:
            text, marks = self._more(name)
            texts["more/%s.inl" % name], labels["more/%s.inl" % name] = text, marks
        return texts, labels

    def _file(self, stand):
        out = [("// made by unreal_check.py from the page %s" % stand.slug, ""), ("#pragma once", ""), ('#include "CoreMinimal.h"', "")]
        out += [('#include "%s"' % path, "") for path in sorted(stand.hand)]
        if stand.kind == "class" and any("UCLASS" in t or "StaticClass" in t for t, _ in stand.lines):
            out.append(('#include "UObject/Object.h"', ""))
        out += [('#include "%s"' % s.file(), "") for s in stand.before.values() if s.name not in self.layer.names]
        for other in stand.forward.values():
            out.append((other if other.startswith("class ") else "class %s;" % other, "") if isinstance(other, str) else (forward(other), ""))
        for other in stand.after.values():
            out.append((forward(other), ""))
        if stand.spaces:
            out.append(("namespace %s {" % "::".join(stand.spaces), ""))
        out += stand.lines
        if stand.spaces:
            out.append(("}", ""))
        out += [('#include "%s"' % s.file(), "") for s in stand.after.values() if s.name not in self.layer.names]
        out = [(t, l) for t, l in out if t]
        return "\n".join(t for t, _ in out) + "\n", [l for _, l in out]

    def _more(self, name):
        """The documented members that a hand-written class does not have."""
        entries = self.index.entries(name, "type")
        if name == "FGenericPlatformMath" or not entries:
            return "", []
        page = self.pages.get(entries[0]["slug"])
        if not page:
            return "", []
        stand = Stand(page["name"], "more " + name, "", "", "class")
        stand.is_struct = False
        scope = Scope(stand, page, template_names(page["syntax"]))
        for m in page["members"]:
            if m["what"] in ("type", "typedef"):
                scope.inner.setdefault(last(m["name"]), m)
        body = self.layer.bodies.get(name, set())
        members = [m for m in page["members"] if m["what"] in ("function", "variable", "constant") and m["name"] in self.words
                   and m["name"] not in body and re.fullmatch(r"\w+", m["name"])]
        lines = []
        functions = self.merged([m for m in members if m["what"] == "function"], page)
        for f in functions:
            lines += [("%s: %s" % (f["access"], t), l) for t, l in
                      self.function(f, scope, "%s::%s" % (name, f["name"]), stand, functions)]
        for m in members:
            if m["what"] != "function":
                lines += [("%s: %s" % (m["access"], t), l) for t, l in
                          self.variable(m, scope, "%s::%s" % (name, m["name"]), static=m["what"] == "constant")]
        if lines:
            lines.append(("public:", ""))
        for theirs, ours in zip(template_names(page["syntax"]), self.layer.params.get(name, ())):
            lines = [(re.sub(r"\b%s\b" % theirs, ours, t), l) for t, l in lines]
        return "\n".join(t for t, _ in lines) + "\n", [l for _, l in lines]

    # ---- for messages

    def documented_members(self, name, seen=None):
        """{member: class} of everything the documentation knows in a class and its bases."""
        seen = seen if seen is not None else {}
        for entry in self.index.entries(name, "type")[:1]:
            page = self.pages.get(entry["slug"])
            for m in (page or {"members": []})["members"]:
                seen.setdefault(m["name"], name)
            for line in (page or {"chain": []})["chain"]:
                for base, slug in line:
                    base_page = self.pages.get(slug)
                    for m in (base_page or {"members": []})["members"]:
                        seen.setdefault(m["name"], base)
        for n in self.layer.bodies.get(name, ()):
            seen.setdefault(n, name)
        return seen

    def alike(self, name, among):
        return difflib.get_close_matches(name, among, 3, 0.7)


def without_meta(text):
    """The values of an enum without their UMETA(...)."""
    out, at = [], 0
    for m in re.finditer(r"\bUMETA\s*(?=\()", text):
        if m.start() >= at:
            out.append(text[at:m.start()])
            at = closing(text, m.end()) + 1
    return "".join(out) + text[at:]


def template_names(text):
    """The names in template<...> at the start of a text."""
    head = re.match(r"\s*template\s*<(.*?)>\s*(?:requires|class|struct|union|$)", text, re.S)
    return [m.group(1) for part in split_top(head.group(1)) if (m := re.search(r"(\w+)\s*(?:=.*)?$", part, re.S))] if head else []


def cut(param):
    """The tables end a long parameter with three points."""
    return param.endswith("...")


def alike(whole, param):
    """Is a parameter from the table this one from the function's own page?"""
    if cut(param):
        return re.sub(r"\s", "", whole).startswith(re.sub(r"\s", "", param[:-3]))
    return squeezed(whole) == squeezed(param)


def prefixed(names):
    """Do all enumerators start with the same short word and an underscore, as those of a plain enum do?"""
    starts = {n.split("_")[0] for n in names if "_" in n and not n.endswith("_MAX")}
    return len(names) > 1 and all("_" in n for n in names) and len(starts) == 1


def quoted(text):
    return '"%s"' % text.replace("\\", "\\\\").replace('"', "'")


def module_of(page):
    """The module that holds a type: the folder above Public, Classes or Internal."""
    m = re.search(r"/([^/]+)/(?:Public|Classes|Internal|Private)/", page["header"])
    return m.group(1) if m else page["slug"].split("/")[1]


def forward(stand):
    syntax = " ".join((stand.page or {"syntax": ""})["syntax"].split())
    head = re.search(r"(template\s*<.*>\s*)?\b(class|struct|union)\s+", syntax)
    word = head.group(2) if head else "class"
    template = re.sub(r"\s*=[^,>]*", "", head.group(1) or "") if head else ""
    text = "%s%s %s;" % (template, word, stand.name)
    return "namespace %s { %s }" % ("::".join(stand.spaces), text) if stand.spaces else text


def write_out(texts, folder):
    for name, text in texts.items():
        write_whole(os.path.join(folder, name), text.encode("utf-8"))
