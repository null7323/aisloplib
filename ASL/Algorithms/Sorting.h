#pragma once

// ============================================================================
//  ASL/Algorithms/Sorting.h
//  排序算法：RadixSortLsd / RadixSort / AdaptiveHeapSort / TimSortLite / IntroSortLite / LinearSorts
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  排序覆盖不同输入特征：基数排序（定长键）、自适应堆排序（近似有序）、TimSort（分段有序）、内省排序（对抗性输入）、线性排序（值域受限）。
//  它们共享「区间划分 + 插入排序收尾」的同一套阈值经验，合并后阈值与小数组处理只写一次。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <vector>
#include <array>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <type_traits>
#include <algorithm>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/RadixSortLsd.h
    //  //  基数排序（最低位优先）：非负整数按十进制位逐轮稳定排序
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 有快排/归并/堆排序，但都是比较排序（下界 O(n log n)）。
    //  //  基数排序对定长整数是 O(d·n)，数据量大时更快。本文件实现 LSD 十进制版，
    //  //  可用 Python sorted 对拍。
    //  //
    //  //  实现要点
    //  //  * 对每一位（个位、十位...）做一次计数排序（稳定）；
    //  //  * 位数为最大值的十进制位数；
    //  //  * 全部非负；负数需调用方先偏移。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空/单元素返回原序列；值超 10 位按 10 位处理。
    // ========================================================================


    /// <summary>LSD 基数排序。</summary>
    class RadixSortLsd final
    {
    public:
        /// <summary>构造 <c>RadixSortLsd</c>：按参数初始化实例。</summary>
        RadixSortLsd() = delete;

        /// <summary>原地排序。</summary>
        /// <param name="values">整数序列。</param>
        /// <param name="count">元素数。</param>
        static void Sort(Int64* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2)
            {
                return;
            }
            Int64 minimum = values[0];
            Int64 maximum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (values[i] > maximum) { maximum = values[i]; }
                if (values[i] < minimum) { minimum = values[i]; }
            }
            // 约定是「全部非负，负数由调用方偏移」。但传进负数时
            // (v / place) % 10 会得到负余数，转 SizeType 后是巨大下标，
            // 直接越界写坏内存（实测段错误）。这里回退到比较排序保证正确。
            if (minimum < 0)
            {
                std::sort(values, values + count);
                return;
            }
            std::vector<Int64> buffer(count);
            Int64 place = 1;
            while (maximum / place > 0)
            {
                SizeType buckets[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
                for (SizeType i = 0; i < count; ++i)
                {
                    ++buckets[(values[i] / place) % 10];
                }
                SizeType offsets[10];
                offsets[0] = 0;
                for (SizeType d = 1; d < 10; ++d)
                {
                    offsets[d] = offsets[d - 1] + buckets[d - 1];
                }
                for (SizeType i = 0; i < count; ++i)
                {
                    const SizeType digit = static_cast<SizeType>((values[i] / place) % 10);
                    buffer[offsets[digit]++] = values[i];
                }
                for (SizeType i = 0; i < count; ++i) { values[i] = buffer[i]; }
                place *= 10;
            }
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/RadixSort.h
    //  //  RadixSorting —— LSD 基数排序（整数键）
    //  //
    //  //    * Sort(first, last) —— 稳定、O(n × sizeof(T))，仅要求随机访问迭代器
    //  //
    //  //  适用与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 只支持整数类型（含 bool 以外的有符号 / 无符号整型）；浮点、字符串、
    //  //    自定义键不在支持范围——需要这些请用 Sorting::Sort 或排序索引；
    //  //  * 有符号整数通过翻转最高位映射成无符号顺序，因此 INT32_MIN 排在
    //  //    INT32_MAX 之前，与常规比较排序一致；
    //  //  * LSD（最低位优先）逐字节分桶，天然稳定：相同键保持原有相对顺序；
    //  //  * 额外空间 O(n)，时间 O(n)，元素批量较大（数十万以上）时通常明显快于
    //  //    比较排序；小数组请直接用 Sorting::Sort。
    // ========================================================================


    /// <summary>LSD 基数排序（整数键）。</summary>
    class RadixSorting final
    {
    public:
        /// <summary>构造 <c>RadixSorting</c>：按参数初始化实例。</summary>
        RadixSorting() = delete;

        /// <summary>升序排序整数区间。</summary>
        /// <param name="first">起始迭代器（随机访问）。</param>
        /// <param name="last">结束迭代器。</param>
        template <typename Iterator>
        static void Sort(Iterator first, Iterator last)
        {
            using ValueType = typename std::iterator_traits<Iterator>::value_type;
            static_assert(std::is_integral_v<ValueType> &&
                              !std::is_same_v<std::remove_cv_t<ValueType>, bool>,
                          "RadixSorting::Sort requires an integral value type");
            SortIntegral<ValueType>(first, last);
        }

    private:
        /// <summary>把有符号值映射成保持顺序的无符号键。</summary>
        /// <param name="value">原值。</param>
        /// <returns>无符号键。</returns>
        template <typename T>
        [[nodiscard]] static auto ToKey(T value) noexcept
        {
            using Unsigned = std::make_unsigned_t<T>;
            Unsigned key = static_cast<Unsigned>(value);
            if constexpr (std::is_signed_v<T>)
            {
                key ^= static_cast<Unsigned>(Unsigned(1) << (sizeof(T) * 8u - 1u));
            }
            return key;
        }

        /// <summary>把无符号键还原成原值。</summary>
        /// <param name="key">无符号键。</param>
        /// <returns>原值。</returns>
        template <typename T, typename Unsigned>
        [[nodiscard]] static T FromKey(Unsigned key) noexcept
        {
            Unsigned value = key;
            if constexpr (std::is_signed_v<T>)
            {
                value ^= static_cast<Unsigned>(Unsigned(1) << (sizeof(T) * 8u - 1u));
            }
            return static_cast<T>(value);
        }

        /// <summary>按字节分桶的 LSD 排序实现。</summary>
        /// <param name="first">起始迭代器。</param>
        /// <param name="last">结束迭代器。</param>
        template <typename T, typename Iterator>
        static void SortIntegral(Iterator first, Iterator last)
        {
            const SizeType count = static_cast<SizeType>(std::distance(first, last));
            if (count < 2) { return; }

            using Unsigned = decltype(ToKey<T>(T{}));
            constexpr SizeType passCount = sizeof(T);
            constexpr SizeType bucketCount = 256;

            std::vector<Unsigned> source(count);
            std::vector<Unsigned> target(count);
            for (SizeType i = 0; i < count; ++i)
            {
                source[i] = ToKey<T>(static_cast<T>(first[static_cast<std::ptrdiff_t>(i)]));
            }

            for (SizeType pass = 0; pass < passCount; ++pass)
            {
                const SizeType shift = pass * 8u;
                std::array<SizeType, bucketCount> offsets{};
                for (SizeType i = 0; i < count; ++i)
                {
                    const SizeType bucket =
                        static_cast<SizeType>((source[i] >> shift) & static_cast<Unsigned>(0xFF));
                    ++offsets[bucket];
                }
                SizeType running = 0;
                for (SizeType bucket = 0; bucket < bucketCount; ++bucket)
                {
                    const SizeType size = offsets[bucket];
                    offsets[bucket] = running;
                    running += size;
                }
                for (SizeType i = 0; i < count; ++i)
                {
                    const SizeType bucket =
                        static_cast<SizeType>((source[i] >> shift) & static_cast<Unsigned>(0xFF));
                    target[offsets[bucket]++] = source[i];
                }
                source.swap(target);
            }

            for (SizeType i = 0; i < count; ++i)
            {
                first[static_cast<std::ptrdiff_t>(i)] = FromKey<T>(source[i]);
            }
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/AdaptiveHeapSort.h
    //  //  自适应堆排序：近有序输入走插入式修复（O(n)），否则堆排序兜底（O(n log n)）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  纯堆排序对已排序输入仍是 O(n log n)，浪费；纯插入排序最坏 O(n²)。
    //  //  本文件把两者组合：先做一趟"仅在逆序时修复"的插入式扫描（近有序输入几乎
    //  //  零开销），再检查是否已有序，未有序则用堆排序保证最坏界。
    //  //  这是工程上常见的"自适应排序"折中，**不是** Dijkstra 的 Smoothsort
    //  //  （后者基于 Leonardo 堆森林），命名上如实区分。
    //  //
    //  //  实现要点
    //  //  * 第一遍：跳过已有序位置，只在 values[i-1] > values[i] 时做插入修复；
    //  //  * 第二遍：检查全局有序，有序则直接返回（近有序输入到此结束）；
    //  //  * 否则堆排序兜底，保证最坏 O(n log n)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空/单元素返回；不分配额外内存（原地）。
    // ========================================================================


    /// <summary>自适应堆排序。</summary>
    class AdaptiveHeapSort final
    {
    private:
        /// <summary>交换。</summary>
        static void Swap(Int64& a, Int64& b) noexcept
        {
            const Int64 temp = a;
            a = b;
            b = temp;
        }

        /// <summary>下沉。</summary>
        static void SiftDown(Int64* values, SizeType root, SizeType end) noexcept
        {
            while (true)
            {
                SizeType largest = root;
                const SizeType left = 2 * root + 1;
                const SizeType right = 2 * root + 2;
                if (left < end && values[left] > values[largest]) { largest = left; }
                if (right < end && values[right] > values[largest]) { largest = right; }
                if (largest == root) { return; }
                Swap(values[root], values[largest]);
                root = largest;
            }
        }

    public:
        /// <summary>构造 <c>AdaptiveHeapSort</c>：按参数初始化实例。</summary>
        AdaptiveHeapSort() = delete;

        /// <summary>排序。</summary>
        /// <param name="values">序列。</param>
        /// <param name="count">元素数。</param>
        static void Sort(Int64* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return; }
            // 第一遍：仅在逆序处插入修复，近有序输入几乎零交换
            for (SizeType i = 1; i < count; ++i)
            {
                if (values[i - 1] <= values[i]) { continue; }
                const Int64 key = values[i];
                SizeType j = i;
                while (j > 0 && values[j - 1] > key)
                {
                    values[j] = values[j - 1];
                    --j;
                }
                values[j] = key;
            }
            bool ordered = true;
            for (SizeType i = 1; i < count; ++i)
            {
                if (values[i - 1] > values[i]) { ordered = false; break; }
            }
            if (ordered) { return; }
            // 兜底：堆排序
            for (SizeType i = count / 2; i > 0; --i)
            {
                SiftDown(values, i - 1, count);
            }
            for (SizeType i = count; i > 1; --i)
            {
                Swap(values[0], values[i - 1]);
                SiftDown(values, 0, i - 1);
            }
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/TimSortLite.h
    //  //  TimSort 简化版：识别自然有序段（run）+ 归并
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  真实数据常有大量局部有序段，TimSort 利用这一点达到接近 O(n) 的最好情况，
    //  //  是 Python/Java 的默认排序。完整 TimSort（galloping merge、run 栈）较长，
    //  //  本文件实现核心思想：切分自然 run + 两两归并，可用 Python sorted 对拍。
    //  //
    //  //  实现要点
    //  //  * 扫描输入，把连续非降段切成一个 run（长度至少 2）；
    //  //  * 对每个 run 内部先做插入排序保证有序；
    //  //  * 两两归并直到只剩一个 run。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空/单元素直接返回；内存 O(n)。
    // ========================================================================


    /// <summary>TimSort 简化版。</summary>
    class TimSortLite final
    {
    private:
        /// <summary>插入排序（小段）。</summary>
        static void InsertionSort(Int64* values, SizeType begin, SizeType end) noexcept
        {
            for (SizeType i = begin + 1; i < end; ++i)
            {
                const Int64 key = values[i];
                SizeType j = i;
                while (j > begin && values[j - 1] > key)
                {
                    values[j] = values[j - 1];
                    --j;
                }
                values[j] = key;
            }
        }

        /// <summary>归并两段。</summary>
        static void Merge(Int64* values, SizeType begin, SizeType middle, SizeType end,
                          Int64* buffer) noexcept
        {
            SizeType left = begin;
            SizeType right = middle;
            SizeType out = begin;
            while (left < middle && right < end)
            {
                buffer[out++] = (values[left] <= values[right]) ? values[left++] : values[right++];
            }
            while (left < middle) { buffer[out++] = values[left++]; }
            while (right < end) { buffer[out++] = values[right++]; }
            for (SizeType i = begin; i < end; ++i) { values[i] = buffer[i]; }
        }

    public:
        /// <summary>构造 <c>TimSortLite</c>：按参数初始化实例。</summary>
        TimSortLite() = delete;

        /// <summary>排序。</summary>
        /// <param name="values">序列。</param>
        /// <param name="count">元素数。</param>
        static void Sort(Int64* values, SizeType count)
        {
            if (values == nullptr || count < 2) { return; }
            constexpr SizeType MinRun = 4;
            std::vector<SizeType> runs;
            SizeType start = 0;
            while (start < count)
            {
                SizeType end = start + 1;
                while (end < count && values[end - 1] <= values[end]) { ++end; }
                // 保证 run 至少 MinRun 长
                if (end - start < MinRun)
                {
                    end = (start + MinRun < count) ? (start + MinRun) : count;
                }
                InsertionSort(values, start, end);
                runs.push_back(start);
                start = end;
            }
            runs.push_back(count);
            std::vector<Int64> buffer(count);
            // 两两归并
            while (runs.size() > 2)
            {
                std::vector<SizeType> next;
                for (SizeType i = 0; i + 2 < runs.size(); i += 2)
                {
                    Merge(values, runs[i], runs[i + 1], runs[i + 2], buffer.data());
                    next.push_back(runs[i]);
                }
                if ((runs.size() - 1) % 2 == 1)
                {
                    next.push_back(runs[runs.size() - 2]);
                }
                next.push_back(count);
                runs = std::move(next);
            }
            if (runs.size() == 2)
            {
                Merge(values, 0, runs[0], count, buffer.data());
            }
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/IntroSortLite.h
    //  //  Introsort 简化版：快排 + 深度超限转堆排
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  纯快排在已排序/恶意输入上退化到 O(n²)；Introsort 监控递归深度，超限即
    //  //  切换堆排序，保证最坏 O(n log n)。这是 C++ std::sort 的实际策略。
    //  //  本文件实现该策略，可用 Python sorted 对拍。
    //  //
    //  //  实现要点
    //  //  * 三数取中选枢轴；小于阈值（16）用插入排序；
    //  //  * 递归深度上限 2·log2(n)，超限改用堆排序；
    //  //  * 分区用 Hoare 方案。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空/单元素返回；全部相等也能正常终止。
    // ========================================================================


    /// <summary>Introsort 简化版。</summary>
    class IntroSortLite final
    {
    private:
        /// <summary>阈值。</summary>
        static constexpr SizeType Threshold = 16;

        /// <summary>交换。</summary>
        static void Swap(Int64& a, Int64& b) noexcept
        {
            const Int64 temp = a;
            a = b;
            b = temp;
        }

        /// <summary>插入排序。</summary>
        static void Insertion(Int64* values, SizeType begin, SizeType end) noexcept
        {
            for (SizeType i = begin + 1; i < end; ++i)
            {
                const Int64 key = values[i];
                SizeType j = i;
                while (j > begin && values[j - 1] > key)
                {
                    values[j] = values[j - 1];
                    --j;
                }
                values[j] = key;
            }
        }

        /// <summary>下沉。</summary>
        static void SiftDown(Int64* values, SizeType root, SizeType end) noexcept
        {
            while (true)
            {
                SizeType largest = root;
                const SizeType left = 2 * root + 1;
                const SizeType right = 2 * root + 2;
                if (left < end && values[left] > values[largest]) { largest = left; }
                if (right < end && values[right] > values[largest]) { largest = right; }
                if (largest == root) { return; }
                Swap(values[root], values[largest]);
                root = largest;
            }
        }

        /// <summary>堆排序。</summary>
        static void HeapSort(Int64* values, SizeType begin, SizeType end) noexcept
        {
            const SizeType count = end - begin;
            for (SizeType i = count / 2; i > 0; --i)
            {
                SiftDown(values + begin, i - 1, count);
            }
            for (SizeType i = count; i > 1; --i)
            {
                Swap(values[begin], values[begin + i - 1]);
                SiftDown(values + begin, 0, i - 1);
            }
        }

        /// <summary>递归排序。</summary>
        static void SortRec(Int64* values, SizeType begin, SizeType end, Int32 depth) noexcept
        {
            while (end - begin > Threshold)
            {
                if (depth == 0)
                {
                    HeapSort(values, begin, end);
                    return;
                }
                --depth;
                // 三数取中
                const SizeType middle = begin + (end - begin) / 2;
                if (values[middle] < values[begin]) { Swap(values[middle], values[begin]); }
                if (values[end - 1] < values[begin]) { Swap(values[end - 1], values[begin]); }
                if (values[end - 1] < values[middle]) { Swap(values[end - 1], values[middle]); }
                const Int64 pivot = values[middle];
                SizeType left = begin;
                SizeType right = end - 1;
                while (true)
                {
                    while (values[left] < pivot) { ++left; }
                    while (values[right] > pivot) { --right; }
                    if (left >= right) { break; }
                    Swap(values[left], values[right]);
                    ++left;
                    --right;
                }
                SortRec(values, begin, left, depth);
                begin = left;
            }
            Insertion(values, begin, end);
        }

    public:
        /// <summary>构造 <c>IntroSortLite</c>：按参数初始化实例。</summary>
        IntroSortLite() = delete;

        /// <summary>排序。</summary>
        /// <param name="values">序列。</param>
        /// <param name="count">元素数。</param>
        static void Sort(Int64* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return; }
            Int32 depth = 0;
            SizeType n = count;
            while (n > 1) { n >>= 1; ++depth; }
            SortRec(values, 0, count, 2 * depth);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/LinearSorts.h
    //  //  非比较排序：计数排序 / 桶排序
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  核心已有 RadixSort / RadixSortLsd / TimSortLite / IntroSortLite，缺 O(n+k)
    //  //  的计数排序与桶排序。二者在"值域小且密集"（年龄、分数、灰度、直方图分桶）
    //  //  的场景下比比较排序快一个量级，且天然稳定，适合做多关键字排序的第二趟。
    //  //
    //  //  实现要点
    //  //  * CountingSort：统计前缀和 → 从后往前放置，保证**稳定**；
    //  //  * BucketSort：单缓冲分桶（计数→前缀和→游标填充），桶区间内 std::sort；
    //  //  * 两者都要求调用方给出值域（min/max 或桶数），非法值域返回 false 而不是崩。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  count=0 返回 true 且不写输出；minimum > maximum 视为非法值域返回 false；
    //  //  桶排序遇到负数按商向负无穷取整分桶，保证不越界。
    // ========================================================================


    /// <summary>非比较排序。</summary>
    class LinearSorts final
    {
    public:
        /// <summary>构造 <c>LinearSorts</c>：按参数初始化实例。</summary>
        LinearSorts() = delete;

        /// <summary>稳定计数排序。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="output">输出数组（容量 >= count）。</param>
        /// <param name="minimum">值域下界（含）。</param>
        /// <param name="maximum">值域上界（含）。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool CountingSort(const Int32* values, SizeType count,
                                               Int32* output, Int32 minimum, Int32 maximum)
        {
            if (count == 0) { return true; }
            if (values == nullptr || output == nullptr || minimum > maximum) { return false; }
            // 值域用 Int64 计算，避免 maximum - minimum + 1 在极端值下溢出 Int32
            const Int64 span = static_cast<Int64>(maximum) - minimum + 1;
            if (span <= 0) { return false; }
            std::vector<SizeType> frequency(static_cast<SizeType>(span), 0);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 offset = static_cast<Int64>(values[i]) - minimum;
                if (offset < 0 || offset >= span) { return false; }   // 越界值直接拒绝
                ++frequency[static_cast<SizeType>(offset)];
            }
            // 前缀和 → 每个值在输出中的结束位置
            for (SizeType i = 1; i < frequency.size(); ++i)
            {
                frequency[i] += frequency[i - 1];
            }
            // 从后往前放置保证稳定
            for (SizeType i = count; i-- > 0; )
            {
                const SizeType offset = static_cast<SizeType>(
                    static_cast<Int64>(values[i]) - minimum);
                output[--frequency[offset]] = values[i];
            }
            return true;
        }

        /// <summary>桶排序（桶内用 std::sort）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="output">输出数组（容量 >= count）。</param>
        /// <param name="bucketCount">桶数（>= 1）。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool BucketSort(const Int32* values, SizeType count,
                                             Int32* output, SizeType bucketCount)
        {
            if (count == 0) { return true; }
            if (values == nullptr || output == nullptr || bucketCount == 0) { return false; }
            // 桶数多于元素数不会改变结果，只会制造空桶；同时把 offset*桶数
            // 限制在 Int64 安全范围内，避免调用方传入超大桶数时乘法溢出。
            if (bucketCount > count) { bucketCount = count; }
            Int32 minimum = values[0];
            Int32 maximum = values[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (values[i] < minimum) { minimum = values[i]; }
                if (values[i] > maximum) { maximum = values[i]; }
            }
            // 值域宽度用 Int64：maximum - minimum 在极端值下会溢出 Int32
            const Int64 width = static_cast<Int64>(maximum) - minimum;
            const Int64 span = width + 1;
            // 单缓冲分桶：boundaries 先存各桶计数，前缀和后作为起点；
            // 填充时兼作游标，填充结束后 boundaries[b] 恰为桶 b 的结束位置。
            std::vector<SizeType> boundaries(bucketCount + 1, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 offset = static_cast<Int64>(values[i]) - minimum;
                SizeType index = static_cast<SizeType>(
                    offset * static_cast<Int64>(bucketCount) / span);
                if (index >= bucketCount) { index = bucketCount - 1; }   // 上界归入末桶
                ++boundaries[index + 1];
            }
            for (SizeType b = 1; b <= bucketCount; ++b)
            {
                boundaries[b] += boundaries[b - 1];
            }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 offset = static_cast<Int64>(values[i]) - minimum;
                SizeType index = static_cast<SizeType>(
                    offset * static_cast<Int64>(bucketCount) / span);
                if (index >= bucketCount) { index = bucketCount - 1; }
                output[boundaries[index]++] = values[i];
            }
            // 桶内排序：单块内存上按桶边界排序，避免每桶一次堆分配。
            SizeType start = 0;
            for (SizeType b = 0; b < bucketCount; ++b)
            {
                std::sort(output + start, output + boundaries[b]);
                start = boundaries[b];
            }
            return true;
        }
    };

}  // namespace ASL::Algorithms
