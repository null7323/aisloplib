// ============================================================================
//  ASL/Text/AffixFast.h
//  前后缀判定与公共首尾快速路径：长度先行比较 + ASCII 忽略大小写匹配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  路径前缀、扩展名、协议头与按后缀分派都需要高频做前后缀检查。反复构造
//  子串再比较会产生分配；本文件直接在视图上比较长度与字节，并提供最长
//  公共前缀/后缀长度、剥离前缀/后缀的零拷贝视图，全部无分配。
// ============================================================================
#ifndef ASL_TEXT_AFFIXFAST_H
#define ASL_TEXT_AFFIXFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>字符串前后缀判定与剥离工具。</summary>
    class AffixFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AffixFast() = delete;

        /// <summary>判断文本是否以指定前缀开头（区分大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>以 prefix 开头返回 true；空前缀恒为 true。</returns>
        [[nodiscard]] static bool StartsWith(StringView text, StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            for (SizeType i = 0; i < prefix.Length(); ++i)
            {
                if (text[i] != prefix[i]) { return false; }
            }
            return true;
        }

        /// <summary>判断文本是否以指定后缀结尾（区分大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="suffix">后缀。</param>
        /// <returns>以 suffix 结尾返回 true；空后缀恒为 true。</returns>
        [[nodiscard]] static bool EndsWith(StringView text, StringView suffix) noexcept
        {
            if (suffix.Length() > text.Length()) { return false; }
            const SizeType offset = text.Length() - suffix.Length();
            for (SizeType i = 0; i < suffix.Length(); ++i)
            {
                if (text[offset + i] != suffix[i]) { return false; }
            }
            return true;
        }

        /// <summary>判断文本是否以指定前缀开头（ASCII 忽略大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>忽略 ASCII 大小写后匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(StringView text,
                                                        StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            for (SizeType i = 0; i < prefix.Length(); ++i)
            {
                if (LowerByte(text[i]) != LowerByte(prefix[i])) { return false; }
            }
            return true;
        }

        /// <summary>判断文本是否以指定后缀结尾（ASCII 忽略大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="suffix">后缀。</param>
        /// <returns>忽略 ASCII 大小写后匹配返回 true。</returns>
        [[nodiscard]] static bool EndsWithIgnoreCase(StringView text,
                                                      StringView suffix) noexcept
        {
            if (suffix.Length() > text.Length()) { return false; }
            const SizeType offset = text.Length() - suffix.Length();
            for (SizeType i = 0; i < suffix.Length(); ++i)
            {
                if (LowerByte(text[offset + i]) != LowerByte(suffix[i])) { return false; }
            }
            return true;
        }

        /// <summary>计算两个视图从首部开始的最长公共字节数。</summary>
        /// <param name="left">第一个视图。</param>
        /// <param name="right">第二个视图。</param>
        /// <returns>公共前缀长度。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(StringView left,
                                                          StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            SizeType i = 0;
            while (i < limit && left[i] == right[i]) { ++i; }
            return i;
        }

        /// <summary>计算两个视图从尾部开始的最长公共字节数。</summary>
        /// <param name="left">第一个视图。</param>
        /// <param name="right">第二个视图。</param>
        /// <returns>公共后缀长度。</returns>
        [[nodiscard]] static SizeType CommonSuffixLength(StringView left,
                                                          StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            SizeType i = 0;
            while (i < limit &&
                   left[left.Length() - 1 - i] == right[right.Length() - 1 - i])
            {
                ++i;
            }
            return i;
        }

        /// <summary>若文本以指定前缀开头则返回去掉前缀的视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">待剥离前缀。</param>
        /// <returns>剥离后的视图；不匹配时原样返回。</returns>
        [[nodiscard]] static StringView StripPrefix(StringView text,
                                                     StringView prefix) noexcept
        {
            if (!StartsWith(text, prefix)) { return text; }
            return StringView(text.Data() + prefix.Length(),
                              text.Length() - prefix.Length());
        }

        /// <summary>若文本以指定后缀结尾则返回去掉后缀的视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="suffix">待剥离后缀。</param>
        /// <returns>剥离后的视图；不匹配时原样返回。</returns>
        [[nodiscard]] static StringView StripSuffix(StringView text,
                                                     StringView suffix) noexcept
        {
            if (!EndsWith(text, suffix)) { return text; }
            return StringView(text.Data(), text.Length() - suffix.Length());
        }

    private:
        [[nodiscard]] static char LowerByte(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + ('a' - 'A')) : ch;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_AFFIXFAST_H
