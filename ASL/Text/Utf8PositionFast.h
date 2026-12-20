// ============================================================================
//  ASL/Text/Utf8PositionFast.h
//  UTF-8 码位定位与按码位切片：只数前导字节，零分配遍历
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  编辑器光标、日志截断与摘要生成常需要按"第 n 个字符"定位 UTF-8 字节
//  偏移。逐次解码并校验整个序列成本偏高；合法 UTF-8 中每个码位恰有一个
//  非续字节（高两位不为 10），本文件据此单遍计数码位、按索引换算字节
//  偏移，并在偏移未知时通过 Next 游标增量推进。
// ============================================================================
#ifndef ASL_TEXT_UTF8POSITIONFAST_H
#define ASL_TEXT_UTF8POSITIONFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-8 码位计数、偏移换算与切片工具。</summary>
    class Utf8PositionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8PositionFast() = delete;

        /// <summary>统计文本中的 UTF-8 码位数。</summary>
        /// <param name="text">输入文本（预期为合法 UTF-8）。</param>
        /// <returns>码位数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountCodePoints(StringView text) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if ((static_cast<unsigned char>(text[i]) & 0xC0u) != 0x80u) { ++count; }
            }
            return count;
        }

        /// <summary>返回第 index 个码位对应的字节偏移（超出时钳制到文本长度）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">码位下标，从 0 开始。</param>
        /// <returns>字节偏移；index 大于等于码位数时返回 text.Length()。</returns>
        [[nodiscard]] static SizeType ByteOffsetOfCodePoint(StringView text,
                                                              SizeType index) noexcept
        {
            SizeType current = 0;
            SizeType offset = 0;
            const SizeType length = text.Length();
            while (offset < length && current < index)
            {
                ++offset;
                while (offset < length &&
                       (static_cast<unsigned char>(text[offset]) & 0xC0u) == 0x80u)
                {
                    ++offset;
                }
                ++current;
            }
            return offset;
        }

        /// <summary>按码位下标截取子视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始码位下标，超出时返回空视图。</param>
        /// <param name="count">最多包含的码位数。</param>
        /// <returns>对应字节区间视图。</returns>
        [[nodiscard]] static StringView SliceByCodePoint(StringView text,
                                                           SizeType start,
                                                           SizeType count) noexcept
        {
            if (count == 0) { return StringView(); }
            const SizeType begin = ByteOffsetOfCodePoint(text, start);
            if (begin >= text.Length()) { return StringView(); }
            const SizeType end = ByteOffsetOfCodePoint(text, start + count);
            return text.SubView(begin, end - begin);
        }

        /// <summary>从字节偏移解码下一个 UTF-8 码位。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">读写字节偏移，成功时推进到下一码位。</param>
        /// <param name="codePoint">成功时写入解码出的码位值。</param>
        /// <returns>存在下一码位返回 true；到达末尾返回 false 且 offset 不变。</returns>
        [[nodiscard]] static bool NextCodePoint(StringView text, SizeType& offset,
                                                  UInt32& codePoint) noexcept
        {
            if (offset >= text.Length()) { return false; }
            const unsigned char lead = static_cast<unsigned char>(text[offset]);
            SizeType width = 1;
            UInt32 value = lead;
            if ((lead & 0xE0u) == 0xC0u)
            {
                width = 2;
                value = lead & 0x1Fu;
            }
            else if ((lead & 0xF0u) == 0xE0u)
            {
                width = 3;
                value = lead & 0x0Fu;
            }
            else if ((lead & 0xF8u) == 0xF0u)
            {
                width = 4;
                value = lead & 0x07u;
            }
            else if ((lead & 0xC0u) == 0x80u || lead >= 0x80u)
            {
                codePoint = 0xFFFDu;
                ++offset;
                return true;
            }
            if (offset + width > text.Length())
            {
                codePoint = 0xFFFDu;
                ++offset;
                return true;
            }
            for (SizeType i = 1; i < width; ++i)
            {
                const unsigned char next = static_cast<unsigned char>(text[offset + i]);
                if ((next & 0xC0u) != 0x80u)
                {
                    codePoint = 0xFFFDu;
                    ++offset;
                    return true;
                }
                value = (value << 6) | (next & 0x3Fu);
            }
            codePoint = value;
            offset += width;
            return true;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_UTF8POSITIONFAST_H
