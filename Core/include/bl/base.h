// Borderline's rules in plain C++20, shared by the game (Source/Borderline/Rules) and the tests that run without Unreal.
//
// Conventions for everything under Core/:
// - No Unreal, no operating system, no clock, no files, no threads, no exceptions, no RTTI, no globals that change.
//   What a function needs comes in as an argument, so a test can set it and a save can keep it.
// - The same input gives the same output on every machine: random numbers only from bl::Rng.
// - SI units: metres, seconds, kilograms, degrees Celsius, lux, lumens. A name says so where it does not follow that:
//   speedKmh, angleDeg. Angles are radians unless the name ends in Deg. Compass angles run clockwise from north.
// - Unreal defines macros called check, verify, ensure, TEXT, PI, IN, OUT and more: do not use those names.
// - Text that a player reads is a string table key ("weather.rain.light"), never a sentence.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace bl {

using i32 = std::int32_t;
using i64 = std::int64_t;
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kDegToRad = kPi / 180.0;
inline constexpr double kRadToDeg = 180.0 / kPi;
inline constexpr double kGravity = 9.80665;   // m/s2

template <class T> constexpr T clampTo(T v, T lo, T hi) { return v < lo ? lo : (hi < v ? hi : v); }
constexpr double saturate(double v) { return clampTo(v, 0.0, 1.0); }
constexpr double lerp(double a, double b, double t) { return a + (b - a) * t; }
// 0 below a, 1 above b, smooth in between (a < b)
constexpr double smoothstep(double a, double b, double v) {
    const double t = saturate((v - a) / (b - a));
    return t * t * (3.0 - 2.0 * t);
}
// Where v lies between a and b, 0 to 1
constexpr double inverseLerp(double a, double b, double v) { return a == b ? 0.0 : saturate((v - a) / (b - a)); }
// Moves a value towards a target for dt; the gap closes with this time constant, so the result does not depend on the
// frame rate
inline double approach(double current, double target, double timeConstant, double dt) {
    if (timeConstant <= 0.0) return target;
    return target + (current - target) * std::exp(-dt / timeConstant);
}
// An angle in [0, 360)
inline double wrapDeg(double deg) {
    const double r = std::fmod(deg, 360.0);
    return r < 0.0 ? r + 360.0 : r;
}
// The shorter way from a to b, in (-180, 180]
inline double angleBetweenDeg(double a, double b) {
    const double d = wrapDeg(b - a);
    return d > 180.0 ? d - 360.0 : d;
}

struct Vec2 {
    double x = 0.0, y = 0.0;
    friend constexpr Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
    friend constexpr Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
    friend constexpr Vec2 operator*(Vec2 a, double s) { return {a.x * s, a.y * s}; }
    friend constexpr bool operator==(Vec2 a, Vec2 b) { return a.x == b.x && a.y == b.y; }
};
constexpr double dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
constexpr double cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
inline double length(Vec2 a) { return std::sqrt(dot(a, a)); }

// The two cities. Both keep US Eastern time.
enum class City : u8 { NewYork = 0, Miami = 1 };
inline constexpr std::array<City, 2> kCities = {City::NewYork, City::Miami};
constexpr std::string_view cityId(City c) { return c == City::NewYork ? "nyc" : "miami"; }

}  // namespace bl
