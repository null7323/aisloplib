// ============================================================================
//  bench/ASL_ScriptLangBenchmark.cpp
//  ASL Scripting 与 JavaScript / Python / Lua / C# 同写法对照基准
//  --------------------------------------------------------------------------
//  与 bench/lang/script/{javascript,python,lua,csharp} 下的同名用例逐项
//  使用相同的脚本源码/算法、相同迭代次数与相同冷却轮数（取 7 轮最小值）。
//  ASL 分别输出 General（纯解释 + 静态融合）与 Optimized（插装 + 热点循环
//  x86-64 JIT）两种模式，统一输出 TSV 供 summarize.py 汇总。
//
//  用法：./build.sh scriptlangbench
// ============================================================================

#include "../ASL/Scripting/ScriptEngine.h"

#include <chrono>
#include <cmath>
#include <cstdio>

using namespace ASL;
using namespace ASL::Scripting;

namespace
{
    struct LangCase final
    {
        const char* Name;
        const char* Source;
        double Expected;
        int Repeats;
    };

    // 与 Node / Python / Lua / C# 用例保持相同的迭代次数与重复次数。
    const LangCase Cases[] = {
        {"for_sum",
         "let s = 0; for (let i = 0; i < 100000; i++) { s += i; } s;",
         4999950000.0, 30},
        {"while_sum",
         "let s = 0; let i = 0; while (i < 100000) { s += i; i = i + 1; } s;",
         4999950000.0, 30},
        {"fib_rec",
         "function fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); } fib(20);",
         6765.0, 30},
        {"nested_loop",
         "let s = 0; for (let i = 0; i < 300; i++) { for (let j = 0; j < 300; j++) {"
         " s = s + i * j; } } s;",
         2011522500.0, 30},
        {"closure_counter",
         "function make() { let n = 0; return function() { n = n + 1; return n; }; }"
         " let c = make(); let t = 0; for (let i = 0; i < 100000; i++) { t = c(); } t;",
         100000.0, 15},
        {"switch_dispatch",
         "let s = 0; for (let i = 0; i < 100000; i++) { switch (i % 4) {"
         " case 0: s += 1; break; case 1: s += 2; break; case 2: s += 3; break;"
         " default: s += 4; } } s;",
         250000.0, 30},
        {"array_update",
         "let a = [0, 0, 0, 0]; for (let i = 0; i < 100000; i++) {"
         " a[i % 4] = a[i % 4] + 1; } a[0];",
         25000.0, 30},
        {"object_update",
         "let o = { x: 0 }; for (let i = 0; i < 100000; i++) { o.x = o.x + 1; } o.x;",
         100000.0, 30},
        {"string_concat",
         "let s = ''; for (let i = 0; i < 10000; i++) { s = s + 'x'; } s.length;",
         10000.0, 60},
    };

    constexpr int Rounds = 7;

    bool CloseEnough(double actual, double expected)
    {
        return std::fabs(actual - expected) <= std::fabs(expected) * 1e-9 + 1e-6;
    }
}

namespace
{
    struct ModeState final
    {
        ScriptEngine Engine;
        ScriptModule Module;
        ScriptResult Result;
        double Best = 1.0e300;
        const char* Name = "";
        bool Valid = false;
    };

    void Prepare(ModeState& state, ScriptExecutionMode mode, const char* name,
                 const LangCase& item)
    {
        state.Name = name;
        state.Engine.SetMaxSteps(500000000);
        state.Engine.SetExecutionMode(mode);
        state.Engine.SetJitHotThreshold(64);
        state.Module = state.Engine.Compile(ScriptLanguage::JavaScript,
                                            StringView(item.Source));
        if (!state.Module.Success ||
            !state.Engine.Execute(state.Module, state.Result) ||
            !CloseEnough(state.Result.Value.AsNumber(), item.Expected))
        {
            std::printf("ERROR\tASL\t%s\t%s\tresult=%g expected=%g\n", name, item.Name,
                        state.Result.Value.AsNumber(), item.Expected);
            return;
        }
        state.Valid = true;
    }

    void Measure(ModeState& state, const LangCase& item)
    {
        if (!state.Valid) { return; }
        const auto start = std::chrono::steady_clock::now();
        for (int repeat = 0; repeat < item.Repeats; ++repeat)
        {
            if (!state.Engine.Execute(state.Module, state.Result))
            {
                state.Best = -1.0;
                return;
            }
        }
        const auto end = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(end - start).count() /
                          static_cast<double>(item.Repeats);
        if (ms < state.Best) { state.Best = ms; }
    }
}

int main()
{
    for (const LangCase& item : Cases)
    {
        // 两种模式逐轮交替计时，抵消 CPU 频率/温度漂移带来的系统偏差。
        ModeState general;
        ModeState optimized;
        Prepare(general, ScriptExecutionMode::General, "general", item);
        Prepare(optimized, ScriptExecutionMode::Optimized, "optimized", item);
        for (int round = 0; round < Rounds; ++round)
        {
            Measure(general, item);
            Measure(optimized, item);
        }
        for (const ModeState* state : {&general, &optimized})
        {
            if (!state->Valid) { continue; }
            std::printf("RESULT\tASL\t%s\t%s\t%.4f\t%.0f\n", state->Name, item.Name,
                        state->Best, state->Result.Value.AsNumber());
        }
    }
    return 0;
}
