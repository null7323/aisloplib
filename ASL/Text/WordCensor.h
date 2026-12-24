// ASL/Text/WordCensor.h
// 禁用词屏蔽工具
#ifndef ASL_TEXT_WORDCENSOR_H
#define ASL_TEXT_WORDCENSOR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>禁用词屏蔽工具工具。</summary>
    class WordCensor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordCensor() = delete;
        /// <summary>判断单个词是否命中禁用词列表（空白或逗号分隔，忽略大小写）。</summary>
        /// <param name="word">待判定单词。</param>
        /// <param name="banned">禁用词列表。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool IsBanned(StringView word, StringView banned) noexcept
        {
            if (word.IsEmpty()) { return false; }
            SizeType index = 0;
            const SizeType bannedLength = banned.Length();
            while (index < bannedLength)
            {
                while (index < banned.Length() && IsSeparator(banned[index])) { ++index; }
                const SizeType start = index;
                while (index < banned.Length() && !IsSeparator(banned[index])) { ++index; }
                if (index > start && EqualsIgnoreCase(word, banned.SubView(start, index - start)))
                {
                    return true;
                }
            }
            return false;
        }
        /// <summary>对文本中命中的词按相同长度替换为掩码字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="banned">禁用词列表。</param>
        /// <param name="mask">掩码字符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, StringView banned, char mask, String& output)
        {
            output.Clear();
            output.Reserve(banned.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                if (!IsWordChar(text[index]))
                {
                    output.PushBack(text[index++]);
                    continue;
                }
                const SizeType start = index;
                while (index < text.Length() && IsWordChar(text[index])) { ++index; }
                const StringView word = text.SubView(start, index - start);
                if (IsBanned(word, banned))
                {
                    for (SizeType k = 0; k < word.Length(); ++k) { output.PushBack(mask); }
                }
                else
                {
                    for (SizeType k = 0; k < word.Length(); ++k) { output.PushBack(word[k]); }
                }
            }
            return output.Length();
        }
        /// <summary>统计数据中命中禁用词的次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="banned">禁用词列表。</param>
        /// <returns>命中次数。</returns>
        [[nodiscard]] static SizeType CountBanned(StringView text, StringView banned) noexcept
        {
            SizeType total = 0, index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                if (!IsWordChar(text[index])) { ++index; continue; }
                const SizeType start = index;
                while (index < text.Length() && IsWordChar(text[index])) { ++index; }
                if (IsBanned(text.SubView(start, index - start), banned)) { ++total; }
            }
            return total;
        }
        /// <summary>判断文本中是否存在命中禁用词的单词。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="banned">禁用词列表。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool ContainsBanned(StringView text, StringView banned) noexcept
        {
            return CountBanned(text, banned) > 0;
        }
    private:
        /// <summary>是否为 ASCII 字母数字或下划线。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>单词字符返回 true。</returns>
        [[nodiscard]] static bool IsWordChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9') || ch == '_';
        }
        /// <summary>是否为禁用词列表分隔符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>分隔符返回 true。</returns>
        [[nodiscard]] static bool IsSeparator(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == ',' || ch == ';';
        }
        /// <summary>忽略 ASCII 大小写比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_WORDCENSOR_H
