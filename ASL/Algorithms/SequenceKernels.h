// ASL/Algorithms/SequenceKernels.h
// 序列原地改写内核
#ifndef ASL_ALGORITHMS_SEQUENCEKERNELS_H
#define ASL_ALGORITHMS_SEQUENCEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>序列原地改写内核工具。</summary>
    class SequenceKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SequenceKernels() = delete;
        /// <summary>原地反转整个数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理元素个数。</returns>
        static SizeType Reverse(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0, j = count; i + 1 < j;)
            {
                --j;
                const Int32 temporary = data[i];
                data[i] = data[j];
                data[j] = temporary;
                ++i;
            }
            return count;
        }
        /// <summary>原地反转半开区间 [from, to)。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">数组长度。</param>
        /// <param name="from">起点。</param>
        /// <param name="to">终点（不含）。</param>
        /// <returns>区间长度；非法返回 0。</returns>
        static SizeType ReverseRange(Int32* data, SizeType count, SizeType from, SizeType to) noexcept
        {
            if (data == nullptr || from > to || to > count) { return 0; }
            SizeType left = from, right = to;
            while (left + 1 < right)
            {
                --right;
                const Int32 temporary = data[left];
                data[left] = data[right];
                data[right] = temporary;
                ++left;
            }
            return to - from;
        }
        /// <summary>原地循环左移。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">左移位数，按 count 取模。</param>
        /// <returns>规范化后的位移量。</returns>
        static SizeType RotateLeft(Int32* data, SizeType count, SizeType shift) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            const SizeType moved = shift % count;
            if (moved == 0) { return 0; }
            Reverse(data, count);
            ReverseRange(data, count, 0, count - moved);
            ReverseRange(data, count, count - moved, count);
            return moved;
        }
        /// <summary>把数组填充为指定值。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">填充值。</param>
        /// <returns>写入元素个数。</returns>
        static SizeType Fill(Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { data[i] = value; }
            return count;
        }
        /// <summary>统计等于目标值的元素个数。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { if (data[i] == value) { ++total; } }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_SEQUENCEKERNELS_H
