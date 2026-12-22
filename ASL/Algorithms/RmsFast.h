// ASL/Algorithms/RmsFast.h
// 均方根与峰值归一化
#ifndef ASL_ALGORITHMS_RMSFAST_H
#define ASL_ALGORITHMS_RMSFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>浮点样本的均方根、峰值与按峰归一化。</summary>
    /// <remarks>
    /// 平方和用双精度累加，避免长音频块上单精度的相对误差累积；
    /// 峰值取绝对值最大者，归一化时若峰值为 0 则保持原样不动，不做除零。
    /// </remarks>
    class RmsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RmsFast() = delete;
        /// <summary>计算均方根。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>均方根；空指针或个数为 0 返回 0。</returns>
        [[nodiscard]] static Float32 Compute(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 sample = values[index];
                total += sample * sample;
            }
            return static_cast<Float32>(std::sqrt(total / static_cast<Float64>(count)));
        }
        /// <summary>求绝对值最大的样本。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>峰值（非负）；空指针或个数为 0 返回 0。</returns>
        [[nodiscard]] static Float32 Peak(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float32 peak = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 magnitude = values[index] < 0.0f ? -values[index] : values[index];
                if (magnitude > peak) { peak = magnitude; }
            }
            return peak;
        }
        /// <summary>就地按峰值归一化到 [-1, 1]。</summary>
        /// <param name="values">样本数组，原地改写。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>归一化使用的峰值；峰值为 0 时不做任何改写。</returns>
        static Float32 Normalize(Float32* values, SizeType count) noexcept
        {
            const Float32 peak = Peak(values, count);
            if (values == nullptr || peak <= 0.0f) { return peak; }
            const Float32 scale = 1.0f / peak;
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] *= scale;
            }
            return peak;
        }
    };
}
#endif  // ASL_ALGORITHMS_RMSFAST_H
