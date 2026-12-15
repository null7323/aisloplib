#pragma once

// ============================================================================
//  ASL/Collections/RangeQueries.h
//  二维范围查询结构：Fenwick2D / SegmentTree / SparseTable2D / RandomAccessList
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  四种都支持「区间/二维区域上的聚合查询」：二维树状数组、线段树、二维稀疏表、随机访问列表。共享下标换算与哨兵处理。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"

#include <vector>
#include <functional>
#include <utility>
#include <algorithm>

namespace ASL::Collections
{
    // ========================================================================
    //  //  ASL/Collections/Fenwick2D.h
    //  //  二维树状数组：点加 + 子矩阵和，O(log²n) 单次
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/FenwickTree.h 是一维；矩阵区域累加（图像积分图、二维前缀和、
    //  //  棋盘类动态更新）需要二维版本。这里把一维"lowbit 上跳"推广到两维：点加
    //  //  沿 (r,c) 两个方向各自上跳，前缀和沿两个方向各自下减，再用容斥得到子矩阵和。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * tree_ 按 1 基下标存放（0 号位空出），行优先展平为单块内存：一次分配、
    //  //    行内列下标连续，点加与前缀和都只做一次数组下标计算；
    //  //  * 前缀和 Prefix(r,c) 是 [0..r]×[0..c] 的和（闭）；
    //  //  * 子矩阵和 = Prefix(r2,c2) - Prefix(r1-1,c2) - Prefix(r2,c1-1) + Prefix(r1-1,c1-1)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  行列非法 / 逆序区间返回 0；点加越界为 no-op。
    // ========================================================================


    /// <summary>二维树状数组：点加 + 子矩阵和。</summary>
    /// <typeparam name="T">累加与求和类型。</typeparam>
    template <typename T>
    class Fenwick2D final
    {
    private:
        /// <summary>行数。</summary>
        SizeType rows_ = 0;
        /// <summary>列数。</summary>
        SizeType cols_ = 0;
        /// <summary>行步长（cols_ + 1）。</summary>
        SizeType stride_ = 0;
        /// <summary>1 基树状数组，按行优先展平为单块内存，尺寸 (rows_+1)×(cols_+1)。</summary>
        std::vector<T> tree_;

        /// <summary>最低有效位。</summary>
        /// <param name="value">正整数。</param>
        /// <returns>lowbit。</returns>
        [[nodiscard]] static SizeType LowBit(SizeType value) noexcept
        {
            return value & (~value + 1);
        }

        /// <summary>前缀和：闭区间 [0..r]×[0..c]。</summary>
        /// <param name="r">行上界。</param>
        /// <param name="c">列上界。</param>
        /// <returns>前缀和。</returns>
        [[nodiscard]] T Prefix(SizeType r, SizeType c) const
        {
            T sum{};
            for (SizeType i = r + 1; i > 0; i -= LowBit(i))
            {
                const SizeType row = i * stride_;
                for (SizeType j = c + 1; j > 0; j -= LowBit(j))
                {
                    sum = sum + tree_[row + j];
                }
            }
            return sum;
        }

    public:
        /// <summary>构造并清零指定尺寸的矩阵。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        void Build(SizeType rows, SizeType cols)
        {
            rows_ = rows;
            cols_ = cols;
            stride_ = cols + 1;
            tree_.assign((rows + 1) * stride_, T{});
        }

        /// <summary>在 (r,c) 处加一个值。</summary>
        /// <param name="r">行下标（0 基）。</param>
        /// <param name="c">列下标（0 基）。</param>
        /// <param name="delta">增量。</param>
        void Add(SizeType r, SizeType c, const T& delta)
        {
            if (r >= rows_ || c >= cols_)
            {
                return;
            }
            for (SizeType i = r + 1; i <= rows_; i += LowBit(i))
            {
                const SizeType row = i * stride_;
                for (SizeType j = c + 1; j <= cols_; j += LowBit(j))
                {
                    tree_[row + j] = tree_[row + j] + delta;
                }
            }
        }

        /// <summary>查询闭子矩阵 [r1,r2]×[c1,c2] 的和。</summary>
        /// <param name="r1">上边界。</param>
        /// <param name="c1">左边界。</param>
        /// <param name="r2">下边界。</param>
        /// <param name="c2">右边界。</param>
        /// <returns>子矩阵和；参数非法返回 0。</returns>
        [[nodiscard]] T SubmatrixSum(SizeType r1, SizeType c1, SizeType r2, SizeType c2) const
        {
            if (rows_ == 0 || cols_ == 0 || r1 > r2 || c1 > c2 || r2 >= rows_ || c2 >= cols_)
            {
                return T{};
            }
            T result = Prefix(r2, c2);
            if (r1 > 0)
            {
                result = result - Prefix(r1 - 1, c2);
            }
            if (c1 > 0)
            {
                result = result - Prefix(r2, c1 - 1);
            }
            if (r1 > 0 && c1 > 0)
            {
                result = result + Prefix(r1 - 1, c1 - 1);
            }
            return result;
        }

        /// <summary>读取单点值。</summary>
        /// <param name="r">行下标。</param>
        /// <param name="c">列下标。</param>
        /// <returns>该点值；越界返回零。</returns>
        [[nodiscard]] T Point(SizeType r, SizeType c) const
        {
            return SubmatrixSum(r, c, r, c);
        }

        /// <summary>行数。</summary>
        /// <returns>矩阵行数。</returns>
        [[nodiscard]] SizeType Rows() const noexcept
        {
            return rows_;
        }

        /// <summary>列数。</summary>
        /// <returns>矩阵列数。</returns>
        [[nodiscard]] SizeType Cols() const noexcept
        {
            return cols_;
        }
    };

    // ========================================================================
    //  //  ASL/Collections/SegmentTree.h
    //  //  SegmentTree —— 迭代式线段树（点更新 + 区间聚合）
    //  //
    //  //    * Reset(count, identity)  —— 重置为 count 个 identity
    //  //    * Build(first, last, id)  —— 由区间一次构建，O(n)
    //  //    * Set(index, value)       —— 单点赋值并向上合并，O(log n)
    //  //    * Query(left, right)      —— 半开区间 [left, right) 聚合，O(log n)
    //  //
    //  //  与 FenwickTree 的分工
    //  //  --------------------------------------------------------------------------
    //  //  Fenwick 只适合「可减」的聚合（和），区间最值 / gcd / 拼接都做不到；
    //  //  线段树只要求合并操作满足**结合律**，因此 min / max / gcd / 字符串拼接
    //  //  都能用。本实现是迭代式（不递归），叶子数补齐到 2 的幂；查询时把左右
    //  //  两侧分别累积，因此非交换操作（拼接、矩阵乘）也保持原顺序。
    //  //
    //  //  使用约定
    //  //  --------------------------------------------------------------------------
    //  //  * Combine 必须是可默认构造、无状态的二元函数对象，且满足结合律；
    //  //  * identity 必须是该操作的单位元（求和为 0、取最小为 +∞ 等）；
    //  //  * 越界 Set 静默忽略、越界 Query 按有效范围裁剪，不抛异常（与 Fenwick
    //  //    的「调用方保证下标有效」风格一致，但不会越界写内存）。
    // ========================================================================


    /// <summary>迭代式线段树：点更新 + 区间聚合。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="Combine">满足结合律的二元合并函数对象。</typeparam>
    template <typename T, typename Combine = std::plus<T>>
    class SegmentTree final
    {
    public:
        /// <summary>构造空树。</summary>
        SegmentTree() = default;

        /// <summary>构造 count 个 identity 的树。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="identity">合并单位元。</param>
        explicit SegmentTree(SizeType count, const T& identity)
        {
            Reset(count, identity);
        }

        /// <summary>重置为 count 个 identity。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="identity">合并单位元。</param>
        void Reset(SizeType count, const T& identity)
        {
            identityValue = identity;
            elementCount = count;
            leafCount = 1;
            while (leafCount < count) { leafCount <<= 1; }
            nodes.Assign(leafCount * 2u, identityValue);
        }

        /// <summary>由区间一次构建（O(n)，比逐点 Set 快）。</summary>
        /// <param name="first">起始迭代器。</param>
        /// <param name="last">结束迭代器。</param>
        /// <param name="identity">合并单位元。</param>
        template <typename InputIterator>
        void Build(InputIterator first, InputIterator last, const T& identity)
        {
            SizeType count = 0;
            for (InputIterator it = first; it != last; ++it) { ++count; }
            Reset(count, identity);
            SizeType index = 0;
            for (InputIterator it = first; it != last; ++it, ++index)
            {
                nodes[leafCount + index] = *it;
            }
            // 叶子已就位，自底向上合并
            for (SizeType node = leafCount; node-- > 1u;)
            {
                nodes[node] = Combine{}(nodes[node << 1], nodes[(node << 1) | 1u]);
            }
        }

        /// <summary>单点赋值。</summary>
        /// <param name="index">下标（0 起，越界忽略）。</param>
        /// <param name="value">新值。</param>
        void Set(SizeType index, const T& value)
        {
            if (index >= elementCount) { return; }
            SizeType node = leafCount + index;
            nodes[node] = value;
            for (node >>= 1; node >= 1u; node >>= 1)
            {
                nodes[node] = Combine{}(nodes[node << 1], nodes[(node << 1) | 1u]);
            }
        }

        /// <summary>读单点值。</summary>
        /// <param name="index">下标（越界返回 identity）。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] T Get(SizeType index) const
        {
            return index < elementCount ? nodes[leafCount + index] : identityValue;
        }

        /// <summary>区间聚合（半开区间 [left, right)）。</summary>
        /// <param name="left">起始下标。</param>
        /// <param name="right">结束下标（不含）。</param>
        /// <returns>聚合结果；空区间返回 identity。</returns>
        [[nodiscard]] T Query(SizeType left, SizeType right) const
        {
            if (left >= right || left >= elementCount) { return identityValue; }
            if (right > elementCount) { right = elementCount; }
            T leftResult = identityValue;
            T rightResult = identityValue;
            SizeType l = leafCount + left;
            SizeType r = leafCount + right;
            while (l < r)
            {
                if ((l & 1u) != 0u)
                {
                    leftResult = Combine{}(leftResult, nodes[l]);
                    ++l;
                }
                if ((r & 1u) != 0u)
                {
                    --r;
                    rightResult = Combine{}(nodes[r], rightResult);
                }
                l >>= 1;
                r >>= 1;
            }
            // 顺序合并：leftResult 在左、rightResult 在右，支持非交换操作
            return Combine{}(leftResult, rightResult);
        }

        /// <summary>整棵树聚合结果。</summary>
        /// <returns>聚合值。</returns>
        [[nodiscard]] T QueryAll() const
        {
            return elementCount == 0 ? identityValue : nodes[1];
        }

        /// <summary>元素个数。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>是否为空。</summary>
        /// <returns>没有元素时 true。</returns>
        [[nodiscard]] bool Empty() const noexcept { return elementCount == 0; }

        /// <summary>合并单位元。</summary>
        /// <returns>单位元副本。</returns>
        [[nodiscard]] const T& Identity() const noexcept { return identityValue; }

    private:
        /// <summary>叶子数（2 的幂）。</summary>
        SizeType leafCount = 0;
        /// <summary>元素个数。</summary>
        SizeType elementCount = 0;
        /// <summary>合并单位元。</summary>
        T identityValue{};
        /// <summary>完全二叉树节点（1 起有效，0 号不用）。</summary>
        List<T> nodes;
    };

    // ========================================================================
    //  //  ASL/Collections/SparseTable2D.h
    //  //  二维稀疏表：静态矩阵子矩形最值查询，O(1) 单次
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/SparseTable.h 只覆盖一维 RMQ。图像窗口最值、二维前缀最值、
    //  //  矩阵区域统计都需要二维版本。这里把一维 ST 的"四块拼合"推广到二维：
    //  //  子矩形被四个 2^k × 2^j 的幂次矩形覆盖，查询取四者最值。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 建表 st[k][j][r][c] = 以 (r,c) 为左上、高 2^k、宽 2^j 的矩形最值；
    //  //  * 查询闭区间时取 k = floor(log2(高))、j = floor(log2(宽))，用四个角覆盖；
    //  //  * 最值用调用方提供的二元比较器（默认 std::less，即最小值）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空矩阵 / 区间非法返回 false；构造时行列号按 0 基。
    // ========================================================================


    /// <summary>二维稀疏表：静态矩阵子矩形最值。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">极值比较器，默认 std::less（取最小）。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class SparseTable2D final
    {
    private:
        /// <summary>行数。</summary>
        SizeType rows_ = 0;
        /// <summary>列数。</summary>
        SizeType cols_ = 0;
        /// <summary>行方向幂次层数。</summary>
        SizeType rowLevels_ = 0;
        /// <summary>列方向幂次层数。</summary>
        SizeType colLevels_ = 0;
        /// <summary>比较器。</summary>
        TCompare compare_{};
        /// <summary>表：st_[k][j] 是 (rows_-2^k+1) × (cols_-2^j+1) 的最值矩阵。</summary>
        std::vector<std::vector<std::vector<std::vector<T>>>> table_;

        /// <summary>返回两者中的"更优"（按比较器）。</summary>
        /// <param name="a">值 a。</param>
        /// <param name="b">值 b。</param>
        /// <returns>更优值。</returns>
        [[nodiscard]] const T& Pick(const T& a, const T& b) const
        {
            return compare_(b, a) ? b : a;
        }

    public:
        /// <summary>从二维数组建表。</summary>
        /// <param name="matrix">按行优先的矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        void Build(const std::vector<std::vector<T>>& matrix, SizeType rows, SizeType cols)
        {
            rows_ = rows;
            cols_ = cols;
            rowLevels_ = 0;
            colLevels_ = 0;
            for (SizeType probe = rows; probe != 0; probe >>= 1) { ++rowLevels_; }
            for (SizeType probe = cols; probe != 0; probe >>= 1) { ++colLevels_; }
            table_.assign(rowLevels_, {});
            if (rows_ == 0 || cols_ == 0)
            {
                return;
            }
            for (SizeType k = 0; k < rowLevels_; ++k)
            {
                table_[k].assign(colLevels_, {});
            }
            // k=0, j=0：原始矩阵
            table_[0][0] = matrix;
            // 按 k 升序、j 升序填充：每个块由 st[k-1][j-1] 的四个象限拼合而成，
            // 依赖的 (k-1,j-1) 必已算好。k=0 或 j=0 时退化为一维倍增。
            for (SizeType k = 0; k < rowLevels_; ++k)
            {
                const SizeType height = static_cast<SizeType>(1) << k;
                if (height > rows_)
                {
                    continue;
                }
                for (SizeType j = 0; j < colLevels_; ++j)
                {
                    const SizeType width = static_cast<SizeType>(1) << j;
                    if (width > cols_)
                    {
                        continue;
                    }
                    if (k == 0 && j == 0)
                    {
                        continue;   // 已填充
                    }
                    const SizeType outRows = rows_ - height + 1;
                    const SizeType outCols = cols_ - width + 1;
                    table_[k][j].assign(outRows, std::vector<T>(outCols));
                    const SizeType halfHeight = (k == 0) ? 0 : (static_cast<SizeType>(1) << (k - 1));
                    const SizeType halfWidth = (j == 0) ? 0 : (static_cast<SizeType>(1) << (j - 1));
                    // 来源块索引：k>0 用 k-1，否则仍是 0（高度已是 1，无垂直分裂）
                    const SizeType srcK = (k == 0) ? 0 : (k - 1);
                    const SizeType srcJ = (j == 0) ? 0 : (j - 1);
                    for (SizeType r = 0; r < outRows; ++r)
                    {
                        for (SizeType c = 0; c < outCols; ++c)
                        {
                            T best = table_[srcK][srcJ][r][c];
                            if (halfWidth != 0)
                            {
                                best = Pick(best, table_[srcK][srcJ][r][c + halfWidth]);
                            }
                            if (halfHeight != 0)
                            {
                                best = Pick(best, table_[srcK][srcJ][r + halfHeight][c]);
                                if (halfWidth != 0)
                                {
                                    best = Pick(best, table_[srcK][srcJ][r + halfHeight][c + halfWidth]);
                                }
                            }
                            table_[k][j][r][c] = best;
                        }
                    }
                }
            }
        }

        /// <summary>查询闭子矩形 [r1,r2]×[c1,c2] 的最值。</summary>
        /// <param name="r1">上边界。</param>
        /// <param name="c1">左边界。</param>
        /// <param name="r2">下边界。</param>
        /// <param name="c2">右边界。</param>
        /// <param name="output">最值。</param>
        /// <returns>参数合法返回 true。</returns>
        bool Query(SizeType r1, SizeType c1, SizeType r2, SizeType c2, T& output) const
        {
            if (rows_ == 0 || cols_ == 0 || r1 > r2 || c1 > c2 || r2 >= rows_ || c2 >= cols_)
            {
                return false;
            }
            const SizeType height = r2 - r1 + 1;
            const SizeType width = c2 - c1 + 1;
            SizeType k = 0;
            while ((static_cast<SizeType>(2) << k) <= height)
            {
                ++k;
            }
            SizeType j = 0;
            while ((static_cast<SizeType>(2) << j) <= width)
            {
                ++j;
            }
            const SizeType blockHeight = static_cast<SizeType>(1) << k;
            const SizeType blockWidth = static_cast<SizeType>(1) << j;
            const SizeType bottomRow = r2 - blockHeight + 1;
            const SizeType rightCol = c2 - blockWidth + 1;
            T best = table_[k][j][r1][c1];
            best = Pick(best, table_[k][j][r1][rightCol]);
            best = Pick(best, table_[k][j][bottomRow][c1]);
            best = Pick(best, table_[k][j][bottomRow][rightCol]);
            output = best;
            return true;
        }

        /// <summary>行数。</summary>
        /// <returns>矩阵行数。</returns>
        [[nodiscard]] SizeType Rows() const noexcept
        {
            return rows_;
        }

        /// <summary>列数。</summary>
        /// <returns>矩阵列数。</returns>
        [[nodiscard]] SizeType Cols() const noexcept
        {
            return cols_;
        }
    };

    // ========================================================================
    //  //  ASL/Collections/RandomAccessList.h
    //  //  函数式随机访问列表：cons O(log n)，lookup O(log n)，版本间路径共享
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  PersistentStack 只支持栈顶访问；PersistentTrie 支持任意键但按 32 位键索引。
    //  //  随机访问列表按"下标"访问且可持久化，用二进制完整树表实现：大小相同的树
    //  //  像二进制进位一样合并。用于函数式序列、回溯搜索的状态快照。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每个版本是若干完整树，第 k 棵树大小 2^k（存在则占一位）；
    //  //  * Cons(v)：新建大小 1 的树，反复合并同大小树（拼接数组）直到不冲突；
    //  //  * Lookup(i)：按位找包含 i 的树，在该树扁平数组中按下标取；
    //  //  * 版本只复制"树指针数组"（O(log n)），树本体在版本间共享。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  版本 0 为空；越界版本/下标返回 false/0。
    // ========================================================================


    /// <summary>持久化随机访问列表。</summary>
    class RandomAccessList final
    {
    private:
        /// <summary>一棵完整树：大小恒为 2^treeIndex，元素按逻辑顺序扁平存放。</summary>
        struct Tree
        {
            /// <summary>树级别（大小 = 2^level）。</summary>
            SizeType Level = 0;
            /// <summary>元素数组（从下标 0 开始）。</summary>
            std::vector<Int64> Values;
        };

        /// <summary>树池（下标为树 id，0 保留为哨兵）。</summary>
        std::vector<Tree> trees_;
        /// <summary>各版本的树 id 列表（从大到小级别排列）。</summary>
        std::vector<std::vector<SizeType>> versions_;

    public:
        /// <summary>构造：含空版本 0。</summary>
        RandomAccessList()
        {
            trees_.push_back(Tree());   // 哨兵
            versions_.push_back({});
        }

        /// <summary>头插一个值，产生新版本。</summary>
        /// <param name="fromVersion">源版本。</param>
        /// <param name="value">值。</param>
        /// <returns>新版本下标；源版本非法返回 npos。</returns>
        SizeType Cons(SizeType fromVersion, Int64 value)
        {
            if (fromVersion >= versions_.size())
            {
                return static_cast<SizeType>(-1);
            }
            Tree tree;
            tree.Level = 0;
            tree.Values.push_back(value);
            SizeType treeId = static_cast<SizeType>(trees_.size());
            trees_.push_back(std::move(tree));

            std::vector<SizeType> roots = versions_[fromVersion];
            while (true)
            {
                const SizeType level = trees_[treeId].Level;
                bool merged = false;
                for (SizeType i = 0; i < roots.size(); ++i)
                {
                    if (trees_[roots[i]].Level == level)
                    {
                        // 二进制进位：同大小树合并（新树在前，保持顺序）
                        Tree combined;
                        combined.Level = level + 1;
                        combined.Values = trees_[treeId].Values;
                        const auto& older = trees_[roots[i]].Values;
                        combined.Values.insert(combined.Values.end(), older.begin(), older.end());
                        const SizeType combinedId = static_cast<SizeType>(trees_.size());
                        trees_.push_back(std::move(combined));
                        treeId = combinedId;
                        roots.erase(roots.begin() + static_cast<Int64>(i));
                        merged = true;
                        break;
                    }
                }
                if (!merged)
                {
                    roots.push_back(treeId);
                    break;
                }
            }
            versions_.push_back(roots);
            return versions_.size() - 1;
        }

        /// <summary>按索引读取。</summary>
        /// <param name="version">版本下标。</param>
        /// <param name="index">元素下标（0 起）。</param>
        /// <param name="output">输出值。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] bool Lookup(SizeType version, SizeType index, Int64& output) const
        {
            if (version >= versions_.size())
            {
                return false;
            }
            const auto& roots = versions_[version];
            SizeType remaining = index;
            // 版本内树从大到小，先大后小定位
            for (auto it = roots.rbegin(); it != roots.rend(); ++it)
            {
                const Tree& tree = trees_[*it];
                const SizeType size = tree.Values.size();
                if (remaining < size)
                {
                    output = tree.Values[remaining];
                    return true;
                }
                remaining -= size;
            }
            return false;
        }

        /// <summary>版本长度。</summary>
        /// <param name="version">版本下标。</param>
        /// <returns>元素数；非法版本返回 0。</returns>
        [[nodiscard]] SizeType Length(SizeType version) const
        {
            if (version >= versions_.size())
            {
                return 0;
            }
            SizeType total = 0;
            for (const SizeType id : versions_[version])
            {
                total += trees_[id].Values.size();
            }
            return total;
        }

        /// <summary>版本数量。</summary>
        [[nodiscard]] SizeType VersionCount() const noexcept { return versions_.size(); }
    };

}  // namespace ASL::Collections
