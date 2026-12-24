// ASL/Collections/RingQueueOps.h
// 定容环形队列无分支索引工具
#ifndef ASL_COLLECTIONS_RINGQUEUEOPS_H
#define ASL_COLLECTIONS_RINGQUEUEOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>定容环形队列无分支索引工具。</summary>
    class RingQueueOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RingQueueOps() = delete;
        /// <summary>入队。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">元素数。</param>
        /// <param name="value">值。</param>
        /// <returns>成功返回 true。</returns>
        static bool Push(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32 value) noexcept
        {
            if (capacity == 0 || count >= capacity) { return false; }
            buffer[(head + count) % capacity] = value;
            ++count;
            return true;
        }
        /// <summary>出队。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">元素数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>非空返回 true。</returns>
        static bool Pop(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32& value) noexcept
        {
            if (count == 0) { return false; }
            value = buffer[head];
            head = (head + 1 == capacity) ? 0 : head + 1;
            --count;
            return true;
        }
        /// <summary>按下标读取队列元素。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头。</param>
        /// <param name="count">元素数。</param>
        /// <param name="index">队列内偏移。</param>
        /// <param name="value">输出值。</param>
        /// <returns>下标有效返回 true。</returns>
        [[nodiscard]] static bool TryGet(const UInt32* buffer, SizeType capacity, SizeType head, SizeType count, SizeType index, UInt32& value) noexcept
        {
            if (index >= count || capacity == 0) { return false; }
            value = buffer[(head + index) % capacity];
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_RINGQUEUEOPS_H
