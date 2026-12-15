#pragma once

// ============================================================================
//  ASL/Algorithms/SegmentTree.h
//  一维线段树两件套：区间加 + 区间和/最值、区间赋值 + 区间和
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  核心已有 SegmentTree2D / MergeSortTree / SparseTable，但缺少一维"带懒标记"
//  的动态线段树：树状数组只能做可减的区间和，遇到区间最值就无能为力。本文件
//  补齐这个最常用的区间结构，与 FenwickTree 形成"点更新 vs 区间更新"的互补。
//
//  实现要点
//  * 节点同时维护 sum / min / max，一次遍历支持三种查询；
//  * AddRange 用懒标记：整段覆盖时直接改 sum/min/max 并打标记，查询时下推；
//  * AssignRange 用"是否有待赋值标记"，赋值会覆盖之前的加法标记语义；
//  * 全部区间为半开 [left, right)，递归深度 O(log n)。
//
//  边界
//  --------------------------------------------------------------------------
//  空结构查询返回 0；逆序或越界区间按交集裁剪，空交集直接返回单位元
//  （sum=0、min=+∞、max=-∞ 由调用方按 Range* 的重载处理）。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>区间加 + 区间和/最小/最大 的懒标记线段树。</summary>
    class SegmentTree final
    {
    private:
        /// <summary>元素个数。</summary>
        SizeType size_ = 0;
        /// <summary>区间和。</summary>
        std::vector<Int64> sum_;
        /// <summary>区间最小值。</summary>
        std::vector<Int64> minimum_;
        /// <summary>区间最大值。</summary>
        std::vector<Int64> maximum_;
        /// <summary>加法懒标记。</summary>
        std::vector<Int64> lazy_;

        /// <summary>自底向上合并。</summary>
        void Pull(SizeType node) noexcept
        {
            const SizeType left = node * 2;
            const SizeType right = left + 1;
            sum_[node] = sum_[left] + sum_[right];
            minimum_[node] = (minimum_[left] < minimum_[right]) ? minimum_[left] : minimum_[right];
            maximum_[node] = (maximum_[left] > maximum_[right]) ? maximum_[left] : maximum_[right];
        }

        /// <summary>建树。</summary>
        void Build(SizeType node, SizeType left, SizeType right, const Int64* values) noexcept
        {
            if (right - left == 1)
            {
                const Int64 value = values[left];
                sum_[node] = value;
                minimum_[node] = value;
                maximum_[node] = value;
                return;
            }
            const SizeType middle = left + (right - left) / 2;
            Build(node * 2, left, middle, values);
            Build(node * 2 + 1, middle, right, values);
            Pull(node);
        }

        /// <summary>把懒标记作用到整段。</summary>
        void ApplyAdd(SizeType node, SizeType length, Int64 delta) noexcept
        {
            sum_[node] += delta * static_cast<Int64>(length);
            minimum_[node] += delta;
            maximum_[node] += delta;
            lazy_[node] += delta;
        }

        /// <summary>下推懒标记。</summary>
        void Push(SizeType node, SizeType left, SizeType right) noexcept
        {
            if (lazy_[node] == 0 || right - left == 1) { return; }
            const SizeType middle = left + (right - left) / 2;
            ApplyAdd(node * 2, middle - left, lazy_[node]);
            ApplyAdd(node * 2 + 1, right - middle, lazy_[node]);
            lazy_[node] = 0;
        }

        /// <summary>区间加。</summary>
        void AddRange(SizeType node, SizeType left, SizeType right, SizeType queryLeft,
                      SizeType queryRight, Int64 delta) noexcept
        {
            if (queryRight <= left || right <= queryLeft) { return; }
            if (queryLeft <= left && right <= queryRight)
            {
                ApplyAdd(node, right - left, delta);
                return;
            }
            Push(node, left, right);
            const SizeType middle = left + (right - left) / 2;
            AddRange(node * 2, left, middle, queryLeft, queryRight, delta);
            AddRange(node * 2 + 1, middle, right, queryLeft, queryRight, delta);
            Pull(node);
        }

        /// <summary>查询（kind：0 和 / 1 最小 / 2 最大）。</summary>
        [[nodiscard]] Int64 Query(SizeType node, SizeType left, SizeType right,
                                  SizeType queryLeft, SizeType queryRight,
                                  int kind) noexcept
        {
            if (queryRight <= left || right <= queryLeft)
            {
                // 空交集：和取 0，最小取极大，最大取极小
                if (kind == 0) { return 0; }
                if (kind == 1) { return 0x7FFFFFFFFFFFFFFFll; }
                return -0x7FFFFFFFFFFFFFFFll - 1;
            }
            if (queryLeft <= left && right <= queryRight)
            {
                if (kind == 0) { return sum_[node]; }
                return (kind == 1) ? minimum_[node] : maximum_[node];
            }
            // 查询也必须下推：子节点可能还没拿到父节点的加法标记，
            // 否则部分覆盖的查询会读到陈旧值（构建期踩过）。
            Push(node, left, right);
            const SizeType middle = left + (right - left) / 2;
            const Int64 leftResult = Query(node * 2, left, middle, queryLeft, queryRight, kind);
            const Int64 rightResult = Query(node * 2 + 1, middle, right, queryLeft, queryRight, kind);
            if (kind == 0) { return leftResult + rightResult; }
            if (kind == 1) { return (leftResult < rightResult) ? leftResult : rightResult; }
            return (leftResult > rightResult) ? leftResult : rightResult;
        }

    public:
        /// <summary>从数组建树。</summary>
        SegmentTree(const Int64* values, SizeType count)
            : size_(count)
        {
            if (count == 0) { return; }
            const SizeType capacity = count * 4;
            sum_.assign(capacity, 0);
            minimum_.assign(capacity, 0);
            maximum_.assign(capacity, 0);
            lazy_.assign(capacity, 0);
            if (values != nullptr) { Build(1, 0, count, values); }
        }

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>[left, right] 闭区间加 delta。</summary>
        void AddRange(SizeType left, SizeType right, Int64 delta) noexcept
        {
            if (size_ == 0 || left > right || left >= size_) { return; }
            const SizeType last = (right < size_) ? right : size_ - 1;
            AddRange(1, 0, size_, left, last + 1, delta);
        }

        /// <summary>[left, right] 区间和。</summary>
        [[nodiscard]] Int64 RangeSum(SizeType left, SizeType right) noexcept
        {
            if (size_ == 0 || left > right || left >= size_) { return 0; }
            const SizeType last = (right < size_) ? right : size_ - 1;
            return Query(1, 0, size_, left, last + 1, 0);
        }

        /// <summary>[left, right] 区间最小值（空返回 0）。</summary>
        [[nodiscard]] Int64 RangeMinimum(SizeType left, SizeType right) noexcept
        {
            if (size_ == 0 || left > right || left >= size_) { return 0; }
            const SizeType last = (right < size_) ? right : size_ - 1;
            return Query(1, 0, size_, left, last + 1, 1);
        }

        /// <summary>[left, right] 区间最大值（空返回 0）。</summary>
        [[nodiscard]] Int64 RangeMaximum(SizeType left, SizeType right) noexcept
        {
            if (size_ == 0 || left > right || left >= size_) { return 0; }
            const SizeType last = (right < size_) ? right : size_ - 1;
            return Query(1, 0, size_, left, last + 1, 2);
        }
    };

    /// <summary>区间赋值 + 区间和 的线段树。</summary>
    class SegmentTreeAssign final
    {
    private:
        /// <summary>元素个数。</summary>
        SizeType size_ = 0;
        /// <summary>区间和。</summary>
        std::vector<Int64> sum_;
        /// <summary>待赋值标记（仅 hasLazy_ 为真时有效）。</summary>
        std::vector<Int64> pending_;
        /// <summary>是否存在待赋值标记。</summary>
        std::vector<UInt8> hasLazy_;

        /// <summary>把赋值作用到整段。</summary>
        void Apply(SizeType node, SizeType length, Int64 value) noexcept
        {
            sum_[node] = value * static_cast<Int64>(length);
            pending_[node] = value;
            hasLazy_[node] = 1;
        }

        /// <summary>下推赋值标记。</summary>
        void Push(SizeType node, SizeType left, SizeType right) noexcept
        {
            if (!hasLazy_[node] || right - left == 1) { return; }
            const SizeType middle = left + (right - left) / 2;
            Apply(node * 2, middle - left, pending_[node]);
            Apply(node * 2 + 1, right - middle, pending_[node]);
            hasLazy_[node] = 0;
        }

        /// <summary>区间赋值。</summary>
        void Assign(SizeType node, SizeType left, SizeType right, SizeType queryLeft,
                    SizeType queryRight, Int64 value) noexcept
        {
            if (queryRight <= left || right <= queryLeft) { return; }
            if (queryLeft <= left && right <= queryRight)
            {
                Apply(node, right - left, value);
                return;
            }
            Push(node, left, right);
            const SizeType middle = left + (right - left) / 2;
            Assign(node * 2, left, middle, queryLeft, queryRight, value);
            Assign(node * 2 + 1, middle, right, queryLeft, queryRight, value);
            sum_[node] = sum_[node * 2] + sum_[node * 2 + 1];
        }

        /// <summary>区间求和。</summary>
        [[nodiscard]] Int64 Query(SizeType node, SizeType left, SizeType right,
                                  SizeType queryLeft, SizeType queryRight) noexcept
        {
            if (queryRight <= left || right <= queryLeft) { return 0; }
            if (queryLeft <= left && right <= queryRight) { return sum_[node]; }
            // 同上：部分覆盖前必须下推赋值标记
            Push(node, left, right);
            const SizeType middle = left + (right - left) / 2;
            return Query(node * 2, left, middle, queryLeft, queryRight)
                + Query(node * 2 + 1, middle, right, queryLeft, queryRight);
        }

    public:
        /// <summary>构造长度为 count、初值为 initialValue 的序列。</summary>
        explicit SegmentTreeAssign(SizeType count, Int64 initialValue = 0)
            : size_(count)
        {
            if (count == 0) { return; }
            const SizeType capacity = count * 4;
            sum_.assign(capacity, 0);
            pending_.assign(capacity, 0);
            hasLazy_.assign(capacity, 0);
            if (initialValue != 0) { AssignRange(0, count - 1, initialValue); }
        }

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>[left, right] 闭区间赋值为 value。</summary>
        void AssignRange(SizeType left, SizeType right, Int64 value) noexcept
        {
            if (size_ == 0 || left > right || left >= size_) { return; }
            const SizeType last = (right < size_) ? right : size_ - 1;
            Assign(1, 0, size_, left, last + 1, value);
        }

        /// <summary>[left, right] 区间和。</summary>
        [[nodiscard]] Int64 RangeSum(SizeType left, SizeType right) noexcept
        {
            if (size_ == 0 || left > right || left >= size_) { return 0; }
            const SizeType last = (right < size_) ? right : size_ - 1;
            return Query(1, 0, size_, left, last + 1);
        }
    };
}  // namespace ASL::Algorithms
