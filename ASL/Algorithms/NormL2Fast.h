// ASL/Algorithms/NormL2Fast.h
// L2 范数与归一化
#ifndef ASL_ALGORITHMS_NORML2FAST_H
#define ASL_ALGORITHMS_NORML2FAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>求向量的 L2 范数（欧几里得长度）并就地归一化。</summary>
    /// <remarks>
    /// 平方和在 64 位浮点里累加，长向量的中间和不会因为单精度不足而失真，
    /// 只在最后开方时才回到 32 位。
    /// 归一化在零向量上原样返回，保证调用方不会拿到 NaN。
    /// </remarks>
    class NormL2Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NormL2Fast() = delete;
        /// <summary>求浮点向量的 L2 范数。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和的平方根；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Apply(const Float32* values, SizeType count) noexcept
        {
            return static_cast<Float32>(std::sqrt(static_cast<Float64>(Squared(values, count))));
        }
        /// <summary>求浮点向量的平方和。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Squared(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                total += value * value;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>就地把浮点向量归一化到 L2 范数为 1。</summary>
        /// <param name="values">向量，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>使用的范数；零范数或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeInPlace(Float32* values, SizeType count) noexcept
        {
            const Float32 norm = Apply(values, count);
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
#endif  // ASL_ALGORITHMS_NORML2FAST_H
