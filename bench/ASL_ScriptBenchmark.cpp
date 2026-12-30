// ============================================================================
//  bench/ASL_ScriptBenchmark.cpp
//  脚本引擎执行基准：为优化决策提供可重复的量化基线
//
//  用法
//  --------------------------------------------------------------------------
//      clang++ -std=c++20 -O2 bench/ASL_ScriptBenchmark.cpp -o build/ScriptBench
//      build/ScriptBench
//
//  约定
//  --------------------------------------------------------------------------
//  * 每个场景先预热一次，再跑 rounds 轮取**最小值**——最小值对后台噪声
//    最不敏感，比平均值更适合比较不同实现；
//  * 编译与执行分开计时：变异的是 VM，不是前端；
//  * 修改 VM 前后各跑一次，记录到工作日志再决定是否保留改动。
// ============================================================================

#include "../ASL/Scripting/ScriptEngine.h"

#include <algorithm>
#include <chrono>
#include <cstdio>

using namespace ASL;
using namespace ASL::Scripting;

namespace
{
    struct BenchmarkCase final
    {
        const char* Name;
        ScriptLanguage Language;
        const char* Source;
        int Repetitions;
    };

    void RunCase(const BenchmarkCase& benchmark, int rounds)
    {
        ScriptEngine engine;
        engine.SetMaxSteps(500000000);
        const ScriptModule module = engine.Compile(benchmark.Language,
                                                   StringView(benchmark.Source));
        if (!module.Success)
        {
            std::printf("%-26s  COMPILE ERROR\n", benchmark.Name);
            return;
        }
        SizeType instructions = 0;
        for (const ScriptChunk& chunk : module.Chunks) { instructions += chunk.Code.Count(); }

        ScriptResult result;
        engine.Execute(module, result);   // 预热
        double best = 1.0e18;
        for (int round = 0; round < rounds; ++round)
        {
            const auto start = std::chrono::steady_clock::now();
            for (int i = 0; i < benchmark.Repetitions; ++i)
            {
                engine.Execute(module, result);
            }
            const auto end = std::chrono::steady_clock::now();
            const double ms = std::chrono::duration<double, std::milli>(end - start).count();
            best = (std::min)(best, ms);
        }
        std::printf("%-26s %8.2f ms  instr=%-4zu result=%g\n",
                    benchmark.Name, best, static_cast<size_t>(instructions),
                    result.Value.AsNumber());
    }
}

int main()
{
    static const BenchmarkCase cases[] = {
        {"loop accumulate 100k", ScriptLanguage::JavaScript,
         "let s = 0; for (let i = 0; i < 100000; i++) s += i; s;", 3},
        {"while accumulate 100k", ScriptLanguage::JavaScript,
         "let s = 0; let i = 0; while (i < 100000) { s += i; i = i + 1; } s;", 3},
        {"fib(20) recursion", ScriptLanguage::JavaScript,
         "function fib(n) { return n < 2 ? n : fib(n-1) + fib(n-2); } fib(20);", 3},
        {"object field 100k", ScriptLanguage::JavaScript,
         "let o = { x: 0 }; for (let i = 0; i < 100000; i++) { o.x = o.x + 1; } o.x;", 3},
        {"array index 100k", ScriptLanguage::JavaScript,
         "let a = [0, 0, 0, 0]; for (let i = 0; i < 100000; i++) "
         "{ a[i % 4] = a[i % 4] + 1; } a[0];", 3},
        {"string concat 10k", ScriptLanguage::JavaScript,
         "let s = ''; for (let i = 0; i < 10000; i++) { s = s + 'x'; } s.length;", 3},
        {"nested loop 300x300", ScriptLanguage::JavaScript,
         "let s = 0; for (let i = 0; i < 300; i++) { for (let j = 0; j < 300; j++) "
         "{ s = s + i * j; } } s;", 3},
        {"closure counter 100k", ScriptLanguage::JavaScript,
         "function make() { let n = 0; return function() { n = n + 1; return n; }; } "
         "let c = make(); let t = 0; for (let i = 0; i < 100000; i++) t = c(); t;", 3},
        {"switch dispatch 100k", ScriptLanguage::JavaScript,
         "let s = 0; for (let i = 0; i < 100000; i++) { switch (i % 4) { "
         "case 0: s += 1; break; case 1: s += 2; break; "
         "case 2: s += 3; break; default: s += 4; } } s;", 3},
        {"lua loop 100k", ScriptLanguage::Lua,
         "local s = 0 for i = 1, 100000 do s = s + i end return s", 3},
        {"lua closure 100k", ScriptLanguage::Lua,
         "local function make() local n = 0 "
         "return function() n = n + 1 return n end end "
         "local c = make() local t = 0 for i = 1, 100000 do t = c() end return t", 3},
        {"for-of 100k elements", ScriptLanguage::JavaScript,
         "let a = [1, 2, 3, 4]; let s = 0; "
         "for (let k = 0; k < 25000; k++) { for (let x of a) s += x; } s;", 3},
        {"switch 12 cases 100k", ScriptLanguage::JavaScript,
         "let s = 0; for (let i = 0; i < 100000; i++) { switch (i % 12) { "
         "case 0: s += 1; break; case 1: s += 2; break; case 2: s += 3; break; "
         "case 3: s += 4; break; case 4: s += 5; break; case 5: s += 6; break; "
         "case 6: s += 7; break; case 7: s += 8; break; case 8: s += 9; break; "
         "case 9: s += 10; break; case 10: s += 11; break; "
         "default: s += 12; } } s;", 3},
        {"python for-loop 100k", ScriptLanguage::Python,
         "s = 0\nfor i in range(100000):\n    s += i\ns\n", 3},
        {"python while 100k", ScriptLanguage::Python,
         "s = 0\ni = 0\nwhile i < 100000:\n    s += i\n    i += 1\ns\n", 3},
        {"python fib(18) recursion", ScriptLanguage::Python,
         "def fib(n):\n    if n < 2:\n        return n\n"
         "    return fib(n - 1) + fib(n - 2)\nfib(18)\n", 3}
    };

    std::printf("%-26s %11s  %s\n", "case", "best", "bytecode");
    std::printf("--------------------------------------------------------------\n");
    for (const BenchmarkCase& benchmark : cases)
    {
        RunCase(benchmark, 15);
    }
    return 0;
}
