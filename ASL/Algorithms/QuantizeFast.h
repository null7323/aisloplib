// ASL/Algorithms/QuantizeFast.h
// 按步长量化
#ifndef ASL_ALGORITHMS_QUANTIZEFAST_H
#define ASL_ALGORITHMS_QUANTIZEFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>把数值量化到指定步长的整数倍。</summary>
    /// <remarks>
    /// 量化先做除法、四舍五入取整、再乘回步长，结果必然是 step 的整数倍；
    /// 步长非正时原样返回，避免除零以及负步长造成的来回抖动。
    /// </remarks>
    class QuantizeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuantizeFast() = delete;
        /// <summary>量化单个数值。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="step">量化步长，须为正数。</param>
        /// <returns>最接近的步长整数倍；步长非正时返回原值。</returns>
        [[nodiscard]] static Float32 Quantize(Float32 value, Float32 step) noexcept
        {
            if (!(step > 0.0f)) { return value; }
            return static_cast<Float32>(RoundHalfAway(value / step) * step);
        }
        /// <summary>批量量化。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="step">量化步长，须为正数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType QuantizeArray(Float32* destination, const Float32* source, SizeType count,
                                      Float32 step) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Quantize(source[index], step);
            }
            return count;
        }
        /// <summary>由小数位数求量化步长。</summary>
        /// <param name="bits">小数位数，有效范围 0..24。</param>
        /// <returns>2 的负 bits 次幂；越界时按边界值返回。</returns>
        [[nodiscard]] static Float32 StepFromBits(Int32 bits) noexcept
        {
            if (bits <= 0) { return 1.0f; }
            if (bits > 24) { bits = 24; }
            return static_cast<Float32>(1.0 / static_cast<Float64>(1 << bits));
        }
    private:
        /// <summary>四舍五入（中点远离零）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>取整结果。</returns>
        [[nodiscard]] static Float64 RoundHalfAway(Float64 value) noexcept
        {
            return value < 0.0 ? -std::floor(-value + 0.5) : std::floor(value + 0.5);
        }
    };
}
#endif  // ASL_ALGORITHMS_QUANTIZEFAST_H
