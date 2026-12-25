// ASL/Text/UnderscoreTokenSplit.h
// 按下划线切分与归一化词元
#ifndef ASL_TEXT_UNDERSCORETOKENSPLIT_H
#define ASL_TEXT_UNDERSCORETOKENSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>按下划线切分与归一化词元。</summary>
    class UnderscoreTokenSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UnderscoreTokenSplit() = delete;
        /// <summary>按分隔符切分并返回非空词元视图列表（零拷贝）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>词元视图列表。</returns>
        [[nodiscard]] static Collections::List<StringView> Split(StringView text) noexcept
        {
                Collections::List<StringView> parts;
                SizeType start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != '_') { continue; }
                    if (i > start) { parts.PushBack(text.SubView(start, i - start)); }
                    start = i + 1;
                }
                return parts;
        }
        /// <summary>统计按分隔符切分后的非空词元个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>词元个数。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            return Split(text).Count();
        }
        /// <summary>取首个非空词元；没有时返回空视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首个词元视图。</returns>
        [[nodiscard]] static StringView First(StringView text) noexcept
        {
            const auto parts = Split(text); return parts.IsEmpty() ? StringView() : parts[0];
        }
        /// <summary>取最长的非空词元；长度相同时取最早出现者。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长词元视图。</returns>
        [[nodiscard]] static StringView Longest(StringView text) noexcept
        {
                const auto parts = Split(text);
                StringView best;
                for (SizeType i = 0; i < parts.Count(); ++i)
                {
                    if (parts[i].Length() > best.Length()) { best = parts[i]; }
                }
                return best;
        }
        /// <summary>把词元用指定连接符重新拼接。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="joiner">连接字符。</param>
        /// <returns>拼接后的新字符串。</returns>
        static String Normalize(StringView text, char joiner) noexcept
        {
                const auto parts = Split(text);
                String result;
                for (SizeType i = 0; i < parts.Count(); ++i)
                {
                    if (i != 0) { result.PushBack(joiner); }
                    result.Append(parts[i]);
                }
                return result;
        }
    };
}
#endif  // ASL_TEXT_UNDERSCORETOKENSPLIT_H
