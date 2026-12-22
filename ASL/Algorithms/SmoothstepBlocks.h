// ASL/Algorithms/SmoothstepBlocks.h
// 批量平滑阶跃
#ifndef ASL_ALGORITHMS_SMOOTHSTEPBLOCKS_H
#define ASL_ALGORITHMS_SMOOTHSTEPBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>标量与批量的 smoothstep / smootherstep 过渡。</summary>
    /// <remarks>
    /// 先把 x 映射到 [edge0, edge1] 上的归一化参数并夹取到 [0, 1]，
    /// 再用 3t² - 2t³（或五次多项式）整形，两端一阶导为零因此过渡没有折角。
    /// </remarks>
    class SmoothstepBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SmoothstepBlocks() = delete;
        /// <summary>标量 smoothstep。</summary>
        /// <param name="edge0">下边界。</param>
        /// <param name="edge1">上边界。</param>
        /// <param name="value">输入值。</param>
        /// <returns>[0, 1] 内的过渡值；两边界相等时返回 0。</returns>
        [[nodiscard]] static Float32 Scalar(Float32 edge0, Float32 edge1, Float32 value) noexcept
        {
            const Float32 t = Normalize(edge0, edge1, value);
            return t * t * (3.0f - 2.0f * t);
        }
        /// <summary>批量 smoothstep。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="edge0">下边界。</param>
        /// <param name="edge1">上边界。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Array(Float32* destination, const Float32* source, SizeType count,
                              Float32 edge0, Float32 edge1) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Scalar(edge0, edge1, source[index]);
            }
            return count;
        }
        /// <summary>标量 smootherstep（五次多项式）。</summary>
        /// <param name="edge0">下边界。</param>
        /// <param name="edge1">上边界。</param>
        /// <param name="value">输入值。</param>
        /// <returns>[0, 1] 内的过渡值；两边界相等时返回 0。</returns>
        [[nodiscard]] static Float32 Smootherstep(Float32 edge0, Float32 edge1,
                                                  Float32 value) noexcept
        {
            const Float32 t = Normalize(edge0, edge1, value);
            return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
        }
    private:
        /// <summary>归一化并夹取到 [0, 1]。</summary>
        /// <param name="edge0">下边界。</param>
        /// <param name="edge1">上边界。</param>
        /// <param name="value">输入值。</param>
        /// <returns>归一化参数。</returns>
        [[nodiscard]] static Float32 Normalize(Float32 edge0, Float32 edge1,
                                               Float32 value) noexcept
        {
            const Float32 span = edge1 - edge0;
            if (!(span != 0.0f)) { return 0.0f; }
            const Float32 t = (value - edge0) / span;
            if (t < 0.0f) { return 0.0f; }
            if (t > 1.0f) { return 1.0f; }
            return t;
        }
    };
}
#endif  // ASL_ALGORITHMS_SMOOTHSTEPBLOCKS_H
