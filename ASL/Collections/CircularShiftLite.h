// ASL/Collections/CircularShiftLite.h
// 环形缓冲连续跨度
#ifndef ASL_COLLECTIONS_CIRCULARSHIFTLITE_H
#define ASL_COLLECTIONS_CIRCULARSHIFTLITE_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>环形缓冲的连续可读写跨度计算。</summary>
    /// <remarks>
    /// 环形缓冲的一次读写常常跨过末尾，需要分两段处理；
    /// 这里把"从 index 起连续多少个元素"算成一个返回值，调用方无需分支。
    /// </remarks>
    class CircularShiftLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CircularShiftLite() = delete;
        /// <summary>从 index 起可连续访问的元素个数。</summary>
        /// <param name="index">起始下标。</param>
        /// <param name="wanted">希望访问的元素个数。</param>
        /// <param name="capacity">环形容量。</param>
        /// <returns>不跨越末尾的最大连续元素数。</returns>
        [[nodiscard]] static SizeType Contiguous(SizeType index, SizeType wanted,
                                                 SizeType capacity) noexcept
        {
            if (capacity == 0 || wanted == 0) { return 0; }
            const SizeType position = index % capacity;
            const SizeType tail = capacity - position;
            return tail < wanted ? tail : wanted;
        }
        /// <summary>下标前进（取模）。</summary>
        /// <param name="index">当前下标。</param>
        /// <param name="step">步长。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>前进后的下标。</returns>
        [[nodiscard]] static SizeType Advance(SizeType index, SizeType step,
                                              SizeType capacity) noexcept
        {
            if (capacity == 0) { return 0; }
            const SizeType position = index % capacity;
            const SizeType delta = step % capacity;
            return (position + delta) % capacity;
        }
        /// <summary>已填充元素个数（读写下标分别在环形上）。</summary>
        /// <param name="readIndex">读下标。</param>
        /// <param name="writeIndex">写下标。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>已用元素数；写追上读时视为满。</returns>
        [[nodiscard]] static SizeType Used(SizeType readIndex, SizeType writeIndex,
                                           SizeType capacity) noexcept
        {
            if (capacity == 0) { return 0; }
            const SizeType read = readIndex % capacity;
            const SizeType write = writeIndex % capacity;
            return write >= read ? (write - read) : (capacity - read + write);
        }
        /// <summary>剩余可写元素个数。</summary>
        /// <param name="readIndex">读下标。</param>
        /// <param name="writeIndex">写下标。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>空闲元素数（保留一个空位以区分满/空）。</returns>
        [[nodiscard]] static SizeType Free(SizeType readIndex, SizeType writeIndex,
                                           SizeType capacity) noexcept
        {
            if (capacity == 0) { return 0; }
            const SizeType used = Used(readIndex, writeIndex, capacity);
            return used >= capacity ? 0 : capacity - used - 1;
        }
        /// <summary>把逻辑区间拆成两段连续跨度。</summary>
        /// <param name="index">起始下标。</param>
        /// <param name="wanted">希望访问元素数。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="firstLength">输出第一段长度。</param>
        /// <param name="secondLength">输出第二段长度。</param>
        /// <returns>实际可访问元素总数。</returns>
        static SizeType Split(SizeType index, SizeType wanted, SizeType capacity,
                              SizeType& firstLength, SizeType& secondLength) noexcept
        {
            firstLength = Contiguous(index, wanted, capacity);
            secondLength = wanted - firstLength;
            if (secondLength > capacity) { secondLength = capacity; }
            return firstLength + secondLength;
        }
    };
}
#endif  // ASL_COLLECTIONS_CIRCULARSHIFTLITE_H
