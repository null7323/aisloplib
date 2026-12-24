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

// ---- 合并自 Algorithms/AnagramFast.h ----
// ============================================================================
//  ASL/Algorithms/AnagramFast.h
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
    class AnagramFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AnagramFast() = delete;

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

// ---- 合并自 Algorithms/BinarySearchFast.h ----
// ============================================================================
//  ASL/Algorithms/BinarySearchFast.h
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
    class BinarySearchFast final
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
        BinarySearchFast() = delete;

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
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/BitonicSearchFast.h ----
// ============================================================================
//  ASL/Algorithms/BitonicSearchFast.h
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
    class BitonicSearchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitonicSearchFast() = delete;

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

// ---- 合并自 Algorithms/BitReverseFast.h ----
// ============================================================================
//  ASL/Algorithms/BitReverseFast.h
//  位反转：8/16/32/64 位整数的位序翻转与字节序列整体位反转
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>位序翻转工具。</summary>
    class BitReverseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitReverseFast() = delete;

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
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/ConvexHullFast.h ----
// ============================================================================
//  ASL/Algorithms/ConvexHullFast.h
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
    class ConvexHullFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ConvexHullFast() = delete;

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

// ---- 合并自 Algorithms/CountingSortFast.h ----
// ============================================================================
//  ASL/Algorithms/CountingSortFast.h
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
    class CountingSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountingSortFast() = delete;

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

// ---- 合并自 Algorithms/EditDistanceFast.h ----
// ============================================================================
//  ASL/Algorithms/EditDistanceFast.h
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
    class EditDistanceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EditDistanceFast() = delete;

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

// ---- 合并自 Algorithms/HeapSortFast.h ----
// ============================================================================
//  ASL/Algorithms/HeapSortFast.h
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
    class HeapSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapSortFast() = delete;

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

// ---- 合并自 Algorithms/HistogramFast.h ----
// ============================================================================
//  ASL/Algorithms/HistogramFast.h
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
    class HistogramFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramFast() = delete;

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

// ---- 合并自 Algorithms/InversionCountFast.h ----
// ============================================================================
//  ASL/Algorithms/InversionCountFast.h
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
    class InversionCountFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InversionCountFast() = delete;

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

// ---- 合并自 Algorithms/KadaneFast.h ----
// ============================================================================
//  ASL/Algorithms/KadaneFast.h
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
    class KadaneFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KadaneFast() = delete;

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

// ---- 合并自 Algorithms/LcsFast.h ----
// ============================================================================
//  ASL/Algorithms/LcsFast.h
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
    class LcsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LcsFast() = delete;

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

// ---- 合并自 Algorithms/LongestRunFast.h ----
// ============================================================================
//  ASL/Algorithms/LongestRunFast.h
//  连续相同字节最长游程、游程总数与起始位置统计（单遍扫描）
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>连续相同字节游程统计工具。</summary>
    class LongestRunFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LongestRunFast() = delete;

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

// ---- 合并自 Algorithms/MajorityFast.h ----
// ============================================================================
//  ASL/Algorithms/MajorityFast.h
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
    class MajorityFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MajorityFast() = delete;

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

// ---- 合并自 Algorithms/MatrixMultiplyFast.h ----
// ============================================================================
//  ASL/Algorithms/MatrixMultiplyFast.h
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
    class MatrixMultiplyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixMultiplyFast() = delete;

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

// ---- 合并自 Algorithms/MedianOfTwoSortedFast.h ----
// ============================================================================
//  ASL/Algorithms/MedianOfTwoSortedFast.h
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
    class MedianOfTwoSortedFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MedianOfTwoSortedFast() = delete;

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

// ---- 合并自 Algorithms/MergeKFast.h ----
// ============================================================================
//  ASL/Algorithms/MergeKFast.h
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
    class MergeKFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeKFast() = delete;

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

// ---- 合并自 Algorithms/MonotonicSearchFast.h ----
// ============================================================================
//  ASL/Algorithms/MonotonicSearchFast.h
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
    class MonotonicSearchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MonotonicSearchFast() = delete;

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

// ---- 合并自 Algorithms/NextGreaterFast.h ----
// ============================================================================
//  ASL/Algorithms/NextGreaterFast.h
//  单调栈模板：下一个更大/不小于元素与下一个更小元素下标
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>基于单调栈的相邻更大/更小元素定位。</summary>
    class NextGreaterFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextGreaterFast() = delete;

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

// ---- 合并自 Algorithms/NextPermutationFast.h ----
// ============================================================================
//  ASL/Algorithms/NextPermutationFast.h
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
    class NextPermutationFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextPermutationFast() = delete;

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

// ---- 合并自 Algorithms/PairSumFast.h ----
// ============================================================================
//  ASL/Algorithms/PairSumFast.h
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
    class PairSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PairSumFast() = delete;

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

// ---- 合并自 Algorithms/PartitionFast.h ----
// ============================================================================
//  ASL/Algorithms/PartitionFast.h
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
    class PartitionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PartitionFast() = delete;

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

// ---- 合并自 Algorithms/PrefixFunctionFast.h ----
// ============================================================================
//  ASL/Algorithms/PrefixFunctionFast.h
//  KMP 前缀函数与全部模式匹配位置（线性时间，无回溯重扫）
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>KMP 前缀函数计算与线性模式匹配。</summary>
    class PrefixFunctionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixFunctionFast() = delete;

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

// ---- 合并自 Algorithms/PrefixSumFast.h ----
// ============================================================================
//  ASL/Algorithms/PrefixSumFast.h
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
    class PrefixSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixSumFast() = delete;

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

// ---- 合并自 Algorithms/RotateFast.h ----
// ============================================================================
//  ASL/Algorithms/RotateFast.h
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
    class RotateFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateFast() = delete;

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

// ---- 合并自 Algorithms/SieveFast.h ----
// ============================================================================
//  ASL/Algorithms/SieveFast.h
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
    class SieveFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SieveFast() = delete;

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

// ---- 合并自 Algorithms/SlidingWindowFast.h ----
// ============================================================================
//  ASL/Algorithms/SlidingWindowFast.h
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
    class SlidingWindowFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlidingWindowFast() = delete;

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

// ---- 合并自 Algorithms/SortedSetOpsFast.h ----
// ============================================================================
//  ASL/Algorithms/SortedSetOpsFast.h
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
    class SortedSetOpsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedSetOpsFast() = delete;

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

// ---- 合并自 Algorithms/SubsequenceFast.h ----
// ============================================================================
//  ASL/Algorithms/SubsequenceFast.h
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
    class SubsequenceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SubsequenceFast() = delete;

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

// ---- 合并自 Algorithms/TopKFast.h ----
// ============================================================================
//  ASL/Algorithms/TopKFast.h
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
    class TopKFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TopKFast() = delete;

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
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), reversed);
                }
                else if (comparison(buffer[0], value))
                {
                    T ignored;
                    (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, ignored, reversed);
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), reversed);
                }
            }
            for (SizeType i = heapSize; i > 0; --i)
            {
                T out;
                (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, out, reversed);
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
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), comparison);
                }
                else if (comparison(value, buffer[0]))
                {
                    T ignored;
                    (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, ignored, comparison);
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), comparison);
                }
            }
            const SizeType written = heapSize;
            for (SizeType i = written; i > 0; --i)
            {
                T out;
                (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, out, comparison);
                output[i - 1] = out;
            }
            return written;
        }
    };
}  // namespace ASL::Algorithms

// ---- 合并自 Algorithms/TransposeFast.h ----
// ============================================================================
//  ASL/Algorithms/TransposeFast.h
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
    class TransposeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TransposeFast() = delete;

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

// ---- 合并自 Algorithms/ZFunctionFast.h ----
// ============================================================================
//  ASL/Algorithms/ZFunctionFast.h
//  Z 函数（每个后缀与全串的最长公共前缀）及线性模式搜索
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>Z 函数计算与基于 Z 盒的线性模式搜索。</summary>
    class ZFunctionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZFunctionFast() = delete;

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
