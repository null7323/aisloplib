#pragma once

// ============================================================================
//  ASL/Algorithms/Algorithms.h
//  Algorithms 门类汇总头 —— 排序、查找与序列算法
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  PDQsort / TimSort / RadixSort、KMP/Horspool/RabinKarp、SuffixArray、
//  SparseTable、Monotonic（滑动窗口最值 / LIS / 直方图最大矩形）。约 7 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "Algorithm.h"
#include "Monotonic.h"
#include "RadixSort.h"
#include "Search.h"
#include "ZAlgorithm.h"
#include "Manacher.h"
#include "Octree.h"
#include "ApproximateSearch.h"
#include "Sort.h"
#include "SparseTable.h"
#include "SuffixArray.h"
#include "SuffixTree.h"
#include "LevenshteinAutomaton.h"
#include "UnionFind.h"
#include "MerkleTree.h"
#include "TopKHeap.h"
#include "MisraGries.h"
#include "CartesianTree.h"
#include "LiChaoTree.h"
#include "MoAlgorithm.h"
#include "BinaryTrie.h"
#include "MetricIndex.h"
#include "ZOrderMorton.h"
#include "HilbertCurve.h"
#include "IntervalUnion.h"
#include "DisjointSparseTable.h"
#include "GrayCode.h"
#include "ConvexHullTrick.h"
#include "LyndonFactorization.h"
#include "ContinuedFraction.h"
#include "FmIndex.h"
#include "LocalitySensitive.h"
#include "SubsetTransform.h"
#include "DominatorTree.h"
#include "StableMatching.h"
#include "CombinatorialOptimization.h"
#include "MergeSortTree.h"
#include "OrderStatisticTree.h"
#include "SegmentTree2D.h"
#include "PolynomialInterpolation.h"
#include "MortonCode.h"
#include "BallTree.h"
#include "DinicMaxFlow.h"
#include "BurrowsWheeler.h"
#include "MoveToFront.h"
#include "EulerianPath.h"
#include "TravelingSalesman.h"
#include "MinimumMeanCycle.h"
#include "DifferenceConstraints.h"
#include "SimplexNoise.h"
#include "SequenceAlgorithms.h"

// ---- 合并自 Algorithms/Anagram.h ----
// ============================================================================
//  ASL/Algorithms/Anagram.h
//  变位词判定与滑动窗口计数：定长计数差分 + 失配数 O(1) 更新
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  拼写检查、词典分组与协议噪声分析常比较两个短串是否字符重排相同，
//  或在长文本中统计模式串的变位词出现次数。每次排序窗口是 O(n log n)；
//  本文件用 256 项计数差分表维护"模式计数减去窗口计数"，并记录非零项
//  个数，窗口每次滑动只更新进出两个字节，O(n + 256) 完成全部统计。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>ASCII 字节变位词判定与滑动匹配工具。</summary>
    class Anagram final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Anagram() = delete;

        /// <summary>判断两个字节串是否互为变位词（长度相同且各字节计数相同）。</summary>
        /// <param name="left">第一个串。</param>
        /// <param name="right">第二个串。</param>
        /// <returns>互为变位词返回 true；两个空串返回 true。</returns>
        [[nodiscard]] static bool IsAnagram(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            if (left.Length() == 0) { return true; }
            SizeType difference[256] = {};
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                ++difference[static_cast<unsigned char>(left[i])];
                --difference[static_cast<unsigned char>(right[i])];
            }
            for (SizeType i = 0; i < 256; ++i)
            {
                if (difference[i] != 0) { return false; }
            }
            return true;
        }

        /// <summary>统计模式串的变位词在文本中出现的次数（含重叠）。</summary>
        /// <param name="text">待搜索文本。</param>
        /// <param name="pattern">模式串；空模式返回 0。</param>
        /// <returns>变位词窗口数量；窗口不足时返回 0。</returns>
        [[nodiscard]] static SizeType CountAnagramOccurrences(StringView text,
                                                                StringView pattern) noexcept
        {
            const SizeType window = pattern.Length();
            if (window == 0 || window > text.Length()) { return 0; }
            Int32 difference[256] = {};
            SizeType bad = 0;
            for (SizeType i = 0; i < window; ++i)
            {
                Adjust(difference, bad, static_cast<unsigned char>(pattern[i]), 1);
                Adjust(difference, bad, static_cast<unsigned char>(text[i]), -1);
            }
            SizeType matches = 0;
            if (bad == 0) { ++matches; }
            for (SizeType i = window; i < text.Length(); ++i)
            {
                Adjust(difference, bad,
                       static_cast<unsigned char>(text[i - window]), 1);
                Adjust(difference, bad, static_cast<unsigned char>(text[i]), -1);
                if (bad == 0) { ++matches; }
            }
            return matches;
        }

        /// <summary>判断字节串的字符能否重排成回文（至多一个字节出现奇数次）。</summary>
        /// <param name="text">输入字节串。</param>
        /// <returns>可以重排为回文返回 true。</returns>
        [[nodiscard]] static bool IsPalindromePermutation(StringView text) noexcept
        {
            SizeType counts[256] = {};
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                ++counts[static_cast<unsigned char>(text[i])];
            }
            SizeType odd = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if ((counts[i] & 1u) != 0) { ++odd; }
            }
            return odd <= 1;
        }

    private:
        static void Adjust(Int32* difference, SizeType& bad, unsigned char value,
                           Int32 delta) noexcept
        {
            const bool wasBad = difference[value] != 0;
            difference[value] += delta;
            const bool isBad = difference[value] != 0;
            if (wasBad != isBad) { bad = isBad ? bad + 1 : bad - 1; }
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/BinarySearch.h ----
// ============================================================================
//  ASL/Algorithms/BinarySearch.h
//  有序数组二分/指数搜索快速路径：区间折半、无递归、支持 galloping
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  有序索引（字典、时间线、稀疏表、范围查询）的核心热点是下界/上界查找。
//  本文件提供无递归的标准二分与从前端起步的指数（galloping）搜索：
//  后者对"命中位置靠近数组前端"或长数组中的小偏移查询只需 O(log k)
//  次比较，且全部返回下标而非迭代器，便于缓存与范围拼接。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>有序连续区间的二分/指数搜索工具。</summary>
    class BinarySearch final
    {
    public:
        /// <summary>等值或插入位置区间。</summary>
        struct Range
        {
            /// <summary>第一个不小于目标值的下标。</summary>
            SizeType Begin = 0;
            /// <summary>第一个大于目标值的下标（半开区间末端）。</summary>
            SizeType End = 0;

            /// <summary>区间是否为空。</summary>
            /// <returns>Begin &gt;= End 时返回 true。</returns>
            [[nodiscard]] bool IsEmpty() const noexcept { return Begin >= End; }

            /// <summary>区间内元素个数。</summary>
            /// <returns>End - Begin。</returns>
            [[nodiscard]] SizeType Count() const noexcept { return End - Begin; }
        };

        /// <summary>静态类，禁止实例化。</summary>
        BinarySearch() = delete;

        /// <summary>查找第一个满足 !comparison(data[i], value) 的下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数（须按 comparison 非递减排列）。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">元素与目标的比较器，返回 element &lt; value。</param>
        /// <returns>下界下标，范围 [0, count]。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType LowerBound(const T* data, SizeType count,
                                                 const T& value,
                                                 TComparison comparison)
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (comparison(data[mid], value)) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>查找第一个满足 comparison(value, data[i]) 的下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">目标与元素的比较器，返回 value &lt; element。</param>
        /// <returns>上界下标，范围 [0, count]。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType UpperBound(const T* data, SizeType count,
                                                 const T& value,
                                                 TComparison comparison)
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (!comparison(value, data[mid])) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>用同一比较器求等值元素的半开下标区间。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器，返回 element &lt; value。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>等值范围；不存在时 Begin == End。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static Range EqualRange(const T* data, SizeType count,
                                              const T& value,
                                              TComparison comparison)
        {
            const SizeType begin = LowerBound(data, count, value, comparison);
            const SizeType end = UpperBound(data, count, value,
                [&](const T& target, const T& item) { return comparison(target, item); });
            return Range{begin, end};
        }

        /// <summary>判断有序数组中是否存在等值元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>存在返回 true。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool Contains(const T* data, SizeType count,
                                           const T& value,
                                           TComparison comparison)
        {
            const SizeType pos = LowerBound(data, count, value, comparison);
            return pos < count && !comparison(value, data[pos]) &&
                   !comparison(data[pos], value);
        }

        /// <summary>指数（galloping）下界搜索：从前端按 1,2,4,... 扩张后折半。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>下界下标，与 LowerBound 完全一致。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType GallopingLowerBound(const T* data,
                                                          SizeType count,
                                                          const T& value,
                                                          TComparison comparison)
        {
            if (count == 0) { return 0; }
            if (comparison(data[0], value))
            {
                SizeType bound = 1;
                while (bound < count && comparison(data[bound], value))
                {
                    bound *= 2;
                }
                SizeType low = bound / 2;
                SizeType high = bound < count ? bound : count;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (comparison(data[mid], value)) { low = mid + 1; }
                    else { high = mid; }
                }
                return low;
            }
            return 0;
        }

        /// <summary>统计严格小于目标值的元素个数（在有序数组中等价于下界）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>小于目标值的元素数。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType Rank(const T* data, SizeType count,
                                           const T& value,
                                           TComparison comparison)
        {
            return LowerBound(data, count, value, comparison);
        }

        public:
        /// <summary>以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>log2(x)；x 非正返回 -1e300。</returns>
        [[nodiscard]] static double ApproxLog2(double x) noexcept
        {
            if (!(x > 0.0)) { return -1.0e300; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double mantissa = value.asDouble;
            const double s = (mantissa - 1.0) / (mantissa + 1.0);
            const double s2 = s * s;
            return static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
        }

        /// <summary>2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。</summary>
        /// <param name="x">指数。</param>
        /// <returns>2^x；溢出返回极大值，下溢返回 0。</returns>
        [[nodiscard]] static double ApproxExp2(double x) noexcept
        {
            if (x > 1023.0) { return 1.0e308; }
            if (x < -1074.0) { return 0.0; }
            const double kd = x >= 0.0
                ? static_cast<double>(static_cast<long long>(x + 0.5))
                : static_cast<double>(static_cast<long long>(x - 0.5));
            const double r = x - kd;
            const double poly = 1.0 + r * (0.6931471805599453 +
                                          r * (0.2402265069591007 + r * 0.05550410866482158));
            const int k = static_cast<int>(kd);
            if (k > 1023) { return 1.0e308; }
            if (k < -1074) { return 0.0; }
            union { double asDouble; UInt64 asBits; } power;
            power.asBits = static_cast<UInt64>(k + 1023) << 52;
            return poly * power.asDouble;
        }

        /// <summary>魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1/sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxInvSqrt(double x) noexcept
        {
            if (!(x > 0.0)) { return 0.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
            const double guess = value.asDouble;
            return guess * (1.5 - 0.5 * x * guess * guess);
        }

        /// <summary>基于倒数平方根的平方根近似（相对误差约 2e-3）。</summary>
        /// <param name="x">非负数。</param>
        /// <returns>sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxSqrt(double x) noexcept
        {
            return x > 0.0 ? x * ApproxInvSqrt(x) : 0.0;
        }

        /// <summary>无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。</summary>
        /// <param name="a">第一分量。</param>
        /// <param name="b">第二分量。</param>
        /// <returns>近似 sqrt(a*a + b*b)。</returns>
        [[nodiscard]] static double ApproxHypot(double a, double b) noexcept
        {
            double hi = a > b ? a : b;
            double lo = a > b ? b : a;
            if (hi < 0.0) { hi = -hi; }
            if (lo < 0.0) { lo = -lo; }
            if (hi == 0.0) { return 0.0; }
            const double t = lo / hi;
            return hi * (1.0 + 0.41421356 * t * t);
        }

    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/BitonicSearch.h ----
// ============================================================================
//  ASL/Algorithms/BitonicSearch.h
//  双调序列峰顶定位与目标查找：O(log n) 二分 + 形态检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  先增后减的双调序列（山形数组）在峰值两侧分别单调。逐段线性查找浪费
//  其结构；本文件先二分求峰顶，再在递增段与递减段各做一次标准二分，
//  同时提供 IsBitonic 形态判定，全部零分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>双调（山形）序列峰顶定位与查找工具。</summary>
    class BitonicSearch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitonicSearch() = delete;

        /// <summary>求双调序列最大元素下标（并列时取较早者）。</summary>
        /// <param name="data">先增后减序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>峰顶下标；空序列或空指针返回 0。</returns>
        [[nodiscard]] static SizeType FindPeak(const Int32* data,
                                                 SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] < data[mid + 1]) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>判断序列是否先严格递增后严格递减（允许单侧）。</summary>
        /// <param name="data">序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>符合双调返回 true。</returns>
        [[nodiscard]] static bool IsBitonic(const Int32* data,
                                              SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            SizeType i = 1;
            while (i < count && data[i - 1] < data[i]) { ++i; }
            while (i < count && data[i - 1] > data[i]) { ++i; }
            return i == count;
        }

        /// <summary>在双调序列中查找目标值。</summary>
        /// <param name="data">先增后减序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count,
                                             Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType peak = FindPeak(data, count);
            if (data[peak] == target) { return true; }
            if (target < data[peak])
            {
                SizeType low = 0;
                SizeType high = peak;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (data[mid] < target) { low = mid + 1; }
                    else { high = mid; }
                }
                if (low < peak && data[low] == target) { return true; }
            }
            SizeType low = peak + 1;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] > target) { low = mid + 1; }
                else { high = mid; }
            }
            return low < count && data[low] == target;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/BitReverse.h ----
// ============================================================================
//  ASL/Algorithms/BitReverse.h
//  位反转：8/16/32/64 位整数的位序翻转与字节序列整体位反转
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>位序翻转工具。</summary>
    class BitReverse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitReverse() = delete;

        /// <summary>翻转 8 位整数的位顺序。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt8 Reverse8(UInt8 value) noexcept
        {
            UInt32 x = value;
            x = ((x & 0xF0u) >> 4) | ((x & 0x0Fu) << 4);
            x = ((x & 0xCCu) >> 2) | ((x & 0x33u) << 2);
            x = ((x & 0xAAu) >> 1) | ((x & 0x55u) << 1);
            return static_cast<UInt8>(x);
        }

        /// <summary>翻转 16 位整数的位顺序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt16 Reverse16(UInt16 value) noexcept
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(Reverse8(static_cast<UInt8>(value & 0xFFu))) << 8) |
                Reverse8(static_cast<UInt8>(value >> 8)));
        }

        /// <summary>翻转 32 位整数的位顺序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt32 Reverse32(UInt32 value) noexcept
        {
            value = ((value & 0xFFFF0000u) >> 16) | ((value & 0x0000FFFFu) << 16);
            value = ((value & 0xFF00FF00u) >> 8) | ((value & 0x00FF00FFu) << 8);
            value = ((value & 0xF0F0F0F0u) >> 4) | ((value & 0x0F0F0F0Fu) << 4);
            value = ((value & 0xCCCCCCCCu) >> 2) | ((value & 0x33333333u) << 2);
            value = ((value & 0xAAAAAAAAu) >> 1) | ((value & 0x55555555u) << 1);
            return value;
        }

        /// <summary>翻转 64 位整数的位顺序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt64 Reverse64(UInt64 value) noexcept
        {
            return (static_cast<UInt64>(Reverse32(static_cast<UInt32>(value & 0xFFFFFFFFu))) << 32) |
                   static_cast<UInt64>(Reverse32(static_cast<UInt32>(value >> 32)));
        }

        /// <summary>原地反转字节序列的整个位序（字节倒序且每字节位翻转）。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        static void ReverseBitsInPlace(UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return; }
            SizeType left = 0;
            SizeType right = length - 1;
            while (left < right)
            {
                const UInt8 a = Reverse8(data[left]);
                const UInt8 b = Reverse8(data[right]);
                data[left] = b;
                data[right] = a;
                ++left;
                --right;
            }
            if (left == right) { data[left] = Reverse8(data[left]); }
        }

        public:
        /// <summary>统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>命中字节数。</returns>
        [[nodiscard]] static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(block, needle), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (data[index] == target) { ++total; } }
            return total;
        }

        /// <summary>查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>首次下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return InvalidIndex; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(block, needle)));
                if (mask != 0) { return index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask)); }
            }
            #endif
            for (; index < length; ++index) { if (data[index] == target) { return index; } }
            return InvalidIndex;
        }

        /// <summary>统计两个字节数组相同位置相等的个数（SSE2 并行比较）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>相等位置的个数。</returns>
        [[nodiscard]] static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (first == nullptr || second == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(a, b), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (first[index] == second[index]) { ++total; } }
            return total;
        }

        /// <summary>字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部相等返回 true。</returns>
        [[nodiscard]] static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (length == 0) { return true; }
            if (first == nullptr || second == nullptr) { return false; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                if (_mm_movemask_epi8(_mm_cmpeq_epi8(a, b)) != 0xFFFF) { return false; }
            }
            #endif
            for (; index < length; ++index) { if (first[index] != second[index]) { return false; } }
            return true;
        }

        /// <summary>按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>折叠得到的 64 位摘要。</returns>
        [[nodiscard]] static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            UInt64 result = 0, index = 0;
            for (; index + 8 <= length; index += 8)
            {
                UInt64 word = 0;
                for (SizeType k = 0; k < 8; ++k) { word |= static_cast<UInt64>(data[index + k]) << (k * 8); }
                result ^= word;
            }
            UInt64 tail = 0;
            for (SizeType k = index; k < length; ++k)
            {
                tail |= static_cast<UInt64>(data[k]) << ((k - index) * 8);
            }
            return result ^ tail;
        }

    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/ConvexHull.h ----
// ============================================================================
//  ASL/Algorithms/ConvexHull.h
//  二维凸包快速路径：Andrew 单调链 + 叉积包含判定与鞋带面积
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  几何裁剪、碰撞包围与点集分析常需先求凸包。暴力两两连线判定为 O(n³)；
//  本文件先按坐标排序，再用单调链上下两部分线性构造凸包，总 O(n log n)，
//  叉积统一使用 64 位整数避免坐标乘法溢出，并附带面积与点在包内判定。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>

namespace ASL::Algorithms
{
    /// <summary>二维整数点。</summary>
    struct HullPoint
    {
        /// <summary>X 坐标。</summary>
        Int32 X = 0;
        /// <summary>Y 坐标。</summary>
        Int32 Y = 0;
    };

    /// <summary>Andrew 单调链凸包与几何查询工具。</summary>
    class ConvexHull final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ConvexHull() = delete;

        /// <summary>计算三点叉积 (b-a)×(c-a)。</summary>
        /// <param name="a">基点。</param>
        /// <param name="b">第二点。</param>
        /// <param name="c">第三点。</param>
        /// <returns>64 位有符号叉积；正数表示左转。</returns>
        [[nodiscard]] static Int64 Cross(const HullPoint& a,
                                           const HullPoint& b,
                                           const HullPoint& c) noexcept
        {
            const Int64 abx = static_cast<Int64>(b.X) - a.X;
            const Int64 aby = static_cast<Int64>(b.Y) - a.Y;
            const Int64 acx = static_cast<Int64>(c.X) - a.X;
            const Int64 acy = static_cast<Int64>(c.Y) - a.Y;
            return abx * acy - aby * acx;
        }

        /// <summary>构造逆时针凸包顶点（不含重复的首点）。</summary>
        /// <param name="points">输入点数组。</param>
        /// <param name="count">输入点数。</param>
        /// <param name="scratch">长度至少 count 的排序工作区。</param>
        /// <param name="output">输出凸包数组，容量至少 count。</param>
        /// <returns>凸包顶点数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Build(const HullPoint* points,
                                              SizeType count,
                                              HullPoint* scratch,
                                              HullPoint* output)
        {
            if (count == 0) { return 0; }
            if (points == nullptr || scratch == nullptr || output == nullptr)
            {
                return 0;
            }
            for (SizeType i = 0; i < count; ++i) { scratch[i] = points[i]; }
            std::sort(scratch, scratch + count,
                      [](const HullPoint& a, const HullPoint& b)
                      {
                          return a.X < b.X || (a.X == b.X && a.Y < b.Y);
                      });
            if (count <= 2)
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = scratch[i]; }
                return count;
            }
            SizeType k = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (k >= 2 && Cross(output[k - 2], output[k - 1],
                                       scratch[i]) <= 0)
                {
                    --k;
                }
                output[k++] = scratch[i];
            }
            const SizeType lowerSize = k + 1;
            for (SizeType i = count - 1; i > 0; --i)
            {
                while (k >= lowerSize && Cross(output[k - 2], output[k - 1],
                                               scratch[i - 1]) <= 0)
                {
                    --k;
                }
                output[k++] = scratch[i - 1];
            }
            return k - 1;
        }

        /// <summary>用鞋带公式计算凸包面积的两倍。</summary>
        /// <param name="hull">逆时针凸包顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <returns>面积绝对值 × 2；顶点不足 3 返回 0。</returns>
        [[nodiscard]] static UInt64 DoubleArea(const HullPoint* hull,
                                                 SizeType count) noexcept
        {
            if (hull == nullptr || count < 3) { return 0; }
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const HullPoint& a = hull[i];
                const HullPoint& b = hull[(i + 1) % count];
                sum += static_cast<Int64>(a.X) * b.Y -
                       static_cast<Int64>(a.Y) * b.X;
            }
            return sum < 0 ? static_cast<UInt64>(-sum) : static_cast<UInt64>(sum);
        }

        /// <summary>判断点是否位于逆时针凸包内或边上。</summary>
        /// <param name="hull">逆时针凸包顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="point">待检查点。</param>
        /// <returns>在包内或边上返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Contains(const HullPoint* hull,
                                             SizeType count,
                                             const HullPoint& point) noexcept
        {
            if (hull == nullptr || count < 3) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (Cross(hull[i], hull[(i + 1) % count], point) < 0)
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/CountingSort.h ----
// ============================================================================
//  ASL/Algorithms/CountingSort.h
//  小整数键计数排序快速路径：直方图前缀和 + 稳定回写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  字节、端口号、等级分与有限状态编号等键值范围很小的序列若走比较排序，
//  O(n log n) 的比较与分支完全浪费。本文件用键值域直方图累计起点后稳定
//  回写：每个元素只做一次计数与一次写入，相等键保持原相对顺序，并支持
//  调用方提供计数数组以避免大键域栈占用。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>小范围整数键的稳定计数排序工具。</summary>
    class CountingSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountingSort() = delete;

        /// <summary>统计各键值出现次数（键值必须不大于 maxKey）。</summary>
        /// <typeparam name="T">无符号整数键类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="maxKey">最大键值。</param>
        /// <param name="counts">长度至少为 maxKey+1 的计数数组，调用前覆盖清零。</param>
        /// <returns>实际统计元素数；参数非法返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Histogram(const T* data, SizeType length,
                                                  SizeType maxKey,
                                                  UInt32* counts) noexcept
        {
            if (data == nullptr || counts == nullptr) { return 0; }
            for (SizeType k = 0; k <= maxKey; ++k) { counts[k] = 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType key = static_cast<SizeType>(data[i]);
                if (key > maxKey) { return 0; }
                ++counts[key];
            }
            return length;
        }

        /// <summary>按键值升序稳定排序到独立输出缓冲。</summary>
        /// <typeparam name="T">无符号整数键类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="maxKey">最大键值。</param>
        /// <param name="output">输出数组，不得与输入重叠。</param>
        /// <param name="counts">长度至少为 maxKey+1 的计数数组。</param>
        /// <returns>写出元素数；键值越界或参数非法返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Sort(const T* data, SizeType length,
                                             SizeType maxKey, T* output,
                                             UInt32* counts) noexcept
        {
            if (length == 0) { return 0; }
            if (data == nullptr || output == nullptr || counts == nullptr)
            {
                return 0;
            }
            for (SizeType k = 0; k <= maxKey; ++k) { counts[k] = 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType key = static_cast<SizeType>(data[i]);
                if (key > maxKey) { return 0; }
                ++counts[key];
            }
            UInt32 running = 0;
            for (SizeType k = 0; k <= maxKey; ++k)
            {
                const UInt32 frequency = counts[k];
                counts[k] = running;
                running += frequency;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType key = static_cast<SizeType>(data[i]);
                output[counts[key]++] = data[i];
            }
            return length;
        }

        /// <summary>字节数组计数排序便捷入口（内部使用 256 项计数）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出数组，不得与输入重叠。</param>
        /// <returns>写出字节数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType SortBytes(const UInt8* data, SizeType length,
                                                 UInt8* output) noexcept
        {
            UInt32 counts[256];
            return Sort(data, length, 255, output, counts);
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/EditDistance.h ----
// ============================================================================
//  ASL/Algorithms/EditDistance.h
//  编辑距离快速路径：双行滚动缓冲 + 带宽剪枝（Uk konen 带）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  拼写纠错、模糊匹配与 DNA 近似比对常只关心编辑距离是否不超过阈值 k。
//  完整 DP 需要 O(m*n) 时间与两行滚动空间；本文件在带约束时只计算
//  对角带 |i-j|<=k 内的单元（O(k*min(m,n))），带外按 k+1 饱和，提前
//  判定超限，避免长串上无谓的全矩阵计算。完整距离接口使用两行滚动数组。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>Levenshtein 编辑距离与阈值带查询。</summary>
    class EditDistance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EditDistance() = delete;

        /// <summary>计算完整 Levenshtein 编辑距离（插入/删除/替换各计 1）。</summary>
        /// <param name="left">字符串 A。</param>
        /// <param name="right">字符串 B。</param>
        /// <returns>最小编辑次数。</returns>
        [[nodiscard]] static SizeType Levenshtein(StringView left, StringView right)
        {
            if (left.Length() < right.Length())
            {
                const StringView swap = left;
                left = right;
                right = swap;
            }
            const SizeType m = left.Length();
            const SizeType n = right.Length();
            if (n == 0) { return m; }
            Collections::List<SizeType> previous;
            Collections::List<SizeType> current;
            previous.Resize(n + 1);
            current.Resize(n + 1);
            for (SizeType j = 0; j <= n; ++j) { previous[j] = j; }
            for (SizeType i = 1; i <= m; ++i)
            {
                current[0] = i;
                const char ca = left[i - 1];
                for (SizeType j = 1; j <= n; ++j)
                {
                    const SizeType cost = (ca == right[j - 1]) ? 0 : 1;
                    const SizeType del = previous[j] + 1;
                    const SizeType ins = current[j - 1] + 1;
                    const SizeType sub = previous[j - 1] + cost;
                    SizeType best = del < ins ? del : ins;
                    if (sub < best) { best = sub; }
                    current[j] = best;
                }
                for (SizeType j = 0; j <= n; ++j) { previous[j] = current[j]; }
            }
            return previous[n];
        }

        /// <summary>判断编辑距离是否不超过阈值，并可选返回精确距离。</summary>
        /// <param name="left">字符串 A。</param>
        /// <param name="right">字符串 B。</param>
        /// <param name="maxDistance">允许的最大编辑距离。</param>
        /// <param name="distance">可选：在距离 ≤ maxDistance 时写入精确值，否则保持不变。</param>
        /// <returns>距离 ≤ maxDistance 返回 true，否则 false。</returns>
        [[nodiscard]] static bool WithinDistance(StringView left, StringView right,
                                                  SizeType maxDistance,
                                                  SizeType* distance = nullptr)
        {
            const SizeType m = left.Length();
            const SizeType n = right.Length();
            if (m > n ? m - n > maxDistance : n - m > maxDistance) { return false; }
            if (maxDistance >= n && maxDistance >= m)
            {
                const SizeType exact = Levenshtein(left, right);
                if (exact <= maxDistance)
                {
                    if (distance != nullptr) { *distance = exact; }
                    return true;
                }
                return false;
            }
            const SizeType infinity = maxDistance + 1;
            Collections::List<SizeType> previous;
            Collections::List<SizeType> current;
            previous.Resize(n + 1);
            current.Resize(n + 1);
            for (SizeType j = 0; j <= n; ++j)
            {
                previous[j] = j <= maxDistance ? j : infinity;
            }
            for (SizeType i = 1; i <= m; ++i)
            {
                const SizeType low = i > maxDistance ? i - maxDistance : 0;
                const SizeType high = i + maxDistance < n ? i + maxDistance : n;
                for (SizeType j = 0; j <= n; ++j) { current[j] = infinity; }
                if (low == 0) { current[0] = i; }
                const char ca = left[i - 1];
                for (SizeType j = (low == 0 ? 1 : low); j <= high; ++j)
                {
                    const SizeType cost = (ca == right[j - 1]) ? 0 : 1;
                    SizeType best = previous[j] + 1;
                    if (current[j - 1] + 1 < best) { best = current[j - 1] + 1; }
                    if (previous[j - 1] + cost < best) { best = previous[j - 1] + cost; }
                    current[j] = best > infinity ? infinity : best;
                }
                const bool anyInBand = low <= high;
                if (!anyInBand) { return false; }
                for (SizeType j = 0; j <= n; ++j) { previous[j] = current[j]; }
                SizeType rowMin = previous[0];
                for (SizeType j = 1; j <= n; ++j)
                {
                    if (previous[j] < rowMin) { rowMin = previous[j]; }
                }
                if (rowMin > maxDistance) { return false; }
            }
            const SizeType result = previous[n];
            if (result <= maxDistance)
            {
                if (distance != nullptr) { *distance = result; }
                return true;
            }
            return false;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/HeapSort.h ----
// ============================================================================
//  ASL/Algorithms/HeapSort.h
//  原地堆排序快速路径：下沉建堆 + 最大堆逐个交换
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  不需要额外缓冲且要避免快排最坏退化的场景适合堆排序。本文件以泛型
//  比较实现原地升序/降序堆排序，额外空间 O(1)，另提供最大堆性质检查，
//  便于验证排序与优先队列状态。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>原地堆排序与最大堆检查工具。</summary>
    class HeapSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapSort() = delete;

        /// <summary>原地按升序排序（最大堆提取到尾部）。</summary>
        /// <typeparam name="T">支持小于比较与移动的类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void Sort(T* data, SizeType count)
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDown(data, start - 1, count);
            }
            for (SizeType end = count; end > 1; --end)
            {
                T temp = data[0];
                data[0] = data[end - 1];
                data[end - 1] = temp;
                SiftDown(data, 0, end - 1);
            }
        }

        /// <summary>原地按降序排序（最小堆提取到尾部）。</summary>
        /// <typeparam name="T">支持小于比较与移动的类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void SortDescending(T* data, SizeType count)
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDownMin(data, start - 1, count);
            }
            for (SizeType end = count; end > 1; --end)
            {
                T temp = data[0];
                data[0] = data[end - 1];
                data[end - 1] = temp;
                SiftDownMin(data, 0, end - 1);
            }
        }

        /// <summary>检查数组是否满足最大堆性质。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>所有父节点都不小于子节点返回 true；空数组返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsMaxHeap(const T* data,
                                              SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[(i - 1) / 2] < data[i]) { return false; }
            }
            return true;
        }

    private:
        template <typename T>
        static void SiftDown(T* data, SizeType index, SizeType size)
        {
            while (true)
            {
                SizeType child = index * 2 + 1;
                if (child >= size) { break; }
                const SizeType right = child + 1;
                if (right < size && data[child] < data[right]) { child = right; }
                if (!(data[index] < data[child])) { break; }
                T temp = data[index];
                data[index] = data[child];
                data[child] = temp;
                index = child;
            }
        }

        template <typename T>
        static void SiftDownMin(T* data, SizeType index, SizeType size)
        {
            while (true)
            {
                SizeType child = index * 2 + 1;
                if (child >= size) { break; }
                const SizeType right = child + 1;
                if (right < size && data[right] < data[child]) { child = right; }
                if (!(data[child] < data[index])) { break; }
                T temp = data[index];
                data[index] = data[child];
                data[child] = temp;
                index = child;
            }
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/HistogramOps.h ----
// ============================================================================
//  ASL/Algorithms/HistogramOps.h
//  256 桶字节直方图快速路径：单遍统计、前缀累计、众数与区间计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  字节分布分析、编码检测与压缩基线都需要对任意缓冲区做 256 值直方图。
//  通用哈希表计数会产生大量散列与分配；本文件直接使用调用方提供的 256
//  项计数数组，单遍累加后给出累计前缀、众数、区间 [lo,hi] 计数、不同值
//  个数与香农熵，适合对热路径文本/二进制快速摸底。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>

namespace ASL::Algorithms
{
    /// <summary>256 桶字节直方图统计工具。</summary>
    class HistogramOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramOps() = delete;

        /// <summary>统计字节数组出现次数，覆盖写入 256 项计数。</summary>
        /// <param name="data">字节数组首指针（可为空，此时 count 须为 0）。</param>
        /// <param name="count">字节数。</param>
        /// <param name="histogram">调用方提供的 256 项计数数组。</param>
        static void Build(const UInt8* data, SizeType count,
                           SizeType* histogram) noexcept
        {
            if (histogram == nullptr) { return; }
            for (SizeType i = 0; i < 256; ++i) { histogram[i] = 0; }
            if (data == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { ++histogram[data[i]]; }
        }

        /// <summary>统计字符串字节的出现次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="histogram">调用方提供的 256 项计数数组。</param>
        static void Build(StringView text, SizeType* histogram) noexcept
        {
            Build(reinterpret_cast<const UInt8*>(text.Data()), text.Length(), histogram);
        }

        /// <summary>计算包含式前缀和：prefix[i] 为字节 0..i 的总数。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <param name="prefix">256 项前缀输出数组。</param>
        static void Prefix(const SizeType* histogram, SizeType* prefix) noexcept
        {
            if (histogram == nullptr || prefix == nullptr) { return; }
            SizeType running = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                running += histogram[i];
                prefix[i] = running;
            }
        }

        /// <summary>求出现次数最多的字节（并列取较小值）。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <param name="outCount">可选：写入该字节的出现次数。</param>
        /// <returns>众数字节；所有计数为 0 时返回 0。</returns>
        [[nodiscard]] static UInt8 Mode(const SizeType* histogram,
                                         SizeType* outCount = nullptr) noexcept
        {
            UInt8 mode = 0;
            SizeType best = 0;
            if (histogram != nullptr)
            {
                for (SizeType i = 0; i < 256; ++i)
                {
                    if (histogram[i] > best)
                    {
                        best = histogram[i];
                        mode = static_cast<UInt8>(i);
                    }
                }
            }
            if (outCount != nullptr) { *outCount = best; }
            return mode;
        }

        /// <summary>统计值落在闭区间 [low, high] 的字节数，使用前缀数组 O(1) 查询。</summary>
        /// <param name="prefix">Prefix 产生的 256 项前缀数组。</param>
        /// <param name="low">下界字节（含）。</param>
        /// <param name="high">上界字节（含）。</param>
        /// <returns>区间计数；low &gt; high 或空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountRange(const SizeType* prefix,
                                                  UInt8 low, UInt8 high) noexcept
        {
            if (prefix == nullptr || low > high) { return 0; }
            return prefix[high] - (low == 0 ? 0 : prefix[low - 1]);
        }

        /// <summary>统计出现次数非零的字节种类数。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <returns>不同字节值个数。</returns>
        [[nodiscard]] static SizeType DistinctCount(const SizeType* histogram) noexcept
        {
            SizeType distinct = 0;
            if (histogram == nullptr) { return 0; }
            for (SizeType i = 0; i < 256; ++i)
            {
                if (histogram[i] != 0) { ++distinct; }
            }
            return distinct;
        }

        /// <summary>按直方图计算以 2 为底的香农熵（单位 bit/字节）。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <param name="total">字节总数（通常为 Prefix 的最后一项）。</param>
        /// <returns>熵值；total 为 0 返回 0。</returns>
        [[nodiscard]] static double EntropyBits(const SizeType* histogram,
                                                  SizeType total) noexcept
        {
            if (histogram == nullptr || total == 0) { return 0.0; }
            const double denominator = static_cast<double>(total);
            double entropy = 0.0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (histogram[i] == 0) { continue; }
                const double probability = static_cast<double>(histogram[i]) / denominator;
                entropy -= probability * std::log2(probability);
            }
            return entropy;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/InversionCount.h ----
// ============================================================================
//  ASL/Algorithms/InversionCount.h
// 逆序对计数快速路径：自底向上归并 + 左右半区逆序增量
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  排名偏差、协作过滤相似度与排序距离需要统计逆序对数量，暴力双重循环
//  为 O(n²)。本文件使用迭代式自底向上归并排序：合并时若右半区元素更小，
//  则左半区剩余的所有元素都与它构成逆序，一次性累加 mid-left；每层只做
//  线性合并，总时间 O(n log n)，外部工作区仅需与输入等长。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>逆序对计数与相邻交换距离计算工具。</summary>
    class InversionCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InversionCount() = delete;

        /// <summary>统计逆序对数量（i&lt;j 且 data[i]&gt;data[j]）。</summary>
        /// <typeparam name="T">支持小于比较与拷贝赋值的类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="workspace">长度至少为 count 的外部工作区。</param>
        /// <param name="inversions">成功时写入逆序对数量。</param>
        /// <returns>成功返回 true；count&gt;1 且空指针时返回 false 且不改输出。</returns>
        template <typename T>
        [[nodiscard]] static bool Count(const T* data, SizeType count,
                                          T* workspace, UInt64& inversions)
        {
            if (count < 2) { inversions = 0; return true; }
            if (data == nullptr || workspace == nullptr) { return false; }
            Collections::List<T> buffer;
            buffer.Resize(count);
            T* source = &buffer[0];
            for (SizeType i = 0; i < count; ++i) { source[i] = data[i]; }
            T* target = workspace;
            UInt64 total = 0;
            for (SizeType width = 1; width < count; width *= 2)
            {
                for (SizeType left = 0; left < count; left += width * 2)
                {
                    SizeType middle = left + width;
                    if (middle > count) { middle = count; }
                    SizeType right = left + width * 2;
                    if (right > count) { right = count; }
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType out = left;
                    while (i < middle && j < right)
                    {
                        if (source[j] < source[i])
                        {
                            target[out++] = source[j++];
                            total += static_cast<UInt64>(middle - i);
                        }
                        else
                        {
                            target[out++] = source[i++];
                        }
                    }
                    while (i < middle) { target[out++] = source[i++]; }
                    while (j < right) { target[out++] = source[j++]; }
                }
                T* swap = source;
                source = target;
                target = swap;
            }
            inversions = total;
            return true;
        }

        /// <summary>以小规模朴素比较统计逆序对（用于小数组或对拍）。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>逆序对数量；空指针或不足两个元素返回 0。</returns>
        template <typename T>
        [[nodiscard]] static UInt64 CountNaive(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (data[j] < data[i]) { ++total; }
                }
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/Kadane.h ----
// ============================================================================
//  ASL/Algorithms/Kadane.h
//  最大/最小连续子段和快速路径：单遍状态更新并记录区间端点
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  股票收益、信号能量与性能采样常求连续区间的最大或最小累积和。分治
//  实现常数较大；本文件使用 Kadane 状态机：每个位置比较"接续前段"与
//  "从当前重新开始"，同时维护最优区间起止，时间 O(n)、空间 O(1)，并
//  正确处理全负数与空输入边界。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>最大与最小连续子段和计算工具。</summary>
    class Kadane final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Kadane() = delete;

        /// <summary>计算最大连续子段和。</summary>
        /// <typeparam name="T">支持加法与大于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大子段和；空序列或空指针返回 T{}。</returns>
        template <typename T>
        [[nodiscard]] static T MaxSum(const T* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] > data[i]) { current = current + data[i]; }
                else { current = data[i]; }
                if (current > best) { best = current; }
            }
            return best;
        }

        /// <summary>计算最大连续子段和并输出区间 [begin, end)。</summary>
        /// <typeparam name="T">支持加法与大于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">成功时写入起始下标。</param>
        /// <param name="end">成功时写入结束下标（不含）。</param>
        /// <returns>最大子段和；空序列返回 T{} 且区间为 [0,0)。</returns>
        template <typename T>
        [[nodiscard]] static T MaxRange(const T* data, SizeType count,
                                          SizeType& begin, SizeType& end)
        {
            begin = 0;
            end = 0;
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            SizeType currentBegin = 0;
            SizeType bestBegin = 0;
            SizeType bestEnd = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] > data[i])
                {
                    current = current + data[i];
                }
                else
                {
                    current = data[i];
                    currentBegin = i;
                }
                if (current > best)
                {
                    best = current;
                    bestBegin = currentBegin;
                    bestEnd = i + 1;
                }
            }
            begin = bestBegin;
            end = bestEnd;
            return best;
        }

        /// <summary>计算最小连续子段和。</summary>
        /// <typeparam name="T">支持加法与小于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小子段和；空序列或空指针返回 T{}。</returns>
        template <typename T>
        [[nodiscard]] static T MinSum(const T* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] < data[i]) { current = current + data[i]; }
                else { current = data[i]; }
                if (current < best) { best = current; }
            }
            return best;
        }

        /// <summary>计算最小连续子段和并输出区间 [begin, end)。</summary>
        /// <typeparam name="T">支持加法与小于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">成功时写入起始下标。</param>
        /// <param name="end">成功时写入结束下标（不含）。</param>
        /// <returns>最小子段和；空序列返回 T{} 且区间为 [0,0)。</returns>
        template <typename T>
        [[nodiscard]] static T MinRange(const T* data, SizeType count,
                                          SizeType& begin, SizeType& end)
        {
            begin = 0;
            end = 0;
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            SizeType currentBegin = 0;
            SizeType bestBegin = 0;
            SizeType bestEnd = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] < data[i])
                {
                    current = current + data[i];
                }
                else
                {
                    current = data[i];
                    currentBegin = i;
                }
                if (current < best)
                {
                    best = current;
                    bestBegin = currentBegin;
                    bestEnd = i + 1;
                }
            }
            begin = bestBegin;
            end = bestEnd;
            return best;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/Lcs.h ----
// ============================================================================
//  ASL/Algorithms/Lcs.h
//  最长公共子序列长度：位并行（bitset）LCS，O(m*n/64)
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用 O(m*n) 动态规划在数百到数千字节的文本/二进制比较上耗时明显；
//  位并行 LCS 用每个字母的出现位图与按字并行更新状态位向量，每个 B 字符
//  只做 m/64 次字运算，把时间降一个数量级，且只用 O(256*m/64) 位图空间。
//  本实现按字节字母表建位图，支持任意 8 位字符与多字长串。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>位并行最长公共子序列长度计算。</summary>
    class Lcs final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Lcs() = delete;

        /// <summary>计算两个字符串的最长公共子序列长度。</summary>
        /// <param name="left">字符串 A（作为位图列）。</param>
        /// <param name="right">字符串 B（作为扫描行）。</param>
        /// <returns>LCS 长度；任一为空返回 0。</returns>
        [[nodiscard]] static SizeType Length(StringView left, StringView right)
        {
            if (left.IsEmpty() || right.IsEmpty()) { return 0; }
            const SizeType m = left.Length();
            const SizeType words = (m + 63) / 64;
            Collections::List<UInt64> masks;
            masks.Resize(256 * words);
            for (SizeType i = 0; i < m; ++i)
            {
                const SizeType code = static_cast<unsigned char>(left[i]);
                masks[code * words + i / 64] |= 1ull << (i % 64);
            }
            Collections::List<UInt64> state;
            state.Resize(words);
            for (SizeType i = 0; i < words; ++i) { state[i] = 0; }
            Collections::List<UInt64> shifted;
            shifted.Resize(words);
            const SizeType rightLength = right.Length();
            for (SizeType k = 0; k < rightLength; ++k)
            {
                const SizeType code = static_cast<unsigned char>(right[k]);
                const SizeType base = code * words;
                for (SizeType w = 0; w < words; ++w)
                {
                    const UInt64 s = state[w];
                    shifted[w] = (s << 1) | (w == 0 ? 1ull : (state[w - 1] >> 63));
                }
                UInt64 borrow = 0;
                for (SizeType w = 0; w < words; ++w)
                {
                    const UInt64 x = masks[base + w] | state[w];
                    const UInt64 t = shifted[w];
                    const UInt64 diff1 = x - t;
                    const UInt64 borrow1 = x < t ? 1ull : 0ull;
                    const UInt64 diff2 = diff1 - borrow;
                    const UInt64 borrow2 = diff1 < borrow ? 1ull : 0ull;
                    state[w] = x & ~diff2;
                    borrow = borrow1 | borrow2;
                }
            }
            SizeType total = 0;
            for (SizeType w = 0; w < words; ++w)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(state[w]));
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/LongestRunOps.h ----
// ============================================================================
//  ASL/Algorithms/LongestRunOps.h
//  连续相同字节最长游程、游程总数与起始位置统计（单遍扫描）
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>连续相同字节游程统计工具。</summary>
    class LongestRunOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LongestRunOps() = delete;

        /// <summary>统计指定字节值的最长连续游程。</summary>
        /// <param name="data">字节数组；count 为 0 时可为空。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">要匹配的字节值。</param>
        /// <param name="start">可选输出：最长游程起始下标。</param>
        /// <returns>最长游程长度；无匹配返回 0。</returns>
        [[nodiscard]] static SizeType LongestRun(const UInt8* data, SizeType count,
                                                   UInt8 value,
                                                   SizeType* start = nullptr) noexcept
        {
            if (start != nullptr) { *start = 0; }
            if (data == nullptr || count == 0) { return 0; }
            SizeType bestLength = 0;
            SizeType bestStart = 0;
            SizeType index = 0;
            while (index < count)
            {
                if (data[index] != value)
                {
                    ++index;
                    continue;
                }
                const SizeType runStart = index;
                while (index < count && data[index] == value) { ++index; }
                const SizeType runLength = index - runStart;
                if (runLength > bestLength)
                {
                    bestLength = runLength;
                    bestStart = runStart;
                }
            }
            if (start != nullptr) { *start = bestStart; }
            return bestLength;
        }

        /// <summary>统计任意字节值的最长连续游程。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="start">输出：最长游程起始下标（无数据为 0）。</param>
        /// <param name="value">输出：最长游程的字节值（无数据为 0）。</param>
        /// <returns>最长游程长度。</returns>
        [[nodiscard]] static SizeType LongestEqualRun(const UInt8* data, SizeType count,
                                                        SizeType& start,
                                                        UInt8& value) noexcept
        {
            start = 0;
            value = 0;
            if (data == nullptr || count == 0) { return 0; }
            SizeType bestLength = 1;
            SizeType bestStart = 0;
            UInt8 bestValue = data[0];
            SizeType index = 0;
            while (index < count)
            {
                const SizeType runStart = index;
                const UInt8 current = data[index];
                while (index < count && data[index] == current) { ++index; }
                const SizeType runLength = index - runStart;
                if (runLength > bestLength)
                {
                    bestLength = runLength;
                    bestStart = runStart;
                    bestValue = current;
                }
            }
            start = bestStart;
            value = bestValue;
            return bestLength;
        }

        /// <summary>统计字节数组中极大连续游程的段数。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>游程段数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType CountRuns(const UInt8* data,
                                                 SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (data[index] != data[index - 1]) { ++runs; }
            }
            return runs;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/Majority.h ----
// ============================================================================
//  ASL/Algorithms/Majority.h
//  多数元素查找：Boyer-Moore 投票 + 二次确认，严格超过一半才返回
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  投票、日志去重与共识统计常需判断某值是否占严格多数。用哈希表计数会
//  引入分配与哈希开销；Boyer-Moore 投票只需一次线性扫描与 O(1) 空间找出
//  候选，再用第二次扫描确认其出现次数确实大于 n/2，避免无多数时误报。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>Boyer-Moore 多数元素候选与确认工具。</summary>
    class Majority final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Majority() = delete;

        /// <summary>通过投票得到多数候选（不保证真的过半）。</summary>
        /// <typeparam name="T">支持相等比较与默认构造的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="candidate">非空时写入候选值。</param>
        /// <returns>序列非空返回 true；空指针或空序列返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool Candidate(const T* data, SizeType count,
                                              T& candidate)
        {
            if (data == nullptr || count == 0) { return false; }
            T current = data[0];
            SizeType balance = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (balance == 0)
                {
                    current = data[i];
                    balance = 1;
                }
                else if (data[i] == current) { ++balance; }
                else { --balance; }
            }
            candidate = current;
            return true;
        }

        /// <summary>统计指定值在序列中出现次数。</summary>
        /// <typeparam name="T">支持相等比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待统计值。</param>
        /// <returns>出现次数；空指针返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Count(const T* data, SizeType count,
                                              const T& value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] == value) { ++total; }
            }
            return total;
        }

        /// <summary>判断指定值是否严格超过元素总数的一半。</summary>
        /// <typeparam name="T">支持相等比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待判断值。</param>
        /// <returns>出现次数大于 count/2 返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsMajority(const T* data, SizeType count,
                                               const T& value) noexcept
        {
            if (count == 0) { return false; }
            return Count(data, count, value) * 2 > count;
        }

        /// <summary>查找严格多数元素并返回其出现次数。</summary>
        /// <typeparam name="T">支持相等比较与默认构造的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="result">找到时写入多数元素。</param>
        /// <param name="frequency">找到时写入出现次数。</param>
        /// <returns>存在严格多数返回 true；否则返回 false 且输出不变。</returns>
        template <typename T>
        [[nodiscard]] static bool Find(const T* data, SizeType count,
                                         T& result, SizeType& frequency)
        {
            if (data == nullptr || count == 0) { return false; }
            T candidate{};
            if (!Candidate(data, count, candidate)) { return false; }
            const SizeType occurrences = Count(data, count, candidate);
            if (occurrences * 2 <= count) { return false; }
            result = candidate;
            frequency = occurrences;
            return true;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/MatrixMultiply.h ----
// ============================================================================
//  ASL/Algorithms/MatrixMultiply.h
//  整数矩阵乘法与逐元素运算：转置 B 提升行主序缓存局部性
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  行主序矩阵相乘若直接按 B 的列下标访问，会不断跨行跳跃造成缓存未命中。
//  本文件先把 B 转置到调用方缓冲，再让 A 行与 B 转置行连续点乘，并用
//  Int64 累加避免中间溢出；同时提供矩阵加法与主对角线迹查询。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>行主序整数矩阵基础运算工具。</summary>
    class MatrixMultiply final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixMultiply() = delete;

        /// <summary>计算 A(rowsA×colsA) × B(colsA×colsB)。</summary>
        /// <param name="a">左矩阵行主序数据。</param>
        /// <param name="rowsA">左矩阵行数。</param>
        /// <param name="colsA">左矩阵列数，也等于 B 行数。</param>
        /// <param name="b">右矩阵行主序数据。</param>
        /// <param name="colsB">右矩阵列数。</param>
        /// <param name="scratch">B 转置工作区，长度 colsA×colsB。</param>
        /// <param name="output">输出矩阵，长度 rowsA×colsB。</param>
        /// <returns>成功返回 true；空指针或维度为 0 返回 false。</returns>
        [[nodiscard]] static bool Multiply(const Int32* a, SizeType rowsA,
                                             SizeType colsA, const Int32* b,
                                             SizeType colsB, Int32* scratch,
                                             Int64* output) noexcept
        {
            if (a == nullptr || b == nullptr || scratch == nullptr ||
                output == nullptr || rowsA == 0 || colsA == 0 || colsB == 0)
            {
                return false;
            }
            for (SizeType r = 0; r < colsA; ++r)
            {
                for (SizeType c = 0; c < colsB; ++c)
                {
                    scratch[c * colsA + r] = b[r * colsB + c];
                }
            }
            for (SizeType r = 0; r < rowsA; ++r)
            {
                for (SizeType c = 0; c < colsB; ++c)
                {
                    Int64 sum = 0;
                    const Int32* rowA = a + r * colsA;
                    const Int32* colB = scratch + c * colsA;
                    for (SizeType k = 0; k < colsA; ++k)
                    {
                        sum += static_cast<Int64>(rowA[k]) *
                               static_cast<Int64>(colB[k]);
                    }
                    output[r * colsB + c] = sum;
                }
            }
            return true;
        }

        /// <summary>逐元素相加两个 Int64 矩阵。</summary>
        /// <param name="a">左矩阵。</param>
        /// <param name="b">右矩阵。</param>
        /// <param name="count">元素总数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>成功返回 true；空指针返回 false，空长度返回 true。</returns>
        [[nodiscard]] static bool Add(const Int64* a, const Int64* b,
                                        SizeType count,
                                        Int64* output) noexcept
        {
            if (count == 0) { return true; }
            if (a == nullptr || b == nullptr || output == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i) { output[i] = a[i] + b[i]; }
            return true;
        }

        /// <summary>计算 size×size 方阵的迹。</summary>
        /// <param name="matrix">方阵数据。</param>
        /// <param name="size">边长。</param>
        /// <param name="result">成功时写入主对角线之和。</param>
        /// <returns>成功返回 true；空指针或 size 为 0 返回 false。</returns>
        [[nodiscard]] static bool Trace(const Int64* matrix, SizeType size,
                                          Int64& result) noexcept
        {
            if (matrix == nullptr || size == 0) { return false; }
            Int64 sum = 0;
            for (SizeType i = 0; i < size; ++i)
            {
                sum += matrix[i * size + i];
            }
            result = sum;
            return true;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/MedianOfTwoSorted.h ----
// ============================================================================
//  ASL/Algorithms/MedianOfTwoSorted.h
//  两个有序数组中位数与第 k 小元素：O(log(m+n)) 分割二分
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  合并两个有序序列再取中位数需要 O(m+n) 时间与等长额外空间。对分割点
//  做二分只需 O(log(m+n)) 且零分配；本文件在 Int32 极值处使用哨兵边界，
//  用 Int64 计算偶数中位数的平均值以避免溢出。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>两条升序 Int32 数组的中位数与顺序统计工具。</summary>
    class MedianOfTwoSorted final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MedianOfTwoSorted() = delete;

        /// <summary>计算两个升序数组中位数。</summary>
        /// <param name="left">第一条升序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">第二条升序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="result">成功时写入中位数。</param>
        /// <returns>至少有一个元素且指针有效返回 true。</returns>
        [[nodiscard]] static bool FindMedian(const Int32* left, SizeType leftCount,
                                               const Int32* right,
                                               SizeType rightCount,
                                               double& result) noexcept
        {
            if (leftCount + rightCount == 0) { return false; }
            if ((leftCount > 0 && left == nullptr) ||
                (rightCount > 0 && right == nullptr))
            {
                return false;
            }
            const SizeType total = leftCount + rightCount;
            const SizeType half = (total + 1) / 2;
            SizeType low = 0;
            SizeType high = leftCount;
            const Int32 minSentinel = static_cast<Int32>(0x80000000u);
            const Int32 maxSentinel = 0x7FFFFFFF;
            while (low <= high)
            {
                const SizeType i = low + (high - low) / 2;
                const SizeType j = half - i;
                if (j > rightCount)
                {
                    low = i + 1;
                    continue;
                }
                const Int32 leftMax = (i == 0) ? minSentinel : left[i - 1];
                const Int32 leftMin = (i == leftCount) ? maxSentinel : left[i];
                const Int32 rightMax = (j == 0) ? minSentinel : right[j - 1];
                const Int32 rightMin = (j == rightCount) ? maxSentinel : right[j];
                if (leftMax <= rightMin && rightMax <= leftMin)
                {
                    const Int32 hiSide = leftMax > rightMax ? leftMax : rightMax;
                    if ((total & 1u) != 0)
                    {
                        result = static_cast<double>(hiSide);
                    }
                    else
                    {
                        const Int32 loSide = leftMin < rightMin ? leftMin : rightMin;
                        result = (static_cast<Int64>(hiSide) +
                                  static_cast<Int64>(loSide)) * 0.5;
                    }
                    return true;
                }
                if (leftMax > rightMin) { high = i - 1; }
                else { low = i + 1; }
            }
            return false;
        }

        /// <summary>查找合并后第 k 小元素（0 基）。</summary>
        /// <param name="left">第一条升序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">第二条升序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="k">0 基序号，必须小于两数组长度之和。</param>
        /// <param name="result">成功时写入第 k 小元素。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool Kth(const Int32* left, SizeType leftCount,
                                        const Int32* right, SizeType rightCount,
                                        SizeType k, Int32& result) noexcept
        {
            if (k >= leftCount + rightCount) { return false; }
            if ((leftCount > 0 && left == nullptr) ||
                (rightCount > 0 && right == nullptr))
            {
                return false;
            }
            const SizeType needed = k + 1;
            SizeType low = leftCount < needed ? needed - rightCount : 0;
            SizeType high = leftCount < needed ? leftCount : needed;
            const Int32 minSentinel = static_cast<Int32>(0x80000000u);
            const Int32 maxSentinel = 0x7FFFFFFF;
            while (low <= high)
            {
                const SizeType i = low + (high - low) / 2;
                const SizeType j = needed - i;
                if (j > rightCount)
                {
                    low = i + 1;
                    continue;
                }
                const Int32 leftMax = (i == 0) ? minSentinel : left[i - 1];
                const Int32 leftMin = (i == leftCount) ? maxSentinel : left[i];
                const Int32 rightMax = (j == 0) ? minSentinel : right[j - 1];
                const Int32 rightMin = (j == rightCount) ? maxSentinel : right[j];
                if (leftMax <= rightMin && rightMax <= leftMin)
                {
                    result = leftMax > rightMax ? leftMax : rightMax;
                    return true;
                }
                if (leftMax > rightMin) { high = i - 1; }
                else { low = i + 1; }
            }
            return false;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/MergeK.h ----
// ============================================================================
//  ASL/Algorithms/MergeK.h
//  多路有序数组归并：外部三数组最小堆，O(total log k) 零内部分配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排索引、日志归并与外部排序常需要把 k 条已升序数组合成一条。两两
//  合并会产生多轮中间缓冲；本文件用调用方提供的堆数组维护每条流的当前
//  元素，每次取最小并推进对应流，堆大小恒为 k，输出稳定且可在容量耗尽
//  时安全截断。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>k 路有序 UInt32 数组归并工具。</summary>
    class MergeK final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeK() = delete;

        /// <summary>统计 k 条输入数组的元素总数。</summary>
        /// <param name="lengths">长度数组。</param>
        /// <param name="streamCount">流个数。</param>
        /// <returns>元素总数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType TotalLength(const SizeType* lengths,
                                                    SizeType streamCount) noexcept
        {
            if (lengths == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < streamCount; ++i) { total += lengths[i]; }
            return total;
        }

        /// <summary>把 k 条升序 UInt32 数组归并到输出缓冲。</summary>
        /// <param name="streams">升序数组指针数组。</param>
        /// <param name="lengths">每条流的长度。</param>
        /// <param name="streamCount">流个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="outputCapacity">输出容量。</param>
        /// <param name="heapValues">堆值数组，容量至少 streamCount。</param>
        /// <param name="heapStreams">堆元素所属流下标数组。</param>
        /// <param name="heapPositions">堆元素在流内的下标数组。</param>
        /// <param name="heapCapacity">三个堆数组的长度。</param>
        /// <returns>实际写出元素数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Merge(
            const UInt32* const* streams, const SizeType* lengths,
            SizeType streamCount, UInt32* output, SizeType outputCapacity,
            UInt32* heapValues, SizeType* heapStreams,
            SizeType* heapPositions, SizeType heapCapacity) noexcept
        {
            if (streams == nullptr || lengths == nullptr ||
                output == nullptr || heapValues == nullptr ||
                heapStreams == nullptr || heapPositions == nullptr ||
                streamCount == 0 || outputCapacity == 0 ||
                heapCapacity < streamCount)
            {
                return 0;
            }
            SizeType heapSize = 0;
            for (SizeType s = 0; s < streamCount; ++s)
            {
                if (streams[s] == nullptr || lengths[s] == 0) { continue; }
                if (heapSize >= heapCapacity) { return 0; }
                heapValues[heapSize] = streams[s][0];
                heapStreams[heapSize] = s;
                heapPositions[heapSize] = 0;
                SiftUp(heapValues, heapStreams, heapPositions, heapSize);
                ++heapSize;
            }
            SizeType written = 0;
            while (heapSize > 0 && written < outputCapacity)
            {
                output[written++] = heapValues[0];
                const SizeType s = heapStreams[0];
                SizeType pos = heapPositions[0] + 1;
                if (pos < lengths[s])
                {
                    heapValues[0] = streams[s][pos];
                    heapPositions[0] = pos;
                    SiftDown(heapValues, heapStreams, heapPositions,
                             heapSize, 0);
                }
                else
                {
                    --heapSize;
                    if (heapSize > 0)
                    {
                        heapValues[0] = heapValues[heapSize];
                        heapStreams[0] = heapStreams[heapSize];
                        heapPositions[0] = heapPositions[heapSize];
                        SiftDown(heapValues, heapStreams, heapPositions,
                                 heapSize, 0);
                    }
                }
            }
            return written;
        }

    private:
        [[nodiscard]] static bool Less(UInt32 valueA, SizeType streamA,
                                         UInt32 valueB, SizeType streamB) noexcept
        {
            return valueA < valueB || (valueA == valueB && streamA < streamB);
        }

        static void Swap(UInt32* values, SizeType* streams,
                           SizeType* positions, SizeType a, SizeType b) noexcept
        {
            const UInt32 tv = values[a]; values[a] = values[b]; values[b] = tv;
            const SizeType ts = streams[a]; streams[a] = streams[b]; streams[b] = ts;
            const SizeType tp = positions[a]; positions[a] = positions[b];
            positions[b] = tp;
        }

        static void SiftUp(UInt32* values, SizeType* streams,
                             SizeType* positions, SizeType index) noexcept
        {
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (!Less(values[index], streams[index],
                          values[parent], streams[parent]))
                {
                    break;
                }
                Swap(values, streams, positions, index, parent);
                index = parent;
            }
        }

        static void SiftDown(UInt32* values, SizeType* streams,
                               SizeType* positions, SizeType size,
                               SizeType index) noexcept
        {
            while (true)
            {
                const SizeType left = index * 2 + 1;
                if (left >= size) { break; }
                SizeType best = left;
                const SizeType right = left + 1;
                if (right < size &&
                    Less(values[right], streams[right],
                         values[left], streams[left]))
                {
                    best = right;
                }
                if (!Less(values[best], streams[best],
                          values[index], streams[index]))
                {
                    break;
                }
                Swap(values, streams, positions, index, best);
                index = best;
            }
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/MonotonicSearch.h ----
// ============================================================================
//  ASL/Algorithms/MonotonicSearch.h
//  单调/旋转/山脉序列定位：二分旋转点、旋转查找与最长非降连续段
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志时间戳、环形缓冲与分段有序数组常出现"整体有序但被旋转"或局部
//  非降的形态。线性扫描定位最小值与查找目标成本高；本文件用比较旋转
//  中点的标准二分在 O(log n) 内找到旋转点并完成查找，另以单遍滑动计算
//  最长非降/严格递增连续段，全部基于调用方比较运算符且零分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>单调、旋转有序序列的定位与查找工具。</summary>
    class MonotonicSearch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MonotonicSearch() = delete;

        /// <summary>判断序列是否非降有序。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>任一相邻逆序都不存在返回 true；空或单元素返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsNonDecreasing(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < data[i - 1]) { return false; }
            }
            return true;
        }

        /// <summary>在无重复旋转升序数组中查找最小元素下标（旋转点）。</summary>
        /// <typeparam name="T">支持小于比较且无重复的类型。</typeparam>
        /// <param name="data">旋转后的升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小元素下标；空数组返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType RotationPoint(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[high] < data[mid]) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>在无重复旋转升序数组中二分查找目标值。</summary>
        /// <typeparam name="T">支持小于与相等比较且无重复的类型。</typeparam>
        /// <param name="data">旋转后的升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>找到返回 true；空指针或未找到返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool ContainsRotated(const T* data, SizeType count,
                                                    const T& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low <= high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] == value) { return true; }
                const bool leftSorted = !(data[mid] < data[low]);
                if (leftSorted)
                {
                    if (!(value < data[low]) && value < data[mid]) { high = mid - 1; }
                    else { low = mid + 1; }
                }
                else
                {
                    if (data[mid] < value && !(data[high] < value)) { low = mid + 1; }
                    else { high = mid - 1; }
                }
                if (high == static_cast<SizeType>(-1)) { break; }
            }
            return false;
        }

        /// <summary>计算最长连续非降子段长度。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长连续非降段长度；空序列返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType LongestNonDecreasingRun(const T* data,
                                                                SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (!(data[i] < data[i - 1])) { ++current; }
                else { current = 1; }
                if (current > best) { best = current; }
            }
            return best;
        }

        /// <summary>计算最长连续严格递增子段长度。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长连续严格递增段长度；空序列返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType LongestStrictlyIncreasingRun(const T* data,
                                                                     SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i - 1] < data[i]) { ++current; }
                else { current = 1; }
                if (current > best) { best = current; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/NextGreaterOps.h ----
// ============================================================================
//  ASL/Algorithms/NextGreaterOps.h
//  单调栈模板：下一个更大/不小于元素与下一个更小元素下标
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>基于单调栈的相邻更大/更小元素定位。</summary>
    class NextGreaterOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextGreaterOps() = delete;

        /// <summary>对每个位置求右侧第一个严格更大的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组（长度至少 count）；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextGreater(const T* data, SizeType count,
                                SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left < right;
            });
        }

        /// <summary>对每个位置求右侧第一个大于等于的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextGreaterOrEqual(const T* data, SizeType count,
                                       SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left <= right;
            });
        }

        /// <summary>对每个位置求右侧第一个严格更小的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextSmaller(const T* data, SizeType count,
                                SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left > right;
            });
        }

        /// <summary>对每个位置求右侧第一个小于等于的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextSmallerOrEqual(const T* data, SizeType count,
                                       SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left >= right;
            });
        }

    private:
        /// <summary>通用单调栈计算：当栈顶与新元素满足 pop 条件时回填下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="shouldPop">判断栈顶是否被当前元素"解决"。</param>
        template <typename T, typename Predicate>
        static void Compute(const T* data, SizeType count, SizeType* output,
                            Predicate shouldPop)
        {
            if (output == nullptr || count == 0 || data == nullptr) { return; }
            std::vector<SizeType> stack;
            stack.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                while (!stack.empty() && shouldPop(data[stack.back()], data[index]))
                {
                    output[stack.back()] = index;
                    stack.pop_back();
                }
                output[index] = InvalidIndex;
                stack.push_back(index);
            }
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/NextPermutationOps.h ----
// ============================================================================
//  ASL/Algorithms/NextPermutationOps.h
//  字典序下一/上一排列：后缀降序点定位 + 尾部反转
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  组合枚举、测试用例生成与去重排列常按字典序逐个推进排列。每次构造
//  全部排列再排序会产生大量临时对象；本文件在原数组上实现标准下一个
//  排列算法：从右找到首个上升点，在右侧降序后缀中找到最小更大元素交换，
//  再反转后缀，时间 O(n)、额外空间 O(1)，并同时提供上一个排列与端点判定。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>数组字典序排列推进与端点判断工具。</summary>
    class NextPermutationOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextPermutationOps() = delete;

        /// <summary>把序列推进到字典序下一个排列。</summary>
        /// <typeparam name="T">可交换且支持小于比较的类型。</typeparam>
        /// <param name="data">当前排列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>存在下一个排列返回 true；已是最后一个排列时反转为首个并返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool NextPermutation(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return false; }
            SizeType pivot = count - 1;
            while (pivot > 0 && !(data[pivot - 1] < data[pivot])) { --pivot; }
            if (pivot == 0)
            {
                ReverseRange(data, 0, count - 1);
                return false;
            }
            SizeType successor = count - 1;
            while (!(data[pivot - 1] < data[successor])) { --successor; }
            SwapValues(data[pivot - 1], data[successor]);
            ReverseRange(data, pivot, count - 1);
            return true;
        }

        /// <summary>把序列回退到字典序上一个排列。</summary>
        /// <typeparam name="T">可交换且支持小于比较的类型。</typeparam>
        /// <param name="data">当前排列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>存在上一个排列返回 true；已是首个排列时反转为末尾并返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool PreviousPermutation(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return false; }
            SizeType pivot = count - 1;
            while (pivot > 0 && !(data[pivot] < data[pivot - 1])) { --pivot; }
            if (pivot == 0)
            {
                ReverseRange(data, 0, count - 1);
                return false;
            }
            SizeType successor = count - 1;
            while (!(data[successor] < data[pivot - 1])) { --successor; }
            SwapValues(data[pivot - 1], data[successor]);
            ReverseRange(data, pivot, count - 1);
            return true;
        }

        /// <summary>判断序列是否处于字典序最小排列（非降序，允许重复）。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非降序返回 true；空指针或空序列返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsFirst(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < data[i - 1]) { return false; }
            }
            return true;
        }

        /// <summary>判断序列是否处于字典序最大排列（非升序，允许重复）。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非升序返回 true；空指针或空序列返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsLast(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i - 1] < data[i]) { return false; }
            }
            return true;
        }

    private:
        template <typename T>
        static void SwapValues(T& left, T& right) noexcept
        {
            T temp = left;
            left = right;
            right = temp;
        }

        template <typename T>
        static void ReverseRange(T* data, SizeType begin, SizeType end) noexcept
        {
            if (begin >= end) { return; }
            while (begin < end)
            {
                SwapValues(data[begin], data[end]);
                ++begin;
                --end;
            }
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/PairSum.h ----
// ============================================================================
//  ASL/Algorithms/PairSum.h
//  有序数组双指针配对求和：判定、计数与小于阈值对数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  两数之和、预算组合与阈值计数若对每个元素二分查找，复杂度为 O(n log n)
//  或 O(n²)。在升序数组上使用左右指针，每步至少移动一端，O(n) 即可判定
//  是否存在目标和、统计相等对数量（正确处理重复值）以及统计和小于阈值的
//  对数，额外空间 O(1)。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>升序数组双指针配对求和工具。</summary>
    class PairSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PairSum() = delete;

        /// <summary>判断是否存在两个不同下标元素之和等于目标值。</summary>
        /// <typeparam name="T">支持加法与小于比较的类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <returns>存在返回 true；数组为空或不足两个元素返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool HasPairWithSum(const T* data, SizeType count,
                                                   const T& target)
        {
            if (data == nullptr || count < 2) { return false; }
            SizeType left = 0;
            SizeType right = count - 1;
            while (left < right)
            {
                const T sum = data[left] + data[right];
                if (sum < target) { ++left; }
                else if (target < sum) { --right; }
                else { return true; }
            }
            return false;
        }

        /// <summary>统计和等于目标值的不同下标对数。</summary>
        /// <typeparam name="T">支持加法、小于与相等比较的类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <returns>满足 i&lt;j 且 data[i]+data[j]==target 的对数。</returns>
        template <typename T>
        [[nodiscard]] static SizeType CountPairsWithSum(const T* data,
                                                          SizeType count,
                                                          const T& target)
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType left = 0;
            SizeType right = count - 1;
            SizeType pairs = 0;
            while (left < right)
            {
                const T sum = data[left] + data[right];
                if (sum < target)
                {
                    ++left;
                }
                else if (target < sum)
                {
                    --right;
                }
                else if (data[left] == data[right])
                {
                    const SizeType group = right - left + 1;
                    pairs += group * (group - 1) / 2;
                    break;
                }
                else
                {
                    const T leftValue = data[left];
                    const T rightValue = data[right];
                    SizeType leftCount = 1;
                    while (left + leftCount < right &&
                           data[left + leftCount] == leftValue)
                    {
                        ++leftCount;
                    }
                    SizeType rightCount = 1;
                    while (right >= rightCount + left &&
                           data[right - rightCount] == rightValue)
                    {
                        ++rightCount;
                    }
                    pairs += leftCount * rightCount;
                    left += leftCount;
                    right -= rightCount;
                }
            }
            return pairs;
        }

        /// <summary>统计和严格小于上界的下标对数。</summary>
        /// <typeparam name="T">支持加法与小于比较的类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="limit">严格上界。</param>
        /// <returns>满足 i&lt;j 且 data[i]+data[j]&lt;limit 的对数。</returns>
        template <typename T>
        [[nodiscard]] static SizeType CountPairsLessThan(const T* data,
                                                           SizeType count,
                                                           const T& limit)
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType left = 0;
            SizeType right = count - 1;
            SizeType pairs = 0;
            while (left < right)
            {
                if (data[left] + data[right] < limit)
                {
                    pairs += right - left;
                    ++left;
                }
                else
                {
                    --right;
                }
            }
            return pairs;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/Partition.h ----
// ============================================================================
//  ASL/Algorithms/Partition.h
//  原地划分与快速选择：荷兰国旗三路划分 + 中位主元 quickselect
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大量重复键的排序与 Top-K 若直接用普通二路划分会退化为 O(n^2)；
//  std::nth_element 风格的选择算法也需要线性期望时间。本文件提供三路
//  划分把小于/等于/大于主元分别聚到三段（返回两处边界），并在快速选择
//  中复用三路划分跳过全部等于主元的元素，重复键密集时依然快速收敛。
// ============================================================================

#include "../Core/Types.h"

#include <utility>

namespace ASL::Algorithms
{
    /// <summary>原地数组划分与第 k 小选择算法。</summary>
    class Partition final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Partition() = delete;

        /// <summary>荷兰国旗三路划分：小于主元、等于主元、大于主元。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值与拷贝。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">可写数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">主元值（按值传入，避免原地搬移影响比较）。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <param name="lessEnd">输出：小于主元区间的结束下标（等于区起点）。</param>
        /// <param name="greaterBegin">输出：大于主元区间的起始下标（等于区终点）。</param>
        /// <returns>等于主元的元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType ThreeWay(T* data, SizeType count, const T& pivot,
                                  TComparison comparison,
                                  SizeType& lessEnd, SizeType& greaterBegin)
        {
            SizeType less = 0;
            SizeType current = 0;
            SizeType greater = count;
            while (current < greater)
            {
                if (comparison(data[current], pivot))
                {
                    Swap(data[less++], data[current++]);
                }
                else if (comparison(pivot, data[current]))
                {
                    Swap(data[current], data[--greater]);
                }
                else
                {
                    ++current;
                }
            }
            lessEnd = less;
            greaterBegin = greater;
            return greater - less;
        }

        /// <summary>将数组重排，使下标 nth 处元素等于整体排序后的该位置元素。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值与拷贝。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">可写数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="nth">目标下标，须小于 count。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void NthElement(T* data, SizeType count, SizeType nth,
                                TComparison comparison)
        {
            if (data == nullptr || count < 2 || nth >= count) { return; }
            SizeType first = 0;
            SizeType last = count;
            while (last - first > 24)
            {
                const T pivot = MedianOfThree(data, first, last, comparison);
                SizeType lessEnd = 0;
                SizeType greaterBegin = 0;
                ThreeWay(data + first, last - first, pivot, comparison,
                         lessEnd, greaterBegin);
                const SizeType globalLess = first + lessEnd;
                const SizeType globalGreater = first + greaterBegin;
                if (nth < globalLess) { last = globalLess; }
                else if (nth >= globalGreater) { first = globalGreater; }
                else { return; }
            }
            for (SizeType i = first + 1; i < last; ++i)
            {
                T item = data[i];
                SizeType j = i;
                while (j > first && comparison(item, data[j - 1]))
                {
                    data[j] = data[j - 1];
                    --j;
                }
                data[j] = item;
            }
        }

    private:
        template <typename T>
        static void Swap(T& a, T& b)
        {
            T temp = std::move(a);
            a = std::move(b);
            b = std::move(temp);
        }

        template <typename T, typename TComparison>
        static T MedianOfThree(T* data, SizeType first, SizeType last,
                                TComparison comparison)
        {
            const SizeType middle = first + (last - first) / 2;
            if (comparison(data[middle], data[first]))
            {
                Swap(data[middle], data[first]);
            }
            if (comparison(data[last - 1], data[middle]))
            {
                Swap(data[last - 1], data[middle]);
                if (comparison(data[middle], data[first]))
                {
                    Swap(data[middle], data[first]);
                }
            }
            return data[middle];
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/PrefixFunction.h ----
// ============================================================================
//  ASL/Algorithms/PrefixFunction.h
//  KMP 前缀函数与全部模式匹配位置（线性时间，无回溯重扫）
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>KMP 前缀函数计算与线性模式匹配。</summary>
    class PrefixFunction final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixFunction() = delete;

        /// <summary>计算字节串的前缀函数（最长相等真前后缀长度）。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pi">输出数组，长度至少 length。</param>
        static void Compute(const char* data, SizeType length, SizeType* pi) noexcept
        {
            if (data == nullptr || pi == nullptr) { return; }
            if (length == 0) { return; }
            pi[0] = 0;
            for (SizeType index = 1; index < length; ++index)
            {
                SizeType matched = pi[index - 1];
                while (matched > 0 && data[index] != data[matched])
                {
                    matched = pi[matched - 1];
                }
                if (data[index] == data[matched]) { ++matched; }
                pi[index] = matched;
            }
        }

        /// <summary>查找模式在文本中的全部起始位置（允许重叠）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式；空模式不产生匹配。</param>
        /// <param name="positions">输出位置列表（先清空）。</param>
        /// <returns>匹配次数。</returns>
        static SizeType FindAll(StringView text, StringView pattern,
                                Collections::List<SizeType>& positions)
        {
            positions.Clear();
            positions.Reserve(pattern.Length());
            if (pattern.IsEmpty() || pattern.Length() > text.Length()) { return 0; }
            const SizeType patternLength = pattern.Length();
            const SizeType textLength = text.Length();
            Collections::List<SizeType> prefix;
            prefix.Resize(patternLength);
            Compute(pattern.Data(), patternLength, prefix.Data());
            SizeType matched = 0;
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                while (matched > 0 && ch != pattern[matched])
                {
                    matched = prefix[matched - 1];
                }
                if (ch == pattern[matched]) { ++matched; }
                if (matched == patternLength)
                {
                    positions.PushBack(index + 1 - patternLength);
                    matched = prefix[matched - 1];
                }
            }
            return positions.Count();
        }

        /// <summary>返回串的最长相等真前后缀长度。</summary>
        /// <param name="text">文本。</param>
        /// <returns>最长 border 长度；空串返回 0。</returns>
        [[nodiscard]] static SizeType LongestBorder(StringView text)
        {
            if (text.Length() < 2) { return 0; }
            Collections::List<SizeType> prefix;
            prefix.Resize(text.Length());
            Compute(text.Data(), text.Length(), prefix.Data());
            return prefix[text.Length() - 1];
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/PrefixSum.h ----
// ============================================================================
//  ASL/Algorithms/PrefixSum.h
//  前缀和快速路径：含/不含原位计算 + O(1) 区间求和
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  前缀和把多次区间求和从 O(长度) 降为一次减法，广泛用于统计、积分图像
//  与分桶查询。本文件提供包含式（out[i] 为前 i+1 项和）与排除式
//  （out[0]=0、out[i+1] 为前 i+1 项和）单遍线性计算、原位版本及区间和
//  查询，模板对 32/64 位有符号与无符号整数同样适用。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>连续数组前缀和计算工具。</summary>
    class PrefixSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixSum() = delete;

        /// <summary>计算包含式前缀和（out[i] = sum(in[0..i])）。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="input">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，至少容纳 count 个元素（可与 input 相同）。</param>
        template <typename T>
        static void Inclusive(const T* input, SizeType count, T* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0) { return; }
            T running = T(0);
            for (SizeType i = 0; i < count; ++i)
            {
                running += input[i];
                output[i] = running;
            }
        }

        /// <summary>计算排除式前缀和（out[0]=0，out[i+1] 为前 i+1 项和）。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="input">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，至少容纳 count+1 个元素（不可与 input 同址）。</param>
        template <typename T>
        static void Exclusive(const T* input, SizeType count, T* output) noexcept
        {
            if (output == nullptr) { return; }
            T running = T(0);
            output[0] = running;
            if (input == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i)
            {
                running += input[i];
                output[i + 1] = running;
            }
        }

        /// <summary>原地把数组变为包含式前缀和。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="data">待变换数组（就地修改）。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void InclusiveInPlace(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType i = 1; i < count; ++i)
            {
                data[i] += data[i - 1];
            }
        }

        /// <summary>用排除式前缀和查询半开区间 [begin, end) 的元素和。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="exclusivePrefix">长度为 count+1 的排除式前缀和数组。</param>
        /// <param name="begin">区间起点（含），须不大于 end。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <returns>区间元素之和；benign 顺序下等于 prefix[end] - prefix[begin]。</returns>
        template <typename T>
        [[nodiscard]] static T RangeSum(const T* exclusivePrefix,
                                         SizeType begin, SizeType end) noexcept
        {
            if (exclusivePrefix == nullptr || end <= begin) { return T(0); }
            return exclusivePrefix[end] - exclusivePrefix[begin];
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/RotateOps.h ----
// ============================================================================
//  ASL/Algorithms/RotateOps.h
//  数组原地旋转快速路径：三次反转算法，O(n) 时间 O(1) 额外空间
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  环形缓冲重排、图像行循环位移与牌堆切分需要把序列原地左/右循环移动。
//  逐元素搬移需要额外缓冲；本文件使用反转三段法：左旋 k 位等价于反转
//  前 k 个、反转剩余部分、整体反转，右旋对称处理，长度取模并处理空输入。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>数组原地旋转与反转工具。</summary>
    class RotateOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateOps() = delete;

        /// <summary>原地反转数组。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void Reverse(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            SizeType left = 0;
            SizeType right = count - 1;
            while (left < right)
            {
                T temp = data[left];
                data[left] = data[right];
                data[right] = temp;
                ++left;
                --right;
            }
        }

        /// <summary>原地把数组左循环移动 shift 个位置。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">左移位数，超出时按 count 取模。</param>
        template <typename T>
        static void RotateLeft(T* data, SizeType count, SizeType shift) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            shift %= count;
            if (shift == 0) { return; }
            Reverse(data, shift);
            Reverse(data + shift, count - shift);
            Reverse(data, count);
        }

        /// <summary>原地把数组右循环移动 shift 个位置。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">右移位数，超出时按 count 取模。</param>
        template <typename T>
        static void RotateRight(T* data, SizeType count, SizeType shift) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            shift %= count;
            if (shift == 0) { return; }
            RotateLeft(data, count, count - shift);
        }

        /// <summary>原地把数组循环移动若干位（正数右移，负数左移）。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="offset">有符号位移量。</param>
        template <typename T>
        static void Rotate(T* data, SizeType count, long long offset) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            const long long normalized =
                ((offset % static_cast<long long>(count)) +
                 static_cast<long long>(count)) % static_cast<long long>(count);
            if (normalized == 0) { return; }
            RotateRight(data, count, static_cast<SizeType>(normalized));
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/Sieve.h ----
// ============================================================================
//  ASL/Algorithms/Sieve.h
//  奇数位筛素数快速路径：只标记奇数倍 + 2 单独处理，减少一半内存与标记
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  素数表常用于哈希尺寸选择、数论算法与筛选基。偶数除 2 外都不是素数，
//  对全部整数建立布尔筛会浪费一半空间与遍历。本文件只为奇数建标记表，
//  从 p*p 起按 2p 步长标记，最后把 2 与未标记奇数收集到列表；另提供
//  小整数试除 IsPrime 供单点查询。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>素数筛与试除判定工具。</summary>
    class Sieve final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Sieve() = delete;

        /// <summary>筛出所有不超过 limit 的素数（升序）。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <param name="primes">输出列表（调用前清空）。</param>
        /// <returns>写入的素数个数。</returns>
        static SizeType PrimesUpTo(SizeType limit,
                                    Collections::List<SizeType>& primes)
        {
            primes.Clear();
            if (limit < 2) { return 0; }
            primes.PushBack(2);
            if (limit == 2) { return 1; }
            const SizeType oddCount = (limit - 1) / 2;
            Collections::List<UInt8> composite;
            composite.Resize(oddCount);
            for (SizeType i = 0; i < oddCount; ++i) { composite[i] = 0; }
            for (SizeType value = 3; value <= limit / value; value += 2)
            {
                if (composite[(value - 3) / 2] != 0) { continue; }
                const SizeType square = value * value;
                for (SizeType multiple = square; multiple <= limit; multiple += value * 2)
                {
                    composite[(multiple - 3) / 2] = 1;
                }
            }
            for (SizeType i = 0; i < oddCount; ++i)
            {
                if (composite[i] == 0)
                {
                    primes.PushBack(i * 2 + 3);
                }
            }
            return primes.Count();
        }

        /// <summary>用试除法判断单个整数是否为素数。</summary>
        /// <param name="value">待判定整数。</param>
        /// <returns>value 为不小于 2 的素数返回 true。</returns>
        [[nodiscard]] static bool IsPrime(SizeType value) noexcept
        {
            if (value < 2) { return false; }
            if (value == 2 || value == 3) { return true; }
            if ((value & 1u) == 0) { return false; }
            for (SizeType divisor = 3; divisor <= value / divisor; divisor += 2)
            {
                if (value % divisor == 0) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/SlidingWindow.h ----
// ============================================================================
//  ASL/Algorithms/SlidingWindow.h
//  定长滑动窗口统计：单调队列 O(n) 求极值 + 增量法求和
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  信号平滑、限流统计与指标聚合需要每个长度为 k 的窗口的最大/最小/总和。
//  朴素实现每个窗口重新扫描是 O(n*k)。本文件对极值用单调双端队列记录
//  候选下标（每个元素至多入队出队一次），对总和用"加入新元素、减去
//  离开元素"的增量更新，整体 O(n) 且输出长度固定为 n-k+1。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>定长滑动窗口最大/最小/总和计算。</summary>
    class SlidingWindow final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlidingWindow() = delete;

        /// <summary>计算每个窗口的最大值。</summary>
        /// <param name="data">输入数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口长度；0 或大于 count 时返回空列表。</param>
        /// <returns>长度 count-window+1 的最大值列表。</returns>
        [[nodiscard]] static Collections::List<Int64> Max(const Int64* data,
                                                           SizeType count,
                                                           SizeType window)
        {
            Collections::List<Int64> result;
            if (data == nullptr || window == 0 || window > count) { return result; }
            Collections::List<SizeType> deque;
            deque.Reserve(count);
            SizeType head = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (deque.Count() > head && data[deque.Back()] <= data[i])
                {
                    deque.RemoveAt(static_cast<Int32>(deque.Count() - 1));
                }
                deque.PushBack(i);
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window)
                {
                    result.PushBack(data[deque[head]]);
                }
            }
            return result;
        }

        /// <summary>计算每个窗口的最小值。</summary>
        /// <param name="data">输入数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口长度；0 或大于 count 时返回空列表。</param>
        /// <returns>长度 count-window+1 的最小值列表。</returns>
        [[nodiscard]] static Collections::List<Int64> Min(const Int64* data,
                                                           SizeType count,
                                                           SizeType window)
        {
            Collections::List<Int64> result;
            if (data == nullptr || window == 0 || window > count) { return result; }
            Collections::List<SizeType> deque;
            deque.Reserve(count);
            SizeType head = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (deque.Count() > head && data[deque.Back()] >= data[i])
                {
                    deque.RemoveAt(static_cast<Int32>(deque.Count() - 1));
                }
                deque.PushBack(i);
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window)
                {
                    result.PushBack(data[deque[head]]);
                }
            }
            return result;
        }

        /// <summary>计算每个窗口的元素总和。</summary>
        /// <param name="data">输入数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口长度；0 或大于 count 时返回空列表。</param>
        /// <returns>长度 count-window+1 的窗口和列表。</returns>
        [[nodiscard]] static Collections::List<Int64> Sum(const Int64* data,
                                                           SizeType count,
                                                           SizeType window)
        {
            Collections::List<Int64> result;
            if (data == nullptr || window == 0 || window > count) { return result; }
            result.Reserve(count - window + 1);
            Int64 running = 0;
            for (SizeType i = 0; i < window; ++i) { running += data[i]; }
            result.PushBack(running);
            for (SizeType i = window; i < count; ++i)
            {
                running += data[i];
                running -= data[i - window];
                result.PushBack(running);
            }
            return result;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/SortedSetOps.h ----
// ============================================================================
//  ASL/Algorithms/SortedSetOps.h
//  有序数组集合运算：原地去重 + 归并 / 并 / 交 / 差（单遍线性）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排列表合并、时间线对齐与去重索引常需要在小规模有序数组上做并交差。
//  借助哈希集合会失去顺序并额外分配；本文件所有操作只做单遍双指针推进，
//  零额外分配（输出写入调用方缓冲），去重采用原地覆盖，适合缓存友好的
//  批量后处理。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>有序数组去重与集合运算。</summary>
    class SortedSetOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedSetOps() = delete;

        /// <summary>原地去除已排序数组中的相邻重复元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">已按比较器排序的可写数组。</param>
        /// <param name="count">原始元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>去重后的元素个数（前缀有效）。</returns>
        template <typename T, typename TComparison>
        static SizeType UniqueInPlace(T* data, SizeType count,
                                       TComparison comparison)
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType write = 1;
            for (SizeType read = 1; read < count; ++read)
            {
                if (comparison(data[write - 1], data[read]) ||
                    comparison(data[read], data[write - 1]))
                {
                    if (write != read) { data[write] = data[read]; }
                    ++write;
                }
            }
            return write;
        }

        /// <summary>归并两个有序数组（保留重复）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 leftCount+rightCount。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>输出元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Merge(const T* left, SizeType leftCount,
                               const T* right, SizeType rightCount,
                               T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount && j < rightCount)
            {
                if (comparison(right[j], left[i])) { output[out++] = right[j++]; }
                else { output[out++] = left[i++]; }
            }
            while (i < leftCount) { output[out++] = left[i++]; }
            while (j < rightCount) { output[out++] = right[j++]; }
            return out;
        }

        /// <summary>求两个有序数组的并集（去重）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 leftCount+rightCount。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>并集元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Union(const T* left, SizeType leftCount,
                               const T* right, SizeType rightCount,
                               T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount || j < rightCount)
            {
                T value;
                if (j >= rightCount) { value = left[i++]; }
                else if (i >= leftCount) { value = right[j++]; }
                else if (comparison(right[j], left[i])) { value = right[j++]; }
                else if (comparison(left[i], right[j])) { value = left[i++]; }
                else
                {
                    value = left[i];
                    ++i;
                    ++j;
                }
                if (out == 0 || comparison(output[out - 1], value) ||
                    comparison(value, output[out - 1]))
                {
                    output[out++] = value;
                }
            }
            return out;
        }

        /// <summary>求两个有序数组的交集（每个值只出现一次）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 min(leftCount, rightCount)。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>交集元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Intersect(const T* left, SizeType leftCount,
                                   const T* right, SizeType rightCount,
                                   T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount && j < rightCount)
            {
                if (comparison(left[i], right[j])) { ++i; }
                else if (comparison(right[j], left[i])) { ++j; }
                else
                {
                    if (out == 0 || comparison(output[out - 1], left[i]) ||
                        comparison(left[i], output[out - 1]))
                    {
                        output[out++] = left[i];
                    }
                    ++i;
                    ++j;
                }
            }
            return out;
        }

        /// <summary>求差集 left \ right（保留 left 中不属于 right 的元素，去重）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 leftCount。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>差集元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Difference(const T* left, SizeType leftCount,
                                    const T* right, SizeType rightCount,
                                    T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount)
            {
                while (j < rightCount && comparison(right[j], left[i])) { ++j; }
                if (j < rightCount && !comparison(left[i], right[j]) &&
                    !comparison(right[j], left[i]))
                {
                    ++i;
                    continue;
                }
                if (out == 0 || comparison(output[out - 1], left[i]) ||
                    comparison(left[i], output[out - 1]))
                {
                    output[out++] = left[i];
                }
                ++i;
            }
            return out;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/Subsequence.h ----
// ============================================================================
//  ASL/Algorithms/Subsequence.h
//  子序列判定、计数与最长严格递增长度：一维 DP 与耐心排序
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  路径匹配、模糊筛选与序列分析常需判断模式是否为文本子序列、统计
//  匹配路径条数或求最长递增段。二维 DP 需要 O(mn) 空间；本文件把子序列
//  计数压缩成一维数组，递增长度用耐心排序 O(n log n)，均对调用方缓冲操作。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>子序列判定、计数与最长递增长度工具。</summary>
    class Subsequence final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Subsequence() = delete;

        /// <summary>判断 pattern 是否为 text 的字节子序列。</summary>
        /// <param name="pattern">模式视图。</param>
        /// <param name="text">文本视图。</param>
        /// <returns>空模式恒返回 true。</returns>
        [[nodiscard]] static bool IsSubsequence(StringView pattern,
                                                  StringView text) noexcept
        {
            SizeType p = 0;
            for (SizeType i = 0; i < text.Length() && p < pattern.Length(); ++i)
            {
                if (text[i] == pattern[p]) { ++p; }
            }
            return p == pattern.Length();
        }

        /// <summary>统计 pattern 在 text 中的不同子序列索引方案数（饱和到 UInt64 上限）。</summary>
        /// <param name="pattern">模式视图。</param>
        /// <param name="text">文本视图。</param>
        /// <param name="dp">长度至少 pattern.Length()+1 的 UInt64 数组。</param>
        /// <returns>方案数；空模式返回 1，空指针返回 0。</returns>
        [[nodiscard]] static UInt64 CountSubsequence(StringView pattern,
                                                       StringView text,
                                                       UInt64* dp) noexcept
        {
            if (pattern.IsEmpty()) { return 1ull; }
            if (dp == nullptr) { return 0; }
            for (SizeType j = 0; j <= pattern.Length(); ++j) { dp[j] = 0; }
            dp[0] = 1ull;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                for (SizeType j = pattern.Length(); j > 0; --j)
                {
                    if (pattern[j - 1] != ch) { continue; }
                    const UInt64 sum = dp[j] + dp[j - 1];
                    dp[j] = sum < dp[j] ? 0xFFFFFFFFFFFFFFFFull : sum;
                }
            }
            return dp[pattern.Length()];
        }

        /// <summary>查找从 from 起最早完成模式匹配的结束下标。</summary>
        /// <param name="pattern">模式视图。</param>
        /// <param name="text">文本视图。</param>
        /// <param name="from">起始文本下标，超过长度按末尾处理。</param>
        /// <param name="end">成功时写入匹配结束下标。</param>
        /// <returns>找到返回 true；空模式在 from 处立即匹配成功。</returns>
        [[nodiscard]] static bool NextSubsequenceIndex(StringView pattern,
                                                         StringView text,
                                                         SizeType from,
                                                         SizeType& end) noexcept
        {
            if (from > text.Length()) { from = text.Length(); }
            if (pattern.IsEmpty()) { end = from; return true; }
            SizeType p = 0;
            for (SizeType i = from; i < text.Length(); ++i)
            {
                if (text[i] == pattern[p])
                {
                    ++p;
                    if (p == pattern.Length())
                    {
                        end = i;
                        return true;
                    }
                }
            }
            return false;
        }

        /// <summary>计算最长严格递增子序列长度（耐心排序）。</summary>
        /// <param name="data">Int32 数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="tails">长度至少 count 的工作数组。</param>
        /// <returns>LIS 长度；空数组返回 0。</returns>
        [[nodiscard]] static SizeType LongestIncreasingLength(const Int32* data,
                                                                SizeType count,
                                                                Int32* tails) noexcept
        {
            if (data == nullptr || tails == nullptr || count == 0) { return 0; }
            SizeType length = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType low = 0;
                SizeType high = length;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (tails[mid] < data[i]) { low = mid + 1; }
                    else { high = mid; }
                }
                tails[low] = data[i];
                if (low == length) { ++length; }
            }
            return length;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/TopK.h ----
// ============================================================================
//  ASL/Algorithms/TopK.h
//  Top-K 选择快速路径：容量 k 的堆筛选 + 输出有序前 k 项
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  榜单统计、延迟百分位与异常值提取常只需要最大的 k 个（或最小的 k 个）
//  元素而不必全量排序。本文件维护大小为 k 的堆：遍历输入一次，只有优于
//  当前堆顶的元素才替换，时间 O(n log k)、额外空间 O(k)，最后把堆内元素
//  按序写出到调用方缓冲。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/Collections.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>从数组中选择最大的 or 最小的 k 个元素。</summary>
    class TopK final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TopK() = delete;

        /// <summary>选出最大的 k 个元素并按降序写入输出。</summary>
        /// <typeparam name="T">元素类型，须可拷贝赋值。</typeparam>
        /// <typeparam name="TComparison">升序比较器（a 小于 b 返回 true）。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">需要选出的个数；0 返回 0，大于 count 按 count 处理。</param>
        /// <param name="output">输出缓冲，容量至少 min(k, count)。</param>
        /// <param name="comparison">升序比较器。</param>
        /// <returns>实际写出元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Largest(const T* data, SizeType count, SizeType k,
                                 T* output, TComparison comparison)
        {
            if (data == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            if (k > count) { k = count; }
            auto reversed = [&](const T& a, const T& b) { return comparison(b, a); };
            Collections::List<T> heap;
            heap.Resize(k);
            T* buffer = &heap[0];
            SizeType heapSize = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                T value = data[i];
                if (heapSize < k)
                {
                    (void)Collections::BinaryHeap::Push(buffer, heapSize, k,
                                                            std::move(value), reversed);
                }
                else if (comparison(buffer[0], value))
                {
                    T ignored;
                    (void)Collections::BinaryHeap::Pop(buffer, heapSize, ignored, reversed);
                    (void)Collections::BinaryHeap::Push(buffer, heapSize, k,
                                                            std::move(value), reversed);
                }
            }
            for (SizeType i = heapSize; i > 0; --i)
            {
                T out;
                (void)Collections::BinaryHeap::Pop(buffer, heapSize, out, reversed);
                output[i - 1] = out;
            }
            return k;
        }

        /// <summary>选出最小的 k 个元素并按升序写入输出。</summary>
        /// <typeparam name="T">元素类型，须可拷贝赋值。</typeparam>
        /// <typeparam name="TComparison">升序比较器（a 小于 b 返回 true）。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">需要选出的个数；0 返回 0，大于 count 按 count 处理。</param>
        /// <param name="output">输出缓冲，容量至少 min(k, count)。</param>
        /// <param name="comparison">升序比较器。</param>
        /// <returns>实际写出元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Smallest(const T* data, SizeType count, SizeType k,
                                  T* output, TComparison comparison)
        {
            if (data == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            if (k > count) { k = count; }
            Collections::List<T> heap;
            heap.Resize(k);
            T* buffer = &heap[0];
            SizeType heapSize = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                T value = data[i];
                if (heapSize < k)
                {
                    (void)Collections::BinaryHeap::Push(buffer, heapSize, k,
                                                            std::move(value), comparison);
                }
                else if (comparison(value, buffer[0]))
                {
                    T ignored;
                    (void)Collections::BinaryHeap::Pop(buffer, heapSize, ignored, comparison);
                    (void)Collections::BinaryHeap::Push(buffer, heapSize, k,
                                                            std::move(value), comparison);
                }
            }
            const SizeType written = heapSize;
            for (SizeType i = written; i > 0; --i)
            {
                T out;
                (void)Collections::BinaryHeap::Pop(buffer, heapSize, out, comparison);
                output[i - 1] = out;
            }
            return written;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/TransposeOps.h ----
// ============================================================================
//  ASL/Algorithms/TransposeOps.h
//  矩阵转置、90 度旋转与翻转：行主序索引映射 + 单次拷贝
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  图像像素块、棋盘与网格状态经常需要转置或旋转 90 度。逐行逐列随机
//  访问或在循环里交换坐标容易写错边界；本文件把目标位置由源坐标直接
//  计算，顺时针旋转满足 dst[c*n + (n-1-r)] = src[r*n + c]，并提供水平、
//  垂直翻转与转置，全部接受调用方缓冲区且不分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>行主序矩阵转置、旋转与翻转工具。</summary>
    class TransposeOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TransposeOps() = delete;

        /// <summary>把 rows×cols 行主序矩阵转置为 cols×rows。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源矩阵。</param>
        /// <param name="destination">目标矩阵，不得与源重叠。</param>
        /// <param name="rows">源行数。</param>
        /// <param name="cols">源列数。</param>
        /// <returns>完成返回 true；空指针返回 false，空矩阵直接返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Transpose(const T* source, T* destination,
                                              SizeType rows, SizeType cols)
        {
            if (rows == 0 || cols == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[c * rows + r] = source[r * cols + c];
                }
            }
            return true;
        }

        /// <summary>顺时针旋转 size×size 方阵 90 度。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源方阵。</param>
        /// <param name="destination">目标方阵，不得与源重叠。</param>
        /// <param name="size">方阵边长。</param>
        /// <returns>完成返回 true；空指针返回 false，空矩阵返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Rotate90Clockwise(const T* source,
                                                      T* destination,
                                                      SizeType size)
        {
            if (size == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = 0; c < size; ++c)
                {
                    destination[c * size + (size - 1 - r)] = source[r * size + c];
                }
            }
            return true;
        }

        /// <summary>逆时针旋转 size×size 方阵 90 度。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源方阵。</param>
        /// <param name="destination">目标方阵，不得与源重叠。</param>
        /// <param name="size">方阵边长。</param>
        /// <returns>完成返回 true；空指针返回 false，空矩阵返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Rotate90CounterClockwise(const T* source,
                                                             T* destination,
                                                             SizeType size)
        {
            if (size == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = 0; c < size; ++c)
                {
                    destination[(size - 1 - c) * size + r] = source[r * size + c];
                }
            }
            return true;
        }

        /// <summary>水平翻转 rows×cols 矩阵（每行左右镜像）。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源矩阵。</param>
        /// <param name="destination">目标矩阵，不得与源重叠。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>完成返回 true；空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool FlipHorizontal(const T* source, T* destination,
                                                   SizeType rows, SizeType cols)
        {
            if (rows == 0 || cols == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[r * cols + (cols - 1 - c)] = source[r * cols + c];
                }
            }
            return true;
        }

        /// <summary>垂直翻转 rows×cols 矩阵（行顺序上下颠倒）。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源矩阵。</param>
        /// <param name="destination">目标矩阵，不得与源重叠。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>完成返回 true；空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool FlipVertical(const T* source, T* destination,
                                                 SizeType rows, SizeType cols)
        {
            if (rows == 0 || cols == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[(rows - 1 - r) * cols + c] = source[r * cols + c];
                }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/ZFunction.h ----
// ============================================================================
//  ASL/Algorithms/ZFunction.h
//  Z 函数（每个后缀与全串的最长公共前缀）及线性模式搜索
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <vector>
#include "SequencePerfKernels.h"

namespace ASL::Algorithms
{
    /// <summary>Z 函数计算与基于 Z 盒的线性模式搜索。</summary>
    class ZFunction final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZFunction() = delete;

        /// <summary>计算字节串的 Z 数组。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="z">输出数组，长度至少 length；z[0] 为 length。</param>
        static void ZArray(const char* data, SizeType length, SizeType* z) noexcept
        {
            if (data == nullptr || z == nullptr || length == 0) { return; }
            z[0] = length;
            SizeType left = 0;
            SizeType right = 0;
            for (SizeType index = 1; index < length; ++index)
            {
                SizeType value = 0;
                if (index < right)
                {
                    const SizeType cached = z[index - left];
                    const SizeType remaining = right - index;
                    value = cached < remaining ? cached : remaining;
                }
                while (index + value < length && data[value] == data[index + value])
                {
                    ++value;
                }
                z[index] = value;
                if (index + value > right)
                {
                    left = index;
                    right = index + value;
                }
            }
        }

        /// <summary>线性时间查找模式在文本中的全部起始位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式；空模式不产生匹配。</param>
        /// <param name="positions">输出位置列表（先清空）。</param>
        /// <returns>匹配次数。</returns>
        static SizeType Search(StringView text, StringView pattern,
                               Collections::List<SizeType>& positions)
        {
            positions.Clear();
            positions.Reserve(pattern.Length());
            const SizeType patternLength = pattern.Length();
            const SizeType textLength = text.Length();
            if (patternLength == 0 || patternLength > textLength) { return 0; }
            bool used[256] = {};
            for (SizeType index = 0; index < patternLength; ++index)
            {
                used[static_cast<unsigned char>(pattern[index])] = true;
            }
            for (SizeType index = 0; index < textLength; ++index)
            {
                used[static_cast<unsigned char>(text[index])] = true;
            }
            char separator = 0;
            bool foundSeparator = false;
            for (int value = 0; value < 256; ++value)
            {
                if (!used[value])
                {
                    separator = static_cast<char>(value);
                    foundSeparator = true;
                    break;
                }
            }
            if (!foundSeparator)
            {
                // 256 字节全出现：退化到直接比较，保证正确性
                for (SizeType start = 0; start + patternLength <= textLength; ++start)
                {
                    bool equal = true;
                    for (SizeType offset = 0; offset < patternLength; ++offset)
                    {
                        if (text[start + offset] != pattern[offset])
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal) { positions.PushBack(start); }
                }
                return positions.Count();
            }
            const SizeType combinedLength = patternLength + 1 + textLength;
            std::vector<char> combined(combinedLength);
            for (SizeType index = 0; index < patternLength; ++index)
            {
                combined[index] = pattern[index];
            }
            combined[patternLength] = separator;
            for (SizeType index = 0; index < textLength; ++index)
            {
                combined[patternLength + 1 + index] = text[index];
            }
            std::vector<SizeType> z(combinedLength, 0);
            ZArray(combined.data(), combinedLength, z.data());
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (z[patternLength + 1 + index] >= patternLength)
                {
                    positions.PushBack(index);
                }
            }
            return positions.Count();
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/AbsArrayFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>批量求绝对值。</summary>
    /// <remarks>
    /// 先转 64 位再取负，因此 Int32 的最小值不会在取负时溢出；
    /// 幅度超过 Int32 最大值时钳到最大值（与饱和取负一致），不会回绕成负数。
    /// 就地版本省掉一次目标写入，对已是正数的元素不做任何操作。
    /// </remarks>
    class AbsArray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbsArray() = delete;
        /// <summary>把源数组的绝对值写入目标数组。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Abs(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = source[index];
                const Int64 magnitude = value < 0 ? -value : value;
                destination[index] = static_cast<Int32>(magnitude > 2147483647LL ? 2147483647LL
                                                                                : magnitude);
            }
            return count;
        }
        /// <summary>就地求绝对值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType AbsInPlace(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0)
                {
                    const Int64 value = values[index];
                    const Int64 magnitude = -value;
                    values[index] = static_cast<Int32>(magnitude > 2147483647LL ? 2147483647LL
                                                                               : magnitude);
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>求绝对值最大的元素。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对值。</returns>
        [[nodiscard]] static UInt64 MaxAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                const UInt64 magnitude = static_cast<UInt64>(value < 0 ? -value : value);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/AbsDiffBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>成对求两个数组的绝对差，并提供求和与最大值。</summary>
    /// <remarks>
    /// 差值在 64 位里计算，两个方向相反的极值相减也不会溢出；
    /// 写回目标时超过 Int32 最大值的部分饱和到最大值，只保留无量纲的幅度。
    /// 求和与最大值用无符号 64 位累加，长数组合计不会绕回。
    /// </remarks>
    class AbsDiffBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbsDiffBlocks() = delete;
        /// <summary>把两个数组的绝对差写入目标数组。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* left, const Int32* right,
                              SizeType count) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 difference = static_cast<Int64>(left[index]) -
                                         static_cast<Int64>(right[index]);
                const Int64 magnitude = difference < 0 ? -difference : difference;
                destination[index] = static_cast<Int32>(
                    magnitude > 2147483647LL ? 2147483647LL : magnitude);
            }
            return count;
        }
        /// <summary>求所有绝对差的合计。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>合计值；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 Sum(const Int32* left, const Int32* right,
                                        SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 difference = static_cast<Int64>(left[index]) -
                                         static_cast<Int64>(right[index]);
                total += static_cast<UInt64>(difference < 0 ? -difference : difference);
            }
            return total;
        }
        /// <summary>求最大绝对差。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对差；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 Max(const Int32* left, const Int32* right,
                                        SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 difference = static_cast<Int64>(left[index]) -
                                         static_cast<Int64>(right[index]);
                const UInt64 magnitude = static_cast<UInt64>(difference < 0 ? -difference
                                                                            : difference);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/AddBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>逐元素加减与饱和加法。</summary>
    /// <remarks>
    /// 普通加减让编译器直接映射成 SIMD 指令；饱和版本额外做上下界收敛，
    /// 用于混音、像素叠加这类"越界即钳位"的场景，避免溢出回绕产生的爆音/花屏。
    /// </remarks>
    class AddBlocksOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AddBlocksOps() = delete;
        /// <summary>逐元素相加：destination += source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AddBlocks(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += source[index];
            }
            return count;
        }
        /// <summary>逐元素相减：destination -= source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType SubBlocks(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] -= source[index];
            }
            return count;
        }
        /// <summary>饱和相加：结果钳位到 [low, high]。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AddSaturating(Int32* destination, const Int32* source, SizeType count,
                                      Int32 low, Int32 high) noexcept
        {
            if (destination == nullptr || source == nullptr || low > high) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 sum = static_cast<Int64>(destination[index]) + source[index];
                destination[index] = sum < low ? low : (sum > high ? high : static_cast<Int32>(sum));
            }
            return count;
        }
        /// <summary>字节饱和相加（上限 255）。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType AddBytesSaturating(Byte* destination, const Byte* source,
                                           SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 sum = static_cast<UInt32>(destination[index]) + source[index];
                destination[index] = static_cast<Byte>(sum > 255u ? 255u : sum);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/Adler32CombineFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>Adler-32 的增量更新与分段合并。</summary>
    /// <remarks>
    /// 初始值为 1（低 16 位）而不是 0，因此 merge 时必须先减掉那个 1；
    /// 合并公式 s2' = s2a + s2b + len2 * (s1a - 1) 只在两段校验和都来自
    /// 同一套模 65521 表示时成立，跨实现拼接前请先把两值都归一化。
    /// </remarks>
    class Adler32Combine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Adler32Combine() = delete;
        /// <summary>把两段连续数据的 Adler-32 合并。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>两段拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            constexpr UInt64 base = 65521u;
            const UInt64 sum1First = first & 0xFFFFu;
            const UInt64 sum2First = (first >> 16) & 0xFFFFu;
            const UInt64 sum1Second = second & 0xFFFFu;
            const UInt64 sum2Second = (second >> 16) & 0xFFFFu;
            const UInt64 length = secondLength % base;
            const UInt64 sum1 = (sum1First + sum1Second + base - 1) % base;
            const UInt64 sum2 = (sum2First + sum2Second +
                                 length * ((sum1First + base - 1) % base)) % base;
            return static_cast<UInt32>((sum2 << 16) | sum1);
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="checksum">上一段的校验和，首次调用传 1。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 checksum, const Byte* data,
                                           SizeType count) noexcept
        {
            if (data == nullptr) { return checksum; }
            constexpr UInt32 base = 65521u;
            UInt32 sum1 = (checksum & 0xFFFFu) % base;
            UInt32 sum2 = ((checksum >> 16) & 0xFFFFu) % base;
            for (SizeType index = 0; index < count; ++index)
            {
                sum1 += data[index];
                sum1 %= base;
                sum2 += sum1;
                sum2 %= base;
            }
            return (sum2 << 16) | sum1;
        }
        /// <summary>把两个累加和打包成规范的 Adler-32 值。</summary>
        /// <param name="sum1">字节累加和。</param>
        /// <param name="sum2">字节累加和的累加和。</param>
        /// <returns>高 16 位为 sum2、低 16 位为 sum1 的校验和。</returns>
        [[nodiscard]] static UInt32 Finalize(UInt32 sum1, UInt32 sum2) noexcept
        {
            return ((sum2 % 65521u) << 16) | (sum1 % 65521u);
        }
    };
}

// ---- 合并自 Algorithms/AlignDownFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把长度或地址向下对齐到指定边界。</summary>
    /// <remarks>
    /// 向下对齐不会越过原值，因此可以安全地用它求"所在块的起点"；
    /// 非 2 的幂边界退回取模，结果与快路径一致。
    /// 与 AlignUp 配合可以判断跨块访问：两者结果不同即说明该值
    /// 恰好压在两块之间，需要额外处理边界元素。
    /// </remarks>
    class AlignDown final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlignDown() = delete;
        /// <summary>把字节数向下对齐到任意边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">对齐边界，为 0 时原值返回。</param>
        /// <returns>不大于 value 且是 alignment 整数倍的最大值。</returns>
        [[nodiscard]] static SizeType Bytes(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return PowerOfTwo(value, alignment); }
            return value - (value % alignment);
        }
        /// <summary>把字节数向下对齐到 2 的幂边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">2 的幂对齐边界，为 0 时原值返回。</param>
        /// <returns>不大于 value 且是 alignment 整数倍的最大值。</returns>
        [[nodiscard]] static SizeType PowerOfTwo(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            return value & ~(alignment - 1);
        }
        /// <summary>求元素在其对齐块内的偏移。</summary>
        /// <param name="index">元素下标。</param>
        /// <param name="alignment">对齐边界，为 0 时返回 0。</param>
        /// <returns>块内偏移，取值小于 alignment。</returns>
        [[nodiscard]] static SizeType AlignedOffset(SizeType index, SizeType alignment) noexcept
        {
            if (alignment == 0) { return 0; }
            return index % alignment;
        }
    };
}

// ---- 合并自 Algorithms/AlignUpFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把长度或地址向上对齐到指定边界。</summary>
    /// <remarks>
    /// 2 的幂走"加掩码取反"的快路径，非 2 的幂退回除法，两条路径结果一致；
    /// 对齐值为 0 视为不做对齐，原值返回，避免除零。
    /// 返回值恒不小于输入，因此可以直接当作容量上界使用，例如
    /// 把 count 个元素按 16 字节对齐后申请缓冲，保证后续向量化读写不越界。
    /// </remarks>
    class AlignUp final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlignUp() = delete;
        /// <summary>把字节数向上对齐到任意边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">对齐边界，为 0 时原值返回。</param>
        /// <returns>不小于 value 且是 alignment 整数倍的最小值。</returns>
        [[nodiscard]] static SizeType Bytes(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return PowerOfTwo(value, alignment); }
            const SizeType remainder = value % alignment;
            return remainder == 0 ? value : value + (alignment - remainder);
        }
        /// <summary>把字节数向上对齐到 2 的幂边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">2 的幂对齐边界，为 0 时原值返回。</param>
        /// <returns>不小于 value 且是 alignment 整数倍的最小值。</returns>
        [[nodiscard]] static SizeType PowerOfTwo(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            return (value + alignment - 1) & ~(alignment - 1);
        }
        /// <summary>判断字节数是否已经对齐。</summary>
        /// <param name="value">待判断的字节数。</param>
        /// <param name="alignment">对齐边界，为 0 时返回 false。</param>
        /// <returns>已对齐返回 true。</returns>
        [[nodiscard]] static bool IsAligned(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return false; }
            return (value % alignment) == 0;
        }
    };
}

// ---- 合并自 Algorithms/AlphaBlendFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>RGBA 像素的 source-over 混合。</summary>
    /// <remarks>
    /// 恒定 alpha 版本先把系数摊到 0..255，再用 (src * a + dst * (255 - a) + 127) / 255
    /// 做一次四舍五入；结果 alpha 一律置 255，因为混合后画面已不透明。
    /// 逐像素 alpha 版本直接读源像素的 alpha 通道，适合叠加已预乘或直通的图层。
    /// </remarks>
    class AlphaBlend final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlphaBlend() = delete;
        /// <summary>用恒定 alpha 混合单个像素。</summary>
        /// <param name="destination">目标像素，4 字节，会被改写。</param>
        /// <param name="source">源像素，4 字节。</param>
        /// <param name="alpha">混合系数，0 表示全取目标，255 表示全取源。</param>
        static void Blend8888(Byte* destination, const Byte* source, Byte alpha) noexcept
        {
            if (destination == nullptr || source == nullptr) { return; }
            const UInt32 weight = alpha;
            for (SizeType channel = 0; channel < 3; ++channel)
            {
                const UInt32 blended = static_cast<UInt32>(source[channel]) * weight +
                                       static_cast<UInt32>(destination[channel]) *
                                           (255u - weight);
                destination[channel] = static_cast<Byte>((blended + 127u) / 255u);
            }
            destination[3] = 255;
        }
        /// <summary>用恒定 alpha 混合一串像素。</summary>
        /// <param name="destination">目标像素数组，会被改写。</param>
        /// <param name="source">源像素数组。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <param name="alpha">混合系数，0..255。</param>
        /// <returns>混合的像素个数；指针为空时返回 0。</returns>
        static SizeType BlendArray(Byte* destination, const Byte* source, SizeType pixelCount,
                                   Byte alpha) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                Blend8888(destination + index * 4, source + index * 4, alpha);
            }
            return pixelCount;
        }
        /// <summary>按每像素 alpha 混合。</summary>
        /// <param name="destination">目标像素数组，会被改写。</param>
        /// <param name="source">源像素数组，alpha 通道参与计算。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>混合的像素个数；指针为空时返回 0。</returns>
        static SizeType BlendOver(Byte* destination, const Byte* source,
                                  SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                Blend8888(destination + index * 4, source + index * 4, source[index * 4 + 3]);
            }
            return pixelCount;
        }
    };
}

// ---- 合并自 Algorithms/ArgMinMaxFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>一次遍历同时求最小 / 最大值及其下标。</summary>
    /// <remarks>
    /// 最值与下标在同一次扫描里推进，调用方不必为求最小和求最大各跑一遍；
    /// 相等时保留最先出现的下标，因此结果与"从前往后逐个比较"的语义一致。
    /// 空数组或空指针返回 false，输出结构保持调用前的内容不被改写。
    /// </remarks>
    class ArgMinMax final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ArgMinMax() = delete;
        /// <summary>最小值、最大值及其下标。</summary>
        struct Result
        {
            /// <summary>最小值首次出现的下标。</summary>
            SizeType MinIndex = 0;
            /// <summary>最大值首次出现的下标。</summary>
            SizeType MaxIndex = 0;
            /// <summary>最小值。</summary>
            Int32 MinValue = 0;
            /// <summary>最大值。</summary>
            Int32 MaxValue = 0;
        };
        /// <summary>同时求最小值与最大值及其下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="result">输出结构，成功时被完全填充。</param>
        /// <returns>至少有一个元素时返回 true。</returns>
        static bool Scan(const Int32* values, SizeType count, Result& result) noexcept
        {
            if (values == nullptr || count == 0) { return false; }
            result.MinIndex = 0;
            result.MaxIndex = 0;
            result.MinValue = values[0];
            result.MaxValue = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                const Int32 value = values[index];
                if (value < result.MinValue)
                {
                    result.MinValue = value;
                    result.MinIndex = index;
                }
                else if (value > result.MaxValue)
                {
                    result.MaxValue = value;
                    result.MaxIndex = index;
                }
            }
            return true;
        }
        /// <summary>求最小值首次出现的下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组或空指针返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MinIndex(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>求最大值首次出现的下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组或空指针返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MaxIndex(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[best]) { best = index; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/BcdDecodeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把压缩 BCD 字节还原成 0..99 的十进制数。</summary>
    /// <remarks>
    /// 任一 nibble 大于 9 时该字节不是合法 BCD，解码统一返回 0 并由 IsValid 报告，
    /// 这样解码路径不必为坏数据引入额外的错误码。
    /// </remarks>
    class BcdDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BcdDecode() = delete;
        /// <summary>把一个 BCD 字节解码成十进制数。</summary>
        /// <param name="packed">压缩 BCD 字节。</param>
        /// <returns>0..99；非法 BCD 返回 0。</returns>
        [[nodiscard]] static ASL::Byte Byte(ASL::Byte packed) noexcept
        {
            const ASL::Byte high = static_cast<ASL::Byte>((packed >> 4) & 0x0Fu);
            const ASL::Byte low = static_cast<ASL::Byte>(packed & 0x0Fu);
            if (high > 9 || low > 9) { return 0; }
            return static_cast<ASL::Byte>(high * 10 + low);
        }
        /// <summary>批量解码。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">BCD 字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的元素个数；指针为空时返回 0。</returns>
        static SizeType Array(ASL::Byte* destination, const ASL::Byte* source,
                              SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Byte(source[index]);
            }
            return count;
        }
        /// <summary>判断一个字节是否为合法 BCD。</summary>
        /// <param name="packed">待判断的字节。</param>
        /// <returns>两个 nibble 都不大于 9 时返回 true。</returns>
        [[nodiscard]] static bool IsValid(ASL::Byte packed) noexcept
        {
            return ((packed >> 4) & 0x0Fu) <= 9 && (packed & 0x0Fu) <= 9;
        }
    };
}

// ---- 合并自 Algorithms/BcdEncodeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把 0..99 的十进制数编码成压缩 BCD 字节。</summary>
    /// <remarks>
    /// 高半字节放十位、低半字节放个位，与常见 LCD / RTC 数码管寄存器一致；
    /// 大于 99 的输入按 99 处理（饱和），这样编码结果始终是合法 BCD。
    /// </remarks>
    class BcdEncode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BcdEncode() = delete;
        /// <summary>把一个十进制数编码成一个 BCD 字节。</summary>
        /// <param name="value">输入值，取值 0..99，超出按 99 处理。</param>
        /// <returns>高半字节十位、低半字节个位的字节。</returns>
        [[nodiscard]] static ASL::Byte Byte(ASL::Byte value) noexcept
        {
            const ASL::Byte clamped = value > 99 ? static_cast<ASL::Byte>(99) : value;
            return static_cast<ASL::Byte>(((clamped / 10) << 4) | (clamped % 10));
        }
        /// <summary>批量编码，每个元素写一个 BCD 字节。</summary>
        /// <param name="destination">目标缓冲，长度不小于 count。</param>
        /// <param name="values">输入数组，取值 0..99。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字节数；指针为空时返回 0。</returns>
        static SizeType Array(ASL::Byte* destination, const ASL::Byte* values,
                              SizeType count) noexcept
        {
            if (destination == nullptr || values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Byte(values[index]);
            }
            return count;
        }
        /// <summary>统计编码后的字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>所需字节数，每个元素占一个字节。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return count;
        }
    };
}

// ---- 合并自 Algorithms/BezierEvalFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>一维二次 / 三次贝塞尔曲线求值与切线。</summary>
    /// <remarks>
    /// 直接按伯恩斯坦多项式展开而不是走 de Casteljau 递归，常数项只有几个乘加；
    /// t 落在 [0, 1] 之外同样可用，因此也可以做曲线外推。
    /// </remarks>
    class BezierEval final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BezierEval() = delete;
        /// <summary>二次贝塞尔求值。</summary>
        /// <param name="p0">起点控制值。</param>
        /// <param name="p1">中间控制值。</param>
        /// <param name="p2">终点控制值。</param>
        /// <param name="t">参数。</param>
        /// <returns>曲线在 t 处的取值。</returns>
        [[nodiscard]] static Float32 Quadratic(Float32 p0, Float32 p1, Float32 p2,
                                               Float32 t) noexcept
        {
            const Float32 inverse = 1.0f - t;
            return inverse * inverse * p0 + 2.0f * inverse * t * p1 + t * t * p2;
        }
        /// <summary>三次贝塞尔求值。</summary>
        /// <param name="p0">起点控制值。</param>
        /// <param name="p1">第一控制值。</param>
        /// <param name="p2">第二控制值。</param>
        /// <param name="p3">终点控制值。</param>
        /// <param name="t">参数。</param>
        /// <returns>曲线在 t 处的取值。</returns>
        [[nodiscard]] static Float32 Cubic(Float32 p0, Float32 p1, Float32 p2, Float32 p3,
                                           Float32 t) noexcept
        {
            const Float32 inverse = 1.0f - t;
            const Float32 inverseSquared = inverse * inverse;
            return inverseSquared * inverse * p0 + 3.0f * inverseSquared * t * p1 +
                   3.0f * inverse * t * t * p2 + t * t * t * p3;
        }
        /// <summary>三次贝塞尔的导数（切线斜率）。</summary>
        /// <param name="p0">起点控制值。</param>
        /// <param name="p1">第一控制值。</param>
        /// <param name="p2">第二控制值。</param>
        /// <param name="p3">终点控制值。</param>
        /// <param name="t">参数。</param>
        /// <returns>曲线在 t 处的导数。</returns>
        [[nodiscard]] static Float32 TangentCubic(Float32 p0, Float32 p1, Float32 p2, Float32 p3,
                                                  Float32 t) noexcept
        {
            const Float32 inverse = 1.0f - t;
            return 3.0f * inverse * inverse * (p1 - p0) + 6.0f * inverse * t * (p2 - p1) +
                   3.0f * t * t * (p3 - p2);
        }
    };
}

// ---- 合并自 Algorithms/BilinearSampleFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>在二维浮点图上做双线性插值取样。</summary>
    /// <remarks>
    /// 坐标先钳位到 [0, width - 1] / [0, height - 1]，所以越界取样等价于取边缘像素，
    /// 不会读越界内存。定点版本把坐标理解为 16.16 格式，便于整型内核复用同一套逻辑。
    /// </remarks>
    class BilinearSample final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BilinearSample() = delete;
        /// <summary>浮点坐标双线性取样。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="x">列坐标，可为小数，越界时钳位。</param>
        /// <param name="y">行坐标，可为小数，越界时钳位。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] static Float32 Sample(const Float32* values, SizeType width,
                                            SizeType height, Float32 x, Float32 y) noexcept
        {
            if (values == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Float64 limitX = static_cast<Float64>(width) - 1.0;
            const Float64 limitY = static_cast<Float64>(height) - 1.0;
            const Float64 px = x < 0.0f ? 0.0 : (static_cast<Float64>(x) > limitX ? limitX
                                                                                 : x);
            const Float64 py = y < 0.0f ? 0.0 : (static_cast<Float64>(y) > limitY ? limitY
                                                                                 : y);
            const SizeType lowX = static_cast<SizeType>(px);
            const SizeType lowY = static_cast<SizeType>(py);
            const SizeType highX = lowX + 1 < width ? lowX + 1 : lowX;
            const SizeType highY = lowY + 1 < height ? lowY + 1 : lowY;
            const Float64 fracX = px - static_cast<Float64>(lowX);
            const Float64 fracY = py - static_cast<Float64>(lowY);
            const Float64 topLeft = values[lowY * width + lowX];
            const Float64 topRight = values[lowY * width + highX];
            const Float64 bottomLeft = values[highY * width + lowX];
            const Float64 bottomRight = values[highY * width + highX];
            const Float64 top = topLeft + (topRight - topLeft) * fracX;
            const Float64 bottom = bottomLeft + (bottomRight - bottomLeft) * fracX;
            return static_cast<Float32>(top + (bottom - top) * fracY);
        }
        /// <summary>16.16 定点坐标双线性取样。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="xFixed">列坐标，16.16 定点。</param>
        /// <param name="yFixed">行坐标，16.16 定点。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] static Float32 SampleFp(const Float32* values, SizeType width,
                                              SizeType height, Int32 xFixed,
                                              Int32 yFixed) noexcept
        {
            const Float32 x = static_cast<Float32>(static_cast<Float64>(xFixed) / 65536.0);
            const Float32 y = static_cast<Float32>(static_cast<Float64>(yFixed) / 65536.0);
            return Sample(values, width, height, x, y);
        }
        /// <summary>把小数部分拆成两个插值权重。</summary>
        /// <param name="fraction">小数部分，先钳位到 0..1。</param>
        /// <param name="weightLow">输出低端权重。</param>
        /// <param name="weightHigh">输出高端权重。</param>
        static void Weights(Float32 fraction, Float32& weightLow, Float32& weightHigh) noexcept
        {
            const Float64 clamped = fraction < 0.0f ? 0.0 : (fraction > 1.0f ? 1.0 : fraction);
            weightLow = static_cast<Float32>(1.0 - clamped);
            weightHigh = static_cast<Float32>(clamped);
        }
    };
}

// ---- 合并自 Algorithms/BinarySearchFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>三路比较的二分查找。</summary>
    /// <remarks>
    /// 命中即返回，未命中时同时给出插入位置（第一个大于目标的下标）。
    /// 与只返回插入位置的上下界版本互补：查找成功比冷二分少一次边界回查，
    /// 失败时调用方还能直接把它当有序表的插入点使用。
    /// </remarks>
    class BinarySearchLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchLite() = delete;
        /// <summary>查找目标值所在下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中返回下标，否则返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            SizeType position = 0;
            if (TryFind(values, count, target, position)) { return position; }
            return InvalidIndex;
        }
        /// <summary>查找目标值，并输出下标或插入位置。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <param name="position">命中时为下标，未命中时为插入位置。</param>
        /// <returns>命中返回 true。</returns>
        static bool TryFind(const Int32* values, SizeType count, Int32 target,
                            SizeType& position) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                const Int32 value = values[middle];
                if (value < target) { low = middle + 1; }
                else if (value > target) { high = middle; }
                else
                {
                    position = middle;
                    return true;
                }
            }
            position = low;
            return false;
        }
        /// <summary>查找升序数组中最后一个等于目标值的下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中返回下标，否则返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindLast(const Int32* values, SizeType count,
                                               Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0 || values[low - 1] != target) { return InvalidIndex; }
            return low - 1;
        }
        /// <summary>取目标值的插入位置。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>保持有序的最小插入下标。</returns>
        [[nodiscard]] static SizeType InsertionPoint(const Int32* values, SizeType count,
                                                     Int32 target) noexcept
        {
            SizeType position = 0;
            (void)TryFind(values, count, target, position);
            return position;
        }
    };
}

// ---- 合并自 Algorithms/BinarySearchLastFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>在非降序数组中定位最后一个等于（或小于）目标的元素。</summary>
    /// <remarks>
    /// 一律用"上界减一"的写法收敛，重复元素再多也只是多走几次循环，
    /// 不会退化成线性扫描。找不到时统一返回 count，
    /// 调用方可以据此判断是否存在，不必再引入哨兵值。
    /// </remarks>
    class BinarySearchLast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchLast() = delete;
        /// <summary>找最后一个等于目标的元素。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>下标；不存在时返回 count。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count,
                                           Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0 || data[low - 1] != target) { return count; }
            return low - 1;
        }
        /// <summary>找最后一个小于目标的元素。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>下标；不存在时返回 count。</returns>
        [[nodiscard]] static SizeType LastLess(const Int32* data, SizeType count,
                                               Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0) { return count; }
            return low - 1;
        }
        /// <summary>找最后一个不大于目标的元素。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>下标；不存在时返回 count。</returns>
        [[nodiscard]] static SizeType LastLessOrEqual(const Int32* data, SizeType count,
                                                     Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0) { return count; }
            return low - 1;
        }
    };
}

// ---- 合并自 Algorithms/BitDeinterleaveFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把一路交错位拆回两路 16 位整数。</summary>
    /// <remarks>
    /// 与 BitInterleave 互为逆变换：偶数位聚成第一路、奇数位聚成第二路，
    /// 先按掩码保留目标位，再逐级用"或 + 移位"把空洞填平。
    /// </remarks>
    class BitDeinterleave final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitDeinterleave() = delete;
        /// <summary>取出偶数位组成的一路。</summary>
        /// <param name="value">交错后的 32 位数据。</param>
        /// <returns>低 16 位有效的偶数位数据。</returns>
        [[nodiscard]] static UInt32 ExtractEven(UInt32 value) noexcept
        {
            return Compact16(value & 0x55555555u);
        }
        /// <summary>取出奇数位组成的一路。</summary>
        /// <param name="value">交错后的 32 位数据。</param>
        /// <returns>低 16 位有效的奇数位数据。</returns>
        [[nodiscard]] static UInt32 ExtractOdd(UInt32 value) noexcept
        {
            return Compact16((value >> 1) & 0x55555555u);
        }
        /// <summary>把交错数据拆成两路。</summary>
        /// <param name="value">交错后的 32 位数据。</param>
        /// <param name="even">输出偶数位组成的一路。</param>
        /// <param name="odd">输出奇数位组成的一路。</param>
        static void Deinterleave(UInt32 value, UInt32& even, UInt32& odd) noexcept
        {
            even = ExtractEven(value);
            odd = ExtractOdd(value);
        }
    private:
        static UInt32 Compact16(UInt32 value) noexcept
        {
            UInt32 packed = value & 0x55555555u;
            packed = (packed | (packed >> 1)) & 0x33333333u;
            packed = (packed | (packed >> 2)) & 0x0F0F0F0Fu;
            packed = (packed | (packed >> 4)) & 0x00FF00FFu;
            return (packed | (packed >> 8)) & 0x0000FFFFu;
        }
    };
}

// ---- 合并自 Algorithms/BitGatherFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把掩码选中的比特压缩到低位（对应 PEXT 语义）。</summary>
    /// <remarks>
    /// 与 BitSpread 互逆：先用掩码摊开再收集会还原出原始低位序列；
    /// 结果保证紧凑对齐在最低位，高位一律为 0。
    /// </remarks>
    class BitGather final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitGather() = delete;
        /// <summary>按掩码收集 32 位值的比特。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="mask">选择掩码。</param>
        /// <returns>压缩到低位的 32 位结果。</returns>
        [[nodiscard]] static UInt32 Gather32(UInt32 value, UInt32 mask) noexcept
        {
            return static_cast<UInt32>(Gather(static_cast<UInt64>(value),
                                              static_cast<UInt64>(mask)));
        }
        /// <summary>按掩码收集 64 位值的比特。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="mask">选择掩码。</param>
        /// <returns>压缩到低位的 64 位结果。</returns>
        [[nodiscard]] static UInt64 Gather64(UInt64 value, UInt64 mask) noexcept
        {
            return Gather(value, mask);
        }
        /// <summary>取出任意位置的一段连续比特。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="offset">起始位下标，0 表示最低位。</param>
        /// <param name="count">比特个数。</param>
        /// <returns>取出的比特段，右对齐；参数越界时返回 0。</returns>
        [[nodiscard]] static UInt64 ExtractBits(UInt64 value, int offset, int count) noexcept
        {
            if (offset < 0 || offset >= 64 || count <= 0) { return 0; }
            const int available = 64 - offset;
            const int width = count < available ? count : available;
            const UInt64 mask = width >= 64
                                    ? ~static_cast<UInt64>(0)
                                    : ((static_cast<UInt64>(1) << width) - 1);
            return (value >> offset) & mask;
        }
    private:
        static UInt64 Gather(UInt64 value, UInt64 mask) noexcept
        {
            UInt64 result = 0;
            UInt64 destination = 1;
            while (mask != 0)
            {
                const UInt64 lowest = mask & (0 - mask);
                if ((value & lowest) != 0) { result |= destination; }
                mask ^= lowest;
                destination <<= 1;
            }
            return result;
        }
    };
}

// ---- 合并自 Algorithms/BitInterleaveFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把两路整数的低位按位交错成一路。</summary>
    /// <remarks>
    /// 结果中偶数位来自第一路、奇数位来自第二路（位序都从 0 开始），
    /// 与 Morton 编码的位序一致；内部用逐级掩码展开，全程无分支。
    /// </remarks>
    class BitInterleave final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitInterleave() = delete;
        /// <summary>交错两路 16 位整数。</summary>
        /// <param name="even">偶数位的来源，只使用低 16 位。</param>
        /// <param name="odd">奇数位的来源，只使用低 16 位。</param>
        /// <returns>交错后的 32 位结果。</returns>
        [[nodiscard]] static UInt32 Interleave(UInt32 even, UInt32 odd) noexcept
        {
            return Spread16(even) | (Spread16(odd) << 1);
        }
        /// <summary>把交错结果拆回两路 16 位整数。</summary>
        /// <param name="value">交错后的 32 位结果。</param>
        /// <param name="even">输出偶数位组成的整数。</param>
        /// <param name="odd">输出奇数位组成的整数。</param>
        static void Deinterleave(UInt32 value, UInt32& even, UInt32& odd) noexcept
        {
            even = Compact16(value & 0x55555555u);
            odd = Compact16((value >> 1) & 0x55555555u);
        }
        /// <summary>交错两路 32 位整数得到 64 位结果。</summary>
        /// <param name="even">偶数位的来源。</param>
        /// <param name="odd">奇数位的来源。</param>
        /// <returns>交错后的 64 位结果。</returns>
        [[nodiscard]] static UInt64 Interleave64(UInt32 even, UInt32 odd) noexcept
        {
            return Spread32(even) | (Spread32(odd) << 1);
        }
    private:
        static UInt32 Spread16(UInt32 value) noexcept
        {
            UInt32 spread = value & 0xFFFFu;
            spread = (spread | (spread << 8)) & 0x00FF00FFu;
            spread = (spread | (spread << 4)) & 0x0F0F0F0Fu;
            spread = (spread | (spread << 2)) & 0x33333333u;
            return (spread | (spread << 1)) & 0x55555555u;
        }
        static UInt32 Compact16(UInt32 value) noexcept
        {
            UInt32 packed = value & 0x55555555u;
            packed = (packed | (packed >> 1)) & 0x33333333u;
            packed = (packed | (packed >> 2)) & 0x0F0F0F0Fu;
            packed = (packed | (packed >> 4)) & 0x00FF00FFu;
            return (packed | (packed >> 8)) & 0x0000FFFFu;
        }
        static UInt64 Spread32(UInt32 value) noexcept
        {
            UInt64 spread = value;
            spread = (spread | (spread << 16)) & 0x0000FFFF0000FFFFull;
            spread = (spread | (spread << 8)) & 0x00FF00FF00FF00FFull;
            spread = (spread | (spread << 4)) & 0x0F0F0F0F0F0F0F0Full;
            spread = (spread | (spread << 2)) & 0x3333333333333333ull;
            return (spread | (spread << 1)) & 0x5555555555555555ull;
        }
    };
}

// ---- 合并自 Algorithms/BitSpreadFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把低位比特按掩码摊开（对应 PDEP 语义）。</summary>
    /// <remarks>
    /// 结果的第 i 个置位位置取自输入的某个低位比特，顺序是从低到高；
    /// 掩码中置位的个数多于输入有效位时，多出来的位置补 0，不会读到垃圾位。
    /// </remarks>
    class BitSpread final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSpread() = delete;
        /// <summary>把 32 位值的低位比特按掩码摊开。</summary>
        /// <param name="value">输入比特源。</param>
        /// <param name="mask">目标位置掩码。</param>
        /// <returns>摊开后的 32 位值。</returns>
        [[nodiscard]] static UInt32 Spread32(UInt32 value, UInt32 mask) noexcept
        {
            return static_cast<UInt32>(Spread(static_cast<UInt64>(value),
                                              static_cast<UInt64>(mask)));
        }
        /// <summary>把 64 位值的低位比特按掩码摊开。</summary>
        /// <param name="value">输入比特源。</param>
        /// <param name="mask">目标位置掩码。</param>
        /// <returns>摊开后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Spread64(UInt64 value, UInt64 mask) noexcept
        {
            return Spread(value, mask);
        }
        /// <summary>把字节的 8 个比特摊到掩码的低 8 个置位位置。</summary>
        /// <param name="value">输入字节。</param>
        /// <param name="mask">目标位置掩码。</param>
        /// <returns>摊开后的 32 位值。</returns>
        [[nodiscard]] static UInt32 DepositByte(Byte value, UInt32 mask) noexcept
        {
            return static_cast<UInt32>(Spread(static_cast<UInt64>(value),
                                              static_cast<UInt64>(mask)));
        }
    private:
        static UInt64 Spread(UInt64 value, UInt64 mask) noexcept
        {
            UInt64 result = 0;
            UInt64 source = 1;
            while (mask != 0)
            {
                const UInt64 lowest = mask & (0 - mask);
                if ((value & source) != 0) { result |= lowest; }
                mask ^= lowest;
                source <<= 1;
            }
            return result;
        }
    };
}

// ---- 合并自 Algorithms/BlockSwapFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>成块交换两段内存，以及零分配的就地旋转。</summary>
    /// <remarks>
    /// 旋转用"三段反转"实现：先各自反转两段，再整体反转，结果等价于
    /// 把前 shift 个元素搬到尾部。这种做法只用常数级临时空间，
    /// 不依赖 GCD 的分块搬运也不会因长度不互质而退化。
    /// Gcd 单独暴露，供调用方判断是否值得走"分块移位"的另一条路径。
    /// </remarks>
    class BlockSwap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BlockSwap() = delete;
        /// <summary>逐元素交换两块等长内存。</summary>
        /// <param name="first">第一块起始地址。</param>
        /// <param name="second">第二块起始地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>两块各被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType Swap(Int32* first, Int32* second, SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr || first == second) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 temp = first[index];
                first[index] = second[index];
                second[index] = temp;
            }
            return count;
        }
        /// <summary>把数组向左循环移位。</summary>
        /// <param name="values">数组，会被就地旋转。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">左移位数，按 count 取模，超过 count 也安全。</param>
        static void RotateBy(Int32* values, SizeType count, SizeType shift) noexcept
        {
            if (values == nullptr || count < 2) { return; }
            const SizeType amount = shift % count;
            if (amount == 0) { return; }
            Reverse(values, 0, amount);
            Reverse(values, amount, count);
            Reverse(values, 0, count);
        }
        /// <summary>求最大公约数。</summary>
        /// <param name="first">第一个非负整数。</param>
        /// <param name="second">第二个非负整数。</param>
        /// <returns>最大公约数；两者都为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType Gcd(SizeType first, SizeType second) noexcept
        {
            while (second != 0)
            {
                const SizeType remainder = first % second;
                first = second;
                second = remainder;
            }
            return first;
        }
    private:
        /// <summary>反转半开区间 [begin, end)。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        static void Reverse(Int32* values, SizeType begin, SizeType end) noexcept
        {
            SizeType low = begin;
            SizeType high = end;
            while (low + 1 < high)
            {
                --high;
                const Int32 temp = values[low];
                values[low] = values[high];
                values[high] = temp;
                ++low;
            }
        }
    };
}

// ---- 合并自 Algorithms/BoxBlurRowFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>一维盒式（均值）模糊。</summary>
    /// <remarks>
    /// 边界采用钳位复制，窗口宽度为 2 * radius + 1；滑动窗口每次只做一减一加，
    /// 因此耗时与半径无关。半径不小于可用长度时退化为整行 / 整列平均。
    /// </remarks>
    class BoxBlurRow final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoxBlurRow() = delete;
        /// <summary>按等效标准差推荐盒式半径。</summary>
        /// <param name="sigma">等效标准差，非正数视为 0。</param>
        /// <returns>推荐半径，约为三倍标准差。</returns>
        [[nodiscard]] static SizeType RadiusFor(Float32 sigma) noexcept
        {
            if (!(sigma > 0.0f)) { return 0; }
            return static_cast<SizeType>(static_cast<Float64>(sigma) * 3.0 + 0.5);
        }
        /// <summary>沿行方向模糊。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="radius">半径（单侧样本数）。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Horizontal(Float32* destination, const Float32* source, SizeType count,
                                   SizeType radius) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            const SizeType reach = radius >= count ? count - 1 : radius;
            const Float64 window = static_cast<Float64>(2 * reach + 1);
            Float64 sum = 0.0;
            for (SizeType step = 0; step <= 2 * reach; ++step)
            {
                sum += source[ClampOffset(static_cast<Int64>(step) - static_cast<Int64>(reach),
                                          count)];
            }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Float32>(sum / window);
                if (index + 1 < count)
                {
                    sum -= source[ClampOffset(static_cast<Int64>(index) -
                                              static_cast<Int64>(reach), count)];
                    sum += source[ClampOffset(static_cast<Int64>(index) +
                                              static_cast<Int64>(reach) + 1, count)];
                }
            }
            return count;
        }
        /// <summary>沿列方向模糊（按步长跨行取样）。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组起始元素。</param>
        /// <param name="count">参与模糊的行数。</param>
        /// <param name="stride">相邻两行起始元素之间的距离。</param>
        /// <param name="radius">半径（单侧样本数）。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Vertical(Float32* destination, const Float32* source, SizeType count,
                                 SizeType stride, SizeType radius) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            const SizeType reach = radius >= count ? count - 1 : radius;
            for (SizeType index = 0; index < count; ++index)
            {
                Float64 sum = 0.0;
                for (Int64 step = -static_cast<Int64>(reach); step <= static_cast<Int64>(reach);
                     ++step)
                {
                    const SizeType row = ClampOffset(static_cast<Int64>(index) + step, count);
                    sum += source[row * stride];
                }
                destination[index] = static_cast<Float32>(sum /
                                                          static_cast<Float64>(2 * reach + 1));
            }
            return count;
        }
    private:
        /// <summary>把偏移钳位到合法下标。</summary>
        static SizeType ClampOffset(Int64 offset, SizeType count) noexcept
        {
            if (offset < 0) { return 0; }
            const Int64 limit = static_cast<Int64>(count) - 1;
            return static_cast<SizeType>(offset > limit ? limit : offset);
        }
    };
}

// ---- 合并自 Algorithms/BuildHeapFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用自底向上下沉的方式在 O(count) 内建堆。</summary>
    /// <remarks>
    /// 从最后一个内部节点往前走，每个节点最多下沉到叶子，
    /// 总的比较次数是线性的，比逐个上浮的 O(count * log count) 更省。
    /// 交换次数被返回，便于判断当前数组离堆有多远。
    /// </remarks>
    class BuildHeap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BuildHeap() = delete;
        /// <summary>把数组就地整理成最大堆。</summary>
        /// <param name="heap">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>发生的交换次数；参数非法或元素不足两个时返回 0。</returns>
        static SizeType Build(Int32* heap, SizeType count) noexcept
        {
            return BuildCore(heap, count, false);
        }
        /// <summary>把数组就地整理成最小堆。</summary>
        /// <param name="heap">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>发生的交换次数；参数非法或元素不足两个时返回 0。</returns>
        static SizeType BuildMin(Int32* heap, SizeType count) noexcept
        {
            return BuildCore(heap, count, true);
        }
        /// <summary>检查数组是否已经是最大堆。</summary>
        /// <param name="heap">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>满足堆序或元素不足两个时返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* heap, SizeType count) noexcept
        {
            if (heap == nullptr || count < 2) { return true; }
            for (SizeType node = 1; node < count; ++node)
            {
                if (heap[(node - 1) / 2] < heap[node]) { return false; }
            }
            return true;
        }
    private:
        /// <summary>建堆内核，wantMin 决定堆序方向。</summary>
        /// <param name="heap">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="wantMin">为 true 时建最小堆。</param>
        /// <returns>发生的交换次数。</returns>
        static SizeType BuildCore(Int32* heap, SizeType count, bool wantMin) noexcept
        {
            if (heap == nullptr || count < 2) { return 0; }
            SizeType swaps = 0;
            for (SizeType node = count / 2; node > 0; --node)
            {
                SizeType current = node - 1;
                while (true)
                {
                    const SizeType left = current * 2 + 1;
                    if (left >= count) { break; }
                    const SizeType right = left + 1;
                    SizeType chosen = left;
                    if (right < count)
                    {
                        const bool preferRight = wantMin ? heap[right] < heap[left]
                                                         : heap[right] > heap[left];
                        if (preferRight) { chosen = right; }
                    }
                    const bool childBetter = wantMin ? heap[chosen] < heap[current]
                                                     : heap[chosen] > heap[current];
                    if (!childBetter) { break; }
                    const Int32 temporary = heap[current];
                    heap[current] = heap[chosen];
                    heap[chosen] = temporary;
                    ++swaps;
                    current = chosen;
                }
            }
            return swaps;
        }
    };
}

// ---- 合并自 Algorithms/ClampBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把数组元素批量压回 [lower, upper] 区间。</summary>
    /// <remarks>
    /// 只改写真正越界的元素，区间内的元素一次比较就跳过，
    /// 因此对大部分已经在范围内的数据几乎零成本。
    /// 下界大于上界属于调用方的逻辑错误，此时一个元素都不改，返回值也是 0。
    /// </remarks>
    class ClampBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClampBlocks() = delete;
        /// <summary>就地把整数数组钳位到闭区间。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>被改写的元素个数；区间非法时返回 0 且不改写。</returns>
        static SizeType Apply(Int32* values, SizeType count, Int32 lower,
                              Int32 upper) noexcept
        {
            if (values == nullptr || count == 0 || lower > upper) { return 0; }
            SizeType clamped = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < lower)
                {
                    values[index] = lower;
                    ++clamped;
                }
                else if (values[index] > upper)
                {
                    values[index] = upper;
                    ++clamped;
                }
            }
            return clamped;
        }
        /// <summary>就地把浮点数组钳位到闭区间。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>被改写的元素个数；区间非法时返回 0 且不改写。</returns>
        static SizeType ApplyFloat(Float32* values, SizeType count, Float32 lower,
                                   Float32 upper) noexcept
        {
            if (values == nullptr || count == 0 || lower > upper) { return 0; }
            SizeType clamped = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < lower)
                {
                    values[index] = lower;
                    ++clamped;
                }
                else if (values[index] > upper)
                {
                    values[index] = upper;
                    ++clamped;
                }
            }
            return clamped;
        }
        /// <summary>统计越界元素个数（不修改输入）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>需要钳位的元素个数；区间非法时返回 0。</returns>
        [[nodiscard]] static SizeType CountClamped(const Int32* values, SizeType count,
                                                   Int32 lower, Int32 upper) noexcept
        {
            if (values == nullptr || count == 0 || lower > upper) { return 0; }
            SizeType clamped = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < lower || values[index] > upper) { ++clamped; }
            }
            return clamped;
        }
    };
}

// ---- 合并自 Algorithms/ClampIndexFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把任意整数下标钳位到合法范围。</summary>
    /// <remarks>
    /// 与环绕不同，越界值被压到最近的端点，因此 -1 映射到 0、超长下标映射到末元素；
    /// 长度为 0 时返回 0，调用方需自行判断该下标是否可用。
    /// </remarks>
    class ClampIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClampIndex() = delete;
        /// <summary>钳位到 0..length-1。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>钳位后的下标。</returns>
        [[nodiscard]] static SizeType Index(Int64 index, SizeType length) noexcept
        {
            if (length == 0 || index < 0) { return 0; }
            const Int64 limit = static_cast<Int64>(length) - 1;
            return static_cast<SizeType>(index > limit ? limit : index);
        }
        /// <summary>钳位后转有符号。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>钳位结果的 Int64 视图。</returns>
        [[nodiscard]] static Int64 Signed(Int64 index, SizeType length) noexcept
        {
            return static_cast<Int64>(Index(index, length));
        }
        /// <summary>把一段下标区间钳位到合法范围。</summary>
        /// <param name="first">区间起点。</param>
        /// <param name="last">区间终点。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="begin">输出钳位后的起点。</param>
        /// <param name="end">输出钳位后的终点。</param>
        static void Range(Int64 first, Int64 last, SizeType length, SizeType& begin,
                          SizeType& end) noexcept
        {
            if (length == 0)
            {
                begin = 0;
                end = 0;
                return;
            }
            begin = Index(first, length);
            end = Index(last, length);
            if (begin > end)
            {
                const SizeType temporary = begin;
                begin = end;
                end = temporary;
            }
        }
    };
}

// ---- 合并自 Algorithms/ClzCtzFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>前导零与尾随零计数。</summary>
    /// <remarks>先按 32 位半字判断，再在命中的半字内逐位二分，最多 6 次比较。</remarks>
    class ClzCtz final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClzCtz() = delete;
        /// <summary>统计高位连续零的个数。</summary>
        /// <param name="value">待统计数据。</param>
        /// <returns>0-64；输入为 0 时返回 64。</returns>
        [[nodiscard]] static Int32 LeadingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            Int32 count = 0;
            if ((value >> 32) == 0) { count += 32; value <<= 32; }
            if ((value >> 48) == 0) { count += 16; value <<= 16; }
            if ((value >> 56) == 0) { count += 8; value <<= 8; }
            if ((value >> 60) == 0) { count += 4; value <<= 4; }
            if ((value >> 62) == 0) { count += 2; value <<= 2; }
            if ((value >> 63) == 0) { count += 1; }
            return count;
        }
        /// <summary>统计低位连续零的个数。</summary>
        /// <param name="value">待统计数据。</param>
        /// <returns>0-64；输入为 0 时返回 64。</returns>
        [[nodiscard]] static Int32 TrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            Int32 count = 0;
            if ((value & 0xFFFFFFFFull) == 0) { count += 32; value >>= 32; }
            if ((value & 0xFFFFull) == 0) { count += 16; value >>= 16; }
            if ((value & 0xFFull) == 0) { count += 8; value >>= 8; }
            if ((value & 0xFull) == 0) { count += 4; value >>= 4; }
            if ((value & 0x3ull) == 0) { count += 2; value >>= 2; }
            if ((value & 0x1ull) == 0) { count += 1; }
            return count;
        }
        /// <summary>取不超过输入的最大 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>2 的幂；输入为 0 时返回 0。</returns>
        [[nodiscard]] static UInt64 FloorPowerOfTwo(UInt64 value) noexcept
        {
            if (value == 0) { return 0; }
            return static_cast<UInt64>(1) << (63 - LeadingZeros(value));
        }
        /// <summary>取不小于输入的最小 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>2 的幂；输入为 0 返回 1，超出 2^63 返回 0。</returns>
        [[nodiscard]] static UInt64 CeilPowerOfTwo(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            const Int32 shift = 64 - LeadingZeros(value - 1);
            if (shift >= 64) { return 0; }
            return static_cast<UInt64>(1) << shift;
        }
    };
}

// ---- 合并自 Algorithms/CompareBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按无符号字节的字典序比较。</summary>
    /// <remarks>
    /// 先算出公共长度，循环里不再做长度检查；比较一律提升为无符号字节，
    /// 避免高位字节在 signed char 下变成负数导致排序与 UTF-8 字节序不一致。
    /// </remarks>
    class CompareBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompareBlocks() = delete;
        /// <summary>按字典序比较两段字节。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftCount">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightCount">右串长度。</param>
        /// <returns>左小返回 -1，相等返回 0，左大返回 1。</returns>
        [[nodiscard]] static Int32 Compare(const char* left, SizeType leftCount, const char* right,
                                           SizeType rightCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return left == right ? 0 : (left == nullptr ? -1 : 1); }
            const SizeType common = leftCount < rightCount ? leftCount : rightCount;
            for (SizeType index = 0; index < common; ++index)
            {
                const UInt32 a = static_cast<Byte>(left[index]);
                const UInt32 b = static_cast<Byte>(right[index]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (leftCount == rightCount) { return 0; }
            return leftCount < rightCount ? -1 : 1;
        }
        /// <summary>求公共前缀长度。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftCount">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightCount">右串长度。</param>
        /// <returns>公共前缀的字节数。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(const char* left, SizeType leftCount,
                                                         const char* right,
                                                         SizeType rightCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType common = leftCount < rightCount ? leftCount : rightCount;
            SizeType index = 0;
            while (index < common && left[index] == right[index]) { ++index; }
            return index;
        }
        /// <summary>忽略 ASCII 大小写比较两段字节。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftCount">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightCount">右串长度。</param>
        /// <returns>忽略大小写后相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(const char* left, SizeType leftCount,
                                                   const char* right,
                                                   SizeType rightCount) noexcept
        {
            if (left == nullptr || right == nullptr || leftCount != rightCount) { return false; }
            for (SizeType index = 0; index < leftCount; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>判断一段字节是否以另一段为前缀。</summary>
        /// <param name="text">待检查字节。</param>
        /// <param name="textCount">字节数。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="prefixCount">前缀字节数。</param>
        /// <returns>是前缀返回 true。</returns>
        [[nodiscard]] static bool StartsWith(const char* text, SizeType textCount,
                                             const char* prefix, SizeType prefixCount) noexcept
        {
            if (text == nullptr || prefix == nullptr || prefixCount > textCount) { return false; }
            return CommonPrefixLength(text, textCount, prefix, prefixCount) == prefixCount;
        }
    };
}

// ---- 合并自 Algorithms/CompressSignsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把符号压成位图。</summary>
    /// <remarks>
    /// 每个元素只留一位，字节数组就能装 8 个元素，适合"先存符号、后面再展开"的
    /// 两段式处理；位图里 1 表示负数，0 表示非负，与最高位判断一致。
    /// </remarks>
    class CompressSigns final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompressSigns() = delete;
        /// <summary>把符号打包成字节位图。</summary>
        /// <param name="bits">输出位图，长度不小于 (count + 7) / 8。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Pack(Byte* bits, const Int32* values, SizeType count) noexcept
        {
            if (bits == nullptr || values == nullptr) { return 0; }
            const SizeType bytes = (count + 7) / 8;
            for (SizeType index = 0; index < bytes; ++index) { bits[index] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0)
                {
                    bits[index / 8] = static_cast<Byte>(bits[index / 8] | (1u << (index % 8)));
                }
            }
            return bytes;
        }
        /// <summary>把符号打包成 64 位字位图。</summary>
        /// <param name="words">输出位图，长度不小于 (count + 63) / 64。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字数。</returns>
        static SizeType PackToWords(UInt64* words, const Int32* values, SizeType count) noexcept
        {
            if (words == nullptr || values == nullptr) { return 0; }
            const SizeType wordCount = (count + 63) / 64;
            for (SizeType index = 0; index < wordCount; ++index) { words[index] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0)
                {
                    words[index / 64] |= static_cast<UInt64>(1) << (index % 64);
                }
            }
            return wordCount;
        }
        /// <summary>从字节位图还原 -1/0 符号。</summary>
        /// <param name="signs">输出数组。</param>
        /// <param name="bits">位图。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Unpack(Int8* signs, const Byte* bits, SizeType count) noexcept
        {
            if (signs == nullptr || bits == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const bool negative = (bits[index / 8] & (1u << (index % 8))) != 0;
                signs[index] = static_cast<Int8>(negative ? -1 : 0);
            }
            return count;
        }
        /// <summary>求位图所需字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return (count + 7) / 8;
        }
    };
}

// ---- 合并自 Algorithms/CopyOverlapFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>允许源与目标重叠的顺序块拷贝。</summary>
    /// <remarks>
    /// 重叠只有两种形态：目标在源之前（正序拷贝安全）与目标在源之后（须逆序）。
    /// 先按地址判定方向再整块搬运，省去逐元素的方向判断，
    /// 也让编译器看到单一方向的纯循环。
    /// </remarks>
    class CopyOverlap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CopyOverlap() = delete;
        /// <summary>拷贝 32 位整数数组，允许区间重叠。</summary>
        /// <param name="destination">目标起始位置。</param>
        /// <param name="source">源起始位置。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际拷贝的元素个数。</returns>
        static SizeType MoveInt32(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            if (destination == source) { return count; }
            if (destination < source)
            {
                for (SizeType index = 0; index < count; ++index)
                {
                    destination[index] = source[index];
                }
                return count;
            }
            for (SizeType index = count; index > 0; --index)
            {
                destination[index - 1] = source[index - 1];
            }
            return count;
        }
        /// <summary>拷贝字节块，允许区间重叠。</summary>
        /// <param name="destination">目标起始位置。</param>
        /// <param name="source">源起始位置。</param>
        /// <param name="count">字节数。</param>
        /// <returns>实际拷贝的字节数。</returns>
        static SizeType MoveBytes(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            if (destination == source) { return count; }
            if (destination < source)
            {
                for (SizeType index = 0; index < count; ++index)
                {
                    destination[index] = source[index];
                }
                return count;
            }
            for (SizeType index = count; index > 0; --index)
            {
                destination[index - 1] = source[index - 1];
            }
            return count;
        }
        /// <summary>判定两段区间是否重叠。</summary>
        /// <param name="leftBegin">区间一起点。</param>
        /// <param name="leftEnd">区间一终点（不含）。</param>
        /// <param name="rightBegin">区间二起点。</param>
        /// <param name="rightEnd">区间二终点（不含）。</param>
        /// <returns>存在公共元素返回 true。</returns>
        [[nodiscard]] static bool Overlaps(SizeType leftBegin, SizeType leftEnd,
                                           SizeType rightBegin, SizeType rightEnd) noexcept
        {
            return leftBegin < rightEnd && rightBegin < leftEnd;
        }
        /// <summary>把数组整体后移一个位置（腾出首元素槽位）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="capacity">数组可容纳的元素个数。</param>
        /// <returns>移动成功返回 true。</returns>
        static bool ShiftBackwardOne(Int32* values, SizeType count, SizeType capacity) noexcept
        {
            if (values == nullptr || count >= capacity) { return false; }
            for (SizeType index = count; index > 0; --index)
            {
                values[index] = values[index - 1];
            }
            return true;
        }
    };
}

// ---- 合并自 Algorithms/CopyStridedFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>在带步长的数组之间拷贝元素。</summary>
    /// <remarks>
    /// 步长以元素为单位，1 表示紧邻、2 表示隔一个取一个；
    /// 抽取（源步长大于目标步长）与铺开（源步长小于目标步长）用同一套接口，
    /// 因此交错格式与平面格式之间的搬移不必写两份循环。步长为 0 视为非法，
    /// 因为那会让所有元素落到同一个位置，几乎总是调用方的错误。
    /// </remarks>
    class CopyStrided final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CopyStrided() = delete;
        /// <summary>按各自步长正向拷贝元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationStride">目标步长（元素为单位），必须大于 0。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceStride">源步长（元素为单位），必须大于 0。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>拷贝的元素个数；参数非法时返回 0。</returns>
        static SizeType Copy(Int32* destination, SizeType destinationStride, const Int32* source,
                             SizeType sourceStride, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (destinationStride == 0 || sourceStride == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index * destinationStride] = source[index * sourceStride];
            }
            return count;
        }
        /// <summary>按各自步长反向拷贝元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationStride">目标步长（元素为单位），必须大于 0。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceStride">源步长（元素为单位），必须大于 0。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>拷贝的元素个数；参数非法时返回 0。</returns>
        static SizeType CopyReverse(Int32* destination, SizeType destinationStride,
                                    const Int32* source, SizeType sourceStride,
                                    SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (destinationStride == 0 || sourceStride == 0 || count == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index * destinationStride] =
                    source[(count - 1 - index) * sourceStride];
            }
            return count;
        }
        /// <summary>求按步长排布的 count 个元素跨越的字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="elementSize">单元素字节数。</param>
        /// <param name="stride">步长（字节为单位）。</param>
        /// <returns>从首元素起点到末元素终点所需的字节数；count 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType StrideBytes(SizeType count, SizeType elementSize,
                                                   SizeType stride) noexcept
        {
            if (count == 0) { return 0; }
            return (count - 1) * stride + elementSize;
        }
    };
}

// ---- 合并自 Algorithms/CosineSimilarityFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>两个浮点向量的余弦相似度、夹角距离与就地单位化。</summary>
    /// <remarks>
    /// 分子分母都用 64 位浮点累加，避免单精度在长向量上把相似度算偏。
    /// 任一向量为零向量时没有方向可言，统一返回 0，而不是产生 NaN。
    /// 夹角距离由相似度取反余弦得到，入参先夹到 [-1, 1] 以避开定义域外。
    /// </remarks>
    class CosineSimilarity final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CosineSimilarity() = delete;
        /// <summary>求两个向量的余弦相似度。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>相似度，取值 [-1, 1]；零向量或参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Apply(const Float32* left, const Float32* right,
                                          SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr || count == 0) { return 0.0f; }
            Float64 dot = 0.0;
            Float64 leftSquare = 0.0;
            Float64 rightSquare = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 a = left[index];
                const Float64 b = right[index];
                dot += a * b;
                leftSquare += a * a;
                rightSquare += b * b;
            }
            const Float64 scale = std::sqrt(leftSquare) * std::sqrt(rightSquare);
            if (!(scale > 0.0)) { return 0.0f; }
            return static_cast<Float32>(dot / scale);
        }
        /// <summary>求两个向量的夹角距离（弧度）。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>夹角，取值 [0, pi]；零向量按相似度 0 处理，结果约为 pi/2。</returns>
        [[nodiscard]] static Float32 AngularDistance(const Float32* left, const Float32* right,
                                                    SizeType count) noexcept
        {
            Float64 similarity = Apply(left, right, count);
            if (similarity > 1.0) { similarity = 1.0; }
            if (similarity < -1.0) { similarity = -1.0; }
            return static_cast<Float32>(std::acos(similarity));
        }
        /// <summary>就地把向量单位化。</summary>
        /// <param name="values">向量，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；零向量或参数非法时返回 0 且不改写。</returns>
        static SizeType Normalize(Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            Float64 squared = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                squared += value * value;
            }
            const Float64 norm = std::sqrt(squared);
            if (!(norm > 0.0)) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = static_cast<Float32>(static_cast<Float64>(values[index]) / norm);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/CountInRangeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用两次二分统计非降序数组落在 [lower, upper] 内的元素个数。</summary>
    /// <remarks>
    /// 直接扫描是 O(n)，这里把它拆成"不大于上界"减去"小于下界"两次二分，
    /// 复杂度降到 O(log n)，长数组上做区间计数非常划算。
    /// 下界大于上界时返回 0，调用方不必自己判空区间。
    /// </remarks>
    class CountInRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountInRange() = delete;
        /// <summary>统计落在 [lower, upper] 内的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>元素个数；下界大于上界或参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count, Int32 lower,
                                           Int32 upper) noexcept
        {
            if (data == nullptr || count == 0 || lower > upper) { return 0; }
            const SizeType below = CountLess(data, count, lower);
            const SizeType atMost = CountLessOrEqual(data, count, upper);
            return atMost > below ? atMost - below : 0;
        }
        /// <summary>统计严格小于给定值的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLess(const Int32* data, SizeType count,
                                                Int32 value) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计不大于给定值的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLessOrEqual(const Int32* data, SizeType count,
                                                      Int32 value) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
    };
}

// ---- 合并自 Algorithms/CountLessThanFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>无分支的条件计数。</summary>
    /// <remarks>
    /// 把比较结果直接转成 0/1 累加，编译后是 setcc + add，
    /// 没有可预测失败的分支；输入随机分布时比 if 计数稳定得多。
    /// </remarks>
    class CountLessThanOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountLessThanOps() = delete;
        /// <summary>统计严格小于阈值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>满足条件的元素个数。</returns>
        [[nodiscard]] static SizeType CountLessThan(const Int32* values, SizeType count,
                                                    Int32 threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] < threshold ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计落在闭区间 [low, high] 内的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界（含）。</param>
        /// <param name="high">上界（含）。</param>
        /// <returns>满足条件的元素个数。</returns>
        [[nodiscard]] static SizeType CountInRange(const Int32* values, SizeType count, Int32 low,
                                                  Int32 high) noexcept
        {
            if (values == nullptr || low > high) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const bool inside = values[index] >= low && values[index] <= high;
                total += inside ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计等于指定值的字节个数。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>相等字节个数。</returns>
        [[nodiscard]] static SizeType CountEqualBytes(const Byte* data, SizeType count,
                                                     Byte value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += data[index] == value ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计大于阈值的 64 位无符号元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>满足条件的元素个数。</returns>
        [[nodiscard]] static SizeType CountGreater(const UInt64* values, SizeType count,
                                                   UInt64 threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] > threshold ? 1u : 0u;
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/CrossCorrelationFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>互相关、自相关与最佳滞后搜索。</summary>
    /// <remarks>
    /// 互相关把一组信号整体平移若干样本后与另一组做内积，
    /// 峰值位置即两段信号的相对延迟；这里先算平方和做归一化，
    /// 因此可以比较不同滞后下的相似度，而不是单纯偏向能量大的位置。
    /// </remarks>
    class CrossCorrelation final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CrossCorrelation() = delete;
        /// <summary>求指定滞后下的互相关。</summary>
        /// <param name="left">信号一。</param>
        /// <param name="right">信号二。</param>
        /// <param name="count">较长信号的有效长度。</param>
        /// <param name="lag">滞后样本数。</param>
        /// <returns>Σ left[i] * right[i + lag]，越界部分按 0 处理。</returns>
        [[nodiscard]] static Float64 Correlate(const Float64* left, const Float64* right,
                                               SizeType count, SizeType lag) noexcept
        {
            if (left == nullptr || right == nullptr || lag >= count) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType index = 0; index + lag < count; ++index)
            {
                total += left[index] * right[index + lag];
            }
            return total;
        }
        /// <summary>求自相关。</summary>
        /// <param name="values">信号。</param>
        /// <param name="count">样本数。</param>
        /// <param name="lag">滞后样本数。</param>
        /// <returns>Σ values[i] * values[i + lag]。</returns>
        [[nodiscard]] static Float64 AutoCorrelate(const Float64* values, SizeType count,
                                                   SizeType lag) noexcept
        {
            return Correlate(values, values, count, lag);
        }
        /// <summary>求归一化互相关系数（余弦相似度）。</summary>
        /// <param name="left">信号一。</param>
        /// <param name="right">信号二。</param>
        /// <param name="count">有效长度。</param>
        /// <param name="lag">滞后样本数。</param>
        /// <returns>[-1, 1] 内的系数；任一侧能量为 0 返回 0。</returns>
        [[nodiscard]] static Float64 NormalizedCorrelation(const Float64* left,
                                                           const Float64* right, SizeType count,
                                                           SizeType lag) noexcept
        {
            if (left == nullptr || right == nullptr || lag >= count) { return 0.0; }
            Float64 dot = 0.0;
            Float64 leftEnergy = 0.0;
            Float64 rightEnergy = 0.0;
            for (SizeType index = 0; index + lag < count; ++index)
            {
                const Float64 a = left[index];
                const Float64 b = right[index + lag];
                dot += a * b;
                leftEnergy += a * a;
                rightEnergy += b * b;
            }
            if (leftEnergy <= 0.0 || rightEnergy <= 0.0) { return 0.0; }
            return dot / std::sqrt(leftEnergy * rightEnergy);
        }
        /// <summary>在给定滞后范围内寻找归一化互相关最大的滞后。</summary>
        /// <param name="left">信号一。</param>
        /// <param name="right">信号二。</param>
        /// <param name="count">有效长度。</param>
        /// <param name="maxLag">最大滞后（含）。</param>
        /// <returns>最佳滞后；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType BestLag(const Float64* left, const Float64* right,
                                              SizeType count, SizeType maxLag) noexcept
        {
            if (left == nullptr || right == nullptr || count < 2) { return 0; }
            SizeType best = 0;
            Float64 bestScore = -2.0;
            const SizeType limit = maxLag + 1 < count ? maxLag + 1 : count;
            for (SizeType lag = 0; lag < limit; ++lag)
            {
                const Float64 score = NormalizedCorrelation(left, right, count, lag);
                if (score > bestScore)
                {
                    bestScore = score;
                    best = lag;
                }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/CumProdFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>逐元素累乘，整数版本带溢出饱和。</summary>
    /// <remarks>
    /// 整数连乘极易越界，有符号溢出在 C++ 里是未定义行为，
    /// 所以每一步都先检查再乘，超出范围就停在极限值上而不是回绕。
    /// 浮点版本不做饱和，Inf 与 0 按 IEEE 规则自然传播，统计上更好解释。
    /// </remarks>
    class CumProd final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CumProd() = delete;
        /// <summary>计算整数累积乘积（饱和到 Int64 范围）。</summary>
        /// <param name="destination">目标数组，与源等长。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Int64* destination, const Int64* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            Int64 running = 1;
            for (SizeType index = 0; index < count; ++index)
            {
                running = Saturating(running, source[index]);
                destination[index] = running;
            }
            return count;
        }
        /// <summary>计算浮点累积乘积。</summary>
        /// <param name="destination">目标数组，与源等长。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType ApplyFloat(Float64* destination, const Float32* source,
                                   SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            Float64 running = 1.0;
            for (SizeType index = 0; index < count; ++index)
            {
                running = running * static_cast<Float64>(source[index]);
                destination[index] = running;
            }
            return count;
        }
        /// <summary>带饱和的 64 位乘法。</summary>
        /// <param name="value">被乘数。</param>
        /// <param name="factor">乘数。</param>
        /// <returns>乘积；越界时返回 Int64 的最大或最小值。</returns>
        [[nodiscard]] static Int64 Saturating(Int64 value, Int64 factor) noexcept
        {
            constexpr Int64 upper = NumericLimits::MaxValue<Int64>();
            constexpr Int64 lower = NumericLimits::MinValue<Int64>();
            if (value == 0 || factor == 0) { return 0; }
            if (value > 0)
            {
                if (factor > 0) { return value > upper / factor ? upper : value * factor; }
                return factor < lower / value ? lower : value * factor;
            }
            if (factor > 0) { return value < lower / factor ? lower : value * factor; }
            return value < upper / factor ? upper : value * factor;
        }
    };
}

// ---- 合并自 Algorithms/DbToLinearFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把分贝值换算成 20 * log10 意义上的线性幅度。</summary>
    /// <remarks>
    /// 与 LinearToDb 互为逆运算：0 dB 对应 1.0，+20 dB 对应 10.0，-20 dB 对应 0.1。
    /// 本类不做静音下限钳位，因此负得离谱的输入会直接下溢为 0。
    /// </remarks>
    class DbToLinear final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DbToLinear() = delete;
        /// <summary>分贝转线性。</summary>
        /// <param name="decibels">分贝值。</param>
        /// <returns>线性幅度。</returns>
        [[nodiscard]] static Float32 ToLinear(Float32 decibels) noexcept
        {
            return static_cast<Float32>(std::pow(10.0, static_cast<Float64>(decibels) / 20.0));
        }
        /// <summary>批量分贝转线性。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType ToLinearArray(Float32* destination, const Float32* source,
                                      SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = ToLinear(source[index]);
            }
            return count;
        }
        /// <summary>把分贝值钳位到给定区间。</summary>
        /// <param name="decibels">分贝值。</param>
        /// <param name="minimumDb">下界。</param>
        /// <param name="maximumDb">上界，小于下界时按小者返回。</param>
        /// <returns>钳位后的分贝值。</returns>
        [[nodiscard]] static Float32 Clamp(Float32 decibels, Float32 minimumDb,
                                           Float32 maximumDb) noexcept
        {
            const Float32 lower = minimumDb < maximumDb ? minimumDb : maximumDb;
            const Float32 upper = minimumDb < maximumDb ? maximumDb : minimumDb;
            if (!(decibels > lower)) { return lower; }
            return decibels > upper ? upper : decibels;
        }
    };
}

// ---- 合并自 Algorithms/Deinterleave2Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把交错序列拆成两路等长序列。</summary>
    /// <remarks>
    /// 与交织互逆：偶数下标归第一路、奇数下标归第二路，符合双声道 PCM
    /// 的常见排布。长度参数指"每一路"的元素个数，交错序列长度是它的两倍，
    /// EvenCount 给出交错长度能拆出的单路长度，便于先算长度再分配。
    /// </remarks>
    class Deinterleave2 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Deinterleave2() = delete;
        /// <summary>把交错序列拆成两路。</summary>
        /// <param name="first">第一路目标数组。</param>
        /// <param name="second">第二路目标数组。</param>
        /// <param name="source">交错源数组，长度不小于 2 * count。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>每路写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* first, Int32* second, const Int32* source,
                              SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                first[index] = source[2 * index];
                second[index] = source[2 * index + 1];
            }
            return count;
        }
        /// <summary>把两路序列交织回交错序列。</summary>
        /// <param name="destination">目标数组，长度不小于 2 * count。</param>
        /// <param name="first">第一路源数组。</param>
        /// <param name="second">第二路源数组。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Interleave(Int32* destination, const Int32* first, const Int32* second,
                                   SizeType count) noexcept
        {
            if (destination == nullptr || first == nullptr || second == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[2 * index] = first[index];
                destination[2 * index + 1] = second[index];
            }
            return 2 * count;
        }
        /// <summary>求交错序列能拆出的单路长度。</summary>
        /// <param name="interleavedLength">交错序列的元素个数。</param>
        /// <returns>单路长度；长度不是偶数时向下取整。</returns>
        [[nodiscard]] static SizeType EvenCount(SizeType interleavedLength) noexcept
        {
            return interleavedLength / 2;
        }
    };
}

// ---- 合并自 Algorithms/DeinterleaveChannelsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把交织布局拆回分离声道。</summary>
    /// <remarks>
    /// 与 InterleaveChannels 互为逆操作：帧优先读取，第 channel 个样本写进
    /// 第 channel 条声道。任一目标指针为空时整体放弃写入，保持数据一致。
    /// </remarks>
    class DeinterleaveChannels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DeinterleaveChannels() = delete;
        /// <summary>拆分全部分帧。</summary>
        /// <param name="channels">各声道目标指针数组，长度不小于 channelCount。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="source">交织源数据，长度不小于 channelCount * frameCount。</param>
        /// <param name="frameCount">每声道帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Deinterleave(Float32* const* channels, SizeType channelCount,
                                     const Float32* source, SizeType frameCount) noexcept
        {
            if (channels == nullptr || source == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType consumed = 0;
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    channels[channel][frame] = source[consumed];
                    ++consumed;
                }
            }
            return consumed;
        }
        /// <summary>双声道拆分。</summary>
        /// <param name="left">左声道目标数组，长度不小于 frameCount。</param>
        /// <param name="right">右声道目标数组，长度不小于 frameCount。</param>
        /// <param name="source">交织源数据，长度不小于 2 * frameCount。</param>
        /// <param name="frameCount">帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Stereo(Float32* left, Float32* right, const Float32* source,
                               SizeType frameCount) noexcept
        {
            if (left == nullptr || right == nullptr || source == nullptr) { return 0; }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                left[frame] = source[2 * frame];
                right[frame] = source[2 * frame + 1];
            }
            return 2 * frameCount;
        }
        /// <summary>只拆分一段帧区间（便于分块处理）。</summary>
        /// <param name="channels">各声道目标指针数组。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="source">交织源数据。</param>
        /// <param name="firstFrame">本块在目标声道中的起始帧下标。</param>
        /// <param name="frameCount">本块帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Block(Float32* const* channels, SizeType channelCount,
                              const Float32* source, SizeType firstFrame,
                              SizeType frameCount) noexcept
        {
            if (channels == nullptr || source == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType consumed = 0;
            for (SizeType offset = 0; offset < frameCount; ++offset)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    channels[channel][firstFrame + offset] = source[consumed];
                    ++consumed;
                }
            }
            return consumed;
        }
    };
}

// ---- 合并自 Algorithms/DftMagFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>直接按定义计算离散傅里叶变换的幅值。</summary>
    /// <remarks>
    /// 复杂度为 O(n^2)，仅适合几十到几百点的分析场景；不分配内存、不做相位输出，
    /// 直流分量的幅值恰好等于样本之和，单频正弦在其频点上等于峰值乘以点数的一半。
    /// </remarks>
    class DftMag final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DftMag() = delete;
        /// <summary>求单个频点的幅值。</summary>
        /// <param name="samples">实数样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="binIndex">频点下标，须小于 count。</param>
        /// <returns>该频点的幅值；无效输入返回 0。</returns>
        [[nodiscard]] static Float32 Bin(const Float32* samples, SizeType count,
                                         SizeType binIndex) noexcept
        {
            if (samples == nullptr || count == 0 || binIndex >= count) { return 0.0f; }
            const Float64 omega = 6.283185307179586 * static_cast<Float64>(binIndex) /
                                  static_cast<Float64>(count);
            Float64 real = 0.0;
            Float64 imaginary = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 angle = omega * static_cast<Float64>(index);
                const Float64 sample = samples[index];
                real += sample * std::cos(angle);
                imaginary -= sample * std::sin(angle);
            }
            return static_cast<Float32>(std::sqrt(real * real + imaginary * imaginary));
        }
        /// <summary>一次求出前若干频点的幅值。</summary>
        /// <param name="destination">目标数组，长度不小于 bins。</param>
        /// <param name="samples">实数样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="bins">需要计算的频点个数，超过 count 时截断。</param>
        /// <returns>写入的频点个数。</returns>
        static SizeType All(Float32* destination, const Float32* samples, SizeType count,
                            SizeType bins) noexcept
        {
            if (destination == nullptr || samples == nullptr || count == 0) { return 0; }
            const SizeType limit = bins > count ? count : bins;
            for (SizeType binIndex = 0; binIndex < limit; ++binIndex)
            {
                destination[binIndex] = Bin(samples, count, binIndex);
            }
            return limit;
        }
        /// <summary>求幅值最大的频点。</summary>
        /// <param name="samples">实数样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="bins">参与比较的频点个数，超过 count 时截断。</param>
        /// <returns>最大幅值所在的频点下标；并列时取较小者。</returns>
        [[nodiscard]] static SizeType PeakBin(const Float32* samples, SizeType count,
                                              SizeType bins) noexcept
        {
            if (samples == nullptr || count == 0) { return 0; }
            const SizeType limit = bins > count ? count : bins;
            SizeType peak = 0;
            Float32 largest = -1.0f;
            for (SizeType binIndex = 0; binIndex < limit; ++binIndex)
            {
                const Float32 magnitude = Bin(samples, count, binIndex);
                if (magnitude > largest)
                {
                    largest = magnitude;
                    peak = binIndex;
                }
            }
            return peak;
        }
    };
}

// ---- 合并自 Algorithms/DistanceSqFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>平方欧氏距离、曼哈顿距离与切比雪夫距离。</summary>
    /// <remarks>
    /// 平方欧氏距离省掉开方，用于比较远近时结果单调一致，是最近邻搜索的首选；
    /// 曼哈顿与切比雪夫各自只需一次绝对值比较，都不引入额外的函数调用。
    /// </remarks>
    class DistanceSq final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DistanceSq() = delete;
        /// <summary>求平方欧氏距离。</summary>
        /// <param name="left">向量一。</param>
        /// <param name="right">向量二。</param>
        /// <param name="dimensions">维数。</param>
        /// <returns>各维差平方之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Compute(const Float32* left, const Float32* right,
                                             SizeType dimensions) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < dimensions; ++index)
            {
                const Float64 difference = static_cast<Float64>(left[index]) - right[index];
                total += difference * difference;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>求曼哈顿距离（各维差绝对值之和）。</summary>
        /// <param name="left">向量一。</param>
        /// <param name="right">向量二。</param>
        /// <param name="dimensions">维数。</param>
        /// <returns>距离值；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Manhattan(const Float32* left, const Float32* right,
                                               SizeType dimensions) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < dimensions; ++index)
            {
                const Float32 difference = left[index] - right[index];
                total += difference < 0.0f ? -static_cast<Float64>(difference) : difference;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>求切比雪夫距离（各维差绝对值的最大值）。</summary>
        /// <param name="left">向量一。</param>
        /// <param name="right">向量二。</param>
        /// <param name="dimensions">维数。</param>
        /// <returns>距离值；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Chebyshev(const Float32* left, const Float32* right,
                                               SizeType dimensions) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType index = 0; index < dimensions; ++index)
            {
                const Float32 difference = left[index] - right[index];
                const Float32 magnitude = difference < 0.0f ? -difference : difference;
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/DitherFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>产生量化抖动用的伪随机噪声。</summary>
    /// <remarks>
    /// 随机源是线性同余发生器，状态由调用方持有，因此同一初值总能复现同一序列；
    /// 三角分布由两个均匀量相减得到，均值恰为 0、峰值为 ±1，是量化抖动最常用的形状。
    /// 注意 Rectangular 每次推进一次状态，Triangular 推进两次。
    /// </remarks>
    class Dither final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Dither() = delete;
        /// <summary>均匀分布噪声。</summary>
        /// <param name="state">发生器状态，会被就地推进。</param>
        /// <returns>[-0.5, 0.5) 区间的噪声。</returns>
        [[nodiscard]] static Float32 Rectangular(UInt32& state) noexcept
        {
            const Float64 unit = static_cast<Float64>(NextState(state) >> 8) / 16777216.0;
            return static_cast<Float32>(unit - 0.5);
        }
        /// <summary>三角分布噪声。</summary>
        /// <param name="state">发生器状态，会被就地推进两次。</param>
        /// <returns>[-1, 1) 区间的噪声，均值为 0。</returns>
        [[nodiscard]] static Float32 Triangular(UInt32& state) noexcept
        {
            const Float64 first = static_cast<Float64>(NextState(state) >> 8) / 16777216.0;
            const Float64 second = static_cast<Float64>(NextState(state) >> 8) / 16777216.0;
            return static_cast<Float32>(first + second - 1.0);
        }
        /// <summary>给整段样本叠加三角抖动。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="state">发生器状态，会被就地推进。</param>
        /// <param name="amplitude">噪声幅度，量化步长通常取 1 个最小单位。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              UInt32& state, Float32 amplitude) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = source[index] + Triangular(state) * amplitude;
            }
            return count;
        }
    private:
        /// <summary>推进线性同余发生器。</summary>
        /// <param name="state">发生器状态，会被就地推进。</param>
        /// <returns>新的状态值。</returns>
        static UInt32 NextState(UInt32& state) noexcept
        {
            state = state * 1664525u + 1013904223u;
            return state;
        }
    };
}

// ---- 合并自 Algorithms/DownsampleAverageFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按固定因子做块平均降采样。</summary>
    /// <remarks>
    /// 每个输出样本由连续的 factor 个输入样本平均得到，尾部不足一块的样本被丢弃；
    /// 与"抽取"相比多了一次低通，因此不会出现频谱折叠造成的混叠棱角。
    /// </remarks>
    class DownsampleAverage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DownsampleAverage() = delete;
        /// <summary>按目标长度推荐降采样因子。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="targetCount">期望输出样本数。</param>
        /// <returns>不小于 1 的整数因子。</returns>
        [[nodiscard]] static SizeType Factor(SizeType sourceCount, SizeType targetCount) noexcept
        {
            if (targetCount == 0 || sourceCount <= targetCount) { return 1; }
            return sourceCount / targetCount;
        }
        /// <summary>求一个块的样本和。</summary>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="begin">块起始下标。</param>
        /// <param name="width">块的期望宽度，越界部分忽略。</param>
        /// <returns>块内样本之和。</returns>
        [[nodiscard]] static Float64 SumWindow(const Float32* source, SizeType sourceCount,
                                               SizeType begin, SizeType width) noexcept
        {
            if (source == nullptr || width == 0) { return 0.0; }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < width; ++index)
            {
                const SizeType position = begin + index;
                if (position >= sourceCount) { break; }
                sum += source[position];
            }
            return sum;
        }
        /// <summary>执行块平均降采样。</summary>
        /// <param name="destination">目标数组，长度不小于 outCount。</param>
        /// <param name="outCount">目标容量。</param>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="factor">降采样因子，0 表示无效。</param>
        /// <returns>实际写入的输出样本数。</returns>
        static SizeType Process(Float32* destination, SizeType outCount, const Float32* source,
                                SizeType sourceCount, SizeType factor) noexcept
        {
            if (destination == nullptr || source == nullptr || factor == 0) { return 0; }
            SizeType limit = sourceCount / factor;
            if (outCount < limit) { limit = outCount; }
            for (SizeType block = 0; block < limit; ++block)
            {
                const Float64 sum = SumWindow(source, sourceCount, block * factor, factor);
                destination[block] = static_cast<Float32>(sum / static_cast<Float64>(factor));
            }
            return limit;
        }
    };
}

// ---- 合并自 Algorithms/EaseInOutFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>两端平滑的缓动曲线。</summary>
    /// <remarks>
    /// 输入参数统一夹到 [0, 1]，因此越界的动画进度也不会产生跳变；
    /// EaseOutBack 在结尾故意冲过 1 再回弹，过冲量由固定系数 1.70158 控制。
    /// </remarks>
    class EaseInOut final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EaseInOut() = delete;
        /// <summary>二次缓入缓出。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>缓动后的进度，输入越界时按边界处理。</returns>
        [[nodiscard]] static Float32 EaseInOutQuad(Float32 t) noexcept
        {
            const Float32 value = Clamp(t);
            if (value < 0.5f) { return 2.0f * value * value; }
            const Float32 inverse = 1.0f - value;
            return 1.0f - 2.0f * inverse * inverse;
        }
        /// <summary>三次缓入缓出。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>缓动后的进度，输入越界时按边界处理。</returns>
        [[nodiscard]] static Float32 EaseInOutCubic(Float32 t) noexcept
        {
            const Float32 value = Clamp(t);
            if (value < 0.5f) { return 4.0f * value * value * value; }
            const Float32 shifted = 2.0f * value - 2.0f;
            return 1.0f + 0.5f * shifted * shifted * shifted;
        }
        /// <summary>回弹式缓出。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>缓动后的进度，结尾处会短暂超过 1。</returns>
        [[nodiscard]] static Float32 EaseOutBack(Float32 t) noexcept
        {
            const Float32 value = Clamp(t);
            const Float32 shifted = value - 1.0f;
            const Float32 shiftedSquared = shifted * shifted;
            return 1.0f + Overshoot * shiftedSquared * shifted +
                   Back * shiftedSquared;
        }
    private:
        /// <summary>回弹系数。</summary>
        static constexpr Float32 Back = 1.70158f;
        /// <summary>回弹系数的三次项系数。</summary>
        static constexpr Float32 Overshoot = 2.70158f;
        /// <summary>把进度夹到 [0, 1]。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>夹取后的进度。</returns>
        [[nodiscard]] static Float32 Clamp(Float32 t) noexcept
        {
            if (!(t > 0.0f)) { return 0.0f; }
            if (t > 1.0f) { return 1.0f; }
            return t;
        }
    };
}

// ---- 合并自 Algorithms/EmaFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>一阶指数移动平均（EMA）滤波。</summary>
    /// <remarks>
    /// 记忆按下式递推：out[i] = alpha * in[i] + (1 - alpha) * out[i - 1]，
    /// alpha 越大跟随越快、平滑越弱。第一点直接取源值，避免从 0 起步时
    /// 出现明显的收敛尾巴；Seed 给出常用的"前若干点均值"作为起始电平，
    /// SteadyState 则是单步推进，便于在流式处理里逐样本调用。
    /// </remarks>
    class Ema final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ema() = delete;
        /// <summary>对整段数据做指数移动平均。</summary>
        /// <param name="destination">目标数组，可与源相同。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="alpha">平滑系数，取值 0..1。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              Float32 alpha) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            Float32 running = source[0];
            destination[0] = running;
            const Float32 keep = 1.0f - alpha;
            for (SizeType index = 1; index < count; ++index)
            {
                running = alpha * source[index] + keep * running;
                destination[index] = running;
            }
            return count;
        }
        /// <summary>用整段数据的平均值作为滤波起始电平。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平均值；无元素时返回 0。</returns>
        [[nodiscard]] static Float32 Seed(const Float32* source, SizeType count) noexcept
        {
            if (source == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index) { total += source[index]; }
            return static_cast<Float32>(total / static_cast<Float64>(count));
        }
        /// <summary>计算一步稳态推进的结果。</summary>
        /// <param name="initial">上一拍的滤波输出。</param>
        /// <param name="sample">本拍的输入样本。</param>
        /// <param name="alpha">平滑系数，取值 0..1。</param>
        /// <returns>本拍的滤波输出。</returns>
        [[nodiscard]] static Float32 SteadyState(Float32 initial, Float32 sample,
                                                 Float32 alpha) noexcept
        {
            return alpha * sample + (1.0f - alpha) * initial;
        }
    };
}

// ---- 合并自 Algorithms/EnvelopeFollowFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>单极点包络跟随器与增益应用。</summary>
    /// <remarks>
    /// 上升用 attack 系数、下降用 release 系数，两者都被夹到 [0, 1]，
    /// 系数为 1 表示立即跟上，接近 0 表示缓慢跟随；
    /// 逐样本递推，因此块大小变化不会改变包络形状。
    /// </remarks>
    class EnvelopeFollow final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EnvelopeFollow() = delete;
        /// <summary>逐样本递推包络。</summary>
        /// <param name="values">输入样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="attack">上升系数，取值 0..1。</param>
        /// <param name="release">下降系数，取值 0..1。</param>
        /// <param name="envelope">输出包络数组，长度不小于 count。</param>
        /// <returns>写入的样本个数；任一指针为空返回 0。</returns>
        static SizeType AttackRelease(const Float32* values, SizeType count, Float32 attack,
                                      Float32 release, Float32* envelope) noexcept
        {
            if (values == nullptr || envelope == nullptr) { return 0; }
            const Float32 up = Clamp01(attack);
            const Float32 down = Clamp01(release);
            Float32 current = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 magnitude = values[index] < 0.0f ? -values[index] : values[index];
                const Float32 coefficient = magnitude >= current ? up : down;
                current += coefficient * (magnitude - current);
                envelope[index] = current;
            }
            return count;
        }
        /// <summary>按窗口取块内峰值包络。</summary>
        /// <param name="values">输入样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="window">窗口长度，0 视为 1。</param>
        /// <param name="envelope">输出包络数组，长度不小于 count。</param>
        /// <returns>写入的样本个数；任一指针为空返回 0。</returns>
        static SizeType PeakEnvelope(const Float32* values, SizeType count, SizeType window,
                                     Float32* envelope) noexcept
        {
            if (values == nullptr || envelope == nullptr) { return 0; }
            const SizeType span = window == 0 ? 1 : window;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType begin = index - index % span;
                const SizeType end = begin + span < count ? begin + span : count;
                Float32 peak = 0.0f;
                for (SizeType probe = begin; probe < end; ++probe)
                {
                    const Float32 magnitude = values[probe] < 0.0f ? -values[probe] : values[probe];
                    if (magnitude > peak) { peak = magnitude; }
                }
                envelope[index] = peak;
            }
            return count;
        }
        /// <summary>逐样本乘以同长度的增益数组。</summary>
        /// <param name="values">样本数组，原地改写。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="gain">增益数组，长度不小于 count。</param>
        /// <returns>被改写的样本个数；任一指针为空返回 0。</returns>
        static SizeType ApplyGain(Float32* values, SizeType count, const Float32* gain) noexcept
        {
            if (values == nullptr || gain == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] *= gain[index];
            }
            return count;
        }
    private:
        static Float32 Clamp01(Float32 value) noexcept
        {
            if (value < 0.0f) { return 0.0f; }
            return value > 1.0f ? 1.0f : value;
        }
    };
}

// ---- 合并自 Algorithms/EqualRangeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求某个值在非降序数组中的完整出现区间。</summary>
    /// <remarks>
    /// 结果用半开区间 [Begin, End) 表示，元素个数就是 End - Begin，
    /// 因此不需要再单独返回计数。值不存在时 Begin 与 End 相等，
    /// 且恰好等于该值的插入位置，可直接用于插入而不破坏有序性。
    /// </remarks>
    class EqualRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EqualRange() = delete;
        /// <summary>半开下标区间。</summary>
        struct Span
        {
            /// <summary>区间起点（含）。</summary>
            SizeType Begin;
            /// <summary>区间终点（不含）。</summary>
            SizeType End;
        };
        /// <summary>求值在数组中的等值区间。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>等值区间；不存在时返回空的插入位置区间。</returns>
        [[nodiscard]] static Span Apply(const Int32* data, SizeType count,
                                       Int32 target) noexcept
        {
            Span span{0, 0};
            if (data == nullptr || count == 0) { return span; }
            span.Begin = Lower(data, count, target);
            span.End = Upper(data, count, target);
            return span;
        }
        /// <summary>统计值在数组中出现的次数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType Count(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            const Span span = Apply(data, count, target);
            return span.End - span.Begin;
        }
        /// <summary>判断值是否在数组中出现。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>出现返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count,
                                           Int32 target) noexcept
        {
            return Count(data, count, target) != 0;
        }
    private:
        /// <summary>下界：首个不小于目标的下标。</summary>
        [[nodiscard]] static SizeType Lower(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>上界：首个大于目标的下标。</summary>
        [[nodiscard]] static SizeType Upper(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
    };
}

// ---- 合并自 Algorithms/ExponentialSearchFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>指数（倍增）查找。</summary>
    /// <remarks>
    /// 目标往往靠近数组前部（例如按时间排序的日志），从下标 0 开始按 1、2、4… 倍增，
    /// 先用 O(log k) 步框定区间再做二分，整体代价与 k 的对数成正比，
    /// 比从一开始就对整个数组二分更快。
    /// </remarks>
    class ExponentialSearch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExponentialSearch() = delete;
        /// <summary>在升序数组中查找目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中下标，否则 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                          Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            if (values[0] == target) { return 0; }
            SizeType bound = 1;
            while (bound < count && values[bound] < target)
            {
                if (bound > count / 2) { bound = count; break; }
                bound *= 2;
            }
            SizeType low = bound / 2;
            SizeType high = bound < count ? bound : count - 1;
            while (low <= high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] < target) { low = middle + 1; }
                else if (values[middle] > target)
                {
                    if (middle == 0) { break; }
                    high = middle - 1;
                }
                else { return middle; }
            }
            return InvalidIndex;
        }
        /// <summary>求第一个不小于目标值的下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下界下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType bound = 0;
            SizeType step = 1;
            while (bound < count && values[bound] < target)
            {
                if (bound > count - step - 1) { return count; }
                bound += step;
                step *= 2;
            }
            SizeType low = bound >= step / 2 ? bound - step / 2 : 0;
            SizeType high = bound < count ? bound : count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>判断升序数组是否含有目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>含有返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            return Find(values, count, target) != InvalidIndex;
        }
    };
}

// ---- 合并自 Algorithms/FadeGainFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>对缓冲区间施加线性增益斜坡。</summary>
    /// <remarks>
    /// 增益按区间内相对位置线性推进：首个样本取起始增益、末个样本取终止增益，
    /// 中间等距分布。区间为空或长度不足 2 时直接回填端点增益，不再做除法。
    /// </remarks>
    class FadeGain final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FadeGain() = delete;
        /// <summary>就地淡入（增益 0 → 1）。</summary>
        /// <param name="buffer">样本缓冲。</param>
        /// <param name="count">样本数。</param>
        /// <returns>被改写的样本数。</returns>
        static SizeType FadeIn(Float32* buffer, SizeType count) noexcept
        {
            return ApplyGainRamp(buffer, 0, count, 0.0f, 1.0f);
        }
        /// <summary>就地淡出（增益 1 → 0）。</summary>
        /// <param name="buffer">样本缓冲。</param>
        /// <param name="count">样本数。</param>
        /// <returns>被改写的样本数。</returns>
        static SizeType FadeOut(Float32* buffer, SizeType count) noexcept
        {
            return ApplyGainRamp(buffer, 0, count, 1.0f, 0.0f);
        }
        /// <summary>在 [begin, end) 区间内施加线性增益斜坡。</summary>
        /// <param name="buffer">样本缓冲。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <param name="startGain">区间首个样本的增益。</param>
        /// <param name="endGain">区间末个样本的增益。</param>
        /// <returns>被改写的样本数。</returns>
        static SizeType ApplyGainRamp(Float32* buffer, SizeType begin, SizeType end,
                                      Float32 startGain, Float32 endGain) noexcept
        {
            if (buffer == nullptr || end <= begin) { return 0; }
            const SizeType span = end - begin;
            if (span == 1)
            {
                buffer[begin] = buffer[begin] * startGain;
                return 1;
            }
            const Float32 step = (endGain - startGain) / static_cast<Float32>(span - 1);
            for (SizeType index = 0; index < span; ++index)
            {
                const Float32 gain = startGain + step * static_cast<Float32>(index);
                buffer[begin + index] = buffer[begin + index] * gain;
            }
            return span;
        }
    };
}

// ---- 合并自 Algorithms/FibonacciFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>斐波那契数列（快速倍增，对数步）。</summary>
    /// <remarks>
    /// 递推式 F(2k)=F(k)*(2F(k+1)-F(k))、F(2k+1)=F(k)^2+F(k+1)^2，
    /// 按 n 的二进制位自高向低展开，n 步只需 O(log n) 次乘法。
    /// </remarks>
    class Fibonacci final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fibonacci() = delete;
        /// <summary>求第 n 个斐波那契数（F(0)=0，F(1)=1）。</summary>
        /// <param name="n">序号。</param>
        /// <returns>F(n)；超出 64 位时按无符号回绕。</returns>
        [[nodiscard]] static UInt64 Value(UInt32 n) noexcept
        {
            UInt64 current = 0;
            UInt64 next = 1;
            for (Int32 bit = HighestBit(n); bit >= 0; --bit)
            {
                const UInt64 doubled = current * ((next << 1) - current);
                const UInt64 pair = current * current + next * next;
                if (((n >> bit) & 1u) != 0)
                {
                    current = pair;
                    next = doubled + pair;
                }
                else
                {
                    current = doubled;
                    next = pair;
                }
            }
            return current;
        }
        /// <summary>求第 n 个斐波那契数对 modulus 取模的结果。</summary>
        /// <param name="n">序号。</param>
        /// <param name="modulus">模数，为 0 时退化为 UInt64 回绕版本。</param>
        /// <returns>F(n) mod modulus。</returns>
        [[nodiscard]] static UInt64 ValueMod(UInt32 n, UInt64 modulus) noexcept
        {
            if (modulus == 0) { return Value(n); }
            UInt64 current = 0;
            UInt64 next = 1 % modulus;
            for (Int32 bit = HighestBit(n); bit >= 0; --bit)
            {
                const UInt64 twiceNext = AddMod(next, next, modulus);
                const UInt64 step = SubMod(twiceNext, current, modulus);
                const UInt64 doubled = MulMod(current, step, modulus);
                const UInt64 squares = AddMod(MulMod(current, current, modulus),
                                              MulMod(next, next, modulus), modulus);
                if (((n >> bit) & 1u) != 0)
                {
                    current = squares;
                    next = AddMod(doubled, squares, modulus);
                }
                else
                {
                    current = doubled;
                    next = squares;
                }
            }
            return current;
        }
        /// <summary>判断一个数是否为斐波那契数（2^32 以内）。</summary>
        /// <param name="value">待判断的数。</param>
        /// <returns>是斐波那契数返回 true。</returns>
        [[nodiscard]] static bool IsFibonacci(UInt64 value) noexcept
        {
            if (value > 2971215073ull) { return false; }
            UInt64 previous = 0;
            UInt64 current = 1;
            while (previous < value)
            {
                const UInt64 sum = previous + current;
                previous = current;
                current = sum;
            }
            return previous == value;
        }
    private:
        /// <summary>取输入的最高有效位序号。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序号；0 返回 0。</returns>
        [[nodiscard]] static Int32 HighestBit(UInt32 value) noexcept
        {
            Int32 bit = 0;
            while (value > 1)
            {
                value >>= 1;
                ++bit;
            }
            return bit;
        }
        /// <summary>模加（先减模数避免溢出）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>(left+right) mod modulus。</returns>
        [[nodiscard]] static UInt64 AddMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            if (left >= modulus - right) { return left - (modulus - right); }
            return left + right;
        }
        /// <summary>模减。</summary>
        /// <param name="left">被减数。</param>
        /// <param name="right">减数。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>(left-right) mod modulus。</returns>
        [[nodiscard]] static UInt64 SubMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            return left >= right ? left - right : modulus - (right - left);
        }
        /// <summary>模乘（倍增累加，避免 128 位依赖）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>(left*right) mod modulus。</returns>
        [[nodiscard]] static UInt64 MulMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            UInt64 result = 0;
            left %= modulus;
            while (right != 0)
            {
                if ((right & 1u) != 0) { result = AddMod(result, left, modulus); }
                left = AddMod(left, left, modulus);
                right >>= 1;
            }
            return result;
        }
    };
}

// ---- 合并自 Algorithms/FixedPointMulFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>Q16.16 定点数的乘法、除法与浮点转换。</summary>
    /// <remarks>
    /// 定点值 = 真实值 * 65536，乘法先升到 64 位再右移 16 位，避免中间结果溢出；
    /// 除法先左移 16 位再除，遇到除零返回 0，结果超界时钳到 Int32 边界。
    /// </remarks>
    class FixedPointMul final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FixedPointMul() = delete;
        /// <summary>两个 Q16.16 定点数相乘。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>乘积的 Q16.16 表示，向负无穷取整。</returns>
        [[nodiscard]] static Int32 Mul(Int32 left, Int32 right) noexcept
        {
            const Int64 product = static_cast<Int64>(left) * static_cast<Int64>(right);
            return Clamp(product >> 16);
        }
        /// <summary>两个 Q16.16 定点数相除。</summary>
        /// <param name="left">被除数。</param>
        /// <param name="right">除数，为 0 时返回 0。</param>
        /// <returns>商的 Q16.16 表示，向零截断。</returns>
        [[nodiscard]] static Int32 Div(Int32 left, Int32 right) noexcept
        {
            if (right == 0) { return 0; }
            const Int64 scaled = static_cast<Int64>(left) << 16;
            return Clamp(scaled / static_cast<Int64>(right));
        }
        /// <summary>把 Q16.16 定点值还原成浮点数。</summary>
        /// <param name="value">定点值。</param>
        /// <returns>对应的浮点数值。</returns>
        [[nodiscard]] static Float32 ToFloat(Int32 value) noexcept
        {
            return static_cast<Float32>(value) / 65536.0f;
        }
    private:
        static Int32 Clamp(Int64 value) noexcept
        {
            if (value > 2147483647LL) { return 2147483647; }
            if (value < -2147483647LL - 1) { return -2147483647 - 1; }
            return static_cast<Int32>(value);
        }
    };
}

// ---- 合并自 Algorithms/Fletcher16Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>Fletcher-16 校验和：两组模 255 累加和拼成一个 16 位值。</summary>
    /// <remarks>
    /// 低字节是字节和、高字节是"字节和的累加和"，两者都以 255 为模，
    /// 因为 255 不是 2 的幂，所以单比特错误、字节调序都必然被检出；
    /// 累加过程用"减法代替取模"，每步只需一次比较与一次减法。
    /// </remarks>
    class Fletcher16Ops final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fletcher16Ops() = delete;
        /// <summary>计算一段数据的 Fletcher-16 校验和。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static UInt32 Compute(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            return Update(0, data, count);
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="checksum">上一段的校验和，首次调用传 0。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 checksum, const Byte* data,
                                           SizeType count) noexcept
        {
            if (data == nullptr) { return checksum & 0xFFFFu; }
            UInt32 sum1 = checksum & 0xFFu;
            UInt32 sum2 = (checksum >> 8) & 0xFFu;
            for (SizeType index = 0; index < count; ++index)
            {
                sum1 += data[index];
                if (sum1 >= 255u) { sum1 -= 255u; }
                sum2 += sum1;
                if (sum2 >= 255u) { sum2 -= 255u; }
            }
            return (sum2 << 8) | sum1;
        }
        /// <summary>把两段连续数据的校验和合并成一个。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>两段拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            const UInt64 sum1 = (first & 0xFFu) + (second & 0xFFu);
            const UInt64 term = secondLength % 255u;
            const UInt64 sum2 = ((first >> 8) & 0xFFu) + ((second >> 8) & 0xFFu) +
                                term * (first & 0xFFu);
            return static_cast<UInt32>(((sum2 % 255u) << 8) | (sum1 % 255u));
        }
    };
}

// ---- 合并自 Algorithms/Fletcher32Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>Fletcher-32 校验和：两组模 65535 累加和拼成一个 32 位值。</summary>
    /// <remarks>
    /// 结构与 Fletcher-16 相同，只是模数换成 65535、半字宽度换成 16 位；
    /// 单步被加数最多 65534 + 255，仍在 32 位范围内，因此不必升到 64 位，
    /// 只有 Combine 里乘长度时用 64 位接一下。
    /// </remarks>
    class Fletcher32Ops final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fletcher32Ops() = delete;
        /// <summary>计算一段数据的 Fletcher-32 校验和。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static UInt32 Compute(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            return Update(0, data, count);
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="checksum">上一段的校验和，首次调用传 0。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 checksum, const Byte* data,
                                           SizeType count) noexcept
        {
            if (data == nullptr) { return checksum; }
            UInt32 sum1 = checksum & 0xFFFFu;
            UInt32 sum2 = (checksum >> 16) & 0xFFFFu;
            sum1 %= 65535u;
            sum2 %= 65535u;
            for (SizeType index = 0; index < count; ++index)
            {
                sum1 += data[index];
                if (sum1 >= 65535u) { sum1 -= 65535u; }
                sum2 += sum1;
                if (sum2 >= 65535u) { sum2 -= 65535u; }
            }
            return (sum2 << 16) | sum1;
        }
        /// <summary>把两段连续数据的校验和合并成一个。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>两段拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            const UInt64 sum1 = (first & 0xFFFFu) + (second & 0xFFFFu);
            const UInt64 term = secondLength % 65535u;
            const UInt64 sum2 = ((first >> 16) & 0xFFFFu) + ((second >> 16) & 0xFFFFu) +
                                term * (first & 0xFFFFu);
            return static_cast<UInt32>(((sum2 % 65535u) << 16) | (sum1 % 65535u));
        }
    };
}

// ---- 合并自 Algorithms/GatherIndicesFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按索引表把源数组的元素收集到目标数组。</summary>
    /// <remarks>
    /// 越界索引被跳过而不是钳位，返回值告诉调用方实际写入多少个元素，
    /// 因此目标数组不会出现来源不明的猜测值。收集过程只读源数组，
    /// 目标可以与源重叠（写指针不超过读指针的用法下最安全）。
    /// </remarks>
    class GatherIndices final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GatherIndices() = delete;
        /// <summary>按索引表收集元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceCount">源数组元素个数，用于越界检查。</param>
        /// <param name="indices">索引表。</param>
        /// <param name="count">索引个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType Gather(Int32* destination, const Int32* source, SizeType sourceCount,
                               const SizeType* indices, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || indices == nullptr) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = indices[index];
                if (position >= sourceCount) { continue; }
                destination[write] = source[position];
                ++write;
            }
            return write;
        }
        /// <summary>按固定步长收集元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceCount">源数组元素个数，用于越界检查。</param>
        /// <param name="stride">步长，必须大于 0。</param>
        /// <param name="count">要收集的个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType GatherStrided(Int32* destination, const Int32* source, SizeType sourceCount,
                                      SizeType stride, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || stride == 0) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = index * stride;
                if (position >= sourceCount) { break; }
                destination[write] = source[position];
                ++write;
            }
            return write;
        }
        /// <summary>取索引表中的最大下标，顺带做越界检查。</summary>
        /// <param name="indices">索引表。</param>
        /// <param name="count">索引个数。</param>
        /// <param name="limit">合法下标的开区间上界，即源数组长度。</param>
        /// <returns>最大下标；空表或存在越界下标时返回 limit 作为哨兵。</returns>
        [[nodiscard]] static SizeType MaxIndexChecked(const SizeType* indices, SizeType count,
                                                      SizeType limit) noexcept
        {
            if (indices == nullptr || count == 0) { return limit; }
            SizeType largest = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (indices[index] >= limit) { return limit; }
                if (indices[index] > largest) { largest = indices[index]; }
            }
            return largest;
        }
    };
}

// ---- 合并自 Algorithms/GcdBulkFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>批量最大公约数与最小公倍数。</summary>
    /// <remarks>
    /// 单次 GCD 用二进制算法（移位 + 减法），只做加减与移位，
    /// 不触发除法；批量求 GCD 时把结果不断与新元素归约，
    /// 一旦降到 1 就可以立即结束整个扫描。
    /// </remarks>
    class GcdBulk final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GcdBulk() = delete;
        /// <summary>二进制最大公约数。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>最大公约数。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            if (left == 0) { return right; }
            if (right == 0) { return left; }
            Int32 shift = 0;
            while (((left | right) & 1ull) == 0)
            {
                left >>= 1;
                right >>= 1;
                ++shift;
            }
            while ((left & 1ull) == 0) { left >>= 1; }
            while (right != 0)
            {
                while ((right & 1ull) == 0) { right >>= 1; }
                if (left > right)
                {
                    const UInt64 swap = left;
                    left = right;
                    right = swap;
                }
                right -= left;
            }
            return left << shift;
        }
        /// <summary>最小公倍数（先除后乘，避免溢出）。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>最小公倍数；任一为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 Lcm(UInt64 left, UInt64 right) noexcept
        {
            if (left == 0 || right == 0) { return 0; }
            return (left / Gcd(left, right)) * right;
        }
        /// <summary>求数组中所有元素的最大公约数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大公约数；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 GcdOfArray(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            UInt64 result = values[0];
            for (SizeType index = 1; index < count && result != 1; ++index)
            {
                result = Gcd(result, values[index]);
            }
            return result;
        }
        /// <summary>统计数组中与给定值互素的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">参照值。</param>
        /// <returns>互素元素个数。</returns>
        [[nodiscard]] static SizeType CountCoprime(const UInt64* values, SizeType count,
                                                   UInt64 value) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += Gcd(values[index], value) == 1 ? 1u : 0u;
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/GoertzelFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用二阶递推求单个频点的能量。</summary>
    /// <remarks>
    /// 每个样本只需一次乘加，成本与点数线性相关，适合沿时间轴扫一条频带。
    /// 输入为 16 位定点样本，结果按原始整数幅度给出：满量程正弦的幅值约为
    /// 峰值幅度乘以点数的一半，归一化版本再除以这个上限。
    /// </remarks>
    class Goertzel final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Goertzel() = delete;
        /// <summary>求目标频点的幅值。</summary>
        /// <param name="samples">16 位定点样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="frequency">目标频率，单位与采样率一致。</param>
        /// <param name="sampleRate">采样率，须为正。</param>
        /// <returns>该频点的模；无效输入返回 0。</returns>
        [[nodiscard]] static Float64 Magnitude(const Int16* samples, SizeType count,
                                               Float64 frequency, Float64 sampleRate) noexcept
        {
            const Float64 power = Power(samples, count, frequency, sampleRate);
            return power > 0.0 ? std::sqrt(power) : 0.0;
        }
        /// <summary>求目标频点的功率（模的平方）。</summary>
        /// <param name="samples">16 位定点样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="frequency">目标频率，单位与采样率一致。</param>
        /// <param name="sampleRate">采样率，须为正。</param>
        /// <returns>该频点的功率；无效输入返回 0。</returns>
        [[nodiscard]] static Float64 Power(const Int16* samples, SizeType count,
                                           Float64 frequency, Float64 sampleRate) noexcept
        {
            if (samples == nullptr || count == 0 || !(sampleRate > 0.0)) { return 0.0; }
            const Float64 omega = 6.283185307179586 * frequency / sampleRate;
            const Float64 coefficient = 2.0 * std::cos(omega);
            Float64 previous = 0.0;
            Float64 previousPrevious = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 current = static_cast<Float64>(samples[index]) +
                                        coefficient * previous - previousPrevious;
                previousPrevious = previous;
                previous = current;
            }
            const Float64 power = previous * previous + previousPrevious * previousPrevious -
                                  coefficient * previous * previousPrevious;
            return power > 0.0 ? power : 0.0;
        }
        /// <summary>满量程归一化幅值。</summary>
        /// <param name="samples">16 位定点样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="frequency">目标频率，单位与采样率一致。</param>
        /// <param name="sampleRate">采样率，须为正。</param>
        /// <returns>归一化幅值，满量程正弦约为 1。</returns>
        [[nodiscard]] static Float64 Normalized(const Int16* samples, SizeType count,
                                                Float64 frequency,
                                                Float64 sampleRate) noexcept
        {
            if (count == 0) { return 0.0; }
            const Float64 magnitude = Magnitude(samples, count, frequency, sampleRate);
            return 2.0 * magnitude / (static_cast<Float64>(count) * 32768.0);
        }
    };
}

// ---- 合并自 Algorithms/GrayDecodeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>格雷码还原成二进制整数。</summary>
    /// <remarks>
    /// 反复把自身右移若干位再异或回去，位移量按 1、2、4、8… 递增，
    /// 五次（32 位）/ 六次（64 位）之后每一位都叠加了高位的影响，
    /// 即得到原始二进制值，无需查表。
    /// </remarks>
    class GrayDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GrayDecode() = delete;
        /// <summary>把 32 位格雷码解码成二进制数。</summary>
        /// <param name="gray">格雷码。</param>
        /// <returns>原始二进制数值。</returns>
        [[nodiscard]] static UInt32 Decode(UInt32 gray) noexcept
        {
            UInt32 value = gray;
            for (UInt32 shift = 1; shift < 32; shift <<= 1)
            {
                value ^= value >> shift;
            }
            return value;
        }
        /// <summary>批量解码。</summary>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="source">输入的格雷码数组，长度不小于 count。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType DecodeArray(UInt32* destination, const UInt32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Decode(source[index]);
            }
            return count;
        }
        /// <summary>把 64 位格雷码解码成二进制数。</summary>
        /// <param name="gray">64 位格雷码。</param>
        /// <returns>原始二进制数值。</returns>
        [[nodiscard]] static UInt64 Decode64(UInt64 gray) noexcept
        {
            UInt64 value = gray;
            for (UInt32 shift = 1; shift < 64; shift <<= 1)
            {
                value ^= value >> shift;
            }
            return value;
        }
    };
}

// ---- 合并自 Algorithms/GrayEncodeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>二进制整数转格雷码。</summary>
    /// <remarks>
    /// 格雷码等于"原值异或其右移一位"，相邻整数只差一位，
    /// 便于跨时钟域采样与旋转编码器读数，全程单条表达式无分支。
    /// 结果与 GrayDecode 互为逆运算，往返变换可以无损还原原值；
    /// 64 位版本使用同样的位移量，只是把宽度换成 64。
    /// </remarks>
    class GrayEncode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GrayEncode() = delete;
        /// <summary>把 32 位二进制数编码成格雷码。</summary>
        /// <param name="value">二进制数值。</param>
        /// <returns>对应的格雷码。</returns>
        [[nodiscard]] static UInt32 Encode(UInt32 value) noexcept
        {
            return value ^ (value >> 1);
        }
        /// <summary>批量编码成格雷码。</summary>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="source">输入数组，长度不小于 count。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType EncodeArray(UInt32* destination, const UInt32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Encode(source[index]);
            }
            return count;
        }
        /// <summary>把 64 位二进制数编码成格雷码。</summary>
        /// <param name="value">二进制数值。</param>
        /// <returns>对应的 64 位格雷码。</returns>
        [[nodiscard]] static UInt64 Encode64(UInt64 value) noexcept
        {
            return value ^ (value >> 1);
        }
    };
}

// ---- 合并自 Algorithms/HammingDistanceFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>统计两组等长数据的汉明距离。</summary>
    /// <remarks>
    /// 逐单元异或后统计置位个数，因此长度比较短的序列也能安全调用；
    /// 两个指针任一为空时返回 0，而不是抛异常，便于做流式校验。
    /// </remarks>
    class HammingDistance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HammingDistance() = delete;
        /// <summary>统计两个字节序列之间不同的位数。</summary>
        /// <param name="first">第一组数据。</param>
        /// <param name="second">第二组数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>不同位的个数；指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType Bytes(const Byte* first, const Byte* second,
                                           SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            SizeType distance = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt64 mixed = static_cast<UInt64>(first[index] ^ second[index]);
                distance += static_cast<SizeType>(Bits(mixed));
            }
            return distance;
        }
        /// <summary>统计两个 64 位字序列之间不同的位数。</summary>
        /// <param name="first">第一组数据。</param>
        /// <param name="second">第二组数据。</param>
        /// <param name="count">字的个数。</param>
        /// <returns>不同位的个数；指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType Words(const UInt64* first, const UInt64* second,
                                            SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            SizeType distance = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                distance += static_cast<SizeType>(Bits(first[index] ^ second[index]));
            }
            return distance;
        }
        /// <summary>统计两个字节序列之间取值不同的字节个数。</summary>
        /// <param name="first">第一组数据。</param>
        /// <param name="second">第二组数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>不同字节的个数；指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType CountDiffering(const Byte* first, const Byte* second,
                                                     SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            SizeType differing = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (first[index] != second[index]) { ++differing; }
            }
            return differing;
        }
    private:
        static int Bits(UInt64 value) noexcept
        {
            int count = 0;
            while (value != 0)
            {
                value &= value - 1;
                ++count;
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/HammingSetFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按 64 位字数组计算位集的汉明距离与基数。</summary>
    /// <remarks>
    /// 异或后数置位就是汉明距离，每字一次异或加一次计数，与位数线性相关。
    /// CountBits 给出单个位集的基数，Normalized 把距离除以总位数，
    /// 便于在不同长度的位集之间横向比较。
    /// </remarks>
    class HammingSet final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HammingSet() = delete;
        /// <summary>求两个位集的汉明距离。</summary>
        /// <param name="left">左位集，按 64 位字存放。</param>
        /// <param name="right">右位集，按 64 位字存放。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>不同位的个数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Apply(const UInt64* left, const UInt64* right,
                                           SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(left[index] ^
                                                                       right[index]));
            }
            return total;
        }
        /// <summary>统计位集里置位的个数。</summary>
        /// <param name="words">位集，按 64 位字存放。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>置位个数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType CountBits(const UInt64* words, SizeType wordCount) noexcept
        {
            if (words == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(words[index]));
            }
            return total;
        }
        /// <summary>求归一化后的汉明距离。</summary>
        /// <param name="left">左位集。</param>
        /// <param name="right">右位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>距离除以总位数，取值 [0, 1]；字数为 0 时返回 0。</returns>
        [[nodiscard]] static Float32 Normalized(const UInt64* left, const UInt64* right,
                                               SizeType wordCount) noexcept
        {
            if (wordCount == 0) { return 0.0f; }
            const SizeType bits = wordCount * 64;
            if (bits == 0) { return 0.0f; }
            const SizeType distance = Apply(left, right, wordCount);
            return static_cast<Float32>(distance) / static_cast<Float32>(bits);
        }
    };
}

// ---- 合并自 Algorithms/HashBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按 64 位字分块的混合哈希。</summary>
    /// <remarks>
    /// 每块做一次乘法混合再累积，末尾用 splitmix64 的收尾函数打散高位，
    /// 使得仅低几位不同的输入也能分布到整个 64 位空间；
    /// 相比逐字节 FNV，长块的指令数少四倍以上，适合做去重与分桶的键。
    /// </remarks>
    class HashBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HashBlocks() = delete;
        /// <summary>对字节块求哈希。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashBytes(const Byte* data, SizeType count,
                                              UInt64 seed = 0) noexcept
        {
            UInt64 hash = 0x9E3779B97F4A7C15ull ^ seed;
            SizeType index = 0;
            for (; index + 8 <= count; index += 8)
            {
                UInt64 word = 0;
                for (SizeType offset = 0; offset < 8; ++offset)
                {
                    word |= static_cast<UInt64>(data[index + offset]) << (offset * 8);
                }
                hash = (hash ^ word) * 0x100000001B3ull;
                hash ^= hash >> 29;
            }
            for (; index < count; ++index)
            {
                hash = (hash ^ static_cast<UInt64>(data[index])) * 0x100000001B3ull;
            }
            return Finalize(hash);
        }
        /// <summary>对 32 位整数数组求哈希。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashInt32(const Int32* values, SizeType count,
                                              UInt64 seed = 0) noexcept
        {
            UInt64 hash = 0x9E3779B97F4A7C15ull ^ seed;
            if (values == nullptr) { return Finalize(hash); }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt64 word = static_cast<UInt64>(static_cast<UInt32>(values[index]));
                hash = (hash ^ word) * 0x100000001B3ull;
                hash ^= hash >> 29;
            }
            return Finalize(hash);
        }
        /// <summary>把一个值混入已有哈希。</summary>
        /// <param name="hash">当前哈希。</param>
        /// <param name="value">待混入的值。</param>
        /// <returns>新的哈希值。</returns>
        [[nodiscard]] static UInt64 Combine(UInt64 hash, UInt64 value) noexcept
        {
            UInt64 mixed = hash ^ (value + 0x9E3779B97F4A7C15ull + (hash << 6) + (hash >> 2));
            mixed ^= mixed >> 30;
            mixed *= 0xBF58476D1CE4E5B9ull;
            mixed ^= mixed >> 27;
            return mixed;
        }
        /// <summary>收尾打散（splitmix64 的 finalizer）。</summary>
        /// <param name="hash">中间哈希。</param>
        /// <returns>打散后的哈希。</returns>
        [[nodiscard]] static UInt64 Finalize(UInt64 hash) noexcept
        {
            hash ^= hash >> 30;
            hash *= 0xBF58476D1CE4E5B9ull;
            hash ^= hash >> 27;
            hash *= 0x94D049BB133111EBull;
            hash ^= hash >> 31;
            return hash;
        }
    };
}

// ---- 合并自 Algorithms/HeapifyFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>大顶堆的建堆、入堆与出堆。</summary>
    /// <remarks>
    /// 建堆从最后一个非叶结点往前做下沉，总代价是 O(n) 而不是逐个入堆的 O(n log n)；
    /// 下沉时先比较两个子结点再决定是否交换，每层最多一次数据搬移。
    /// 入堆自上而下两分找位置，再一次性上移，避免逐层交换。
    /// </remarks>
    class Heapify final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Heapify() = delete;
        /// <summary>就地建大顶堆。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>堆中元素个数。</returns>
        static SizeType Build(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return count; }
            for (SizeType root = count / 2; root > 0; --root)
            {
                SiftDown(values, count, root - 1);
            }
            return count;
        }
        /// <summary>向大顶堆中压入一个元素。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">当前元素个数，成功时加一。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待压入值。</param>
        /// <returns>压入成功返回 true。</returns>
        static bool Push(Int32* values, SizeType& count, SizeType capacity,
                         Int32 value) noexcept
        {
            if (values == nullptr || count >= capacity) { return false; }
            SizeType position = count;
            while (position > 0)
            {
                const SizeType parent = (position - 1) / 2;
                if (values[parent] >= value) { break; }
                values[position] = values[parent];
                position = parent;
            }
            values[position] = value;
            ++count;
            return true;
        }
        /// <summary>弹出堆顶元素。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">当前元素个数，成功时减一。</param>
        /// <param name="result">输出堆顶值。</param>
        /// <returns>堆非空返回 true。</returns>
        static bool Pop(Int32* values, SizeType& count, Int32& result) noexcept
        {
            if (values == nullptr || count == 0) { return false; }
            result = values[0];
            --count;
            if (count > 0)
            {
                values[0] = values[count];
                SiftDown(values, count, 0);
            }
            return true;
        }
        /// <summary>检查数组是否满足大顶堆性质。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[(index - 1) / 2] < values[index]) { return false; }
            }
            return true;
        }
    private:
        /// <summary>把 root 处元素下沉到合适位置。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="root">下沉起点。</param>
        static void SiftDown(Int32* values, SizeType count, SizeType root) noexcept
        {
            const Int32 value = values[root];
            SizeType position = root;
            while (true)
            {
                SizeType child = position * 2 + 1;
                if (child >= count) { break; }
                if (child + 1 < count && values[child + 1] > values[child]) { ++child; }
                if (values[child] <= value) { break; }
                values[position] = values[child];
                position = child;
            }
            values[position] = value;
        }
    };
}

// ---- 合并自 Algorithms/HistogramCdfFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>8 位直方图的累积分布与均衡查找表。</summary>
    /// <remarks>
    /// 三个步骤都以调用方提供的 256 槽数组为输入输出，本类不持有状态也不分配；
    /// 累积分布采用含当前槽的前缀和，因此最后一项等于总样本数。
    /// </remarks>
    class HistogramCdf final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramCdf() = delete;
        /// <summary>统计直方图（先清零 256 槽）。</summary>
        /// <param name="values">8 位样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="histogram">256 槽直方图输出。</param>
        /// <returns>统计的样本个数。</returns>
        static SizeType Build(const Byte* values, SizeType count, UInt32* histogram) noexcept
        {
            if (histogram == nullptr) { return 0; }
            for (SizeType bin = 0; bin < 256; ++bin) { histogram[bin] = 0; }
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { ++histogram[values[index]]; }
            return count;
        }
        /// <summary>由直方图求累积分布。</summary>
        /// <param name="histogram">256 槽直方图。</param>
        /// <param name="cdf">256 槽累积分布输出。</param>
        /// <returns>累积总量（等于样本总数）。</returns>
        static UInt32 Cdf256(const UInt32* histogram, UInt32* cdf) noexcept
        {
            if (cdf == nullptr) { return 0; }
            if (histogram == nullptr)
            {
                for (SizeType bin = 0; bin < 256; ++bin) { cdf[bin] = 0; }
                return 0;
            }
            UInt32 running = 0;
            for (SizeType bin = 0; bin < 256; ++bin)
            {
                running += histogram[bin];
                cdf[bin] = running;
            }
            return running;
        }
        /// <summary>由累积分布生成均衡查找表。</summary>
        /// <param name="cdf">256 槽累积分布。</param>
        /// <param name="total">累积总量，为 0 时输出全 0 表。</param>
        /// <param name="map">256 槽查找表输出。</param>
        /// <returns>写入的槽数。</returns>
        static SizeType EqualizeMap(const UInt32* cdf, UInt32 total, Byte* map) noexcept
        {
            if (map == nullptr) { return 0; }
            if (cdf == nullptr || total == 0)
            {
                for (SizeType bin = 0; bin < 256; ++bin) { map[bin] = 0; }
                return 0;
            }
            for (SizeType bin = 0; bin < 256; ++bin)
            {
                const UInt64 scaled = static_cast<UInt64>(cdf[bin]) * 255u + total / 2u;
                const UInt64 level = scaled / total;
                map[bin] = static_cast<Byte>(level > 255u ? 255u : level);
            }
            return 256;
        }
    };
}

// ---- 合并自 Algorithms/Interleave2Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把两路同长序列交织成一个交错序列。</summary>
    /// <remarks>
    /// 交错结果的布局是"先第一路、再第二路"逐个交替，即下标 2i 来自第一路、
    /// 2i+1 来自第二路，与常见的双声道 PCM 排布一致。
    /// 长度由两路的元素个数决定，因此 CheckLength 只做一次乘法校验，
    /// 不会因为长度不匹配而写入越界。
    /// </remarks>
    class Interleave2 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Interleave2() = delete;
        /// <summary>把两路序列交织写入目标数组。</summary>
        /// <param name="destination">目标数组，长度不小于 2 * count。</param>
        /// <param name="first">第一路源数组（落到偶数下标）。</param>
        /// <param name="second">第二路源数组（落到奇数下标）。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* first, const Int32* second,
                              SizeType count) noexcept
        {
            if (destination == nullptr || first == nullptr || second == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[2 * index] = first[index];
                destination[2 * index + 1] = second[index];
            }
            return 2 * count;
        }
        /// <summary>把交错序列拆回两路。</summary>
        /// <param name="first">第一路目标数组。</param>
        /// <param name="second">第二路目标数组。</param>
        /// <param name="source">交错源数组。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>每路写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Deinterleave(Int32* first, Int32* second, const Int32* source,
                                     SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                first[index] = source[2 * index];
                second[index] = source[2 * index + 1];
            }
            return count;
        }
        /// <summary>校验交错序列长度与单路长度是否匹配。</summary>
        /// <param name="interleavedLength">交错序列的元素个数。</param>
        /// <param name="perChannelLength">单路的元素个数。</param>
        /// <returns>恰好为 2 倍时返回 true；单路长度为 0 返回 false。</returns>
        [[nodiscard]] static bool CheckLength(SizeType interleavedLength,
                                              SizeType perChannelLength) noexcept
        {
            if (perChannelLength == 0) { return false; }
            return interleavedLength == 2 * perChannelLength;
        }
    };
}

// ---- 合并自 Algorithms/InterleaveChannelsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把分离声道的样本交织成一帧挨一帧的布局。</summary>
    /// <remarks>
    /// 输出顺序为帧优先：同一帧的所有声道相邻，这是绝大多数音频设备要求的
    /// 交织格式。任一通道指针为空时整体放弃写入，避免只写一半造成的错位。
    /// </remarks>
    class InterleaveChannels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InterleaveChannels() = delete;
        /// <summary>交织全部分帧。</summary>
        /// <param name="destination">目标数组，长度不小于 channelCount * frameCount。</param>
        /// <param name="channels">各声道起始指针数组，长度不小于 channelCount。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="frameCount">每声道帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Interleave(Float32* destination, const Float32* const* channels,
                                   SizeType channelCount, SizeType frameCount) noexcept
        {
            if (destination == nullptr || channels == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType written = 0;
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    destination[written] = channels[channel][frame];
                    ++written;
                }
            }
            return written;
        }
        /// <summary>双声道交织。</summary>
        /// <param name="destination">目标数组，长度不小于 2 * frameCount。</param>
        /// <param name="left">左声道。</param>
        /// <param name="right">右声道。</param>
        /// <param name="frameCount">帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Stereo(Float32* destination, const Float32* left, const Float32* right,
                               SizeType frameCount) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                destination[2 * frame] = left[frame];
                destination[2 * frame + 1] = right[frame];
            }
            return 2 * frameCount;
        }
        /// <summary>只交织一段帧区间（便于分块处理）。</summary>
        /// <param name="destination">目标数组，长度不小于 channelCount * frameCount。</param>
        /// <param name="channels">各声道起始指针数组。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="firstFrame">本块起始帧下标。</param>
        /// <param name="frameCount">本块帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Block(Float32* destination, const Float32* const* channels,
                              SizeType channelCount, SizeType firstFrame,
                              SizeType frameCount) noexcept
        {
            if (destination == nullptr || channels == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType written = 0;
            for (SizeType offset = 0; offset < frameCount; ++offset)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    destination[written] = channels[channel][firstFrame + offset];
                    ++written;
                }
            }
            return written;
        }
    };
}

// ---- 合并自 Algorithms/JaccardBitsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按 64 位字数组计算两个位集的 Jaccard 系数。</summary>
    /// <remarks>
    /// 交集与并集都只需要一次按位运算加一次置位计数，
    /// 因此三趟扫描可以合并成同一套循环，比逐位比较快一个数量级。
    /// 并集为空（两个集合都空）时视为完全相同，返回 1。
    /// </remarks>
    class JaccardBits final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JaccardBits() = delete;
        /// <summary>求两个位集的 Jaccard 系数。</summary>
        /// <param name="left">左位集，按 64 位字存放。</param>
        /// <param name="right">右位集，按 64 位字存放。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>交集与并集的大小之比；并集为空时按完全相同返回 1，参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Apply(const UInt64* left, const UInt64* right,
                                          SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr || wordCount == 0) { return 0.0f; }
            const SizeType common = Intersection(left, right, wordCount);
            const SizeType combined = Union(left, right, wordCount);
            if (combined == 0) { return 1.0f; }
            return static_cast<Float32>(common) / static_cast<Float32>(combined);
        }
        /// <summary>统计两个位集交集里置位的个数。</summary>
        /// <param name="left">左位集。</param>
        /// <param name="right">右位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>交集基数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Intersection(const UInt64* left, const UInt64* right,
                                                  SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(left[index] &
                                                                       right[index]));
            }
            return total;
        }
        /// <summary>统计两个位集并集里置位的个数。</summary>
        /// <param name="left">左位集。</param>
        /// <param name="right">右位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>并集基数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Union(const UInt64* left, const UInt64* right,
                                            SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(left[index] |
                                                                       right[index]));
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/LinearToDbFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>线性幅度与分贝（20 * log10）互转。</summary>
    /// <remarks>
    /// 幅度取绝对值后再求对数，因此负相位信号也能得到同样读数；
    /// 送到对数之前先夹到一个极小正数，避免 log(0) 得到负无穷。
    /// </remarks>
    class LinearToDb final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LinearToDb() = delete;
        /// <summary>线性幅度转分贝。</summary>
        /// <param name="linear">线性幅度。</param>
        /// <returns>分贝值；输入为 0 时返回 -120。</returns>
        [[nodiscard]] static Float32 ToDb(Float32 linear) noexcept
        {
            const Float64 magnitude = linear < 0.0f ? -static_cast<Float64>(linear)
                                                    : static_cast<Float64>(linear);
            const Float64 clamped = magnitude < Silence ? Silence : magnitude;
            return static_cast<Float32>(20.0 * std::log10(clamped));
        }
        /// <summary>分贝转线性幅度。</summary>
        /// <param name="decibels">分贝值。</param>
        /// <returns>线性幅度。</returns>
        [[nodiscard]] static Float32 FromDb(Float32 decibels) noexcept
        {
            return static_cast<Float32>(std::pow(10.0, static_cast<Float64>(decibels) / 20.0));
        }
        /// <summary>批量线性幅度转分贝。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType ToDbArray(Float32* destination, const Float32* source,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = ToDb(source[index]);
            }
            return count;
        }
    private:
        /// <summary>静音下限，对应 -120 dB。</summary>
        static constexpr Float64 Silence = 1e-6;
    };
}

// ---- 合并自 Algorithms/Log2FloorFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>整数二进制对数（向下/向上取整）。</summary>
    class Log2Floor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Log2Floor() = delete;
        /// <summary>floor(log2(value))。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0-63；输入为 0 时返回 -1。</returns>
        [[nodiscard]] static Int32 Floor(UInt64 value) noexcept
        {
            if (value == 0) { return -1; }
            Int32 exponent = 0;
            if ((value >> 32) != 0) { exponent += 32; value >>= 32; }
            if ((value >> 16) != 0) { exponent += 16; value >>= 16; }
            if ((value >> 8) != 0) { exponent += 8; value >>= 8; }
            if ((value >> 4) != 0) { exponent += 4; value >>= 4; }
            if ((value >> 2) != 0) { exponent += 2; value >>= 2; }
            if ((value >> 1) != 0) { exponent += 1; }
            return exponent;
        }
        /// <summary>ceil(log2(value))。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0-64；输入为 0 时返回 -1。</returns>
        [[nodiscard]] static Int32 Ceil(UInt64 value) noexcept
        {
            if (value == 0) { return -1; }
            const Int32 floorValue = Floor(value);
            if (value == (static_cast<UInt64>(1) << floorValue)) { return floorValue; }
            return floorValue + 1;
        }
        /// <summary>求能够容纳 value 个元素的最少位数。</summary>
        /// <param name="value">元素个数。</param>
        /// <returns>0 返回 1，其余为 ceil(log2(value + 1))。</returns>
        [[nodiscard]] static Int32 BitsForCount(UInt64 value) noexcept
        {
            if (value == 0) { return 1; }
            return Ceil(value + 1);
        }
        /// <summary>判断是否为 2 的整数次幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>是 2 的幂返回 true（0 返回 false）。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(UInt64 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }
    };
}

// ---- 合并自 Algorithms/LowerBoundExFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>非降序数组上的下界查找。</summary>
    /// <remarks>
    /// 下界结果是"第一个大于等于目标"的下标，因此它同时就是小于目标的
    /// 元素个数，CountLess 直接复用同一套收敛过程。
    /// 带提示版本先用 hint 剪掉一半搜索区间，适合上一次查找位置的续查。
    /// </remarks>
    class LowerBoundEx final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LowerBoundEx() = delete;
        /// <summary>找首个不小于目标的下标。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            return WithHint(data, count, target, 0);
        }
        /// <summary>带提示位置的下界查找。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <param name="start">提示下标，超出范围时被夹到 count。</param>
        /// <returns>下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType WithHint(const Int32* data, SizeType count, Int32 target,
                                               SizeType start) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            const SizeType hint = start < count ? start : count;
            SizeType low = 0;
            SizeType high = count;
            if (hint > 0 && !(data[hint - 1] < target)) { high = hint; }
            else { low = hint; }
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计严格小于目标的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLess(const Int32* data, SizeType count,
                                                Int32 target) noexcept
        {
            return Apply(data, count, target);
        }
    };
}

// ---- 合并自 Algorithms/LumaFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>由红绿蓝三分量求亮度。</summary>
    /// <remarks>
    /// 系数保证三通道取同一值时输出不变，因此灰度图（含 0.5 的中性灰）
    /// 经过本类不会发生偏色；批量版本按调用方缓冲逐元素写出，不做分配。
    /// </remarks>
    class Luma final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Luma() = delete;
        /// <summary>BT.601 亮度。</summary>
        /// <param name="red">红色分量。</param>
        /// <param name="green">绿色分量。</param>
        /// <param name="blue">蓝色分量。</param>
        /// <returns>亮度值。</returns>
        [[nodiscard]] static Float32 Luma601(Float32 red, Float32 green, Float32 blue) noexcept
        {
            return static_cast<Float32>(0.299 * red + 0.587 * green + 0.114 * blue);
        }
        /// <summary>BT.709 亮度。</summary>
        /// <param name="red">红色分量。</param>
        /// <param name="green">绿色分量。</param>
        /// <param name="blue">蓝色分量。</param>
        /// <returns>亮度值。</returns>
        [[nodiscard]] static Float32 Luma709(Float32 red, Float32 green, Float32 blue) noexcept
        {
            return static_cast<Float32>(0.2126 * red + 0.7152 * green + 0.0722 * blue);
        }
        /// <summary>等权平均（不做感知加权）。</summary>
        /// <param name="red">红色分量。</param>
        /// <param name="green">绿色分量。</param>
        /// <param name="blue">蓝色分量。</param>
        /// <returns>三通道算术平均。</returns>
        [[nodiscard]] static Float32 Average(Float32 red, Float32 green, Float32 blue) noexcept
        {
            return static_cast<Float32>((static_cast<Float64>(red) + green + blue) / 3.0);
        }
        /// <summary>批量 BT.601 亮度。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="red">红色平面。</param>
        /// <param name="green">绿色平面。</param>
        /// <param name="blue">蓝色平面。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Luma601Array(Float32* destination, const Float32* red,
                                     const Float32* green, const Float32* blue,
                                     SizeType count) noexcept
        {
            if (destination == nullptr || red == nullptr || green == nullptr || blue == nullptr)
            {
                return 0;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Luma601(red[index], green[index], blue[index]);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/MatrixAddFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的逐元素加法与减法。</summary>
    /// <remarks>
    /// 加减法只关心连续存储，因此统一退化成对 rows * cols 个元素的一维循环，
    /// 不需要二维下标计算；比例加法同时算完两次乘加，少走一遍内存。
    /// </remarks>
    class MatrixAdd final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixAdd() = delete;
        /// <summary>矩阵相加。</summary>
        /// <param name="destination">目标矩阵，长度为 rows * cols。</param>
        /// <param name="left">左矩阵。</param>
        /// <param name="right">右矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Add(Float32* destination, const Float32* left, const Float32* right,
                            SizeType rows, SizeType cols) noexcept
        {
            return AddScaled(destination, left, right, 1.0f, rows * cols);
        }
        /// <summary>比例加：destination = left + right * scale。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="left">左矩阵。</param>
        /// <param name="right">右矩阵。</param>
        /// <param name="scale">比例系数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType AddScaled(Float32* destination, const Float32* left, const Float32* right,
                                  Float32 scale, SizeType count) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = left[index] + right[index] * scale;
            }
            return count;
        }
        /// <summary>矩阵相减。</summary>
        /// <param name="destination">目标矩阵，长度为 rows * cols。</param>
        /// <param name="left">左矩阵。</param>
        /// <param name="right">右矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Sub(Float32* destination, const Float32* left, const Float32* right,
                            SizeType rows, SizeType cols) noexcept
        {
            return AddScaled(destination, left, right, -1.0f, rows * cols);
        }
    };
}

// ---- 合并自 Algorithms/MatrixColSumFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的按列求和与按列均值。</summary>
    /// <remarks>
    /// 行主序下列元素并不相邻，只能逐行把同一列累加进输出数组；
    /// 因此先把输出清零再累加，顺序扫描保证每次只走一遍矩阵。
    /// </remarks>
    class MatrixColSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixColSum() = delete;
        /// <summary>按列求和。</summary>
        /// <param name="destination">每列和的输出数组，长度不小于 cols。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的列数。</returns>
        static SizeType ColSums(Float32* destination, const Float32* matrix, SizeType rows,
                                SizeType cols) noexcept
        {
            if (destination == nullptr || matrix == nullptr) { return 0; }
            for (SizeType col = 0; col < cols; ++col) { destination[col] = 0.0f; }
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType base = row * cols;
                for (SizeType col = 0; col < cols; ++col)
                {
                    destination[col] += matrix[base + col];
                }
            }
            return cols;
        }
        /// <summary>按列求均值。</summary>
        /// <param name="destination">每列均值的输出数组，长度不小于 cols。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的列数；rows 为 0 时写入 0。</returns>
        static SizeType ColMeans(Float32* destination, const Float32* matrix, SizeType rows,
                                 SizeType cols) noexcept
        {
            const SizeType written = ColSums(destination, matrix, rows, cols);
            if (written == 0 || rows == 0) { return written; }
            const Float32 divisor = static_cast<Float32>(rows);
            for (SizeType col = 0; col < written; ++col)
            {
                destination[col] = destination[col] / divisor;
            }
            return written;
        }
        /// <summary>求列和的最大值。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大列和；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 MaxColSum(const Float32* matrix, SizeType rows,
                                               SizeType cols) noexcept
        {
            if (matrix == nullptr || cols == 0) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType col = 0; col < cols; ++col)
            {
                Float64 total = 0.0;
                for (SizeType row = 0; row < rows; ++row)
                {
                    total += matrix[row * cols + col];
                }
                const Float32 sum = static_cast<Float32>(total);
                if (col == 0 || sum > best) { best = sum; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/MatrixNormFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>矩阵的 Frobenius 范数、最大绝对值与就地归一化。</summary>
    /// <remarks>
    /// Frobenius 范数就是所有元素平方和的平方根，累加放在 64 位浮点里，
    /// 宽矩阵也不会因中间和溢出而失真；归一化在零范数时原样返回，避免除零。
    /// </remarks>
    class MatrixNorm final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixNorm() = delete;
        /// <summary>求 Frobenius 范数。</summary>
        /// <param name="values">矩阵元素，按行主序连续存放。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和的平方根；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Frobenius(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                total += value * value;
            }
            return static_cast<Float32>(std::sqrt(total));
        }
        /// <summary>求最大绝对值。</summary>
        /// <param name="values">矩阵元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值最大的元素；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 MaxAbs(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 value = values[index];
                const Float32 magnitude = value < 0.0f ? -value : value;
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
        /// <summary>就地按 Frobenius 范数归一化。</summary>
        /// <param name="values">矩阵元素，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际使用的范数；零范数或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeInPlace(Float32* values, SizeType count) noexcept
        {
            const Float32 norm = Frobenius(values, count);
            if (!(norm > 0.0f)) { return 0.0f; }
            const Float32 inverse = 1.0f / norm;
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = values[index] * inverse;
            }
            return norm;
        }
    };
}

// ---- 合并自 Algorithms/MatrixRowSumFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的按行求和与按行均值。</summary>
    /// <remarks>
    /// 每行元素在内存里是连续的，因此一次线性遍历即可同时推进行下标与列下标；
    /// 累加用 64 位浮点，避免宽矩阵下 Float32 的累积误差。
    /// </remarks>
    class MatrixRowSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixRowSum() = delete;
        /// <summary>按行求和。</summary>
        /// <param name="destination">每行和的输出数组，长度不小于 rows。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的行数。</returns>
        static SizeType RowSums(Float32* destination, const Float32* matrix, SizeType rows,
                                SizeType cols) noexcept
        {
            if (destination == nullptr || matrix == nullptr) { return 0; }
            for (SizeType row = 0; row < rows; ++row)
            {
                Float64 total = 0.0;
                for (SizeType col = 0; col < cols; ++col)
                {
                    total += matrix[row * cols + col];
                }
                destination[row] = static_cast<Float32>(total);
            }
            return rows;
        }
        /// <summary>按行求均值。</summary>
        /// <param name="destination">每行均值的输出数组，长度不小于 rows。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的行数；cols 为 0 时写入 0。</returns>
        static SizeType RowMeans(Float32* destination, const Float32* matrix, SizeType rows,
                                 SizeType cols) noexcept
        {
            const SizeType written = RowSums(destination, matrix, rows, cols);
            if (written == 0 || cols == 0) { return written; }
            const Float32 divisor = static_cast<Float32>(cols);
            for (SizeType row = 0; row < written; ++row)
            {
                destination[row] = destination[row] / divisor;
            }
            return written;
        }
        /// <summary>求行和的最大值。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大行和；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 MaxRowSum(const Float32* matrix, SizeType rows,
                                               SizeType cols) noexcept
        {
            if (matrix == nullptr || rows == 0) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType row = 0; row < rows; ++row)
            {
                Float64 total = 0.0;
                for (SizeType col = 0; col < cols; ++col)
                {
                    total += matrix[row * cols + col];
                }
                const Float32 sum = static_cast<Float32>(total);
                if (row == 0 || sum > best) { best = sum; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/MatrixScaleFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>矩阵逐元素数乘、累加与区间夹取。</summary>
    /// <remarks>
    /// 所有操作都是逐元素的，二维形状对结果没有影响，因此接口只收元素个数；
    /// 就地夹取会统计真正被改写的元素数，便于调用方判断是否需要重传纹理。
    /// </remarks>
    class MatrixScale final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixScale() = delete;
        /// <summary>数乘：destination = source * factor。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="factor">比例系数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Scale(Float32* destination, const Float32* source, Float32 factor,
                              SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = source[index] * factor;
            }
            return count;
        }
        /// <summary>累加数乘：destination += source * factor。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组，可与目标重叠。</param>
        /// <param name="factor">比例系数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被累加的元素个数。</returns>
        static SizeType ScaleAccumulate(Float32* destination, const Float32* source,
                                        Float32 factor, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += source[index] * factor;
            }
            return count;
        }
        /// <summary>就地夹取到 [low, high]。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType ClampInPlace(Float32* values, SizeType count, Float32 low,
                                     Float32 high) noexcept
        {
            if (values == nullptr || !(low <= high)) { return 0; }
            SizeType changed = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 value = values[index];
                if (value < low)
                {
                    values[index] = low;
                    ++changed;
                }
                else if (value > high)
                {
                    values[index] = high;
                    ++changed;
                }
            }
            return changed;
        }
    };
}

// ---- 合并自 Algorithms/MatrixTraceFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的对角线求和。</summary>
    /// <remarks>
    /// 行主序下第 k 个对角元素落在 k * cols + k，直接按这个步进跳跃，
    /// 不必遍历整块矩阵；矩形矩阵只累加 min(rows, cols) 个元素。
    /// </remarks>
    class MatrixTrace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixTrace() = delete;
        /// <summary>求方阵的迹。</summary>
        /// <param name="matrix">行主序方阵，长度为 order * order。</param>
        /// <param name="order">方阵阶数。</param>
        /// <returns>主对角线元素之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float64 Trace(const Float64* matrix, SizeType order) noexcept
        {
            return TraceRect(matrix, order, order);
        }
        /// <summary>求矩形矩阵主对角线之和。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>主对角线元素之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float64 TraceRect(const Float64* matrix, SizeType rows,
                                               SizeType cols) noexcept
        {
            return DiagonalSum(matrix, rows, cols, 0);
        }
        /// <summary>求指定偏移对角线之和。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="offset">列偏移，正数向右、负数向下。</param>
        /// <returns>该对角线元素之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float64 DiagonalSum(const Float64* matrix, SizeType rows,
                                                 SizeType cols, Int32 offset) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0) { return 0.0; }
            SizeType row = 0;
            SizeType col = 0;
            if (offset >= 0)
            {
                col = static_cast<SizeType>(offset);
            }
            else
            {
                row = static_cast<SizeType>(-static_cast<Int64>(offset));
            }
            Float64 total = 0.0;
            while (row < rows && col < cols)
            {
                total += matrix[row * cols + col];
                ++row;
                ++col;
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/Median3Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求三个数（或数组前三个元素）的中值。</summary>
    /// <remarks>
    /// 中值只用两次比较就能定出，不需要排序：先比较前两个确定较小者，
    /// 再用第三个数与两者比较，夹在中间的那个就是中值。
    /// 因此排序网络、抗锯齿采样、边界钳位这类"取三者居中值"的场景
    /// 不会付出完整排序的代价。
    /// </remarks>
    class Median3 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Median3() = delete;
        /// <summary>求三个数的中值。</summary>
        /// <param name="first">第一个数。</param>
        /// <param name="second">第二个数。</param>
        /// <param name="third">第三个数。</param>
        /// <returns>三者按大小排序后位于中间的那个。</returns>
        [[nodiscard]] static Int32 Of(Int32 first, Int32 second, Int32 third) noexcept
        {
            if (first > second)
            {
                const Int32 temp = first;
                first = second;
                second = temp;
            }
            if (second > third)
            {
                second = third;
                if (first > second) { second = first; }
            }
            return second;
        }
        /// <summary>求数组前三个元素的中值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>中值；count 为 2 取较小者，为 1 取该元素，为 0 返回 0。</returns>
        [[nodiscard]] static Int32 OfArray(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            if (count == 1) { return values[0]; }
            if (count == 2) { return values[0] < values[1] ? values[0] : values[1]; }
            return Of(values[0], values[1], values[2]);
        }
        /// <summary>求数组前三个元素中中值所在的下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>中值下标；不足三个元素时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Median3Index(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 3) { return InvalidIndex; }
            const Int32 middle = Of(values[0], values[1], values[2]);
            if (values[0] == middle) { return 0; }
            if (values[1] == middle) { return 1; }
            return 2;
        }
    };
}

// ---- 合并自 Algorithms/Median5Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求五个数（或数组前五个元素）的中值。</summary>
    /// <remarks>
    /// 中值滤波去椒盐噪声的核心就是这样一次五数取中：先对前四个做两个
    /// 有序对，再把两个较小的与新的数比较出候选，最后两者取大即可。
    /// 这里为了可读性走"局部插入排序取中位"的写法，只有五个元素，
    /// 常数极小，且在重复数据上的行为与完整排序完全一致。
    /// </remarks>
    class Median5 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Median5() = delete;
        /// <summary>求五个数的中值。</summary>
        /// <param name="first">第一个数。</param>
        /// <param name="second">第二个数。</param>
        /// <param name="third">第三个数。</param>
        /// <param name="fourth">第四个数。</param>
        /// <param name="fifth">第五个数。</param>
        /// <returns>排序后位于正中间的那个。</returns>
        [[nodiscard]] static Int32 Of(Int32 first, Int32 second, Int32 third, Int32 fourth,
                                       Int32 fifth) noexcept
        {
            Int32 buffer[5] = {first, second, third, fourth, fifth};
            SortRange(buffer, 5);
            return buffer[2];
        }
        /// <summary>求数组前五个元素的中值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数，超过 5 只取前 5 个。</param>
        /// <returns>可用元素的中值；无元素时返回 0。</returns>
        [[nodiscard]] static Int32 OfArray(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const SizeType length = count < 5 ? count : 5;
            Int32 buffer[5] = {0, 0, 0, 0, 0};
            for (SizeType index = 0; index < length; ++index) { buffer[index] = values[index]; }
            SortRange(buffer, length);
            return buffer[length / 2];
        }
        /// <summary>就地排好数组前五个元素。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数，超过 5 只排前 5 个。</param>
        /// <returns>被排序的元素个数；参数为空时返回 0。</returns>
        static SizeType Sort5(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const SizeType length = count < 5 ? count : 5;
            SortRange(values, length);
            return length;
        }
    private:
        /// <summary>对前 length 个元素做插入排序。</summary>
        /// <param name="values">数组。</param>
        /// <param name="length">参与排序的元素个数，不超过 5。</param>
        static void SortRange(Int32* values, SizeType length) noexcept
        {
            for (SizeType index = 1; index < length; ++index)
            {
                const Int32 value = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > value)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = value;
            }
        }
    };
}

// ---- 合并自 Algorithms/MinMaxAbsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求数组元素绝对值的最大 / 最小值。</summary>
    /// <remarks>
    /// 输入是 32 位有符号数，幅度用 64 位承载，因此 Int32 最小值
    /// (-2147483648) 的绝对值可以正确表示，不会在取负时溢出回绕。
    /// 空数组或空指针按"没有元素"处理：Scan 返回 false，MaxAbs / MinAbs 返回 0。
    /// </remarks>
    class MinMaxAbs final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MinMaxAbs() = delete;
        /// <summary>一趟同时求绝对值最小与最大的元素。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minAbs">输出最小绝对值，成功时被写入。</param>
        /// <param name="maxAbs">输出最大绝对值，成功时被写入。</param>
        /// <returns>至少有一个元素时返回 true。</returns>
        static bool Scan(const Int32* values, SizeType count, Int64& minAbs, Int64& maxAbs) noexcept
        {
            if (values == nullptr || count == 0) { return false; }
            Int64 smallest = Magnitude(values[0]);
            Int64 largest = smallest;
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 magnitude = Magnitude(values[index]);
                if (magnitude < smallest) { smallest = magnitude; }
                if (magnitude > largest) { largest = magnitude; }
            }
            minAbs = smallest;
            maxAbs = largest;
            return true;
        }
        /// <summary>求最大绝对值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值最大的元素的幅度；无元素时返回 0。</returns>
        [[nodiscard]] static Int64 MaxAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            Int64 largest = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 magnitude = Magnitude(values[index]);
                if (magnitude > largest) { largest = magnitude; }
            }
            return largest;
        }
        /// <summary>求最小绝对值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值最小的元素的幅度；无元素时返回 0。</returns>
        [[nodiscard]] static Int64 MinAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            Int64 smallest = Magnitude(values[0]);
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 magnitude = Magnitude(values[index]);
                if (magnitude < smallest) { smallest = magnitude; }
            }
            return smallest;
        }
    private:
        /// <summary>把 Int32 的幅度提升到 64 位，最小值取绝对值也不溢出。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int64 Magnitude(Int32 value) noexcept
        {
            const Int64 wide = value;
            return wide < 0 ? -wide : wide;
        }
    };
}

// ---- 合并自 Algorithms/MinQueueFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>单调队列求滑动窗口最值。</summary>
    /// <remarks>
    /// 队列里只保存"仍然可能成为最值"的下标，且对应值单调递增（求最小）：
    /// 新元素进来时从队尾弹掉所有不小于它的下标，队首则按窗口左界淘汰。
    /// 每个下标进出各一次，整体 O(n)，队列缓冲由调用方提供。
    /// </remarks>
    class MinQueue final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MinQueue() = delete;
        /// <summary>求每个位置结尾窗口的最小值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="queue">下标队列缓冲，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SlidingMin(const Int32* values, SizeType count, SizeType window,
                                   Int32* output, SizeType* queue) noexcept
        {
            return Slide(values, count, window, output, queue, true);
        }
        /// <summary>求每个位置结尾窗口的最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="queue">下标队列缓冲，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SlidingMax(const Int32* values, SizeType count, SizeType window,
                                   Int32* output, SizeType* queue) noexcept
        {
            return Slide(values, count, window, output, queue, false);
        }
        /// <summary>求整个数组中单调上升段的最大长度。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长上升段长度；空数组返回 0。</returns>
        [[nodiscard]] static SizeType LongestIncreasingRun(const Int32* values,
                                                           SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                current = values[index] > values[index - 1] ? current + 1 : 1;
                if (current > best) { best = current; }
            }
            return best;
        }
    private:
        /// <summary>滑动最值的共用实现。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="queue">下标队列缓冲。</param>
        /// <param name="wantMinimum">true 求最小，false 求最大。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Slide(const Int32* values, SizeType count, SizeType window, Int32* output,
                              SizeType* queue, bool wantMinimum) noexcept
        {
            if (values == nullptr || output == nullptr || queue == nullptr || count == 0)
            {
                return 0;
            }
            if (window == 0) { window = 1; }
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                while (tail > head)
                {
                    const Int32 back = values[queue[tail - 1]];
                    const bool drop = wantMinimum ? back >= values[index] : back <= values[index];
                    if (!drop) { break; }
                    --tail;
                }
                queue[tail] = index;
                ++tail;
                if (queue[head] + window <= index) { ++head; }
                output[index] = values[queue[head]];
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/MixdownMonoFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把交织的多声道数据混合成单声道。</summary>
    /// <remarks>
    /// 等权版本对每帧求算术平均，因此不会因为声道数增加而爆电平；
    /// 加权版本直接累加 weights[c] * sample，权重和为 1 时同样不会放大，
    /// 权重由调用方保证长度不少于 channelCount。
    /// </remarks>
    class MixdownMono final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MixdownMono() = delete;
        /// <summary>等权混合。</summary>
        /// <param name="destination">目标数组，长度不小于 frameCount。</param>
        /// <param name="sources">交织源数据。</param>
        /// <param name="frameCount">帧数。</param>
        /// <param name="channelCount">声道数，0 表示无效。</param>
        /// <returns>写入的帧数。</returns>
        static SizeType Mix(Float32* destination, const Float32* sources, SizeType frameCount,
                            SizeType channelCount) noexcept
        {
            if (destination == nullptr || sources == nullptr || channelCount == 0) { return 0; }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                Float64 sum = 0.0;
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    sum += sources[frame * channelCount + channel];
                }
                destination[frame] = static_cast<Float32>(sum /
                                                          static_cast<Float64>(channelCount));
            }
            return frameCount;
        }
        /// <summary>按权重混合。</summary>
        /// <param name="destination">目标数组，长度不小于 frameCount。</param>
        /// <param name="sources">交织源数据。</param>
        /// <param name="frameCount">帧数。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="weights">每声道权重，长度不小于 channelCount。</param>
        /// <returns>写入的帧数。</returns>
        static SizeType MixWeighted(Float32* destination, const Float32* sources,
                                    SizeType frameCount, SizeType channelCount,
                                    const Float32* weights) noexcept
        {
            if (destination == nullptr || sources == nullptr || weights == nullptr ||
                channelCount == 0)
            {
                return 0;
            }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                Float64 sum = 0.0;
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    sum += static_cast<Float64>(weights[channel]) *
                           sources[frame * channelCount + channel];
                }
                destination[frame] = static_cast<Float32>(sum);
            }
            return frameCount;
        }
        /// <summary>求峰值的绝对值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对值；空输入返回 0。</returns>
        [[nodiscard]] static Float32 Peak(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float32 largest = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 magnitude = values[index] < 0.0f ? -values[index] : values[index];
                if (magnitude > largest) { largest = magnitude; }
            }
            return largest;
        }
    };
}

// ---- 合并自 Algorithms/ModeCountFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>值域受限时的众数统计。</summary>
    /// <remarks>
    /// 值域已知且较窄时，用计数数组一次遍历即可得到众数与频次，
    /// 复杂度 O(n + range)，优于排序的 O(n log n)。
    /// </remarks>
    class ModeCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModeCount() = delete;
        /// <summary>统计众数（并列时取较小值）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minValue">值域下界（含）。</param>
        /// <param name="maxValue">值域上界（含）。</param>
        /// <param name="outCount">输出众数出现次数。</param>
        /// <param name="buckets">调用方提供的计数缓冲，长度不小于 maxValue-minValue+1。</param>
        /// <returns>众数；输入为空或值域非法时返回 minValue。</returns>
        static Int32 Mode(const Int32* values, SizeType count, Int32 minValue, Int32 maxValue,
                          SizeType& outCount, SizeType* buckets)
        {
            outCount = 0;
            if (values == nullptr || count == 0 || buckets == nullptr || maxValue < minValue)
            {
                return minValue;
            }
            const SizeType range = static_cast<SizeType>(maxValue - minValue) + 1;
            for (SizeType i = 0; i < range; ++i) { buckets[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 value = values[i];
                if (value < minValue || value > maxValue) { continue; }
                ++buckets[static_cast<SizeType>(value - minValue)];
            }
            Int32 best = minValue;
            SizeType bestCount = 0;
            for (SizeType i = 0; i < range; ++i)
            {
                if (buckets[i] > bestCount)
                {
                    bestCount = buckets[i];
                    best = minValue + static_cast<Int32>(i);
                }
            }
            outCount = bestCount;
            return best;
        }
        /// <summary>统计某个值出现的次数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountValue(const Int32* values, SizeType count, Int32 target)
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += (values[i] == target) ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计不同值的个数（要求值域受限）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minValue">值域下界（含）。</param>
        /// <param name="maxValue">值域上界（含）。</param>
        /// <param name="buckets">计数缓冲，长度不小于 maxValue-minValue+1。</param>
        /// <returns>不同值个数。</returns>
        static SizeType DistinctCount(const Int32* values, SizeType count, Int32 minValue,
                                      Int32 maxValue, SizeType* buckets)
        {
            if (values == nullptr || buckets == nullptr || maxValue < minValue) { return 0; }
            const SizeType range = static_cast<SizeType>(maxValue - minValue) + 1;
            for (SizeType i = 0; i < range; ++i) { buckets[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 value = values[i];
                if (value < minValue || value > maxValue) { continue; }
                buckets[static_cast<SizeType>(value - minValue)] = 1;
            }
            SizeType distinct = 0;
            for (SizeType i = 0; i < range; ++i)
            {
                distinct += buckets[i] != 0 ? 1u : 0u;
            }
            return distinct;
        }
    };
}

// ---- 合并自 Algorithms/ModInverseFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>模逆元（迭代扩展欧几里得）。</summary>
    /// <remarks>不递归、不分配，系数用 64 位有符号数承载，模数上限 2^31。</remarks>
    class ModInverse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModInverse() = delete;
        /// <summary>求 value 在 modulus 下的乘法逆元。</summary>
        /// <param name="value">被求逆的数（自动对模数取模）。</param>
        /// <param name="modulus">模数，必须大于 1。</param>
        /// <param name="inverse">输出逆元。</param>
        /// <returns>逆元存在返回 true；否则返回 false 且不写输出。</returns>
        [[nodiscard]] static bool Inverse(Int64 value, Int64 modulus, Int64& inverse) noexcept
        {
            if (modulus <= 1) { return false; }
            Int64 oldR = modulus;
            Int64 r = value % modulus;
            if (r < 0) { r += modulus; }
            Int64 oldS = 0;
            Int64 s = 1;
            while (r != 0)
            {
                const Int64 quotient = oldR / r;
                const Int64 nextR = oldR - quotient * r;
                const Int64 nextS = oldS - quotient * s;
                oldR = r;
                r = nextR;
                oldS = s;
                s = nextS;
            }
            if (oldR != 1) { return false; }
            if (oldS < 0) { oldS += modulus; }
            inverse = oldS % modulus;
            return true;
        }
        /// <summary>求两个数的最大公约数（迭代版）。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>非负最大公约数。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            while (right != 0)
            {
                const UInt64 remainder = left % right;
                left = right;
                right = remainder;
            }
            return left;
        }
        /// <summary>判断两数是否互质。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>互质返回 true。</returns>
        [[nodiscard]] static bool IsCoprime(UInt64 left, UInt64 right) noexcept
        {
            return Gcd(left, right) == 1;
        }
    };
}

// ---- 合并自 Algorithms/ModPow2Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>针对 2 的幂除数的取模与掩码运算。</summary>
    /// <remarks>
    /// 2 的幂取模可以用按位与替代除法，这是环形缓冲下标运算的标准做法；
    /// 除数不是 2 的幂时自动退回取模，保证语义始终是数学取模而不是清零。
    /// 掩码版本把 divisor - 1 提前算好，适合在循环外求一次、
    /// 循环内反复与下标相与；非 2 的幂返回 0 以便调用方识别不可优化的场景。
    /// 全部函数都是纯计算，不读写全局状态，因此在多线程里可以直接共享。
    /// 除数固定为 1 时结果恒为 0，这条边界由 Mask 返回 0 的规则自然覆盖；
    /// 调用方若已确定 divisor 是 2 的幂，可绕过 Mod 直接使用 Mask 的结果。
    /// </remarks>
    class ModPow2 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModPow2() = delete;
        /// <summary>对 2 的幂除数取模。</summary>
        /// <param name="value">被除数。</param>
        /// <param name="divisor">除数，为 0 时返回 0。</param>
        /// <returns>余数，取值小于 divisor。</returns>
        [[nodiscard]] static SizeType Mod(SizeType value, SizeType divisor) noexcept
        {
            if (divisor == 0) { return 0; }
            if ((divisor & (divisor - 1)) == 0) { return value & (divisor - 1); }
            return value % divisor;
        }
        /// <summary>判断除数是否为 2 的幂。</summary>
        /// <param name="divisor">待判断的除数。</param>
        /// <returns>是 2 的幂返回 true；0 不算。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(SizeType divisor) noexcept
        {
            return divisor != 0 && (divisor & (divisor - 1)) == 0;
        }
        /// <summary>求 2 的幂除数的掩码。</summary>
        /// <param name="divisor">2 的幂除数。</param>
        /// <returns>divisor - 1；divisor 为 0 或非 2 的幂时返回 0。</returns>
        [[nodiscard]] static SizeType Mask(SizeType divisor) noexcept
        {
            if (!IsPowerOfTwo(divisor)) { return 0; }
            return divisor - 1;
        }
    };
}

// ---- 合并自 Algorithms/MortonDecodeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把 Morton（Z 序）码拆回各维坐标。</summary>
    /// <remarks>
    /// 与 MortonEncode 互为逆变换：先按维序掩出属于本维的位，
    /// 再用异或折叠把间隔的零位压掉，最后得到原始坐标。
    /// </remarks>
    class MortonDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MortonDecode() = delete;
        /// <summary>把二维 Morton 码解码成坐标。</summary>
        /// <param name="code">32 位 Morton 码。</param>
        /// <param name="x">输出横坐标。</param>
        /// <param name="y">输出纵坐标。</param>
        static void Decode(UInt32 code, UInt32& x, UInt32& y) noexcept
        {
            x = Compact16(code & 0x55555555u);
            y = Compact16((code >> 1) & 0x55555555u);
        }
        /// <summary>把三维 Morton 码解码成坐标。</summary>
        /// <param name="code">64 位 Morton 码。</param>
        /// <param name="x">输出第一维坐标。</param>
        /// <param name="y">输出第二维坐标。</param>
        /// <param name="z">输出第三维坐标。</param>
        static void Decode3D(UInt64 code, UInt32& x, UInt32& y, UInt32& z) noexcept
        {
            constexpr UInt64 mask = 0x1249249249249249ull;
            x = static_cast<UInt32>(Compact21(code & mask));
            y = static_cast<UInt32>(Compact21((code >> 1) & mask));
            z = static_cast<UInt32>(Compact21((code >> 2) & mask));
        }
    private:
        static UInt32 Compact16(UInt32 value) noexcept
        {
            UInt32 packed = value & 0x55555555u;
            packed = (packed | (packed >> 1)) & 0x33333333u;
            packed = (packed | (packed >> 2)) & 0x0F0F0F0Fu;
            packed = (packed | (packed >> 4)) & 0x00FF00FFu;
            return (packed | (packed >> 8)) & 0x0000FFFFu;
        }
        static UInt64 Compact21(UInt64 value) noexcept
        {
            UInt64 packed = value & 0x1249249249249249ull;
            packed = (packed | (packed >> 2)) & 0x10C30C30C30C30C3ull;
            packed = (packed | (packed >> 4)) & 0x100F00F00F00F00Full;
            packed = (packed | (packed >> 8)) & 0x1F0000FF0000FFull;
            packed = (packed | (packed >> 16)) & 0x1F00000000FFFFull;
            return (packed | (packed >> 32)) & 0x1FFFFFull;
        }
    };
}

// ---- 合并自 Algorithms/MortonEncodeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>二维 / 三维坐标的 Morton（Z 序）编码。</summary>
    /// <remarks>
    /// 每一维的低位逐级展开到目标的偶数位位置，再按维序左移后合并；
    /// 二维支持 16 位坐标（结果 32 位），三维支持 21 位坐标（结果 64 位），
    /// 超出位宽的输入会被掩码截断而不是产生未定义行为。
    /// </remarks>
    class MortonEncode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MortonEncode() = delete;
        /// <summary>把二维坐标编码成 Morton 码。</summary>
        /// <param name="x">横坐标，只使用低 16 位。</param>
        /// <param name="y">纵坐标，只使用低 16 位。</param>
        /// <returns>32 位 Morton 码。</returns>
        [[nodiscard]] static UInt32 Encode(UInt32 x, UInt32 y) noexcept
        {
            return Spread16(x) | (Spread16(y) << 1);
        }
        /// <summary>把三维坐标编码成 Morton 码。</summary>
        /// <param name="x">第一维坐标，只使用低 21 位。</param>
        /// <param name="y">第二维坐标，只使用低 21 位。</param>
        /// <param name="z">第三维坐标，只使用低 21 位。</param>
        /// <returns>64 位 Morton 码。</returns>
        [[nodiscard]] static UInt64 Encode3D(UInt32 x, UInt32 y, UInt32 z) noexcept
        {
            return Spread21(x) | (Spread21(y) << 1) | (Spread21(z) << 2);
        }
    private:
        static UInt32 Spread16(UInt32 value) noexcept
        {
            UInt32 spread = value & 0xFFFFu;
            spread = (spread | (spread << 8)) & 0x00FF00FFu;
            spread = (spread | (spread << 4)) & 0x0F0F0F0Fu;
            spread = (spread | (spread << 2)) & 0x33333333u;
            return (spread | (spread << 1)) & 0x55555555u;
        }
        static UInt64 Spread21(UInt32 value) noexcept
        {
            UInt64 spread = value & 0x1FFFFFu;
            spread = (spread | (spread << 32)) & 0x1F00000000FFFFull;
            spread = (spread | (spread << 16)) & 0x1F0000FF0000FFull;
            spread = (spread | (spread << 8)) & 0x100F00F00F00F00Full;
            spread = (spread | (spread << 4)) & 0x10C30C30C30C30C3ull;
            return (spread | (spread << 2)) & 0x1249249249249249ull;
        }
    };
}

// ---- 合并自 Algorithms/MovingSumFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>滑动窗口求和。</summary>
    /// <remarks>
    /// 每个窗口单独求和是 O(n·w)；先算首个窗口，之后每步"加进一个、减出一个"，
    /// 总代价降到 O(n)。窗口未填满的前 w-1 个位置输出已到达元素的累加值，
    /// 便于调用方从第一个样本开始就能取到结果。
    /// </remarks>
    class MovingSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MovingSum() = delete;
        /// <summary>对 64 位无符号数组求滑动窗口和。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Window(UInt64* output, const UInt64* values, SizeType count,
                               SizeType window) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            UInt64 sum = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                output[index] = sum;
            }
            return count;
        }
        /// <summary>对 32 位整数数组求滑动窗口和（64 位输出）。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType WindowInt32(Int64* output, const Int32* values, SizeType count,
                                    SizeType window) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            Int64 sum = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                output[index] = sum;
            }
            return count;
        }
        /// <summary>求滑动窗口均值。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType WindowMean(Float64* output, const Float64* values, SizeType count,
                                   SizeType window) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                const SizeType width = index + 1 < window ? index + 1 : window;
                output[index] = sum / static_cast<Float64>(width);
            }
            return count;
        }
        /// <summary>求满窗窗口和中的最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <returns>最大窗口和；参数非法返回 0。</returns>
        [[nodiscard]] static Int64 MaxWindowSum(const Int32* values, SizeType count,
                                                SizeType window) noexcept
        {
            if (values == nullptr || count == 0 || window == 0 || window > count) { return 0; }
            Int64 sum = 0;
            for (SizeType index = 0; index < window; ++index) { sum += values[index]; }
            Int64 best = sum;
            for (SizeType index = window; index < count; ++index)
            {
                sum += values[index];
                sum -= values[index - window];
                if (sum > best) { best = sum; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/MulAddBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>乘加（AXPY）与按比例缩放。</summary>
    /// <remarks>
    /// destination += scale * source 是线性代数最内层的循环形态，
    /// 把乘加写成一条表达式可让编译器选择融合成一条乘加指令；
    /// 整数版本先按 64 位中间值计算再截断，避免 32 位乘法溢出。
    /// </remarks>
    class MulAddBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MulAddBlocks() = delete;
        /// <summary>整数乘加：destination += scale * source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Axpy(Int32* destination, const Int32* source, SizeType count,
                             Int32 scale) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Int32>(
                    static_cast<Int64>(destination[index]) +
                    static_cast<Int64>(source[index]) * scale);
            }
            return count;
        }
        /// <summary>64 位乘加：destination += scale * source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AxpyUInt64(UInt64* destination, const UInt64* source, SizeType count,
                                   UInt64 scale) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += source[index] * scale;
            }
            return count;
        }
        /// <summary>浮点乘加：destination += scale * source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AxpyFloat(Float64* destination, const Float64* source, SizeType count,
                                  Float64 scale) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += scale * source[index];
            }
            return count;
        }
        /// <summary>就地缩放整数数组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType ScaleBlocks(Int32* values, SizeType count, Int32 scale) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = static_cast<Int32>(static_cast<Int64>(values[index]) * scale);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/MulShiftFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>先做宽乘法再右移，用于比例缩放的定点运算。</summary>
    /// <remarks>
    /// 乘积在 64 位里完成，因此约定的"Q31 乘 Q31 再回到 Q31"不会中途溢出；
    /// S32 使用算术右移（向下取整），Round 则额外加上半个单位实现四舍五入。
    /// </remarks>
    class MulShift final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MulShift() = delete;
        /// <summary>无符号乘法后逻辑右移。</summary>
        /// <param name="left">被乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="shift">右移位数，取值 0..63。</param>
        /// <returns>(left * right) >> shift；位移越界时返回 0。</returns>
        [[nodiscard]] static UInt32 U32(UInt32 left, UInt32 right, int shift) noexcept
        {
            if (shift < 0 || shift >= 64) { return 0; }
            const UInt64 product = static_cast<UInt64>(left) * static_cast<UInt64>(right);
            const UInt64 shifted = shift == 0 ? product : (product >> shift);
            return static_cast<UInt32>(shifted > 0xFFFFFFFFull ? 0xFFFFFFFFull : shifted);
        }
        /// <summary>有符号乘法后算术右移。</summary>
        /// <param name="left">被乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="shift">右移位数，取值 0..63。</param>
        /// <returns>(left * right) >> shift，向负无穷取整；位移越界时返回 0。</returns>
        [[nodiscard]] static Int32 S32(Int32 left, Int32 right, int shift) noexcept
        {
            if (shift < 0 || shift >= 64) { return 0; }
            const Int64 product = static_cast<Int64>(left) * static_cast<Int64>(right);
            if (shift == 0)
            {
                if (product > 2147483647LL) { return 2147483647; }
                if (product < -2147483647LL - 1) { return -2147483647 - 1; }
                return static_cast<Int32>(product);
            }
            const Int64 shifted = product >> shift;
            if (shifted > 2147483647LL) { return 2147483647; }
            if (shifted < -2147483647LL - 1) { return -2147483647 - 1; }
            return static_cast<Int32>(shifted);
        }
        /// <summary>乘法后右移，并按四舍五入处理被丢弃的位。</summary>
        /// <param name="left">被乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="shift">右移位数，取值 0..63。</param>
        /// <returns>带舍入的 (left * right) >> shift；位移越界时返回 0。</returns>
        [[nodiscard]] static UInt32 Round(UInt32 left, UInt32 right, int shift) noexcept
        {
            if (shift < 0 || shift >= 64) { return 0; }
            UInt64 product = static_cast<UInt64>(left) * static_cast<UInt64>(right);
            if (shift > 0) { product += static_cast<UInt64>(1) << (shift - 1); }
            const UInt64 shifted = shift == 0 ? product : (product >> shift);
            return static_cast<UInt32>(shifted > 0xFFFFFFFFull ? 0xFFFFFFFFull : shifted);
        }
    };
}

// ---- 合并自 Algorithms/Murmur3MixFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>MurmurHash3 的 fmix 终结混合函数。</summary>
    /// <remarks>
    /// 每次异或右移后接一次奇数乘法，把输入的全部比特扩散到整个字宽；
    /// 该步骤是双射，所以不同输入不会碰撞，常被用作哈希表最后的雪崩处理。
    /// </remarks>
    class Murmur3Mix final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Murmur3Mix() = delete;
        /// <summary>对 32 位哈希值做终结混合。</summary>
        /// <param name="hash">待混合的哈希值。</param>
        /// <returns>雪崩后的哈希值。</returns>
        [[nodiscard]] static UInt32 Mix32(UInt32 hash) noexcept
        {
            UInt32 mixed = hash;
            mixed ^= mixed >> 16;
            mixed *= 0x85EBCA6Bu;
            mixed ^= mixed >> 13;
            mixed *= 0xC2B2AE35u;
            mixed ^= mixed >> 16;
            return mixed;
        }
        /// <summary>对 64 位哈希值做终结混合。</summary>
        /// <param name="hash">待混合的哈希值。</param>
        /// <returns>雪崩后的哈希值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 hash) noexcept
        {
            UInt64 mixed = hash;
            mixed ^= mixed >> 33;
            mixed *= 0xFF51AFD7ED558CCDull;
            mixed ^= mixed >> 33;
            mixed *= 0xC4CEB9FE1A85EC53ull;
            mixed ^= mixed >> 33;
            return mixed;
        }
        /// <summary>就地混合整个数组。</summary>
        /// <param name="values">哈希值数组，原地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType MixArray(UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = Mix32(values[index]);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/NearestSampleFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>最近邻取样。</summary>
    /// <remarks>
    /// 坐标四舍五入到最近像素后才钳位，因此 0.5 会向上进位到下一个像素；
    /// 负坐标一律落到 0，超过末端的坐标落到末端，不做环绕。
    /// </remarks>
    class NearestSample final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NearestSample() = delete;
        /// <summary>把浮点坐标换算成最近的下标。</summary>
        /// <param name="coordinate">坐标，可为负数或超出范围。</param>
        /// <param name="extent">该维度的元素个数。</param>
        /// <returns>钳位后的最近下标；extent 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType IndexFor(Float32 coordinate, SizeType extent) noexcept
        {
            if (extent == 0) { return 0; }
            if (!(coordinate > 0.0f)) { return 0; }
            const Float64 limit = static_cast<Float64>(extent) - 1.0;
            const Float64 rounded = static_cast<Float64>(coordinate) + 0.5;
            if (rounded >= limit) { return extent - 1; }
            return static_cast<SizeType>(rounded);
        }
        /// <summary>浮点坐标最近邻取样。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="x">列坐标。</param>
        /// <param name="y">行坐标。</param>
        /// <returns>取到的像素值。</returns>
        [[nodiscard]] static Float32 Sample(const Float32* values, SizeType width,
                                            SizeType height, Float32 x, Float32 y) noexcept
        {
            if (values == nullptr || width == 0 || height == 0) { return 0.0f; }
            const SizeType column = IndexFor(x, width);
            const SizeType row = IndexFor(y, height);
            return values[row * width + column];
        }
        /// <summary>整数坐标最近邻取样（直接钳位）。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="x">列下标。</param>
        /// <param name="y">行下标。</param>
        /// <returns>取到的像素值。</returns>
        [[nodiscard]] static Float32 SampleClamped(const Float32* values, SizeType width,
                                                   SizeType height, Int32 x,
                                                   Int32 y) noexcept
        {
            if (values == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Int64 lastX = static_cast<Int64>(width) - 1;
            const Int64 lastY = static_cast<Int64>(height) - 1;
            const Int64 column = x < 0 ? 0 : (static_cast<Int64>(x) > lastX ? lastX : x);
            const Int64 row = y < 0 ? 0 : (static_cast<Int64>(y) > lastY ? lastY : y);
            return values[row * static_cast<Int64>(width) + column];
        }
    };
}

// ---- 合并自 Algorithms/NegateArrayFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>批量取负与饱和取负。</summary>
    /// <remarks>
    /// 普通取负直接映射成一条指令；饱和版本把 Int32 最小值钳到最大值，
    /// 用于音频/像素这类"取负后立即参与混合"的场景，避免回绕产生爆音。
    /// </remarks>
    class NegateArray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NegateArray() = delete;
        /// <summary>取负写入目标数组。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Negate(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = -source[index];
            }
            return count;
        }
        /// <summary>就地取负。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType NegateInPlace(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { values[index] = -values[index]; }
            return count;
        }
        /// <summary>饱和取负（最小值钳位到最大值）。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType NegateSaturating(Int32* destination, const Int32* source,
                                         SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = source[index];
                if (value == -2147483647LL - 1)
                {
                    destination[index] = 2147483647;
                }
                else
                {
                    destination[index] = static_cast<Int32>(-value);
                }
            }
            return count;
        }
        /// <summary>把目标数组写成源数组的相反顺序并取负。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType NegateReversed(Int32* destination, const Int32* source,
                                       SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = -source[count - 1 - index];
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/NextPowerOfTwoFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求不大于 / 不小于给定值的最接近 2 的幂。</summary>
    /// <remarks>
    /// 输入 0 时向上取整返回 1（空容器也至少要 1 个槽位），向下取整返回 0；
    /// 结果超出类型可表示范围时返回 0 作为"不可表示"的哨兵，调用方须先判断。
    /// </remarks>
    class NextPowerOfTwo final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextPowerOfTwo() = delete;
        /// <summary>把 32 位值向上取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不小于 value 的最小 2 的幂；不可表示时返回 0。</returns>
        [[nodiscard]] static UInt32 Ceil32(UInt32 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > 0x80000000u) { return 0; }
            UInt32 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }
        /// <summary>把 32 位值向下取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不大于 value 的最大 2 的幂；输入 0 时返回 0。</returns>
        [[nodiscard]] static UInt32 Floor32(UInt32 value) noexcept
        {
            if (value == 0) { return 0; }
            UInt32 result = 1;
            while (result <= (value >> 1)) { result <<= 1; }
            return result;
        }
        /// <summary>把 64 位值向上取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不小于 value 的最小 2 的幂；不可表示时返回 0。</returns>
        [[nodiscard]] static UInt64 Ceil64(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > 0x8000000000000000ull) { return 0; }
            UInt64 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }
    };
}

// ---- 合并自 Algorithms/NibblePackFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把每元素 4 位的序列压进字节。</summary>
    /// <remarks>
    /// 两个半字节拼一个字节，低半字节存先出现的元素，因此
    /// "先写低位再写高位"的顺序与阅读顺序一致；奇数个元素时最后一个字节
    /// 的高半字节补 0，解包时按已知长度忽略即可。
    /// </remarks>
    class NibblePack final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NibblePack() = delete;
        /// <summary>打包半字节数组。</summary>
        /// <param name="packed">输出缓冲，长度不小于 (count + 1) / 2。</param>
        /// <param name="values">输入数组，取值须在 0..15。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Pack(Byte* packed, const Byte* values, SizeType count) noexcept
        {
            if (packed == nullptr || values == nullptr) { return 0; }
            const SizeType bytes = (count + 1) / 2;
            for (SizeType index = 0; index < bytes; ++index) { packed[index] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Byte value = static_cast<Byte>(values[index] & 0x0Fu);
                if ((index & 1u) == 0)
                {
                    packed[index / 2] = static_cast<Byte>(packed[index / 2] | value);
                }
                else
                {
                    packed[index / 2] =
                        static_cast<Byte>(packed[index / 2] | static_cast<Byte>(value << 4));
                }
            }
            return bytes;
        }
        /// <summary>统计打包后字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return (count + 1) / 2;
        }
        /// <summary>取第 index 个半字节。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="index">元素下标。</param>
        /// <returns>半字节值。</returns>
        [[nodiscard]] static Byte Get(const Byte* packed, SizeType index) noexcept
        {
            if (packed == nullptr) { return 0; }
            const Byte byte = packed[index / 2];
            return static_cast<Byte>((index & 1u) == 0 ? (byte & 0x0Fu) : ((byte >> 4) & 0x0Fu));
        }
    };
}

// ---- 合并自 Algorithms/NibbleUnpackFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把压缩的半字节序列还原成每元素一字节。</summary>
    /// <remarks>
    /// 与 NibblePack 严格对称：低半字节存先出现的元素，高半字节存后出现的元素；
    /// 元素个数为奇数时最后一个高半字节被忽略，因此结果与打包时补的零无关。
    /// </remarks>
    class NibbleUnpack final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NibbleUnpack() = delete;
        /// <summary>解包半字节序列。</summary>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="packed">打包数据，长度不小于 ByteCount(count)。</param>
        /// <param name="count">需要解出的元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Unpack(Byte* destination, const Byte* packed, SizeType count) noexcept
        {
            if (destination == nullptr || packed == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Get(packed, index);
            }
            return count;
        }
        /// <summary>取第 index 个半字节。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="index">元素下标。</param>
        /// <returns>半字节值，取值 0..15；空指针返回 0。</returns>
        [[nodiscard]] static Byte Get(const Byte* packed, SizeType index) noexcept
        {
            if (packed == nullptr) { return 0; }
            const Byte value = packed[index / 2];
            return static_cast<Byte>((index & 1u) == 0 ? (value & 0x0Fu) : ((value >> 4) & 0x0Fu));
        }
        /// <summary>统计解包 count 个元素所需的字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return (count + 1) / 2;
        }
    };
}

// ---- 合并自 Algorithms/NormL1Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求向量的 L1 范数（绝对值之和）并就地归一化。</summary>
    /// <remarks>
    /// 整数版本先把每个元素提升到 64 位再取绝对值，Int32 最小值也不会溢出，
    /// 累加用无符号 64 位，长数组求和不会绕回。
    /// 浮点归一化在范数为 0 时原样返回，不做除零。
    /// </remarks>
    class NormL1 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NormL1() = delete;
        /// <summary>求 32 位整数向量的 L1 范数。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值之和；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 Apply(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                total += static_cast<UInt64>(value < 0 ? -value : value);
            }
            return total;
        }
        /// <summary>求浮点向量的 L1 范数。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值之和；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Float(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                total += value < 0.0 ? -value : value;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>就地把浮点向量归一化到 L1 范数为 1。</summary>
        /// <param name="values">向量，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>使用的范数；零范数或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeInPlace(Float32* values, SizeType count) noexcept
        {
            const Float32 norm = Float(values, count);
            if (!(norm > 0.0f)) { return 0.0f; }
            const Float32 inverse = 1.0f / norm;
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = values[index] * inverse;
            }
            return norm;
        }
    };
}

// ---- 合并自 Algorithms/NormL2Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求向量的 L2 范数（欧几里得长度）并就地归一化。</summary>
    /// <remarks>
    /// 平方和在 64 位浮点里累加，长向量的中间和不会因为单精度不足而失真，
    /// 只在最后开方时才回到 32 位。
    /// 归一化在零向量上原样返回，保证调用方不会拿到 NaN。
    /// </remarks>
    class NormL2 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NormL2() = delete;
        /// <summary>求浮点向量的 L2 范数。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和的平方根；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Apply(const Float32* values, SizeType count) noexcept
        {
            return static_cast<Float32>(std::sqrt(static_cast<Float64>(Squared(values, count))));
        }
        /// <summary>求浮点向量的平方和。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Squared(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                total += value * value;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>就地把浮点向量归一化到 L2 范数为 1。</summary>
        /// <param name="values">向量，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>使用的范数；零范数或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeInPlace(Float32* values, SizeType count) noexcept
        {
            const Float32 norm = Apply(values, count);
            if (!(norm > 0.0f)) { return 0.0f; }
            const Float32 inverse = 1.0f / norm;
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = values[index] * inverse;
            }
            return norm;
        }
    };
}

// ---- 合并自 Algorithms/ParityFoldFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用折叠法求置位个数的奇偶性。</summary>
    /// <remarks>
    /// 反复把高半段异或到低半段，64 位只需六次就能把全部信息压到最低位；
    /// 最后 4 位一次性查 0x6996 这张 16 项奇偶表，避免逐个比特累加。
    /// </remarks>
    class ParityFold final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ParityFold() = delete;
        /// <summary>判断 32 位整数的置位个数是否为奇数。</summary>
        /// <param name="value">待判断的值。</param>
        /// <returns>置位个数为奇数返回 true。</returns>
        [[nodiscard]] static bool Parity32(UInt32 value) noexcept
        {
            UInt32 folded = value;
            folded ^= folded >> 16;
            folded ^= folded >> 8;
            folded ^= folded >> 4;
            return ((0x6996u >> (folded & 0x0Fu)) & 1u) != 0;
        }
        /// <summary>判断 64 位整数的置位个数是否为奇数。</summary>
        /// <param name="value">待判断的值。</param>
        /// <returns>置位个数为奇数返回 true。</returns>
        [[nodiscard]] static bool Parity64(UInt64 value) noexcept
        {
            UInt64 folded = value;
            folded ^= folded >> 32;
            folded ^= folded >> 16;
            folded ^= folded >> 8;
            folded ^= folded >> 4;
            return ((0x6996u >> static_cast<UInt32>(folded & 0x0Fu)) & 1u) != 0;
        }
        /// <summary>统计置位个数为奇数的元素个数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>奇校验成立（置位个数为奇数）的元素个数。</returns>
        [[nodiscard]] static SizeType ParityArray(const UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType odd = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (Parity32(values[index])) { ++odd; }
            }
            return odd;
        }
    };
}

// ---- 合并自 Algorithms/PartialSortFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把前 k 小的元素排到数组头部。</summary>
    /// <remarks>
    /// 用选择法逐位确定最小值：第 i 轮在剩余区间里挑最小者换到位置 i，
    /// 因此前 k 位是全局有序的前 k 小，k 位之后不保证顺序。
    /// 零分配，k 远小于长度时比完整排序便宜得多。
    /// NthValue / KthIndex 在只读数组上按"数一数比它小的有几个"定位，
    /// 代价是 O(n^2) 但完全不改写入参。
    /// </remarks>
    class PartialSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PartialSort() = delete;
        /// <summary>就地做部分排序。</summary>
        /// <param name="values">数组，会被就地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="kth">需要就位的前缀长度，超过 count 时取 count。</param>
        /// <returns>实际就位的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* values, SizeType count, SizeType kth) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const SizeType limit = kth < count ? kth : count;
            for (SizeType target = 0; target < limit; ++target)
            {
                SizeType best = target;
                for (SizeType index = target + 1; index < count; ++index)
                {
                    if (values[index] < values[best]) { best = index; }
                }
                if (best != target)
                {
                    const Int32 temp = values[target];
                    values[target] = values[best];
                    values[best] = temp;
                }
            }
            return limit;
        }
        /// <summary>求第 nth 小的元素值，不改写数组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="nth">序号，从 0 开始。</param>
        /// <returns>第 nth 小的值；序号越界或参数为空时返回 0。</returns>
        [[nodiscard]] static Int32 NthValue(const Int32* values, SizeType count,
                                            SizeType nth) noexcept
        {
            if (values == nullptr || nth >= count) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 candidate = values[index];
                SizeType smaller = 0;
                SizeType equal = 0;
                for (SizeType scan = 0; scan < count; ++scan)
                {
                    if (values[scan] < candidate) { ++smaller; }
                    else if (values[scan] == candidate) { ++equal; }
                }
                if (nth >= smaller && nth < smaller + equal) { return candidate; }
            }
            return 0;
        }
        /// <summary>求第 nth 小的元素所在下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="nth">序号，从 0 开始。</param>
        /// <returns>第一个取到该值的位置；序号越界或参数为空时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType KthIndex(const Int32* values, SizeType count,
                                                SizeType nth) noexcept
        {
            if (values == nullptr || nth >= count) { return InvalidIndex; }
            const Int32 target = NthValue(values, count, nth);
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == target) { return index; }
            }
            return InvalidIndex;
        }
    };
}

// ---- 合并自 Algorithms/PatternFillFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用周期模式循环填充数组，并可反向校验。</summary>
    /// <remarks>
    /// 模式长度任意，不要求是 2 的幂；先整段复制再补尾巴的思路在模式很短时
    /// 反而更慢，这里直接用取模推进下标，宽模式与窄模式同一条路径。
    /// Fill 在模式为空时不写任何字节，避免把目标数组刷成无意义的数据。
    /// </remarks>
    class PatternFill final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PatternFill() = delete;
        /// <summary>用 32 位模式循环填充数组。</summary>
        /// <param name="values">目标数组。</param>
        /// <param name="count">目标元素个数。</param>
        /// <param name="pattern">模式数组。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Fill(Int32* values, SizeType count, const Int32* pattern,
                             SizeType patternLength) noexcept
        {
            if (values == nullptr || pattern == nullptr || patternLength == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = pattern[index % patternLength];
            }
            return count;
        }
        /// <summary>用 32 位无符号模式循环填充数组。</summary>
        /// <param name="values">目标数组。</param>
        /// <param name="count">目标元素个数。</param>
        /// <param name="pattern">模式数组。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType FillU32(UInt32* values, SizeType count, const UInt32* pattern,
                                SizeType patternLength) noexcept
        {
            if (values == nullptr || pattern == nullptr || patternLength == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = pattern[index % patternLength];
            }
            return count;
        }
        /// <summary>校验数组是否符合周期模式。</summary>
        /// <param name="values">待校验数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pattern">模式数组。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>完全一致返回 true；模式非法返回 false。</returns>
        static bool Verify(const Int32* values, SizeType count, const Int32* pattern,
                           SizeType patternLength) noexcept
        {
            if (pattern == nullptr || patternLength == 0) { return false; }
            if (count == 0) { return true; }
            if (values == nullptr) { return false; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] != pattern[index % patternLength]) { return false; }
            }
            return true;
        }
    };
}

// ---- 合并自 Algorithms/PcgNextFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>PCG32 伪随机数发生器（状态与增量都由调用方持有）。</summary>
    /// <remarks>
    /// 状态推进用一次 64 位乘加（LCG），输出阶段把高位异或后右移再按高位旋转，
    /// 因此低质量的低位不会直接暴露；增量为偶数时会被强制成奇数，
    /// 这是该发生器流可分辨的必要条件。
    /// </remarks>
    class PcgNext final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PcgNext() = delete;
        /// <summary>推进状态并输出 32 位随机数。</summary>
        /// <param name="state">64 位状态，会被改写。</param>
        /// <param name="increment">流增量，会被按奇数归一。</param>
        /// <returns>32 位随机数。</returns>
        [[nodiscard]] static UInt32 Next(UInt64& state, UInt64& increment) noexcept
        {
            state = state * 6364136223846793005ull + (increment | 1ull);
            const UInt32 shifted = static_cast<UInt32>(((state >> 18) ^ state) >> 27);
            const UInt32 rotate = static_cast<UInt32>(state >> 59);
            return static_cast<UInt32>((shifted >> rotate) | (shifted << ((32u - rotate) & 31u)));
        }
        /// <summary>生成小于指定上界的随机数。</summary>
        /// <param name="state">64 位状态，会被改写。</param>
        /// <param name="increment">流增量。</param>
        /// <param name="bound">上界（不含），为 0 时直接返回 0。</param>
        /// <returns>取值落在 [0, bound) 的随机数。</returns>
        [[nodiscard]] static UInt32 NextBounded(UInt64& state, UInt64& increment, UInt32 bound) noexcept
        {
            if (bound == 0) { return 0; }
            return static_cast<UInt32>((static_cast<UInt64>(Next(state, increment)) * bound) >> 32);
        }
        /// <summary>生成 [0, 1) 区间的单精度随机数。</summary>
        /// <param name="state">64 位状态，会被改写。</param>
        /// <param name="increment">流增量。</param>
        /// <returns>取值落在 [0, 1) 的随机数。</returns>
        [[nodiscard]] static Float32 NextFloat(UInt64& state, UInt64& increment) noexcept
        {
            return static_cast<Float32>(Next(state, increment) >> 8) * (1.0f / 16777216.0f);
        }
    };
}

// ---- 合并自 Algorithms/PeakDetectFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>一维浮点序列的局部极值统计。</summary>
    /// <remarks>
    /// 局部峰要求严格大于左右邻点，因此平台（连续相等）不会重复计数；
    /// 首尾样本没有一側邻点，一律不参与极值判定。
    /// 下标查询在空序列时返回 InvalidIndex，调用方可据此判断失败。
    /// </remarks>
    class PeakDetect final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PeakDetect() = delete;
        /// <summary>统计局部峰的个数。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>严格局部峰的数量。</returns>
        [[nodiscard]] static SizeType CountPeaks(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 3) { return 0; }
            SizeType peaks = 0;
            for (SizeType index = 1; index + 1 < count; ++index)
            {
                if (values[index] > values[index - 1] && values[index] > values[index + 1]) { ++peaks; }
            }
            return peaks;
        }
        /// <summary>查找最大样本的下标。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>首个最大值的下标；空指针或个数为 0 返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MaxIndex(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>查找最小样本的下标。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>首个最小值的下标；空指针或个数为 0 返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MinIndex(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/QuantileRankFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>在有序数组上按线性插值求分位数。</summary>
    /// <remarks>
    /// 分位位置取 q * (count - 1)，于是 q = 0 命中首元素、q = 1 命中末元素，
    /// 两端都不会越界。非整数位置在相邻两个元素之间做线性插值，
    /// 与常见的"包含端点的线性插值分位数"定义一致。
    /// </remarks>
    class QuantileRank final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuantileRank() = delete;
        /// <summary>求分位数对应的线性插值下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="quantile">分位点，超出 [0, 1] 时被夹紧。</param>
        /// <returns>插值下标；count 为 0 时返回 0。</returns>
        [[nodiscard]] static Float32 IndexFor(SizeType count, Float32 quantile) noexcept
        {
            if (count == 0) { return 0.0f; }
            Float32 ratio = quantile;
            if (!(ratio > 0.0f)) { ratio = 0.0f; }
            if (ratio > 1.0f) { ratio = 1.0f; }
            return static_cast<Float32>(count - 1) * ratio;
        }
        /// <summary>取有序数组的分位数值。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="quantile">分位点，超出 [0, 1] 时被夹紧。</param>
        /// <returns>分位数值；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 ValueAt(const Float32* data, SizeType count,
                                             Float32 quantile) noexcept
        {
            if (data == nullptr || count == 0) { return 0.0f; }
            if (count == 1) { return data[0]; }
            const Float32 position = IndexFor(count, quantile);
            const SizeType low = static_cast<SizeType>(position);
            const SizeType high = low + 1 < count ? low + 1 : count - 1;
            const Float32 fraction = position - static_cast<Float32>(low);
            return data[low] + (data[high] - data[low]) * fraction;
        }
        /// <summary>求下中位数所在下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；count 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType MedianIndex(SizeType count) noexcept
        {
            return count == 0 ? 0 : (count - 1) / 2;
        }
    };
}

// ---- 合并自 Algorithms/QuantizeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把数值量化到指定步长的整数倍。</summary>
    /// <remarks>
    /// 量化先做除法、四舍五入取整、再乘回步长，结果必然是 step 的整数倍；
    /// 步长非正时原样返回，避免除零以及负步长造成的来回抖动。
    /// </remarks>
    class QuantizeOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuantizeOps() = delete;
        /// <summary>量化单个数值。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="step">量化步长，须为正数。</param>
        /// <returns>最接近的步长整数倍；步长非正时返回原值。</returns>
        [[nodiscard]] static Float32 Quantize(Float32 value, Float32 step) noexcept
        {
            if (!(step > 0.0f)) { return value; }
            return static_cast<Float32>(RoundHalfAway(value / step) * step);
        }
        /// <summary>批量量化。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="step">量化步长，须为正数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType QuantizeArray(Float32* destination, const Float32* source, SizeType count,
                                      Float32 step) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Quantize(source[index], step);
            }
            return count;
        }
        /// <summary>由小数位数求量化步长。</summary>
        /// <param name="bits">小数位数，有效范围 0..24。</param>
        /// <returns>2 的负 bits 次幂；越界时按边界值返回。</returns>
        [[nodiscard]] static Float32 StepFromBits(Int32 bits) noexcept
        {
            if (bits <= 0) { return 1.0f; }
            if (bits > 24) { bits = 24; }
            return static_cast<Float32>(1.0 / static_cast<Float64>(1 << bits));
        }
    private:
        /// <summary>四舍五入（中点远离零）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>取整结果。</returns>
        [[nodiscard]] static Float64 RoundHalfAway(Float64 value) noexcept
        {
            return value < 0.0 ? -std::floor(-value + 0.5) : std::floor(value + 0.5);
        }
    };
}

// ---- 合并自 Algorithms/RangeAddFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用差分数组把一次区间加压缩成两次单点修改。</summary>
    /// <remarks>
    /// 差分数组里 [lower, upper] 整体加 value 只需 lower 处加、upper + 1 处减，
    /// 因此 m 次区间加的代价是 O(m)，最后统一做一次前缀和即可还原原数组。
    /// 上界正好落在数组末尾时只需要写一个位置，返回值会如实反映写入个数。
    /// </remarks>
    class RangeAdd final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeAdd() = delete;
        /// <summary>在差分数组上记录一次区间加。</summary>
        /// <param name="difference">差分数组，应为全零或已累积多次修改。</param>
        /// <param name="count">数组元素个数。</param>
        /// <param name="lower">区间下界下标（含）。</param>
        /// <param name="upper">区间上界下标（含）。</param>
        /// <param name="value">增量。</param>
        /// <returns>实际写入的差分位置个数；区间非法时返回 0。</returns>
        static SizeType Apply(Int32* difference, SizeType count, SizeType lower,
                              SizeType upper, Int32 value) noexcept
        {
            if (difference == nullptr || lower > upper || lower >= count) { return 0; }
            difference[lower] += value;
            SizeType written = 1;
            const SizeType after = upper + 1;
            if (after < count)
            {
                difference[after] -= value;
                ++written;
            }
            return written;
        }
        /// <summary>把差分数组就地还原成前缀和数组。</summary>
        /// <param name="difference">差分数组，会被改写为原数组。</param>
        /// <param name="count">元素个数。</param>
        static void Materialize(Int32* difference, SizeType count) noexcept
        {
            if (difference == nullptr || count < 2) { return; }
            for (SizeType index = 1; index < count; ++index)
            {
                difference[index] += difference[index - 1];
            }
        }
        /// <summary>求还原后数组的最大值（不修改输入）。</summary>
        /// <param name="difference">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大值；参数非法时返回 0。</returns>
        [[nodiscard]] static Int32 MaxValue(const Int32* difference, SizeType count) noexcept
        {
            if (difference == nullptr || count == 0) { return 0; }
            Int32 running = difference[0];
            Int32 best = running;
            for (SizeType index = 1; index < count; ++index)
            {
                running += difference[index];
                if (running > best) { best = running; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/RangeOverlapFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>半开区间 [begin, end) 的重叠判定与合并。</summary>
    /// <remarks>
    /// 半开区间的端点相接不算重叠（[0,10) 与 [10,20) 相邻而不相交），
    /// 这样"把区间首尾拼起来"的连续划分不会被误判成冲突。
    /// begin &gt;= end 的区间视为空区间，与任何区间都不重叠。
    /// </remarks>
    class RangeOverlap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeOverlap() = delete;
        /// <summary>判断两个半开区间是否重叠。</summary>
        /// <param name="firstBegin">第一个区间的起点（含）。</param>
        /// <param name="firstEnd">第一个区间的终点（不含）。</param>
        /// <param name="secondBegin">第二个区间的起点（含）。</param>
        /// <param name="secondEnd">第二个区间的终点（不含）。</param>
        /// <returns>存在公共元素时返回 true。</returns>
        [[nodiscard]] static bool Overlaps(SizeType firstBegin, SizeType firstEnd,
                                           SizeType secondBegin, SizeType secondEnd) noexcept
        {
            if (firstBegin >= firstEnd || secondBegin >= secondEnd) { return false; }
            return firstBegin < secondEnd && secondBegin < firstEnd;
        }
        /// <summary>两个区间重叠时给出合并后的区间。</summary>
        /// <param name="firstBegin">第一个区间的起点（含）。</param>
        /// <param name="firstEnd">第一个区间的终点（不含）。</param>
        /// <param name="secondBegin">第二个区间的起点（含）。</param>
        /// <param name="secondEnd">第二个区间的终点（不含）。</param>
        /// <param name="outBegin">输出合并区间起点。</param>
        /// <param name="outEnd">输出合并区间终点。</param>
        /// <returns>重叠并写入合并结果时返回 true。</returns>
        static bool MergeIfOverlap(SizeType firstBegin, SizeType firstEnd,
                                   SizeType secondBegin, SizeType secondEnd,
                                   SizeType& outBegin, SizeType& outEnd) noexcept
        {
            outBegin = firstBegin;
            outEnd = firstEnd;
            if (!Overlaps(firstBegin, firstEnd, secondBegin, secondEnd)) { return false; }
            if (secondBegin < outBegin) { outBegin = secondBegin; }
            if (secondEnd > outEnd) { outEnd = secondEnd; }
            return true;
        }
        /// <summary>统计与查询区间重叠的区间个数。</summary>
        /// <param name="begins">各区间起点数组。</param>
        /// <param name="ends">各区间终点数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="queryBegin">查询区间起点（含）。</param>
        /// <param name="queryEnd">查询区间终点（不含）。</param>
        /// <returns>重叠的区间个数。</returns>
        static SizeType CountOverlaps(const SizeType* begins, const SizeType* ends,
                                      SizeType count, SizeType queryBegin,
                                      SizeType queryEnd) noexcept
        {
            if (begins == nullptr || ends == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (Overlaps(begins[index], ends[index], queryBegin, queryEnd)) { ++total; }
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/ReflectIndexFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按镜像方式把任意整数下标折回合法范围。</summary>
    /// <remarks>
    /// 端点不重复，周期为 2 * (length - 1)，所以长度 5 的序列 -1 映射到 1、5 映射到 3；
    /// 长度为 1 或 0 时恒为 0。常用于小波与边界延拓，可避免端点被重复加权。
    /// </remarks>
    class ReflectIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReflectIndex() = delete;
        /// <summary>镜像折回 0..length-1。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>镜像后的下标。</returns>
        [[nodiscard]] static SizeType Index(Int64 index, SizeType length) noexcept
        {
            if (length <= 1) { return 0; }
            const Int64 span = static_cast<Int64>(length) - 1;
            const Int64 period = 2 * span;
            Int64 remainder = index % period;
            if (remainder < 0) { remainder += period; }
            if (remainder > span) { remainder = period - remainder; }
            return static_cast<SizeType>(remainder);
        }
        /// <summary>镜像折回后转有符号。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>镜像结果的 Int64 视图。</returns>
        [[nodiscard]] static Int64 Signed(Int64 index, SizeType length) noexcept
        {
            return static_cast<Int64>(Index(index, length));
        }
        /// <summary>把一段下标区间镜像折回合法范围。</summary>
        /// <param name="first">区间起点。</param>
        /// <param name="last">区间终点。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="begin">输出折回后的起点。</param>
        /// <param name="end">输出折回后的终点。</param>
        static void Range(Int64 first, Int64 last, SizeType length, SizeType& begin,
                          SizeType& end) noexcept
        {
            if (length == 0)
            {
                begin = 0;
                end = 0;
                return;
            }
            begin = Index(first, length);
            end = Index(last, length);
            if (begin > end)
            {
                const SizeType temporary = begin;
                begin = end;
                end = temporary;
            }
        }
    };
}

// ---- 合并自 Algorithms/RepeatBlockFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把源数据块重复展开成更长的序列。</summary>
    /// <remarks>
    /// Repeat 负责整数倍展开，目标长度由块长乘重复次数决定；
    /// RepeatToFit 负责"填满给定长度"，最后一次重复可以只写一半。
    /// 两者都按"读下标对块长取模"的顺序前进，所以目标与源是同一块内存
    /// 也能正确展开（写指针始终不小于读指针所覆盖的区域）。
    /// </remarks>
    class RepeatBlock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RepeatBlock() = delete;
        /// <summary>把源块连续重复若干次。</summary>
        /// <param name="destination">目标数组，长度不小于 blockLength * count。</param>
        /// <param name="source">源块起始地址。</param>
        /// <param name="blockLength">块长，必须大于 0。</param>
        /// <param name="count">重复次数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Repeat(Int32* destination, const Int32* source, SizeType blockLength,
                                SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || blockLength == 0) { return 0; }
            const SizeType total = blockLength * count;
            for (SizeType index = 0; index < total; ++index)
            {
                destination[index] = source[index % blockLength];
            }
            return total;
        }
        /// <summary>重复源块直到填满目标长度。</summary>
        /// <param name="destination">目标数组，可与源相同。</param>
        /// <param name="destinationCount">目标元素个数。</param>
        /// <param name="source">源块起始地址。</param>
        /// <param name="blockLength">块长，必须大于 0。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType RepeatToFit(Int32* destination, SizeType destinationCount,
                                     const Int32* source, SizeType blockLength) noexcept
        {
            if (destination == nullptr || source == nullptr || blockLength == 0) { return 0; }
            for (SizeType index = 0; index < destinationCount; ++index)
            {
                destination[index] = source[index % blockLength];
            }
            return destinationCount;
        }
        /// <summary>求覆盖目标长度所需的重复次数。</summary>
        /// <param name="blockLength">块长，必须大于 0。</param>
        /// <param name="targetLength">目标长度。</param>
        /// <returns>向上取整的重复次数；块长为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType CountFor(SizeType blockLength, SizeType targetLength) noexcept
        {
            if (blockLength == 0) { return 0; }
            const SizeType whole = targetLength / blockLength;
            return targetLength % blockLength == 0 ? whole : whole + 1;
        }
    };
}

// ---- 合并自 Algorithms/ResampleLinearFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按给定输出长度做线性插值重采样。</summary>
    /// <remarks>
    /// 步长取 sourceCount / outCount，也就是"每个输出样本跨越多少输入样本"；
    /// 末样本恰好落在输入末尾之外时钳位，因此放大不会读到缓冲区之外。
    /// </remarks>
    class ResampleLinear final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ResampleLinear() = delete;
        /// <summary>计算输入步长。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="outCount">输出样本数。</param>
        /// <returns>每个输出样本对应的输入步长；任一为 0 时返回 0。</returns>
        [[nodiscard]] static Float64 Step(SizeType sourceCount, SizeType outCount) noexcept
        {
            if (sourceCount == 0 || outCount == 0) { return 0.0; }
            return static_cast<Float64>(sourceCount) / static_cast<Float64>(outCount);
        }
        /// <summary>按比例换算输出长度。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="scale">缩放比例，非正数返回 0。</param>
        /// <returns>四舍五入后的输出样本数。</returns>
        [[nodiscard]] static SizeType OutCount(SizeType sourceCount, Float64 scale) noexcept
        {
            if (sourceCount == 0 || !(scale > 0.0)) { return 0; }
            return static_cast<SizeType>(static_cast<Float64>(sourceCount) * scale + 0.5);
        }
        /// <summary>线性插值重采样。</summary>
        /// <param name="destination">目标数组，长度不小于 outCount。</param>
        /// <param name="outCount">输出样本数。</param>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <returns>写入的输出样本数。</returns>
        static SizeType Resample(Float32* destination, SizeType outCount, const Float32* source,
                                 SizeType sourceCount) noexcept
        {
            if (destination == nullptr || source == nullptr || outCount == 0 || sourceCount == 0)
            {
                return 0;
            }
            const Float64 step = Step(sourceCount, outCount);
            for (SizeType index = 0; index < outCount; ++index)
            {
                const Float64 position = static_cast<Float64>(index) * step;
                SizeType low = static_cast<SizeType>(position);
                if (low >= sourceCount) { low = sourceCount - 1; }
                const SizeType high = low + 1 < sourceCount ? low + 1 : low;
                const Float64 fraction = position - static_cast<Float64>(low);
                const Float64 value = source[low] + (static_cast<Float64>(source[high]) -
                                                    source[low]) * (fraction < 0.0 ? 0.0
                                                                                  : fraction);
                destination[index] = static_cast<Float32>(value);
            }
            return outCount;
        }
    };
}

// ---- 合并自 Algorithms/ReverseBitsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把整数的最高位与最低位对调（位反转）。</summary>
    /// <remarks>
    /// 256 项字节反转表在编译期就填好，运行时只剩查表与拼接；
    /// 反转两次必然还原，这条性质可以直接用来校验表本身是否正确。
    /// </remarks>
    class ReverseBits final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseBits() = delete;
        /// <summary>反转 32 位整数的位序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序颠倒后的值。</returns>
        [[nodiscard]] static UInt32 U32(UInt32 value) noexcept
        {
            const ReverseTable& table = GetTable();
            const UInt32 reversed =
                (static_cast<UInt32>(table.entries[value & 0xFFu]) << 24) |
                (static_cast<UInt32>(table.entries[(value >> 8) & 0xFFu]) << 16) |
                (static_cast<UInt32>(table.entries[(value >> 16) & 0xFFu]) << 8) |
                static_cast<UInt32>(table.entries[(value >> 24) & 0xFFu]);
            return reversed;
        }
        /// <summary>反转 64 位整数的位序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序颠倒后的值。</returns>
        [[nodiscard]] static UInt64 U64(UInt64 value) noexcept
        {
            const UInt64 high = static_cast<UInt64>(U32(static_cast<UInt32>(value)));
            const UInt64 low = static_cast<UInt64>(U32(static_cast<UInt32>(value >> 32)));
            return (high << 32) | low;
        }
        /// <summary>反转字节数组中每个字节的位序。</summary>
        /// <param name="destination">目标数组，可与源相同。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的字节数；指针为空时返回 0。</returns>
        static SizeType Bytes(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            const ReverseTable& table = GetTable();
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = table.entries[source[index]];
            }
            return count;
        }
    private:
        struct ReverseTable
        {
            Byte entries[256];
            constexpr ReverseTable() noexcept : entries{}
            {
                for (int index = 0; index < 256; ++index)
                {
                    Byte reversed = 0;
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        if ((static_cast<Byte>(index) & (1u << bit)) != 0)
                        {
                            reversed = static_cast<Byte>(reversed | (1u << (7 - bit)));
                        }
                    }
                    entries[index] = reversed;
                }
            }
        };
        static const ReverseTable& GetTable() noexcept
        {
            static constexpr ReverseTable table{};
            return table;
        }
    };
}

// ---- 合并自 Algorithms/ReverseBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>批量反转数组中的区间与定长块。</summary>
    /// <remarks>
    /// 反转一律按半开区间 [begin, end) 处理，双指针向中间靠拢，零分配。
    /// ReverseEvery 只反转完整的块，尾部不足一块的元素保持原位，因此
    /// 对"按固定块长切分的数据"重复调用是幂等的；ReverseTail 用长度描述
    /// 末尾区间，长度超过数组时自动钳到整个数组。
    /// </remarks>
    class ReverseBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseBlocks() = delete;
        /// <summary>反转任意半开区间。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <returns>被反转的元素个数；区间为空时返回 0。</returns>
        static SizeType ReverseRange(Int32* values, SizeType begin, SizeType end) noexcept
        {
            if (values == nullptr || end <= begin) { return 0; }
            SizeType low = begin;
            SizeType high = end - 1;
            while (low < high)
            {
                const Int32 temp = values[low];
                values[low] = values[high];
                values[high] = temp;
                ++low;
                --high;
            }
            return end - begin;
        }
        /// <summary>把数组按固定块长逐块反转。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="block">块长，必须大于 0。</param>
        /// <returns>被反转的完整块数；尾部不足一块的元素不动。</returns>
        static SizeType ReverseEvery(Int32* values, SizeType count, SizeType block) noexcept
        {
            if (values == nullptr || block == 0) { return 0; }
            const SizeType blocks = count / block;
            for (SizeType index = 0; index < blocks; ++index)
            {
                ReverseRange(values, index * block, (index + 1) * block);
            }
            return blocks;
        }
        /// <summary>反转数组末尾给定长度的区间。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="tail">末尾区间长度，超过 count 时取 count。</param>
        /// <returns>被反转的元素个数。</returns>
        static SizeType ReverseTail(Int32* values, SizeType count, SizeType tail) noexcept
        {
            if (values == nullptr || count == 0 || tail == 0) { return 0; }
            const SizeType length = tail < count ? tail : count;
            ReverseRange(values, count - length, count);
            return length;
        }
    };
}

// ---- 合并自 Algorithms/RgbaPremultiplyFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>RGBA 像素的预乘与反预乘。</summary>
    /// <remarks>
    /// 预乘后颜色通道都乘上了 alpha，叠加时可以直接相加而无需每像素一次乘法；
    /// 除法用 +127 做四舍五入，反预乘对 alpha 为 0 的像素返回全 0，
    /// 并把超过 255 的结果钳住，避免系数放大后溢出。
    /// </remarks>
    class RgbaPremultiply final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RgbaPremultiply() = delete;
        /// <summary>把源像素预乘 alpha 后写入目标。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 4。</param>
        /// <param name="source">源 RGBA 像素。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>处理的像素个数；指针为空时返回 0。</returns>
        static SizeType Premultiply(Byte* destination, const Byte* source,
                                    SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const SizeType offset = index * 4;
                const UInt32 alpha = source[offset + 3];
                for (SizeType channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = source[offset + channel];
                    destination[offset + channel] =
                        static_cast<Byte>((value * alpha + 127u) / 255u);
                }
                destination[offset + 3] = static_cast<Byte>(alpha);
            }
            return pixelCount;
        }
        /// <summary>把预乘像素还原成直通像素。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 4。</param>
        /// <param name="source">预乘后的 RGBA 像素。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>处理的像素个数；指针为空时返回 0。</returns>
        static SizeType Unpremultiply(Byte* destination, const Byte* source,
                                      SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const SizeType offset = index * 4;
                const UInt32 alpha = source[offset + 3];
                for (SizeType channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = source[offset + channel];
                    const UInt32 restored =
                        alpha == 0 ? 0 : (value * 255u + alpha / 2u) / alpha;
                    destination[offset + channel] =
                        static_cast<Byte>(restored > 255u ? 255u : restored);
                }
                destination[offset + 3] = static_cast<Byte>(alpha);
            }
            return pixelCount;
        }
        /// <summary>就地预乘。</summary>
        /// <param name="pixels">RGBA 像素数组，会被改写。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>处理的像素个数；指针为空时返回 0。</returns>
        static SizeType Array(Byte* pixels, SizeType pixelCount) noexcept
        {
            if (pixels == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const SizeType offset = index * 4;
                const UInt32 alpha = pixels[offset + 3];
                for (SizeType channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = pixels[offset + channel];
                    pixels[offset + channel] =
                        static_cast<Byte>((value * alpha + 127u) / 255u);
                }
            }
            return pixelCount;
        }
    };
}

// ---- 合并自 Algorithms/RgbToYuvFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把 8 位 RGB 像素转成 YUV 三分量。</summary>
    /// <remarks>
    /// 亮度落在 0..1，色度以 0.5 为中点（即已加偏移的 U / V），
    /// 灰色像素因此得到 0.5 / 0.5 的中性色度；系数分别取 BT.601 与 BT.709。
    /// </remarks>
    class RgbToYuv final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RgbToYuv() = delete;
        /// <summary>把 8 位分量归一化到 0..1。</summary>
        /// <param name="value">8 位分量。</param>
        /// <returns>归一化结果。</returns>
        [[nodiscard]] static Float32 ToFloat(Byte value) noexcept
        {
            return static_cast<Float32>(static_cast<Float64>(value) / 255.0);
        }
        /// <summary>按 BT.601 系数转换一个像素。</summary>
        /// <param name="red">红色分量，0..255。</param>
        /// <param name="green">绿色分量，0..255。</param>
        /// <param name="blue">蓝色分量，0..255。</param>
        /// <param name="luminance">输出亮度。</param>
        /// <param name="chromaU">输出 U 色度。</param>
        /// <param name="chromaV">输出 V 色度。</param>
        static void Convert601(Byte red, Byte green, Byte blue, Float32& luminance,
                               Float32& chromaU, Float32& chromaV) noexcept
        {
            const Float64 r = ToFloat(red);
            const Float64 g = ToFloat(green);
            const Float64 b = ToFloat(blue);
            luminance = static_cast<Float32>(0.299 * r + 0.587 * g + 0.114 * b);
            chromaU = static_cast<Float32>(-0.168736 * r - 0.331264 * g + 0.5 * b + 0.5);
            chromaV = static_cast<Float32>(0.5 * r - 0.418688 * g - 0.081312 * b + 0.5);
        }
        /// <summary>按 BT.709 系数转换一个像素。</summary>
        /// <param name="red">红色分量，0..255。</param>
        /// <param name="green">绿色分量，0..255。</param>
        /// <param name="blue">蓝色分量，0..255。</param>
        /// <param name="luminance">输出亮度。</param>
        /// <param name="chromaU">输出 U 色度。</param>
        /// <param name="chromaV">输出 V 色度。</param>
        static void Convert709(Byte red, Byte green, Byte blue, Float32& luminance,
                               Float32& chromaU, Float32& chromaV) noexcept
        {
            const Float64 r = ToFloat(red);
            const Float64 g = ToFloat(green);
            const Float64 b = ToFloat(blue);
            luminance = static_cast<Float32>(0.2126 * r + 0.7152 * g + 0.0722 * b);
            chromaU = static_cast<Float32>(-0.114572 * r - 0.385428 * g + 0.5 * b + 0.5);
            chromaV = static_cast<Float32>(0.5 * r - 0.454153 * g - 0.045847 * b + 0.5);
        }
    };
}

// ---- 合并自 Algorithms/RmsFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>浮点样本的均方根、峰值与按峰归一化。</summary>
    /// <remarks>
    /// 平方和用双精度累加，避免长音频块上单精度的相对误差累积；
    /// 峰值取绝对值最大者，归一化时若峰值为 0 则保持原样不动，不做除零。
    /// </remarks>
    class Rms final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Rms() = delete;
        /// <summary>计算均方根。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>均方根；空指针或个数为 0 返回 0。</returns>
        [[nodiscard]] static Float32 Compute(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 sample = values[index];
                total += sample * sample;
            }
            return static_cast<Float32>(std::sqrt(total / static_cast<Float64>(count)));
        }
        /// <summary>求绝对值最大的样本。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>峰值（非负）；空指针或个数为 0 返回 0。</returns>
        [[nodiscard]] static Float32 Peak(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float32 peak = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 magnitude = values[index] < 0.0f ? -values[index] : values[index];
                if (magnitude > peak) { peak = magnitude; }
            }
            return peak;
        }
        /// <summary>就地按峰值归一化到 [-1, 1]。</summary>
        /// <param name="values">样本数组，原地改写。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>归一化使用的峰值；峰值为 0 时不做任何改写。</returns>
        static Float32 Normalize(Float32* values, SizeType count) noexcept
        {
            const Float32 peak = Peak(values, count);
            if (values == nullptr || peak <= 0.0f) { return peak; }
            const Float32 scale = 1.0f / peak;
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] *= scale;
            }
            return peak;
        }
    };
}

// ---- 合并自 Algorithms/RollingHashFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>多项式滚动哈希（Rabin-Karp 风格）。</summary>
    /// <remarks>
    /// 约定 h = d[0] * base^(n-1) + ... + d[n-1]，全部运算在 64 位上自然溢出取模；
    /// 滑动一个元素时先减掉头部的 base^(n-1) 贡献，再乘 base 并加上新元素，
    /// 因此每次滑动只需常数时间。base 建议取奇数大质数。
    /// </remarks>
    class RollingHashOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RollingHashOps() = delete;
        /// <summary>计算整段数据的多项式哈希。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="base">多项式底数，应从奇数大质数中选取。</param>
        /// <returns>64 位哈希值；空指针返回 0。</returns>
        [[nodiscard]] static UInt64 Hash(const Byte* data, SizeType length, UInt64 base) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt64 hash = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                hash = hash * base + data[index];
            }
            return hash;
        }
        /// <summary>在已有哈希上滑出一个字节并滑入一个字节。</summary>
        /// <param name="hash">当前窗口的哈希值。</param>
        /// <param name="outgoing">离开窗口的字节。</param>
        /// <param name="incoming">进入窗口的字节。</param>
        /// <param name="leadingPower">base 的 (窗口长度 - 1) 次幂。</param>
        /// <param name="base">多项式底数，须与计算 hash 时一致。</param>
        /// <returns>滑动后的哈希值。</returns>
        [[nodiscard]] static UInt64 Roll(UInt64 hash, UInt64 outgoing, UInt64 incoming,
                                         UInt64 leadingPower, UInt64 base) noexcept
        {
            return (hash - outgoing * leadingPower) * base + incoming;
        }
        /// <summary>求底数的整数次幂（64 位自然溢出）。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>base 的 exponent 次幂。</returns>
        [[nodiscard]] static UInt64 Pow(UInt64 base, SizeType exponent) noexcept
        {
            UInt64 result = 1;
            UInt64 factor = base;
            SizeType remaining = exponent;
            while (remaining != 0)
            {
                if ((remaining & 1u) != 0) { result *= factor; }
                factor *= factor;
                remaining >>= 1;
            }
            return result;
        }
    };
}

// ---- 合并自 Algorithms/RotateArrayFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>数组旋转（三次反转，零额外空间）。</summary>
    /// <remarks>
    /// 左旋 k 等价于"前 k 个反转 + 剩余反转 + 整体反转"，
    /// 总移动次数为 n+k 量级，且只有顺序访问，缓存友好。
    /// </remarks>
    class RotateArray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateArray() = delete;
        /// <summary>左旋数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">左移步数（自动对 count 取模）。</param>
        /// <returns>实际移动的步数。</returns>
        static SizeType RotateLeft(Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            const SizeType steps = k % count;
            if (steps == 0) { return 0; }
            Reverse(data, 0, steps);
            Reverse(data, steps, count);
            Reverse(data, 0, count);
            return steps;
        }
        /// <summary>右旋数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">右移步数（自动对 count 取模）。</param>
        /// <returns>实际移动的步数。</returns>
        static SizeType RotateRight(Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            const SizeType steps = k % count;
            if (steps == 0) { return 0; }
            return RotateLeft(data, count, count - steps);
        }
        /// <summary>区间反转 [begin, end)。</summary>
        /// <param name="data">数组。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <returns>交换次数。</returns>
        static SizeType Reverse(Int32* data, SizeType begin, SizeType end) noexcept
        {
            if (data == nullptr || begin >= end) { return 0; }
            SizeType swaps = 0;
            SizeType left = begin;
            SizeType right = end - 1;
            while (left < right)
            {
                const Int32 temporary = data[left];
                data[left] = data[right];
                data[right] = temporary;
                ++left;
                --right;
                ++swaps;
            }
            return swaps;
        }
        /// <summary>判断数组是否为另一个数组的旋转。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">左移步数。</param>
        /// <returns>旋转后是否回到原序（用于自检）。</returns>
        [[nodiscard]] static bool IsIdentity(const Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count == 0) { return true; }
            const SizeType steps = k % count;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] != data[(i + steps) % count]) { return false; }
            }
            return true;
        }
    };
}

// ---- 合并自 Algorithms/RunLengthCountFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>字节序列的游程统计。</summary>
    /// <remarks>
    /// 只统计不展开：压缩率估算、位图分析等场景只需要段数与最长段，
    /// 因此单遍扫描时只维护当前段长与两个累加量。
    /// </remarks>
    class RunLengthCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthCount() = delete;
        /// <summary>统计游程段数。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>段数（空输入返回 0）。</returns>
        [[nodiscard]] static SizeType Count(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[i - 1]) { ++runs; }
            }
            return runs;
        }
        /// <summary>统计最长游程长度。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>最长段长（空输入返回 0）。</returns>
        [[nodiscard]] static SizeType MaxRun(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] == data[i - 1]) { ++current; }
                else
                {
                    if (current > best) { best = current; }
                    current = 1;
                }
            }
            return current > best ? current : best;
        }
        /// <summary>取第 index 段的起点与长度。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="index">0 基段号。</param>
        /// <param name="offset">输出段起点。</param>
        /// <param name="length">输出段长度。</param>
        /// <param name="value">输出段字节值。</param>
        /// <returns>段存在返回 true。</returns>
        static bool RunAt(const Byte* data, SizeType count, SizeType index, SizeType& offset,
                          SizeType& length, Byte& value) noexcept
        {
            offset = 0;
            length = 0;
            value = 0;
            if (data == nullptr || count == 0) { return false; }
            SizeType current = 0;
            SizeType begin = 0;
            for (SizeType i = 1; i <= count; ++i)
            {
                const bool boundary = i == count || data[i] != data[begin];
                if (!boundary) { continue; }
                if (current == index)
                {
                    offset = begin;
                    length = i - begin;
                    value = data[begin];
                    return true;
                }
                ++current;
                begin = i;
            }
            return false;
        }
        /// <summary>估算 RLE 编码后的字节数（每段 value+len 两字节）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] static SizeType EstimateEncodedSize(const Byte* data, SizeType count) noexcept
        {
            return Count(data, count) * 2u;
        }
    };
}

// ---- 合并自 Algorithms/ScatterIndicesFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按索引表把源元素写到目标数组的指定位置。</summary>
    /// <remarks>
    /// 与收集互逆：源的第 i 个元素落到目标的 indices[i] 位置。
    /// 越界索引被跳过，未触及的目标位置保持原值，调用方可用 FillDefault
    /// 先把目标刷成已知基线。ScatterOr 用按位或累加，适合把多路稀疏贡献
    /// 叠加到同一张目标表上而不互相覆盖。
    /// </remarks>
    class ScatterIndices final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScatterIndices() = delete;
        /// <summary>按索引表写入元素，覆盖目标原值。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationCount">目标数组长度，用于越界检查。</param>
        /// <param name="source">源数组。</param>
        /// <param name="indices">索引表。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType Scatter(Int32* destination, SizeType destinationCount,
                                const Int32* source, const SizeType* indices,
                                SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || indices == nullptr) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = indices[index];
                if (position >= destinationCount) { continue; }
                destination[position] = source[index];
                ++written;
            }
            return written;
        }
        /// <summary>按索引表把元素按位或进目标。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationCount">目标数组长度，用于越界检查。</param>
        /// <param name="source">源数组。</param>
        /// <param name="indices">索引表。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType ScatterOr(Int32* destination, SizeType destinationCount,
                                  const Int32* source, const SizeType* indices,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || indices == nullptr) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = indices[index];
                if (position >= destinationCount) { continue; }
                destination[position] = destination[position] | source[index];
                ++written;
            }
            return written;
        }
        /// <summary>把目标数组整体填成给定基线值。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">填充值。</param>
        /// <returns>被填充的元素个数。</returns>
        static SizeType FillDefault(Int32* destination, SizeType count, Int32 value) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { destination[index] = value; }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/SieveWheelFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>6k±1 轮式素数筛。</summary>
    /// <remarks>
    /// 只为 6k+5 与 6k+7 两个候选位建表（其余整数必被 2 或 3 整除），
    /// 空间约为朴素筛的三分之一；标记从 p*p 起按 6p 的步长推进。
    /// </remarks>
    class SieveWheel final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SieveWheel() = delete;
        /// <summary>所需位图长度（字节数）。</summary>
        /// <param name="limit">筛上界。</param>
        /// <returns>位图字节数。</returns>
        [[nodiscard]] static SizeType SlotCount(UInt32 limit) noexcept
        {
            return static_cast<SizeType>(limit / 3) + 4;
        }
        /// <summary>筛出不超过 limit 的全部素数。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="flags">工作位图，长度不小于 SlotCount(limit)。</param>
        /// <returns>写入的素数个数（不超过 capacity）。</returns>
        static SizeType Primes(UInt32 limit, UInt32* output, SizeType capacity, Byte* flags)
        {
            if (output == nullptr || flags == nullptr) { return 0; }
            SizeType written = 0;
            if (limit >= 2)
            {
                if (written >= capacity) { return written; }
                output[written++] = 2;
            }
            if (limit >= 3)
            {
                if (written >= capacity) { return written; }
                output[written++] = 3;
            }
            if (limit < 5) { return written; }
            const SizeType slots = BuildSieve(limit, flags);
            for (SizeType slot = 0; slot < slots; ++slot)
            {
                if (flags[slot] == 0) { continue; }
                if (written >= capacity) { break; }
                output[written++] = ValueOf(slot);
            }
            return written;
        }
        /// <summary>统计不超过 limit 的素数个数。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <param name="flags">工作位图，长度不小于 SlotCount(limit)。</param>
        /// <returns>素数个数。</returns>
        static SizeType Count(UInt32 limit, Byte* flags)
        {
            if (flags == nullptr) { return 0; }
            SizeType total = 0;
            if (limit >= 2) { ++total; }
            if (limit >= 3) { ++total; }
            if (limit < 5) { return total; }
            const SizeType slots = BuildSieve(limit, flags);
            for (SizeType slot = 0; slot < slots; ++slot)
            {
                total += flags[slot] != 0 ? 1u : 0u;
            }
            return total;
        }
        /// <summary>判断是否为素数（复用调用方位图）。</summary>
        /// <param name="value">待判断的数。</param>
        /// <param name="flags">工作位图，长度不小于 SlotCount(value)。</param>
        /// <returns>是素数返回 true。</returns>
        static bool IsPrime(UInt32 value, Byte* flags)
        {
            if (flags == nullptr || value < 2) { return false; }
            if (value == 2 || value == 3) { return true; }
            if (value % 2 == 0 || value % 3 == 0) { return false; }
            const SizeType slots = BuildSieve(value, flags);
            const SizeType slot = SlotOf(value);
            return slot < slots && flags[slot] != 0;
        }
    private:
        /// <summary>构造位图，返回有效槽数。</summary>
        /// <param name="limit">筛上界。</param>
        /// <param name="flags">位图。</param>
        /// <returns>有效槽数。</returns>
        static SizeType BuildSieve(UInt32 limit, Byte* flags)
        {
            const SizeType slots = SlotCount(limit);
            for (SizeType i = 0; i < slots; ++i) { flags[i] = 1; }
            for (SizeType slot = 0; slot < slots; ++slot)
            {
                const UInt32 prime = ValueOf(slot);
                if (static_cast<UInt64>(prime) * prime > limit)
                {
                    return SlotsUpTo(limit);
                }
                if (flags[slot] == 0) { continue; }
                // 只需划掉不小于 p*p 的奇数倍数；只有与 6 互质的倍数才是候选位。
                const UInt64 step = static_cast<UInt64>(prime) * 2ull;
                for (UInt64 value = static_cast<UInt64>(prime) * prime; value <= limit; value += step)
                {
                    const UInt32 residue = static_cast<UInt32>(value % 6ull);
                    if (residue == 1u || residue == 5u)
                    {
                        flags[SlotOf(static_cast<UInt32>(value))] = 0;
                    }
                }
            }
            return SlotsUpTo(limit);
        }
        /// <summary>槽位对应的数值。</summary>
        /// <param name="slot">槽位下标。</param>
        /// <returns>数值（6k+5 或 6k+7）。</returns>
        [[nodiscard]] static UInt32 ValueOf(SizeType slot) noexcept
        {
            return static_cast<UInt32>(6 * (slot / 2) + ((slot % 2 == 0) ? 5 : 7));
        }
        /// <summary>候选值对应的槽位。</summary>
        /// <param name="value">候选值（必须与 6 互质且 >= 5）。</param>
        /// <returns>槽位下标。</returns>
        [[nodiscard]] static SizeType SlotOf(UInt32 value) noexcept
        {
            if (value % 6u == 5u) { return static_cast<SizeType>((value - 5) / 6) * 2; }
            return static_cast<SizeType>((value - 7) / 6) * 2 + 1;
        }
        /// <summary>不超过 limit 的槽数。</summary>
        /// <param name="limit">上界。</param>
        /// <returns>槽数。</returns>
        [[nodiscard]] static SizeType SlotsUpTo(UInt32 limit) noexcept
        {
            UInt32 last = limit;
            while (last >= 5 && last % 6u != 1u && last % 6u != 5u) { --last; }
            if (last < 5) { return 0; }
            return SlotOf(last) + 1;
        }
    };
}

// ---- 合并自 Algorithms/SiftDownArrayFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>在定长数组内完成最大堆的下沉与局部修复。</summary>
    /// <remarks>
    /// 下沉总是与较大的那个子节点交换，这样一次交换就把待修元素推进到
    /// 仍然是堆的一侧。count 是硬边界：越过后不读不写，
    /// 所以可以直接在"有效长度"小于容量时原地修复。
    /// </remarks>
    class SiftDownArray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftDownArray() = delete;
        /// <summary>在 [0, count) 上对 root 下沉。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="root">开始下沉的下标。</param>
        /// <param name="count">堆的元素个数。</param>
        /// <returns>下沉结束后的下标；参数非法时返回 0 或 count。</returns>
        static SizeType Apply(Int32* heap, SizeType root, SizeType count) noexcept
        {
            if (heap == nullptr || count == 0) { return 0; }
            if (root >= count) { return count; }
            SizeType current = root;
            while (true)
            {
                const SizeType left = current * 2 + 1;
                if (left >= count) { break; }
                SizeType chosen = left;
                const SizeType right = left + 1;
                if (right < count && heap[right] > heap[left]) { chosen = right; }
                if (!(heap[chosen] > heap[current])) { break; }
                const Int32 temporary = heap[current];
                heap[current] = heap[chosen];
                heap[chosen] = temporary;
                current = chosen;
            }
            return current;
        }
        /// <summary>从 startRoot 起向上依次下沉，把数组修成最大堆。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="startRoot">起始内部节点下标，小于叶子起点才有效。</param>
        /// <returns>实际处理的内部节点个数。</returns>
        static SizeType BuildPartially(Int32* heap, SizeType count,
                                       SizeType startRoot) noexcept
        {
            const SizeType leaves = LeafIndex(count);
            if (heap == nullptr || leaves == 0) { return 0; }
            const SizeType start = startRoot < leaves ? startRoot : leaves - 1;
            SizeType processed = 0;
            for (SizeType node = start + 1; node > 0; --node)
            {
                Apply(heap, node - 1, count);
                ++processed;
            }
            return processed;
        }
        /// <summary>求第一个叶子节点的下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>叶子起点下标；count 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType LeafIndex(SizeType count) noexcept
        {
            return count / 2;
        }
    };
}

// ---- 合并自 Algorithms/SiftUpFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把最大堆中某下标处的元素上浮到合适位置。</summary>
    /// <remarks>
    /// 下标 index 的父节点是 (index - 1) / 2，上浮路径完全由除法给出，
    /// 不需要辅助栈。方法返回最终落点，调用方据此记录元素被提到了哪里。
    /// 越界下标原样返回，空指针返回 0，因此可以无条件调用。
    /// </remarks>
    class SiftUp final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftUp() = delete;
        /// <summary>上浮 [0, count) 堆中 index 处的元素。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="index">待上浮元素的下标。</param>
        /// <param name="count">堆的元素个数。</param>
        /// <returns>上浮结束后的下标；参数非法时返回 0 或 count。</returns>
        static SizeType Apply(Int32* heap, SizeType index, SizeType count) noexcept
        {
            if (heap == nullptr || count == 0) { return 0; }
            if (index >= count) { return count; }
            SizeType current = index;
            while (current > 0)
            {
                const SizeType parent = (current - 1) / 2;
                if (!CompareAndSwap(heap, parent, current)) { break; }
                current = parent;
            }
            return current;
        }
        /// <summary>父小于子时交换两者。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="parent">父节点下标。</param>
        /// <param name="child">子节点下标。</param>
        /// <returns>发生交换返回 true，否则返回 false。</returns>
        static bool CompareAndSwap(Int32* heap, SizeType parent, SizeType child) noexcept
        {
            if (heap == nullptr) { return false; }
            if (!(heap[parent] < heap[child])) { return false; }
            const Int32 temporary = heap[parent];
            heap[parent] = heap[child];
            heap[child] = temporary;
            return true;
        }
        /// <summary>求下标在完全二叉树中的层号。</summary>
        /// <param name="index">节点下标。</param>
        /// <returns>层号，根节点为 0。</returns>
        [[nodiscard]] static SizeType Depth(SizeType index) noexcept
        {
            SizeType depth = 0;
            SizeType cursor = index;
            while (cursor > 0)
            {
                cursor = (cursor - 1) / 2;
                ++depth;
            }
            return depth;
        }
    };
}

// ---- 合并自 Algorithms/SignCopyFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把幅值与符号分开处理：绝对值取自源，符号取自参考数组。</summary>
    /// <remarks>
    /// 相位重建、符号恢复这类场景常常只有幅值和另算的符号，
    /// 这里用一次条件取负就能拼回带符号的值。
    /// 幅值先提升到 64 位，Int32 的最小值取绝对值也不会溢出，
    /// 超过 Int32 最大值时饱和到最大值。参考值为 0 时视为正号。
    /// </remarks>
    class SignCopy final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SignCopy() = delete;
        /// <summary>按参考符号把源的幅值写入目标。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">幅值来源数组。</param>
        /// <param name="reference">符号参考数组，负值表示取负。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* source,
                              const Int32* reference, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || reference == nullptr)
            {
                return 0;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = source[index];
                const Int64 magnitude = value < 0 ? -value : value;
                const Int64 signedValue = reference[index] < 0 ? -magnitude : magnitude;
                destination[index] = static_cast<Int32>(
                    signedValue > 2147483647LL ? 2147483647LL
                                               : (signedValue < -2147483648LL ? -2147483648LL
                                                                              : signedValue));
            }
            return count;
        }
        /// <summary>统计负值元素个数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>负值个数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType CountNegative(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0) { ++total; }
            }
            return total;
        }
        /// <summary>求最大绝对值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对值；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 AbsMax(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                const UInt64 magnitude = static_cast<UInt64>(value < 0 ? -value : value);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}

// ---- 合并自 Algorithms/SipRoundFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>SipHash 的轮函数与消息异或步骤。</summary>
    /// <remarks>
    /// 一轮由两个"加法 - 旋转 - 异或"半轮组成，四个 64 位字互相搅拌；
    /// 旋转量 13/16/17/21 与 32 位的对调是 SipHash 规范的一部分，不可改动，
    /// 否则结果与标准实现不兼容。
    /// </remarks>
    class SipRoundOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SipRoundOps() = delete;
        /// <summary>执行一次完整的 SipRound。</summary>
        /// <param name="v0">状态字 v0，会被改写。</param>
        /// <param name="v1">状态字 v1，会被改写。</param>
        /// <param name="v2">状态字 v2，会被改写。</param>
        /// <param name="v3">状态字 v3，会被改写。</param>
        static void SipRound(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
        {
            v0 += v1;
            v1 = Rotl(v1, 13);
            v1 ^= v0;
            v0 = Rotl(v0, 32);
            v2 += v3;
            v3 = Rotl(v3, 16);
            v3 ^= v2;
            v0 += v3;
            v3 = Rotl(v3, 21);
            v3 ^= v0;
            v2 += v1;
            v1 = Rotl(v1, 17);
            v1 ^= v2;
            v2 = Rotl(v2, 32);
        }
        /// <summary>执行一轮的前半部分（两个半轮）。</summary>
        /// <param name="v0">状态字 v0，会被改写。</param>
        /// <param name="v1">状态字 v1，会被改写。</param>
        /// <param name="v2">状态字 v2，会被改写。</param>
        /// <param name="v3">状态字 v3，会被改写。</param>
        static void HalfRound(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
        {
            v0 += v1;
            v1 = Rotl(v1, 13);
            v1 ^= v0;
            v0 = Rotl(v0, 32);
            v2 += v3;
            v3 = Rotl(v3, 16);
            v3 ^= v2;
        }
        /// <summary>把两字消息块异或进状态。</summary>
        /// <param name="v0">状态字 v0，会被改写。</param>
        /// <param name="v1">状态字 v1，会被改写。</param>
        /// <param name="v2">状态字 v2，会被改写。</param>
        /// <param name="v3">状态字 v3，会被改写。</param>
        /// <param name="first">消息块的低 64 位。</param>
        /// <param name="second">消息块的高 64 位。</param>
        static void XorState(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3,
                             UInt64 first, UInt64 second) noexcept
        {
            v3 ^= second;
            v2 ^= first;
            v1 ^= second;
            v0 ^= first;
        }
    private:
        static UInt64 Rotl(UInt64 value, int bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }
    };
}

// ---- 合并自 Algorithms/SobelMagnitudeFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用 Sobel 核求灰度图的梯度幅值（采样坐标一律钳位，无需补边）。</summary>
    class SobelMagnitude final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SobelMagnitude() = delete;
        /// <summary>单个像素的梯度幅值。</summary>
        /// <param name="image">灰度图，按行优先存放。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <param name="x">像素列下标，越界时钳位。</param>
        /// <param name="y">像素行下标，越界时钳位。</param>
        /// <returns>梯度幅值。</returns>
        static Float32 MagnitudeAt(const Float32* image, SizeType width, SizeType height,
                                   SizeType x, SizeType y) noexcept
        {
            if (image == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Int64 cx = static_cast<Int64>(x < width ? x : width - 1);
            const Int64 cy = static_cast<Int64>(y < height ? y : height - 1);
            const Float64 topLeft = Fetch(image, width, height, cx - 1, cy - 1);
            const Float64 topCenter = Fetch(image, width, height, cx, cy - 1);
            const Float64 topRight = Fetch(image, width, height, cx + 1, cy - 1);
            const Float64 midLeft = Fetch(image, width, height, cx - 1, cy);
            const Float64 midRight = Fetch(image, width, height, cx + 1, cy);
            const Float64 bottomLeft = Fetch(image, width, height, cx - 1, cy + 1);
            const Float64 bottomCenter = Fetch(image, width, height, cx, cy + 1);
            const Float64 bottomRight = Fetch(image, width, height, cx + 1, cy + 1);
            const Float64 gradientX = topRight + 2.0 * midRight + bottomRight -
                                      (topLeft + 2.0 * midLeft + bottomLeft);
            const Float64 gradientY = bottomLeft + 2.0 * bottomCenter + bottomRight -
                                      (topLeft + 2.0 * topCenter + topRight);
            return static_cast<Float32>(std::sqrt(gradientX * gradientX + gradientY * gradientY));
        }
        /// <summary>整行的梯度幅值。</summary>
        /// <param name="destination">目标数组，长度不小于 width。</param>
        /// <param name="image">灰度图，按行优先存放。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <param name="y">行下标，越界时钳位。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType MagnitudeRow(Float32* destination, const Float32* image, SizeType width,
                                     SizeType height, SizeType y) noexcept
        {
            if (destination == nullptr || image == nullptr || width == 0) { return 0; }
            for (SizeType column = 0; column < width; ++column)
            {
                destination[column] = MagnitudeAt(image, width, height, column, y);
            }
            return width;
        }
        /// <summary>全图最大梯度幅值。</summary>
        /// <param name="image">灰度图，按行优先存放。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <returns>最大幅值。</returns>
        [[nodiscard]] static Float32 MaxMagnitude(const Float32* image, SizeType width,
                                                  SizeType height) noexcept
        {
            if (image == nullptr || width == 0 || height == 0) { return 0.0f; }
            Float32 largest = 0.0f;
            for (SizeType row = 0; row < height; ++row)
            {
                for (SizeType column = 0; column < width; ++column)
                {
                    const Float32 magnitude = MagnitudeAt(image, width, height, column, row);
                    if (magnitude > largest) { largest = magnitude; }
                }
            }
            return largest;
        }
    private:
        /// <summary>取钳位坐标处的像素值。</summary>
        static Float64 Fetch(const Float32* image, SizeType width, SizeType height, Int64 x,
                             Int64 y) noexcept
        {
            const Int64 lastX = static_cast<Int64>(width) - 1;
            const Int64 lastY = static_cast<Int64>(height) - 1;
            const Int64 column = x < 0 ? 0 : (x > lastX ? lastX : x);
            const Int64 row = y < 0 ? 0 : (y > lastY ? lastY : y);
            return static_cast<Float64>(image[row * static_cast<Int64>(width) + column]);
        }
    };
}

// ---- 合并自 Algorithms/SoftClipFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>用平滑曲线把超量程样本压回 ±1。</summary>
    /// <remarks>
    /// 两个近似都满足奇对称、过原点、在 0 处斜率恒为 1，因此小信号不会被改变；
    /// TanhApprox 是有理近似，永远到不了 ±1；Cubic 在 ±1 处斜率为 0 后保持常数，
    /// 因此超过 1 的输入输出严格饱和在 2/3。
    /// </remarks>
    class SoftClip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SoftClip() = delete;
        /// <summary>tanh 的有理近似 x / (1 + |x|)。</summary>
        /// <param name="value">输入样本。</param>
        /// <returns>限幅结果，取值范围 (-1, 1)。</returns>
        [[nodiscard]] static Float32 TanhApprox(Float32 value) noexcept
        {
            const Float64 magnitude = value < 0.0f ? -static_cast<Float64>(value) : value;
            return static_cast<Float32>(static_cast<Float64>(value) / (1.0 + magnitude));
        }
        /// <summary>三次软限幅 x - x^3 / 3。</summary>
        /// <param name="value">输入样本。</param>
        /// <returns>限幅结果，超过 ±1 时饱和在 ±2/3。</returns>
        [[nodiscard]] static Float32 Cubic(Float32 value) noexcept
        {
            const Float64 magnitude = value < 0.0f ? -static_cast<Float64>(value) : value;
            if (magnitude >= 1.0) { return value < 0.0f ? -0.6666666666666666f
                                                        : 0.6666666666666666f; }
            return static_cast<Float32>(static_cast<Float64>(value) -
                                        static_cast<Float64>(value) * magnitude * magnitude / 3.0);
        }
        /// <summary>对整段样本做增益加软限幅。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="drive">前置增益，1 表示不放大。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              Float32 drive) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = TanhApprox(source[index] * drive);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/SortedDedupFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>在已升序排列的数组上就地去掉重复元素。</summary>
    /// <remarks>
    /// 写指针最多追到读指针的位置，所以不需要额外缓冲；返回的新长度
    /// 之后的元素已是残留值，调用方只应访问前新长度个元素。
    /// 前提是输入有序：无序输入不会崩溃，但结果只是"相邻去重"。
    /// </remarks>
    class SortedDedup final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedDedup() = delete;
        /// <summary>就地去除相邻重复元素。</summary>
        /// <param name="values">已升序排列的数组，会被就地压缩。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数。</returns>
        static SizeType Dedup(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType write = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] != values[write - 1])
                {
                    values[write] = values[index];
                    ++write;
                }
            }
            return write;
        }
        /// <summary>统计不重复元素的个数，不改写数组。</summary>
        /// <param name="values">已升序排列的数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>不同取值的个数。</returns>
        [[nodiscard]] static SizeType CountUnique(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType unique = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] != values[index - 1]) { ++unique; }
            }
            return unique;
        }
        /// <summary>从尾部扫描找出某个值最后一次出现的位置。</summary>
        /// <param name="values">已升序排列的数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待查找的值。</param>
        /// <returns>下标；未找到或参数为空时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType LastIndex(const Int32* values, SizeType count,
                                                Int32 value) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType index = count;
            while (index > 0)
            {
                --index;
                if (values[index] == value) { return index; }
                if (values[index] < value) { return InvalidIndex; }
            }
            return InvalidIndex;
        }
    };
}

// ---- 合并自 Algorithms/SparseIndexOfFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>稀疏数组的下标收集与就地压缩。</summary>
    /// <remarks>
    /// 稀疏数组（大部分为零）遍历时最贵的不是比较而是把零也读进缓存行；
    /// 这里把"收集非零下标"与"压缩掉零元素"分成两个入口，
    /// 前者输出下标数组供后续按需访问，后者只做一次顺序搬移，零额外空间。
    /// </remarks>
    class SparseIndexOf final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SparseIndexOf() = delete;
        /// <summary>收集所有非零元素的下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="indices">输出下标数组。</param>
        /// <param name="capacity">下标数组容量。</param>
        /// <returns>实际写入的下标个数。</returns>
        static SizeType CollectNonZero(const UInt64* values, SizeType count, SizeType* indices,
                                       SizeType capacity) noexcept
        {
            if (values == nullptr || indices == nullptr || capacity == 0) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == 0) { continue; }
                if (written >= capacity) { break; }
                indices[written] = index;
                ++written;
            }
            return written;
        }
        /// <summary>就地压缩，把非零元素前移。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>压缩后的元素个数。</returns>
        static SizeType CompactNonZero(UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == 0) { continue; }
                if (written != index) { values[written] = values[index]; }
                ++written;
            }
            return written;
        }
        /// <summary>把非零元素及其下标分别写出。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出值数组。</param>
        /// <param name="indices">输出下标数组。</param>
        /// <param name="capacity">两个输出数组的容量。</param>
        /// <returns>实际写入的个数。</returns>
        static SizeType ExtractSparse(const UInt64* values, SizeType count, UInt64* output,
                                      SizeType* indices, SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr || indices == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == 0) { continue; }
                if (written >= capacity) { break; }
                output[written] = values[index];
                indices[written] = index;
                ++written;
            }
            return written;
        }
        /// <summary>统计非零元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非零元素个数。</returns>
        [[nodiscard]] static SizeType CountNonZero(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] != 0 ? 1u : 0u;
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/SqrtRemFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>整数平方根与余数（同一次逐位开方给出）。</summary>
    /// <remarks>
    /// 逐位开方在归位时顺带扣减被开方数，结束时剩下的就是 value - root²，
    /// 因此"取根 + 取余"只需一遍扫描，不必再算一次乘法。
    /// </remarks>
    class SqrtRem final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqrtRem() = delete;
        /// <summary>求整数平方根与余数。</summary>
        /// <param name="value">被开方数。</param>
        /// <param name="remainder">输出 value - floor(sqrt(value))²。</param>
        /// <returns>floor(sqrt(value))。</returns>
        [[nodiscard]] static UInt64 RootRemainder(UInt64 value, UInt64& remainder) noexcept
        {
            UInt64 result = 0;
            UInt64 bit = static_cast<UInt64>(1) << 62;
            while (bit > value) { bit >>= 2; }
            while (bit != 0)
            {
                if (value >= result + bit)
                {
                    value -= result + bit;
                    result = (result >> 1) + bit;
                }
                else
                {
                    result >>= 1;
                }
                bit >>= 2;
            }
            remainder = value;
            return result;
        }
        /// <summary>仅求整数平方根。</summary>
        /// <param name="value">被开方数。</param>
        /// <returns>floor(sqrt(value))。</returns>
        [[nodiscard]] static UInt64 Root(UInt64 value) noexcept
        {
            UInt64 remainder = 0;
            return RootRemainder(value, remainder);
        }
        /// <summary>判断是否为完全平方数。</summary>
        /// <param name="value">被检查数。</param>
        /// <returns>是完全平方数返回 true。</returns>
        [[nodiscard]] static bool IsSquare(UInt64 value) noexcept
        {
            UInt64 remainder = 0;
            (void)RootRemainder(value, remainder);
            return remainder == 0;
        }
        /// <summary>向上取整的平方根。</summary>
        /// <param name="value">被开方数。</param>
        /// <returns>ceil(sqrt(value))；0 返回 0。</returns>
        [[nodiscard]] static UInt64 CeilRoot(UInt64 value) noexcept
        {
            UInt64 remainder = 0;
            const UInt64 root = RootRemainder(value, remainder);
            return remainder == 0 ? root : root + 1;
        }
    };
}

// ---- 合并自 Algorithms/StableCompactFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按掩码稳定地压缩数组，保留顺序。</summary>
    /// <remarks>
    /// 掩码非 0 表示保留，为 0 表示丢弃；被保留的元素按原顺序前移，
    /// 相对次序与压缩前一致（稳定）。目标与源可以是同一块内存，
    /// 因为写指针始终不超过读指针，就地压缩不会覆盖尚未读取的数据。
    /// </remarks>
    class StableCompact final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StableCompact() = delete;
        /// <summary>按掩码把保留的元素前移压缩。</summary>
        /// <param name="destination">目标数组，长度不小于保留个数。</param>
        /// <param name="source">源数组，可与目标相同。</param>
        /// <param name="mask">掩码数组，非 0 保留。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>保留并写入的元素个数。</returns>
        static SizeType Compact(Int32* destination, const Int32* source, const Byte* mask,
                                SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || mask == nullptr) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (mask[index] != 0)
                {
                    destination[write] = source[index];
                    ++write;
                }
            }
            return write;
        }
        /// <summary>统计掩码为真的个数。</summary>
        /// <param name="mask">掩码数组，非 0 保留。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>保留元素个数。</returns>
        [[nodiscard]] static SizeType CountKept(const Byte* mask, SizeType count) noexcept
        {
            if (mask == nullptr) { return 0; }
            SizeType kept = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (mask[index] != 0) { ++kept; }
            }
            return kept;
        }
        /// <summary>输出被保留元素的原下标。</summary>
        /// <param name="destination">下标输出数组，长度不小于保留个数。</param>
        /// <param name="mask">掩码数组，非 0 保留。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的下标个数。</returns>
        static SizeType CompactIndices(SizeType* destination, const Byte* mask,
                                       SizeType count) noexcept
        {
            if (destination == nullptr || mask == nullptr) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (mask[index] != 0)
                {
                    destination[write] = index;
                    ++write;
                }
            }
            return write;
        }
    };
}

// ---- 合并自 Algorithms/StereoMixFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>把左右声道按权重合成单声道。</summary>
    /// <remarks>
    /// 交织数据按 L, R, L, R 排列，每次跨两步读取，因此一次遍历即可
    /// 完成整个缓冲区的下混；等权混合用 0.5 而不是右移，避免定点化误差。
    /// </remarks>
    class StereoMix final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StereoMix() = delete;
        /// <summary>按权重混合一对样本。</summary>
        /// <param name="left">左声道样本。</param>
        /// <param name="right">右声道样本。</param>
        /// <param name="leftGain">左声道权重。</param>
        /// <param name="rightGain">右声道权重。</param>
        /// <returns>混合后的单声道样本。</returns>
        [[nodiscard]] static Float32 Mix(Float32 left, Float32 right, Float32 leftGain,
                                         Float32 rightGain) noexcept
        {
            return left * leftGain + right * rightGain;
        }
        /// <summary>把交织立体声缓冲下混为单声道。</summary>
        /// <param name="destination">目标单声道缓冲，长度不小于 frames。</param>
        /// <param name="interleaved">交织立体声缓冲，长度为 frames * 2。</param>
        /// <param name="frames">采样帧数。</param>
        /// <param name="leftGain">左声道权重。</param>
        /// <param name="rightGain">右声道权重。</param>
        /// <returns>写入的帧数。</returns>
        static SizeType MixInterleaved(Float32* destination, const Float32* interleaved,
                                       SizeType frames, Float32 leftGain,
                                       Float32 rightGain) noexcept
        {
            if (destination == nullptr || interleaved == nullptr) { return 0; }
            for (SizeType index = 0; index < frames; ++index)
            {
                destination[index] = Mix(interleaved[index * 2], interleaved[index * 2 + 1],
                                         leftGain, rightGain);
            }
            return frames;
        }
        /// <summary>求等权下混后的峰值绝对值。</summary>
        /// <param name="interleaved">交织立体声缓冲，长度为 frames * 2。</param>
        /// <param name="frames">采样帧数。</param>
        /// <returns>混合结果绝对值的最大值；无数据返回 0。</returns>
        [[nodiscard]] static Float32 PeakMix(const Float32* interleaved, SizeType frames) noexcept
        {
            if (interleaved == nullptr) { return 0.0f; }
            Float32 peak = 0.0f;
            for (SizeType index = 0; index < frames; ++index)
            {
                const Float32 mixed = Mix(interleaved[index * 2], interleaved[index * 2 + 1],
                                          0.5f, 0.5f);
                const Float32 magnitude = mixed < 0.0f ? -mixed : mixed;
                if (magnitude > peak) { peak = magnitude; }
            }
            return peak;
        }
    };
}

// ---- 合并自 Algorithms/SumSquaresFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>平方和、绝对值和与内积。</summary>
    /// <remarks>
    /// 这三类统计量都要把中间结果扩宽：平方和与内积用 64 位累加，
    /// 保证 32 位输入在上亿规模下也不会溢出；绝对值先转 64 位再取负，
    /// 因此 Int32 的最小值也不会产生未定义行为。
    /// </remarks>
    class SumSquaresOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SumSquaresOps() = delete;
        /// <summary>求平方和。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ value²；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 SumSquares(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                total += static_cast<UInt64>(value * value);
            }
            return total;
        }
        /// <summary>求绝对值之和。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ |value|。</returns>
        [[nodiscard]] static UInt64 SumAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                total += static_cast<UInt64>(value < 0 ? -value : value);
            }
            return total;
        }
        /// <summary>求两组数组的内积。</summary>
        /// <param name="left">数组一。</param>
        /// <param name="right">数组二。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ left[i] * right[i]。</returns>
        [[nodiscard]] static Int64 SumProducts(const Int32* left, const Int32* right,
                                               SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Int64>(left[index]) * right[index];
            }
            return total;
        }
        /// <summary>求加权和（权重为无符号 32 位）。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="weights">权重数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ value[i] * weight[i]。</returns>
        [[nodiscard]] static Int64 WeightedSum(const Int32* values, const UInt32* weights,
                                               SizeType count) noexcept
        {
            if (values == nullptr || weights == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Int64>(values[index]) *
                         static_cast<Int64>(weights[index]);
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/SumUInt64Fast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>四路展开的整数求和。</summary>
    /// <remarks>
    /// 串行累加把每次加法串进同一条依赖链，四路累加器把它拆成四条独立链，
    /// 收尾时再两两合并，循环末尾剩余的不足四个元素单独补齐。
    /// 这样即使编译器未做向量化，加法延迟也能被指令级并行掩盖。
    /// </remarks>
    class SumUInt64 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SumUInt64() = delete;
        /// <summary>对 64 位无符号数组求和。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和；空数组或空指针返回 0。</returns>
        [[nodiscard]] static UInt64 Sum(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 lane0 = 0;
            UInt64 lane1 = 0;
            UInt64 lane2 = 0;
            UInt64 lane3 = 0;
            SizeType index = 0;
            for (; index + 4 <= count; index += 4)
            {
                lane0 += values[index];
                lane1 += values[index + 1];
                lane2 += values[index + 2];
                lane3 += values[index + 3];
            }
            UInt64 total = (lane0 + lane1) + (lane2 + lane3);
            for (; index < count; ++index) { total += values[index]; }
            return total;
        }
        /// <summary>对 32 位有符号数组求和（按 64 位累加，避免溢出）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和。</returns>
        [[nodiscard]] static Int64 SumInt32(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            Int64 lane0 = 0;
            Int64 lane1 = 0;
            SizeType index = 0;
            for (; index + 2 <= count; index += 2)
            {
                lane0 += static_cast<Int64>(values[index]);
                lane1 += static_cast<Int64>(values[index + 1]);
            }
            Int64 total = lane0 + lane1;
            for (; index < count; ++index) { total += static_cast<Int64>(values[index]); }
            return total;
        }
        /// <summary>按固定步长跨步求和（用于求偶/奇下标之和）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="stride">步长，至少为 1。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>求和结果。</returns>
        [[nodiscard]] static UInt64 SumStrided(const UInt64* values, SizeType count, SizeType stride,
                                               SizeType start = 0) noexcept
        {
            if (values == nullptr || stride == 0) { return 0; }
            UInt64 total = 0;
            for (SizeType index = start; index < count; index += stride) { total += values[index]; }
            return total;
        }
        /// <summary>统计非零元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非零元素个数。</returns>
        [[nodiscard]] static SizeType CountNonZero(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] != 0 ? 1u : 0u;
            }
            return total;
        }
    };
}

// ---- 合并自 Algorithms/SwapNibblesFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>交换字节内高低半字节。</summary>
    /// <remarks>
    /// 交换两次必然还原，因此就地版本可以安全地重复调用；
    /// 它与 BcdEncode / BcdDecode 配合可快速处理高低位反接的数码管数据。
    /// </remarks>
    class SwapNibbles final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SwapNibbles() = delete;
        /// <summary>交换一个字节的高低半字节。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>高低半字节对调后的字节。</returns>
        [[nodiscard]] static ASL::Byte Byte(ASL::Byte value) noexcept
        {
            return static_cast<ASL::Byte>((value << 4) | (value >> 4));
        }
        /// <summary>批量交换，结果写入独立缓冲。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的字节数；指针为空时返回 0。</returns>
        static SizeType Array(ASL::Byte* destination, const ASL::Byte* source,
                              SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Byte(source[index]);
            }
            return count;
        }
        /// <summary>就地交换。</summary>
        /// <param name="data">待处理的数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>被改写的字节数；指针为空时返回 0。</returns>
        static SizeType InPlace(ASL::Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                data[index] = Byte(data[index]);
            }
            return count;
        }
    };
}

// ---- 合并自 Algorithms/ThresholdFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>8 位灰度图的阈值二值化。</summary>
    /// <remarks>
    /// 判定采用"大于等于阈值即白"的闭区间，因此阈值 0 得到全白、阈值 256
    /// 之外的输入无法表达；Otsu 在 256 槽直方图上取类间方差最大的分割点，
    /// 两侧都非空的候选才参与比较，全是单峰的退化直方图返回 0。
    /// </remarks>
    class Threshold final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Threshold() = delete;
        /// <summary>按阈值生成二值图（0 或 255）。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值，大于等于它的元素置 255。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Byte* destination, const Byte* source, SizeType count,
                              Byte threshold) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = source[index] >= threshold ? static_cast<Byte>(255)
                                                               : static_cast<Byte>(0);
            }
            return count;
        }
        /// <summary>由 256 槽直方图求 Otsu 阈值。</summary>
        /// <param name="histogram">直方图，至少含有 bins 个槽。</param>
        /// <param name="bins">槽个数，超过 256 时只取前 256 个。</param>
        /// <returns>使类间方差最大的阈值。</returns>
        [[nodiscard]] static Byte OtsuFromHistogram(const UInt32* histogram,
                                                    SizeType bins) noexcept
        {
            if (histogram == nullptr) { return 0; }
            const SizeType limit = bins > 256 ? 256 : bins;
            Float64 total = 0.0;
            Float64 weighted = 0.0;
            for (SizeType bin = 0; bin < limit; ++bin)
            {
                total += static_cast<Float64>(histogram[bin]);
                weighted += static_cast<Float64>(bin) * histogram[bin];
            }
            if (total <= 0.0) { return 0; }
            Float64 backgroundWeight = 0.0;
            Float64 backgroundSum = 0.0;
            Float64 best = -1.0;
            SizeType bestBin = 0;
            for (SizeType bin = 0; bin < limit; ++bin)
            {
                backgroundWeight += static_cast<Float64>(histogram[bin]);
                backgroundSum += static_cast<Float64>(bin) * histogram[bin];
                if (backgroundWeight <= 0.0) { continue; }
                const Float64 foregroundWeight = total - backgroundWeight;
                if (foregroundWeight <= 0.0) { break; }
                const Float64 diff = backgroundSum / backgroundWeight -
                                     (weighted - backgroundSum) / foregroundWeight;
                const Float64 variance = backgroundWeight * foregroundWeight * diff * diff;
                if (variance > best)
                {
                    best = variance;
                    bestBin = bin;
                }
            }
            return static_cast<Byte>(bestBin);
        }
        /// <summary>统计低于阈值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>低于阈值的元素个数。</returns>
        [[nodiscard]] static SizeType CountBelow(const Byte* values, SizeType count,
                                                 Byte threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType below = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < threshold) { ++below; }
            }
            return below;
        }
    };
}

// ---- 合并自 Algorithms/TriangleAreaFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>二维与三维三角形面积计算。</summary>
    /// <remarks>
    /// 二维用叉积的绝对值的一半，三维用两条边向量叉积的模长的一半；
    /// 二者都不需要先求边长，少一次开方，退化三角形自然得到 0 面积。
    /// </remarks>
    class TriangleArea final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TriangleArea() = delete;
        /// <summary>求二维三角形面积。</summary>
        /// <param name="ax">顶点 A 的 x 坐标。</param>
        /// <param name="ay">顶点 A 的 y 坐标。</param>
        /// <param name="bx">顶点 B 的 x 坐标。</param>
        /// <param name="by">顶点 B 的 y 坐标。</param>
        /// <param name="cx">顶点 C 的 x 坐标。</param>
        /// <param name="cy">顶点 C 的 y 坐标。</param>
        /// <returns>面积（非负）。</returns>
        [[nodiscard]] static Float32 Area(Float32 ax, Float32 ay, Float32 bx, Float32 by,
                                          Float32 cx, Float32 cy) noexcept
        {
            const Float32 cross = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            const Float32 magnitude = cross < 0.0f ? -cross : cross;
            return magnitude * 0.5f;
        }
        /// <summary>求三维三角形面积。</summary>
        /// <param name="a">顶点 A 的三维坐标。</param>
        /// <param name="b">顶点 B 的三维坐标。</param>
        /// <param name="c">顶点 C 的三维坐标。</param>
        /// <returns>面积（非负）；任一指针为空返回 0。</returns>
        [[nodiscard]] static Float32 Area3D(const Float32* a, const Float32* b,
                                            const Float32* c) noexcept
        {
            if (a == nullptr || b == nullptr || c == nullptr) { return 0.0f; }
            const Float64 abX = static_cast<Float64>(b[0]) - a[0];
            const Float64 abY = static_cast<Float64>(b[1]) - a[1];
            const Float64 abZ = static_cast<Float64>(b[2]) - a[2];
            const Float64 acX = static_cast<Float64>(c[0]) - a[0];
            const Float64 acY = static_cast<Float64>(c[1]) - a[1];
            const Float64 acZ = static_cast<Float64>(c[2]) - a[2];
            const Float64 crossX = abY * acZ - abZ * acY;
            const Float64 crossY = abZ * acX - abX * acZ;
            const Float64 crossZ = abX * acY - abY * acX;
            const Float64 squared = crossX * crossX + crossY * crossY + crossZ * crossZ;
            return static_cast<Float32>(std::sqrt(squared) * 0.5);
        }
        /// <summary>判断三角形是否退化。</summary>
        /// <param name="ax">顶点 A 的 x 坐标。</param>
        /// <param name="ay">顶点 A 的 y 坐标。</param>
        /// <param name="bx">顶点 B 的 x 坐标。</param>
        /// <param name="by">顶点 B 的 y 坐标。</param>
        /// <param name="cx">顶点 C 的 x 坐标。</param>
        /// <param name="cy">顶点 C 的 y 坐标。</param>
        /// <param name="epsilon">面积阈值。</param>
        /// <returns>面积不大于 epsilon 时返回 true。</returns>
        [[nodiscard]] static bool IsDegenerate(Float32 ax, Float32 ay, Float32 bx, Float32 by,
                                               Float32 cx, Float32 cy,
                                               Float32 epsilon) noexcept
        {
            return Area(ax, ay, bx, by, cx, cy) <= epsilon;
        }
    };
}

// ---- 合并自 Algorithms/UpperBoundExFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>非降序数组上的上界查找。</summary>
    /// <remarks>
    /// 上界结果是"第一个大于目标"的下标，也就是不大于目标的元素个数，
    /// CountLessOrEqual 直接复用同一套收敛过程。
    /// 与下界配合就能得到一个值在数组里的完整出现区间。
    /// </remarks>
    class UpperBoundEx final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UpperBoundEx() = delete;
        /// <summary>找首个大于目标的下标。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>下标；全部不大于目标时返回 count。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            return WithHint(data, count, target, 0);
        }
        /// <summary>带提示位置的上界查找。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <param name="start">提示下标，超出范围时被夹到 count。</param>
        /// <returns>下标；全部不大于目标时返回 count。</returns>
        [[nodiscard]] static SizeType WithHint(const Int32* data, SizeType count, Int32 target,
                                               SizeType start) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            const SizeType hint = start < count ? start : count;
            SizeType low = 0;
            SizeType high = count;
            if (hint > 0 && data[hint - 1] > target) { high = hint; }
            else { low = hint; }
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计不大于目标的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLessOrEqual(const Int32* data, SizeType count,
                                                      Int32 target) noexcept
        {
            return Apply(data, count, target);
        }
    };
}

// ---- 合并自 Algorithms/UpsampleLinearFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按固定因子在两个样本之间插入线性插值点。</summary>
    /// <remarks>
    /// 输出长度固定为 (sourceCount - 1) * factor + 1，首尾样本原样保留，
    /// 中间每段插入 factor - 1 个等距点；插值位置用整数下标与余数算出，
    /// 不依赖浮点累加，因此长序列不会产生漂移。
    /// </remarks>
    class UpsampleLinear final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UpsampleLinear() = delete;
        /// <summary>按因子换算输出长度。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="factor">升采样因子。</param>
        /// <returns>输出样本数；任一为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType OutCount(SizeType sourceCount, SizeType factor) noexcept
        {
            if (sourceCount == 0 || factor == 0) { return 0; }
            return (sourceCount - 1) * factor + 1;
        }
        /// <summary>按目标长度推荐升采样因子。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="targetCount">期望输出样本数。</param>
        /// <returns>不小于 1 的整数因子。</returns>
        [[nodiscard]] static SizeType Factor(SizeType sourceCount, SizeType targetCount) noexcept
        {
            if (sourceCount == 0 || targetCount <= sourceCount) { return 1; }
            return targetCount / sourceCount;
        }
        /// <summary>执行线性升采样。</summary>
        /// <param name="destination">目标数组，长度不小于 outCount。</param>
        /// <param name="outCount">目标容量，不足时只写前 outCount 个。</param>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="factor">升采样因子，0 表示无效。</param>
        /// <returns>实际写入的输出样本数。</returns>
        static SizeType Process(Float32* destination, SizeType outCount, const Float32* source,
                                SizeType sourceCount, SizeType factor) noexcept
        {
            if (destination == nullptr || source == nullptr || sourceCount == 0 || factor == 0)
            {
                return 0;
            }
            SizeType limit = OutCount(sourceCount, factor);
            if (outCount < limit) { limit = outCount; }
            for (SizeType index = 0; index < limit; ++index)
            {
                const SizeType low = index / factor;
                const SizeType high = low + 1 < sourceCount ? low + 1 : low;
                const Float64 fraction = static_cast<Float64>(index % factor) /
                                         static_cast<Float64>(factor);
                const Float64 value = source[low] + (static_cast<Float64>(source[high]) -
                                                    source[low]) * fraction;
                destination[index] = static_cast<Float32>(value);
            }
            return limit;
        }
    };
}

// ---- 合并自 Algorithms/VarianceOnePassFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>一趟扫描（Welford）求均值与方差。</summary>
    /// <remarks>
    /// 先求和再算 Σ(x-均值)² 的两趟算法在数据量大、均值远大于波动时
    /// 会出现灾难性抵消；Welford 递推每步只维护均值与离差平方和，
    /// 全程非负累加，误差随元素个数线性增长而不是平方增长。
    /// </remarks>
    class VarianceOnePass final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarianceOnePass() = delete;
        /// <summary>求算术平均值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均值；空数组返回 0。</returns>
        [[nodiscard]] static Float64 Mean(const Float64* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index) { total += values[index]; }
            return total / static_cast<Float64>(count);
        }
        /// <summary>同时求均值与总体方差（除以 n）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="mean">输出均值。</param>
        /// <param name="variance">输出总体方差。</param>
        /// <returns>元素个数；空数组时两个输出均为 0。</returns>
        static SizeType MeanVariance(const Float64* values, SizeType count, Float64& mean,
                                     Float64& variance) noexcept
        {
            if (values == nullptr || count == 0)
            {
                mean = 0.0;
                variance = 0.0;
                return 0;
            }
            Float64 runningMean = 0.0;
            Float64 runningSquare = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 delta = values[index] - runningMean;
                runningMean += delta / static_cast<Float64>(index + 1);
                runningSquare += delta * (values[index] - runningMean);
            }
            mean = runningMean;
            variance = runningSquare / static_cast<Float64>(count);
            return count;
        }
        /// <summary>求样本方差（除以 n-1）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>样本方差；元素少于两个返回 0。</returns>
        [[nodiscard]] static Float64 SampleVariance(const Float64* values, SizeType count) noexcept
        {
            if (count < 2) { return 0.0; }
            Float64 mean = 0.0;
            Float64 variance = 0.0;
            (void)MeanVariance(values, count, mean, variance);
            return variance * static_cast<Float64>(count) / static_cast<Float64>(count - 1);
        }
        /// <summary>求总体标准差。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>标准差。</returns>
        [[nodiscard]] static Float64 StandardDeviation(const Float64* values, SizeType count) noexcept
        {
            Float64 mean = 0.0;
            Float64 variance = 0.0;
            (void)MeanVariance(values, count, mean, variance);
            return std::sqrt(variance);
        }
    };
}

// ---- 合并自 Algorithms/WeightedSumFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>求两个数组的加权和，并可把权重就地归一化。</summary>
    /// <remarks>
    /// 整数版本把单个乘积提升到 64 位再累加，两个 Int32 相乘不会溢出，
    /// 累加过程也留在 64 位里，长数组求和不会绕回。
    /// 归一化让权重之和为 1，零权重和时原样返回，不做除零。
    /// </remarks>
    class WeightedSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WeightedSum() = delete;
        /// <summary>求 32 位整数数组的加权和。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="weights">权重数组，与数值等长。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>加权和；参数非法时返回 0。</returns>
        [[nodiscard]] static Int64 Apply(const Int32* values, const Int32* weights,
                                        SizeType count) noexcept
        {
            if (values == nullptr || weights == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Int64>(values[index]) * static_cast<Int64>(weights[index]);
            }
            return total;
        }
        /// <summary>求 32 位浮点数组的加权和。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="weights">权重数组，与数值等长。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>加权和；参数非法时返回 0。</returns>
        [[nodiscard]] static Float64 Float(const Float32* values, const Float32* weights,
                                          SizeType count) noexcept
        {
            if (values == nullptr || weights == nullptr) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Float64>(values[index]) *
                         static_cast<Float64>(weights[index]);
            }
            return total;
        }
        /// <summary>就地把权重归一化到总和为 1。</summary>
        /// <param name="weights">权重数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>归一化前的权重和；零和或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeWeights(Float32* weights, SizeType count) noexcept
        {
            if (weights == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += weights[index];
            }
            if (!(total > 0.0)) { return 0.0f; }
            const Float64 inverse = 1.0 / total;
            for (SizeType index = 0; index < count; ++index)
            {
                weights[index] = static_cast<Float32>(static_cast<Float64>(weights[index]) *
                                                      inverse);
            }
            return static_cast<Float32>(total);
        }
    };
}

// ---- 合并自 Algorithms/WindowHammingFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>对称汉明窗 0.54 - 0.46 cos(2 * pi * i / (N - 1))。</summary>
    /// <remarks>
    /// 采用"对称"定义（除数 N - 1），两端值相同约为 0.08，中心值为 1，
    /// 因此不成对出现时相位偏移最小。相干增益为 0.54，即直流分量乘以 0.54 * N。
    /// </remarks>
    class WindowHamming final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowHamming() = delete;
        /// <summary>取第 index 个窗系数。</summary>
        /// <param name="index">位置下标，越界时钳位到末元素。</param>
        /// <param name="count">窗长度。</param>
        /// <returns>窗系数；长度不大于 1 时返回 1。</returns>
        [[nodiscard]] static Float32 Value(SizeType index, SizeType count) noexcept
        {
            if (count <= 1) { return 1.0f; }
            const SizeType position = index < count ? index : count - 1;
            const Float64 ratio = static_cast<Float64>(position) /
                                  static_cast<Float64>(count - 1);
            return static_cast<Float32>(0.54 - 0.46 * std::cos(6.283185307179586 * ratio));
        }
        /// <summary>填充整条窗。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="count">窗长度。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Fill(Float32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Value(index, count);
            }
            return count;
        }
        /// <summary>相干增益（直流增益）。</summary>
        /// <returns>系数和除以长度得到的常数。</returns>
        [[nodiscard]] static Float32 CoherentGain() noexcept
        {
            return 0.54f;
        }
    };
}

// ---- 合并自 Algorithms/WindowHannFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>对称汉宁窗 0.5 - 0.5 cos(2 * pi * i / (N - 1))。</summary>
    /// <remarks>
    /// 采用"对称"定义（除数 N - 1），两端严格为 0、中心为 1，
    /// 与汉明窗相比旁瓣衰减更快但主瓣更宽。相干增益为 0.5。
    /// </remarks>
    class WindowHann final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowHann() = delete;
        /// <summary>取第 index 个窗系数。</summary>
        /// <param name="index">位置下标，越界时钳位到末元素。</param>
        /// <param name="count">窗长度。</param>
        /// <returns>窗系数；长度不大于 1 时返回 1。</returns>
        [[nodiscard]] static Float32 Value(SizeType index, SizeType count) noexcept
        {
            if (count <= 1) { return 1.0f; }
            const SizeType position = index < count ? index : count - 1;
            const Float64 ratio = static_cast<Float64>(position) /
                                  static_cast<Float64>(count - 1);
            return static_cast<Float32>(0.5 - 0.5 * std::cos(6.283185307179586 * ratio));
        }
        /// <summary>填充整条窗。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="count">窗长度。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Fill(Float32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Value(index, count);
            }
            return count;
        }
        /// <summary>相干增益（直流增益）。</summary>
        /// <returns>系数和除以长度得到的常数。</returns>
        [[nodiscard]] static Float32 CoherentGain() noexcept
        {
            return 0.5f;
        }
    };
}

// ---- 合并自 Algorithms/WindowSumFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>定宽滑动窗口的和、单窗查询与最大窗口。</summary>
    /// <remarks>
    /// 第一窗按累加算，之后每窗只做一次加一次减，代价与窗口宽度无关；
    /// 累加器用 64 位，窗口再宽也不会因为 Int32 相加而溢出。
    /// 输出元素个数是 count - window + 1，窗口宽于数组或宽度为 0 时返回 0，
    /// 调用方据此判断结果缓冲是否有效。
    /// </remarks>
    class WindowSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowSum() = delete;
        /// <summary>求所有窗口的和。</summary>
        /// <param name="destination">目标数组，长度不小于 count - window + 1。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0 且不大于 count。</param>
        /// <returns>写入的窗口个数。</returns>
        static SizeType Apply(Int64* destination, const Int32* source, SizeType count,
                              SizeType window) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (window == 0 || window > count) { return 0; }
            Int64 running = 0;
            for (SizeType index = 0; index < window; ++index) { running += source[index]; }
            destination[0] = running;
            for (SizeType start = 1; start + window <= count; ++start)
            {
                running += source[start + window - 1];
                running -= source[start - 1];
                destination[start] = running;
            }
            return count - window + 1;
        }
        /// <summary>求指定起点窗口的和。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0。</param>
        /// <param name="start">窗口起点。</param>
        /// <returns>窗口内元素之和；越界时返回 0。</returns>
        [[nodiscard]] static Int64 At(const Int32* source, SizeType count, SizeType window,
                                      SizeType start) noexcept
        {
            if (source == nullptr || window == 0 || start >= count) { return 0; }
            if (count - start < window) { return 0; }
            Int64 running = 0;
            for (SizeType index = start; index < start + window; ++index)
            {
                running += source[index];
            }
            return running;
        }
        /// <summary>求和最大的窗口起点。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0 且不大于 count。</param>
        /// <param name="bestSum">输出最大窗口和，参数非法时写 0。</param>
        /// <returns>最大窗口的起点；参数非法时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MaxWindow(const Int32* source, SizeType count, SizeType window,
                                                Int64& bestSum) noexcept
        {
            bestSum = 0;
            if (source == nullptr || window == 0 || window > count) { return InvalidIndex; }
            Int64 running = 0;
            for (SizeType index = 0; index < window; ++index) { running += source[index]; }
            Int64 largest = running;
            SizeType best = 0;
            for (SizeType start = 1; start + window <= count; ++start)
            {
                running += source[start + window - 1];
                running -= source[start - 1];
                if (running > largest)
                {
                    largest = running;
                    best = start;
                }
            }
            bestSum = largest;
            return best;
        }
    };
}

// ---- 合并自 Algorithms/WindowVarianceFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>定宽滑动窗口的方差、标准差与均值。</summary>
    /// <remarks>
    /// 按总体方差定义，和与平方和用 64 位浮点滑动更新；"均方减均值平方"的负数钳到 0。
    /// </remarks>
    class WindowVariance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowVariance() = delete;
        /// <summary>求所有窗口的方差。</summary>
        /// <param name="destination">目标数组，长度不小于 count - window + 1。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0 且不大于 count。</param>
        /// <returns>写入的窗口个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              SizeType window) noexcept
        {
            if (destination == nullptr || source == nullptr || window == 0 || window > count) { return 0; }
            const Float64 inverse = 1.0 / static_cast<Float64>(window);
            Float64 total = 0.0;
            Float64 squares = 0.0;
            for (SizeType index = 0; index < window; ++index)
            {
                const Float64 value = source[index];
                total += value;
                squares += value * value;
            }
            destination[0] = Variance(total, squares, inverse);
            for (SizeType start = 1; start + window <= count; ++start)
            {
                const Float64 added = source[start + window - 1];
                const Float64 removed = source[start - 1];
                total += added - removed;
                squares += added * added - removed * removed;
                destination[start] = Variance(total, squares, inverse);
            }
            return count - window + 1;
        }
        /// <summary>求指定起点窗口的标准差。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0。</param>
        /// <param name="start">窗口起点。</param>
        /// <returns>总体标准差；越界时返回 0。</returns>
        [[nodiscard]] static Float32 StdDevAt(const Float32* source, SizeType count, SizeType window,
                                              SizeType start) noexcept
        {
            if (source == nullptr || window == 0 || count < window) { return 0.0f; }
            if (start > count - window) { return 0.0f; }
            Float64 total = 0.0;
            Float64 squares = 0.0;
            for (SizeType index = start; index < start + window; ++index)
            {
                const Float64 value = source[index];
                total += value;
                squares += value * value;
            }
            const Float32 spread = Variance(total, squares, 1.0 / static_cast<Float64>(window));
            return static_cast<Float32>(std::sqrt(static_cast<Float64>(spread)));
        }
        /// <summary>求指定起点窗口的均值。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0。</param>
        /// <param name="start">窗口起点。</param>
        /// <returns>窗口均值；越界时返回 0。</returns>
        [[nodiscard]] static Float32 MeanAt(const Float32* source, SizeType count, SizeType window,
                                            SizeType start) noexcept
        {
            if (source == nullptr || window == 0) { return 0.0f; }
            if (count < window || start > count - window) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = start; index < start + window; ++index) { total += source[index]; }
            return static_cast<Float32>(total / static_cast<Float64>(window));
        }
    private:
        /// <summary>由和与平方和求总体方差，负数钳到 0。</summary>
        [[nodiscard]] static Float32 Variance(Float64 total, Float64 squares, Float64 inverse) noexcept
        {
            const Float64 mean = total * inverse;
            const Float64 spread = squares * inverse - mean * mean;
            return static_cast<Float32>(spread > 0.0 ? spread : 0.0);
        }
    };
}

// ---- 合并自 Algorithms/WrapIndexFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按周期把任意整数下标环绕到合法范围。</summary>
    /// <remarks>
    /// 与 C 语言取模不同，负数下标会先加上整周期，因此 -1 映射到末元素；
    /// 有符号视图把落在后半周期的结果改写成负值，便于做"最短位移"计算。
    /// 长度为 0 时一律返回 0，调用方需自行判断是否合法。
    /// </remarks>
    class WrapIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WrapIndex() = delete;
        /// <summary>环绕到 0..length-1。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">周期长度。</param>
        /// <returns>环绕后的下标。</returns>
        [[nodiscard]] static SizeType Index(Int64 index, SizeType length) noexcept
        {
            if (length == 0) { return 0; }
            const Int64 period = static_cast<Int64>(length);
            Int64 remainder = index % period;
            if (remainder < 0) { remainder += period; }
            return static_cast<SizeType>(remainder);
        }
        /// <summary>环绕到以 0 为中心的有符号区间。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">周期长度。</param>
        /// <returns>有符号结果，范围 (-length/2, length/2]。</returns>
        [[nodiscard]] static Int64 Signed(Int64 index, SizeType length) noexcept
        {
            if (length == 0) { return 0; }
            const Int64 period = static_cast<Int64>(length);
            Int64 remainder = static_cast<Int64>(Index(index, length));
            if (remainder > period / 2) { remainder -= period; }
            return remainder;
        }
        /// <summary>从 from 到 to 的最短有符号位移。</summary>
        /// <param name="from">起点下标。</param>
        /// <param name="to">终点下标。</param>
        /// <param name="length">周期长度。</param>
        /// <returns>最短位移，负数表示反向。</returns>
        [[nodiscard]] static Int64 Delta(Int64 from, Int64 to, SizeType length) noexcept
        {
            return Signed(to - from, length);
        }
    };
}

// ---- 合并自 Algorithms/XorBlocksFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按 64 位字分块的异或工具。</summary>
    /// <remarks>
    /// 异或没有进位依赖，天然可以按任意宽度展开；这里按 64 位字处理，
    /// 尾部不足一个字的部分退化为逐字节，避免读写越界。
    /// </remarks>
    class XorBlocksOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorBlocksOps() = delete;
        /// <summary>逐元素异或：destination ^= source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType XorBlocks(UInt64* destination, const UInt64* source,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] ^= source[index];
            }
            return count;
        }
        /// <summary>逐字节异或：destination ^= source。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType XorBytes(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Byte>(destination[index] ^ source[index]);
            }
            return count;
        }
        /// <summary>把整个数组折叠成一个异或值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>异或折叠结果；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 Fold(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 lane0 = 0;
            UInt64 lane1 = 0;
            SizeType index = 0;
            for (; index + 2 <= count; index += 2)
            {
                lane0 ^= values[index];
                lane1 ^= values[index + 1];
            }
            UInt64 total = lane0 ^ lane1;
            for (; index < count; ++index) { total ^= values[index]; }
            return total;
        }
        /// <summary>判断两段块是否完全相同。</summary>
        /// <param name="left">数组一。</param>
        /// <param name="right">数组二。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>完全相同返回 true。</returns>
        [[nodiscard]] static bool EqualBlocks(const UInt64* left, const UInt64* right,
                                              SizeType count) noexcept
        {
            if (left == right) { return true; }
            if (left == nullptr || right == nullptr) { return false; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (left[index] != right[index]) { return false; }
            }
            return true;
        }
    };
}

// ---- 合并自 Algorithms/XorChecksumFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>异或校验和：所有字节逐位异或的结果。</summary>
    /// <remarks>
    /// 异或与结合顺序无关，因此可以按 64 位字先异或再折回字节，
    /// 也可以分段累加后与其他段的结果再异或；
    /// 单个字节出错必然被检出，偶数个同位置翻转则会互相抵消。
    /// </remarks>
    class XorChecksum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorChecksum() = delete;
        /// <summary>计算一段数据的异或校验和。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>异或校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static Byte Compute(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            return Accumulate(0, data, count);
        }
        /// <summary>按 64 位字计算异或校验和（结果与逐字节一致）。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>异或校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static Byte Block(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt64 accumulator = 0;
            const SizeType words = count / sizeof(UInt64);
            for (SizeType index = 0; index < words; ++index)
            {
                UInt64 word = 0;
                std::memcpy(&word, data + index * sizeof(UInt64), sizeof(UInt64));
                accumulator ^= word;
            }
            Byte result = 0;
            for (SizeType byte = 0; byte < sizeof(UInt64); ++byte)
            {
                result = static_cast<Byte>(result ^ ((accumulator >> (byte * 8)) & 0xFFu));
            }
            for (SizeType index = words * sizeof(UInt64); index < count; ++index)
            {
                result = static_cast<Byte>(result ^ data[index]);
            }
            return result;
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="seed">初始校验和，首次调用传 0。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static Byte Accumulate(Byte seed, const Byte* data,
                                             SizeType count) noexcept
        {
            if (data == nullptr) { return seed; }
            Byte result = seed;
            for (SizeType index = 0; index < count; ++index)
            {
                result = static_cast<Byte>(result ^ data[index]);
            }
            return result;
        }
    };
}

// ---- 合并自 Algorithms/XorShiftFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>32 / 64 位 xorshift 伪随机数发生器。</summary>
    /// <remarks>
    /// 状态由调用方持有，推进时只做三次"异或 + 移位"，无乘法无查表；
    /// 状态为 0 会永远停在 0，因此种子必须非零（调用方负责保证）。
    /// </remarks>
    class XorShift final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorShift() = delete;
        /// <summary>推进 32 位状态并返回新值。</summary>
        /// <param name="state">当前状态，会被改写；不可为 0。</param>
        /// <returns>推进后的状态值，也即本次随机数。</returns>
        [[nodiscard]] static UInt32 Next(UInt32& state) noexcept
        {
            UInt32 value = state;
            value ^= value << 13;
            value ^= value >> 17;
            value ^= value << 5;
            state = value;
            return value;
        }
        /// <summary>推进 64 位状态并返回新值。</summary>
        /// <param name="state">当前状态，会被改写；不可为 0。</param>
        /// <returns>推进后的状态值，也即本次随机数。</returns>
        [[nodiscard]] static UInt64 Next64(UInt64& state) noexcept
        {
            UInt64 value = state;
            value ^= value << 13;
            value ^= value >> 7;
            value ^= value << 17;
            state = value;
            return value;
        }
        /// <summary>批量生成随机数。</summary>
        /// <param name="state">当前状态，会被连续推进。</param>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="count">需要生成的个数。</param>
        /// <returns>写入的个数。</returns>
        static SizeType NextArray(UInt32& state, UInt32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Next(state);
            }
            return count;
        }
        /// <summary>把状态向前跳 steps 步。</summary>
        /// <param name="state">当前状态，会被推进 steps 次。</param>
        /// <param name="steps">推进的步数。</param>
        /// <returns>推进后的状态。</returns>
        static UInt32 Jump(UInt32& state, SizeType steps) noexcept
        {
            for (SizeType step = 0; step < steps; ++step)
            {
                static_cast<void>(Next(state));
            }
            return state;
        }
    };
}

// ---- 合并自 Algorithms/XoshiroNextFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>xoshiro128** 伪随机数发生器（四个 32 位字的状态）。</summary>
    /// <remarks>
    /// 输出阶段先乘 5 再旋转 7 位最后乘 9，状态更新只做异或与循环移位；
    /// 四个字不能全为 0，否则状态永远不动，种子请用 SeedFrom 生成。
    /// </remarks>
    class XoshiroNext final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XoshiroNext() = delete;
        /// <summary>推进状态并输出 32 位随机数。</summary>
        /// <param name="state">四个 32 位字的状态数组，会被改写。</param>
        /// <returns>32 位随机数。</returns>
        [[nodiscard]] static UInt32 Next(UInt32 (&state)[4]) noexcept
        {
            const UInt32 result = Rotl(state[1] * 5u, 7) * 9u;
            const UInt32 mix = state[1] << 9;
            state[2] ^= state[0];
            state[3] ^= state[1];
            state[1] ^= state[2];
            state[0] ^= state[3];
            state[2] ^= mix;
            state[3] = Rotl(state[3], 11);
            return result;
        }
        /// <summary>批量生成随机数。</summary>
        /// <param name="state">状态数组，会被连续推进。</param>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="count">需要生成的个数。</param>
        /// <returns>写入的个数。</returns>
        static SizeType NextArray(UInt32 (&state)[4], UInt32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Next(state);
            }
            return count;
        }
        /// <summary>用 splitmix64 从一个种子铺开四个状态字。</summary>
        /// <param name="state">待填充的状态数组。</param>
        /// <param name="seed">种子，任意值都可用（含 0）。</param>
        static void SeedFrom(UInt32 (&state)[4], UInt64 seed) noexcept
        {
            UInt64 mixer = seed;
            for (SizeType index = 0; index < 4; ++index)
            {
                mixer += 0x9E3779B97F4A7C15ull;
                UInt64 value = mixer;
                value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
                value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
                value ^= value >> 31;
                state[index] = static_cast<UInt32>(value ^ (value >> 32));
            }
        }
    private:
        static UInt32 Rotl(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }
    };
}

// ---- 合并自 Algorithms/YuvToRgbFast.h（已移除 Fast 后缀）----
namespace ASL::Algorithms
{
    /// <summary>按 BT.601 / BT.709 把 YUV 三元组转成 RGB。</summary>
    /// <remarks>
    /// 使用 10 位小数的定点系数做整数运算，避免逐像素浮点开销：
    /// U、V 先减去 128 换成有符号偏移，乘系数后右移 10 位再叠到 Y 上；
    /// 两套系数分别对应标清与高清的标准矩阵，取色不当会出现明显色偏。
    /// </remarks>
    class YuvToRgb final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        YuvToRgb() = delete;
        /// <summary>按 BT.601 系数批量转换。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 3。</param>
        /// <param name="source">源数据，每像素 Y、U、V 三个字节。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType BT601(Byte* destination, const Byte* source, SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const Int32 luminance = source[index * 3];
                const Int32 u = static_cast<Int32>(source[index * 3 + 1]) - 128;
                const Int32 v = static_cast<Int32>(source[index * 3 + 2]) - 128;
                destination[index * 3] = Clamp(luminance + ((1436 * v + 512) >> 10));
                destination[index * 3 + 1] =
                    Clamp(luminance - ((352 * u + 731 * v + 512) >> 10));
                destination[index * 3 + 2] = Clamp(luminance + ((1815 * u + 512) >> 10));
            }
            return pixelCount;
        }
        /// <summary>按 BT.709 系数批量转换。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 3。</param>
        /// <param name="source">源数据，每像素 Y、U、V 三个字节。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType BT709(Byte* destination, const Byte* source, SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const Int32 luminance = source[index * 3];
                const Int32 u = static_cast<Int32>(source[index * 3 + 1]) - 128;
                const Int32 v = static_cast<Int32>(source[index * 3 + 2]) - 128;
                destination[index * 3] = Clamp(luminance + ((1613 * v + 512) >> 10));
                destination[index * 3 + 1] =
                    Clamp(luminance - ((192 * u + 479 * v + 512) >> 10));
                destination[index * 3 + 2] = Clamp(luminance + ((1900 * u + 512) >> 10));
            }
            return pixelCount;
        }
        /// <summary>把可能超界的通道值钳到 0..255。</summary>
        /// <param name="value">通道计算值。</param>
        /// <returns>钳位后的字节。</returns>
        [[nodiscard]] static Byte Clamp(Int32 value) noexcept
        {
            if (value < 0) { return 0; }
            if (value > 255) { return 255; }
            return static_cast<Byte>(value);
        }
    };
}
