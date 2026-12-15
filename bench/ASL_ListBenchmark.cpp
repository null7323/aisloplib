// ============================================================================
//  bench/ASL_ListBenchmark.cpp
//  List 前向区间构造：几何扩容路径 / 一次预留路径 / std::vector 对照
//
//  用法：./build.sh listbench
// ============================================================================
#include "../ASL/Collections/List.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace
{
    volatile unsigned long long sink = 0;
    using Clock = std::chrono::steady_clock;

    template <typename Action>
    double BestMilliseconds(Action action, int rounds)
    {
        double best = 1.0e300;
        for (int round = 0; round < rounds; ++round)
        {
            const auto start = Clock::now();
            action();
            const auto stop = Clock::now();
            const double ms = std::chrono::duration<double, std::milli>(stop - start).count();
            best = (std::min)(best, ms);
        }
        return best;
    }

    void Run(unsigned count)
    {
        std::vector<unsigned> source(count);
        for (unsigned index = 0; index < count; ++index)
        {
            source[index] = index * 3u + 7u;
        }
        const int repetitions = count < 1000 ? 100 : (count < 100000 ? 20 : 5);
        const double listMs = BestMilliseconds([&]
        {
            for (int repetition = 0; repetition < repetitions; ++repetition)
            {
                ASL::Collections::List<unsigned> values(source.begin(), source.end());
                sink += static_cast<unsigned long long>(values.Count())
                    + static_cast<unsigned long long>(values.Count() == 0 ? 0 : values[values.Count() - 1]);
            }
        }, 5);
        const double vectorMs = BestMilliseconds([&]
        {
            for (int repetition = 0; repetition < repetitions; ++repetition)
            {
                std::vector<unsigned> values(source.begin(), source.end());
                sink += static_cast<unsigned long long>(values.size())
                    + static_cast<unsigned long long>(values.empty() ? 0 : values.back());
            }
        }, 5);
        std::printf("n=%-7u List=%8.3f ms std::vector=%8.3f ms ratio=%.2fx\n",
                    count, listMs, vectorMs, listMs / vectorMs);
    }
}

void RunInitializerListRange()
{
    constexpr int repetitions = 500000;
    ASL::Collections::List<unsigned> list;
    list.Reserve(8);
    std::vector<unsigned> vector;
    vector.reserve(8);
    const double listMs = BestMilliseconds([&]
    {
        for (int repetition = 0; repetition < repetitions; ++repetition)
        {
            list.Clear();
            list.AddRange({1, 2, 3, 4, 5, 6, 7, 8});
            sink += static_cast<unsigned long long>(list.Count()) + list.Back();
        }
    }, 5);
    const double vectorMs = BestMilliseconds([&]
    {
        for (int repetition = 0; repetition < repetitions; ++repetition)
        {
            vector.clear();
            vector.insert(vector.end(), {1, 2, 3, 4, 5, 6, 7, 8});
            sink += static_cast<unsigned long long>(vector.size()) + vector.back();
        }
    }, 5);
    std::printf("AddRange initializer_list x%d: List=%8.3f ms std::vector=%8.3f ms ratio=%.2fx\n",
                repetitions, listMs, vectorMs, listMs / vectorMs);
}


int main()
{
    RunInitializerListRange();
    Run(16);
    Run(256);
    Run(4096);
    Run(65536);
    std::printf("sink=%llu\n", sink);
    return 0;
}
