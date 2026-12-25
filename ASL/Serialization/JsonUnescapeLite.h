// ASL/Serialization/JsonUnescapeLite.h
// JSON 字符串反转义
#ifndef ASL_SERIALIZATION_JSONUNESCAPELITE_H
#define ASL_SERIALIZATION_JSONUNESCAPELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON 字符串反转义。</summary>
    class JsonUnescapeLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonUnescapeLite() = delete;
        /// <summary>反转义常见 JSON 转义序列（不含外侧引号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>反转义后的文本。</returns>
        [[nodiscard]] static String Apply(StringView text) noexcept
        {
                String result;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    if (text[i] != '\\' || i + 1 >= text.Length())
                    {
                        result.PushBack(text[i]);
                        continue;
                    }
                    const char next = text[++i];
                    if (next == 'n') { result.PushBack('\n'); }
                    else if (next == 'r') { result.PushBack('\r'); }
                    else if (next == 't') { result.PushBack('\t'); }
                    else { result.PushBack(next); }
                }
                return result;
        }
        /// <summary>计算反转义后字符数（假定序列合法）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>反转义后长度。</returns>
        [[nodiscard]] static SizeType UnescapedLength(StringView text) noexcept
        {
                SizeType total = 0;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    if (text[i] == '\\' && i + 1 < text.Length())
                    {
                        if (text[i + 1] == 'u') { total += 1; i += 4; }
                        else { total += 1; ++i; }
                    }
                    else { ++total; }
                }
                return total;
        }
        /// <summary>判定文本是否含反斜杠转义。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>包含转义返回 true。</returns>
        [[nodiscard]] static bool HasEscape(StringView text) noexcept
        {
                for (SizeType i = 0; i < text.Length(); ++i) { if (text[i] == '\\') { return true; } }
                return false;
        }
        /// <summary>去掉首尾双引号后反转义。</summary>
        /// <param name="literal">完整 JSON 字符串字面量。</param>
        /// <returns>解码后的文本。</returns>
        [[nodiscard]] static String Unquote(StringView literal) noexcept
        {
                if (literal.Length() >= 2 && literal[0] == '"' && literal[literal.Length() - 1] == '"')
                {
                    return Apply(literal.SubView(1, literal.Length() - 2));
                }
                return Apply(literal);
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONUNESCAPELITE_H
