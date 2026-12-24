// Random numbers that are the same on every machine and compiler (the distributions in std:: are not)
#pragma once
#include "bl/base.h"

namespace bl {

// Spreads the bits of a number (splitmix64's finaliser)
constexpr u64 mixBits(u64 x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}
// A seed for a named part of something ("weather" of day 12), so that parts do not share their numbers
constexpr u64 seedFor(u64 seed, std::string_view name, u64 index = 0) {
    u64 h = 0xCBF29CE484222325ull;
    for (const char c : name) h = (h ^ static_cast<u8>(c)) * 0x100000001B3ull;
    return mixBits(seed ^ mixBits(h ^ mixBits(index)));
}

// PCG32: small, fast, good enough for a game, never for secrets
class Rng {
public:
    constexpr explicit Rng(u64 seed = 0) : state_(mixBits(seed)), inc_(mixBits(seed ^ 0xDA3E39CB94B95BDBull) | 1u) { next(); }
    constexpr u32 next() {
        const u64 old = state_;
        state_ = old * 6364136223846793005ull + inc_;
        const u32 x = static_cast<u32>(((old >> 18) ^ old) >> 27), r = static_cast<u32>(old >> 59);
        return (x >> r) | (x << ((32u - r) & 31u));
    }
    // [0, 1)
    constexpr double unit() {
        const u64 hi = next() >> 5, lo = next() >> 6;
        return static_cast<double>((hi << 26) | lo) / 9007199254740992.0;
    }
    constexpr double range(double lo, double hi) { return lo + (hi - lo) * unit(); }
    // 0 to n - 1, every value equally likely (0 for n = 0)
    constexpr u32 below(u32 n) {
        if (n == 0) return 0;
        const u32 limit = (0u - n) % n;
        for (;;) {
            const u32 r = next();
            if (r >= limit) return r % n;
        }
    }
    constexpr bool chance(double p) { return unit() < p; }
    // A normal distribution (mean 0, deviation 1)
    double normal() {
        const double u = 1.0 - unit(), v = unit();
        return std::sqrt(-2.0 * std::log(u)) * std::cos(2.0 * kPi * v);
    }
    // An index, each as likely as its weight (negative weights count as 0). -1 when all are 0.
    template <class Weights> i32 weighted(const Weights& weights) {
        double sum = 0.0;
        for (const double w : weights) sum += std::max(0.0, w);
        if (!(sum > 0.0)) return -1;
        double at = unit() * sum;
        i32 last = -1, i = 0;
        for (const double w : weights) {
            if (w > 0.0) {
                last = i;
                if (at < w) return i;
                at -= w;
            }
            i++;
        }
        return last;
    }

private:
    u64 state_, inc_;
};

}  // namespace bl
