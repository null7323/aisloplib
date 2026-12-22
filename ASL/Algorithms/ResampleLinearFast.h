// ASL/Algorithms/ResampleLinearFast.h
// 线性重采样
#ifndef ASL_ALGORITHMS_RESAMPLELINEARFAST_H
#define ASL_ALGORITHMS_RESAMPLELINEARFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按给定输出长度做线性插值重采样。</summary>
    /// <remarks>
    /// 步长取 sourceCount / outCount，也就是"每个输出样本跨越多少输入样本"；
    /// 末样本恰好落在输入末尾之外时钳位，因此放大不会读到缓冲区之外。
    /// </remarks>
    class ResampleLinearFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ResampleLinearFast() = delete;
        /// <summary>计算输入步长。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="outCount">输出样本数。</param>
        /// <returns>每个输出样本对应的输入步长；任一为 0 时返回 0。</returns>
        [[nodiscard]] static Float64 Step(SizeType sourceCount, SizeType outCount) noexcept
        {
            if (sourceCount == 0 || outCount == 0) { return 0.0; }
            return static_cast<Float64>(sourceCount) / static_cast<Float64>(outCount);
        }
        /// <summary>按比例换算输出长度。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="scale">缩放比例，非正数返回 0。</param>
        /// <returns>四舍五入后的输出样本数。</returns>
        [[nodiscard]] static SizeType OutCount(SizeType sourceCount, Float64 scale) noexcept
        {
            if (sourceCount == 0 || !(scale > 0.0)) { return 0; }
            return static_cast<SizeType>(static_cast<Float64>(sourceCount) * scale + 0.5);
        }
        /// <summary>线性插值重采样。</summary>
        /// <param name="destination">目标数组，长度不小于 outCount。</param>
        /// <param name="outCount">输出样本数。</param>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <returns>写入的输出样本数。</returns>
        static SizeType Resample(Float32* destination, SizeType outCount, const Float32* source,
                                 SizeType sourceCount) noexcept
        {
            if (destination == nullptr || source == nullptr || outCount == 0 || sourceCount == 0)
            {
                return 0;
            }
            const Float64 step = Step(sourceCount, outCount);
            for (SizeType index = 0; index < outCount; ++index)
            {
                const Float64 position = static_cast<Float64>(index) * step;
                SizeType low = static_cast<SizeType>(position);
                if (low >= sourceCount) { low = sourceCount - 1; }
                const SizeType high = low + 1 < sourceCount ? low + 1 : low;
                const Float64 fraction = position - static_cast<Float64>(low);
                const Float64 value = source[low] + (static_cast<Float64>(source[high]) -
                                                    source[low]) * (fraction < 0.0 ? 0.0
                                                                                  : fraction);
                destination[index] = static_cast<Float32>(value);
            }
            return outCount;
        }
    };
}
#endif  // ASL_ALGORITHMS_RESAMPLELINEARFAST_H
