#pragma once

// ============================================================================
//  ASL/Algorithms/RangeStructures.h
//  区间查询与静态范围结构：IntervalUnion / DisjointSparseTable / SparseTable / MergeSortTree / SegmentTree2D / MoAlgorithm / BinaryLifting
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  七种结构都回答「某个区间/范围上的聚合查询」：区间并、稀疏表 RMQ、归并排序树、二维线段树、莫队离线查询、倍增跳跃。
//  共同前提是静态或增量式预处理 + O(1)~O(log n) 查询，合并后区间规范化与哨兵处理只有一份。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <utility>
#include <vector>
#include <bit>
#include <functional>
#include <numeric>
#include <limits>
#include <cmath>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/IntervalUnion.h
    //  //  区间并集：动态插入闭区间并合并，查询覆盖点数与包含关系
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/IntervalSet.h 面向单个区间区间算术；本文件面向"一堆闭整数区间
    //  //  的并集"：不断 Add([lo,hi]) 后自动合并重叠或相邻区间，保持有序不重叠，
    //  //  支持 O(log k) 包含查询与 O(1) 读取总覆盖点数。用于 ID 段管理、内存块分配、
    //  //  时间片覆盖、IP 段合并等。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * intervals_ 始终按 lo 升序、两两不重叠且不相邻（相邻即合并）；
    //  //  * Add 先二分定位，向前/向后吞并所有重叠或相邻的区间；
    //  //  * 覆盖点数 = Σ(hi - lo + 1)，用 Int64 累加避免溢出。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  lo > hi 的区间被忽略；重复添加幂等；空并集覆盖点数为 0。
    // ========================================================================


    /// <summary>闭整数区间并集。</summary>
    class IntervalUnion final
    {
    private:
        /// <summary>有序、不重叠、不相邻的区间列表（闭区间）。</summary>
        std::vector<std::pair<Int64, Int64>> intervals_;

    public:
        /// <summary>添加一个闭区间并合并。</summary>
        /// <param name="lo">下界（含）。</param>
        /// <param name="hi">上界（含）。</param>
        void Add(Int64 lo, Int64 hi)
        {
            if (lo > hi)
            {
                return;
            }
            // 找到第一个右端点 >= lo-1 的区间（可能与之重叠或相邻）。
            // 用 hi>=lo 的前提把 lo-1 换成"不能与 [lo,hi] 重叠或相邻"的判据，
            // 避免 lo==INT64_MIN 时 lo-1 有符号下溢（未定义行为）。
            SizeType left = 0;
            while (left < intervals_.size()
                && intervals_[left].second < lo
                && intervals_[left].second + 1 < lo)
            {
                ++left;
            }
            // 向后吞并所有与 [lo,hi] 重叠或相邻的区间
            SizeType right = left;
            while (right < intervals_.size() && intervals_[right].first <= hi + 1)
            {
                if (intervals_[right].first < lo)
                {
                    lo = intervals_[right].first;
                }
                if (intervals_[right].second > hi)
                {
                    hi = intervals_[right].second;
                }
                ++right;
            }
            // 用合并后的 [lo,hi] 替换 [left, right)
            intervals_.erase(intervals_.begin() + static_cast<std::ptrdiff_t>(left),
                             intervals_.begin() + static_cast<std::ptrdiff_t>(right));
            intervals_.insert(intervals_.begin() + static_cast<std::ptrdiff_t>(left),
                              std::make_pair(lo, hi));
        }

        /// <summary>判断某整数点是否被覆盖。</summary>
        /// <param name="point">整数点。</param>
        /// <returns>被覆盖返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 point) const
        {
            // 二分找第一个 first > point 的区间，检查前一个
            SizeType low = 0;
            SizeType high = intervals_.size();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (intervals_[middle].first <= point)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low == 0)
            {
                return false;
            }
            return intervals_[low - 1].second >= point;
        }

        /// <summary>覆盖的整数点总数。</summary>
        /// <returns>所有区间长度之和。</returns>
        [[nodiscard]] Int64 Coverage() const
        {
            Int64 total = 0;
            for (const auto& interval : intervals_)
            {
                total += interval.second - interval.first + 1;
            }
            return total;
        }

        /// <summary>合并后区间段数。</summary>
        /// <returns>不重叠区间个数。</returns>
        [[nodiscard]] SizeType RangeCount() const noexcept
        {
            return intervals_.size();
        }

        /// <summary>清空并集。</summary>
        void Clear()
        {
            intervals_.clear();
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/DisjointSparseTable.h
    //  //  不相交稀疏表（Disjoint Sparse Table）：静态区间最值，查询 O(1)
    //  //
    //  //  与已有实现的关系（审计说明）
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/SparseTable.h 已经是静态 RMQ，查询 O(1)（用两个可能重叠的幂次块）；
    //  //  Algorithms/SparseTable2D.h 是二维版本。本文件的**不相交**稀疏表用另一种
    //  //  分治结构：每层以 2^k 为半块，从块中心向两侧分别求后缀/前缀最值，查询时
    //  //  l 与 r 落在中心两侧、两段**不相交**，直接 min 两值即得答案。它不需要幂次
    //  //  重叠、也不需要额外 log 因子，代价是构建常数更大。二者结果完全一致，可按
    //  //  偏好选用；大面积一次性查询用 SparseTable，需极简查询路径时用本结构。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 第 k 层：把数组按 2^(k+1) 分块，块中心 mid = 2^k 处向左右扩展，
    //  //    左半填"到 mid-1 的后缀最值"，右半填"从 mid 的前缀最值"；
    //  //  * 查询 [l,r]（闭）：l==r 直接取原值；否则 k = msb(l^r)，答案 = min(st[k][l], st[k][r])。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空数组 Query 返回 false；逆序/越界区间返回 false；单元素区间直接返回该值。
    // ========================================================================


    /// <summary>不相交稀疏表：静态区间最值。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">极值比较器，默认 std::less（取最小）。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class DisjointSparseTable final
    {
    private:
        /// <summary>元素个数。</summary>
        SizeType count_ = 0;
        /// <summary>原数组副本（用于单元素区间）。</summary>
        std::vector<T> values_;
        /// <summary>各层的前/后缀最值，st_[k][i]。</summary>
        std::vector<std::vector<T>> table_;
        /// <summary>比较器。</summary>
        TCompare compare_{};

        /// <summary>两值取更优（按比较器）。</summary>
        /// <param name="a">值 a。</param>
        /// <param name="b">值 b。</param>
        /// <returns>更优值。</returns>
        [[nodiscard]] const T& Better(const T& a, const T& b) const
        {
            return compare_(b, a) ? b : a;
        }

    public:
        /// <summary>从一段元素构建。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        template <typename Iterator>
        void Build(Iterator first, Iterator last)
        {
            values_.assign(first, last);
            count_ = values_.size();
            table_.clear();
            if (count_ == 0)
            {
                return;
            }
            const SizeType levels = (count_ <= 1) ? 0 : std::bit_width(count_ - 1);
            table_.assign(levels, {});
            for (SizeType k = 0; k < levels; ++k)
            {
                std::vector<T>& layer = table_[k];
                layer = values_;   // 未被覆盖的位置保持原值
                const SizeType block = static_cast<SizeType>(1) << k;
                for (SizeType mid = block; mid < count_; mid += 2 * block)
                {
                    // 左半 [mid-block, mid-1]：从 mid-1 向左的后缀最值
                    layer[mid - 1] = values_[mid - 1];
                    for (SizeType i = mid - 1; i > 0 && i > mid - block; --i)
                    {
                        layer[i - 1] = Better(values_[i - 1], layer[i]);
                    }
                    // 右半 [mid, min(mid+block, count)-1]：从 mid 向右的前缀最值
                    layer[mid] = values_[mid];
                    for (SizeType i = mid + 1; i < count_ && i < mid + block; ++i)
                    {
                        layer[i] = Better(values_[i], layer[i - 1]);
                    }
                }
            }
        }

        /// <summary>查询闭区间 [left,right] 的最值。</summary>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <param name="output">最值。</param>
        /// <returns>参数合法返回 true。</returns>
        bool Query(SizeType left, SizeType right, T& output) const
        {
            if (count_ == 0 || left > right || right >= count_)
            {
                return false;
            }
            if (left == right)
            {
                output = values_[left];
                return true;
            }
            const SizeType level = std::bit_width(left ^ right) - 1;
            output = Better(table_[level][left], table_[level][right]);
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>数组长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/SparseTable.h
    //  //  SparseTable —— 静态区间聚合（RMQ），O(n log n) 预处理 + O(1) 查询
    //  //
    //  //  与 SegmentTree / FenwickTree 的分工
    //  //  --------------------------------------------------------------------------
    //  //    SegmentTree  支持点更新，查询 O(log n)，只要求结合律（可处理非幂等
    //  //                 操作，如字符串拼接、矩阵乘）；
    //  //    FenwickTree  前缀和，点更新 + 区间查询 O(log n)，要求可逆；
    //  //    SparseTable  **不更新**，但查询 O(1)，且没有递归/指针追逐；
    //  //                 要求操作幂等（min / max / gcd / bitwise and|or），
    //  //                 这样两个重叠的 2^k 区间可以合并覆盖整个查询区间。
    //  //
    //  //  典型场景：静态数组上的大量区间最值查询（LCA 的欧拉序 RMQ、日志窗口、
    //  //  离线统计）。若数据会变，请改用 SegmentTree。
    //  //
    //  //  用法
    //  //  --------------------------------------------------------------------------
    //  //      Int32 data[] = {3, 1, 4, 1, 5};
    //  //      SparseTable<Int32> minimum(data, 5);
    //  //      Int32 value = minimum.Query(1, 4);     // [1,4) 的最小值 = 1
    //  //
    //  //      SparseTable<Int32, MaximumOp<Int32>> maximum(data, 5);
    //  //
    //  //  约定
    //  //  --------------------------------------------------------------------------
    //  //  * 区间为半开 [left, right)；越界自动裁剪；
    //  //  * 裁剪后为空区间时 Query 抛 InvalidOperationException，TryQuery 返回 false；
    //  //  * 构造时复制数据，不持有外部缓冲区；
    //  //  * 空间 O(n log n)，n 很大时请评估内存（n=1e6 约 20M 个元素）。
    // ========================================================================


    /// <summary>最小值幂等操作。</summary>
    template <typename T>
    struct MinimumOp
    {
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T operator()(const T& left, const T& right) const
        {
            return right < left ? right : left;
        }
    };

    /// <summary>最大值幂等操作。</summary>
    template <typename T>
    struct MaximumOp
    {
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T operator()(const T& left, const T& right) const
        {
            return left < right ? right : left;
        }
    };

    /// <summary>最大公约数幂等操作（整数）。</summary>
    template <typename T>
    struct GreatestCommonDivisorOp
    {
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T operator()(const T& left, const T& right) const
        {
            return static_cast<T>(std::gcd(left, right));
        }
    };

    /// <summary>静态区间聚合表。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="Combine">幂等二元操作，默认取最小值。</typeparam>
    template <typename T, typename Combine = MinimumOp<T>>
    class SparseTable final
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>CombineType</c>：等价于声明中的目标类型。</summary>
        using CombineType = Combine;

        /// <summary>构造 <c>SparseTable</c>：按参数初始化实例。</summary>
        SparseTable() = default;

        template <typename Iterator>
        /// <summary>构造 <c>SparseTable</c>：按参数初始化实例。</summary>
        /// <param name="first">输入参数 <c>first</c>。</param>
        /// <param name="count">输入参数 <c>count</c>。</param>
        /// <param name="combine">输入参数 <c>combine</c>。</param>
        SparseTable(Iterator first, SizeType count, Combine combine = Combine())
            : operation(std::move(combine))
        {
            Build(first, count);
        }

        /// <summary>从迭代器建立索引（会覆盖旧内容）。</summary>
        template <typename Iterator>
        void Build(Iterator first, SizeType count)
        {
            table.Clear();
            logarithms.Clear();
            elementCount = count;
            if (count == 0)
            {
                return;
            }

            logarithms.Resize(count + 1);
            logarithms[1] = 0;
            for (SizeType i = 2; i <= count; ++i)
            {
                logarithms[i] = logarithms[i / 2] + 1;
            }

            Collections::List<T> base;
            base.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                base.PushBack(*(first + static_cast<std::ptrdiff_t>(i)));
            }
            table.PushBack(std::move(base));

            for (SizeType level = 1; (static_cast<SizeType>(1) << level) <= count; ++level)
            {
                const SizeType span = static_cast<SizeType>(1) << level;
                const SizeType half = span >> 1;
                const SizeType length = count - span + 1;
                Collections::List<T> current;
                current.Reserve(length);
                const Collections::List<T>& previous = table[level - 1];
                for (SizeType i = 0; i < length; ++i)
                {
                    current.PushBack(operation(previous[i], previous[i + half]));
                }
                table.PushBack(std::move(current));
            }
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount == 0; }

        /// <summary>查询半开区间 [left, right)，O(1)。空区间抛异常。</summary>
        [[nodiscard]] T Query(SizeType left, SizeType right) const
        {
            if (left >= right || right > elementCount)
            {
                if (right > elementCount)
                {
                    right = elementCount;
                }
                if (left >= right)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation(
                        "SparseTable query range is empty");
                }
            }
            return QueryUnchecked(left, right);
        }

        /// <summary>无异常查询；区间为空或越界到空时返回 false。</summary>
        [[nodiscard]] bool TryQuery(SizeType left, SizeType right, T& output) const
        {
            if (right > elementCount)
            {
                right = elementCount;
            }
            if (left >= right || right > elementCount)
            {
                return false;
            }
            output = QueryUnchecked(left, right);
            return true;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            table.Clear();
            logarithms.Clear();
            elementCount = 0;
        }

    private:
        [[nodiscard]] T QueryUnchecked(SizeType left, SizeType right) const
        {
            const SizeType length = right - left;
            const SizeType level = logarithms[length];
            const SizeType span = static_cast<SizeType>(1) << level;
            return operation(table[level][left], table[level][right - span]);
        }

        Collections::List<Collections::List<T>> table;
        Collections::List<SizeType> logarithms;
        SizeType elementCount = 0;
        Combine operation;
    };

    // ========================================================================
    //  //  ASL/Algorithms/MergeSortTree.h
    //  //  归并排序树：静态数组上区间「<=x」与「[lo,hi]」计数查询，O(log² n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 下已有线段树（区间和）与 PersistentSegmentTree（可持久化），
    //  //  但"区间内小于等于某值的元素个数"需要每个节点存排序数组的结构——归并排序树。
    //  //  用于区间中位数、区间逆序对、离线二维统计。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 建树时每个节点保存其覆盖区间的排序副本（归并自底向上）；
    //  //  * CountLE(l,r,x) 把区间拆成 O(log n) 个节点，每个节点二分统计；
    //  //  * CountRange(l,r,lo,hi) = CountLE(hi) - CountLE(lo-1)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空数组返回 0；下标越界自动裁剪到 [0,n-1]；l>r 返回 0。
    // ========================================================================


    /// <summary>归并排序树（静态区间计数）。</summary>
    class MergeSortTree final
    {
    private:
        /// <summary>每个节点的排序数组（下标 1 起，类似堆）。</summary>
        std::vector<std::vector<Int64>> tree_;
        /// <summary>元素个数。</summary>
        SizeType count_ = 0;

        /// <summary>递归建树（标准 4n 线段树，避免非 2 幂长度时堆式下标错位）。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="values">源数组。</param>
        void Build(SizeType node, SizeType left, SizeType right,
                   const std::vector<Int64>& values)
        {
            if (left == right)
            {
                tree_[node].push_back(values[left]);
                return;
            }
            const SizeType mid = left + (right - left) / 2;
            Build(node * 2, left, mid, values);
            Build(node * 2 + 1, mid + 1, right, values);
            auto& a = tree_[node * 2];
            auto& b = tree_[node * 2 + 1];
            auto& merged = tree_[node];
            merged.resize(a.size() + b.size());
            std::merge(a.begin(), a.end(), b.begin(), b.end(), merged.begin());
        }

        /// <summary>在节点覆盖区间内统计 &lt;= value 的个数。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="queryLeft">查询左端。</param>
        /// <param name="queryRight">查询右端。</param>
        /// <param name="value">上界。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType CountInNode(SizeType node, SizeType left, SizeType right,
                                           SizeType queryLeft, SizeType queryRight,
                                           Int64 value) const
        {
            if (queryLeft <= left && right <= queryRight)
            {
                const auto& sorted = tree_[node];
                return static_cast<SizeType>(
                    std::upper_bound(sorted.begin(), sorted.end(), value) - sorted.begin());
            }
            const SizeType mid = left + (right - left) / 2;
            SizeType total = 0;
            if (queryLeft <= mid)
            {
                total += CountInNode(node * 2, left, mid, queryLeft, queryRight, value);
            }
            if (queryRight > mid)
            {
                total += CountInNode(node * 2 + 1, mid + 1, right, queryLeft, queryRight, value);
            }
            return total;
        }

    public:
        /// <summary>从数组建树。</summary>
        /// <param name="values">源数组。</param>
        explicit MergeSortTree(const std::vector<Int64>& values)
        {
            count_ = values.size();
            tree_.assign((count_ == 0 ? 1 : count_) * 4 + 4, {});
            if (count_ > 0)
            {
                Build(1, 0, count_ - 1, values);
            }
        }

        /// <summary>区间内 &lt;= value 的元素个数。</summary>
        /// <param name="l">左端（含）。</param>
        /// <param name="r">右端（含）。</param>
        /// <param name="value">上界。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType CountLE(SizeType l, SizeType r, Int64 value) const
        {
            if (count_ == 0 || l > r)
            {
                return 0;
            }
            l = (std::min)(l, count_ - 1);
            r = (std::min)(r, count_ - 1);
            const SizeType size = count_;
            return CountInNode(1, 0, size - 1, l, r, value);
        }

        /// <summary>区间内 [lo,hi] 的元素个数。</summary>
        /// <param name="l">左端。</param>
        /// <param name="r">右端。</param>
        /// <param name="lo">下界。</param>
        /// <param name="hi">上界。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType CountRange(SizeType l, SizeType r, Int64 lo, Int64 hi) const
        {
            if (lo > hi || count_ == 0 || l > r)
            {
                return 0;
            }
            const SizeType upper = CountLE(l, r, hi);
            const SizeType lower = (lo == (std::numeric_limits<Int64>::min)())
                ? 0 : CountLE(l, r, lo - 1);
            return upper - lower;
        }

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/SegmentTree2D.h
    //  //  二维线段树：点更新 + 矩形区域和查询，O(log² n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 下有一维线段树与 MergeSortTree（区间计数），但二维区域和
    //  //  （网格热力图统计、图像积分、矩阵子区域求和）需要"线段树套线段树"。
    //  //  本文件实现点更新 + 矩形查询的静态二维线段树，可对拍暴力矩阵。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 外层按行建树，每个外层节点持有一棵按列建的内层树；
    //  //  * Add(x,y,delta)：沿外层根到 x 叶的路径，逐层更新内层 y；
    //  //  * Query(x1,y1,x2,y2)：外层分解行区间为 O(log rows) 个节点，每个节点
    //  //    在内层树查询列区间，求和。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  rows/cols>=1；越界查询自动裁剪；空区域返回 0。
    // ========================================================================


    /// <summary>二维线段树（点更新 + 矩形和）。</summary>
    class SegmentTree2D final
    {
    private:
        /// <summary>行数。</summary>
        SizeType rows_ = 0;
        /// <summary>列数。</summary>
        SizeType cols_ = 0;
        /// <summary>外层节点的内层树列表（下标 1 起）。</summary>
        std::vector<std::vector<Int64>> outer_;

        /// <summary>更新某内层树的某列。</summary>
        /// <param name="tree">内层树。</param>
        /// <param name="node">内层节点。</param>
        /// <param name="left">左端。</param>
        /// <param name="right">右端。</param>
        /// <param name="col">目标列。</param>
        /// <param name="delta">增量。</param>
        static void InnerAdd(std::vector<Int64>& tree, SizeType node, SizeType left,
                             SizeType right, SizeType col, Int64 delta)
        {
            tree[node] += delta;
            if (left == right)
            {
                return;
            }
            const SizeType mid = left + (right - left) / 2;
            if (col <= mid)
            {
                InnerAdd(tree, node * 2, left, mid, col, delta);
            }
            else
            {
                InnerAdd(tree, node * 2 + 1, mid + 1, right, col, delta);
            }
        }

        /// <summary>查询某内层树的列区间和。</summary>
        /// <param name="tree">内层树。</param>
        /// <param name="node">内层节点。</param>
        /// <param name="left">左端。</param>
        /// <param name="right">右端。</param>
        /// <param name="ql">查询左端。</param>
        /// <param name="qr">查询右端。</param>
        /// <returns>区间和。</returns>
        [[nodiscard]] static Int64 InnerQuery(const std::vector<Int64>& tree, SizeType node,
                                              SizeType left, SizeType right,
                                              SizeType ql, SizeType qr)
        {
            if (ql <= left && right <= qr)
            {
                return tree[node];
            }
            const SizeType mid = left + (right - left) / 2;
            Int64 total = 0;
            if (ql <= mid)
            {
                total += InnerQuery(tree, node * 2, left, mid, ql, qr);
            }
            if (qr > mid)
            {
                total += InnerQuery(tree, node * 2 + 1, mid + 1, right, ql, qr);
            }
            return total;
        }

        /// <summary>沿外层路径更新内层树。</summary>
        /// <param name="node">外层节点。</param>
        /// <param name="left">行左端。</param>
        /// <param name="right">行右端。</param>
        /// <param name="row">目标行。</param>
        /// <param name="col">目标列。</param>
        /// <param name="delta">增量。</param>
        void OuterAdd(SizeType node, SizeType left, SizeType right,
                      SizeType row, SizeType col, Int64 delta)
        {
            InnerAdd(outer_[node], 1, 0, cols_ - 1, col, delta);
            if (left == right)
            {
                return;
            }
            const SizeType mid = left + (right - left) / 2;
            if (row <= mid)
            {
                OuterAdd(node * 2, left, mid, row, col, delta);
            }
            else
            {
                OuterAdd(node * 2 + 1, mid + 1, right, row, col, delta);
            }
        }

        /// <summary>外层分解行区间并查询内层。</summary>
        /// <param name="node">外层节点。</param>
        /// <param name="left">行左端。</param>
        /// <param name="right">行右端。</param>
        /// <param name="r1">查询行左端。</param>
        /// <param name="r2">查询行右端。</param>
        /// <param name="c1">查询列左端。</param>
        /// <param name="c2">查询列右端。</param>
        /// <returns>矩形和。</returns>
        [[nodiscard]] Int64 OuterQuery(SizeType node, SizeType left, SizeType right,
                                       SizeType r1, SizeType r2,
                                       SizeType c1, SizeType c2) const
        {
            if (r1 <= left && right <= r2)
            {
                return InnerQuery(outer_[node], 1, 0, cols_ - 1, c1, c2);
            }
            const SizeType mid = left + (right - left) / 2;
            Int64 total = 0;
            if (r1 <= mid)
            {
                total += OuterQuery(node * 2, left, mid, r1, r2, c1, c2);
            }
            if (r2 > mid)
            {
                total += OuterQuery(node * 2 + 1, mid + 1, right, r1, r2, c1, c2);
            }
            return total;
        }

    public:
        /// <summary>构造二维树。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        SegmentTree2D(SizeType rows, SizeType cols)
            : rows_(rows < 1 ? 1 : rows)
            , cols_(cols < 1 ? 1 : cols)
            , outer_(rows_ * 4 + 4, std::vector<Int64>(cols_ * 4 + 4, 0))
        {
        }

        /// <summary>点更新。</summary>
        /// <param name="row">行。</param>
        /// <param name="col">列。</param>
        /// <param name="delta">增量。</param>
        /// <returns>合法返回 true。</returns>
        bool Add(SizeType row, SizeType col, Int64 delta)
        {
            if (row >= rows_ || col >= cols_)
            {
                return false;
            }
            OuterAdd(1, 0, rows_ - 1, row, col, delta);
            return true;
        }

        /// <summary>矩形和查询。</summary>
        /// <param name="r1">行左端（含）。</param>
        /// <param name="c1">列左端（含）。</param>
        /// <param name="r2">行右端（含）。</param>
        /// <param name="c2">列右端（含）。</param>
        /// <returns>区域内元素和；空区域返回 0。</returns>
        [[nodiscard]] Int64 Query(SizeType r1, SizeType c1, SizeType r2, SizeType c2) const
        {
            if (r1 > r2 || c1 > c2 || r1 >= rows_ || c1 >= cols_)
            {
                return 0;
            }
            r2 = (std::min)(r2, rows_ - 1);
            c2 = (std::min)(c2, cols_ - 1);
            return OuterQuery(1, 0, rows_ - 1, r1, r2, c1, c2);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MoAlgorithm.h
    //  //  莫队算法：离线批量区间"不同元素个数"查询，O((n+q)√n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/FenwickTree 处理可减的区间聚合（和/异或），但"区间内不同的
    //  //  元素个数"不满足减法性质，无法用前缀和。莫队把查询按左端点分块、块内按
    //  //  右端点排序，用双指针在相邻查询间平移窗口、增量维护计数，均摊 O(√n) 每步。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 块大小取 ⌈√n⌉；查询按 (left/块, right) 排序，偶数块 right 升序、奇数块
    //  //    降序以缩短指针回扫；
    //  //  * 双指针维护闭区间 [curLeft, curRight]，进入/离开一个位置时更新频次表与
    //  //    不同计数；
    //  //  * 值域用最大元素 +1 大小的频次数组（调用方保证非负小整数）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空数组或空查询集合 Run 后无结果；逆序区间（left>right）在 AddQuery 时被
    //  //  拒绝（返回 InvalidIndex）；值必须非负（负值在 Build 时截断为 0）。
    // ========================================================================


    /// <summary>莫队：离线区间不同元素个数。</summary>
    class MoAlgorithm final
    {
    private:
        /// <summary>一个查询。</summary>
        struct Query
        {
            /// <summary>左端（含）。</summary>
            Int32 Left = 0;
            /// <summary>右端（含）。</summary>
            Int32 Right = 0;
            /// <summary>原始顺序下标。</summary>
            SizeType Index = 0;
        };

        /// <summary>序列值。</summary>
        std::vector<Int32> values_;
        /// <summary>查询集合。</summary>
        std::vector<Query> queries_;
        /// <summary>每个查询的答案。</summary>
        std::vector<SizeType> answers_;
        /// <summary>频次表。</summary>
        std::vector<Int32> frequency_;
        /// <summary>块大小。</summary>
        SizeType block_ = 1;
        /// <summary>当前不同元素计数。</summary>
        SizeType distinct_ = 0;
        /// <summary>是否已运行。</summary>
        bool ran_ = false;

        /// <summary>把一个位置纳入窗口。</summary>
        /// <param name="position">位置。</param>
        void Enter(Int32 position)
        {
            const Int32 value = values_[static_cast<SizeType>(position)];
            if (frequency_[static_cast<SizeType>(value)] == 0)
            {
                ++distinct_;
            }
            ++frequency_[static_cast<SizeType>(value)];
        }

        /// <summary>把一个位置移出窗口。</summary>
        /// <param name="position">位置。</param>
        void Leave(Int32 position)
        {
            const Int32 value = values_[static_cast<SizeType>(position)];
            --frequency_[static_cast<SizeType>(value)];
            if (frequency_[static_cast<SizeType>(value)] == 0)
            {
                --distinct_;
            }
        }

    public:
        /// <summary>用一段非负整数构建。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        template <typename Iterator>
        void Build(Iterator first, Iterator last)
        {
            values_.clear();
            for (Iterator it = first; it != last; ++it)
            {
                const Int32 value = static_cast<Int32>(*it);
                values_.push_back(value < 0 ? 0 : value);
            }
            queries_.clear();
            answers_.clear();
            ran_ = false;
            const SizeType count = values_.size();
            block_ = (count == 0) ? 1 : (static_cast<SizeType>(std::sqrt(static_cast<double>(count))) + 1);
            Int32 maximum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (values_[i] > maximum)
                {
                    maximum = values_[i];
                }
            }
            frequency_.assign(static_cast<SizeType>(maximum) + 1, 0);
            distinct_ = 0;
        }

        /// <summary>添加一个查询（闭区间）。</summary>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <returns>查询下标；区间非法返回 InvalidIndex。</returns>
        SizeType AddQuery(SizeType left, SizeType right)
        {
            if (values_.empty() || left > right || right >= values_.size())
            {
                return InvalidIndex;
            }
            Query query;
            query.Left = static_cast<Int32>(left);
            query.Right = static_cast<Int32>(right);
            query.Index = queries_.size();
            queries_.push_back(query);
            answers_.push_back(0);
            ran_ = false;
            return query.Index;
        }

        /// <summary>执行全部查询（离线排序 + 双指针平移）。</summary>
        void Run()
        {
            if (queries_.empty())
            {
                ran_ = true;
                return;
            }
            std::sort(queries_.begin(), queries_.end(),
                      [this](const Query& a, const Query& b)
                      {
                          const SizeType blockA = static_cast<SizeType>(a.Left) / block_;
                          const SizeType blockB = static_cast<SizeType>(b.Left) / block_;
                          if (blockA != blockB)
                          {
                              return blockA < blockB;
                          }
                          // 偶数块升序、奇数块降序，减少右指针回扫
                          if ((blockA & 1u) == 0)
                          {
                              return a.Right < b.Right;
                          }
                          return a.Right > b.Right;
                      });

            std::fill(frequency_.begin(), frequency_.end(), 0);
            distinct_ = 0;
            Int32 curLeft = 0;
            Int32 curRight = -1;
            for (const Query& query : queries_)
            {
                while (curLeft > query.Left)
                {
                    --curLeft;
                    Enter(curLeft);
                }
                while (curRight < query.Right)
                {
                    ++curRight;
                    Enter(curRight);
                }
                while (curLeft < query.Left)
                {
                    Leave(curLeft);
                    ++curLeft;
                }
                while (curRight > query.Right)
                {
                    Leave(curRight);
                    --curRight;
                }
                answers_[query.Index] = distinct_;
            }
            ran_ = true;
        }

        /// <summary>读取某查询的答案。</summary>
        /// <param name="index">查询下标。</param>
        /// <returns>不同元素个数；未运行或越界返回 0。</returns>
        [[nodiscard]] SizeType Answer(SizeType index) const
        {
            if (!ran_ || index >= answers_.size())
            {
                return 0;
            }
            return answers_[index];
        }

        /// <summary>查询数量。</summary>
        /// <returns>已添加的查询个数。</returns>
        [[nodiscard]] SizeType QueryCount() const noexcept
        {
            return queries_.size();
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/BinaryLifting.h
    //  //  树上倍增：最近公共祖先（LCA）、第 k 个祖先、节点距离
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  核心图算法只处理一般图，没有把「以父指针给出的树」单独抽象出来。倍增表
    //  //  是 LCA、路径长度、树上第 k 级祖先的通用底座：构建 O(n log n)，查询
    //  //  O(log n)，全部用平坦的 UInt32 数组，避免每层一个 vector 的间接寻址。
    //  //
    //  //  输入约定
    //  //  --------------------------------------------------------------------------
    //  //  * `parent[i]` 是节点 i 的父节点；根满足 `parent[root] == root`；
    //  //  * 允许森林（多个根），但同一棵树内不能有环；
    //  //  * `parent` 中出现越界下标或环时 Build 返回 false，并清空内部状态；
    //  //  * 节点编号是 [0, count) 的 UInt32；`None` 表示无效结果。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  Build：时间 O(n log n)、空间 O(n log n)；
    //  //  Lca / KthAncestor / Distance：O(log n)；
    //  //  Depth：O(1)。
    // ========================================================================


    /// <summary>树上倍增表。</summary>
    class BinaryLifting final
    {
    public:
        /// <summary>无效节点 / 查询失败哨兵。</summary>
        static constexpr UInt32 None = 0xFFFFFFFFu;
        /// <summary>距离查询失败哨兵。</summary>
        static constexpr SizeType Unreachable = ~static_cast<SizeType>(0);

        /// <summary>用父指针数组构建倍增表。</summary>
        /// <param name="parent">父节点数组，根指向自己。</param>
        /// <param name="count">节点数。</param>
        /// <returns>输入合法返回 true；否则清空状态并返回 false。</returns>
        bool Build(const UInt32* parent, SizeType count)
        {
            table_.clear();
            depth_.clear();
            count_ = 0;
            levels_ = 0;
            if (parent == nullptr || count == 0 || count > static_cast<SizeType>(None))
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (parent[i] >= count)
                {
                    return false;
                }
            }

            // 先用三色标记求深度并检测环；路径按「离根近 → 远」的顺序回填。
            std::vector<UInt8> state(count, 0);
            std::vector<UInt32> path;
            path.reserve(count);
            depth_.assign(count, 0);
            for (SizeType start = 0; start < count; ++start)
            {
                if (state[start] == 2)
                {
                    continue;
                }
                path.clear();
                UInt32 node = static_cast<UInt32>(start);
                while (state[node] == 0)
                {
                    state[node] = 1;
                    path.push_back(node);
                    if (parent[node] == node)
                    {
                        break;   // 根：自指不是环
                    }
                    node = parent[node];
                }
                if (state[node] == 1 && parent[node] != node)
                {
                    table_.clear();
                    depth_.clear();
                    return false;   // 路径撞回当前路径上的非根节点 ⇒ 有环
                }
                while (!path.empty())
                {
                    const UInt32 current = path.back();
                    path.pop_back();
                    const UInt32 up = parent[current];
                    depth_[current] = (up == current)
                        ? 0
                        : depth_[up] + 1;
                    state[current] = 2;
                }
            }

            // 层数：最高位覆盖最大深度。
            levels_ = 1;
            while ((static_cast<SizeType>(1) << levels_) < count)
            {
                ++levels_;
            }
            table_.assign(count * levels_, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                table_[i] = parent[i];
            }
            for (SizeType level = 1; level < levels_; ++level)
            {
                const SizeType previous = (level - 1) * count;
                const SizeType current = level * count;
                for (SizeType i = 0; i < count; ++i)
                {
                    table_[current + i] = table_[previous + table_[previous + i]];
                }
            }
            count_ = count;
            return true;
        }

        /// <summary>节点数；未构建返回 0。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>节点深度（根为 0）。</summary>
        /// <param name="node">节点编号。</param>
        /// <returns>深度；越界返回 `Unreachable`。</returns>
        [[nodiscard]] SizeType Depth(UInt32 node) const noexcept
        {
            return (node < count_) ? depth_[node] : Unreachable;
        }

        /// <summary>第 k 个祖先（k 可为 0，返回自身）。</summary>
        /// <param name="node">起点。</param>
        /// <param name="steps">向上步数。</param>
        /// <returns>祖先编号；越界或步数超过深度返回 `None`。</returns>
        [[nodiscard]] UInt32 KthAncestor(UInt32 node, SizeType steps) const noexcept
        {
            if (node >= count_ || steps > depth_[node])
            {
                return None;
            }
            for (SizeType level = 0; level < levels_ && steps > 0; ++level)
            {
                if ((steps & 1u) != 0)
                {
                    node = table_[level * count_ + node];
                }
                steps >>= 1;
            }
            return node;
        }

        /// <summary>最近公共祖先。</summary>
        /// <param name="a">第一个节点。</param>
        /// <param name="b">第二个节点。</param>
        /// <returns>LCA；越界或不在同一棵树返回 `None`。</returns>
        [[nodiscard]] UInt32 Lca(UInt32 a, UInt32 b) const noexcept
        {
            if (a >= count_ || b >= count_)
            {
                return None;
            }
            if (depth_[a] < depth_[b])
            {
                const UInt32 temporary = a;
                a = b;
                b = temporary;
            }
            a = KthAncestor(a, depth_[a] - depth_[b]);
            if (a == b)
            {
                return a;
            }
            for (SizeType level = levels_; level-- > 0; )
            {
                const UInt32 upA = table_[level * count_ + a];
                const UInt32 upB = table_[level * count_ + b];
                if (upA != upB)
                {
                    a = upA;
                    b = upB;
                }
            }
            const UInt32 parentA = table_[a];
            const UInt32 parentB = table_[b];
            return (parentA == parentB) ? parentA : None;
        }

        /// <summary>两个节点的树上距离（边数）。</summary>
        /// <param name="a">第一个节点。</param>
        /// <param name="b">第二个节点。</param>
        /// <returns>边数；不在同一棵树返回 `Unreachable`。</returns>
        [[nodiscard]] SizeType Distance(UInt32 a, UInt32 b) const noexcept
        {
            const UInt32 ancestor = Lca(a, b);
            if (ancestor == None)
            {
                return Unreachable;
            }
            return depth_[a] + depth_[b] - 2 * depth_[ancestor];
        }

    private:
        /// <summary>按层展平的祖先表：`table_[level * count_ + node]`。</summary>
        std::vector<UInt32> table_;
        /// <summary>每个节点的深度。</summary>
        std::vector<SizeType> depth_;
        /// <summary>节点数。</summary>
        SizeType count_ = 0;
        /// <summary>层数。</summary>
        SizeType levels_ = 0;
    };

}  // namespace ASL::Algorithms
