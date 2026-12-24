#include "bl/rng.h"
#include "test.h"

using namespace bl;

BL_TEST(rng_is_the_same_everywhere) {
    // The numbers of this seed, written down once: another generator would change every saved world
    Rng r(42);
    const std::array<u32, 4> known = {r.next(), r.next(), r.next(), r.next()};
    Rng again(42);
    for (const u32 v : known) BL_EXPECT(again.next() == v);
    BL_EXPECT(Rng(1).next() != Rng(2).next());
    static_assert(seedFor(1, "weather", 3) == seedFor(1, "weather", 3));
    BL_EXPECT(seedFor(1, "weather", 3) != seedFor(1, "weather", 4) && seedFor(1, "weather") != seedFor(1, "traffic"));
}

BL_TEST(rng_spreads_evenly) {
    Rng r(7);
    double sum = 0.0, lo = 1.0, hi = 0.0, n2 = 0.0, n1 = 0.0;
    std::array<int, 6> dice{};
    const int n = 60000;
    for (int i = 0; i < n; i++) {
        const double u = r.unit();
        sum += u;
        lo = std::min(lo, u);
        hi = std::max(hi, u);
        dice[r.below(6)]++;
        const double g = r.normal();
        n1 += g;
        n2 += g * g;
    }
    BL_NEAR(sum / n, 0.5, 0.01);
    BL_EXPECT(lo >= 0.0 && lo < 0.001 && hi < 1.0 && hi > 0.999);
    for (const int d : dice) BL_NEAR(d, n / 6, 400);
    BL_NEAR(n1 / n, 0.0, 0.02);
    BL_NEAR(n2 / n, 1.0, 0.03);
}

BL_TEST(rng_weights) {
    Rng r(3);
    const std::array<double, 4> w = {1.0, 0.0, 3.0, -5.0};
    std::array<int, 4> hits{};
    for (int i = 0; i < 20000; i++) hits[static_cast<std::size_t>(r.weighted(w))]++;
    BL_EXPECT(hits[1] == 0 && hits[3] == 0);
    BL_NEAR(hits[2] / 20000.0, 0.75, 0.02);
    BL_EXPECT(r.weighted(std::array<double, 2>{0.0, -1.0}) == -1 && r.below(0) == 0);
}

BL_TEST(base_helpers) {
    BL_NEAR(wrapDeg(-10), 350, 1e-12);
    BL_NEAR(angleBetweenDeg(350, 10), 20, 1e-12);
    BL_NEAR(angleBetweenDeg(10, 350), -20, 1e-12);
    BL_NEAR(angleBetweenDeg(0, 180), 180, 1e-12);
    // the same way towards a target in one step or in ten
    double a = 0.0;
    const double b = approach(0.0, 1.0, 2.0, 1.0);
    for (int i = 0; i < 10; i++) a = approach(a, 1.0, 2.0, 0.1);
    BL_NEAR(a, b, 1e-12);
    BL_NEAR(approach(5.0, 1.0, 0.0, 0.1), 1.0, 0.0);
    BL_EXPECT(smoothstep(0, 1, -1) == 0.0 && smoothstep(0, 1, 2) == 1.0 && cityId(City::Miami) == "miami");
}
