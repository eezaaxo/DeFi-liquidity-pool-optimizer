// test_util.h - tiny test helper (no external library needed)
#pragma once
#include <cmath>
#include <cstdlib>
#include <iostream>

static int g_failed = 0;
static int g_total = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        g_total++;                                                               \
        if (!(cond)) {                                                           \
            g_failed++;                                                          \
            std::cout << "  FAILED line " << __LINE__ << ": " #cond << "\n";    \
        }                                                                        \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

inline int finish(const char* name) {
    std::cout << name << ": " << (g_total - g_failed) << "/" << g_total << " checks passed\n";
    return g_failed == 0 ? 0 : 1;
}
