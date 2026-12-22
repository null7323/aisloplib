// ASL/Algorithms/ReverseBlocksFast.h
// 批量区间反转
#ifndef ASL_ALGORITHMS_REVERSEBLOCKSFAST_H
#define ASL_ALGORITHMS_REVERSEBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>批量反转数组中的区间与定长块。</summary>
    /// <remarks>
    /// 反转一律按半开区间 [begin, end) 处理，双指针向中间靠拢，零分配。
    /// ReverseEvery 只反转完整的块，尾部不足一块的元素保持原位，因此
    /// 对"按固定块长切分的数据"重复调用是幂等的；ReverseTail 用长度描述
    /// 末尾区间，长度超过数组时自动钳到整个数组。
    /// </remarks>
    class ReverseBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseBlocksFast() = delete;
        /// <summary>反转任意半开区间。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <returns>被反转的元素个数；区间为空时返回 0。</returns>
        static SizeType ReverseRange(Int32* values, SizeType begin, SizeType end) noexcept
        {
            if (values == nullptr || end <= begin) { return 0; }
            SizeType low = begin;
            SizeType high = end - 1;
            while (low < high)
            {
                const Int32 temp = values[low];
                values[low] = values[high];
                values[high] = temp;
                ++low;
                --high;
            }
            return end - begin;
        }
        /// <summary>把数组按固定块长逐块反转。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="block">块长，必须大于 0。</param>
        /// <returns>被反转的完整块数；尾部不足一块的元素不动。</returns>
        static SizeType ReverseEvery(Int32* values, SizeType count, SizeType block) noexcept
        {
            if (values == nullptr || block == 0) { return 0; }
            const SizeType blocks = count / block;
            for (SizeType index = 0; index < blocks; ++index)
            {
                ReverseRange(values, index * block, (index + 1) * block);
            }
            return blocks;
        }
        /// <summary>反转数组末尾给定长度的区间。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="tail">末尾区间长度，超过 count 时取 count。</param>
        /// <returns>被反转的元素个数。</returns>
        static SizeType ReverseTail(Int32* values, SizeType count, SizeType tail) noexcept
        {
            if (values == nullptr || count == 0 || tail == 0) { return 0; }
            const SizeType length = tail < count ? tail : count;
            ReverseRange(values, count - length, count);
            return length;
        }
    };
}
#endif  // ASL_ALGORITHMS_REVERSEBLOCKSFAST_H
