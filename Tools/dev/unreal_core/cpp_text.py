"""Small tools for pieces of C++ declarations: which types they name, and where a parameter's name stands."""
import re

# Words that need no declaration, and words that are part of a type but name nothing.
BUILTIN = set("""void bool char short int long float double signed unsigned wchar_t char8_t char16_t char32_t auto decltype const volatile
struct class enum union typename template operator noexcept sizeof this nullptr true false typedef using static inline constexpr
__restrict __VA_ARGS__ size_t uint8_t int32_t uint32_t int64_t uint64_t ptrdiff_t""".split())
ELABORATED = {"const", "volatile", "struct", "class", "enum", "union", "typename", "template"}

# Templates that hold their type by pointer: a declared type is enough for them.
BY_POINTER = re.compile(r"^(?:TObjectPtr|TNotNull|TSubclassOf|TWeakObjectPtr|TSoftObjectPtr|TSoftClassPtr|TLazyObjectPtr|TStrongObjectPtr|"
                        r"TScriptInterface|TSharedPtr|TSharedRef|TWeakPtr|TUniquePtr|TRefCountPtr|TFunction|TFunctionRef|TUniqueFunction|"
                        r"TDelegate|TMulticastDelegate|T(?:Base|Multicast|BaseMulticast)Delegate_\w+|TSharedFromThis|TFuture|TPromise)$")
TOKENS = re.compile(r"[A-Za-z_]\w*(?:\s*::\s*(?:template\s+)?~?[A-Za-z_]\w*)*|::|&&|\.\.\.|[^\sA-Za-z_]")


def uses(text):
    """[(name, is the whole type needed)] for the types in a piece of a declaration without a parameter's name."""
    tokens = TOKENS.findall(text)
    found, around = [], []
    for i, token in enumerate(tokens):
        if token == "<":
            around.append(re.sub(r"\s", "", tokens[i - 1]) if i else "")
        elif token == ">" and around:
            around.pop()
        elif re.match(r"[A-Za-z_]", token):
            name = re.sub(r"\s*::\s*(?:template\s+)?", "::", token)
            if name in ELABORATED:
                continue
            after = i + 1
            if after < len(tokens) and tokens[after] == "<":
                depth = 0
                while after < len(tokens):
                    depth += (tokens[after] == "<") - (tokens[after] == ">")
                    after += 1
                    if not depth:
                        break
            while after < len(tokens) and tokens[after] in ("const", "volatile"):
                after += 1
            pointed = after < len(tokens) and tokens[after] in ("*", "&", "&&")
            found.append((name, not pointed and not any(BY_POINTER.match(a.split("::")[-1]) for a in around)))
    return found


def split_param(text):
    """(type, name, what stands behind the name) of a parameter; the name is empty when it has none."""
    pointer = re.match(r"(.*\(\s*(?:[\w:]+::)?[*&]+\s*(?:const\s+)?)(\w*)(\s*\)\s*(?:\(.*|\[.*))$", text, re.S)
    if pointer:
        return pointer.group(1) + pointer.group(3), pointer.group(2), ""
    named = re.match(r"(.*[\s*&>\]])(\w+)((?:\s*\[[^\]]*\])*)$", text, re.S)
    if named and named.group(2) not in BUILTIN:
        rest = [w for w in re.findall(r"[A-Za-z_]\w*", named.group(1)) if w not in ELABORATED and w != "__restrict"]
        if rest:
            return named.group(1).strip(), named.group(2), named.group(3)
    return text, "", ""


def squeezed(text):
    """The same text without the spaces that mean nothing, to compare two of them."""
    text = re.sub(r"\s+", " ", text).strip()
    return re.sub(r" ?([^\w ]) ?", r"\1", text)


def can_be_left_out(kind):
    """May a parameter of this type have a default? Not a reference that the function writes to."""
    kind = squeezed(kind)
    return not (kind.endswith("&") and not kind.endswith("&&") and not re.search(r"\bconst&$|^const\b", kind))
