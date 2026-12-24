// JSON: scenes, cars, missions, dialogue and settings are text files that both the tests and the game read.
//
// Strict after RFC 8259, so that no other program reads a file differently: UTF-8 is checked and nothing may follow the
// value. What the standard leaves open is an error here: a key that comes twice in one object, half a surrogate pair, a
// number too large for a double, more than 64 levels. A byte order mark at the start is skipped.
//
//   loadJson    text -> your own structs, with everything that is wrong in the file as a list (use this for data files)
//   parseJson   text -> Json
//   writeJson   Json -> text
#pragma once
#include "bl/base.h"
#include <concepts>
#include <span>
#include <type_traits>

namespace bl {

// A value: null, true or false, a number, a string, an array, or an object that keeps the order of its keys
class Json {
public:
    enum class Type : u8 { Null = 0, Bool, Number, String, Array, Object };
    struct Member;   // key, value
    using Array = std::vector<Json>;
    using Object = std::vector<Member>;
    static constexpr i32 kMaxDepth = 64;   // arrays and objects inside each other

    Json(std::nullptr_t = nullptr) {}
    template <class B> requires std::is_same_v<B, bool>
    Json(B b) : type_(Type::Bool) { payload_.truth = b; }
    // Every number is a double. 64-bit integers do not compile, because they would lose digits above 2^53 without a word:
    // cast them where they stay small, or keep them as strings (seeds).
    template <class N> requires(std::is_arithmetic_v<N> && !std::is_same_v<N, bool> && !std::is_same_v<N, char> &&
                                (std::is_floating_point_v<N> || sizeof(N) <= 4))
    Json(N n) : type_(Type::Number) { payload_.number = static_cast<double>(n); }
    Json(std::string text);
    Json(std::string_view text) : Json(std::string(text)) {}
    Json(const char* text) : Json(std::string(text)) {}
    // Json::array({1, 2.5, "x"}), Json::object({{"id", "sedan"}, {"seats", 5}}); the keys must differ
    static Json array(Array list = {});
    static Json object(Object list);
    static Json object();

    Json(const Json& other);
    Json(Json&& other) noexcept : payload_(other.payload_), line_(other.line_), column_(other.column_), type_(other.type_) {
        other.type_ = Type::Null;
    }
    Json& operator=(Json other) noexcept {
        std::swap(payload_, other.payload_);
        std::swap(line_, other.line_);
        std::swap(column_, other.column_);
        std::swap(type_, other.type_);
        return *this;
    }
    ~Json() {
        if (type_ >= Type::String) release();
    }

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    // What it holds. Asking for another type is no error and gives the fallback, or something empty.
    bool truth(bool fallback = false) const { return type_ == Type::Bool ? payload_.truth : fallback; }
    double number(double fallback = 0.0) const { return type_ == Type::Number ? payload_.number : fallback; }
    const std::string& string() const;
    const Array& items() const;
    const Object& members() const;
    // The value of a key, nullptr when there is none
    const Json* find(std::string_view key) const;
    Json* find(std::string_view key);
    // The same for reading on: doc["cars"][3]["massKg"].number(). What is not there is null.
    const Json& operator[](std::string_view key) const;
    const Json& operator[](std::size_t i) const;

    // Sets the value of a key, a new one at the end; adds an item. A value of another type is replaced by an empty object
    // or array first. Both return *this.
    Json& set(std::string_view key, Json value);
    Json& add(Json item);

    // Where it began in the text, from 1, the column in characters; 0 for a value made in code
    i32 line() const { return static_cast<i32>(line_); }
    i32 column() const { return static_cast<i32>(column_); }

    // The same values in the same order; where they stood in a text does not count
    friend bool operator==(const Json& a, const Json& b);

private:
    friend class JsonParser;
    void release();

    union Payload {
        double number = 0.0;
        bool truth;
        std::string* string;
        Array* array;
        Object* object;
    };
    Payload payload_;
    u32 line_ = 0;
    u16 column_ = 0;   // 0 as well when it is beyond 65535
    Type type_ = Type::Null;
};

struct Json::Member {
    std::string key;
    Json value;
    friend bool operator==(const Member& a, const Member& b) { return a.key == b.key && a.value == b.value; }
};

// Something that is wrong in a document
struct JsonError {
    std::string path;           // the value, "cars[3].massKg"; empty for the document itself
    std::string text;           // what is wrong with it
    i32 line = 0, column = 0;   // from 1, the column in characters; 0 when it is not known
    std::string str() const;    // "line 12, column 5: cars[3].massKg: 12 is outside 300 to 40000"
};

struct JsonResult {
    Json value;        // null after an error
    JsonError error;   // the first one in the text; no text when there is none
    bool ok() const { return error.text.empty(); }
};
JsonResult parseJson(std::string_view text);

// The same value gives the same text on every machine: the keys in their order, and numbers with the fewest digits that
// read back to the same double, with an exponent only below 0.0001 and from 1e+16 on, as Python writes them.
// indent 0 writes one line without blanks. With 1 or 2 blanks every value gets its own line, but arrays of up to 16
// numbers stay on one, and the text ends with a line break.
// What JSON cannot say is changed: a number that is not finite becomes null, a byte that is not UTF-8 becomes U+FFFD.
std::string writeJson(const Json& value, i32 indent = 0);

// ---- reading into structs ----------------------------------------------------------------------------------------------

// What loadJson found
struct JsonReport {
    std::vector<JsonError> errors;
    std::vector<JsonError> unknownKeys;   // keys that nobody asked for: mostly typing errors
    bool clean() const { return errors.empty() && unknownKeys.empty(); }
    std::string str(std::size_t most = 100) const;   // a line for each, but not for more than this of either kind
};

class JsonReader;
template <class T> concept JsonStruct = requires(JsonReader& r, T& t) { readJson(r, t); };

// Fills variables from a document, field by field. It knows where it is, goes on after an error, and leaves a variable as
// it was when its field is missing or wrong: a struct's own values are the defaults. A struct says once how it is read:
//
//     struct Car { std::string id; double massKg = 0.0, drag = 0.3; Drive drive = Drive::Rear; std::vector<Door> doors; };
//     void readJson(JsonReader& r, Car& c) {
//         r.required("id", c.id);
//         r.required("massKg", c.massKg, 300, 40000);   // from 300 to 40000, both ends included
//         r.optional("drag", c.drag, 0.1, 1.5);
//         r.required("drive", c.drive, kDriveNames);    // an array of names in the order of the enum's values
//         r.required("doors", c.doors);                 // each one through readJson(JsonReader&, Door&)
//     }
//     JsonReport report;
//     std::vector<Car> cars;
//     if (!loadJson(text, cars, report)) log(report.str());
//
// Instead of a struct, a function that takes a JsonReader& does as well: r.required("engine", [&](JsonReader& e) { ... }).
class JsonReader {
public:
    static constexpr double kLowest = std::numeric_limits<double>::lowest(), kHighest = std::numeric_limits<double>::max();

    // For a document that is parsed already: JsonReader(document, report).read(cars)
    JsonReader(const Json& document, JsonReport& report) : value_(document), report_(report) {}
    JsonReader(const JsonReader&) = delete;
    JsonReader& operator=(const JsonReader&) = delete;

    // A field of this object. True when it was there and nothing in it is wrong. The rules are those of read().
    template <class T, class... Rules> bool required(std::string_view key, T&& out, const Rules&... rules) {
        const Json* v = member(key, true);
        return v != nullptr && JsonReader(*v, report_, this, key, 0).read(out, rules...);
    }
    template <class T, class... Rules> bool optional(std::string_view key, T&& out, const Rules&... rules) {
        const Json* v = member(key, false);
        return v != nullptr && JsonReader(*v, report_, this, key, 0).read(out, rules...);
    }
    // Is the field there? Counts as asking for it.
    bool has(std::string_view key) { return member(key, false) != nullptr; }

    // The value itself
    bool read(bool& out);
    bool read(std::string& out);
    bool read(Json& out);   // as it is, with everything in it
    // A number from lo to hi. An integer must be whole, fit its type and stay below 2^53, where doubles are exact.
    template <class N> requires(std::is_arithmetic_v<N> && !std::is_same_v<N, bool> && !std::is_same_v<N, char> && sizeof(N) <= 8)
    bool read(N& out, double lo = kLowest, double hi = kHighest) {
        constexpr double exact = 9007199254740991.0;
        constexpr bool whole = std::is_integral_v<N>, wide = whole && sizeof(N) > 4;
        constexpr double least = wide ? (std::is_signed_v<N> ? -exact : 0.0) : static_cast<double>(std::numeric_limits<N>::lowest());
        constexpr double most = wide ? exact : static_cast<double>(std::numeric_limits<N>::max());
        double v = 0.0;
        if (!readNumber(v, std::max(lo, least), std::min(hi, most), whole)) return false;
        out = static_cast<N>(v);
        return true;
    }
    // An enum by its name; the names in the order of the values 0, 1, 2 ...
    template <class E> requires std::is_enum_v<E>
    bool read(E& out, std::span<const std::string_view> names) {
        std::size_t i = 0;
        if (!readName(i, names)) return false;
        out = static_cast<E>(i);
        return true;
    }
    // [x, y]
    bool read(Vec2& out, double lo = kLowest, double hi = kHighest);
    // An array of exactly N items, or of any number; the rules are for each item
    template <class T, std::size_t N, class... Rules> bool read(std::array<T, N>& out, const Rules&... rules) {
        std::array<T, N> all = out;
        if (!isArray(N) || !each([&](JsonReader& r, std::size_t i) { r.read(all[i], rules...); })) return false;
        out = std::move(all);
        return true;
    }
    template <class T, class... Rules> bool read(std::vector<T>& out, const Rules&... rules) {
        std::vector<T> all;
        all.reserve(value_.items().size());
        const bool fine = each([&](JsonReader& r) {
            T item{};
            r.read(item, rules...);
            all.push_back(std::move(item));
        });
        if (fine) out = std::move(all);
        return fine;
    }
    // A struct with a readJson, or a function. Afterwards the keys it did not ask for are known.
    template <class T> requires JsonStruct<T>
    bool read(T& out) {
        const std::size_t before = report_.errors.size();
        readJson(*this, out);
        return finish(before);
    }
    template <class F> requires std::invocable<F&, JsonReader&>
    bool read(F& function) {
        const std::size_t before = report_.errors.size();
        function(*this);
        return finish(before);
    }

    // Calls function(JsonReader&) or function(JsonReader&, std::size_t) for each item of this array
    template <class F> bool each(F&& function) {
        const std::size_t before = report_.errors.size();
        if (!isArray()) return false;
        std::size_t i = 0;
        for (const Json& v : value_.items()) {
            JsonReader r(v, report_, this, {}, i);
            if constexpr (std::is_invocable_v<F&, JsonReader&, std::size_t>) function(r, i);
            else function(r);
            r.finish(before);
            i++;
        }
        return report_.errors.size() == before;
    }
    // Calls function(const std::string& key, JsonReader&) for each member of this object, for objects whose keys are data
    template <class F> bool eachKey(F&& function) {
        const std::size_t before = report_.errors.size();
        if (!isObject()) return false;
        askedForAll_ = true;
        for (const Json::Member& m : value_.members()) {
            JsonReader r(m.value, report_, this, m.key, 0);
            function(m.key, r);
            r.finish(before);
        }
        return report_.errors.size() == before;
    }

    // For checks of your own: puts an error on this value, or on one of its fields. Always false.
    bool error(std::string text);
    bool error(std::string_view key, std::string text);
    // The value as it is, for a field that may be of two kinds. Looking at it does not count as asking for its keys.
    const Json& value() const { return value_; }
    std::string path() const;   // "cars[3].massKg", empty for the document itself

private:
    JsonReader(const Json& v, JsonReport& report, const JsonReader* parent, std::string_view key, std::size_t index)
        : value_(v), report_(report), parent_(parent), key_(key), index_(index) {}
    const Json* member(std::string_view key, bool needed);
    bool isObject();
    bool isArray();
    bool isArray(std::size_t size);
    bool wrongType(const std::string& expected);
    bool readNumber(double& out, double lo, double hi, bool whole);
    bool readName(std::size_t& out, std::span<const std::string_view> names);
    bool finish(std::size_t errorsBefore);

    const Json& value_;
    JsonReport& report_;
    const JsonReader* parent_ = nullptr;
    std::string_view key_;   // in the parent; without one it is the parent's item index_
    std::size_t index_ = 0;
    std::vector<bool> asked_;   // which members somebody asked for
    bool askedForAll_ = false;
    bool wrongType_ = false;    // said once is enough
};

// Reads a text into a struct, a vector, or whatever else JsonReader::read takes. True when the file is clean: no errors and
// no unknown keys. A text that is not JSON leaves `out` alone and gives one error with its line and column.
template <class T> bool loadJson(std::string_view text, T&& out, JsonReport& report) {
    const std::size_t before = report.errors.size() + report.unknownKeys.size();
    JsonResult r = parseJson(text);
    if (r.ok()) JsonReader(r.value, report).read(out);
    else report.errors.push_back(std::move(r.error));
    return report.errors.size() + report.unknownKeys.size() == before;
}

}  // namespace bl
