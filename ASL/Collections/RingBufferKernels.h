// ASL/Collections/RingBufferKernels.h
// 环形字节缓冲操作内核
#ifndef ASL_COLLECTIONS_RINGBUFFERKERNELS_H
#define ASL_COLLECTIONS_RINGBUFFERKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>环形字节缓冲操作内核工具。</summary>
    class RingBufferKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RingBufferKernels() = delete;
        /// <summary>向环形缓冲尾部写入一个字节。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">读位置引用。</param>
        /// <param name="tail">写位置引用。</param>
        /// <param name="count">元素个数引用。</param>
        /// <param name="value">写入值。</param>
        /// <returns>容量足够返回 true。</returns>
        [[nodiscard]] static bool Push(UInt8* buffer, SizeType capacity, SizeType& head,
                                       SizeType& tail, SizeType& count, UInt8 value) noexcept
        {
            if (buffer == nullptr || capacity == 0 || count >= capacity) { return false; }
            buffer[tail] = value;
            tail = (tail + 1 == capacity) ? 0 : tail + 1;
            ++count;
            return true;
        }
        /// <summary>从环形缓冲头部弹出一个字节。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">读位置引用。</param>
        /// <param name="tail">写位置引用。</param>
        /// <param name="count">元素个数引用。</param>
        /// <param name="value">输出值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool Pop(const UInt8* buffer, SizeType capacity, SizeType& head,
                                      SizeType& tail, SizeType& count, UInt8& value) noexcept
        {
            if (buffer == nullptr || capacity == 0 || count == 0) { return false; }
            value = buffer[head];
            head = (head + 1 == capacity) ? 0 : head + 1;
            --count;
            return true;
        }
        /// <summary>读取环形缓冲头部但不弹出。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">读位置。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool Peek(const UInt8* buffer, SizeType capacity, SizeType head,
                                       SizeType count, UInt8& value) noexcept
        {
            if (buffer == nullptr || capacity == 0 || count == 0) { return false; }
            value = buffer[head];
            return true;
        }
        /// <summary>清空环形缓冲状态。</summary>
        /// <param name="head">读位置引用。</param>
        /// <param name="tail">写位置引用。</param>
        /// <param name="count">元素个数引用。</param>
        /// <returns>无返回值。</returns>
        static void Clear(SizeType& head, SizeType& tail, SizeType& count) noexcept
        {
            head = 0;
            tail = 0;
            count = 0;
        }
        /// <summary>按逻辑顺序把缓冲内容复制到连续数组。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">读位置。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="outputCapacity">输出容量。</param>
        /// <returns>复制字节数；容量不足返回 0。</returns>
        static SizeType ToLinear(const UInt8* buffer, SizeType capacity, SizeType head,
                                 SizeType count, UInt8* output, SizeType outputCapacity) noexcept
        {
            if (buffer == nullptr || output == nullptr || count > outputCapacity || capacity == 0) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = buffer[(head + i) % capacity];
            }
            return count;
        }
    };
}
#endif  // ASL_COLLECTIONS_RINGBUFFERKERNELS_H
