#include "bl/json.h"
#include "bl/rng.h"
#include "test.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>

using namespace bl;
using namespace std::string_view_literals;

namespace {
// Parses a copy with nothing behind its last byte: the sanitizers see every step beyond the end
JsonResult parse(std::string_view text) {
    const std::unique_ptr<char[]> copy(new char[text.size()]);
    if (!text.empty()) std::memcpy(copy.get(), text.data(), text.size());
    return parseJson({copy.get(), text.size()});
}
// What a text means, on one line, or the error
std::string meaning(std::string_view text) {
    const JsonResult r = parse(text);
    return r.ok() ? writeJson(r.value) : r.error.str();
}
bool contains(std::string_view text, std::string_view part) { return text.find(part) != std::string_view::npos; }
bool sameBits(double a, double b) { return std::memcmp(&a, &b, sizeof a) == 0; }
std::string printed(const char* format, int precision, double v) {
    std::array<char, 400> s{};
    return {s.data(), static_cast<std::size_t>(std::snprintf(s.data(), s.size(), format, precision, v))};
}

// Line and column of a byte the slow way: cut into lines first, then count what is not the inside of a character
std::pair<i32, i32> lineAndColumn(std::string_view text, std::size_t at) {
    std::pair<i32, i32> place{1, 1};
    for (std::size_t i = 0; i < at; i++) {
        const bool pair = text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n';
        if ((text[i] == '\n' || text[i] == '\r') && !pair) place = {place.first + 1, 1};
        else if ((static_cast<u8>(text[i]) & 0xC0) != 0x80) place.second++;
    }
    return place;
}

struct Meaning {
    std::string_view text, value;
};
struct Refused {
    std::string_view text;
    i32 line, column;
    std::string_view because;
};
}  // namespace

// The cases follow the kinds of the JSONTestSuite ("Parsing JSON is a Minefield"), with texts of our own
BL_TEST(json_reads_what_the_standard_allows) {
    static constexpr Meaning kValid[] = {
        // any value may stand alone
        {"null", "null"}, {" true ", "true"}, {"false", "false"}, {"42", "42"}, {"-0.1", "-0.1"},
        {"\"\"", "\"\""}, {"[]", "[]"}, {"{}", "{}"},
        // blanks everywhere, all four kinds
        {" \t\r\n[ \t\r\n1 \t\r\n, \t\r\n2 \t\r\n] \t\r\n", "[1,2]"},
        {"{ \"a\" : [ ] , \"b\" : { } }", R"({"a":[],"b":{}})"},
        {"\xEF\xBB\xBF{\"a\":1}", R"({"a":1})"},   // a byte order mark
        {"[null, 1, \"1\", {}, [[]   ]]", R"([null,1,"1",{},[[]]])"},
        // the keys keep their order; capital letters count; other objects may have the same keys
        {R"({"b": 1, "a": {"b": [true]}, "B": {"b": null}})", R"({"b":1,"a":{"b":[true]},"B":{"b":null}})"},
        {"{\"\": 0, \"a\\u0000b\": 1, \"a\": 2}", "{\"\":0,\"a\\u0000b\":1,\"a\":2}"},
        {"{\"\xC3\xA9\":1,\"e\xCC\x81\":2}", "{\"\xC3\xA9\":1,\"e\xCC\x81\":2}"},   // looks the same, is not the same
        // numbers
        {"[0, -0, 0.0, -0.0e5, 0e1, 0E+1, 0e99999999999999999999]", "[0,-0,0,-0,0,0,0]"},
        {"[1E2, 1e+2, 1e-2, 20e1, 1.50, 123.456e2, 0.5e00001]", "[100,100,0.01,200,1.5,12345.6,5]"},
        // strings
        {R"(["\"\\\/\b\f\n\r\t"])", R"(["\"\\/\b\f\n\r\t"])"},
        {"[\"\\\\u0041\", \"\\\\\\\\\", \"a/*b*/c//d\"]", "[\"\\\\u0041\",\"\\\\\\\\\",\"a/*b*/c//d\"]"},
        {"[\"\\u0041\\u012a\\u12AB\"]", "[\"A\xC4\xAA\xE1\x8A\xAB\"]"},   // characters of one, two and three bytes, and of four
        {"[\"\\uD834\\uDd1e\\ud800\\udc00\\uDBFF\\uDFFF\"]", "[\"\xF0\x9D\x84\x9E\xF0\x90\x80\x80\xF4\x8F\xBF\xBF\"]"},
        {"[\"\\u0000\\u001f\\u007F\x7F\"]", "[\"\\u0000\\u001F\x7F\x7F\"]"},
        {"[\"\xE2\x80\xA8\xEF\xBF\xBF\"]", "[\"\xE2\x80\xA8\xEF\xBF\xBF\"]"},   // U+2028 ends a line in old JavaScript only
    };
    for (const Meaning& v : kValid) {
        const std::string m = meaning(v.text);
        BL_EXPECT(m == v.value);
        if (m != v.value) std::printf("  %.*s\n", static_cast<int>(m.size()), m.data());
    }
    // 64 levels are fine, 65 are not
    const std::string open(64, '['), close(64, ']');
    BL_EXPECT(meaning(open + close) == open + close);
    BL_EXPECT(meaning("[" + open + close + "]") == "line 1, column 65: nested deeper than 64 levels");
    std::string objects;
    for (int i = 0; i < 65; i++) objects += "{\"a\":";
    BL_EXPECT(meaning(objects) == "line 1, column 321: nested deeper than 64 levels");   // 64 times 5 characters, and one
}

BL_TEST(json_refuses_the_rest_and_says_where) {
    static constexpr Refused kRefused[] = {
        {"", 1, 1, "expected a value, found the end of the text"},
        {" \n ", 2, 2, "the end of the text"},
        {"\xEF\xBB\xBF", 1, 1, "the end of the text"},
        // commas, colons, brackets
        {"[1,]", 1, 4, "expected a value, found ']'"},
        {"[1,,2]", 1, 4, "found ','"},
        {"[,1]", 1, 2, "found ','"},
        {"[1 2]", 1, 4, "expected a comma or ']', found '2'"},
        {"[1", 1, 3, "expected a comma or ']', found the end of the text"},
        {"[1}", 1, 3, "found '}'"},
        {"[", 1, 2, "the end of the text"},
        {"]", 1, 1, "found ']'"},
        {"[1]]", 1, 4, "expected nothing after the value, found ']'"},
        {"[] {}", 1, 4, "expected nothing after the value"},
        {"{\"a\":1,}", 1, 8, "expected a key in double quotes, found '}'"},
        {"{\"a\" 1}", 1, 6, "expected ':' after the key, found '1'"},
        {"{\"a\":}", 1, 6, "expected a value, found '}'"},
        {"{\"a\"}", 1, 5, "expected ':' after the key"},
        {"{\"a\":1 \"b\":2}", 1, 8, "expected a comma or '}'"},
        {"{\"a\"::1}", 1, 6, "expected a value, found ':'"},
        // keys and words
        {"{a:1}", 1, 2, "expected a key in double quotes, found 'a'"},
        {"{'a':1}", 1, 2, "found a single quote"},
        {"{1:1}", 1, 2, "found '1'"},
        {"[True]", 1, 2, "found the word \"True\""},
        {"[nul]", 1, 2, "found the word \"nul\""},
        {"[truefalse]", 1, 2, "found the word \"truefalse\""},
        {"[NaN]", 1, 2, "found the word \"NaN\""},
        {"{} // why", 1, 4, "JSON has no comments"},
        {"[/* no */1]", 1, 2, "JSON has no comments"},
        {"[\xC2\xA0]", 1, 2, "found U+00A0"},             // a blank that is none
        {"[\xF0\x9F\x98\x80]", 1, 2, "found U+1F600"},
        {"[\f]", 1, 2, "found U+000C"},
        {"[1\0]"sv, 1, 3, "found U+0000"},
        // numbers
        {"[+1]", 1, 2, "found '+'"},
        {"[.5]", 1, 2, "found '.'"},
        {"[1.]", 1, 4, "expected a digit after the decimal point, found ']'"},
        {"[1.e3]", 1, 4, "after the decimal point, found 'e'"},
        {"[1e]", 1, 4, "expected a digit in the exponent"},
        {"[1e+]", 1, 5, "in the exponent, found ']'"},
        {"[-]", 1, 3, "expected a digit after the minus sign"},
        {"[-Infinity]", 1, 3, "after the minus sign, found 'I'"},
        {"[- 1]", 1, 3, "found a blank"},
        {"[01]", 1, 2, "must not start with a zero"},
        {"[-012]", 1, 3, "must not start with a zero"},
        {"[0x1F]", 1, 3, "expected a comma or ']', found 'x'"},
        {"[1 000]", 1, 4, "found '0'"},
        {"[1.2.3]", 1, 5, "found '.'"},
        {"[1e400]", 1, 2, "the number is too large"},
        {"[0, -1.8e308]", 1, 5, "the number is too large"},
        // strings
        {"[\"a", 1, 4, "the text ends inside a string"},
        {"[\"a\nb\"]", 1, 4, "the line ends inside a string"},
        {"[\"a\rb\"]", 1, 4, "the line ends inside a string"},
        {"[\"\t\"]", 1, 3, "must be written as \\u0009"},
        {"[\"a\0\"]"sv, 1, 4, "must be written as \\u0000"},
        {"[\"\\x41\"]", 1, 3, "a backslash and 'x'"},
        {"[\"\\U00000041\"]", 1, 3, "a backslash and 'U'"},
        {"[\"\\u12G4\"]", 1, 3, "four hexadecimal digits"},
        {"[\"\\u12\"]", 1, 3, "four hexadecimal digits"},
        {"[\"\\uD800\"]", 1, 3, "half of a surrogate pair"},
        {"[\"\\uD800\\u0041\"]", 1, 3, "half of a surrogate pair"},
        {"[\"\\uD800\\uE000\"]", 1, 3, "half of a surrogate pair"},
        {"[\"\\uDC00\\uD800\"]", 1, 3, "half of a surrogate pair"},
        {"[\"ab\xFF\"]", 1, 5, "the byte 0xFF is not valid UTF-8"},
        {"[\"\xE9t\xE9\"]", 1, 3, "the byte 0xE9 is not valid UTF-8"},   // Latin-1
        {"\xFF\xFE[\0]\0"sv, 1, 1, "this is UTF-16"},
        // lines of all three kinds, and columns in characters: the second x is the ninth character of its line
        {"{\n  \"cars\": [\n    {\"id\": \"sedan\", \"massKg\": 1500,},\n  ]\n}", 3, 36, "expected a key in double quotes, found '}'"},
        {"[\r\n1,\r\n2\r\n3]", 4, 1, "expected a comma or ']', found '3'"},
        {"[\r1,\r2\r3]", 4, 1, "expected a comma or ']', found '3'"},
        {"[\"x\",\n[\"\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80\", x]]", 2, 9, "found the word \"x\""},
        // a key that comes twice, also when it is written in another way
        {"{\"a\": 1, \"b\": 2,\n \"\\u0061\": 3}", 2, 2, "the key \"a\" is there twice"},
        {"[{}, {\"\": 1, \"\": 1}]", 1, 14, "the key \"\" is there twice"},
        // the first error in the text counts, although equal keys are found later than the rest
        {"{\"a\": 1, \"a\": tru}", 1, 10, "the key \"a\" is there twice"},
        {"{\"a\": 1, \"a\" 2}", 1, 10, "the key \"a\" is there twice"},
        {"{\"a\": {\"a\": tru}}", 1, 13, "found the word \"tru\""},
        {"{\"a\": {\"b\": 1, \"b\": 2}, \"a\": 3}", 1, 16, "the key \"b\" is there twice"},
        {"{\"a\": {\"b\": 1, \"c\": 2}, \"a\": 3}", 1, 25, "the key \"a\" is there twice"},
    };
    for (const Refused& c : kRefused) {
        const JsonResult r = parse(c.text);
        const std::string got = r.ok() ? "accepted" : r.error.str(), wanted(c.because);
        const bool right = !r.ok() && r.error.line == c.line && r.error.column == c.column && contains(r.error.text, wanted);
        BL_EXPECT(right && r.value.isNull() && r.error.path.empty());
        if (!right) std::printf("  %s, not line %d, column %d: %s\n", got.c_str(), c.line, c.column, wanted.c_str());
    }
    // many keys take another way: the first of the two that come again counts
    std::string many = "{";
    for (int i = 0; i < 400; i++) many += "\"k" + std::to_string(i) + "\": 0,\n";
    BL_EXPECT(parse(many + "\"k400\": 0}").ok());
    BL_EXPECT(meaning(many + " \"k7\": 0,\n\"k3\": 0}") == "line 401, column 2: the key \"k7\" is there twice");
    BL_EXPECT(meaning(many + " \"k3\": 0,\n\"k7\": 0}") == "line 401, column 2: the key \"k3\" is there twice");
    // an error text stays short and printable, whatever is in the file
    const std::string longKey = "\"" + std::string(5000, 'x') + "\\n\"";
    BL_EXPECT(meaning("{" + longKey + ":1," + longKey + ":2}").size() < 120);
    BL_EXPECT(meaning(std::string(100000, 'x')).size() < 120);
}

BL_TEST(json_cut_off_or_broken_input_does_no_harm) {
    const std::string whole = "\xEF\xBB\xBF{\"text\": \"caf\xC3\xA9 \xF0\x9F\x98\x80 \\uD83D\\uDE00 \\n\", \"n\": [-1.5e-3, 0, 12], "
                              "\"t\": [true, false, null],\r\n \"o\": {\"\": {}}}";
    BL_EXPECT(parse(whole).ok() && !parseJson({}).ok());
    for (std::size_t n = 0; n < whole.size(); n++) {
        const std::string_view part = std::string_view(whole).substr(0, n);
        const JsonResult r = parse(part);
        // the place lies in what is left of the text, or right behind it
        const std::pair<i32, i32> end = lineAndColumn(part.substr(std::min<std::size_t>(n, 3)), part.size() - std::min<std::size_t>(n, 3));
        BL_EXPECT(!r.ok() && r.error.line >= 1 && r.error.column >= 1 && std::pair(r.error.line, r.error.column) <= end);
    }
    // deep, wide and endless things
    for (const char* piece : {"[", "{\"a\":", "[{\"a\":[", "\"", "\\", "-", "1", "1e", ",", "\xF0\x9F"}) {
        std::string s;
        while (s.size() < 100000) s += piece;
        BL_EXPECT(!parse(s).ok());
        BL_EXPECT(!parse("[" + s).ok());
        BL_EXPECT(!parse("[\"" + s).ok());
    }
    // bytes changed, lost and doubled: whatever is still accepted must mean the same when it is written and read again
    Rng r(20);
    int accepted = 0;
    for (int i = 0; i < 20000; i++) {
        std::string s = whole;
        for (u32 edits = 1 + r.below(3); edits > 0; edits--) {
            const std::size_t at = r.below(static_cast<u32>(s.size())), from = r.below(static_cast<u32>(s.size())), n = 1 + r.below(6);
            switch (r.below(4)) {
                case 0: s[at] = static_cast<char>(static_cast<u8>(r.below(256))); break;
                case 1: s.erase(at, n); break;
                case 2: s.insert(at, s.substr(from, n)); break;
                default: s.insert(at, 1, "{}[]:,\"\\ 0e.-"[r.below(13)]); break;
            }
            if (s.empty()) s = " ";
        }
        const JsonResult first = parse(s);
        if (!first.ok()) continue;
        accepted++;
        for (const i32 indent : {0, 1, 2}) {
            const JsonResult again = parse(writeJson(first.value, indent));
            BL_EXPECT(again.ok() && again.value == first.value);
        }
    }
    BL_EXPECT(accepted > 500 && accepted < 19000);
}

BL_TEST(json_checks_utf8) {
    // RFC 3629 the slow way: what do these bytes mean, and is there a shorter way to write it?
    const auto valid = [](std::string_view b) {
        const u32 lead = static_cast<u8>(b[0]);
        std::size_t size = 0;
        if (lead >= 0xC0 && lead < 0xE0) size = 2;
        if (lead >= 0xE0 && lead < 0xF0) size = 3;
        if (lead >= 0xF0 && lead < 0xF8) size = 4;
        if (size != b.size()) return false;
        u32 code = lead & (0xFFu >> (size + 1));
        for (std::size_t i = 1; i < size; i++) {
            const u32 c = static_cast<u8>(b[i]);
            if (c / 64 != 2) return false;
            code = code * 64 + c % 64;
        }
        const u32 least = size == 2 ? 0x80u : (size == 3 ? 0x800u : 0x10000u);
        return code >= least && code <= 0x10FFFF && !(code >= 0xD800 && code <= 0xDFFF);
    };
    constexpr std::array<int, 6> edges = {0x00, 0x7F, 0x80, 0xBF, 0xC0, 0xFF};
    int right = 0, wrong = 0;
    const auto tryBytes = [&](std::initializer_list<int> bytes) {
        std::string b;
        for (const int v : bytes) b += static_cast<char>(static_cast<u8>(v));
        const JsonResult r = parse("\"" + b + "\"");
        (r.ok() == valid(b) && (!r.ok() || r.value.string() == b) ? right : wrong)++;
    };
    for (int a = 0x80; a < 0x100; a++) {
        tryBytes({a});
        for (int b = 0; b < 0x100; b++) {
            tryBytes({a, b});
            for (const int c : edges) {
                if (a >= 0xE0 && a < 0xF0) tryBytes({a, b, c});
                for (const int d : edges) {
                    if (a >= 0xF0) tryBytes({a, b, c, d});
                }
            }
        }
    }
    BL_EXPECT(wrong == 0 && right == 128 + 128 * 256 + 16 * 256 * 6 + 16 * 256 * 36);
}

BL_TEST(json_reads_numbers_exactly) {
    struct Number {
        std::string_view text;
        double value;
    };
    static constexpr Number kNumbers[] = {
        // the largest double, the smallest normal one, the smallest of all, and what lies just beyond
        {"1.7976931348623157e308", 0x1.fffffffffffffp1023},
        {"1.7976931348623158e308", 0x1.fffffffffffffp1023},
        {"2.2250738585072014e-308", 0x1p-1022},
        {"2.2250738585072011e-308", 0x0.fffffffffffffp-1022},   // this one once hung PHP
        {"4.9406564584124654e-324", 0x1p-1074},
        {"5e-324", 0x1p-1074},
        {"2.4703282292062328e-324", 0x1p-1074},   // a little more than half of it
        {"2.4703282292062327e-324", 0.0},         // a little less
        {"1e-400", 0.0},
        {"-1e-400", -0.0},
        {"-0", -0.0},
        {"1e308", 0x1.1ccf385ebc8ap1023},
        // 2^53 + 1 lies between two doubles: to the even one, unless something follows
        {"9007199254740993", 9007199254740992.0},
        {"9007199254740993.00000000000000000000000000000000001", 9007199254740994.0},
        {"9007199254740991", 9007199254740991.0},
        {"0.30000000000000004", 0.1 + 0.2},
        {"0.1", 0x1.999999999999ap-4},
        {"1e23", 0x1.52d02c7e14af6p76},   // the first power of ten that is no double
        {"1e22", 10000000000000000000000.0},
        {"0.00000000000000000000000000000000000000000001e44", 1.0},
        {"100000000000000000000000000000000000000000000e-44", 1.0},
        {"299792458", 299792458.0},
        {"6.62607015e-34", 0x1.b860bde023111p-111},
    };
    for (const Number& n : kNumbers) {
        const JsonResult r = parse(n.text);
        BL_EXPECT(r.ok() && sameBits(r.value.number(), n.value));
    }
    BL_EXPECT(!parse("1.7976931348623159e308").ok());   // nearer to 2^1024, which is no double
    // a million zeros cancel out; too large (1e309, 1e309, 1e999) and too small (1e-401, 1e-401) however long the text is
    const auto zeros = [](std::size_t n) { return std::string(n, '0'); };
    BL_EXPECT(parse("0." + zeros(1000000) + "1e1000001").value.number() == 1.0);
    for (const std::string& s : {"1" + zeros(699) + "e-390", "1." + zeros(400) + "e309", "0." + zeros(2000) + "1e3000"}) {
        BL_EXPECT(meaning(s) == "line 1, column 1: the number is too large");
    }
    BL_EXPECT(meaning("1" + zeros(699) + "e-1100") == "0" && meaning("0." + zeros(2000) + "1e1600") == "0");

    // against the C library, for texts of all lengths
    Rng r(3);
    int different = 0;
    for (int i = 0; i < 30000; i++) {
        std::string s = r.chance(0.5) ? "-" : "";
        s += std::to_string(1 + r.below(9));
        for (u32 n = r.below(r.chance(0.1) ? 40 : 18); n > 0; n--) s += static_cast<char>('0' + r.below(10));
        if (r.chance(0.7)) {
            s += '.';
            for (u32 n = 1 + r.below(20); n > 0; n--) s += static_cast<char>('0' + r.below(10));
        }
        if (r.chance(0.5)) s += "e" + std::to_string(static_cast<int>(r.below(560)) - 300);
        if (!sameBits(parse(s).value.number(), std::strtod(s.c_str(), nullptr))) different++;
    }
    BL_EXPECT(different == 0);
}

BL_TEST(json_writes_numbers_short_and_exactly) {
    static constexpr std::pair<double, std::string_view> kTexts[] = {
        {0.0, "0"}, {-0.0, "-0"}, {1.0, "1"}, {-12.0, "-12"}, {100000.0, "100000"}, {0.1, "0.1"}, {0.1 + 0.2, "0.30000000000000004"},
        {1.0 / 3.0, "0.3333333333333333"}, {9007199254740991.0, "9007199254740991"}, {1e15, "1000000000000000"}, {1e16, "1e+16"},
        {0.0001, "0.0001"}, {0.00001, "1e-05"}, {0.00000015, "1.5e-07"}, {-1.25e30, "-1.25e+30"}, {0x1p-1074, "5e-324"},
        {0x1p-1022, "2.2250738585072014e-308"}, {0x1.fffffffffffffp1023, "1.7976931348623157e+308"},
        {std::numeric_limits<double>::infinity(), "null"}, {-std::numeric_limits<double>::infinity(), "null"},
        {std::numeric_limits<double>::quiet_NaN(), "null"},
    };
    for (const auto& [v, text] : kTexts) BL_EXPECT(writeJson(v) == text);

    // every double comes back bit for bit, and no text with fewer digits would: the C library is the judge
    Rng r(4);
    int lost = 0, longer = 0;
    for (int i = 0; i < 6000; i++) {
        const u64 high = r.next(), low = r.next(), bits = (high << 32) | low;
        double v = 0.0;
        std::memcpy(&v, &bits, sizeof v);
        if (i % 3 == 0) v = r.range(-2000.0, 2000.0);
        if (i % 3 == 1) v = std::round(r.range(-1e5, 1e5)) / 1000.0;
        if (!std::isfinite(v)) continue;
        const std::string s = writeJson(v);
        if (!sameBits(std::strtod(s.c_str(), nullptr), v) || !sameBits(parse(s).value.number(), v)) lost++;
        int needed = 1;
        while (std::strtod(printed("%.*e", needed - 1, v).c_str(), nullptr) != v) needed++;
        std::string digits;
        for (const char c : s.substr(0, s.find('e'))) {
            if (c >= '0' && c <= '9' && !(digits.empty() && c == '0')) digits += c;
        }
        while (digits.size() > 1 && digits.back() == '0') digits.pop_back();   // zeros before the point
        if (static_cast<int>(digits.size()) > needed) longer++;
    }
    BL_EXPECT(lost == 0 && longer == 0);
}

namespace {
// Makes a random document: its text, using every freedom that JSON leaves, and next to it what that text means
struct Maker {
    Rng r;
    std::string text;
    std::vector<std::size_t> starts;   // of every value, each before the ones inside it

    void blanks() {
        while (r.chance(0.25)) text += " \t\n\r"[r.below(4)];
    }
    std::string string() {
        std::string s;
        text += '"';
        for (u32 n = r.below(12); n > 0; n--) {
            const u32 kind = r.below(10);
            u32 code = 0x20 + r.below(0x5F);
            if (kind == 0) code = r.below(0x20);
            if (kind == 1) code = 0x80 + r.below(0x780);
            if (kind == 2) code = 0x800 + r.below(0xD000);
            if (kind == 3) code = 0xE000 + r.below(0x2000);
            if (kind == 4) code = 0x10000 + r.below(0x100000);
            std::string raw;
            const auto byte = [&](u32 b) { raw += static_cast<char>(static_cast<u8>(b)); };
            if (code < 0x80) {
                byte(code);
            } else if (code < 0x800) {
                byte(192 + code / 64);
                byte(128 + code % 64);
            } else {
                if (code >= 0x10000) byte(240 + code / 262144);
                byte(code >= 0x10000 ? 128 + code / 4096 % 64 : 224 + code / 4096);
                byte(128 + code / 64 % 64);
                byte(128 + code % 64);
            }
            s += raw;
            if (code >= 0x20 && code != '"' && code != '\\' && !r.chance(0.2)) {
                text += raw;
                continue;
            }
            std::array<char, 16> e{};
            const char* format = r.chance(0.5) ? "\\u%04X" : "\\u%04x";
            if (code < 0x10000) {
                std::snprintf(e.data(), e.size(), format, code);
            } else {
                std::snprintf(e.data(), e.size(), format, 0xD800 + (code - 0x10000) / 1024);
                std::snprintf(e.data() + 6, e.size() - 6, format, 0xDC00 + (code - 0x10000) % 1024);
            }
            text += e.data();
        }
        text += '"';
        return s;
    }
    Json value(int depth) {
        starts.push_back(text.size());
        const u32 kind = depth == 0 ? 6 + r.below(3) : r.below(depth < 5 ? 9 : 6);
        if (kind == 0) {
            text += "null";
            return {};
        }
        if (kind == 1) {
            const bool b = r.chance(0.5);
            text += b ? "true" : "false";
            return b;
        }
        if (kind == 2) {
            const i32 whole = static_cast<i32>(r.below(2000001)) - 1000000;
            text += std::to_string(whole);
            if (r.chance(0.2)) text += ".000";
            if (r.chance(0.2)) text += "e0";
            return whole;
        }
        if (kind == 3) {
            const double tens = std::pow(10.0, r.range(-300.0, 300.0)), v = r.normal() * tens;
            text += printed(r.chance(0.5) ? "%.*g" : "%.*E", 17, v);
            return v;
        }
        if (kind <= 5) return string();
        return kind == 6 ? object(depth) : array(depth);
    }
    Json array(int depth) {
        Json all = Json::array();
        text += '[';
        blanks();
        for (u32 n = r.below(6); n > 0; n--) {
            all.add(value(depth + 1));
            blanks();
            if (n > 1) text += ',';
            blanks();
        }
        text += ']';
        return all;
    }
    Json object(int depth) {
        Json all = Json::object();
        text += '{';
        blanks();
        for (u32 n = r.below(6); n > 0; n--) {
            const std::size_t before = text.size();
            std::string key = string();
            while (all.find(key)) {
                text.resize(before);
                key = string();
            }
            blanks();
            text += ':';
            blanks();
            all.set(key, value(depth + 1));
            blanks();
            if (n > 1) text += ',';
            blanks();
        }
        text += '}';
        return all;
    }
};
void allValues(const Json& v, std::vector<const Json*>& out) {
    out.push_back(&v);
    for (const Json& i : v.items()) allValues(i, out);
    for (const Json::Member& m : v.members()) allValues(m.value, out);
}
}  // namespace

BL_TEST(json_random_documents_mean_what_was_written) {
    int misread = 0, misplaced = 0, changed = 0;
    std::size_t values = 0;
    for (u64 seed = 0; seed < 4000; seed++) {
        Maker m{Rng(seedFor(seed, "json")), "", {}};
        m.blanks();
        const Json meant = m.value(0);
        m.blanks();
        const JsonResult r = parse(m.text);
        if (!r.ok() || !(r.value == meant)) {
            misread++;
            continue;
        }
        std::vector<const Json*> all;
        allValues(r.value, all);
        values += all.size();
        for (std::size_t i = 0; i < all.size(); i++) {
            if (lineAndColumn(m.text, m.starts[i]) != std::pair(all[i]->line(), all[i]->column())) misplaced++;
        }
        for (const i32 indent : {0, 1, 2}) {
            const std::string text = writeJson(r.value, indent);
            const JsonResult again = parse(text);
            if (!again.ok() || !(again.value == meant) || writeJson(again.value, indent) != text) changed++;
        }
    }
    BL_EXPECT(misread == 0 && misplaced == 0 && changed == 0 && values > 20000);
}

BL_TEST(json_writes_files_for_people) {
    const Json car = Json::object({
        {"id", "sedan"},
        {"sizeM", Json::array({4.9, 1.85, 1.45})},
        {"doors", Json::array({Json::object({{"side", "left"}, {"open", false}}), nullptr})},
        {"tags", Json::array({"wet", "static"})},
        {"path", Json::array({Json::array({0, 0}), Json::array({12.5, -3})})},
        {"none", Json::array()},
        {"nothing", Json::object()},
    });
    BL_EXPECT(writeJson(car) == R"({"id":"sedan","sizeM":[4.9,1.85,1.45],"doors":[{"side":"left","open":false},null],"tags":["wet","static"],)"
                                R"("path":[[0,0],[12.5,-3]],"none":[],"nothing":{}})");
    BL_EXPECT(writeJson(car, 2) == R"({
  "id": "sedan",
  "sizeM": [4.9, 1.85, 1.45],
  "doors": [
    {
      "side": "left",
      "open": false
    },
    null
  ],
  "tags": [
    "wet",
    "static"
  ],
  "path": [
    [0, 0],
    [12.5, -3]
  ],
  "none": [],
  "nothing": {}
}
)");
    BL_EXPECT(writeJson(Json::object({{"a", Json::array({true})}}), 1) == "{\n \"a\": [\n  true\n ]\n}\n");
    BL_EXPECT(writeJson(1.5, 2) == "1.5\n" && writeJson(1.5, -3) == "1.5");
    // 16 numbers stay on a line, 17 do not
    Json numbers = Json::array();
    for (i32 i = 0; i < 16; i++) numbers.add(i);
    BL_EXPECT(writeJson(numbers, 2) == "[0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]\n");
    numbers.add(16);
    const std::string lines = writeJson(numbers, 2);
    BL_EXPECT(std::count(lines.begin(), lines.end(), '\n') == 19 && contains(lines, "\n  15,\n  16\n]\n"));
    // what is not UTF-8 is replaced, byte for byte: a file that is written can always be read
    BL_EXPECT(writeJson("a\xFFz \xC3\xA9 \xC3") == "\"a\xEF\xBF\xBDz \xC3\xA9 \xEF\xBF\xBD\"");
    BL_EXPECT(writeJson("\x01\x1F\"\\/\n\t\x7F") == "\"\\u0001\\u001F\\\"\\\\/\\n\\t\x7F\"");
}

BL_TEST(json_values) {
    // the place is kept up to column 65535
    const auto columnAfter = [](std::size_t blanks) { return parse("[" + std::string(blanks, ' ') + "1]").value[0].column(); };
    BL_EXPECT(columnAfter(3) == 5 && columnAfter(65533) == 65535 && columnAfter(65534) == 0);
    Json j;
    BL_EXPECT(j.isNull() && j.line() == 0 && j.members().empty() && j.items().empty());
    j.set("b", 1).set("a", "two").set("b", 3);   // a second value for b stays in the first one's place
    BL_EXPECT(writeJson(j) == R"({"b":3,"a":"two"})");
    j.set("list", Json().add(1).add(true).add(nullptr));
    BL_EXPECT(j["list"][1].truth() && j["list"].items().size() == 3 && j["list"][2].isNull());
    // asking for what is not there gives nothing, or the fallback
    BL_EXPECT(j["list"][3].isNull() && j["x"]["y"][4].isNull() && j.find("x") == nullptr && j["a"].number(-1.0) == -1.0);
    BL_EXPECT(j["b"].number() == 3.0 && j["b"].string().empty() && !j["b"].truth() && j["b"].truth(true) && j["a"].string() == "two");
    // a copy is its own, a move leaves null, and a value may become a part of itself
    Json copy = j;
    copy.find("list")->add(5);
    BL_EXPECT(!(copy == j) && j["list"].items().size() == 3 && copy["list"].items().size() == 4);
    const Json moved = std::move(copy);
    BL_EXPECT(copy.isNull() && moved["list"][3].number() == 5.0);
    j = Json(j["list"]);
    BL_EXPECT(writeJson(j) == "[1,true,null]");
    j.add(j);
    BL_EXPECT(writeJson(j) == "[1,true,null,[1,true,null]]");
    // equal means the same type, value and order
    BL_EXPECT(Json(1) == Json(1.0) && !(Json(1) == Json("1")) && !(Json(0) == Json(false)) && !(Json() == Json(0)));
    BL_EXPECT(!(parse(R"({"a":1,"b":2})").value == parse(R"({"b":2,"a":1})").value) && parse("[ 1 ]").value == parse("[1]").value);
    static_assert(!std::is_constructible_v<Json, u64> && !std::is_constructible_v<Json, i64> && !std::is_constructible_v<Json, char>);
    static_assert(!std::is_constructible_v<Json, const int*> && std::is_nothrow_move_constructible_v<Json>);
}

// ---- reading into structs -----------------------------------------------------------------------------------------------

namespace {
enum class Drive : u8 { Front = 0, Rear, All };
constexpr std::array<std::string_view, 3> kDriveNames = {"front", "rear", "all"};
struct Door {
    std::string side = "none";
    double angleDeg = 60.0;
};
struct Car {
    std::string id = "unnamed";
    double massKg = 1000.0, drag = 0.3;
    i32 seats = 5;
    u8 gearCount = 6;
    bool siren = false;
    Drive drive = Drive::Rear;
    std::array<double, 3> sizeM = {4.0, 1.8, 1.5};
    Vec2 plate;
    std::vector<double> gears = {1.0};
    std::vector<Door> doors;
    double torqueNm = 0.0;
};
void readJson(JsonReader& r, Door& d) {
    r.required("side", d.side);
    r.optional("angleDeg", d.angleDeg, 0, 120);
}
void readJson(JsonReader& r, Car& c) {
    r.required("id", c.id);
    r.required("massKg", c.massKg, 300, 40000);
    r.optional("drag", c.drag, 0.1, 1.5);
    r.optional("seats", c.seats, 1, 60);
    r.optional("gearCount", c.gearCount);
    r.optional("siren", c.siren);
    r.required("drive", c.drive, kDriveNames);
    r.optional("sizeM", c.sizeM, 0.1, 30);
    r.optional("plate", c.plate);
    r.optional("gears", c.gears, 0.2, 6);
    r.optional("doors", c.doors);
    r.required("engine", [&](JsonReader& e) { e.required("torqueNm", c.torqueNm, 10, 5000); });
}
std::string lineOf(const JsonError& e) {
    return std::to_string(e.line) + ":" + std::to_string(e.column) + " " + e.path + ": " + e.text;
}
}  // namespace

BL_TEST(json_reader_fills_structs) {
    std::vector<Car> cars;
    JsonReport report;
    const bool clean = loadJson(R"([
  {"id": "van", "massKg": 300, "seats": 60, "gearCount": 0, "siren": true, "drive": "all", "sizeM": [5.9, 2, 2.6], "plate": [-1, 0.5],
   "gears": [3.6, 2.1, 1.4], "doors": [{"side": "left"}, {"side": "right", "angleDeg": 90}], "engine": {"torqueNm": 5000}},
  {"id": "", "massKg": 40000, "drive": "front", "engine": {"torqueNm": 10}}
])", cars, report);
    BL_EXPECT(clean && report.clean() && report.str().empty() && cars.size() == 2);
    if (cars.size() != 2) return;
    const Car &van = cars[0], &plain = cars[1];
    BL_EXPECT(van.id == "van" && van.massKg == 300.0 && van.seats == 60 && van.gearCount == 0 && van.siren && van.drive == Drive::All);
    BL_EXPECT(van.sizeM == (std::array<double, 3>{5.9, 2.0, 2.6}) && van.plate == (Vec2{-1.0, 0.5}));
    BL_EXPECT(van.gears == (std::vector<double>{3.6, 2.1, 1.4}));
    BL_EXPECT(van.doors.size() == 2 && van.doors[0].angleDeg == 60.0 && van.doors[1].side == "right" && van.doors[1].angleDeg == 90.0);
    BL_EXPECT(plain.massKg == 40000.0 && plain.drive == Drive::Front && plain.torqueNm == 10.0);
    BL_EXPECT(plain.drag == 0.3 && plain.seats == 5 && plain.gears.size() == 1 && plain.doors.empty());   // not in the file
}

BL_TEST(json_reader_lists_everything_that_is_wrong) {
    // Three broken cars. The places are counted by hand.
    const std::string text = R"({"cars": [
  {"id": 7, "masKg": 1500, "drag": 1.6, "seats": 4.5, "gearCount": 256, "siren": "yes",
   "drive": "awd", "sizeM": [4.9, 1.8], "plate": {"x": 1}, "gears": [1, "2", 9, null],
   "doors": [{"side": "left", "angelDeg": 70}, {"angleDeg": -1}, 5], "engine": []},
  "none",
  {"id": "taxi", "massKg": 1600, "drive": null, "engine": {"torqueNm": 200, "fuel tank": {"litres": 50}}}
], "cras": []})";
    std::vector<Car> cars(1);
    cars[0].id = "old";
    JsonReport report;
    const bool clean = loadJson(text, [&](JsonReader& r) {
        r.required("cars", cars);
        r.required("colours", cars);
    }, report);
    const std::vector<std::string> errors = {
        "2:10 cars[0].id: expected a string, found the number 7",
        "2:3 cars[0].massKg: is missing",
        "2:36 cars[0].drag: 1.6 is outside 0.1 to 1.5",
        "2:50 cars[0].seats: expected a whole number, found 4.5",
        "2:68 cars[0].gearCount: 256 is outside 0 to 255",
        "2:82 cars[0].siren: expected true or false, found the string \"yes\"",
        "3:13 cars[0].drive: \"awd\" is none of front, rear, all",
        "3:29 cars[0].sizeM: expected 3 items, found 2",
        "3:50 cars[0].plate: expected an array, found an object",
        "3:73 cars[0].gears[1]: expected a number, found the string \"2\"",
        "3:78 cars[0].gears[2]: 9 is outside 0.2 to 6",
        "3:81 cars[0].gears[3]: expected a number, found null",
        "4:48 cars[0].doors[1].side: is missing",
        "4:61 cars[0].doors[1].angleDeg: -1 is outside 0 to 120",
        "4:66 cars[0].doors[2]: expected an object, found the number 5",
        "4:80 cars[0].engine: expected an object, found an array",
        "5:3 cars[1]: expected an object, found the string \"none\"",
        "6:43 cars[2].drive: expected one of the names front, rear, all, found null",
        "1:1 colours: is missing",
    };
    const std::vector<std::string> unknown = {
        "4:43 cars[0].doors[0].angelDeg: nobody asks for this key",
        "2:22 cars[0].masKg: nobody asks for this key",
        "6:90 cars[2].engine[\"fuel tank\"]: nobody asks for this key",
        "7:12 cras: nobody asks for this key",
    };
    BL_EXPECT(!clean && !report.clean() && report.errors.size() == errors.size() && report.unknownKeys.size() == unknown.size());
    for (std::size_t i = 0; i < errors.size(); i++) {
        const std::string s = i < report.errors.size() ? lineOf(report.errors[i]) : "nothing";
        BL_EXPECT(s == errors[i]);
        if (s != errors[i]) std::printf("  %s, not %s\n", s.c_str(), errors[i].c_str());
    }
    for (std::size_t i = 0; i < unknown.size(); i++) {
        const std::string s = i < report.unknownKeys.size() ? lineOf(report.unknownKeys[i]) : "nothing";
        BL_EXPECT(s == unknown[i]);
        if (s != unknown[i]) std::printf("  %s, not %s\n", s.c_str(), unknown[i].c_str());
    }
    // what is wrong leaves the old value: the list as a whole, and each field of a struct
    BL_EXPECT(cars.size() == 1 && cars[0].id == "old");
    Car first;
    JsonReport again;
    BL_EXPECT(!JsonReader(parse(text).value["cars"][0], again).read(first));
    BL_EXPECT(again.errors.size() == 16 && again.unknownKeys.size() == 2);
    BL_EXPECT(first.id == "unnamed" && first.massKg == 1000.0 && first.drag == 0.3 && first.seats == 5);
    BL_EXPECT(first.gearCount == 6 && first.gears.size() == 1 && first.doors.empty() && first.drive == Drive::Rear);
    // the text for a log: a line for each, and no more than wanted
    const std::string log = report.str(2);
    BL_EXPECT(contains(log, "line 2, column 10: cars[0].id: expected a string, found the number 7\n"));
    BL_EXPECT(contains(log, "... and 17 more\n") && std::count(log.begin(), log.end(), '\n') == 6);

    // a text that is not JSON: one error, and nothing is touched
    JsonReport broken;
    BL_EXPECT(!loadJson("[{\"id\": \"van\",}]", cars, broken) && broken.errors.size() == 1 && cars.size() == 1);
    BL_EXPECT(broken.str() == "line 1, column 15: expected a key in double quotes, found '}'\n");
}

BL_TEST(json_reader_other_ways) {
    // objects whose keys are data, fields of two kinds, checks of your own, values as they are
    const std::string text = R"({"strings": {"weather.rain": "Rain", "ok": 3}, "spawn": [2, 4], "speed": 3,
 "extra": {"a": [1]}, "note": "x"})";
    JsonReport report;
    std::vector<std::string> keys;
    double least = 0.0, most = 0.0;
    Json extra;
    const auto range = [&](JsonReader& r) {
        std::array<double, 2> ends{};
        if (r.value().isNumber()) {
            r.read(least);
            most = least;
        } else if (r.read(ends, 0, 10)) {
            least = ends[0];
            most = ends[1];
        }
    };
    const bool clean = loadJson(text, [&](JsonReader& r) {
        r.required("strings", [&](JsonReader& s) {
            s.eachKey([&](const std::string& key, JsonReader& v) {
                std::string shown;
                if (v.read(shown)) keys.push_back(key);
            });
        });
        BL_EXPECT(r.optional("spawn", range) && least == 2.0 && most == 4.0);
        BL_EXPECT(r.optional("speed", range) && least == 3.0 && most == 3.0);
        BL_EXPECT(r.optional("extra", extra) && !r.optional("nothing", extra));
        BL_EXPECT(r.has("note") && !r.has("title"));
        r.error("note", "is too short");
        r.error("is not finished");
    }, report);
    BL_EXPECT(!clean && report.unknownKeys.empty() && writeJson(extra) == R"({"a":[1]})");
    BL_EXPECT(keys.size() == 1 && keys[0] == "weather.rain");
    BL_EXPECT(report.str() == "line 1, column 44: strings.ok: expected a string, found the number 3\n"
                              "line 2, column 31: note: is too short\nline 1, column 1: is not finished\n");

    // the ends of the whole numbers: 2^53 - 1 is the last that no other one can be mistaken for
    i64 big = 0;
    u32 unsignedOne = 7;
    JsonReport ends;
    BL_EXPECT(loadJson("9007199254740991", big, ends) && big == 9007199254740991 && loadJson("-2.5e1", big, ends) && big == -25);
    BL_EXPECT(!loadJson("9007199254740992", big, ends) && !loadJson("9007199254740993", big, ends) && big == -25);
    BL_EXPECT(loadJson("4294967295", unsignedOne, ends) && unsignedOne == 4294967295u);
    BL_EXPECT(!loadJson("4294967296", unsignedOne, ends) && !loadJson("-1", unsignedOne, ends) && unsignedOne == 4294967295u);
    BL_EXPECT(ends.errors.size() == 4 && ends.errors[3].text == "-1 is outside 0 to 4294967295");
    float single = 0.0f;
    BL_EXPECT(loadJson("0.1", single, ends) && single == 0.1f && !loadJson("1e39", single, ends) && single == 0.1f);
    // values as they are, in a list: nobody has to ask for their keys
    std::vector<Json> any;
    JsonReport none;
    BL_EXPECT(loadJson(R"([{"a": 1}, 2])", any, none) && any.size() == 2 && any[0]["a"].number() == 1.0);
    // values made in code have no place, and may hold what a text cannot
    const Json made = Json::object({{"x", std::numeric_limits<double>::quiet_NaN()}});
    JsonReport own;
    double x = 1.0;
    BL_EXPECT(!JsonReader(made, own).required("x", x) && x == 1.0 && own.str() == "x: the number is not finite\n");
}

BL_TEST(json_speed) {
    // printed only: how long a file takes depends on the machine (and the sanitizers slow it down several times)
    Rng r(9);
    std::string text = "{\"objects\": [";
    while (text.size() < 4000000) {
        text += text.size() > 20 ? ",\n" : "\n";
        text += R"( {"mesh": "kit/facade_)" + std::to_string(r.below(400)) + R"(", "position": [)";
        for (int i = 0; i < 3; i++) text += printed("%.*f, ", 3, r.range(0.0, 60.0));
        text += printed("%.*f], \"yawDeg\": ", 1, r.range(0.0, 60.0));
        text += printed("%.*f, \"lit\": true}", 1, r.range(0.0, 360.0));
    }
    text += "\n]}\n";
    using Clock = std::chrono::steady_clock;
    const auto msBetween = [](Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    const Clock::time_point start = Clock::now();
    const JsonResult parsed = parseJson(text);
    const Clock::time_point middle = Clock::now();
    const std::string written = writeJson(parsed.value, 1);
    const Clock::time_point end = Clock::now();
    std::printf("json: a scene of %.1f MB is read in %.0f ms and written in %.0f ms\n", static_cast<double>(text.size()) / 1e6,
                msBetween(start, middle), msBetween(middle, end));
    BL_EXPECT(parsed.ok() && parsed.value["objects"].items().size() > 30000 && !written.empty());
}
