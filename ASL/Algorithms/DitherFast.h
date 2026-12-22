// ASL/Algorithms/DitherFast.h
// 抖动噪声
#ifndef ASL_ALGORITHMS_DITHERFAST_H
#define ASL_ALGORITHMS_DITHERFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>产生量化抖动用的伪随机噪声。</summary>
    /// <remarks>
    /// 随机源是线性同余发生器，状态由调用方持有，因此同一初值总能复现同一序列；
    /// 三角分布由两个均匀量相减得到，均值恰为 0、峰值为 ±1，是量化抖动最常用的形状。
    /// 注意 Rectangular 每次推进一次状态，Triangular 推进两次。
    /// </remarks>
    class DitherFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DitherFast() = delete;
        /// <summary>均匀分布噪声。</summary>
        /// <param name="state">发生器状态，会被就地推进。</param>
        /// <returns>[-0.5, 0.5) 区间的噪声。</returns>
        [[nodiscard]] static Float32 Rectangular(UInt32& state) noexcept
        {
            const Float64 unit = static_cast<Float64>(NextState(state) >> 8) / 16777216.0;
            return static_cast<Float32>(unit - 0.5);
        }
        /// <summary>三角分布噪声。</summary>
        /// <param name="state">发生器状态，会被就地推进两次。</param>
        /// <returns>[-1, 1) 区间的噪声，均值为 0。</returns>
        [[nodiscard]] static Float32 Triangular(UInt32& state) noexcept
        {
            const Float64 first = static_cast<Float64>(NextState(state) >> 8) / 16777216.0;
            const Float64 second = static_cast<Float64>(NextState(state) >> 8) / 16777216.0;
            return static_cast<Float32>(first + second - 1.0);
        }
        /// <summary>给整段样本叠加三角抖动。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="state">发生器状态，会被就地推进。</param>
        /// <param name="amplitude">噪声幅度，量化步长通常取 1 个最小单位。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              UInt32& state, Float32 amplitude) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = source[index] + Triangular(state) * amplitude;
            }
            return count;
        }
    private:
        /// <summary>推进线性同余发生器。</summary>
        /// <param name="state">发生器状态，会被就地推进。</param>
        /// <returns>新的状态值。</returns>
        static UInt32 NextState(UInt32& state) noexcept
        {
            state = state * 1664525u + 1013904223u;
            return state;
        }
    };
}
#endif  // ASL_ALGORITHMS_DITHERFAST_H
