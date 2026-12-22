// ASL/Buffers/MemRotateBlocks.h
// 字节块循环移位
#ifndef ASL_BUFFERS_MEMROTATEBLOCKS_H
#define ASL_BUFFERS_MEMROTATEBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>字节序列的循环移位（三次反转）。</summary>
    /// <remarks>
    /// 左移 k 字节 = 反转前 k、反转剩余、整体反转；除输入外不需要额外空间，
    /// 适合环形缓冲区与抓包数据的对齐操作。
    /// </remarks>
    class MemRotateBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MemRotateBlocks() = delete;
        /// <summary>左移（向低地址方向）若干字节。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="shift">左移字节数（自动取模）。</param>
        /// <returns>实际移动的字节数。</returns>
        static SizeType RotateLeft(Byte* data, SizeType length, SizeType shift) noexcept
        {
            if (data == nullptr || length < 2) { return 0; }
            const SizeType steps = shift % length;
            if (steps == 0) { return 0; }
            Reverse(data, 0, steps);
            Reverse(data, steps, length);
            Reverse(data, 0, length);
            return steps;
        }
        /// <summary>右移若干字节。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="shift">右移字节数（自动取模）。</param>
        /// <returns>实际移动的字节数。</returns>
        static SizeType RotateRight(Byte* data, SizeType length, SizeType shift) noexcept
        {
            if (data == nullptr || length < 2) { return 0; }
            const SizeType steps = shift % length;
            if (steps == 0) { return 0; }
            return RotateLeft(data, length, length - steps);
        }
        /// <summary>反转区间 [begin, end)。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点（不含）。</param>
        /// <returns>交换次数。</returns>
        static SizeType Reverse(Byte* data, SizeType begin, SizeType end) noexcept
        {
            if (data == nullptr || begin >= end) { return 0; }
            SizeType swaps = 0;
            SizeType left = begin;
            SizeType right = end - 1;
            while (left < right)
            {
                const Byte temporary = data[left];
                data[left] = data[right];
                data[right] = temporary;
                ++left;
                --right;
                ++swaps;
            }
            return swaps;
        }
        /// <summary>把指针按环形缓冲语义换算（读落后于写时跨过末尾）。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>实际下标。</returns>
        [[nodiscard]] static SizeType Wrap(SizeType index, SizeType capacity) noexcept
        {
            return capacity == 0 ? 0 : index % capacity;
        }
    };
}
#endif  // ASL_BUFFERS_MEMROTATEBLOCKS_H
