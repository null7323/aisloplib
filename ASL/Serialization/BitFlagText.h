// ============================================================================
//  ASL/Serialization/BitFlagText.h
//  位标志名称列表编解码（名称表下标对应位号，'|' 分隔）
// ============================================================================
#ifndef ASL_SERIALIZATION_BITFLAGTEXT_H
#define ASL_SERIALIZATION_BITFLAGTEXT_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>位标志名称集合的文本编解码。</summary>
    class BitFlagText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitFlagText() = delete;

        /// <summary>把标志位编码为名称列表。</summary>
        /// <param name="flags">位集合。</param>
        /// <param name="names">名称表，最多 64 项。</param>
        /// <param name="count">名称数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数；无置位返回 0。</returns>
        static SizeType Encode(UInt64 flags, const StringView* names, SizeType count,
                               String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (names == nullptr) { return 0; }
            for (SizeType index = 0; index < count && index < 64; ++index)
            {
                if (((flags >> index) & 1ull) == 0) { continue; }
                if (!output.IsEmpty()) { output.PushBack('|'); }
                const StringView name = names[index];
                for (SizeType i = 0; i < name.Length(); ++i) { output.PushBack(name[i]); }
            }
            return output.Length();
        }

        /// <summary>解析名称列表为标志位，未知名称返回 false。</summary>
        /// <param name="text">名称文本，逗号或竖线分隔，允许空白。</param>
        /// <param name="names">名称表。</param>
        /// <param name="count">名称数量。</param>
        /// <param name="flags">输出位集合（先清零）。</param>
        /// <returns>全部名称合法返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, const StringView* names,
                                         SizeType count, UInt64& flags)
        {
            flags = 0;
            if (names == nullptr) { return false; }
            SizeType position = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                SizeType end = position;
                while (end < text.Length() && text[end] != '|' && text[end] != ',') { ++end; }
                StringView token = Trim(text.SubString(position, end - position));
                position = end < text.Length() ? end + 1 : end;
                if (token.IsEmpty()) { continue; }
                bool matched = false;
                for (SizeType index = 0; index < count && index < 64; ++index)
                {
                    if (EqualsIgnoreCase(token, names[index]))
                    {
                        flags |= (1ull << index);
                        matched = true;
                        break;
                    }
                }
                if (!matched) { return false; }
            }
            return true;
        }

    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_BITFLAGTEXT_H
