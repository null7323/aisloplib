// ASL/Algorithms/DownsampleAverageFast.h
// 均值降采样
#ifndef ASL_ALGORITHMS_DOWNSAMPLEAVERAGEFAST_H
#define ASL_ALGORITHMS_DOWNSAMPLEAVERAGEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按固定因子做块平均降采样。</summary>
    /// <remarks>
    /// 每个输出样本由连续的 factor 个输入样本平均得到，尾部不足一块的样本被丢弃；
    /// 与"抽取"相比多了一次低通，因此不会出现频谱折叠造成的混叠棱角。
    /// </remarks>
    class DownsampleAverageFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DownsampleAverageFast() = delete;
        /// <summary>按目标长度推荐降采样因子。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="targetCount">期望输出样本数。</param>
        /// <returns>不小于 1 的整数因子。</returns>
        [[nodiscard]] static SizeType Factor(SizeType sourceCount, SizeType targetCount) noexcept
        {
            if (targetCount == 0 || sourceCount <= targetCount) { return 1; }
            return sourceCount / targetCount;
        }
        /// <summary>求一个块的样本和。</summary>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="begin">块起始下标。</param>
        /// <param name="width">块的期望宽度，越界部分忽略。</param>
        /// <returns>块内样本之和。</returns>
        [[nodiscard]] static Float64 SumWindow(const Float32* source, SizeType sourceCount,
                                               SizeType begin, SizeType width) noexcept
        {
            if (source == nullptr || width == 0) { return 0.0; }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < width; ++index)
            {
                const SizeType position = begin + index;
                if (position >= sourceCount) { break; }
                sum += source[position];
            }
            return sum;
        }
        /// <summary>执行块平均降采样。</summary>
        /// <param name="destination">目标数组，长度不小于 outCount。</param>
        /// <param name="outCount">目标容量。</param>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="factor">降采样因子，0 表示无效。</param>
        /// <returns>实际写入的输出样本数。</returns>
        static SizeType Process(Float32* destination, SizeType outCount, const Float32* source,
                                SizeType sourceCount, SizeType factor) noexcept
        {
            if (destination == nullptr || source == nullptr || factor == 0) { return 0; }
            SizeType limit = sourceCount / factor;
            if (outCount < limit) { limit = outCount; }
            for (SizeType block = 0; block < limit; ++block)
            {
                const Float64 sum = SumWindow(source, sourceCount, block * factor, factor);
                destination[block] = static_cast<Float32>(sum / static_cast<Float64>(factor));
            }
            return limit;
        }
    };
}
#endif  // ASL_ALGORITHMS_DOWNSAMPLEAVERAGEFAST_H
