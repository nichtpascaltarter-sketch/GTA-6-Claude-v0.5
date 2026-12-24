#include "bl/json.h"
#include <bit>
#include <charconv>
#include <iterator>
#include <system_error>

namespace bl {

static_assert(sizeof(void*) != 8 || sizeof(Json) == 16, "a value stays small: map data has millions of them");

namespace {
constexpr std::size_t kNumbersOnALine = 16;   // a 4 x 4 matrix

// The length of the UTF-8 character at `at` (at < end), 0 when it is broken. The Unicode Standard, table 3-7: only the
// shortest form, no surrogates, nothing above U+10FFFF.
std::size_t utf8Length(const char* at, const char* end) {
    const auto byte = [&](std::ptrdiff_t i) { return end - at > i ? static_cast<u32>(static_cast<u8>(at[i])) : 0u; };
    const auto goesOn = [&](std::ptrdiff_t i) { return (byte(i) & 0xC0u) == 0x80u; };
    const u32 a = byte(0), b = byte(1);
    if (a < 0x80) return 1;
    if (a >= 0xC2 && a <= 0xDF) return goesOn(1) ? 2 : 0;
    if (a >= 0xE0 && a <= 0xEF) return goesOn(1) && goesOn(2) && !(a == 0xE0 && b < 0xA0) && !(a == 0xED && b > 0x9F) ? 3 : 0;
    if (a < 0xF0 || a > 0xF4 || (a == 0xF0 && b < 0x90) || (a == 0xF4 && b > 0x8F)) return 0;
    return goesOn(1) && goesOn(2) && goesOn(3) ? 4 : 0;
}

void addUtf8(std::string& out, u32 code) {
    const auto add = [&](u32 byte) { out += static_cast<char>(static_cast<u8>(byte)); };
    if (code < 0x80) return add(code);
    if (code < 0x800) {
        add(0xC0 | (code >> 6));
    } else if (code < 0x10000) {
        add(0xE0 | (code >> 12));
        add(0x80 | ((code >> 6) & 0x3F));
    } else {
        add(0xF0 | (code >> 18));
        add(0x80 | ((code >> 12) & 0x3F));
        add(0x80 | ((code >> 6) & 0x3F));
    }
    add(0x80 | (code & 0x3F));
}

std::string hexText(u32 v, int digits) {
    std::string s;
    for (int i = digits - 1; i >= 0; i--) s += "0123456789ABCDEF"[(v >> (4 * i)) & 0xF];
    return s;
}

// Works with a compiler's "fast math" too, which may take v == v for granted
bool isFinite(double v) { return (std::bit_cast<u64>(v) & 0x7FF0000000000000ull) != 0x7FF0000000000000ull; }

void addNumber(std::string& out, double v) {
    if (!isFinite(v)) {
        out += "null";
        return;
    }
    const double size = std::fabs(v);
    const auto format = v == 0.0 || (size >= 1e-4 && size < 1e16) ? std::chars_format::fixed : std::chars_format::scientific;
    std::array<char, 40> text{};
    out.append(text.data(), std::to_chars(text.data(), text.data() + text.size(), v, format).ptr);
}

void addString(std::string& out, std::string_view s) {
    out += '"';
    const char *at = s.data(), *end = at + s.size(), *run = at;
    while (at != end) {
        const u8 c = static_cast<u8>(*at);
        const std::size_t n = c < 0x80 ? 1 : utf8Length(at, end);
        if (c >= 0x20 && c != '"' && c != '\\' && n > 0) {
            at += n;
            continue;
        }
        out.append(run, at);
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c < 0x20 ? "\\u" + hexText(c, 4) : "\xEF\xBF\xBD"; break;
        }
        run = ++at;
    }
    out.append(run, end);
    out += '"';
}

void addValue(std::string& out, const Json& v, i32 indent, i32 level) {
    const auto newLine = [&](i32 l) {
        out += '\n';
        out.append(static_cast<std::size_t>(indent) * static_cast<std::size_t>(l), ' ');
    };
    switch (v.type()) {
        case Json::Type::Null: out += "null"; break;
        case Json::Type::Bool: out += v.truth() ? "true" : "false"; break;
        case Json::Type::Number: addNumber(out, v.number()); break;
        case Json::Type::String: addString(out, v.string()); break;
        case Json::Type::Array: {
            const Json::Array& items = v.items();
            const auto isNumber = [](const Json& i) { return i.isNumber(); };
            const bool numbers = items.size() <= kNumbersOnALine && std::all_of(items.begin(), items.end(), isNumber);
            const bool lines = indent > 0 && !numbers;
            out += '[';
            bool first = true;
            for (const Json& i : items) {
                if (!first) out += numbers && indent > 0 ? ", " : ",";
                if (lines) newLine(level + 1);
                addValue(out, i, indent, level + 1);
                first = false;
            }
            if (lines) newLine(level);
            out += ']';
            break;
        }
        case Json::Type::Object: {
            const bool lines = indent > 0 && !v.members().empty();
            out += '{';
            bool first = true;
            for (const Json::Member& m : v.members()) {
                if (!first) out += ',';
                if (lines) newLine(level + 1);
                addString(out, m.key);
                out += indent > 0 ? ": " : ":";
                addValue(out, m.value, indent, level + 1);
                first = false;
            }
            if (lines) newLine(level);
            out += '}';
            break;
        }
    }
}

// ---- for error texts
std::string numberText(double v) {
    std::string s;
    addNumber(s, v);
    return s;
}
// In quotes, the start of a long one
std::string quoted(std::string_view s) {
    constexpr std::size_t most = 40;   // bytes
    std::string r;
    if (s.size() <= most) {
        addString(r, s);
        return r;
    }
    std::size_t n = most;
    while (n > 0 && (static_cast<u8>(s[n]) & 0xC0) == 0x80) n--;   // not in the middle of a character
    addString(r, s.substr(0, n));
    return r + "...";
}
std::string describe(const Json& v) {
    switch (v.type()) {
        case Json::Type::Bool: return v.truth() ? "true" : "false";
        case Json::Type::Number: return "the number " + numberText(v.number());
        case Json::Type::String: return "the string " + quoted(v.string());
        case Json::Type::Array: return "an array";
        case Json::Type::Object: return "an object";
        default: return "null";
    }
}

// Characters that stand for themselves in a string: ASCII but quotes, backslashes and control characters
constexpr std::array<bool, 256> kPlain = [] {
    std::array<bool, 256> t{};
    for (std::size_t c = 0x20; c < 0x80; c++) t[c] = c != '"' && c != '\\';
    return t;
}();
// The powers of ten that a double holds exactly
constexpr std::array<double, 23> kPowersOfTen = {1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
                                                 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
bool isDigit(char c) { return c >= '0' && c <= '9'; }
}  // namespace

// ---- Json ---------------------------------------------------------------------------------------------------------------

Json::Json(std::string text) : type_(Type::String) { payload_.string = new std::string(std::move(text)); }
Json Json::array(Array list) {
    Json j;
    j.payload_.array = new Array(std::move(list));
    j.type_ = Type::Array;
    return j;
}
Json Json::object(Object list) {
    Json j;
    j.payload_.object = new Object(std::move(list));
    j.type_ = Type::Object;
    return j;
}
Json Json::object() { return object(Object()); }

Json::Json(const Json& other) : payload_(other.payload_), line_(other.line_), column_(other.column_), type_(other.type_) {
    if (type_ == Type::String) payload_.string = new std::string(*other.payload_.string);
    else if (type_ == Type::Array) payload_.array = new Array(*other.payload_.array);
    else if (type_ == Type::Object) payload_.object = new Object(*other.payload_.object);
}
void Json::release() {
    if (type_ == Type::String) delete payload_.string;
    else if (type_ == Type::Array) delete payload_.array;
    else if (type_ == Type::Object) delete payload_.object;
}

const std::string& Json::string() const {
    static const std::string none;
    return type_ == Type::String ? *payload_.string : none;
}
const Json::Array& Json::items() const {
    static const Array none;
    return type_ == Type::Array ? *payload_.array : none;
}
const Json::Object& Json::members() const {
    static const Object none;
    return type_ == Type::Object ? *payload_.object : none;
}
const Json* Json::find(std::string_view key) const {
    for (const Member& m : members()) {
        if (m.key == key) return &m.value;
    }
    return nullptr;
}
Json* Json::find(std::string_view key) { return const_cast<Json*>(static_cast<const Json*>(this)->find(key)); }
const Json& Json::operator[](std::string_view key) const {
    static const Json none;
    const Json* v = find(key);
    return v ? *v : none;
}
const Json& Json::operator[](std::size_t i) const {
    static const Json none;
    return i < items().size() ? items()[i] : none;
}
Json& Json::set(std::string_view key, Json value) {
    if (type_ != Type::Object) *this = object();
    if (Json* old = find(key)) *old = std::move(value);
    else payload_.object->push_back({std::string(key), std::move(value)});
    return *this;
}
Json& Json::add(Json item) {
    if (type_ != Type::Array) *this = array();
    payload_.array->push_back(std::move(item));
    return *this;
}

bool operator==(const Json& a, const Json& b) {
    if (a.type_ != b.type_) return false;
    switch (a.type_) {
        case Json::Type::Bool: return a.payload_.truth == b.payload_.truth;
        case Json::Type::Number: return a.payload_.number == b.payload_.number;
        case Json::Type::String: return *a.payload_.string == *b.payload_.string;
        case Json::Type::Array: return *a.payload_.array == *b.payload_.array;
        case Json::Type::Object: return *a.payload_.object == *b.payload_.object;
        default: return true;
    }
}

// ---- parsing ------------------------------------------------------------------------------------------------------------

class JsonParser {
public:
    explicit JsonParser(std::string_view text) : begin_(text.data()), end_(begin_ + text.size()), at_(begin_), lineStart_(begin_) {}

    JsonResult run() {
        const std::string_view text(begin_, static_cast<std::size_t>(end_ - begin_));
        if (text.starts_with("\xEF\xBB\xBF")) begin_ = lineStart_ = at_ = begin_ + 3;
        Json v;
        if (text.starts_with("\xFF\xFE") || text.starts_with("\xFE\xFF")) {
            fail(at_, "this is UTF-16: save the file as UTF-8");
        } else {
            blanks();
            if (value(v, 0)) {
                blanks();
                if (at_ != end_) fail(at_, "expected nothing after the value, found " + found(at_));
            }
        }
        JsonResult r;
        if (error_.empty()) r.value = std::move(v);
        else r.error = errorWithPlace();
        return r;
    }

private:
    // Keeps the first error in the text: a key that comes twice is noticed after what follows it
    bool fail(const char* at, std::string text) {
        if (error_.empty() || at < errorAt_) {
            errorAt_ = at;
            error_ = std::move(text);
        }
        return false;
    }
    JsonError errorWithPlace() {
        const char* line = begin_;
        i32 number = 1, column = 1;
        for (const char* p = begin_; p != errorAt_; p++) {
            if (endsLine(p)) {
                number++;
                line = p + 1;
            }
        }
        for (const char* p = line; p != errorAt_; p++) column += (static_cast<u8>(*p) & 0xC0) != 0x80 ? 1 : 0;
        return {"", std::move(error_), number, column};
    }
    // Lines end with a line feed, a carriage return, or both together
    bool endsLine(const char* p) const { return *p == '\n' || (*p == '\r' && (p + 1 == end_ || p[1] != '\n')); }

    // What stands there, for an error
    std::string found(const char* p) const {
        if (p == end_) return "the end of the text";
        const u32 c = static_cast<u8>(*p);
        if (c == ' ') return "a blank";
        if (c == '\'') return "a single quote";
        if (c == '/') return "'/' (JSON has no comments)";
        if (c > 0x20 && c < 0x7F) return std::string("'") + *p + "'";
        if (c < 0x80) return "U+" + hexText(c, 4);
        const std::size_t n = utf8Length(p, end_);
        if (n == 0) return "the byte 0x" + hexText(c, 2) + ", which is not UTF-8";
        u32 code = c & (0x7Fu >> n);
        for (std::size_t i = 1; i < n; i++) code = (code << 6) | (static_cast<u8>(p[i]) & 0x3Fu);
        return "U+" + hexText(code, code > 0xFFFFF ? 6 : (code > 0xFFFF ? 5 : 4));
    }

    void blanks() {
        for (; at_ != end_; at_++) {
            if (*at_ == ' ' || *at_ == '\t') continue;
            if (*at_ != '\n' && *at_ != '\r') return;
            if (endsLine(at_)) {
                line_++;
                lineStart_ = at_ + 1;
            }
        }
    }

    bool value(Json& out, i32 depth) {
        const u32 line = line_;
        const std::ptrdiff_t column = at_ - lineStart_ + 1;
        const char c = at_ == end_ ? '\0' : *at_;
        bool fine = false;
        if (c == '"') {
            std::string s;
            fine = string(s);
            if (fine) out = Json(std::move(s));
        } else if (c == '-' || isDigit(c)) {
            fine = number(out);
        } else if (c == '[' || c == '{') {
            if (depth >= Json::kMaxDepth) return fail(at_, "nested deeper than " + std::to_string(Json::kMaxDepth) + " levels");
            fine = c == '[' ? array(out, depth + 1) : object(out, depth + 1);
        } else {
            fine = word(out);
        }
        out.line_ = line;
        out.column_ = column <= 0xFFFF ? static_cast<u16>(column) : static_cast<u16>(0);
        return fine;
    }

    bool word(Json& out) {
        const char* start = at_;
        while (at_ != end_ && ((*at_ >= 'a' && *at_ <= 'z') || (*at_ >= 'A' && *at_ <= 'Z'))) at_++;
        const std::string_view w(start, static_cast<std::size_t>(at_ - start));
        if (w == "true") out = Json(true);
        else if (w == "false") out = Json(false);
        else if (w == "null") out = Json();
        else if (w.empty()) return fail(start, "expected a value, found " + found(start));
        else return fail(start, "expected a value, found the word " + quoted(w));
        return true;
    }

    bool digitComes(const char* where) {
        if (at_ == end_ || !isDigit(*at_)) return fail(at_, std::string("expected a digit ") + where + ", found " + found(at_));
        return true;
    }
    bool number(Json& out) {
        const char* start = at_;
        const bool negative = *at_ == '-';
        if (negative) {
            at_++;
            if (!digitComes("after the minus sign")) return false;
        }
        // the first 19 digits as a whole number, and the power of ten that goes with it
        u64 m = 0;
        i64 power = 0;
        const auto take = [&](i64 ifTaken) {
            const bool room = m < 1000000000000000000ull;
            if (room) m = m * 10 + static_cast<u64>(*at_ - '0');
            power += room ? ifTaken : ifTaken + 1;
            at_++;
        };
        if (*at_ == '0') {
            at_++;
            if (at_ != end_ && isDigit(*at_)) return fail(at_ - 1, "a number must not start with a zero");
        } else {
            while (at_ != end_ && isDigit(*at_)) take(0);
        }
        if (at_ != end_ && *at_ == '.') {
            at_++;
            if (!digitComes("after the decimal point")) return false;
            while (at_ != end_ && isDigit(*at_)) take(-1);
        }
        if (at_ != end_ && (*at_ == 'e' || *at_ == 'E')) {
            at_++;
            const bool down = at_ != end_ && *at_ == '-';
            if (at_ != end_ && (*at_ == '-' || *at_ == '+')) at_++;
            if (!digitComes("in the exponent")) return false;
            i64 e = 0;
            for (; at_ != end_ && isDigit(*at_); at_++) e = std::min<i64>(e * 10 + (*at_ - '0'), 1000000000000);
            power += down ? -e : e;
        }
        double v = 0.0;
        if (m <= (1ull << 53) && power >= -22 && power <= 22) {
            // no digit is left out, and both numbers are exact, so one rounding gives the nearest double (Clinger 1990)
            const double tens = kPowersOfTen[static_cast<std::size_t>(power < 0 ? -power : power)];
            v = power < 0 ? static_cast<double>(m) / tens : static_cast<double>(m) * tens;
        } else if (m != 0 && std::from_chars(negative ? start + 1 : start, at_, v).ec != std::errc()) {
            // too large, or so small that the nearest double is 0
            if (power > 0) return fail(start, "the number is too large");
            v = 0.0;
        }
        out = Json(negative ? -v : v);
        return true;
    }

    bool string(std::string& out) {
        at_++;
        const char* run = at_;
        for (;;) {
            while (at_ != end_ && kPlain[static_cast<u8>(*at_)]) at_++;
            if (at_ == end_) return fail(at_, "the text ends inside a string");
            const u8 c = static_cast<u8>(*at_);
            if (c == '"') {
                out.append(run, at_);
                at_++;
                return true;
            }
            if (c == '\\') {
                out.append(run, at_);
                if (!escape(out)) return false;
                run = at_;
            } else if (c == '\n' || c == '\r') {
                return fail(at_, "the line ends inside a string");
            } else if (c < 0x20) {
                return fail(at_, "a control character inside a string must be written as \\u" + hexText(c, 4));
            } else {
                const std::size_t n = utf8Length(at_, end_);
                if (n == 0) return fail(at_, "the byte 0x" + hexText(c, 2) + " is not valid UTF-8 here");
                at_ += n;
                lineStart_ += n - 1;   // columns count characters
            }
        }
    }
    bool escape(std::string& out) {
        const char* start = at_++;
        if (at_ == end_) return fail(at_, "the text ends inside a string");
        switch (*at_++) {
            case '"': out += '"'; return true;
            case '\\': out += '\\'; return true;
            case '/': out += '/'; return true;
            case 'b': out += '\b'; return true;
            case 'f': out += '\f'; return true;
            case 'n': out += '\n'; return true;
            case 'r': out += '\r'; return true;
            case 't': out += '\t'; return true;
            case 'u': break;
            default: return fail(start, "unknown escape: a backslash and " + found(start + 1));
        }
        u32 code = 0, second = 0;
        if (!hex(code)) return fail(start, "\\u needs four hexadecimal digits");
        if (code >= 0xD800 && code <= 0xDFFF) {
            const bool pair = code <= 0xDBFF && end_ - at_ > 1 && at_[0] == '\\' && at_[1] == 'u';
            if (pair) at_ += 2;
            if (!pair || !hex(second) || second < 0xDC00 || second > 0xDFFF) return fail(start, "half of a surrogate pair");
            code = 0x10000 + ((code - 0xD800) << 10) + (second - 0xDC00);
        }
        addUtf8(out, code);
        return true;
    }
    bool hex(u32& out) {
        if (end_ - at_ < 4) return false;
        for (int i = 0; i < 4; i++, at_++) {
            const char c = *at_;
            int d = 0;
            if (isDigit(c)) d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
            else return false;
            out = out * 16 + static_cast<u32>(d);
        }
        return true;
    }

    // After an item or a member: a comma and more of them (true), or the end, or an error
    bool more(char close, bool& fine) {
        blanks();
        fine = at_ != end_ && (*at_ == ',' || *at_ == close);
        if (!fine) return fail(at_, std::string("expected a comma or '") + close + "', found " + found(at_));
        const bool goesOn = *at_ == ',';
        at_++;
        if (goesOn) blanks();
        return goesOn;
    }
    // The items of all open arrays lie on one stack, so that each array is made once in its right size
    bool array(Json& out, i32 depth) {
        const std::size_t base = items_.size();
        at_++;
        blanks();
        bool fine = true;
        if (at_ != end_ && *at_ == ']') {
            at_++;
        } else {
            do {
                Json item;
                if (!value(item, depth)) return false;
                items_.push_back(std::move(item));
            } while (more(']', fine));
        }
        if (!fine) return false;
        const auto first = items_.begin() + static_cast<std::ptrdiff_t>(base);
        out = Json::array(Json::Array(std::make_move_iterator(first), std::make_move_iterator(items_.end())));
        items_.erase(first, items_.end());
        return true;
    }
    bool object(Json& out, i32 depth) {
        const std::size_t base = members_.size();
        bool fine = membersUntilTheEnd(depth);
        fine = keysDiffer(base) && fine;   // also after an error: the second of two equal keys may stand before it
        const auto first = members_.begin() + static_cast<std::ptrdiff_t>(base);
        if (fine) out = Json::object(Json::Object(std::make_move_iterator(first), std::make_move_iterator(members_.end())));
        members_.erase(first, members_.end());
        keyAt_.resize(base);
        return fine;
    }
    bool membersUntilTheEnd(i32 depth) {
        at_++;
        blanks();
        if (at_ != end_ && *at_ == '}') {
            at_++;
            return true;
        }
        bool fine = true;
        do {
            if (at_ == end_ || *at_ != '"') return fail(at_, "expected a key in double quotes, found " + found(at_));
            const std::size_t i = members_.size();
            const char* start = at_;
            std::string key;
            if (!string(key)) return false;
            members_.push_back({std::move(key), Json()});
            keyAt_.push_back(start);
            blanks();
            if (at_ == end_ || *at_ != ':') return fail(at_, "expected ':' after the key, found " + found(at_));
            at_++;
            blanks();
            Json v;
            if (!value(v, depth)) return false;
            members_[i].value = std::move(v);
        } while (more('}', fine));
        return fine;
    }
    // The members of one object, from this index to the end of the stack
    bool keysDiffer(std::size_t base) {
        const std::size_t n = members_.size() - base;
        std::size_t second = n;   // the first member whose key was there before
        if (n <= 16) {
            for (std::size_t i = 1; i < n && second == n; i++) {
                for (std::size_t j = 0; j < i; j++) {
                    if (members_[base + i].key == members_[base + j].key) second = i;
                }
            }
        } else {
            std::vector<std::size_t> order(n);
            for (std::size_t i = 0; i < n; i++) order[i] = i;
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                const int c = members_[base + a].key.compare(members_[base + b].key);
                return c != 0 ? c < 0 : a < b;
            });
            for (std::size_t i = 1; i < n; i++) {
                if (order[i] < second && members_[base + order[i]].key == members_[base + order[i - 1]].key) second = order[i];
            }
        }
        return second == n || fail(keyAt_[base + second], "the key " + quoted(members_[base + second].key) + " is there twice");
    }

    const char *begin_, *end_, *at_;
    const char* lineStart_;   // moved on by the bytes of a character after its first, so that at_ - lineStart_ counts characters
    u32 line_ = 1;
    std::vector<Json> items_;
    std::vector<Json::Member> members_;
    std::vector<const char*> keyAt_;   // where the key of each of members_ stands
    std::string error_;
    const char* errorAt_ = nullptr;
};

JsonResult parseJson(std::string_view text) { return JsonParser(text).run(); }

std::string writeJson(const Json& value, i32 indent) {
    std::string out;
    addValue(out, value, std::max(indent, 0), 0);
    if (indent > 0) out += '\n';
    return out;
}

// ---- errors and the reader ----------------------------------------------------------------------------------------------

std::string JsonError::str() const {
    std::string s;
    if (line > 0) s += "line " + std::to_string(line) + (column > 0 ? ", column " + std::to_string(column) : "") + ": ";
    if (!path.empty()) s += path + ": ";
    return s + text;
}

std::string JsonReport::str(std::size_t most) const {
    std::string s;
    for (const std::vector<JsonError>* list : {&errors, &unknownKeys}) {
        for (std::size_t i = 0; i < std::min(list->size(), most); i++) s += (*list)[i].str() + "\n";
        if (list->size() > most) s += "... and " + std::to_string(list->size() - most) + " more\n";
    }
    return s;
}

namespace {
// A key as a step of a path: .massKg, or ["weather.rain"] when it has other characters than letters, digits, _ and -
std::string pathStep(std::string_view key, bool first) {
    const bool plain = !key.empty() && std::all_of(key.begin(), key.end(), [](char c) {
        return isDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
    });
    if (!plain) return "[" + quoted(key) + "]";
    return (first ? "" : ".") + std::string(key);
}
}  // namespace

std::string JsonReader::path() const {
    if (parent_ == nullptr) return {};
    const std::string s = parent_->path();
    return s + (key_.data() == nullptr ? "[" + std::to_string(index_) + "]" : pathStep(key_, s.empty()));
}

bool JsonReader::error(std::string text) {
    report_.errors.push_back({path(), std::move(text), value_.line(), value_.column()});
    return false;
}
bool JsonReader::error(std::string_view key, std::string text) {
    const std::string s = path();
    const Json* v = value_.find(key);
    const Json& place = v ? *v : value_;
    report_.errors.push_back({s + pathStep(key, s.empty()), std::move(text), place.line(), place.column()});
    return false;
}
bool JsonReader::wrongType(const std::string& expected) {
    if (!wrongType_) error("expected " + expected + ", found " + describe(value_));
    wrongType_ = true;
    return false;
}

bool JsonReader::isObject() { return value_.isObject() || wrongType("an object"); }
bool JsonReader::isArray() { return value_.isArray() || wrongType("an array"); }
bool JsonReader::isArray(std::size_t size) {
    if (!isArray()) return false;
    const std::size_t n = value_.items().size();
    return n == size || error("expected " + std::to_string(size) + " items, found " + std::to_string(n));
}

const Json* JsonReader::member(std::string_view key, bool needed) {
    if (!isObject()) return nullptr;
    const Json::Object& all = value_.members();
    asked_.resize(all.size());
    for (std::size_t i = 0; i < all.size(); i++) {
        if (all[i].key != key) continue;
        asked_[i] = true;
        return &all[i].value;
    }
    if (needed) error(key, "is missing");
    return nullptr;
}

bool JsonReader::finish(std::size_t errorsBefore) {
    if (value_.isObject() && !wrongType_ && !askedForAll_) {
        const Json::Object& all = value_.members();
        const std::string s = path();
        asked_.resize(all.size());
        for (std::size_t i = 0; i < all.size(); i++) {
            if (asked_[i]) continue;
            const Json& v = all[i].value;
            report_.unknownKeys.push_back({s + pathStep(all[i].key, s.empty()), "nobody asks for this key", v.line(), v.column()});
        }
    }
    askedForAll_ = true;   // they are reported once
    return report_.errors.size() == errorsBefore;
}

bool JsonReader::read(bool& out) {
    if (!value_.isBool()) return wrongType("true or false");
    out = value_.truth();
    return true;
}
bool JsonReader::read(std::string& out) {
    if (!value_.isString()) return wrongType("a string");
    out = value_.string();
    return true;
}
bool JsonReader::read(Json& out) {
    askedForAll_ = true;
    out = value_;
    return true;
}
bool JsonReader::read(Vec2& out, double lo, double hi) {
    std::array<double, 2> v{};
    if (!read(v, lo, hi)) return false;
    out = {v[0], v[1]};
    return true;
}
bool JsonReader::readNumber(double& out, double lo, double hi, bool whole) {
    if (!value_.isNumber()) return wrongType(whole ? "a whole number" : "a number");
    const double v = value_.number();
    if (!isFinite(v)) return error("the number is not finite");
    if (whole && v != std::floor(v)) return error("expected a whole number, found " + numberText(v));
    if (v < lo || v > hi) return error(numberText(v) + " is outside " + numberText(lo) + " to " + numberText(hi));
    out = v;
    return true;
}
bool JsonReader::readName(std::size_t& out, std::span<const std::string_view> names) {
    constexpr std::size_t most = 20;   // that an error lists
    for (std::size_t i = 0; i < names.size() && value_.isString(); i++) {
        if (names[i] != value_.string()) continue;
        out = i;
        return true;
    }
    std::string list;
    for (std::size_t i = 0; i < std::min(names.size(), most); i++) list += (i > 0 ? ", " : "") + std::string(names[i]);
    if (names.size() > most) list += " ...";
    if (!value_.isString()) return wrongType("one of the names " + list);
    return error(quoted(value_.string()) + " is none of " + list);
}

}  // namespace bl
