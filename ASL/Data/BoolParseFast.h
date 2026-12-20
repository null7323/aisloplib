// ============================================================================
//  ASL/Data/BoolParseFast.h
//  布尔文本解析与格式化：零分配 ASCII 忽略大小写匹配常见真假词
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置文件、命令行参数与表单提交中的布尔值可能写作 true/false、1/0、
//  yes/no、on/off 或 y/n。为每个词构造小写副本再比较会产生临时对象；
//  本文件直接按字面量长度逐字节忽略大小写比较，失败不改输出，并提供
//  "true"/"false" 与 "yes"/"no" 两种输出形式。
// ============================================================================
#ifndef ASL_DATA_BOOLPARSEFAST_H
#define ASL_DATA_BOOLPARSEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>布尔文本解析与格式化工具。</summary>
    class BoolParseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoolParseFast() = delete;

        /// <summary>解析常见真假词（ASCII 忽略大小写）。</summary>
        /// <param name="text">输入文本，不含首尾空白。</param>
        /// <param name="value">成功时写入解析结果；失败保持不变。</param>
        /// <returns>识别成功返回 true；未知文本返回 false。</returns>
        [[nodiscard]] static bool TryParse(StringView text, bool& value) noexcept
        {
            if (Matches(text, "true") || Matches(text, "1") || Matches(text, "yes") ||
                Matches(text, "on") || Matches(text, "y") || Matches(text, "t"))
            {
                value = true;
                return true;
            }
            if (Matches(text, "false") || Matches(text, "0") || Matches(text, "no") ||
                Matches(text, "off") || Matches(text, "n") || Matches(text, "f"))
            {
                value = false;
                return true;
            }
            return false;
        }

        /// <summary>解析布尔文本，无法识别时返回默认值。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="defaultValue">无法识别时返回的值。</param>
        /// <returns>识别出的布尔值或默认值。</returns>
        [[nodiscard]] static bool ParseOrDefault(StringView text,
                                                   bool defaultValue) noexcept
        {
            bool value = defaultValue;
            if (!TryParse(text, value)) { return defaultValue; }
            return value;
        }

        /// <summary>把布尔值格式化为 "true" 或 "false"。</summary>
        /// <param name="value">布尔值。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(bool value, String& output)
        {
            static const char trueText[] = "true";
            static const char falseText[] = "false";
            const char* text = value ? trueText : falseText;
            output.Clear();
            if (value)
            {
                output.Reserve(4);
                for (SizeType i = 0; i < 4; ++i) { output.PushBack(text[i]); }
                return 4;
            }
            output.Reserve(5);
            for (SizeType i = 0; i < 5; ++i) { output.PushBack(text[i]); }
            return 5;
        }

        /// <summary>把布尔值格式化为 "yes" 或 "no"。</summary>
        /// <param name="value">布尔值。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType FormatYesNo(bool value, String& output)
        {
            output.Clear();
            if (value)
            {
                output.PushBack('y');
                output.PushBack('e');
                output.PushBack('s');
                return 3;
            }
            output.PushBack('n');
            output.PushBack('o');
            return 2;
        }

    private:
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
        }

        [[nodiscard]] static bool Matches(StringView text,
                                            const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (i >= text.Length() || Lower(text[i]) != Lower(literal[i]))
                {
                    return false;
                }
                ++i;
            }
            return i == text.Length();
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_BOOLPARSEFAST_H
