// ASL/Mathematics/NormalizeVectorFast.h
// 向量归一化
#ifndef ASL_MATHEMATICS_NORMALIZEVECTORFAST_H
#define ASL_MATHEMATICS_NORMALIZEVECTORFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>向量归一化与缩放。</summary>
    /// <remarks>
    /// 先求平方和再开方（牛顿迭代，不依赖 cmath）；零向量直接返回 false，
    /// 避免产生 NaN 传播到后续几何计算。
    /// </remarks>
    class NormalizeVectorFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NormalizeVectorFast() = delete;
        /// <summary>求向量长度。</summary>
        /// <param name="values">分量数组。</param>
        /// <param name="count">维数。</param>
        /// <returns>欧氏长度。</returns>
        [[nodiscard]] static double Length(const double* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i) { sum += values[i] * values[i]; }
            return Sqrt(sum);
        }
        /// <summary>就地归一化。</summary>
        /// <param name="values">分量数组（就地修改）。</param>
        /// <param name="count">维数。</param>
        /// <returns>归一化成功返回 true；零向量返回 false 且不修改。</returns>
        static bool Normalize(double* values, SizeType count) noexcept
        {
            const double length = Length(values, count);
            if (!(length > 0.0)) { return false; }
            const double inverse = 1.0 / length;
            for (SizeType i = 0; i < count; ++i) { values[i] *= inverse; }
            return true;
        }
        /// <summary>按比例缩放。</summary>
        /// <param name="values">分量数组。</param>
        /// <param name="count">维数。</param>
        /// <param name="factor">缩放因子。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Scale(double* values, SizeType count, double factor) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] *= factor; }
            return count;
        }
        /// <summary>两点间单位方向向量。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="count">维数。</param>
        /// <param name="output">输出单位向量。</param>
        /// <returns>两点重合返回 false（输出置零）。</returns>
        static bool Direction(const double* from, const double* to, SizeType count,
                              double* output) noexcept
        {
            if (from == nullptr || to == nullptr || output == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i) { output[i] = to[i] - from[i]; }
            if (!Normalize(output, count))
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = 0.0; }
                return false;
            }
            return true;
        }
    private:
        /// <summary>牛顿迭代开方。</summary>
        /// <param name="value">非负数。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static double Sqrt(double value) noexcept
        {
            if (value <= 0.0) { return 0.0; }
            double guess = value > 1.0 ? value : 1.0;
            for (int i = 0; i < 40; ++i)
            {
                const double next = 0.5 * (guess + value / guess);
                if (next == guess) { break; }
                guess = next;
            }
            return guess;
        }
    };
}
#endif  // ASL_MATHEMATICS_NORMALIZEVECTORFAST_H
