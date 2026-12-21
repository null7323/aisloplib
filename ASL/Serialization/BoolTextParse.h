// ASL/Serialization/BoolTextParse.h
// 布尔文本解析
#ifndef ASL_SERIALIZATION_BOOLTEXTPARSE_H
#define ASL_SERIALIZATION_BOOLTEXTPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>布尔文本解析工具。</summary>
    class BoolTextParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoolTextParse() = delete;
        /// <summary>解析常见布尔文本 true/false、1/0、yes/no、on/off，忽略大小写与首尾空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出布尔值。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, bool& value)
        {
            SizeType b = 0, e = text.Length();
            while (b < e && (text[b] == ' ' || text[b] == '\t')) { ++b; }
            while (e > b && (text[e - 1] == ' ' || text[e - 1] == '\t')) { --e; }
            char lower[8] = {};
            const SizeType len = e - b;
            if (len == 0 || len > 5) { return false; }
            for (SizeType i = 0; i < len; ++i)
            {
                const char ch = text[b + i];
                lower[i] = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
            }
            if (Equals(lower, len, "true") || Equals(lower, len, "1") ||
                Equals(lower, len, "yes") || Equals(lower, len, "on"))
            {
                value = true;
                return true;
            }
            if (Equals(lower, len, "false") || Equals(lower, len, "0") ||
                Equals(lower, len, "no") || Equals(lower, len, "off"))
            {
                value = false;
                return true;
            }
            return false;
        }
    private:
        /// <summary>比较等长小写文本与字面量。</summary>
        /// <param name="text">输入缓冲区。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="literal">目标字面量。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool Equals(const char* text, SizeType length, const char* literal)
        {
            SizeType i = 0;
            while (i < length && literal[i] != '\0' && text[i] == literal[i]) { ++i; }
            return i == length && literal[i] == '\0';
        }
    };
}
#endif  // ASL_SERIALIZATION_BOOLTEXTPARSE_H
