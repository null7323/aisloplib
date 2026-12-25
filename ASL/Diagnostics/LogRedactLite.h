// ASL/Diagnostics/LogRedactLite.h
// 日志敏感字段遮蔽
#ifndef ASL_DIAGNOSTICS_LOGREDACTLITE_H
#define ASL_DIAGNOSTICS_LOGREDACTLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志敏感字段遮蔽。</summary>
    class LogRedactLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogRedactLite() = delete;
        /// <summary>把文本中所有出现的敏感串替换为等长遮蔽字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="secret">敏感串。</param>
        /// <param name="mask">遮蔽字符。</param>
        /// <returns>脱敏后的文本。</returns>
        [[nodiscard]] static String Apply(StringView text, StringView secret, char mask) noexcept
        {
                if (secret.IsEmpty()) { return String(text); }
                String result;
                SizeType pos = 0;
                while (pos < text.Length())
                {
                    const SizeType found = text.SubView(pos).IndexOf(secret);
                    if (found == StringView::NPos) { result.Append(text.SubView(pos)); break; }
                    result.Append(text.SubView(pos, found));
                    for (SizeType k = 0; k < secret.Length(); ++k) { result.PushBack(mask); }
                    pos += found + secret.Length();
                }
                return result;
        }
        /// <summary>判定文本是否包含敏感串。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="secret">敏感串。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(StringView text, StringView secret) noexcept
        {
            return !secret.IsEmpty() && text.Contains(secret);
        }
        /// <summary>统计敏感串非重叠出现次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="secret">敏感串。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType Occurrences(StringView text, StringView secret) noexcept
        {
                if (secret.IsEmpty()) { return 0; }
                SizeType count = 0, pos = 0;
                while (true)
                {
                    const SizeType found = text.SubView(pos).IndexOf(secret);
                    if (found == StringView::NPos) { break; }
                    ++count;
                    pos += found + secret.Length();
                }
                return count;
        }
        /// <summary>仅保留前 visible 个字符，其余以 mask 遮蔽。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="visible">可见字符数。</param>
        /// <param name="mask">遮蔽字符。</param>
        /// <returns>遮蔽结果。</returns>
        [[nodiscard]] static String MaskTail(StringView text, SizeType visible, char mask) noexcept
        {
                String result(text.SubView(0, visible < text.Length() ? visible : text.Length()));
                for (SizeType i = visible; i < text.Length(); ++i) { result.PushBack(mask); }
                return result;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGREDACTLITE_H
