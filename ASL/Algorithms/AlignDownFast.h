// ASL/Algorithms/AlignDownFast.h
// 向下对齐
#ifndef ASL_ALGORITHMS_ALIGNDOWNFAST_H
#define ASL_ALGORITHMS_ALIGNDOWNFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把长度或地址向下对齐到指定边界。</summary>
    /// <remarks>
    /// 向下对齐不会越过原值，因此可以安全地用它求"所在块的起点"；
    /// 非 2 的幂边界退回取模，结果与快路径一致。
    /// 与 AlignUpFast 配合可以判断跨块访问：两者结果不同即说明该值
    /// 恰好压在两块之间，需要额外处理边界元素。
    /// </remarks>
    class AlignDownFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlignDownFast() = delete;
        /// <summary>把字节数向下对齐到任意边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">对齐边界，为 0 时原值返回。</param>
        /// <returns>不大于 value 且是 alignment 整数倍的最大值。</returns>
        [[nodiscard]] static SizeType Bytes(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return PowerOfTwo(value, alignment); }
            return value - (value % alignment);
        }
        /// <summary>把字节数向下对齐到 2 的幂边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">2 的幂对齐边界，为 0 时原值返回。</param>
        /// <returns>不大于 value 且是 alignment 整数倍的最大值。</returns>
        [[nodiscard]] static SizeType PowerOfTwo(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            return value & ~(alignment - 1);
        }
        /// <summary>求元素在其对齐块内的偏移。</summary>
        /// <param name="index">元素下标。</param>
        /// <param name="alignment">对齐边界，为 0 时返回 0。</param>
        /// <returns>块内偏移，取值小于 alignment。</returns>
        [[nodiscard]] static SizeType AlignedOffset(SizeType index, SizeType alignment) noexcept
        {
            if (alignment == 0) { return 0; }
            return index % alignment;
        }
    };
}
#endif  // ASL_ALGORITHMS_ALIGNDOWNFAST_H
