// ============================================================================
//  bench/ASL_SortBenchmark.cpp
//  排序全场景对比：本文件原来的 pdqsort / Rust 参考形式 / std::sort
//
//  用法：./build.sh sortbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 每个场景跑 5 遍取最小值，避免 CPU 频率抖动影响结论；
//  * 每次排序后都校验"是否有序"和"元素多重集是否不变"（校验和），
//    防止某个实现在某些输入上悄悄丢数据；
//  * 稳定排序单独一张表（TimSort vs std::stable_sort）。
// ============================================================================

#include "../ASL/Algorithms/Sort.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace ASL;
using namespace ASL::Algorithms;

namespace
{
    using Clock = std::chrono::high_resolution_clock;

    uint64_t Now()
    {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count());
    }

    uint32_t g_seed = 0x12345678u;

    uint32_t NextRandom()
    {
        g_seed ^= g_seed << 13;
        g_seed ^= g_seed >> 17;
        g_seed ^= g_seed << 5;
        return g_seed;
    }

    /// 与顺序无关的校验和（多项式滚动哈希会随排序结果变化，不能用在这里）：
    /// 两个可交换的组合——和、以及乘以黄金比例常数后的和，再加异或。
    uint64_t Checksum(const std::vector<int>& values)
    {
        uint64_t sum = 0;
        uint64_t mixed = 0;
        uint64_t xored = 0;
        for (int value : values)
        {
            const uint64_t raw = static_cast<uint32_t>(value);
            sum += raw;
            mixed += raw * 0x9E3779B97F4A7C15ull;
            xored ^= raw * 0xBF58476D1CE4E5B9ull;
        }
        return sum ^ (mixed << 1) ^ (xored >> 1);
    }

    // ------------------------------------------------------------------------
    //  数据生成
    // ------------------------------------------------------------------------
    using Filler = void (*)(std::vector<int>&);

    void FillRandom(std::vector<int>& values)
    {
        for (int& value : values)
        {
            value = static_cast<int>(NextRandom());
        }
    }

    void FillSorted(std::vector<int>& values)
    {
        for (SizeType i = 0; i < values.size(); ++i)
        {
            values[i] = static_cast<int>(i);
        }
    }

    void FillReverse(std::vector<int>& values)
    {
        for (SizeType i = 0; i < values.size(); ++i)
        {
            values[i] = static_cast<int>(values.size() - i);
        }
    }

    void FillFewUnique(std::vector<int>& values)
    {
        for (int& value : values)
        {
            value = static_cast<int>(NextRandom() % 8);
        }
    }

    void FillFourUnique(std::vector<int>& values)
    {
        for (int& value : values)
        {
            value = static_cast<int>(NextRandom() % 4);
        }
    }

    void FillOrganPipe(std::vector<int>& values)
    {
        const SizeType half = values.size() / 2;
        for (SizeType i = 0; i < half; ++i)
        {
            values[i] = static_cast<int>(i);
            values[values.size() - 1 - i] = static_cast<int>(i);
        }
    }

    void FillAlmostSorted(std::vector<int>& values)
    {
        FillSorted(values);
        // 每 1000 个元素换一对位置
        for (SizeType i = 0; i + 1 < values.size(); i += 1000)
        {
            std::swap(values[i], values[i + 1]);
        }
    }

    void FillAllEqual(std::vector<int>& values)
    {
        std::fill(values.begin(), values.end(), 7);
    }

    void FillSawtooth(std::vector<int>& values)
    {
        for (SizeType i = 0; i < values.size(); ++i)
        {
            values[i] = static_cast<int>(i % 64);
        }
    }

    void FillDescendingRuns(std::vector<int>& values)
    {
        const SizeType run = 32;
        for (SizeType i = 0; i < values.size(); ++i)
        {
            const SizeType group = i / run;
            const SizeType offset = i % run;
            values[i] = static_cast<int>((group + 1) * run - offset);
        }
    }

    void FillPushFront(std::vector<int>& values)
    {
        // 每次都把新元素插到最前面 → 插入排序的天然杀手
        for (SizeType i = 0; i < values.size(); ++i)
        {
            values[i] = static_cast<int>(values.size() - i);
        }
    }

    void FillBinary(std::vector<int>& values)
    {
        for (SizeType i = 0; i < values.size(); ++i)
        {
            values[i] = (i % 2 == 0) ? 0 : 1;
        }
    }

    void FillSortedWithTail(std::vector<int>& values)
    {
        const SizeType body = values.size() * 9 / 10;
        for (SizeType i = 0; i < body; ++i)
        {
            values[i] = static_cast<int>(i);
        }
        for (SizeType i = body; i < values.size(); ++i)
        {
            values[i] = static_cast<int>(NextRandom());
        }
    }

    void FillPipeOrgan(std::vector<int>& values)
    {
        // 1,2,3,...,n/2,n/2,...,3,2,1 —— 与 organ-pipe 类似但带平台
        const SizeType half = values.size() / 2;
        for (SizeType i = 0; i < half; ++i)
        {
            values[i] = static_cast<int>(i + 1);
            values[values.size() - 1 - i] = static_cast<int>(i + 1);
        }
    }

    struct Scenario
    {
        const char* name;
        Filler filler;
    };

    const Scenario g_scenarios[] = {
        {"random", FillRandom},
        {"sorted", FillSorted},
        {"reverse", FillReverse},
        {"few-unique", FillFewUnique},
        {"4-unique", FillFourUnique},
        {"organ-pipe", FillOrganPipe},
        {"almost-sorted", FillAlmostSorted},
        {"all-equal", FillAllEqual},
        {"sawtooth", FillSawtooth},
        {"desc-runs", FillDescendingRuns},
        {"push-front", FillPushFront},
        {"binary", FillBinary},
        {"sorted+tail", FillSortedWithTail},
        {"pipe-organ", FillPipeOrgan},
    };

    // ------------------------------------------------------------------------
    //  被测实现
    // ------------------------------------------------------------------------
    enum class Algorithm
    {
        Current,
        Rust,
        Std,
        Count
    };

    const char* AlgorithmName(Algorithm algorithm)
    {
        switch (algorithm)
        {
        case Algorithm::Current: return "xcl-current";
        case Algorithm::Rust: return "xcl-rust";
        case Algorithm::Std: return "std::sort";
        default: return "?";
        }
    }

    void Run(Algorithm algorithm, std::vector<int>& values)
    {
        switch (algorithm)
        {
        case Algorithm::Current:
        {
            const int limit = static_cast<int>(ASL::Math::FloorLog2(static_cast<UInt64>(values.size())));
            Algorithms::Implementation::PdqSortLoop(values.begin(), values.end(), ASL::Less<int>(), limit);
            break;
        }
        case Algorithm::Rust:
            Algorithms::Implementation::RustPdq::SortRange(values.begin(), values.size(), ASL::Less<int>());
            break;
        case Algorithm::Std:
            std::sort(values.begin(), values.end());
            break;
        default:
            break;
        }
    }

    /// 跑 5 次取最小；返回纳秒。顺便校验结果。
    uint64_t Measure(Algorithm algorithm, const std::vector<int>& source, bool& valid)
    {
        uint64_t best = ~0ull;
        const uint64_t expected = Checksum(source);

        for (int repeat = 0; repeat < 5; ++repeat)
        {
            std::vector<int> working = source;
            const uint64_t started = Now();
            Run(algorithm, working);
            const uint64_t finished = Now();

            if (!std::is_sorted(working.begin(), working.end()))
            {
                std::printf("  !! %-14s 未排好序\n", AlgorithmName(algorithm));
                valid = false;
            }
            else if (Checksum(working) != expected)
            {
                std::printf("  !! %-14s 元素多重集变了\n", AlgorithmName(algorithm));
                valid = false;
            }
            const uint64_t elapsed = finished - started;
            if (elapsed < best)
            {
                best = elapsed;
            }
        }
        return best;
    }

    void PrintHeader(const char* title)
    {
        std::printf("\n%s\n", title);
        std::printf("%-14s %12s %12s %12s   %s\n", "scenario", "xcl-current", "xcl-rust", "std::sort", "winner");
        std::printf("%s\n", std::string(70, '-').c_str());
    }
}

int main()
{
    constexpr SizeType Count = 1u << 20;   // 1M
    std::printf("ASL sort benchmark —— %zu 个 int，5 次取最小（ms）\n", Count);

    bool valid = true;
    uint64_t totals[3] = {0, 0, 0};
    int wins[3] = {0, 0, 0};

    PrintHeader("== 排序（不稳定）==");

    for (const Scenario& scenario : g_scenarios)
    {
        std::vector<int> source(Count);
        scenario.filler(source);

        uint64_t times[3] = {0, 0, 0};
        for (int index = 0; index < 3; ++index)
        {
            times[index] = Measure(static_cast<Algorithm>(index), source, valid);
            totals[index] += times[index];
        }

        int best = 0;
        for (int index = 1; index < 3; ++index)
        {
            if (times[index] < times[best])
            {
                best = index;
            }
        }
        ++wins[best];

        std::printf("%-14s %12.2f %12.2f %12.2f   %s\n", scenario.name,
                    times[0] / 1e6, times[1] / 1e6, times[2] / 1e6,
                    AlgorithmName(static_cast<Algorithm>(best)));
    }

    std::printf("%s\n", std::string(70, '-').c_str());
    std::printf("%-14s %12.2f %12.2f %12.2f   胜场 %d / %d / %d\n", "TOTAL",
                totals[0] / 1e6, totals[1] / 1e6, totals[2] / 1e6, wins[0], wins[1], wins[2]);

    // ------------------------------------------------------------------
    //  规模扫描：看小数组上谁快（插入排序阈值的影响）
    // ------------------------------------------------------------------
    std::printf("\n== 规模扫描（随机数据，us）==\n");
    std::printf("%-10s %14s %14s %14s\n", "n", "xcl-current", "xcl-rust", "std::sort");
    const SizeType sizes[] = {8, 16, 24, 32, 48, 64, 128, 512, 4096, 65536};
    for (SizeType size : sizes)
    {
        std::vector<int> source(size);
        FillRandom(source);

        const uint64_t iterations = size <= 128 ? 200000 : (size <= 4096 ? 5000 : 200);
        uint64_t times[3] = {~0ull, ~0ull, ~0ull};

        for (int index = 0; index < 3; ++index)
        {
            for (int repeat = 0; repeat < 3; ++repeat)
            {
                std::vector<int> working = source;
                const uint64_t started = Now();
                for (uint64_t iteration = 0; iteration < iterations; ++iteration)
                {
                    std::copy(source.begin(), source.end(), working.begin());
                    Run(static_cast<Algorithm>(index), working);
                }
                const uint64_t elapsed = Now() - started;
                if (elapsed < times[index])
                {
                    times[index] = elapsed;
                }
            }
        }

        std::printf("%-10zu %14.3f %14.3f %14.3f\n", size,
                    static_cast<double>(times[0]) / iterations / 1e3,
                    static_cast<double>(times[1]) / iterations / 1e3,
                    static_cast<double>(times[2]) / iterations / 1e3);
    }

    // ------------------------------------------------------------------
    //  非 int 类型：string 与带比较器的结构体
    // ------------------------------------------------------------------
    {
        std::printf("\n== 其它元素类型（1M，ms）==\n");

        // 随机短字符串
        std::mt19937 rng(12345);
        std::vector<std::string> strings(Count / 4);
        for (std::string& text : strings)
        {
            const SizeType length = 4 + rng() % 12;
            text.reserve(length);
            for (SizeType i = 0; i < length; ++i)
            {
                text.push_back(static_cast<char>('a' + rng() % 26));
            }
        }

        uint64_t currentTime = ~0ull;
        uint64_t rustTime = ~0ull;
        uint64_t stdTime = ~0ull;
        for (int repeat = 0; repeat < 3; ++repeat)
        {
            {
                std::vector<std::string> working = strings;
                const uint64_t started = Now();
                const int limit = static_cast<int>(ASL::Math::FloorLog2(static_cast<UInt64>(working.size())));
                Algorithms::Implementation::PdqSortLoop(working.begin(), working.end(),
                                            ASL::Less<std::string>(), limit);
                const uint64_t elapsed = Now() - started;
                if (elapsed < currentTime) currentTime = elapsed;
                if (!std::is_sorted(working.begin(), working.end())) valid = false;
            }
            {
                std::vector<std::string> working = strings;
                const uint64_t started = Now();
                Algorithms::Implementation::RustPdq::SortRange(working.begin(), working.size(),
                                                   ASL::Less<std::string>());
                const uint64_t elapsed = Now() - started;
                if (elapsed < rustTime) rustTime = elapsed;
                if (!std::is_sorted(working.begin(), working.end())) valid = false;
            }
            {
                std::vector<std::string> working = strings;
                const uint64_t started = Now();
                std::sort(working.begin(), working.end());
                const uint64_t elapsed = Now() - started;
                if (elapsed < stdTime) stdTime = elapsed;
            }
        }
        std::printf("%-14s %12.2f %12.2f %12.2f\n", "string(256K)",
                    currentTime / 1e6, rustTime / 1e6, stdTime / 1e6);
    }

    // ------------------------------------------------------------------
    //  稳定排序：TimSort vs std::stable_sort
    // ------------------------------------------------------------------
    {
        std::printf("\n== 稳定排序（1M int，ms）==\n");
        std::printf("%-14s %12s %12s\n", "scenario", "xcl-stable", "std::stable");
        std::printf("%s\n", std::string(42, '-').c_str());

        uint64_t totalOwn = 0;
        uint64_t totalStd = 0;

        for (const Scenario& scenario : g_scenarios)
        {
            std::vector<int> source(Count);
            scenario.filler(source);

            uint64_t own = ~0ull;
            uint64_t standard = ~0ull;
            for (int repeat = 0; repeat < 3; ++repeat)
            {
                {
                    std::vector<int> working = source;
                    const uint64_t started = Now();
                    Sorting::StableSort(working.begin(), working.end());
                    const uint64_t elapsed = Now() - started;
                    if (elapsed < own) own = elapsed;
                    if (!std::is_sorted(working.begin(), working.end())) valid = false;
                }
                {
                    std::vector<int> working = source;
                    const uint64_t started = Now();
                    std::stable_sort(working.begin(), working.end());
                    const uint64_t elapsed = Now() - started;
                    if (elapsed < standard) standard = elapsed;
                }
            }
            totalOwn += own;
            totalStd += standard;
            std::printf("%-14s %12.2f %12.2f\n", scenario.name, own / 1e6, standard / 1e6);
        }
        std::printf("%s\n", std::string(42, '-').c_str());
        std::printf("%-14s %12.2f %12.2f\n", "TOTAL", totalOwn / 1e6, totalStd / 1e6);
    }

    std::printf("\n%s\n", valid ? "结果校验：全部有序且元素多重集不变" : "结果校验：发现错误！");
    return valid ? 0 : 1;
}
