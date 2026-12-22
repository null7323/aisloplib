// ASL/Algorithms/UpsampleLinearFast.h
// 线性升采样
#ifndef ASL_ALGORITHMS_UPSAMPLELINEARFAST_H
#define ASL_ALGORITHMS_UPSAMPLELINEARFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按固定因子在两个样本之间插入线性插值点。</summary>
    /// <remarks>
    /// 输出长度固定为 (sourceCount - 1) * factor + 1，首尾样本原样保留，
    /// 中间每段插入 factor - 1 个等距点；插值位置用整数下标与余数算出，
    /// 不依赖浮点累加，因此长序列不会产生漂移。
    /// </remarks>
    class UpsampleLinearFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UpsampleLinearFast() = delete;
        /// <summary>按因子换算输出长度。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="factor">升采样因子。</param>
        /// <returns>输出样本数；任一为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType OutCount(SizeType sourceCount, SizeType factor) noexcept
        {
            if (sourceCount == 0 || factor == 0) { return 0; }
            return (sourceCount - 1) * factor + 1;
        }
        /// <summary>按目标长度推荐升采样因子。</summary>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="targetCount">期望输出样本数。</param>
        /// <returns>不小于 1 的整数因子。</returns>
        [[nodiscard]] static SizeType Factor(SizeType sourceCount, SizeType targetCount) noexcept
        {
            if (sourceCount == 0 || targetCount <= sourceCount) { return 1; }
            return targetCount / sourceCount;
        }
        /// <summary>执行线性升采样。</summary>
        /// <param name="destination">目标数组，长度不小于 outCount。</param>
        /// <param name="outCount">目标容量，不足时只写前 outCount 个。</param>
        /// <param name="source">输入数组。</param>
        /// <param name="sourceCount">输入样本数。</param>
        /// <param name="factor">升采样因子，0 表示无效。</param>
        /// <returns>实际写入的输出样本数。</returns>
        static SizeType Process(Float32* destination, SizeType outCount, const Float32* source,
                                SizeType sourceCount, SizeType factor) noexcept
        {
            if (destination == nullptr || source == nullptr || sourceCount == 0 || factor == 0)
            {
                return 0;
            }
            SizeType limit = OutCount(sourceCount, factor);
            if (outCount < limit) { limit = outCount; }
            for (SizeType index = 0; index < limit; ++index)
            {
                const SizeType low = index / factor;
                const SizeType high = low + 1 < sourceCount ? low + 1 : low;
                const Float64 fraction = static_cast<Float64>(index % factor) /
                                         static_cast<Float64>(factor);
                const Float64 value = source[low] + (static_cast<Float64>(source[high]) -
                                                    source[low]) * fraction;
                destination[index] = static_cast<Float32>(value);
            }
            return limit;
        }
    };
}
#endif  // ASL_ALGORITHMS_UPSAMPLELINEARFAST_H
