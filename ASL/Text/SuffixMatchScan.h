// ASL/Text/SuffixMatchScan.h
// 公共后缀与后缀匹配
#ifndef ASL_TEXT_SUFFIXMATCHSCAN_H
#define ASL_TEXT_SUFFIXMATCHSCAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>公共后缀长度与后缀判定。</summary>
    /// <remarks>
    /// 从尾部反向比较，长度差决定上限；用于扩展名、版本号与路径后缀的快速比对。
    /// </remarks>
    class SuffixMatchScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SuffixMatchScan() = delete;
        /// <summary>求两个文本的公共后缀长度。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>公共后缀字节数。</returns>
        [[nodiscard]] static SizeType Length(StringView left, StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length() ? left.Length() : right.Length();
            SizeType matched = 0;
            while (matched < limit
                   && left.Data()[left.Length() - 1 - matched]
                       == right.Data()[right.Length() - 1 - matched])
            {
                ++matched;
            }
            return matched;
        }
        /// <summary>判断文本是否以给定后缀结尾（大小写不敏感）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="suffix">后缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool EndsWithIgnoreCase(StringView text, StringView suffix) noexcept
        {
            if (suffix.Length() > text.Length()) { return false; }
            const SizeType offset = text.Length() - suffix.Length();
            const SizeType suffixLength = suffix.Length();
            for (SizeType i = 0; i < suffixLength; ++i)
            {
                char a = text.Data()[offset + i];
                char b = suffix.Data()[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>判断文本是否以给定集合中任一后缀结尾。</summary>
        /// <param name="text">文本。</param>
        /// <param name="suffixes">后缀数组。</param>
        /// <param name="count">后缀个数。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool EndsWithAny(StringView text, const StringView* suffixes,
                                              SizeType count) noexcept
        {
            if (suffixes == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (text.EndsWith(suffixes[i])) { return true; }
            }
            return false;
        }
        /// <summary>取最后一个分隔符之后的视图。</summary>
        /// <param name="text">文本。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>最后一段视图（无分隔符时为原文）。</returns>
        [[nodiscard]] static StringView LastSegment(StringView text, char separator) noexcept
        {
            SizeType index = text.Length();
            while (index > 0)
            {
                if (text.Data()[index - 1] == separator)
                {
                    return text.SubString(index);
                }
                --index;
            }
            return text;
        }
    };
}
#endif  // ASL_TEXT_SUFFIXMATCHSCAN_H
