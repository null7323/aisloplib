// ============================================================================
//  Extension/Tests/ExtensionTests.cpp
//  Extension 独立测试入口：不依赖主库 tests/ASL_Tests.cpp。
//  各批次测试文件位于 Extension/Tests/Batches/，通过 EX_REGISTER 注册。
// ============================================================================

#include "../Extension.h"
#include "ExTestsCommon.h"

namespace ExTests
{
    int Checks = 0;
    int Failures = 0;
    std::vector<TestFn>& Registry()
    {
        static std::vector<TestFn> tests;
        return tests;
    }
    void Register(TestFn fn) { Registry().push_back(fn); }
    void Check(bool condition, const char* expression, const char* file, int line)
    {
        ++Checks;
        if (!condition)
        {
            ++Failures;
            std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, expression);
        }
    }
}

int main()
{
    for (const auto fn : ExTests::Registry()) { fn(); }
    std::printf("[Extension/Tests] tests=%zu checks=%d failures=%d\n",
                ExTests::Registry().size(), ExTests::Checks, ExTests::Failures);
    return ExTests::Failures == 0 ? 0 : 1;
}
