// ASL/Collections/ByteHistogramKernels.h
// 字节频次统计内核
#ifndef ASL_COLLECTIONS_BYTEHISTOGRAMKERNELS_H
#define ASL_COLLECTIONS_BYTEHISTOGRAMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>字节频次统计内核工具。</summary>
    class ByteHistogramKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteHistogramKernels() = delete;
        /// <summary>统计 256 个字节值的出现次数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="counts">长度 256 的计数数组（先清零）。</param>
        /// <returns>统计的字节总数。</returns>
        static SizeType Build(const UInt8* data, SizeType length, UInt32* counts) noexcept
        {
            if (counts == nullptr) { return 0; }
            for (SizeType i = 0; i < 256; ++i) { counts[i] = 0; }
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { ++counts[data[i]]; }
            return length;
        }
        /// <summary>找出出现次数最多的字节（并列取最小值）。</summary>
        /// <param name="counts">256 项计数数组。</param>
        /// <param name="byte">输出字节值。</param>
        /// <returns>存在计数大于 0 的字节返回 true。</returns>
        [[nodiscard]] static bool MostFrequent(const UInt32* counts, UInt8& byte) noexcept
        {
            if (counts == nullptr) { return false; }
            UInt32 best = 0;
            UInt8 chosen = 0;
            bool found = false;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (counts[i] > best)
                {
                    best = counts[i];
                    chosen = static_cast<UInt8>(i);
                    found = true;
                }
            }
            if (found) { byte = chosen; }
            return found;
        }
        /// <summary>找出首个未出现的字节值。</summary>
        /// <param name="counts">256 项计数数组。</param>
        /// <param name="byte">输出字节值。</param>
        /// <returns>存在未出现字节返回 true。</returns>
        [[nodiscard]] static bool Missing(const UInt32* counts, UInt8& byte) noexcept
        {
            if (counts == nullptr) { return false; }
            for (SizeType i = 0; i < 256; ++i)
            {
                if (counts[i] == 0) { byte = static_cast<UInt8>(i); return true; }
            }
            return false;
        }
        /// <summary>计算包含式前缀计数。</summary>
        /// <param name="counts">256 项计数数组。</param>
        /// <param name="output">输出长度 256 的前缀和数组。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType PrefixCounts(const UInt32* counts, UInt32* output) noexcept
        {
            if (counts == nullptr || output == nullptr) { return 0; }
            UInt32 running = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                running += counts[i];
                output[i] = running;
            }
            return 256;
        }
        /// <summary>统计指定字节出现次数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountByte(const UInt8* data, SizeType length, UInt8 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i) { if (data[i] == value) { ++total; } }
            return total;
        }
    };
}
#endif  // ASL_COLLECTIONS_BYTEHISTOGRAMKERNELS_H
