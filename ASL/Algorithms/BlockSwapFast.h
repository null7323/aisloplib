// ASL/Algorithms/BlockSwapFast.h
// 就地块交换与按位移旋转
#ifndef ASL_ALGORITHMS_BLOCKSWAPFAST_H
#define ASL_ALGORITHMS_BLOCKSWAPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>成块交换两段内存，以及零分配的就地旋转。</summary>
    /// <remarks>
    /// 旋转用"三段反转"实现：先各自反转两段，再整体反转，结果等价于
    /// 把前 shift 个元素搬到尾部。这种做法只用常数级临时空间，
    /// 不依赖 GCD 的分块搬运也不会因长度不互质而退化。
    /// Gcd 单独暴露，供调用方判断是否值得走"分块移位"的另一条路径。
    /// </remarks>
    class BlockSwapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BlockSwapFast() = delete;
        /// <summary>逐元素交换两块等长内存。</summary>
        /// <param name="first">第一块起始地址。</param>
        /// <param name="second">第二块起始地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>两块各被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType Swap(Int32* first, Int32* second, SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr || first == second) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 temp = first[index];
                first[index] = second[index];
                second[index] = temp;
            }
            return count;
        }
        /// <summary>把数组向左循环移位。</summary>
        /// <param name="values">数组，会被就地旋转。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">左移位数，按 count 取模，超过 count 也安全。</param>
        static void RotateBy(Int32* values, SizeType count, SizeType shift) noexcept
        {
            if (values == nullptr || count < 2) { return; }
            const SizeType amount = shift % count;
            if (amount == 0) { return; }
            Reverse(values, 0, amount);
            Reverse(values, amount, count);
            Reverse(values, 0, count);
        }
        /// <summary>求最大公约数。</summary>
        /// <param name="first">第一个非负整数。</param>
        /// <param name="second">第二个非负整数。</param>
        /// <returns>最大公约数；两者都为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType Gcd(SizeType first, SizeType second) noexcept
        {
            while (second != 0)
            {
                const SizeType remainder = first % second;
                first = second;
                second = remainder;
            }
            return first;
        }
    private:
        /// <summary>反转半开区间 [begin, end)。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        static void Reverse(Int32* values, SizeType begin, SizeType end) noexcept
        {
            SizeType low = begin;
            SizeType high = end;
            while (low + 1 < high)
            {
                --high;
                const Int32 temp = values[low];
                values[low] = values[high];
                values[high] = temp;
                ++low;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_BLOCKSWAPFAST_H
