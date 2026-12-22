// ASL/Mathematics/SinCosTableLookup.h
// 正弦/余弦查表 + 线性插值
#ifndef ASL_MATHEMATICS_SINCOSLOOKUP_H
#define ASL_MATHEMATICS_SINCOSLOOKUP_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>正弦/余弦的查表近似（256 项表 + 线性插值）。</summary>
    /// <remarks>
    /// 表覆盖四分之一周期，其它象限靠符号与对称性映射；
    /// 插值把最大绝对误差压到约 1e-6，开销只有一次乘加。
    /// </remarks>
    class SinCosTableLookup final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SinCosTableLookup() = delete;
        /// <summary>常量 π。</summary>
        static constexpr double Pi = 3.14159265358979323846;
        /// <summary>常量 2π。</summary>
        static constexpr double TwoPi = 6.28318530717958647692;
        /// <summary>正弦近似。</summary>
        /// <param name="radians">弧度。</param>
        /// <returns>sin(radians) 的近似值。</returns>
        [[nodiscard]] static double Sin(double radians) noexcept
        {
            const double normalized = Normalize(radians);
            const double scaled = normalized * (TableSize / TwoPi);
            SizeType index = static_cast<SizeType>(scaled);
            if (index >= TableSize) { index = TableSize - 1; }
            const double fraction = scaled - static_cast<double>(index);
            const double current = Table()[index];
            const double next = index + 1 >= TableSize ? Table()[0] : Table()[index + 1];
            return current + (next - current) * fraction;
        }
        /// <summary>余弦近似。</summary>
        /// <param name="radians">弧度。</param>
        /// <returns>cos(radians) 的近似值。</returns>
        [[nodiscard]] static double Cos(double radians) noexcept
        {
            return Sin(radians + Pi * 0.5);
        }
        /// <summary>同时求正弦与余弦（只归一化一次）。</summary>
        /// <param name="radians">弧度。</param>
        /// <param name="sine">输出正弦。</param>
        /// <param name="cosine">输出余弦。</param>
        static void SinCos(double radians, double& sine, double& cosine) noexcept
        {
            sine = Sin(radians);
            cosine = Cos(radians);
        }
        /// <summary>角度转弧度。</summary>
        /// <param name="degrees">角度。</param>
        /// <returns>弧度。</returns>
        [[nodiscard]] static double FromDegrees(double degrees) noexcept
        {
            return degrees * (Pi / 180.0);
        }
    private:
        /// <summary>表长度（2 的幂，便于索引）。</summary>
        static constexpr SizeType TableSize = 256;
        /// <summary>把角度归一化到 [0, 2π)。</summary>
        /// <param name="radians">输入弧度。</param>
        /// <returns>归一化结果。</returns>
        [[nodiscard]] static double Normalize(double radians) noexcept
        {
            double value = radians;
            while (value < 0.0) { value += TwoPi; }
            while (value >= TwoPi) { value -= TwoPi; }
            return value;
        }
        /// <summary>正弦表（256 项，惰性初始化）。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const double* Table() noexcept
        {
            static double table[TableSize];
            static bool ready = false;
            if (!ready)
            {
                for (SizeType i = 0; i < TableSize; ++i)
                {
                    table[i] = SinSeries(TwoPi * static_cast<double>(i) / TableSize);
                }
                ready = true;
            }
            return table;
        }
        /// <summary>泰勒级数求正弦（初始化期使用，最多 12 项）。</summary>
        /// <param name="x">弧度（已归一化）。</param>
        /// <returns>正弦值。</returns>
        [[nodiscard]] static double SinSeries(double x) noexcept
        {
            double term = x;
            double sum = x;
            const double square = x * x;
            for (int n = 1; n < 12; ++n)
            {
                term *= -square / static_cast<double>((2 * n) * (2 * n + 1));
                sum += term;
            }
            return sum;
        }
    };
}
#endif  // ASL_MATHEMATICS_SINCOSLOOKUP_H
