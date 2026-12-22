// ASL/Algorithms/HistogramCdfFast.h
// 直方图累积分布与直方图均衡映射
#ifndef ASL_ALGORITHMS_HISTOGRAMCDFFAST_H
#define ASL_ALGORITHMS_HISTOGRAMCDFFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>8 位直方图的累积分布与均衡查找表。</summary>
    /// <remarks>
    /// 三个步骤都以调用方提供的 256 槽数组为输入输出，本类不持有状态也不分配；
    /// 累积分布采用含当前槽的前缀和，因此最后一项等于总样本数。
    /// </remarks>
    class HistogramCdfFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramCdfFast() = delete;
        /// <summary>统计直方图（先清零 256 槽）。</summary>
        /// <param name="values">8 位样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="histogram">256 槽直方图输出。</param>
        /// <returns>统计的样本个数。</returns>
        static SizeType Build(const Byte* values, SizeType count, UInt32* histogram) noexcept
        {
            if (histogram == nullptr) { return 0; }
            for (SizeType bin = 0; bin < 256; ++bin) { histogram[bin] = 0; }
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { ++histogram[values[index]]; }
            return count;
        }
        /// <summary>由直方图求累积分布。</summary>
        /// <param name="histogram">256 槽直方图。</param>
        /// <param name="cdf">256 槽累积分布输出。</param>
        /// <returns>累积总量（等于样本总数）。</returns>
        static UInt32 Cdf256(const UInt32* histogram, UInt32* cdf) noexcept
        {
            if (cdf == nullptr) { return 0; }
            if (histogram == nullptr)
            {
                for (SizeType bin = 0; bin < 256; ++bin) { cdf[bin] = 0; }
                return 0;
            }
            UInt32 running = 0;
            for (SizeType bin = 0; bin < 256; ++bin)
            {
                running += histogram[bin];
                cdf[bin] = running;
            }
            return running;
        }
        /// <summary>由累积分布生成均衡查找表。</summary>
        /// <param name="cdf">256 槽累积分布。</param>
        /// <param name="total">累积总量，为 0 时输出全 0 表。</param>
        /// <param name="map">256 槽查找表输出。</param>
        /// <returns>写入的槽数。</returns>
        static SizeType EqualizeMap(const UInt32* cdf, UInt32 total, Byte* map) noexcept
        {
            if (map == nullptr) { return 0; }
            if (cdf == nullptr || total == 0)
            {
                for (SizeType bin = 0; bin < 256; ++bin) { map[bin] = 0; }
                return 0;
            }
            for (SizeType bin = 0; bin < 256; ++bin)
            {
                const UInt64 scaled = static_cast<UInt64>(cdf[bin]) * 255u + total / 2u;
                const UInt64 level = scaled / total;
                map[bin] = static_cast<Byte>(level > 255u ? 255u : level);
            }
            return 256;
        }
    };
}
#endif  // ASL_ALGORITHMS_HISTOGRAMCDFFAST_H
