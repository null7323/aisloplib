// ASL/Algorithms/LinearToDbFast.h
// 线性幅度与分贝互转
#ifndef ASL_ALGORITHMS_LINEARTODBFAST_H
#define ASL_ALGORITHMS_LINEARTODBFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>线性幅度与分贝（20 * log10）互转。</summary>
    /// <remarks>
    /// 幅度取绝对值后再求对数，因此负相位信号也能得到同样读数；
    /// 送到对数之前先夹到一个极小正数，避免 log(0) 得到负无穷。
    /// </remarks>
    class LinearToDbFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LinearToDbFast() = delete;
        /// <summary>线性幅度转分贝。</summary>
        /// <param name="linear">线性幅度。</param>
        /// <returns>分贝值；输入为 0 时返回 -120。</returns>
        [[nodiscard]] static Float32 ToDb(Float32 linear) noexcept
        {
            const Float64 magnitude = linear < 0.0f ? -static_cast<Float64>(linear)
                                                    : static_cast<Float64>(linear);
            const Float64 clamped = magnitude < Silence ? Silence : magnitude;
            return static_cast<Float32>(20.0 * std::log10(clamped));
        }
        /// <summary>分贝转线性幅度。</summary>
        /// <param name="decibels">分贝值。</param>
        /// <returns>线性幅度。</returns>
        [[nodiscard]] static Float32 FromDb(Float32 decibels) noexcept
        {
            return static_cast<Float32>(std::pow(10.0, static_cast<Float64>(decibels) / 20.0));
        }
        /// <summary>批量线性幅度转分贝。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType ToDbArray(Float32* destination, const Float32* source,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = ToDb(source[index]);
            }
            return count;
        }
    private:
        /// <summary>静音下限，对应 -120 dB。</summary>
        static constexpr Float64 Silence = 1e-6;
    };
}
#endif  // ASL_ALGORITHMS_LINEARTODBFAST_H
