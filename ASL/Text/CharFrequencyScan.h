// ASL/Text/CharFrequencyScan.h
// 字节频次直方图
#ifndef ASL_TEXT_CHARFREQUENCYSCAN_H
#define ASL_TEXT_CHARFREQUENCYSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>256 桶字节频次统计。</summary>
    /// <remarks>
    /// 桶数组由调用方提供（通常放在栈上，2KB），单遍累加；
    /// 最高频、不同字节数、熵估算都由同一份桶推出，不必重扫文本。
    /// </remarks>
    class CharFrequencyScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CharFrequencyScan() = delete;
        /// <summary>统计字节频次。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="buckets">输出 256 个桶（会被清零）。</param>
        /// <returns>统计的字节数。</returns>
        static SizeType Histogram(const char* text, SizeType length, SizeType* buckets) noexcept
        {
            if (buckets == nullptr) { return 0; }
            for (SizeType i = 0; i < 256; ++i) { buckets[i] = 0; }
            if (text == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                ++buckets[static_cast<Byte>(text[i])];
            }
            return length;
        }
        /// <summary>取出现最多的字节。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <param name="count">输出出现次数。</param>
        /// <returns>字节值；并列时取较小值。</returns>
        [[nodiscard]] static Byte MostFrequent(const SizeType* buckets, SizeType& count) noexcept
        {
            count = 0;
            Byte best = 0;
            if (buckets == nullptr) { return best; }
            for (SizeType i = 0; i < 256; ++i)
            {
                if (buckets[i] > count)
                {
                    count = buckets[i];
                    best = static_cast<Byte>(i);
                }
            }
            return best;
        }
        /// <summary>统计不同字节数。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <returns>不同字节个数。</returns>
        [[nodiscard]] static SizeType DistinctCount(const SizeType* buckets) noexcept
        {
            if (buckets == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                total += buckets[i] != 0 ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计某个字节的出现次数。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <param name="value">字节值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountOf(const SizeType* buckets, Byte value) noexcept
        {
            return buckets == nullptr ? 0 : buckets[value];
        }
        /// <summary>统计总样本数。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <returns>总样本数。</returns>
        [[nodiscard]] static SizeType Total(const SizeType* buckets) noexcept
        {
            if (buckets == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < 256; ++i) { total += buckets[i]; }
            return total;
        }
    };
}
#endif  // ASL_TEXT_CHARFREQUENCYSCAN_H
