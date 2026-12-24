// ASL/Collections/DenseQueueKernels.h
// 定容环形队列批量操作内核
#ifndef ASL_COLLECTIONS_DENSEQUEUEKERNELS_H
#define ASL_COLLECTIONS_DENSEQUEUEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>定容环形队列批量操作内核内核。</summary>
    class DenseQueueKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DenseQueueKernels() = delete;
        /// <summary>向环形队列尾端入队。</summary>
        /// <param name="buffer">存储数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">入队值。</param>
        /// <returns>未满返回 true。</returns>
        static bool Push(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32 value) noexcept
        {
            if (capacity == 0 || count >= capacity) { return false; }
            buffer[(head + count) % capacity] = value;
            ++count;
            return true;
        }
        /// <summary>从队头出队。</summary>
        /// <param name="buffer">存储数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>非空返回 true。</returns>
        static bool Pop(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32& value) noexcept
        {
            if (count == 0) { return false; }
            value = buffer[head];
            head = (head + 1) % capacity;
            --count;
            return true;
        }
        /// <summary>查看队头元素。</summary>
        /// <param name="buffer">存储数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool Peek(const UInt32* buffer, SizeType capacity, SizeType head, SizeType count, UInt32& value) noexcept
        {
            if (count == 0) { return false; }
            value = buffer[head % capacity];
            return true;
        }
        /// <summary>按 FIFO 顺序批量出队。</summary>
        /// <param name="buffer">存储数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="limit">最大取出数。</param>
        /// <returns>实际取出元素数。</returns>
        static SizeType Drain(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32* output, SizeType limit) noexcept
        {
            SizeType taken = 0;
            while (taken < limit && taken < count)
            {
                output[taken] = buffer[(head + taken) % capacity];
                ++taken;
            }
            head = (head + taken) % capacity;
            count -= taken;
            return taken;
        }
    };
}
#endif  // ASL_COLLECTIONS_DENSEQUEUEKERNELS_H
