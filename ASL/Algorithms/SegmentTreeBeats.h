#pragma once

// ============================================================================
//  ASL/Algorithms/SegmentTreeBeats.h
//  区间取 min / 取 max + 区间和/最值查询（Segment Tree Beats）
//
//  背景
//  --------------------------------------------------------------------------
//  普通线段树无法在 O(log n) 内处理「把区间内所有大于 x 的值改成 x」：
//  逐点修改会退化成 O(n)。Segment Tree Beats 为每个节点额外维护
//  最大值 Max1、严格次大值 Max2、最大值个数，以及对称的最小值三元组。
//  当 Max2 < x < Max1 时可以只改节点标记（区间内只涉及最大值那一类），
//  否则递归；势能分析给出总复杂度 O((n + q) log n)。
//
//  维护量
//  --------------------------------------------------------------------------
//  Sum、Max1/Max2/MaxCount、Min1/Min2/MinCount：
//    * chmin x 只降低 Max1；若旧 Max1 恰好是 Min2，则 Min2 同步变成 x；
//    * chmax x 只抬高 Min1；若旧 Min1 恰好是 Max2，则 Max2 同步变成 x；
//  这是两个操作能共存的关键（否则次值会过期）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 区间为闭区间 [left, right]；越界或 left > right 的操作被忽略；
//  * 空树的查询返回 0（Sum/Max/Min），不做任何修改；
//  * 值为 Int64；Sum 可能溢出，本模块不做饱和处理；
//  * Assign 为单点赋值，内部走 pushdown 后重建叶节点。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Build O(n)；每次 chmin/chmax 均摊 O(log n)；查询 O(log n)；
//  Materialize O(n)。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>区间取 min / 取 max + 区间聚合查询。</summary>
    class SegmentTreeBeats final
    {
    public:
        /// <summary>构造 <c>SegmentTreeBeats</c>：按参数初始化实例。</summary>
        SegmentTreeBeats() = default;

        /// <summary>构造 size 个 0。</summary>
        explicit SegmentTreeBeats(SizeType size)
        {
            Build(std::vector<Int64>(size, 0));
        }

        /// <summary>按 values 重建整棵树。</summary>
        void Build(const std::vector<Int64>& values)
        {
            size_ = values.size();
            tree_.assign(size_ == 0 ? 0 : size_ * 4, Node{});
            if (size_ != 0)
            {
                BuildRange(1, 0, size_ - 1, values);
            }
        }

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>单点赋值；越界忽略。</summary>
        void Assign(SizeType index, Int64 value)
        {
            if (index >= size_)
            {
                return;
            }
            AssignRange(1, 0, size_ - 1, index, value);
        }

        /// <summary>把 [left, right] 内大于 value 的数改成 value。</summary>
        void RangeChmin(SizeType left, SizeType right, Int64 value)
        {
            if (size_ == 0 || left > right || right >= size_)
            {
                return;
            }
            ChminRange(1, 0, size_ - 1, left, right, value);
        }

        /// <summary>把 [left, right] 内小于 value 的数改成 value。</summary>
        void RangeChmax(SizeType left, SizeType right, Int64 value)
        {
            if (size_ == 0 || left > right || right >= size_)
            {
                return;
            }
            ChmaxRange(1, 0, size_ - 1, left, right, value);
        }

        /// <summary>区间和；空树或非法区间返回 0。</summary>
        [[nodiscard]] Int64 RangeSum(SizeType left, SizeType right)
        {
            if (size_ == 0 || left > right || right >= size_)
            {
                return 0;
            }
            return SumRange(1, 0, size_ - 1, left, right);
        }

        /// <summary>区间最大值；空树或非法区间返回 Int64 最小值。</summary>
        [[nodiscard]] Int64 RangeMax(SizeType left, SizeType right)
        {
            if (size_ == 0 || left > right || right >= size_)
            {
                return std::numeric_limits<Int64>::min();
            }
            return MaxRange(1, 0, size_ - 1, left, right);
        }

        /// <summary>区间最小值；空树或非法区间返回 Int64 最大值。</summary>
        [[nodiscard]] Int64 RangeMin(SizeType left, SizeType right)
        {
            if (size_ == 0 || left > right || right >= size_)
            {
                return std::numeric_limits<Int64>::max();
            }
            return MinRange(1, 0, size_ - 1, left, right);
        }

        /// <summary>导出当前数组（O(n)）。</summary>
        [[nodiscard]] std::vector<Int64> Materialize()
        {
            std::vector<Int64> values(size_, 0);
            if (size_ != 0)
            {
                Collect(1, 0, size_ - 1, values);
            }
            return values;
        }

    private:
        static constexpr Int64 NegativeInfinity =
            std::numeric_limits<Int64>::min();
        static constexpr Int64 PositiveInfinity =
            std::numeric_limits<Int64>::max();

        /// <summary>节点维护量。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Sum</c>：保存所属类型的状态。</summary>
            Int64 Sum = 0;
            /// <summary>字段 <c>Max1</c>：保存所属类型的状态。</summary>
            Int64 Max1 = 0;
            /// <summary>字段 <c>Max2</c>：保存所属类型的状态。</summary>
            Int64 Max2 = NegativeInfinity;
            /// <summary>字段 <c>MaxCount</c>：保存所属类型的状态。</summary>
            SizeType MaxCount = 1;
            /// <summary>字段 <c>Min1</c>：保存所属类型的状态。</summary>
            Int64 Min1 = 0;
            /// <summary>字段 <c>Min2</c>：保存所属类型的状态。</summary>
            Int64 Min2 = PositiveInfinity;
            /// <summary>字段 <c>MinCount</c>：保存所属类型的状态。</summary>
            SizeType MinCount = 1;
        };

        /// <summary>建树。</summary>
        void BuildRange(SizeType node, SizeType low, SizeType high,
                        const std::vector<Int64>& values)
        {
            if (low == high)
            {
                SetLeaf(node, values[low]);
                return;
            }
            const SizeType middle = low + (high - low) / 2;
            BuildRange(node * 2, low, middle, values);
            BuildRange(node * 2 + 1, middle + 1, high, values);
            Pull(node);
        }

        /// <summary>叶节点赋单值。</summary>
        void SetLeaf(SizeType node, Int64 value) noexcept
        {
            Node& target = tree_[node];
            target.Sum = value;
            target.Max1 = value;
            target.Max2 = NegativeInfinity;
            target.MaxCount = 1;
            target.Min1 = value;
            target.Min2 = PositiveInfinity;
            target.MinCount = 1;
        }

        /// <summary>由子节点重算当前节点。</summary>
        void Pull(SizeType node) noexcept
        {
            const Node& left = tree_[node * 2];
            const Node& right = tree_[node * 2 + 1];
            Node& target = tree_[node];
            target.Sum = left.Sum + right.Sum;

            if (left.Max1 > right.Max1)
            {
                target.Max1 = left.Max1;
                target.MaxCount = left.MaxCount;
                target.Max2 = std::max(left.Max2, right.Max1);
            }
            else if (left.Max1 < right.Max1)
            {
                target.Max1 = right.Max1;
                target.MaxCount = right.MaxCount;
                target.Max2 = std::max(right.Max2, left.Max1);
            }
            else
            {
                target.Max1 = left.Max1;
                target.MaxCount = left.MaxCount + right.MaxCount;
                target.Max2 = std::max(left.Max2, right.Max2);
            }

            if (left.Min1 < right.Min1)
            {
                target.Min1 = left.Min1;
                target.MinCount = left.MinCount;
                target.Min2 = std::min(left.Min2, right.Min1);
            }
            else if (left.Min1 > right.Min1)
            {
                target.Min1 = right.Min1;
                target.MinCount = right.MinCount;
                target.Min2 = std::min(right.Min2, left.Min1);
            }
            else
            {
                target.Min1 = left.Min1;
                target.MinCount = left.MinCount + right.MinCount;
                target.Min2 = std::min(left.Min2, right.Min2);
            }
        }

        /// <summary>对节点施加「不大于 value」的约束。</summary>
        void ApplyChmin(SizeType node, Int64 value) noexcept
        {
            Node& target = tree_[node];
            if (value >= target.Max1)
            {
                return;
            }
            target.Sum -= (target.Max1 - value) * static_cast<Int64>(target.MaxCount);
            const Int64 oldMax = target.Max1;
            target.Max1 = value;
            if (target.Min1 == oldMax)
            {
                target.Min1 = value;
            }
            else if (target.Min2 == oldMax)
            {
                target.Min2 = value;
            }
        }

        /// <summary>对节点施加「不小于 value」的约束。</summary>
        void ApplyChmax(SizeType node, Int64 value) noexcept
        {
            Node& target = tree_[node];
            if (value <= target.Min1)
            {
                return;
            }
            target.Sum += (value - target.Min1) * static_cast<Int64>(target.MinCount);
            const Int64 oldMin = target.Min1;
            target.Min1 = value;
            if (target.Max1 == oldMin)
            {
                target.Max1 = value;
            }
            else if (target.Max2 == oldMin)
            {
                target.Max2 = value;
            }
        }

        /// <summary>把父节点的最值约束下推。</summary>
        void Push(SizeType node) noexcept
        {
            ApplyChmin(node * 2, tree_[node].Max1);
            ApplyChmin(node * 2 + 1, tree_[node].Max1);
            ApplyChmax(node * 2, tree_[node].Min1);
            ApplyChmax(node * 2 + 1, tree_[node].Min1);
        }

        /// <summary>区间取 min。</summary>
        void ChminRange(SizeType node, SizeType low, SizeType high,
                        SizeType left, SizeType right, Int64 value)
        {
            if (right < low || high < left || value >= tree_[node].Max1)
            {
                return;
            }
            if (left <= low && high <= right && tree_[node].Max2 < value)
            {
                ApplyChmin(node, value);
                return;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            ChminRange(node * 2, low, middle, left, right, value);
            ChminRange(node * 2 + 1, middle + 1, high, left, right, value);
            Pull(node);
        }

        /// <summary>区间取 max。</summary>
        void ChmaxRange(SizeType node, SizeType low, SizeType high,
                        SizeType left, SizeType right, Int64 value)
        {
            if (right < low || high < left || value <= tree_[node].Min1)
            {
                return;
            }
            if (left <= low && high <= right && tree_[node].Min2 > value)
            {
                ApplyChmax(node, value);
                return;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            ChmaxRange(node * 2, low, middle, left, right, value);
            ChmaxRange(node * 2 + 1, middle + 1, high, left, right, value);
            Pull(node);
        }

        /// <summary>单点赋值。</summary>
        void AssignRange(SizeType node, SizeType low, SizeType high,
                         SizeType index, Int64 value)
        {
            if (low == high)
            {
                SetLeaf(node, value);
                return;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            if (index <= middle)
            {
                AssignRange(node * 2, low, middle, index, value);
            }
            else
            {
                AssignRange(node * 2 + 1, middle + 1, high, index, value);
            }
            Pull(node);
        }

        /// <summary>区间和查询。</summary>
        [[nodiscard]] Int64 SumRange(SizeType node, SizeType low, SizeType high,
                                     SizeType left, SizeType right)
        {
            if (right < low || high < left)
            {
                return 0;
            }
            if (left <= low && high <= right)
            {
                return tree_[node].Sum;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            return SumRange(node * 2, low, middle, left, right)
                   + SumRange(node * 2 + 1, middle + 1, high, left, right);
        }

        /// <summary>区间最大值查询。</summary>
        [[nodiscard]] Int64 MaxRange(SizeType node, SizeType low, SizeType high,
                                     SizeType left, SizeType right)
        {
            if (right < low || high < left)
            {
                return NegativeInfinity;
            }
            if (left <= low && high <= right)
            {
                return tree_[node].Max1;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            return std::max(MaxRange(node * 2, low, middle, left, right),
                            MaxRange(node * 2 + 1, middle + 1, high, left, right));
        }

        /// <summary>区间最小值查询。</summary>
        [[nodiscard]] Int64 MinRange(SizeType node, SizeType low, SizeType high,
                                     SizeType left, SizeType right)
        {
            if (right < low || high < left)
            {
                return PositiveInfinity;
            }
            if (left <= low && high <= right)
            {
                return tree_[node].Min1;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            return std::min(MinRange(node * 2, low, middle, left, right),
                            MinRange(node * 2 + 1, middle + 1, high, left, right));
        }

        /// <summary>导出叶子值。</summary>
        void Collect(SizeType node, SizeType low, SizeType high,
                     std::vector<Int64>& values)
        {
            if (low == high)
            {
                values[low] = tree_[node].Max1;
                return;
            }
            Push(node);
            const SizeType middle = low + (high - low) / 2;
            Collect(node * 2, low, middle, values);
            Collect(node * 2 + 1, middle + 1, high, values);
        }

        std::vector<Node> tree_;
        SizeType size_ = 0;
    };
}  // namespace ASL::Algorithms
