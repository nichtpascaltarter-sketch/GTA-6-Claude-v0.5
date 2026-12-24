// Vectors and rotations in three dimensions, in the frame that Unreal uses: x forward, y right, z up (left-handed), metres.
// The cross product is the usual component formula and a quaternion turns a vector as Unreal's does, so the numbers pass
// between the two as they are. With that formula a positive turn
// - about z goes from x to y: to the right, clockwise from above,
// - about y goes from z to x: the nose goes down,
// - about x goes from y to z: the right side goes up.
#pragma once
#include "bl/base.h"

namespace bl {

struct Vec3 {
    double x = 0.0, y = 0.0, z = 0.0;
    friend constexpr Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    friend constexpr Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    friend constexpr Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
    friend constexpr Vec3 operator*(Vec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
    friend constexpr Vec3 operator*(double s, Vec3 a) { return a * s; }
    friend constexpr Vec3& operator+=(Vec3& a, Vec3 b) { return a = a + b; }
    friend constexpr Vec3& operator-=(Vec3& a, Vec3 b) { return a = a - b; }
    friend constexpr bool operator==(const Vec3& a, const Vec3& b) = default;
};
constexpr double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(Vec3 a) { return std::sqrt(dot(a, a)); }
// The direction of a, length 1; the fallback where a is too short to have one
inline Vec3 normalized(Vec3 a, Vec3 fallback = {0.0, 0.0, 1.0}) {
    const double l = length(a);
    return l > 1e-12 ? a * (1.0 / l) : fallback;
}

// A rotation, length 1. The default turns nothing.
struct Quat {
    double x = 0.0, y = 0.0, z = 0.0, w = 1.0;
    // a * b turns by b first, then by a (as in Unreal)
    friend constexpr Quat operator*(Quat a, Quat b) {
        return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    }
    friend constexpr bool operator==(const Quat& a, const Quat& b) = default;
};
// The turn back
constexpr Quat conjugate(Quat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat normalized(Quat q) {
    const double l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-12 ? Quat{q.x / l, q.y / l, q.z / l, q.w / l} : Quat{};
}
// From the body's axes into the world's
constexpr Vec3 rotate(Quat q, Vec3 v) {
    const Vec3 u{q.x, q.y, q.z}, t = 2.0 * cross(u, v);
    return v + q.w * t + cross(u, t);
}
// From the world's axes into the body's
constexpr Vec3 unrotate(Quat q, Vec3 v) { return rotate(conjugate(q), v); }

inline Quat quatFromAxisAngle(Vec3 unitAxis, double angle) {
    const double s = std::sin(0.5 * angle);
    return {unitAxis.x * s, unitAxis.y * s, unitAxis.z * s, std::cos(0.5 * angle)};
}
// Where a body points after it has turned with this angular velocity (rad/s, world axes) for dt
inline Quat turned(Quat q, Vec3 angularVelocity, double dt) {
    const double rate = length(angularVelocity);
    return rate < 1e-12 ? q : normalized(quatFromAxisAngle(angularVelocity * (1.0 / rate), rate * dt) * q);
}

}  // namespace bl
