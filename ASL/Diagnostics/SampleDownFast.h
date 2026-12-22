// ASL/Diagnostics/SampleDownFast.h
// 等间隔抽样
#ifndef ASL_DIAGNOSTICS_SAMPLEDOWNFAST_H
#define ASL_DIAGNOSTICS_SAMPLEDOWNFAST_H
#include "../Core/Types.h"
namespace ASL::Diagnostics
{
    /// <summary>等间隔抽样（保留首尾）。</summary>
    /// <remarks>
    /// 指标序列降采样时最关心趋势与端点；这里用定点步长
    /// （累加而不是每步乘法）选出近似等距的下标，并保证最后一个样本入选。
    /// </remarks>
    class SampleDownFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SampleDownFast() = delete;
        /// <summary>抽样到输出数组。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入的样本数。</returns>
        static SizeType Sample(const Int32* values, SizeType count, Int32* output,
                               SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr || count == 0 || capacity == 0) { return 0; }
            if (count <= capacity)
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = values[i]; }
                return count;
            }
            SizeType written = 0;
            SizeType index = 0;
            for (SizeType i = 0; i < capacity; ++i)
            {
                output[written++] = values[index];
                index += count / capacity;
                if (index >= count) { index = count - 1; }
            }
            output[capacity - 1] = values[count - 1];
            return written;
        }
        /// <summary>取指定比例的抽样下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="sampleCount">希望样本数。</param>
        /// <param name="index">第 index 个样本的原始下标。</param>
        /// <returns>调整后的样本数。</returns>
        [[nodiscard]] static SizeType SourceIndex(SizeType count, SizeType sampleCount,
                                                  SizeType index) noexcept
        {
            if (count == 0 || sampleCount == 0) { return 0; }
            if (sampleCount >= count) { return index < count ? index : count - 1; }
            const SizeType step = count / sampleCount;
            SizeType source = index * step;
            if (source >= count) { source = count - 1; }
            return source;
        }
        /// <summary>计算平均值（抽样后比较趋势时使用）。</summary>
        /// <param name="values">序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平均值；空序列返回 0。</returns>
        [[nodiscard]] static double Mean(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i) { sum += static_cast<double>(values[i]); }
            return sum / static_cast<double>(count);
        }
    };
}
#endif  // ASL_DIAGNOSTICS_SAMPLEDOWNFAST_H
