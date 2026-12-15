// ============================================================================
//  bench/ASL_FacilityBenchmark.cpp
//  「公共设施开销」基准：量化 List<T> / SmallVector<T,N> / std::vector<T> 的真实差距
//
//  为什么单独测这一组
//  --------------------------------------------------------------------------
//  库内有 153 个头、1010 处使用 std::vector，而库自己的 List<T> 是主力容器。
//  这些都需要用数字回答，而不是靠直觉：
//    1) List<T> 的增长策略相对 std::vector 慢多少？慢在哪（分配次数还是搬运）？
//    2) SmallVector<T,N> 的 SBO 对小规模（N 以内）省下多少？越过阈值后是否反而更慢？
//    3) 类内含容器时，额外开销来自哪里：是容器本身，还是「每次构造都堆分配」？
//  答案直接决定要不要把某些 std::vector 换成 SmallVector 或 List。
//
//  计数方法（重要）
//  --------------------------------------------------------------------------
//  **不覆盖全局 operator new**。本机实测：在 clang + MSVC STL 下自己定义
//  `void* operator new(size_t)` 后 `new int[100]` 一次都不会进入该函数
//  （CRT 的 new 不走这个符号），所以那样得到的「0 alloc」是假数据。
//  这里改用库自带的 `Memory::CountingAllocator<T>` —— 它把计数做在分配器里，
//  `List<int, CountingAllocator<int>>` 的每一次真实分配都会被记到
//  `AllocationCounters` 上。std::vector 一侧没有可插拔分配器，
//  所以对 vector 只报时间、不报分配次数（标注为 n/a），避免两套口径混用。
//
//  测量方法
//  --------------------------------------------------------------------------
//  * 每个用例重复多轮取**最小值**（最小值对噪声最不敏感，比平均值更能反映下界）；
//  * 先 Reserve 再填，把「增长策略」与「元素构造」分开；另有一组不 Reserve
//    专门测增长策略；
//  * 每组带一个 sink 防止整段被优化掉。
// ============================================================================

#include "../ASL/ASL.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;
    using namespace ASL;
    using namespace ASL::Collections;

    /// <summary>计数版 List：与 List&lt;int&gt; 行为一致，只是分配会被统计。</summary>
    using CountedList = List<int, Memory::CountingAllocator<int>>;

    /// <summary>把若干轮测量压成最小值，单位毫秒。</summary>
    struct Measurement
    {
        double MinimumMilliseconds = 1e30;
        UInt64 Allocations = 0;
        bool HasAllocationCount = false;
    };

    /// <summary>重复执行一个动作并记录最小耗时；分配次数由调用方单独取。</summary>
    /// <param name="rounds">重复轮数。</param>
    /// <param name="action">被测动作。</param>
    /// <returns>测量结果。</returns>
    template <typename Action>
    Measurement Measure(int rounds, Action action)
    {
        Measurement result;
        for (int round = 0; round < rounds; ++round)
        {
            const Clock::time_point start = Clock::now();
            action();
            const Clock::time_point end = Clock::now();
            const double milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
            if (milliseconds < result.MinimumMilliseconds)
            {
                result.MinimumMilliseconds = milliseconds;
            }
        }
        return result;
    }

    /// <summary>输出一行结果。</summary>
    /// <param name="name">用例名。</param>
    /// <param name="measurement">测量值。</param>
    /// <param name="baseline">基准行耗时，0 表示不输出倍数。</param>
    void Row(const char* name, const Measurement& measurement, double baseline = 0.0)
    {
        char allocationText[24];
        if (measurement.HasAllocationCount)
        {
            std::snprintf(allocationText, sizeof(allocationText), "%8llu alloc",
                          static_cast<unsigned long long>(measurement.Allocations));
        }
        else
        {
            std::snprintf(allocationText, sizeof(allocationText), "%13s", "alloc n/a");
        }
        if (baseline > 0.0)
        {
            std::printf("  %-40s %9.4f ms %s  x%.2f\n", name, measurement.MinimumMilliseconds,
                        allocationText, measurement.MinimumMilliseconds / baseline);
        }
        else
        {
            std::printf("  %-40s %9.4f ms %s\n", name, measurement.MinimumMilliseconds, allocationText);
        }
    }

    /// <summary>读一次全局计数的分配次数。</summary>
    UInt64 Allocations() noexcept
    {
        return Memory::CountingAllocator<int>::Snapshot().AllocationCalls;
    }

    // ------------------------------------------------------------ 1) 填充对比
    void BenchFilledPushback()
    {
        std::printf("[1] 预分配后逐个 PushBack（1000 万 int）\n");
        constexpr int count = 10000000;
        constexpr int rounds = 5;

        const Measurement vectorReserved = Measure(rounds, [] {
            std::vector<int> container;
            container.reserve(count);
            for (int index = 0; index < count; ++index)
            {
                container.push_back(index);
            }
            if (container.size() != static_cast<std::size_t>(count))
            {
                std::printf("  !! size mismatch\n");
            }
        });
        Row("std::vector reserve", vectorReserved);

        const UInt64 listBefore = Allocations();
        const Measurement listReserved = Measure(rounds, [] {
            CountedList container;
            container.Reserve(count);
            for (int index = 0; index < count; ++index)
            {
                container.PushBack(index);
            }
            if (container.Count() != static_cast<SizeType>(count))
            {
                std::printf("  !! size mismatch\n");
            }
        });
        Measurement listReservedReport = listReserved;
        listReservedReport.HasAllocationCount = true;
        listReservedReport.Allocations = (Allocations() - listBefore) / rounds;
        Row("List reserve", listReservedReport, vectorReserved.MinimumMilliseconds);

        // 不预分配：测增长策略本身（分配次数 = 每轮增长次数）
        const Measurement vectorGrowing = Measure(rounds, [] {
            std::vector<int> container;
            for (int index = 0; index < count; ++index)
            {
                container.push_back(index);
            }
        });
        Row("std::vector no reserve", vectorGrowing, vectorReserved.MinimumMilliseconds);

        const UInt64 growBefore = Allocations();
        const Measurement listGrowing = Measure(rounds, [] {
            CountedList container;
            for (int index = 0; index < count; ++index)
            {
                container.PushBack(index);
            }
        });
        Measurement listGrowingReport = listGrowing;
        listGrowingReport.HasAllocationCount = true;
        listGrowingReport.Allocations = (Allocations() - growBefore) / rounds;
        Row("List no reserve", listGrowingReport, vectorReserved.MinimumMilliseconds);
    }

    // -------------------------------------------------- 2) SBO 的盈亏平衡点
    void BenchSmallVectorSbo()
    {
        std::printf("\n[2] SmallVector<T,N> 的 SBO：小规模与越界（每次重建 20 万次）\n");
        constexpr int iterations = 200000;
        constexpr int rounds = 5;

        auto runSmall = [&](int elementCount) {
            return Measure(rounds, [elementCount] {
                volatile long long sink = 0;
                for (int round = 0; round < iterations; ++round)
                {
                    SmallVector<int, 8> container;
                    for (int index = 0; index < elementCount; ++index)
                    {
                        container.PushBack(index);
                    }
                    sink += static_cast<long long>(container.Count());
                }
                if (sink == 123456789)
                {
                    std::printf("  (sink)\n");
                }
            });
        };
        auto runList = [&](int elementCount) {
            return Measure(rounds, [elementCount] {
                volatile long long sink = 0;
                for (int round = 0; round < iterations; ++round)
                {
                    List<int> container;
                    for (int index = 0; index < elementCount; ++index)
                    {
                        container.PushBack(index);
                    }
                    sink += static_cast<long long>(container.Count());
                }
                if (sink == 123456789)
                {
                    std::printf("  (sink)\n");
                }
            });
        };
        auto runVector = [&](int elementCount) {
            return Measure(rounds, [elementCount] {
                volatile long long sink = 0;
                for (int round = 0; round < iterations; ++round)
                {
                    std::vector<int> container;
                    for (int index = 0; index < elementCount; ++index)
                    {
                        container.push_back(index);
                    }
                    sink += static_cast<long long>(container.size());
                }
                if (sink == 123456789)
                {
                    std::printf("  (sink)\n");
                }
            });
        };

        const int sizes[] = {1, 4, 8, 16, 64};
        for (int size : sizes)
        {
            const Measurement small = runSmall(size);
            const Measurement list = runList(size);
            const Measurement vector = runVector(size);
            std::printf("  --- n = %d ---\n", size);
            Row("SmallVector<int,8>", small);
            Row("List", list, small.MinimumMilliseconds);
            Row("std::vector", vector, small.MinimumMilliseconds);
        }
    }

    // ------------------------------------- 3) 「类内含容器」的额外开销来源
    void BenchEmbeddedContainerCost()
    {
        std::printf("\n[3] 类内含容器：每次构造都堆分配 vs SBO（1000 万次，每次放 1 个元素）\n");
        constexpr int iterations = 10000000;
        constexpr int rounds = 3;

        struct WithVector final
        {
            std::vector<int> Items;
        };
        struct WithList final
        {
            List<int> Items;
        };
        struct WithSmall final
        {
            SmallVector<int, 4> Items;
        };

        const Measurement withVector = Measure(rounds, [] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                WithVector value;
                value.Items.push_back(round);
                sink += static_cast<long long>(value.Items.size());
                if (value.Items.size() == 0) { std::printf("  (never)\n"); }
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("struct{ std::vector<int> }", withVector);

        const Measurement withList = Measure(rounds, [] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                WithList value;
                value.Items.PushBack(round);
                sink += static_cast<long long>(value.Items.Count());
                if (value.Items.Count() == 0) { std::printf("  (never)\n"); }
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("struct{ List<int> }", withList, withVector.MinimumMilliseconds);

        const Measurement withSmall = Measure(rounds, [] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                WithSmall value;
                value.Items.PushBack(round);
                sink += static_cast<long long>(value.Items.Count());
                if (value.Items.Count() == 0) { std::printf("  (never)\n"); }
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("struct{ SmallVector<int,4> }", withSmall, withVector.MinimumMilliseconds);
    }

    // ------------------------------------------------- 4) 只读遍历带宽对比
    void BenchTraversal()
    {
        std::printf("\n[4] 只读遍历：内存布局对缓存的影响（5000 万 int，求和）\n");
        constexpr int count = 50000000;
        constexpr int rounds = 5;

        std::vector<int> vectorData(static_cast<std::size_t>(count));
        List<int> listData;
        listData.Resize(count);
        for (int index = 0; index < count; ++index)
        {
            vectorData[static_cast<std::size_t>(index)] = index;
            listData[static_cast<SizeType>(index)] = index;
        }

        const Measurement vectorSum = Measure(rounds, [&] {
            volatile long long sum = 0;
            for (int value : vectorData)
            {
                sum += value;
            }
            if (sum == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("std::vector range-for", vectorSum);

        const Measurement listIndexSum = Measure(rounds, [&] {
            volatile long long sum = 0;
            for (SizeType index = 0; index < listData.Count(); ++index)
            {
                sum += listData[index];
            }
            if (sum == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("List index loop", listIndexSum, vectorSum.MinimumMilliseconds);

        const Measurement listPointerSum = Measure(rounds, [&] {
            volatile long long sum = 0;
            const int* pointer = listData.Data();
            const int* const end = pointer + listData.Count();
            for (; pointer != end; ++pointer)
            {
                sum += *pointer;
            }
            if (sum == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("List pointer loop", listPointerSum, vectorSum.MinimumMilliseconds);

        const Measurement vectorPointerSum = Measure(rounds, [&] {
            volatile long long sum = 0;
            const int* pointer = vectorData.data();
            const int* const end = pointer + vectorData.size();
            for (; pointer != end; ++pointer)
            {
                sum += *pointer;
            }
            if (sum == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("std::vector pointer loop", vectorPointerSum, vectorSum.MinimumMilliseconds);
    }

    // --------------------------------------------- 5) 拷贝/移动语义的代价
    void BenchCopyMove()
    {
        std::printf("\n[5] 拷贝与移动（10 万元素，各 500 次）\n");
        constexpr int count = 100000;
        constexpr int iterations = 500;
        constexpr int rounds = 3;

        std::vector<int> source;
        source.resize(static_cast<std::size_t>(count));
        for (int index = 0; index < count; ++index)
        {
            source[static_cast<std::size_t>(index)] = index;
        }
        List<int> listSource;
        listSource.Resize(count);
        for (int index = 0; index < count; ++index)
        {
            listSource[static_cast<SizeType>(index)] = index;
        }

        const Measurement vectorCopy = Measure(rounds, [&] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                std::vector<int> copy = source;
                sink += static_cast<long long>(copy.size());
                sink += copy.front() + copy.back();
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("std::vector copy", vectorCopy);

        const Measurement listCopy = Measure(rounds, [&] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                List<int> copy = listSource;
                sink += static_cast<long long>(copy.Count());
                sink += copy[0] + copy[copy.Count() - 1];
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("List copy", listCopy, vectorCopy.MinimumMilliseconds);

        const Measurement vectorMove = Measure(rounds, [&] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                std::vector<int> moved = std::move(source);
                sink += static_cast<long long>(moved.size());
                source = std::move(moved);
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("std::vector move", vectorMove, vectorCopy.MinimumMilliseconds);

        const Measurement listMove = Measure(rounds, [&] {
            volatile long long sink = 0;
            for (int round = 0; round < iterations; ++round)
            {
                List<int> moved = std::move(listSource);
                sink += static_cast<long long>(moved.Count());
                listSource = std::move(moved);
            }
            if (sink == 123456789)
            {
                std::printf("  (sink)\n");
            }
        });
        Row("List move", listMove, vectorCopy.MinimumMilliseconds);
    }
}  // namespace

int main()
{
    std::printf("=== ASL 设施开销基准 ===\n");
    std::printf("每项取多轮最小值；x 倍数相对同组第一行（越小越好）。\n");
    std::printf("分配次数只对 List 有效（经 CountingAllocator），std::vector 无插拔分配器故为 n/a。\n\n");

    BenchFilledPushback();
    BenchSmallVectorSbo();
    BenchEmbeddedContainerCost();
    BenchTraversal();
    BenchCopyMove();

    std::printf("\n=== 完成 ===\n");
    return 0;
}
