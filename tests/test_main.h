#pragma once
#include <cmath>
#include <cstdio>
#include <vector>

struct TestCase { const char* name; void (*fn)(); };
std::vector<TestCase>& TestRegistry();
extern int g_checkFailures;

struct TestRegistrar {
    TestRegistrar(const char* n, void (*f)()) { TestRegistry().push_back({n, f}); }
};

#define TEST(name)                                          \
    static void name();                                     \
    static TestRegistrar name##_reg(#name, name);           \
    static void name()

#define CHECK(cond)                                                          \
    do { if (!(cond)) { ++g_checkFailures;                                   \
        std::printf("  %s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); } } while (0)

#define CHECK_NEAR(a, b, eps)                                                \
    do { double _a = (a), _b = (b);                                          \
        if (!(std::fabs(_a - _b) <= (eps))) { ++g_checkFailures;             \
        std::printf("  %s:%d: CHECK_NEAR(%s, %s) failed: %g vs %g\n",        \
                    __FILE__, __LINE__, #a, #b, _a, _b); } } while (0)
