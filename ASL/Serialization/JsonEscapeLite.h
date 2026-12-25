// ASL/Serialization/JsonEscapeLite.h
// JSON 字符串转义
#ifndef ASL_SERIALIZATION_JSONESCAPELITE_H
#define ASL_SERIALIZATION_JSONESCAPELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON 字符串转义。</summary>
    class JsonEscapeLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonEscapeLite() = delete;
        /// <summary>转义双引号、反斜杠与控制字符为标准 JSON 字符串文本（不含外侧引号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>转义后的文本。</returns>
        [[nodiscard]] static String Apply(StringView text) noexcept
        {
                String result;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char ch = text[i];
                    if (ch == '"' || ch == '\\') { result.PushBack('\\'); result.PushBack(ch); }
                    else if (ch == '\n') { result.Append(StringView("\\n")); }
                    else if (ch == '\r') { result.Append(StringView("\\r")); }
                    else if (ch == '\t') { result.Append(StringView("\\t")); }
                    else { result.PushBack(ch); }
                }
                return result;
        }
        /// <summary>计算转义后长度（不构造结果）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>转义后字符数。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text) noexcept
        {
                SizeType total = 0;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char ch = text[i];
                    total += (ch == '"' || ch == '\\' || ch == '\n' || ch == '\r' || ch == '\t') ? 2 : 1;
                }
                return total;
        }
        /// <summary>判定文本是否含需要转义的字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>需要转义返回 true。</returns>
        [[nodiscard]] static bool NeedsEscape(StringView text) noexcept
        {
            return EscapedLength(text) != text.Length();
        }
        /// <summary>转义并包裹外侧双引号。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>完整 JSON 字符串字面量。</returns>
        [[nodiscard]] static String Quote(StringView text) noexcept
        {
                String result("\"");
                result.Append(Apply(text));
                result.PushBack('"');
                return result;
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONESCAPELITE_H
