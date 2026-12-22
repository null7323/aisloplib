// ASL/Mathematics/KahanSum.h
// 补偿求和（Neumaier 变体）
#ifndef ASL_MATHEMATICS_KAHANSUM_H
#define ASL_MATHEMATICS_KAHANSUM_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>补偿求和：抵消浮点累加的舍入误差。</summary>
    /// <remarks>
    /// Kahan 的经典形式在"加数大于累加和"时会丢补偿项，
    /// Neumaier 变体同时比较两者大小，因此对正负混合、量级悬殊的数据也稳定。
    /// </remarks>
    class KahanSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KahanSum() = delete;
        /// <summary>对数组求和（高精度）。</summary>
        /// <param name="values">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>补偿后的和。</returns>
        [[nodiscard]] static double Sum(const double* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0; }
            double sum = 0.0;
            double compensation = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double value = values[i];
                const double total = sum + value;
                if (Absolute(sum) >= Absolute(value))
                {
                    compensation += (sum - total) + value;
                }
                else
                {
                    compensation += (value - total) + sum;
                }
                sum = total;
            }
            return sum + compensation;
        }
        /// <summary>对数组求均值（高精度）。</summary>
        /// <param name="values">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均值；空数组返回 0。</returns>
        [[nodiscard]] static double Mean(const double* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0; }
            return Sum(values, count) / static_cast<double>(count);
        }
        /// <summary>对数组求平方和（高精度）。</summary>
        /// <param name="values">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和。</returns>
        [[nodiscard]] static double SumSquares(const double* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0; }
            double sum = 0.0;
            double compensation = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double value = values[i] * values[i];
                const double total = sum + value;
                if (Absolute(sum) >= Absolute(value))
                {
                    compensation += (sum - total) + value;
                }
                else
                {
                    compensation += (value - total) + sum;
                }
                sum = total;
            }
            return sum + compensation;
        }
        /// <summary>朴素求和（作为对照）。</summary>
        /// <param name="values">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>直接累加结果。</returns>
        [[nodiscard]] static double NaiveSum(const double* values, SizeType count) noexcept
        {
            double sum = 0.0;
            if (values == nullptr) { return sum; }
            for (SizeType i = 0; i < count; ++i) { sum += values[i]; }
            return sum;
        }
    private:
        /// <summary>取绝对值。</summary>
        /// <param name="value">输入。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static double Absolute(double value) noexcept
        {
            return value < 0.0 ? -value : value;
        }
    };
}
#endif  // ASL_MATHEMATICS_KAHANSUM_H
