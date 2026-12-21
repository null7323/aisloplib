// ASL/Data/HistogramBins.h
// 等宽直方图分桶
#ifndef ASL_DATA_HISTOGRAMBINS_H
#define ASL_DATA_HISTOGRAMBINS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>等宽直方图分桶工具。</summary>
    class HistogramBins final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramBins() = delete;
        /// <summary>把闭区间 [minVal, maxVal] 均匀划分为 bins 个桶并统计频数。</summary>
        /// <param name="data">输入整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minVal">统计下界（含）。</param>
        /// <param name="maxVal">统计上界（含）。</param>
        /// <param name="bins">桶数量。</param>
        /// <param name="output">频数数组，长度至少为 bins（先清零）。</param>
        /// <returns>落入区间的元素个数；参数非法返回 0。</returns>
        static SizeType Build(const Int32* data, SizeType count, Int32 minVal, Int32 maxVal,
                              SizeType bins, SizeType* output)
        {
            if (bins == 0 || maxVal < minVal) { return 0; }
            for (SizeType i = 0; i < bins; ++i) { output[i] = 0; }
            const UInt64 span = static_cast<UInt64>(maxVal) - static_cast<UInt64>(minVal) + 1u;
            SizeType used = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 v = data[i];
                if (v < minVal || v > maxVal) { continue; }
                const UInt64 offset = static_cast<UInt64>(v) - static_cast<UInt64>(minVal);
                SizeType bucket = static_cast<SizeType>(offset * bins / span);
                if (bucket >= bins) { bucket = bins - 1; }
                ++output[bucket];
                ++used;
            }
            return used;
        }
    };
}
#endif  // ASL_DATA_HISTOGRAMBINS_H
