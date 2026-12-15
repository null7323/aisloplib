#pragma once

// ============================================================================
//  ASL/Collections/SqrtDecomposition.h
//  平方根分解（分块）：区间加 + 区间和，O(√n) 单次操作
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/SegmentTree.h 的 Set 是点赋值、Query 是区间聚合，但没有"区间
//  整体加一个值"的懒标记。FenwickTree 支持区间加点查，但不直接支持区间和。
//  这里补上分块实现：把数组切成 √n 大小的块，整块加只改块的懒标记与块和，
//  零散端点逐元素处理。实现比线段树短，适合中低规模、需要区间更新的场景。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * values_ 存每个元素的真实值（已包含所在块的懒标记贡献）；
//  * blockSum_ 存每块元素之和，blockLazy_ 存整块待加的懒值；
//  * 整块加：blockSum_[b] += delta * len、blockLazy_[b] += delta，不逐元素改；
//  * 端点零散部分：先 Push(b) 把懒标记下推到该块每个元素，再逐元素修改并
//    重算 blockSum_。
//
//  边界
//  --------------------------------------------------------------------------
//  空数组 Build 后所有操作为 no-op；区间按闭区间 [left,right]，left > right
//  或越界时按有效范围裁剪（与 SegmentTree 一致，不抛异常）。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <vector>

namespace ASL::Collections
{
    /// <summary>平方根分解容器，支持区间加与区间和查询。</summary>
    /// <typeparam name="T">元素与求和类型，需可加、可乘整数。</typeparam>
    template <typename T>
    class SqrtDecomposition final
    {
    private:
        /// <summary>元素真实值（含块懒标记贡献）。</summary>
        std::vector<T> values_;
        /// <summary>每块元素之和。</summary>
        std::vector<T> blockSum_;
        /// <summary>每块待下推的懒加值。</summary>
        std::vector<T> blockLazy_;
        /// <summary>块大小。</summary>
        SizeType blockSize_ = 1;

        /// <summary>元素下标所属块号。</summary>
        /// <param name="index">元素下标。</param>
        /// <returns>块号。</returns>
        [[nodiscard]] SizeType BlockOf(SizeType index) const noexcept
        {
            return index / blockSize_;
        }

        /// <summary>块的左端下标（含）。</summary>
        /// <param name="block">块号。</param>
        /// <returns>左端下标。</returns>
        [[nodiscard]] SizeType BlockBegin(SizeType block) const noexcept
        {
            return block * blockSize_;
        }

        /// <summary>块的右端下标（含）。</summary>
        /// <param name="block">块号。</param>
        /// <returns>右端下标。</returns>
        [[nodiscard]] SizeType BlockEnd(SizeType block) const noexcept
        {
            const SizeType end = BlockBegin(block) + blockSize_;
            return (end < values_.size()) ? end : values_.size();
        }

        /// <summary>把某块的懒标记下推到每个元素。</summary>
        /// <param name="block">块号。</param>
        void Push(SizeType block)
        {
            const T lazy = blockLazy_[block];
            if (lazy == T{})
            {
                return;
            }
            const SizeType begin = BlockBegin(block);
            const SizeType end = BlockEnd(block);
            for (SizeType i = begin; i < end; ++i)
            {
                values_[i] = values_[i] + lazy;
            }
            blockLazy_[block] = T{};
        }

        /// <summary>根据元素真实值重算块和。</summary>
        /// <param name="block">块号。</param>
        void Pull(SizeType block)
        {
            T sum{};
            const SizeType begin = BlockBegin(block);
            const SizeType end = BlockEnd(block);
            for (SizeType i = begin; i < end; ++i)
            {
                sum = sum + values_[i];
            }
            blockSum_[block] = sum;
        }

    public:
        /// <summary>从一段元素建块。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        template <typename Iterator>
        void Build(Iterator first, Iterator last)
        {
            const SizeType count = static_cast<SizeType>(last - first);
            values_.assign(first, last);
            blockSize_ = (count == 0) ? 1 : (static_cast<SizeType>(std::sqrt(static_cast<double>(count))) + 1);
            const SizeType blockCount = (count == 0) ? 0 : ((count - 1) / blockSize_ + 1);
            blockSum_.assign(blockCount, T{});
            blockLazy_.assign(blockCount, T{});
            for (SizeType b = 0; b < blockCount; ++b)
            {
                Pull(b);
            }
        }

        /// <summary>对闭区间 [left,right] 整体加一个值。</summary>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <param name="delta">增量。</param>
        void RangeAdd(SizeType left, SizeType right, const T& delta)
        {
            if (values_.empty() || left > right)
            {
                return;
            }
            if (right >= values_.size())
            {
                right = values_.size() - 1;
            }
            if (left > right)
            {
                return;
            }
            const SizeType firstBlock = BlockOf(left);
            const SizeType lastBlock = BlockOf(right);
            if (firstBlock == lastBlock)
            {
                Push(firstBlock);
                for (SizeType i = left; i <= right; ++i)
                {
                    values_[i] = values_[i] + delta;
                }
                Pull(firstBlock);
                return;
            }
            // 左端零散部分
            Push(firstBlock);
            for (SizeType i = left; i < BlockEnd(firstBlock); ++i)
            {
                values_[i] = values_[i] + delta;
            }
            Pull(firstBlock);
            // 中间整块：只改懒标记与块和
            for (SizeType b = firstBlock + 1; b < lastBlock; ++b)
            {
                blockSum_[b] = blockSum_[b] + delta * static_cast<T>(BlockEnd(b) - BlockBegin(b));
                blockLazy_[b] = blockLazy_[b] + delta;
            }
            // 右端零散部分
            Push(lastBlock);
            for (SizeType i = BlockBegin(lastBlock); i <= right; ++i)
            {
                values_[i] = values_[i] + delta;
            }
            Pull(lastBlock);
        }

        /// <summary>查询闭区间 [left,right] 的元素和。</summary>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <returns>区间和；区间空或越界时按有效部分计算。</returns>
        [[nodiscard]] T RangeSum(SizeType left, SizeType right) const
        {
            T total{};
            if (values_.empty() || left > right)
            {
                return total;
            }
            if (right >= values_.size())
            {
                right = values_.size() - 1;
            }
            if (left > right)
            {
                return total;
            }
            const SizeType firstBlock = BlockOf(left);
            const SizeType lastBlock = BlockOf(right);
            if (firstBlock == lastBlock)
            {
                const T lazy = blockLazy_[firstBlock];
                for (SizeType i = left; i <= right; ++i)
                {
                    total = total + values_[i] + lazy;
                }
                return total;
            }
            const T leftLazy = blockLazy_[firstBlock];
            for (SizeType i = left; i < BlockEnd(firstBlock); ++i)
            {
                total = total + values_[i] + leftLazy;
            }
            for (SizeType b = firstBlock + 1; b < lastBlock; ++b)
            {
                total = total + blockSum_[b];
            }
            const T rightLazy = blockLazy_[lastBlock];
            for (SizeType i = BlockBegin(lastBlock); i <= right; ++i)
            {
                total = total + values_[i] + rightLazy;
            }
            return total;
        }

        /// <summary>读取单个元素值。</summary>
        /// <param name="index">元素下标。</param>
        /// <returns>元素值；越界返回零值。</returns>
        [[nodiscard]] T Get(SizeType index) const
        {
            if (index >= values_.size())
            {
                return T{};
            }
            return values_[index] + blockLazy_[BlockOf(index)];
        }

        /// <summary>元素个数。</summary>
        /// <returns>当前元素数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return values_.size();
        }
    };
}  // namespace ASL::Collections
