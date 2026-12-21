// ============================================================================
//  ASL/Collections/DeadlineQueueFast.h
//  定时器截止队列：调用方数组上的小顶二叉堆，按截止时刻出队
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  定时器、超时重试与调度器需要反复取出截止时刻最早的任务 ID。线性
//  扫描所有待触发项在任务较多时代价高；本文件在 (UInt64 deadline, UInt32 id)
//  数组上维护小顶堆，Push/Pop 均为 O(log n)，并提供过期数量统计。
// ============================================================================
#ifndef ASL_COLLECTIONS_DEADLINEQUEUEFAST_H
#define ASL_COLLECTIONS_DEADLINEQUEUEFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>绑定外部数组的截止时刻小顶堆。</summary>
    class DeadlineQueueFast final
    {
    public:
        /// <summary>构造未绑定的空队列。</summary>
        DeadlineQueueFast() noexcept = default;

        /// <summary>绑定截止时刻与 ID 数组并清空。</summary>
        /// <param name="deadlines">UInt64 截止时刻数组。</param>
        /// <param name="ids">UInt32 任务 ID 数组。</param>
        /// <param name="capacity">容量，两数组均须至少该长度。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* deadlines, UInt32* ids,
                                  SizeType capacity) noexcept
        {
            if (deadlines == nullptr || ids == nullptr || capacity == 0)
            {
                return false;
            }
            deadlines_ = deadlines;
            ids_ = ids;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空队列计数。</summary>
        void Clear() noexcept { count_ = 0; }

        /// <summary>当前元素数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>队列容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>是否为空。</summary>
        /// <returns>计数为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count_ == 0; }

        /// <summary>是否已满。</summary>
        /// <returns>未绑定或计数等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return deadlines_ == nullptr || count_ >= capacity_;
        }

        /// <summary>入队一个定时任务。</summary>
        /// <param name="deadline">截止时刻。</param>
        /// <param name="id">任务 ID。</param>
        /// <returns>未满返回 true。</returns>
        [[nodiscard]] bool Push(UInt64 deadline, UInt32 id) noexcept
        {
            if (IsFull()) { return false; }
            SizeType index = count_++;
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (deadlines_[parent] <= deadline) { break; }
                deadlines_[index] = deadlines_[parent];
                ids_[index] = ids_[parent];
                index = parent;
            }
            deadlines_[index] = deadline;
            ids_[index] = id;
            return true;
        }

        /// <summary>读取堆顶（最早截止）任务而不出队。</summary>
        /// <param name="deadline">成功时写入截止时刻。</param>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt64& deadline, UInt32& id) const noexcept
        {
            if (count_ == 0) { return false; }
            deadline = deadlines_[0];
            id = ids_[0];
            return true;
        }

        /// <summary>弹出最早截止任务。</summary>
        /// <param name="deadline">成功时写入截止时刻。</param>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true；空队列输出不变。</returns>
        [[nodiscard]] bool Pop(UInt64& deadline, UInt32& id) noexcept
        {
            if (count_ == 0) { return false; }
            deadline = deadlines_[0];
            id = ids_[0];
            --count_;
            if (count_ > 0)
            {
                const UInt64 lastDeadline = deadlines_[count_];
                const UInt32 lastId = ids_[count_];
                SizeType index = 0;
                while (true)
                {
                    SizeType child = index * 2 + 1;
                    if (child >= count_) { break; }
                    const SizeType right = child + 1;
                    if (right < count_ && deadlines_[right] < deadlines_[child])
                    {
                        child = right;
                    }
                    if (lastDeadline <= deadlines_[child]) { break; }
                    deadlines_[index] = deadlines_[child];
                    ids_[index] = ids_[child];
                    index = child;
                }
                deadlines_[index] = lastDeadline;
                ids_[index] = lastId;
            }
            return true;
        }

        /// <summary>统计截止时刻不晚于 now 的任务数。</summary>
        /// <param name="now">当前时刻。</param>
        /// <returns>已到期数量。</returns>
        [[nodiscard]] SizeType CountExpired(UInt64 now) const noexcept
        {
            SizeType expired = 0;
            for (SizeType i = 0; i < count_; ++i)
            {
                if (deadlines_[i] <= now) { ++expired; }
            }
            return expired;
        }

    private:
        UInt64* deadlines_ = nullptr;
        UInt32* ids_ = nullptr;
        SizeType capacity_ = 0;
        SizeType count_ = 0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_DEADLINEQUEUEFAST_H
