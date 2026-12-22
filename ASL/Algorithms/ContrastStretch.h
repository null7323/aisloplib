// ASL/Algorithms/ContrastStretch.h
// 对比度拉伸与归一化
#ifndef ASL_ALGORITHMS_CONTRASTSTRETCH_H
#define ASL_ALGORITHMS_CONTRASTSTRETCH_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把动态范围压缩的信号拉伸到 0..1。</summary>
    /// <remarks>
    /// 映射公式为 (value - low) / (high - low)，落在区间外的值直接夹到端点，
    /// 因此不会出现过冲。上界不大于下界（常量信号）时整段输出 0，避免除零。
    /// </remarks>
    class ContrastStretch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ContrastStretch() = delete;
        /// <summary>求数组的最小值与最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">输出最小值。</param>
        /// <param name="high">输出最大值。</param>
        /// <returns>扫描的元素个数；空输入返回 0。</returns>
        static SizeType FindRange(const Float32* values, SizeType count, Float32& low,
                                  Float32& high) noexcept
        {
            low = 0;
            high = 0;
            if (values == nullptr || count == 0) { return 0; }
            Float32 lowest = values[0];
            Float32 highest = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < lowest) { lowest = values[index]; }
                if (values[index] > highest) { highest = values[index]; }
            }
            low = lowest;
            high = highest;
            return count;
        }
        /// <summary>按给定区间把输入映射到 0..1。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">输入区间下界。</param>
        /// <param name="high">输入区间上界。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                             Float32 low, Float32 high) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            const Float64 span = static_cast<Float64>(high) - static_cast<Float64>(low);
            for (SizeType index = 0; index < count; ++index)
            {
                if (span <= 0.0)
                {
                    destination[index] = 0.0f;
                    continue;
                }
                const Float64 ratio = (static_cast<Float64>(source[index]) - low) / span;
                destination[index] = static_cast<Float32>(ratio < 0.0 ? 0.0 : (ratio > 1.0 ? 1.0
                                                                                             : ratio));
            }
            return count;
        }
        /// <summary>自动求区间后归一化到 0..1。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Normalize(Float32* destination, const Float32* source,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            Float32 lowest = 0;
            Float32 highest = 0;
            FindRange(source, count, lowest, highest);
            return Apply(destination, source, count, lowest, highest);
        }
    };
}
#endif  // ASL_ALGORITHMS_CONTRASTSTRETCH_H
