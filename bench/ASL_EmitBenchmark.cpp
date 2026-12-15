// ============================================================================
//  bench/ASL_EmitBenchmark.cpp
//  ILGenerator 字符串/成员引用去重：Dictionary 旁路索引 vs 线性扫描
//
//  场景：
//    * repeated —— 少量唯一值、大量重复引用（缓存热点）；
//    * unique   —— 全部唯一，测试表增长与插入成本。
//  线性基线使用 std::vector<std::string> + std::find 模拟旧的
//  List::IndexOf 逐项比较。
// ============================================================================

#include "../ASL/Reflection/Emit/ILGenerator.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

using namespace ASL;
using namespace ASL::Reflection::Emit;

namespace
{
    using Clock = std::chrono::steady_clock;

    double Milliseconds(Clock::time_point start, Clock::time_point end)
    {
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    double LinearDedup(const std::vector<std::string>& values)
    {
        std::vector<std::string> table;
        std::size_t sink = 0;
        const auto start = Clock::now();
        for (const std::string& value : values)
        {
            const auto position = std::find(table.begin(), table.end(), value);
            std::size_t index;
            if (position == table.end())
            {
                index = table.size();
                table.push_back(value);
            }
            else
            {
                index = static_cast<std::size_t>(position - table.begin());
            }
            sink += index;
        }
        const auto end = Clock::now();
        std::printf("  linear   table=%zu sink=%zu\n", table.size(),
                    static_cast<std::size_t>(sink % 97));
        return Milliseconds(start, end);
    }

    double GeneratorStrings(const std::vector<std::string>& values)
    {
        ILGenerator generator;
        const auto start = Clock::now();
        for (const std::string& value : values)
        {
            generator.Emit(OpCodes::Ldstr, String(value.c_str()));
        }
        const auto end = Clock::now();
        std::printf("  generator strings=%zu bytes=%zu\n",
                    generator.Strings().Count(),
                    generator.ToBytes().Count());
        return Milliseconds(start, end);
    }

    double GeneratorMembers(const std::vector<std::string>& values)
    {
        ILGenerator generator;
        const auto start = Clock::now();
        for (const std::string& value : values)
        {
            generator.EmitToken(OpCodes::Call, String(value.c_str()));
        }
        const auto end = Clock::now();
        std::printf("  generator members=%zu bytes=%zu\n",
                    generator.MemberReferences().Count(),
                    generator.ToBytes().Count());
        return Milliseconds(start, end);
    }

    void RunScenario(const char* name, std::size_t unique,
                     std::size_t total)
    {
        std::vector<std::string> values;
        values.reserve(total);
        for (std::size_t index = 0; index < total; ++index)
        {
            values.push_back("Demo.Service.Method_" + std::to_string(index % unique)
                             + "(int32)");
        }
        std::printf("[emit] %s unique=%zu total=%zu\n", name, unique, total);
        const double linear = LinearDedup(values);
        const double dictionaryStrings = GeneratorStrings(values);
        const double dictionaryMembers = GeneratorMembers(values);
        std::printf("  time linear=%.2f ms strings=%.2f ms members=%.2f ms\n",
                    linear, dictionaryStrings, dictionaryMembers);
        std::printf("  speedup strings=%.2fx members=%.2fx\n",
                    linear / (dictionaryStrings > 0.0 ? dictionaryStrings : 1.0),
                    linear / (dictionaryMembers > 0.0 ? dictionaryMembers : 1.0));
    }
}  // namespace

int main()
{
    std::printf("ASL IL emit dedup benchmark\n");
    RunScenario("repeated", 64, 200000);
    RunScenario("mixed", 4096, 40000);
    RunScenario("unique", 8000, 8000);
    return 0;
}
