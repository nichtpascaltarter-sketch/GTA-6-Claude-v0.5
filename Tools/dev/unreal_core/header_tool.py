"""The rules of Unreal's header tool that simple reading can check, and our own X.generated.h files for the compiler."""
import os
import re

from cpp_text import split_param, squeezed
from sources import closing, line_of, split_arguments

TYPE_MACROS = ("UCLASS", "USTRUCT", "UENUM", "UINTERFACE")
MEMBER_MACROS = ("UPROPERTY", "UFUNCTION")
BODIES = r"GENERATED(?:_UCLASS|_USTRUCT|_UINTERFACE|_IINTERFACE)?_BODY(?:_LEGACY)?"
MACROS = re.compile(r"\b(%s|UDELEGATE|%s)\s*\(" % ("|".join(TYPE_MACROS + MEMBER_MACROS), BODIES))

PROPERTY_WORDS = set("""AdvancedDisplay AllowPrivateAccess AssetRegistrySearchable BlueprintAssignable BlueprintAuthorityOnly
BlueprintCallable BlueprintGetter BlueprintReadOnly BlueprintReadWrite BlueprintSetter Category Config DisplayName DuplicateTransient
EditAnywhere EditDefaultsOnly EditFixedSize EditInline EditInstanceOnly Export FieldNotify Getter GlobalConfig Instanced Interp Localized
meta NoClear NonPIEDuplicateTransient NonTransactional NotReplicated Replicated ReplicatedUsing RepRetry SaveGame SerializeText Setter
SimpleDisplay SkipSerialization TextExportTransient Transient Verse VisibleAnywhere VisibleDefaultsOnly VisibleInstanceOnly""".split())
FUNCTION_WORDS = set("""BlueprintAuthorityOnly BlueprintCallable BlueprintCosmetic BlueprintGetter BlueprintImplementableEvent
BlueprintInternalUseOnly BlueprintNativeEvent BlueprintPure BlueprintSetter CallInEditor Category Client CustomThunk DisplayName Exec
FieldNotify meta NetMulticast Reliable SealedEvent Server ServiceRequest ServiceResponse Unreliable Variadic WithValidation""".split())
CLASS_WORDS = set("""Abstract AdvancedClassDisplay AssetRegistrySearchable AutoCollapseCategories AutoExpandCategories Blueprintable
BlueprintType ClassGroup CollapseCategories Config ConfigDoNotCheckDefaults Const ConversionRoot CustomConstructor CustomFieldNotify
CustomThunkTemplates DefaultConfig DefaultToInstanced DependsOn Deprecated DontAutoCollapseCategories DontCollapseCategories
EarlyAccessPreview EditInlineNew EditorConfig Experimental GlobalUserConfig HideCategories HideDropdown HideFunctions Interface Intrinsic
meta MinimalAPI NeedsDeferredDependencyLoading NoExport NonTransient NotBlueprintable NotBlueprintType NotEditInlineNew NotPlaceable
Optional PerObjectConfig PerPlatformConfig Placeable ProjectUserConfig ShowCategories ShowFunctions SparseClassDataTypes Transient
UniversalObjectLocatorFragment Within""".split())
STRUCT_WORDS = set("Atomic BlueprintInternalUseOnly BlueprintInternalUseOnlyHierarchical BlueprintType DisplayName HasDefaults HasNoOpConstructor "
                   "Immutable IsAlwaysAccessible IsCoreType meta NoExport".split())
WORDS = {"UPROPERTY": PROPERTY_WORDS, "UFUNCTION": FUNCTION_WORDS, "UCLASS": CLASS_WORDS, "USTRUCT": STRUCT_WORDS}

NUMBERS = set("bool uint8 uint16 uint32 uint64 int8 int16 int32 int64 int float double".split())
NOT_IN_BLUEPRINTS = {"int8", "int16", "uint16", "uint32", "uint64", "int"}
TEXTS = {"FString", "FName", "FText", "FUtf8String", "FAnsiString"}
# Reflected structs of Core and CoreUObject, which the documentation shows as plain ones.
CORE_STRUCTS = set("""FVector FVector2D FVector4 FVector3f FVector3d FVector2f FVector4f FVector4d FRotator FRotator3f FRotator3d FQuat FQuat4f FQuat4d
FTransform FTransform3f FTransform3d FMatrix FMatrix44f FMatrix44d FPlane FPlane4f FPlane4d FBox FBox3f FBox3d FBox2D FBox2f FSphere FSphere3f
FSphere3d FRay FRay3f FRay3d FBoxSphereBounds FBoxSphereBounds3f FBoxSphereBounds3d FIntPoint FIntRect FIntVector FIntVector2 FIntVector4
FUintPoint FInt32Point FInt64Point FInt64Vector3 FUintVector FColor FLinearColor FGuid FDateTime FTimespan FQualifiedFrameTime FFrameNumber
FFrameTime FFrameRate FTimecode FRandomStream FSoftObjectPath FSoftClassPath FPrimaryAssetId FPrimaryAssetType FTopLevelAssetPath
FFallbackStruct FFloatRange FDoubleRange FInt32Range FFloatInterval FInt32Interval FFloatRangeBound FInt32RangeBound FInterpCurveFloat
FInterpCurveVector FInterpCurveVector2D FInterpCurveQuat FInterpCurveLinearColor FInterpCurvePointFloat FInterpCurvePointVector
FTwoVectors FOrientedBox FPolyglotTextData FAssetData FAssetBundleData FTestUninitializedScriptStructMembersTest""".split())
OF_ONE_OBJECT = {"TObjectPtr", "TSubclassOf", "TWeakObjectPtr", "TSoftObjectPtr", "TSoftClassPtr", "TLazyObjectPtr", "TScriptInterface"}
CONTAINERS = {"TArray", "TSet", "TMap", "TOptional"}


class Problem:
    """A line for the output; kind is error, note or unchecked."""

    def __init__(self, path, line, text, kind="error"):
        self.path, self.line, self.text, self.kind = path, line, text, kind

    def key(self):
        return self.path, self.line, self.text


class Member:
    def __init__(self, macro, line, words, declaration, access, condition):
        self.macro, self.line, self.words, self.access, self.condition = macro, line, words, access, condition
        self.declaration = declaration
        self.name = self.type = self.returns = ""
        self.params = []
        self.is_const = self.is_static = self.is_virtual = self.is_override = False


class Reflected:
    """A class, struct, enum or interface that the header tool sees."""

    def __init__(self, macro, file, line, words):
        self.macro, self.file, self.line, self.words = macro, file, line, words
        self.name, self.bases, self.body, self.start = "", [], "", 0
        self.under = None           # the type of an enum's values
        self.bodies = []            # lines with GENERATED_BODY
        self.members = []
        self.has_constructor = False
        self.api = ""

    def engine_name(self):
        return self.name[1:] if re.match(r"[UAFI][A-Z]", self.name) else self.name


def words_of(text):
    """{specifier: its value} of what stands in the brackets of a macro."""
    found = {}
    for part in split_arguments(text):
        name, _, value = part.partition("=")
        found[name.strip()] = value.strip()
    return found


def conditions(plain):
    """For each line the #if that it stands in: a list of (condition, line)."""
    stack, lines = [], []
    for number, line in enumerate(plain.split("\n"), 1):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", line)
        if m and m.group(1).startswith("if"):
            text = m.group(2).strip()
            stack.append((text if m.group(1) == "if" else m.group(1) + " " + text, number))
        elif m and m.group(1) in ("elif", "else") and stack:
            stack[-1] = (m.group(1) + " of " + stack[-1][0], number)
        elif m and stack:
            stack.pop()
        lines.append(list(stack))
    return lines


def read(file):
    """[Reflected], [Problem] of one of our files."""
    plain, found, problems = file.plain, [], []
    # defined macros are no uses of them
    plain = re.sub(r"^[ \t]*#[ \t]*define\b(?:[^\n\\]|\\.|\\\n)*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), plain, flags=re.M | re.S)
    around = conditions(plain)
    spans = []
    for m in MACROS.finditer(plain):
        macro, line = m.group(1), line_of(plain, m.start())
        end = closing(plain, m.end() - 1)
        inside = words_of(plain[m.end():end])
        if macro in TYPE_MACROS:
            t = Reflected(macro, file, line, inside)
            t.condition = around[line - 1]
            head = re.compile(r"\s*(?:enum\s+(?:class\s+|struct\s+)?(?:alignas\s*\([^)]*\)\s*)?(\w+)\s*(?::\s*([\w:]+))?\s*\{|"
                              r"namespace\s+(\w+)\s*\{|"
                              r"(?:class|struct)\s+(?:UE_DEPRECATED\s*\([^)]*\)\s*)?(?:(\w+_API)\s+)?(?:alignas\s*\([^)]*\)\s*)?(\w+)\s*(?:final\s*)?"
                              r"(?::([^{;]*))?\{)").match(plain, end + 1)
            if not head:
                problems.append(Problem(file.path, line, "no definition follows this %s" % macro))
                continue
            t.name = head.group(1) or head.group(3) or head.group(5)
            t.under = head.group(2)
            t.api = head.group(4) or ""
            t.bases = [re.sub(r"\b(?:public|protected|private|virtual)\b", "", b).strip() for b in split_arguments(head.group(6) or "")]
            t.start = head.end()
            stop = closing(plain, head.end() - 1)
            t.body = plain[head.end():stop]
            t.is_struct_word = bool(re.match(r"\s*struct\b", plain[end + 1:]))
            t.name_line = line_of(plain, head.start(1) if head.group(1) else head.start(3) if head.group(3) else head.start(5))
            found.append(t)
            spans.append((head.end(), stop, t))
            if macro == "UINTERFACE":
                other = re.compile(r"\bclass\s+(?:(\w+_API)\s+)?(I%s)\b[^{;]*\{" % re.escape(t.name[1:])).search(plain, stop)
                if other:
                    i = Reflected("IINTERFACE", file, line_of(plain, other.start()), {})
                    i.name, i.start, i.condition, i.name_line = other.group(2), other.end(), t.condition, line_of(plain, other.start())
                    end_i = closing(plain, other.end() - 1)
                    i.body = plain[other.end():end_i]
                    i.is_struct_word = False
                    found.append(i)
                    spans.append((other.end(), end_i, i))
                else:
                    problems.append(Problem(file.path, line, "the class I%s must follow the UINTERFACE %s" % (t.name[1:], t.name)))
            continue
        owner = [t for a, b, t in spans if a <= m.start() < b]
        if macro == "UDELEGATE":
            continue
        if re.fullmatch(BODIES, macro):
            if owner:
                owner[-1].bodies.append((line, macro))
            else:
                problems.append(Problem(file.path, line, "%s() outside of a UCLASS, USTRUCT or UINTERFACE" % macro))
            continue
        if not owner:
            problems.append(Problem(file.path, line, "%s outside of a UCLASS, USTRUCT or UINTERFACE" % macro))
            continue
        t = owner[-1]
        member = declaration(plain, end + 1, macro)
        if not member:
            problems.append(Problem(file.path, line, "no declaration follows this %s" % macro))
            continue
        member.line, member.words = line, inside
        member.access = access_at(plain, t, m.start())
        member.condition = around[line - 1]
        member.type_name = t.name
        t.members.append(member)
    for t in found:
        t.has_constructor = bool(re.search(r"(?<![~\w:])%s\s*\(" % re.escape(t.name), t.body))
    return found, problems


def access_at(plain, t, position):
    """public, protected or private at a place in a class."""
    access = "public" if t.is_struct_word else "private"
    depth = 0
    for m in re.finditer(r"[{}()]|\b(public|protected|private)\s*:(?!:)|\b(%s)\s*\(" % BODIES, plain[t.start:position]):
        if m.group(1):
            if not depth:
                access = m.group(1)
        elif m.group(2):
            if t.macro != "USTRUCT":
                access = "public" if m.group(2) == "GENERATED_UCLASS_BODY" else "private" if t.macro == "UCLASS" else access
            depth += 1
        else:
            depth += 1 if m.group(0) in "{(" else -1
    return access


def declaration(plain, start, macro):
    """The variable or function that stands behind a macro."""
    end = start
    depth = 0
    while end < len(plain):
        c = plain[end]
        if c in "([{":
            if c == "{" and not depth:
                break
            depth += 1
        elif c in ")]}":
            depth -= 1
            if depth < 0:
                break
        elif c == ";" and not depth:
            break
        end += 1
    text = " ".join(re.sub(r"UMETA\s*\([^()]*\)|UE_DEPRECATED\s*\([^()]*\)", " ", plain[start:end]).split())
    text = re.sub(r"\bUPARAM\s*\((?:[^()]|\([^()]*\))*\)", "", text)
    member = Member(macro, 0, {}, text, "", [])
    member.where = start
    member.has_body = end < len(plain) and plain[end] == "{" and macro == "UFUNCTION"
    if macro == "UPROPERTY":
        text = re.split(r"(?<![=<>!])=(?!=)", text)[0].strip()
        bits = re.match(r"(.*\w)\s*:\s*\d+$", text)
        text = bits.group(1) if bits else text
        member.type, member.name, member.array = split_param(text)
        return member if member.name else None
    call = re.match(r"(.*?)\b(\w+)\s*\((.*)\)\s*([\w\s=]*)$", text)
    if not call:
        return None
    front, member.name, inside, back = call.groups()
    front = re.sub(r"\b(?:FORCEINLINE|FORCENOINLINE|inline|\w+_API)\b", "", front)
    member.is_static = bool(re.search(r"\bstatic\b", front))
    member.is_virtual = bool(re.search(r"\bvirtual\b", front))
    member.is_const = bool(re.search(r"\bconst\b", back))
    member.is_override = bool(re.search(r"\boverride\b", back))
    member.returns = " ".join(re.sub(r"\b(?:static|virtual)\b", "", front).split())
    member.params = [split_param(re.split(r"(?<![=<>!])=(?!=)", p)[0].strip()) for p in split_arguments(inside) if p.strip() != "void"]
    return member


class HeaderTool:
    """Checks all our headers together."""

    def __init__(self, files, kind_of):
        self.files = files
        self.kind_of = kind_of          # a name -> what the engine has under it: class, struct, plain struct, enum, delegate or None
        self.types = []
        self.problems = []
        self.by_file = {}
        for file in files:
            types, problems = read(file)
            self.types += types
            self.by_file[file.path] = types
            self.problems += problems
        self.own = {t.name: t for t in self.types}
        self.delegates = set()
        for file in files:
            self.delegates.update(re.findall(r"\bDECLARE_DYNAMIC_(?:MULTICAST_)?(?:SPARSE_)?DELEGATE\w*\s*\(\s*(\w+)", file.plain))
            for ret, name in re.findall(r"\bDECLARE_DYNAMIC_DELEGATE_RetVal\w*\s*\(\s*([^,]+),\s*(\w+)", file.plain):
                self.delegates.add(name)

    def error(self, path, line, text):
        self.problems.append(Problem(path, line, text))

    def check(self):
        self._files()
        self._names()
        for t in self.types:
            self._type(t)
            for member in t.members:
                self._member(t, member)
        return self.problems

    # ---- files

    def _files(self):
        seen = {}
        for file in self.files:
            types = self.by_file[file.path]
            name = os.path.basename(file.path)
            generated = [(line, path) for line, path, _ in file.includes if path.endswith(".generated.h")]
            if not file.is_header:
                for t in types:
                    if t.macro != "IINTERFACE":
                        self.error(file.path, t.line, "%s in a .cpp file: the header tool reads headers only" % t.macro)
                continue
            if name in seen:
                self.error(file.path, 1, "the header tool wants different file names: there is also %s" % seen[name])
            seen.setdefault(name, file.path)
            wanted = re.sub(r"\.\w+$", "", name) + ".generated.h"
            delegates = re.search(r"\bUDELEGATE\s*\(|\bDECLARE_DYNAMIC_\w*DELEGATE\w*\s*\(", file.plain)
            if not types and not delegates:
                for line, path in generated:
                    self.error(file.path, line, "%s will not exist: this header has no UCLASS, USTRUCT or UENUM" % path)
                continue
            if not generated:
                if types:
                    self.error(file.path, types[0].line, '#include "%s" is missing' % wanted)
                continue
            line, path = generated[-1]
            if path != wanted:
                self.error(file.path, line, '#include "%s" must be "%s"' % (path, wanted))
            for other, _ in generated[:-1]:
                self.error(file.path, other, "more than one .generated.h")
            behind = [i for i in file.includes if i[0] > line]
            if behind:
                self.error(file.path, line, '#include "%s" must be the last include; "%s" stands behind it' % (path, behind[0][1]))
            first = min([t.line for t in types] or [line])
            if first < line:
                self.error(file.path, line, '#include "%s" must stand before the first UCLASS, USTRUCT or UENUM' % path)

    def _names(self):
        seen = {}
        for t in self.types:
            if t.macro == "IINTERFACE":
                continue
            name = t.engine_name()
            if name in seen:
                other = seen[name]
                self.error(t.file.path, t.name_line, "%s and %s (%s:%d) have the same name for the header tool: %s" % (
                    t.name, other.name, os.path.basename(other.file.path), other.name_line, name))
            elif self.kind_of(t.name):
                self.error(t.file.path, t.name_line, "the engine has a type %s already" % t.name)
            seen.setdefault(name, t)

    # ---- types

    def is_actor(self, name, depth=0):
        if name == "AActor":
            return True
        t = self.own.get(name)
        if t and depth < 50:
            return any(self.is_actor(b, depth + 1) for b in t.bases)
        return bool(re.match(r"A[A-Z]", name))

    def _type(self, t):
        path = t.file.path
        for text, line in t.condition:
            if not self._allowed(text):
                self.error(path, t.line, "%s inside of #if %s: the header tool does not allow it" % (t.macro, text))
        if t.macro in WORDS:
            for word in t.words:
                if word and word.lower() not in {w.lower() for w in WORDS[t.macro]}:
                    self.error(path, t.line, "%s does not know the specifier %s" % (t.macro, word))
        if t.macro == "UENUM":
            blueprint = any(w.lower() == "blueprinttype" for w in t.words)
            if blueprint and t.under != "uint8":
                self.error(path, t.name_line, "the values of a UENUM(BlueprintType) must be uint8: enum class %s : uint8" % t.name)
            return
        if not t.bodies:
            self.error(path, t.name_line, "GENERATED_BODY() is missing in %s" % t.name)
        elif len(t.bodies) > 1:
            self.error(path, t.bodies[1][0], "more than one GENERATED_BODY() in %s" % t.name)
        if t.macro == "UCLASS":
            wanted = "A" if any(self.is_actor(b) for b in t.bases) else "U"
            if not re.match(wanted + r"[A-Z0-9]", t.name):
                bare = t.name[1:] if re.match(r"[UAFTEIS][A-Z]", t.name) else t.name
                self.error(path, t.name_line, "the class %s must be named %s%s" % (t.name, wanted, bare))
            if not t.bases:
                self.error(path, t.name_line, "the class %s must come from UObject or one of its classes" % t.name)
        elif t.macro == "USTRUCT" and not re.match(r"F[A-Z0-9]", t.name):
            self.error(path, t.name_line, "the struct %s must be named F%s" % (t.name, t.name[1:] if re.match(r"[UAST][A-Z]", t.name) else t.name))
        elif t.macro == "UINTERFACE" and not re.match(r"U[A-Z0-9]", t.name):
            self.error(path, t.name_line, "the interface class %s must be named U%s" % (t.name, t.name))
        self._replication(t)
        # one name for each UFUNCTION
        seen = {}
        for m in t.members:
            if m.name in seen:
                self.error(path, m.line, "%s::%s is there twice; the header tool knows no overloads" % (t.name, m.name))
            seen[m.name] = m

    def _replication(self, t):
        replicated = [m for m in t.members if m.macro == "UPROPERTY" and ("Replicated" in m.words or "ReplicatedUsing" in m.words)]
        if replicated and "GetLifetimeReplicatedProps" not in t.body:
            self.error(t.file.path, replicated[0].line, "%s has replicated members and must declare GetLifetimeReplicatedProps" % t.name)
        functions = {m.name for m in t.members if m.macro == "UFUNCTION"}
        for m in replicated:
            called = m.words.get("ReplicatedUsing", "")
            if called and called not in functions and re.search(r"\b%s\s*\(" % re.escape(called), t.body):
                self.error(t.file.path, m.line, "ReplicatedUsing=%s: this function must be a UFUNCTION" % called)

    def _allowed(self, text, *more):
        """The conditions that the header tool lets pass."""
        names = {"WITH_EDITORONLY_DATA", "WITH_VERSE_VM", "WITH_VERSE_COMPILER"} | set(more)
        return text.strip("() ") in names or text.startswith("ifndef ")

    # ---- members

    def _member(self, t, m):
        path, words = t.file.path, {w.lower(): v for w, v in m.words.items()}
        for text, line in m.condition:
            if m.macro == "UPROPERTY" and not self._allowed(text):
                self.error(path, m.line, "UPROPERTY inside of #if %s: only WITH_EDITORONLY_DATA is allowed" % text)
            elif m.macro == "UFUNCTION" and not self._allowed(text, "WITH_EDITOR"):
                self.error(path, m.line, "UFUNCTION inside of #if %s: only WITH_EDITOR is allowed" % text)
        known = {w.lower() for w in WORDS[m.macro]}
        for word in m.words:
            if word and word.lower() not in known:
                self.error(path, m.line, "%s does not know the specifier %s" % (m.macro, word))
        meta = {w.split("=")[0].strip().lower() for w in split_arguments(words.get("meta", "").strip().strip("()"))}
        if m.macro == "UPROPERTY":
            self._property(t, m, words, meta)
        else:
            self._function(t, m, words)

    def _property(self, t, m, words, meta):
        path = t.file.path
        for word in ("BlueprintReadWrite", "BlueprintReadOnly"):
            if word.lower() in words and m.access == "private" and "allowprivateaccess" not in meta:
                self.error(path, m.line, '%s on the private member %s needs meta = (AllowPrivateAccess = "true")' % (word, m.name))
        if re.search(r"\bstatic\b", m.type):
            self.error(path, m.line, "a static member cannot be a UPROPERTY: %s" % m.name)
            return
        blueprint = any(w in words for w in ("blueprintreadwrite", "blueprintreadonly"))
        why = self.type_problem(re.sub(r"\bmutable\b", "", m.type), "property", blueprint)
        if why:
            self.error(path, m.line, "UPROPERTY %s: %s" % (m.name, why))
        if "blueprintassignable" in words and self._what(m.type.strip()) not in ("delegate", None):
            self.error(path, m.line, "BlueprintAssignable on %s, which is no dynamic multicast delegate" % m.name)

    def _function(self, t, m, words):
        path = t.file.path
        if t.macro == "USTRUCT":
            self.error(path, m.line, "UFUNCTION %s in a USTRUCT: only classes can have them" % m.name)
            return
        if re.search(r"\btemplate\b", m.returns):
            self.error(path, m.line, "UFUNCTION %s: a template cannot be a UFUNCTION" % m.name)
            return
        blueprint = [w for w in ("blueprintcallable", "blueprintpure", "blueprintimplementableevent", "blueprintnativeevent") if w in words]
        remote = [w for w in ("server", "client", "netmulticast") if w in words]
        for kind, name in [(m.returns, "its return type")] + [(p[0], p[1] or "a parameter") for p in m.params]:
            if kind == "void":
                continue
            why = self.type_problem(kind, "parameter", bool(blueprint))
            if why:
                self.error(path, m.line, "UFUNCTION %s: %s: %s" % (m.name, name, why))
        if m.returns == "":
            self.error(path, m.line, "UFUNCTION %s has no return type" % m.name)
        out = [p for p in m.params if squeezed(p[0]).endswith("&") and not re.search(r"\bconst\b", p[0])]
        if "blueprintpure" in words and words["blueprintpure"].lower() != "false" and m.returns == "void" and not out:
            self.error(path, m.line, "BlueprintPure on %s, which gives nothing back" % m.name)
        if m.access == "private" and ("blueprintimplementableevent" in words or "blueprintnativeevent" in words):
            self.error(path, m.line, "a Blueprint event cannot be private: %s" % m.name)
        if remote:
            if not ("reliable" in words or "unreliable" in words):
                self.error(path, m.line, "%s: a function for the network needs Reliable or Unreliable" % m.name)
            if m.returns != "void":
                self.error(path, m.line, "%s: a function for the network cannot give a value back" % m.name)

    # ---- types of members

    def _what(self, name):
        if name in self.own:
            return {"UCLASS": "class", "USTRUCT": "struct", "UENUM": "enum", "UINTERFACE": "class", "IINTERFACE": "interface"}[self.own[name].macro]
        if name in self.delegates:
            return "delegate"
        if name in CORE_STRUCTS:
            return "struct"
        return self.kind_of(name)

    def type_problem(self, text, place, blueprint, inside=""):
        """Why the header tool does not take this type; None when it does."""
        text = squeezed(re.sub(r"\b(?:struct|class|enum|typename)\s+", "", text))
        if place == "parameter" and not inside:
            text = re.sub(r"&$", "", re.sub(r"\bconst\b", "", text).strip()).strip()
            if text.endswith("&"):
                return "the header tool does not know references with &&"
        elif re.match(r"const\b", text) and not text.endswith("*"):
            return "a const member cannot be a UPROPERTY"
        text = re.sub(r"\bconst\b", "", text).strip().replace(" *", "*")
        if text.startswith("std::"):
            return "the header tool does not know %s; use a type of the engine" % text
        if "::" in text.split("<")[0]:
            space, name = text.split("<")[0].rsplit("::", 1)
            if re.match(r"E[A-Z]\w*$", space) and name == "Type":
                return "an enum in a namespace needs TEnumAsByte<%s>" % text if place == "property" and not inside else None
            return "the header tool does not know %s; only UCLASS, USTRUCT and UENUM types without a namespace" % text
        if text.endswith("&"):
            return "a reference cannot be a UPROPERTY"
        if text.endswith("*"):
            name = text[:-1]
            if name.endswith("*"):
                return "the header tool does not know pointers to pointers"
            what = self._what(name)
            if what == "class" or what is None and re.match(r"[UA][A-Z]", name):
                if place == "property":
                    return "a raw pointer; use TObjectPtr<%s>" % name
                return None
            return "a pointer to %s: the header tool takes pointers to UObjects only" % name
        template = re.match(r"(\w+)<(.*)>$", text)
        if template:
            return self._template_problem(template.group(1), split_types(template.group(2)), place, blueprint, inside)
        if text in NUMBERS:
            if blueprint and text in NOT_IN_BLUEPRINTS:
                return "Blueprints do not know %s; use int32, int64, uint8 or float" % text
            return None
        if text in TEXTS:
            return None
        what = self._what(text)
        if what in ("struct", "enum", "delegate"):
            return None
        if what in ("class", "interface"):
            return "an object cannot be held by value; use TObjectPtr<%s>" % text if what == "class" else "use TScriptInterface<%s>" % text
        if what == "plain struct":
            return "%s is no USTRUCT" % text
        if what == "plain enum":
            return None
        return "the header tool does not know the type %s" % text

    def _template_problem(self, name, arguments, place, blueprint, inside):
        if name in OF_ONE_OBJECT:
            if name == "TObjectPtr" and place == "parameter":
                return "a UFUNCTION takes and gives %s*, not a TObjectPtr" % arguments[0]
            what = self._what(arguments[0]) if arguments else None
            if name == "TScriptInterface":
                return None if what in ("interface", "class", None) else "%s is no interface" % arguments[0]
            if what in ("struct", "enum", "plain struct", "delegate") or not arguments or arguments[0].endswith("*"):
                return "%s<%s>: this is for UObject classes only" % (name, ", ".join(arguments))
            return None
        if name == "TEnumAsByte":
            return None
        if name in CONTAINERS:
            if inside:
                return "containers in containers: put the inner %s into a USTRUCT" % name
            for argument in arguments[:2]:
                why = self.type_problem(argument, place, blueprint, inside=name)
                if why:
                    return why
            return None
        return "the header tool does not know %s<>" % name


def split_types(text):
    parts, depth, start = [], 0, 0
    for i, c in enumerate(text):
        depth += (c in "<(") - (c in ">)")
        if c == "," and not depth:
            parts.append(text[start:i].strip())
            start = i + 1
    return parts + [text[start:].strip()]


# ---- X.generated.h

def generated(file, types):
    """The text of our own X.generated.h: what GENERATED_BODY() stands for in each class."""
    name = re.sub(r"\W", "_", os.path.basename(file.path).rsplit(".", 1)[0])
    out = ["#undef UNREAL_FILE", "#define UNREAL_FILE " + name]
    for t in types:
        for line, macro in t.bodies:
            parts = []
            if t.macro == "UCLASS" or t.macro == "UINTERFACE":
                base = t.bases[0] if t.bases else "UObject"
                parts = ["public:", "typedef %s Super;" % base, "typedef %s ThisClass;" % t.name, "static UClass* StaticClass();",
                         "%s(const %s&) = delete;" % (t.name, t.name), "%s& operator=(const %s&) = delete;" % (t.name, t.name)]
                if not t.has_constructor:
                    parts.append("%s(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());" % t.name)
                parts += events(t) + ["private:"]
            elif t.macro == "IINTERFACE":
                parts = ["public:", "typedef U%s UClassType;" % t.name[1:], "typedef %s ThisClass;" % t.name] + events(t, True) + ["public:"]
            else:
                parts = ["static UScriptStruct* StaticStruct();"]
                if t.bases:
                    parts.append("typedef %s Super;" % t.bases[0])
            out.append("#define UnrealBody_%s_%d %s" % (name, line, " ".join(parts)))
    return "\n".join(out) + "\n"


def events(t, interface=False):
    """The functions that the header tool declares besides a UFUNCTION."""
    parts = []
    for m in t.members:
        words = {w.lower() for w in m.words}
        params = ", ".join(" ".join(p[:2]) + p[2] for p in m.params)
        const = " const" if m.is_const else ""
        if words & {"blueprintnativeevent", "server", "client", "netmulticast"}:
            if not re.search(r"\b%s_Implementation\s*\(" % m.name, t.body):
                parts.append("virtual %s %s_Implementation(%s)%s;" % (m.returns, m.name, params, const))
            if "withvalidation" in words and not re.search(r"\b%s_Validate\s*\(" % m.name, t.body):
                parts.append("virtual bool %s_Validate(%s);" % (m.name, params))
        if interface and words & {"blueprintnativeevent", "blueprintimplementableevent"}:
            parts.append("static %s Execute_%s(%s);" % (m.returns, m.name, ", ".join(
                ["%sUObject* Object" % ("const " if m.is_const else "")] + ([params] if params else []))))
    return parts
