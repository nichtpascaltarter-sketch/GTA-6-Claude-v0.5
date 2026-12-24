"""Epic's API documentation: fetches a page once, keeps it in the cache folder and turns it into plain data.

What a page says is data and nothing else: names, types and signatures are read from its tables and code blocks."""
import concurrent.futures
import gzip
import html
import json
import os
import re
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request

ADDRESS = "https://dev.epicgames.com/community/api/documentation/document.json"
AT_ONCE = 4                     # requests at a time
PAUSES = (2, 8, 25)             # seconds before another try
PARSER = 1                      # goes up when parsed pages have to be made again


class NoDocumentation(Exception):
    """A page is not in the cache and cannot be fetched."""


def write_whole(path, data):
    """Writes a file that other runs see either whole or not at all."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    handle, part = tempfile.mkstemp(dir=os.path.dirname(path))
    with os.fdopen(handle, "wb") as f:
        f.write(data)
    os.replace(part, path)


class Pages:
    """get("Runtime/Engine/AActor") gives the parsed page, None when there is no such page."""

    def __init__(self, folder, version="5.9", offline=False, say=None):
        self.folder = os.path.join(folder, version)
        self.version = version
        self.offline = offline
        self.say = say or (lambda text: None)
        self.parsed = {}
        self.fetched = 0

    # ---- fetching

    def _file(self, kind, slug, ending):
        return os.path.join(self.folder, kind, urllib.parse.quote(slug, safe="").replace("%2F", "~") + ending)

    def _download(self, slug):
        """The page's HTML; empty when the documentation has no such page."""
        query = urllib.parse.urlencode({"path": "en-us/unreal-engine/API/" + slug, "application_version": self.version})
        request = urllib.request.Request(ADDRESS + "?" + query, headers={"User-Agent": "Mozilla/5.0"})
        why = ""
        for pause in PAUSES + (None,):
            try:
                with urllib.request.urlopen(request, timeout=90) as answer:
                    page = json.loads(answer.read())
                return "\n".join(block.get("content_html") or "" for block in page.get("blocks", []))
            except urllib.error.HTTPError as error:
                if error.code in (301, 302, 303, 307, 308, 404, 410):
                    return ""
                why = "HTTP %d" % error.code
            except (OSError, ValueError) as error:
                why = str(error)
            if pause is None:
                raise NoDocumentation("cannot fetch the page %s: %s" % (slug, why))
            time.sleep(pause)

    def _html(self, slug):
        path = self._file("pages", slug, ".html.gz")
        try:
            with gzip.open(path, "rt", encoding="utf-8") as f:
                return f.read()
        except (OSError, EOFError):
            pass
        if self.offline:
            raise NoDocumentation("the page %s is not in the cache" % slug)
        text = self._download(slug)
        write_whole(path, gzip.compress(text.encode("utf-8"), 6, mtime=0))
        self.fetched += 1
        if self.fetched % 100 == 0:
            self.say("%d pages fetched" % self.fetched)
        return text

    # ---- reading

    def _load(self, slug):
        path = self._file("parsed%d" % PARSER, slug, ".json")
        try:
            with open(path, encoding="utf-8") as f:
                return json.load(f)
        except (OSError, ValueError):
            pass
        text = self._html(slug)
        page = parse(text, slug) if text.strip() else None
        write_whole(path, json.dumps(page, separators=(",", ":")).encode("utf-8"))
        return page

    def get(self, slug):
        if slug not in self.parsed:
            self.parsed[slug] = self._load(slug)
        return self.parsed[slug]

    def load(self, slugs):
        """Makes these pages ready, several at a time."""
        missing = [s for s in dict.fromkeys(slugs) if s not in self.parsed]
        if len(missing) < 2:
            for slug in missing:
                self.get(slug)
            return
        with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
            for slug, page in zip(missing, pool.map(self._load, missing)):
                self.parsed[slug] = page


# ---- from HTML to data

LINK = re.compile(r'<a href="https://dev\.epicgames\.com/documentation/(?:[a-z-]+/)?unreal-engine/API/([^"]*)">(.*?)</a>', re.S)
TAG = re.compile(r"</?(?:a|div|p|em|strong|code|pre|details|summary|ul|ol|li|h[1-6])(?:\s[^<>]*)?>")
MACRO = re.compile(r"^(?:UE_FORCEINLINE_HINT|FORCEINLINE_DEBUGGABLE|FORCEINLINE|FORCENOINLINE|UE_NODISCARD_CTOR|UE_NODISCARD|"
                   r"UE_INTERNAL|UE_REWRITE|UE_CONSTEVAL|AUTORTFM_[A-Z_]*[A-Z](?=\s)|[A-Z0-9]+_API|UE_API|\[\[nodiscard\]\]|"
                   r"UE_LIFETIMEBOUND|inline|constexpr|consteval|explicit|extern|friend|PLATFORM_[A-Z]+)\s*")


def plain(cell):
    """The text of a piece of HTML; line breaks become \\n."""
    return html.unescape(TAG.sub("", re.sub(r"<br\s*/?>", "\n", cell))).replace("\xa0", " ").strip()


def one_line(text):
    return re.sub(r"\s+", " ", text).strip()


def sections(text):
    """The parts of a page: ([h2, h3, h4], HTML up to the next heading)."""
    where = ["", "", ""]
    at = 0
    for heading in re.finditer(r"<h([2-4])>(.*?)</h\1>", text, re.S):
        yield tuple(where), text[at:heading.start()]
        level = int(heading.group(1)) - 2
        where[level:] = [one_line(plain(heading.group(2)))] + [""] * (2 - level)
        at = heading.end()
    yield tuple(where), text[at:]


def rows(part):
    """The cells of each row of the part's tables, without the header rows."""
    for row in re.findall(r"<tr>\s*(<td>.*?)</tr>", part, re.S):
        yield re.findall(r"<td>(.*?)</td>", row, re.S)


def without_macros(text):
    while True:
        shorter = MACRO.sub("", text, count=1)
        if shorter == text:
            return text
        text = shorter


def take_words(text, words):
    """Takes leading words such as virtual and static off a declaration."""
    found = set()
    while True:
        text = without_macros(text)
        word = re.match(r"(%s)\b\s*" % "|".join(words), text)
        if not word:
            return text, found
        found.add(word.group(1))
        text = text[word.end():]


def split_top(text, separator=","):
    """Splits at separators outside of all brackets."""
    parts, depth, start = [], 0, 0
    for i, c in enumerate(text):
        if c in "<([{":
            depth += 1
        elif c in ">)]}" and not (c == ">" and text[i - 1:i] == "-"):
            depth -= 1
        elif c == separator and depth <= 0:
            parts.append(text[start:i].strip())
            start = i + 1
    parts.append(text[start:].strip())
    return [p for p in parts if p]


def signature(text):
    """A function as the pages write it, in a table cell or in a code block:
    {name, returns, params, const (None: not said), template, static, virtual}. None when it is no function."""
    text = text.strip()
    template = ""
    head = re.match(r"template\s*<", text)
    if head:
        depth, i = 0, text.index("<")
        for i in range(i, len(text)):
            depth += (text[i] == "<") - (text[i] == ">")
            if not depth:
                break
        template, text = one_line(text[:i + 1]), text[i + 1:].strip()
    text = re.sub(r"^U(?:FUNCTION|DELEGATE)\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*", "", text)
    text = re.sub(r"^requires\b[^\n]*\n", "", text)

    # name, then "(" alone on its line, one parameter in each line, ")" - or "()" at once
    with_params = re.match(r"(.*?)\s*\n\s*\(\s*\n(.*)\n\s*\)\s*(const)?\s*[^\n]*$", text, re.S)
    if with_params:
        front, inside, const = with_params.groups()
        params = [one_line(p).rstrip(",").strip() for p in inside.split("\n")]
        params = [p for p in params if p]
        is_const = bool(const)
    else:
        no_params = re.match(r"(.*?)\s*\(\s*\)\s*(const)?\s*$", text, re.S)
        if not no_params:
            return None
        front, const = no_params.groups()
        params, is_const = [], True if const else None
    front = one_line(front)
    front, words = take_words(front, ("virtual", "static"))
    operator = re.search(r"(?:^|[\s*&>])((?:[\w:]+::)?operator\b.*)$", front)
    name = operator or re.search(r"([\w:~]+(?:<[^<>]*>)?)$", front)
    if not name:
        return None
    returns = without_macros(front[:name.start(1)].strip())
    return {"name": one_line(name.group(1)), "returns": returns, "params": params, "const": is_const, "template": template,
            "static": "static" in words, "virtual": "virtual" in words}


def deprecation(where, remark, specifiers):
    """Why not to use it any more; empty when nothing is said."""
    message = re.search(r'DeprecationMessage\s*=\s*"([^"]*)"', specifiers)
    if message:
        return message.group(1)
    if "DeprecatedFunction" in specifiers or "DeprecatedProperty" in specifiers or where.startswith("Deprecated"):
        return one_line(remark)[:200] or "deprecated"
    if re.match(r"\s*(?:\(?DEPRECATED\b|This (?:function|method) (?:is|has been) deprecated)", remark, re.I):
        return one_line(remark)[:200]
    return ""


def links_of(text):
    """Where the page says that a name has its own page: {name: slug}."""
    found = {}
    for slug, name in LINK.findall(text):
        name = one_line(plain(name))
        if name and name not in found:
            found[name] = urllib.parse.unquote(slug)
    return found


def parse(text, slug):
    """A page as plain data: the page of a type, of a function, or of a module."""
    page = {"slug": slug, "name": "", "kind": "", "header": "", "include": "", "syntax": "", "chain": [], "members": [],
            "links": {}, "signatures": []}
    for part in re.findall(r"<tr>\s*<td>(?:<em>)?([\w ]+?)(?:</em>)?</td>\s*<td>(.*?)</td>\s*</tr>", text[:200000], re.S):
        key, value = part[0], one_line(plain(part[1]))
        if key == "Name" and not page["name"]:
            page["name"] = value
        elif key == "Type" and not page["kind"]:
            page["kind"] = value
        elif key == "Header File" and not page["header"]:
            page["header"] = value
        elif key == "Location" and not page["header"]:
            page["header"] = value
        elif key == "Include Path" and not page["include"]:
            page["include"] = re.sub(r'^#include\s*"?|"$', "", value)

    linked = []
    for where, part in sections(text):
        top = where[0]
        if top == "Syntax" and not where[1]:
            code = re.search(r"<pre><code>(.*?)</code></pre>", part, re.S)
            page["syntax"] = plain(code.group(1)) if code else ""
        elif top == "Inheritance Hierarchy":
            # one line for each base class, from the root to this type
            for item in re.findall(r"<li>(.*?)</li>", part, re.S):
                page["chain"].append([[one_line(plain(n)), urllib.parse.unquote(s)] for s, n in LINK.findall(item)])
        elif top in ("Navigation", "Derived Classes", "See Also", "Implements Interfaces"):
            continue
        else:
            _members(page, where, part)
            linked.append(part)
        for code in re.findall(r"<pre><code>(.*?)</code></pre>", part, re.S):
            if top not in ("Syntax", ""):
                found = signature(plain(code))
                if found:
                    page["signatures"].append(found)
    page["links"] = links_of("".join(linked))
    return page


def _members(page, where, part):
    top, second, third = where
    access = "protected" if "Protected" in second else "public"
    for cells in rows(part):
        name = plain(cells[0])
        slug = LINK.search(cells[0])
        member = {"access": access}
        if top in ("Functions", "Constructors", "Destructors", "Operators", "Deprecated Functions", "Overloads"):
            if second == "Class Specializations" or len(cells) < 3:
                continue
            found = signature(name)
            if not found:
                continue
            member.update(found, what="function", include=plain(cells[2]))
            # the function's own page: the last link with the function's name in it
            own = [s for s, n in LINK.findall(cells[0]) if one_line(plain(n)) == found["name"]]
            if own and "/" in own[-1]:
                member["slug"] = urllib.parse.unquote(own[-1])
            if "Static" in second:
                member["static"] = True
            if third.startswith("Overridden from "):
                member["from"] = third[len("Overridden from "):]
            remark, specifiers = plain(cells[1]), plain(cells[3]) if len(cells) > 3 else ""
        elif top in ("Variables", "Constants", "Typedefs", "Deprecated Variables") and len(cells) >= 4:
            member.update(what={"Constants": "constant", "Typedefs": "typedef"}.get(top, "variable"), name=one_line(name),
                          type=one_line(plain(cells[1])), include=plain(cells[3]))
            remark, specifiers = plain(cells[2]), plain(cells[4]) if len(cells) > 4 else ""
        elif top in ("Classes", "Structs", "Interfaces", "Enums") and slug:
            member.update(what="type", kind=top, name=one_line(name), slug=urllib.parse.unquote(slug.group(1)))
            remark = specifiers = ""
        elif top == "Values":
            continue
        else:
            continue
        why = deprecation(top, remark, specifiers)
        if why:
            member["deprecated"] = why
        if specifiers.strip():
            member["specifiers"] = one_line(specifiers)
        page["members"].append(member)
