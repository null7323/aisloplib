// ASL/Algorithms/NormL1Fast.h
// L1 范数与归一化
#ifndef ASL_ALGORITHMS_NORML1FAST_H
#define ASL_ALGORITHMS_NORML1FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求向量的 L1 范数（绝对值之和）并就地归一化。</summary>
    /// <remarks>
    /// 整数版本先把每个元素提升到 64 位再取绝对值，Int32 最小值也不会溢出，
    /// 累加用无符号 64 位，长数组求和不会绕回。
    /// 浮点归一化在范数为 0 时原样返回，不做除零。
    /// </remarks>
    class NormL1Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NormL1Fast() = delete;
        /// <summary>求 32 位整数向量的 L1 范数。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值之和；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 Apply(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                total += static_cast<UInt64>(value < 0 ? -value : value);
            }
            return total;
        }
        /// <summary>求浮点向量的 L1 范数。</summary>
        /// <param name="values">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值之和；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Float(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                total += value < 0.0 ? -value : value;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>就地把浮点向量归一化到 L1 范数为 1。</summary>
        /// <param name="values">向量，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>使用的范数；零范数或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeInPlace(Float32* values, SizeType count) noexcept
        {
            const Float32 norm = Float(values, count);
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
#endif  // ASL_ALGORITHMS_NORML1FAST_H
