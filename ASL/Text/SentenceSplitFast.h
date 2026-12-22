// ASL/Text/SentenceSplitFast.h
// 句子切分
#ifndef ASL_TEXT_SENTENCESPLITFAST_H
#define ASL_TEXT_SENTENCESPLITFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>按终止符把文本切分成句子区间。</summary>
    /// <remarks>
    /// 终止符为 '.'、'!'、'?' 三种；区间包含终止符本身，
    /// 但会去掉终止符前后的空白，句首空白不进入区间。
    /// 不追求语言学意义上的正确（不识别缩写与省略号），只保证确定性。
    /// </remarks>
    class SentenceSplitFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SentenceSplitFast() = delete;
        /// <summary>一个句子的字节区间，End 不含。</summary>
        struct Range
        {
            /// <summary>起始偏移（含）。</summary>
            SizeType Begin;
            /// <summary>结束偏移（不含）。</summary>
            SizeType End;
        };
        /// <summary>把文本切分成句子区间。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="ranges">输出区间数组，长度不小于 capacity。</param>
        /// <param name="capacity">输出数组可容纳的区间数。</param>
        /// <returns>写入的句子数，不超过 capacity。</returns>
        static SizeType Split(const Byte* data, SizeType length, Range* ranges, SizeType capacity) noexcept
        {
            if (data == nullptr || ranges == nullptr || capacity == 0) { return 0; }
            SizeType written = 0;
            SizeType index = 0;
            while (index < length && written < capacity)
            {
                while (index < length && IsSeparator(data[index])) { ++index; }
                if (index >= length) { break; }
                const SizeType begin = index;
                SizeType end = length;
                while (index < length)
                {
                    if (IsTerminator(data[index])) { end = ++index; break; }
                    ++index;
                }
                while (end > begin && IsSeparator(data[end - 1])) { --end; }
                ranges[written].Begin = begin;
                ranges[written].End = end;
                ++written;
            }
            return written;
        }
        /// <summary>统计句子数。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>句子数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountSentences(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType sentences = 0;
            bool pending = false;
            for (SizeType index = 0; index < length; ++index)
            {
                const Byte value = data[index];
                if (IsTerminator(value)) { if (pending) { ++sentences; } pending = false; }
                else if (!IsSeparator(value)) { pending = true; }
            }
            return pending ? sentences + 1 : sentences;
        }
        /// <summary>判断字节是否为句子终止符。</summary>
        /// <param name="value">待判断的字节。</param>
        /// <returns>是 '.'、'!' 或 '?' 时返回 true。</returns>
        [[nodiscard]] static bool IsTerminator(Byte value) noexcept
        {
            return value == '.' || value == '!' || value == '?';
        }
    private:
        static bool IsSeparator(Byte value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\n' || value == '\r';
        }
    };
}
#endif  // ASL_TEXT_SENTENCESPLITFAST_H
