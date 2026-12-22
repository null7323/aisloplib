// ASL/Algorithms/WeightedSumFast.h
// 加权和与权重归一化
#ifndef ASL_ALGORITHMS_WEIGHTEDSUMFAST_H
#define ASL_ALGORITHMS_WEIGHTEDSUMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求两个数组的加权和，并可把权重就地归一化。</summary>
    /// <remarks>
    /// 整数版本把单个乘积提升到 64 位再累加，两个 Int32 相乘不会溢出，
    /// 累加过程也留在 64 位里，长数组求和不会绕回。
    /// 归一化让权重之和为 1，零权重和时原样返回，不做除零。
    /// </remarks>
    class WeightedSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WeightedSumFast() = delete;
        /// <summary>求 32 位整数数组的加权和。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="weights">权重数组，与数值等长。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>加权和；参数非法时返回 0。</returns>
        [[nodiscard]] static Int64 Apply(const Int32* values, const Int32* weights,
                                        SizeType count) noexcept
        {
            if (values == nullptr || weights == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Int64>(values[index]) * static_cast<Int64>(weights[index]);
            }
            return total;
        }
        /// <summary>求 32 位浮点数组的加权和。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="weights">权重数组，与数值等长。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>加权和；参数非法时返回 0。</returns>
        [[nodiscard]] static Float64 Float(const Float32* values, const Float32* weights,
                                          SizeType count) noexcept
        {
            if (values == nullptr || weights == nullptr) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Float64>(values[index]) *
                         static_cast<Float64>(weights[index]);
            }
            return total;
        }
        /// <summary>就地把权重归一化到总和为 1。</summary>
        /// <param name="weights">权重数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>归一化前的权重和；零和或参数非法时返回 0 且不改写。</returns>
        static Float32 NormalizeWeights(Float32* weights, SizeType count) noexcept
        {
            if (weights == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += weights[index];
            }
            if (!(total > 0.0)) { return 0.0f; }
            const Float64 inverse = 1.0 / total;
            for (SizeType index = 0; index < count; ++index)
            {
                weights[index] = static_cast<Float32>(static_cast<Float64>(weights[index]) *
                                                      inverse);
            }
            return static_cast<Float32>(total);
        }
    };
}
#endif  // ASL_ALGORITHMS_WEIGHTEDSUMFAST_H
