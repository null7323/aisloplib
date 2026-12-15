// ============================================================================
//  bench/ASL_HeavyBenchmark.cpp
//  重型设施吞吐：类型语言编译+执行 / GUI 标记构建 / GUI 代码生成
//
//  用法：./build.sh heavybench
//
//  说明
//  --------------------------------------------------------------------------
//  记录单次端到端成本（含词法、解析、类型检查与执行 / 控件树构建），
//  用于观察重型设施的绝对成本与回归，不做跨实现比较。
// ============================================================================

#include "../ASL/Scripting/TypedScript.h"
#include "../ASL/CodeDom/UiMarkup.h"

#include <chrono>
#include <cstdint>
#include <cstdio>

using namespace ASL;
using namespace ASL::Scripting;
using namespace ASL::CodeDom;

namespace
{
    using Clock = std::chrono::high_resolution_clock;
    std::uint64_t g_sink = 0;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename Function>
    double MeasureNanoseconds(Function&& function, int iterations)
    {
        for (int i = 0; i < 100; ++i) { function(); }
        const std::uint64_t begin = NowNanoseconds();
        for (int i = 0; i < iterations; ++i) { function(); }
        const std::uint64_t end = NowNanoseconds();
        return static_cast<double>(end - begin) / static_cast<double>(iterations);
    }
}  // namespace

int main()
{
    const char* script =
        "fn fib(n: int) -> int { if (n < 2) { return n; }"
        " return fib(n - 1) + fib(n - 2); }"
        "let x: int = fib(12);";
    const char* markup =
        "StackPanel spacing=8 padding=12 width=320 height=200 {"
        "  TextBlock text=\"Hello\" fontScale=2 name=title"
        "  Button text=\"OK\" name=ok"
        "  TextBox placeholder=\"Name\" name=input"
        "}";

    const double scriptNs = MeasureNanoseconds([&]()
    {
        TypedScriptProgram program;
        TsDiagnostic diagnostic;
        if (TypedScriptProgram::Compile(StringView(script), program, diagnostic)
            && program.Run(diagnostic))
        {
            TsValue value;
            if (program.GetGlobal(StringView("x"), value)) { g_sink += value.Int; }
        }
        else
        {
            g_sink += 1;
        }
    }, 400);

    const double buildNs = MeasureNanoseconds([&]()
    {
        UiMarkupDocument document;
        UiMarkupDiagnostic diagnostic;
        if (UiMarkup::Build(StringView(markup), document, diagnostic))
        {
            g_sink += document.Names.size();
        }
    }, 2000);

    const double codegenNs = MeasureNanoseconds([&]()
    {
        String code;
        UiMarkupDiagnostic diagnostic;
        if (UiMarkup::GenerateCpp(StringView(markup), code, diagnostic))
        {
            g_sink += code.Length();
        }
    }, 1000);

    std::printf("ASL 重型设施吞吐（单次端到端）\n");
    std::printf("--------------------------------------------------------------\n");
    std::printf("类型语言 fib(12) 编译+执行 : %9.0f ns/op\n", scriptNs);
    std::printf("GUI 标记构建控件树         : %9.0f ns/op\n", buildNs);
    std::printf("GUI 标记生成 C++ 代码      : %9.0f ns/op\n", codegenNs);
    std::printf("--------------------------------------------------------------\n");
    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
