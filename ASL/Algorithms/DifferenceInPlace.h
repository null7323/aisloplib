// ASL/Algorithms/DifferenceInPlace.h
// 就地差分与前缀还原
#ifndef ASL_ALGORITHMS_DIFFERENCEINPLACE_H
#define ASL_ALGORITHMS_DIFFERENCEINPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在同一个数组上完成正向差分与反向前缀和。</summary>
    /// <remarks>
    /// 正向往后写会覆盖掉后面还要用到的原值，因此差分从尾部向前推进，
    /// 每一步只依赖左侧邻元素；反向还原则必须从头部向后累加。
    /// 两个方向互为逆运算，往返一次可无损回到原数组。
    /// </remarks>
    class DifferenceInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DifferenceInPlace() = delete;
        /// <summary>就地把原数组转成差分数组（从尾部向前推进）。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数（首元素保持不变）。</returns>
        static SizeType Forward(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return 0; }
            for (SizeType index = count - 1; index > 0; --index)
            {
                values[index] = values[index] - values[index - 1];
            }
            return count - 1;
        }
        /// <summary>就地把差分数组还原成原数组（前缀和）。</summary>
        /// <param name="values">差分数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数（首元素保持不变）。</returns>
        static SizeType Backward(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return 0; }
            for (SizeType index = 1; index < count; ++index)
            {
                values[index] += values[index - 1];
            }
            return count - 1;
        }
        /// <summary>求一次差分或一次还原所需的相邻操作次数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>操作次数；元素不足两个时返回 0。</returns>
        [[nodiscard]] static SizeType Steps(SizeType count) noexcept
        {
            return count < 2 ? 0 : count - 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_DIFFERENCEINPLACE_H
