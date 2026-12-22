// ASL/Algorithms/DftMagFast.h
// 小点数 DFT 幅值
#ifndef ASL_ALGORITHMS_DFTMAGFAST_H
#define ASL_ALGORITHMS_DFTMAGFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>直接按定义计算离散傅里叶变换的幅值。</summary>
    /// <remarks>
    /// 复杂度为 O(n^2)，仅适合几十到几百点的分析场景；不分配内存、不做相位输出，
    /// 直流分量的幅值恰好等于样本之和，单频正弦在其频点上等于峰值乘以点数的一半。
    /// </remarks>
    class DftMagFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DftMagFast() = delete;
        /// <summary>求单个频点的幅值。</summary>
        /// <param name="samples">实数样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="binIndex">频点下标，须小于 count。</param>
        /// <returns>该频点的幅值；无效输入返回 0。</returns>
        [[nodiscard]] static Float32 Bin(const Float32* samples, SizeType count,
                                         SizeType binIndex) noexcept
        {
            if (samples == nullptr || count == 0 || binIndex >= count) { return 0.0f; }
            const Float64 omega = 6.283185307179586 * static_cast<Float64>(binIndex) /
                                  static_cast<Float64>(count);
            Float64 real = 0.0;
            Float64 imaginary = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 angle = omega * static_cast<Float64>(index);
                const Float64 sample = samples[index];
                real += sample * std::cos(angle);
                imaginary -= sample * std::sin(angle);
            }
            return static_cast<Float32>(std::sqrt(real * real + imaginary * imaginary));
        }
        /// <summary>一次求出前若干频点的幅值。</summary>
        /// <param name="destination">目标数组，长度不小于 bins。</param>
        /// <param name="samples">实数样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="bins">需要计算的频点个数，超过 count 时截断。</param>
        /// <returns>写入的频点个数。</returns>
        static SizeType All(Float32* destination, const Float32* samples, SizeType count,
                            SizeType bins) noexcept
        {
            if (destination == nullptr || samples == nullptr || count == 0) { return 0; }
            const SizeType limit = bins > count ? count : bins;
            for (SizeType binIndex = 0; binIndex < limit; ++binIndex)
            {
                destination[binIndex] = Bin(samples, count, binIndex);
            }
            return limit;
        }
        /// <summary>求幅值最大的频点。</summary>
        /// <param name="samples">实数样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="bins">参与比较的频点个数，超过 count 时截断。</param>
        /// <returns>最大幅值所在的频点下标；并列时取较小者。</returns>
        [[nodiscard]] static SizeType PeakBin(const Float32* samples, SizeType count,
                                              SizeType bins) noexcept
        {
            if (samples == nullptr || count == 0) { return 0; }
            const SizeType limit = bins > count ? count : bins;
            SizeType peak = 0;
            Float32 largest = -1.0f;
            for (SizeType binIndex = 0; binIndex < limit; ++binIndex)
            {
                const Float32 magnitude = Bin(samples, count, binIndex);
                if (magnitude > largest)
                {
                    largest = magnitude;
                    peak = binIndex;
                }
            }
            return peak;
        }
    };
}
#endif  // ASL_ALGORITHMS_DFTMAGFAST_H
