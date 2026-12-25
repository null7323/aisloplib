// ASL/Buffers/ByteHistogramLite.h
// 字节直方图统计
#ifndef ASL_BUFFERS_BYTEHISTOGRAMLITE_H
#define ASL_BUFFERS_BYTEHISTOGRAMLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Buffers
{
    /// <summary>字节直方图统计。</summary>
    class ByteHistogramLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteHistogramLite() = delete;
        /// <summary>统计字节频数到 256 项直方图（调用方负责清零）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="histogram">输出直方图。</param>
        /// <returns>无返回值。</returns>
        static void Count(const UInt8* data, SizeType length, SizeType histogram[256]) noexcept
        {
                if (histogram != nullptr)
                {
                    for (SizeType i = 0; i < 256; ++i) { histogram[i] = 0; }
                }
                if (data == nullptr || histogram == nullptr) { return; }
                for (SizeType i = 0; i < length; ++i) { ++histogram[data[i]]; }
        }
        /// <summary>统计不同字节值的个数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>不同字节个数。</returns>
        [[nodiscard]] static SizeType Distinct(const UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                SizeType seen[256] = {};
                SizeType distinct = 0;
                for (SizeType i = 0; i < length; ++i)
                {
                    if (!seen[data[i]]) { seen[data[i]] = 1; ++distinct; }
                }
                return distinct;
        }
        /// <summary>返回出现次数最多的字节；相等时取较小值，空输入返回 0。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>众数字节。</returns>
        [[nodiscard]] static UInt8 MostCommon(const UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                SizeType counts[256] = {};
                for (SizeType i = 0; i < length; ++i) { ++counts[data[i]]; }
                SizeType best = 0;
                for (SizeType i = 1; i < 256; ++i) { if (counts[i] > counts[best]) { best = i; } }
                return static_cast<UInt8>(best);
        }
        /// <summary>统计值为 0 的字节个数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>零字节个数。</returns>
        [[nodiscard]] static SizeType CountZero(const UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr) { return 0; }
                SizeType total = 0;
                for (SizeType i = 0; i < length; ++i) { if (data[i] == 0) { ++total; } }
                return total;
        }
    };
}
#endif  // ASL_BUFFERS_BYTEHISTOGRAMLITE_H
