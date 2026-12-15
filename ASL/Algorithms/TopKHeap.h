#pragma once

// ============================================================================
//  ASL/Algorithms/TopKHeap.h
//  TopKHeap —— 流式 Top-K 保留器（对手堆 / 容量为 k 的定长堆）
//
//  设计
//  --------------------------------------------------------------------------
//  内部用 std::vector<T> 维护一个「对手堆」：堆顶是当前结果里**最差**的
//  那个元素。默认 TCompare = std::less<T> 时「更优」= 更大，于是堆顶是最小
//  值（最小堆）。这样每来一个新元素只需与堆顶比一次：
//    * 未满      → 直接入堆并上浮；
//    * 已满更优  → 覆盖堆顶并下沉；
//    * 已满不优  → 直接丢弃，O(1)。
//  Push 均摊 O(log k)，Items 为 O(k log k)，空间恒为 O(k)。
//
//  与既有模块的分工
//  --------------------------------------------------------------------------
//    Mathematics::TopKTracker  固定按分数（Float64）排序，容量必须 >= 1；
//    TopKHeap                  按元素自身的 TCompare 排序，容量允许为 0
//                              （只计数不保留），并提供第 k 名查询。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 「最优先」由 TCompare 定义：compare(a, b) 为 true 表示 a 比 b 更靠前；
//    默认 std::less 即从大到小，传 std::greater 即从小到大；
//  * 相等元素不视为「优于堆顶」，已满时不会挤掉堆顶（保证结果稳定）；
//  * capacity == 0 时 Push 恒返回 false，Items 恒为空，但 Seen 继续累加；
//  * Clear 同时清空结果与 Seen 计数；
//  * T 需可拷贝；除 vector 扩容 / List 分配外不抛异常。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>流式 Top-K 保留器：堆顶为当前最差元素，新元素只需与堆顶比较。</summary>
    /// <typeparam name="T">元素类型，需可拷贝。</typeparam>
    /// <typeparam name="TCompare">优先关系；compare(a, b) 为 true 表示 a 比 b 更优先。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class TopKHeap final
    {
    private:
        /// <summary>对手堆存储，heap_[0] 始终是当前保留元素中最差的一个。</summary>
        std::vector<T> heap_;
        /// <summary>优先关系实例（可能有状态，故保存副本）。</summary>
        TCompare compare_;
        /// <summary>最多保留的元素个数；0 表示只计数不保留。</summary>
        SizeType capacity_;
        /// <summary>累计喂入的元素个数。</summary>
        UInt64 seen_ = 0;

        /// <summary>判断下标 left 处的元素是否比 right 处更差（更差者应靠近堆顶）。</summary>
        /// <param name="left">左侧元素下标。</param>
        /// <param name="right">右侧元素下标。</param>
        /// <returns>left 比 right 更差时返回 true。</returns>
        [[nodiscard]] bool IsWorse(SizeType left, SizeType right) const
        {
            return compare_(heap_[left], heap_[right]);
        }

        /// <summary>上浮：把下标 index 处的元素向堆顶移动到合法位置。</summary>
        /// <param name="index">待上浮元素的下标。</param>
        void SiftUp(SizeType index) noexcept
        {
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (!IsWorse(index, parent))
                {
                    break;
                }
                std::swap(heap_[index], heap_[parent]);
                index = parent;
            }
        }

        /// <summary>下沉：把下标 index 处的元素向堆底移动到合法位置。</summary>
        /// <param name="index">待下沉元素的下标。</param>
        void SiftDown(SizeType index) noexcept
        {
            const SizeType count = heap_.size();
            while (true)
            {
                const SizeType left = index * 2 + 1;
                if (left >= count)
                {
                    break;
                }

                SizeType worst = left;
                const SizeType right = left + 1;
                if (right < count && IsWorse(right, left))
                {
                    worst = right;
                }

                if (!IsWorse(worst, index))
                {
                    break;
                }

                std::swap(heap_[index], heap_[worst]);
                index = worst;
            }
        }

        /// <summary>「最优先在前」的比较器：compare(right, left) 即为降/升序反转。</summary>
        /// <param name="left">左侧元素。</param>
        /// <param name="right">右侧元素。</param>
        /// <returns>left 应排在 right 之前时返回 true。</returns>
        [[nodiscard]] bool Precedes(const T& left, const T& right) const
        {
            return compare_(right, left);
        }

    public:
        /// <summary>按容量构造，并预分配 k 个槽位，避免后续 Push 扩容。</summary>
        /// <param name="capacity">保留的最大元素数；0 表示不保留但仍计数。</param>
        explicit TopKHeap(SizeType capacity)
            : capacity_(capacity)
        {
            heap_.reserve(capacity);
        }

        /// <summary>喂入一个元素（拷贝）。</summary>
        /// <param name="value">待喂入的元素。</param>
        /// <returns>该元素是否进入了当前 TopK（未满时一律视为入选）。</returns>
        [[nodiscard]] bool Push(const T& value)
        {
            ++seen_;

            if (capacity_ == 0)
            {
                return false;
            }

            if (heap_.size() < capacity_)
            {
                heap_.push_back(value);
                SiftUp(heap_.size() - 1);
                return true;
            }

            if (!compare_(heap_[0], value))
            {
                return false;
            }

            heap_[0] = value;
            SiftDown(0);
            return true;
        }

        /// <summary>喂入一个元素（移动）。</summary>
        /// <param name="value">待喂入的元素，入选时被移入堆。</param>
        /// <returns>该元素是否进入了当前 TopK（未满时一律视为入选）。</returns>
        [[nodiscard]] bool Push(T&& value)
        {
            ++seen_;

            if (capacity_ == 0)
            {
                return false;
            }

            if (heap_.size() < capacity_)
            {
                heap_.push_back(std::move(value));
                SiftUp(heap_.size() - 1);
                return true;
            }

            if (!compare_(heap_[0], value))
            {
                return false;
            }

            // 先用 value 覆盖堆顶再下沉：value 已是右值，覆盖后其原内容不再需要。
            heap_[0] = std::move(value);
            SiftDown(0);
            return true;
        }

        /// <summary>取出当前结果，按「最优先」在前排列（默认 std::less 时从大到小）。</summary>
        /// <returns>排序后的结果副本；容量为 0 时为空。</returns>
        [[nodiscard]] Collections::List<T> Items() const
        {
            Collections::List<T> result;
            if (capacity_ == 0 || heap_.empty())
            {
                return result;
            }

            result.Reserve(heap_.size());
            for (const T& item : heap_)
            {
                result.Add(item);
            }

            std::sort(result.Begin(), result.End(),
                      [this](const T& left, const T& right) { return Precedes(left, right); });
            return result;
        }

        /// <summary>查询第 k 名（1 基），不改变内部状态。</summary>
        /// <param name="rank">名次，从 1 开始。</param>
        /// <param name="out">命中时写入该名次的元素；未命中不改动。</param>
        /// <returns>rank 在 [1, Count()] 内返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryKth(UInt32 rank, T& out) const
        {
            if (rank == 0 || static_cast<SizeType>(rank) > heap_.size())
            {
                return false;
            }

            std::vector<T> ordered(heap_);
            const SizeType index = static_cast<SizeType>(rank) - 1;
            std::nth_element(ordered.begin(), ordered.begin() + static_cast<std::ptrdiff_t>(index),
                             ordered.end(),
                             [this](const T& left, const T& right) { return Precedes(left, right); });
            out = ordered[index];
            return true;
        }

        /// <summary>容量（保留上限）。</summary>
        /// <returns>构造时传入的 capacity。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity_;
        }

        /// <summary>当前保留的元素个数（不会超过 Capacity）。</summary>
        /// <returns>堆内元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return heap_.size();
        }

        /// <summary>累计喂入的元素个数（含被丢弃的）。</summary>
        /// <returns>自构造或上次 Clear 以来 Push 的调用次数。</returns>
        [[nodiscard]] UInt64 Seen() const noexcept
        {
            return seen_;
        }

        /// <summary>当前是否没有保留任何元素。</summary>
        /// <returns>Count() == 0 时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return heap_.empty();
        }

        /// <summary>清空结果，并把 Seen 计数归零；容量保持不变。</summary>
        void Clear() noexcept
        {
            heap_.clear();
            seen_ = 0;
        }
    };
}
