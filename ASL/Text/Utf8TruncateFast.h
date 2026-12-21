// ============================================================================
//  ASL/Text/Utf8TruncateFast.h
//  UTF-8 安全截断：按码点边界取前缀，支持省略后缀与码点计数
// ============================================================================
#ifndef ASL_TEXT_UTF8TRUNCATEFAST_H
#define ASL_TEXT_UTF8TRUNCATEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-8 码点边界截断与计数工具。</summary>
    class Utf8TruncateFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8TruncateFast() = delete;

        /// <summary>按首字节推断 UTF-8 序列长度。</summary>
        /// <param name="lead">首字节。</param>
        /// <returns>1..4；非法前导字节返回 1。</returns>
        [[nodiscard]] static SizeType SequenceLength(UInt8 lead) noexcept
        {
            if (lead < 0x80u) { return 1; }
            if ((lead & 0xE0u) == 0xC0u) { return 2; }
            if ((lead & 0xF0u) == 0xE0u) { return 3; }
            if ((lead & 0xF8u) == 0xF0u) { return 4; }
            return 1;
        }

        /// <summary>返回不超过 maxBytes 的最长完整码点前缀字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxBytes">最大字节数。</param>
        /// <returns>前缀字节数（0..text.Length()）。</returns>
        [[nodiscard]] static SizeType PrefixBytes(StringView text,
                                                   SizeType maxBytes) noexcept
        {
            const SizeType length = text.Length();
            if (maxBytes >= length) { return length; }
            SizeType position = 0;
            while (position < length)
            {
                const SizeType step = EffectiveLength(text, position);
                if (position + step > maxBytes) { break; }
                position += step;
            }
            return position;
        }

        /// <summary>统计合法码点数（非法字节按单字节计）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>码点数。</returns>
        [[nodiscard]] static SizeType CodePointCount(StringView text) noexcept
        {
            SizeType position = 0;
            SizeType count = 0;
            while (position < text.Length())
            {
                position += EffectiveLength(text, position);
                ++count;
            }
            return count;
        }

        /// <summary>按最大字节数截断并在末尾追加后缀（如 "..."）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxBytes">输出最大字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="suffix">省略后缀；长度超过 maxBytes 时不追加。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Truncate(StringView text, SizeType maxBytes,
                                                String& output,
                                                StringView suffix = StringView())
        {
            output.Clear();
            if (text.Length() <= maxBytes)
            {
                for (SizeType index = 0; index < text.Length(); ++index)
                {
                    output.PushBack(text[index]);
                }
                return output.Length();
            }
            const bool appendSuffix = suffix.Length() <= maxBytes;
            const SizeType budget = appendSuffix ? maxBytes - suffix.Length() : 0;
            const SizeType prefix = PrefixBytes(text, budget);
            for (SizeType index = 0; index < prefix; ++index)
            {
                output.PushBack(text[index]);
            }
            if (appendSuffix)
            {
                for (SizeType index = 0; index < suffix.Length(); ++index)
                {
                    output.PushBack(suffix[index]);
                }
            }
            return output.Length();
        }

    private:
        /// <summary>计算位置处实际应前进的字节数（非法或残缺序列按 1 字节）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">当前位置。</param>
        /// <returns>1..4。</returns>
        [[nodiscard]] static SizeType EffectiveLength(StringView text,
                                                       SizeType position) noexcept
        {
            const unsigned char lead = static_cast<unsigned char>(text[position]);
            const SizeType expected = SequenceLength(lead);
            if (expected == 1) { return 1; }
            if (position + expected > text.Length()) { return 1; }
            for (SizeType offset = 1; offset < expected; ++offset)
            {
                const unsigned char next =
                    static_cast<unsigned char>(text[position + offset]);
                if ((next & 0xC0u) != 0x80u) { return 1; }
            }
            return expected;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_UTF8TRUNCATEFAST_H
