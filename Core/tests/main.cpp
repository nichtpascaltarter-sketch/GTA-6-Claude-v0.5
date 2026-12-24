// Runs every test, or those whose name contains one of the arguments. The exit code is 0 when all pass.
#include "test.h"
#include <cstring>

int main(int argc, char** argv) {
    int ran = 0, failed = 0;
    for (const bltest::Case& c : bltest::cases()) {
        bool wanted = argc < 2;
        for (int i = 1; i < argc; i++) wanted = wanted || std::strstr(c.name, argv[i]) != nullptr;
        if (!wanted) continue;
        const int before = bltest::failures;
        c.run();
        ran++;
        if (bltest::failures != before) {
            failed++;
            std::printf("  in test %s\n", c.name);
        }
    }
    if (ran == 0) {
        std::printf("no test matches\n");
        return 2;
    }
    std::printf("%d tests, %d checks: %s\n", ran, bltest::checks, failed ? "FAILED" : "passed");
    return failed ? 1 : 0;
}
