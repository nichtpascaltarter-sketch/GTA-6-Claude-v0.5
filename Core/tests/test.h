// A small test frame: every BL_TEST in any file under Core/tests runs in one program (Core/run_tests.sh).
#pragma once
#include <cmath>
#include <cstdio>
#include <vector>

namespace bltest {
struct Case {
    const char* name;
    void (*run)();
};
inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}
inline int checks = 0, failures = 0;
struct Add {
    Add(const char* name, void (*run)()) { cases().push_back({name, run}); }
};
inline void expect(bool ok, const char* file, int line, const char* what) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAIL %s:%d: %s\n", file, line, what);
}
inline void expectNear(double a, double b, double tolerance, const char* file, int line, const char* what) {
    ++checks;
    if (std::fabs(a - b) <= tolerance) return;   // (a NaN fails)
    ++failures;
    std::printf("FAIL %s:%d: %s: %.9g is not within %.3g of %.9g\n", file, line, what, a, tolerance, b);
}
}  // namespace bltest

#define BL_TEST(name)                                         \
    static void test_##name();                                \
    static const bltest::Add add_##name(#name, &test_##name); \
    static void test_##name()
#define BL_EXPECT(cond) bltest::expect(static_cast<bool>(cond), __FILE__, __LINE__, #cond)
#define BL_NEAR(a, b, tolerance) \
    bltest::expectNear(static_cast<double>(a), static_cast<double>(b), static_cast<double>(tolerance), __FILE__, __LINE__, #a " = " #b)
