// ASL/Text/DelimiterScan.h
// 零拷贝分隔符切分
#ifndef ASL_TEXT_DELIMITERSCAN_H
#define ASL_TEXT_DELIMITERSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>按单字节分隔符切分并输出偏移（零拷贝）。</summary>
    /// <remarks>
    /// 输出的是 (起始偏移, 长度) 而不是子串，调用方按需切片；
    /// 这样切分阶段完全不分配，适合先计数再取用的大文本。
    /// </remarks>
    class DelimiterScan final
    {
    public:
        /// <summary>片段位置。</summary>
        struct Span
        {
            /// <summary>片段起始偏移。</summary>
            SizeType Offset = 0;
            /// <summary>片段长度。</summary>
            SizeType Length = 0;
        };
        /// <summary>静态类，禁止实例化。</summary>
        DelimiterScan() = delete;
        /// <summary>统计片段个数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <param name="keepEmpty">是否把空片段计入。</param>
        /// <returns>片段个数。</returns>
        [[nodiscard]] static SizeType Count(const char* text, SizeType length, char delimiter,
                                            bool keepEmpty) noexcept
        {
            if (text == nullptr || length == 0) { return 0; }
            SizeType total = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= length; ++i)
            {
                const bool atEnd = i == length;
                if (!atEnd && text[i] != delimiter) { continue; }
                if (keepEmpty || i > start) { ++total; }
                start = i + 1;
            }
            return total;
        }
        /// <summary>切分并把片段偏移写入调用方数组。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <param name="spans">输出数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="keepEmpty">是否保留空片段。</param>
        /// <returns>实际写入的片段个数。</returns>
        static SizeType Split(const char* text, SizeType length, char delimiter, Span* spans,
                              SizeType capacity, bool keepEmpty) noexcept
        {
            if (text == nullptr || spans == nullptr || capacity == 0) { return 0; }
            SizeType total = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= length; ++i)
            {
                const bool atEnd = i == length;
                if (!atEnd && text[i] != delimiter) { continue; }
                if (keepEmpty || i > start)
                {
                    if (total >= capacity) { return total; }
                    spans[total].Offset = start;
                    spans[total].Length = i - start;
                    ++total;
                }
                start = i + 1;
            }
            return total;
        }
    };
}
#endif  // ASL_TEXT_DELIMITERSCAN_H
