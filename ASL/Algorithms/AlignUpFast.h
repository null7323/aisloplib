// ASL/Algorithms/AlignUpFast.h
// 向上对齐
#ifndef ASL_ALGORITHMS_ALIGNUPFAST_H
#define ASL_ALGORITHMS_ALIGNUPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把长度或地址向上对齐到指定边界。</summary>
    /// <remarks>
    /// 2 的幂走"加掩码取反"的快路径，非 2 的幂退回除法，两条路径结果一致；
    /// 对齐值为 0 视为不做对齐，原值返回，避免除零。
    /// 返回值恒不小于输入，因此可以直接当作容量上界使用，例如
    /// 把 count 个元素按 16 字节对齐后申请缓冲，保证后续向量化读写不越界。
    /// </remarks>
    class AlignUpFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlignUpFast() = delete;
        /// <summary>把字节数向上对齐到任意边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">对齐边界，为 0 时原值返回。</param>
        /// <returns>不小于 value 且是 alignment 整数倍的最小值。</returns>
        [[nodiscard]] static SizeType Bytes(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return PowerOfTwo(value, alignment); }
            const SizeType remainder = value % alignment;
            return remainder == 0 ? value : value + (alignment - remainder);
        }
        /// <summary>把字节数向上对齐到 2 的幂边界。</summary>
        /// <param name="value">待对齐的字节数。</param>
        /// <param name="alignment">2 的幂对齐边界，为 0 时原值返回。</param>
        /// <returns>不小于 value 且是 alignment 整数倍的最小值。</returns>
        [[nodiscard]] static SizeType PowerOfTwo(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return value; }
            return (value + alignment - 1) & ~(alignment - 1);
        }
        /// <summary>判断字节数是否已经对齐。</summary>
        /// <param name="value">待判断的字节数。</param>
        /// <param name="alignment">对齐边界，为 0 时返回 false。</param>
        /// <returns>已对齐返回 true。</returns>
        [[nodiscard]] static bool IsAligned(SizeType value, SizeType alignment) noexcept
        {
            if (alignment == 0) { return false; }
            return (value % alignment) == 0;
        }
    };
}
#endif  // ASL_ALGORITHMS_ALIGNUPFAST_H
