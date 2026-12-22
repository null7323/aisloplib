// ASL/Algorithms/MatrixNormFast.h
// 矩阵范数与归一化
#ifndef ASL_ALGORITHMS_MATRIXNORMFAST_H
#define ASL_ALGORITHMS_MATRIXNORMFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>矩阵的 Frobenius 范数、最大绝对值与就地归一化。</summary>
    /// <remarks>
    /// Frobenius 范数就是所有元素平方和的平方根，累加放在 64 位浮点里，
    /// 宽矩阵也不会因中间和溢出而失真；归一化在零范数时原样返回，避免除零。
    /// </remarks>
    class MatrixNormFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixNormFast() = delete;
        /// <summary>求 Frobenius 范数。</summary>
        /// <param name="values">矩阵元素，按行主序连续存放。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和的平方根；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Frobenius(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                total += value * value;
            }
            return static_cast<Float32>(std::sqrt(total));
        }
        /// <summary>求最大绝对值。</summary>
        /// <param name="values">矩阵元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值最大的元素；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 MaxAbs(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 value = values[index];
                const Float32 magnitude = value < 0.0f ? -value : value;
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
        /// <summary>就地按 Frobenius 范数归一化。</summary>
        /// <param name="values">矩阵元素，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际使用的范数；零范数或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeInPlace(Float32* values, SizeType count) noexcept
        {
            const Float32 norm = Frobenius(values, count);
            if (!(norm > 0.0f)) { return 0.0f; }
            const Float32 inverse = 1.0f / norm;
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = values[index] * inverse;
            }
            return norm;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXNORMFAST_H
