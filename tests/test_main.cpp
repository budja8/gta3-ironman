#include "test_main.h"

std::vector<TestCase>& TestRegistry() { static std::vector<TestCase> r; return r; }
int g_checkFailures = 0;

TEST(HarnessWorks) { CHECK(1 + 1 == 2); }

int main() {
    int passed = 0, failed = 0;
    for (auto& t : TestRegistry()) {
        int before = g_checkFailures;
        t.fn();
        if (g_checkFailures == before) ++passed;
        else { ++failed; std::printf("FAIL %s\n", t.name); }
    }
    std::printf("%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
