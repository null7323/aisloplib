// ASL/Diagnostics/LogRedaction.h
// 日志脱敏与敏感信息检测工具
#ifndef ASL_DIAGNOSTICS_LOGREDACTION_H
#define ASL_DIAGNOSTICS_LOGREDACTION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志脱敏与敏感信息检测工具。</summary>
    class LogRedaction final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogRedaction() = delete;
        /// <summary>把邮箱地址掩码为 a***@domain。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType MaskEmail(StringView text, String& output)
        {
            output.Clear();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '@')
                {
                    SizeType start = i;
                    while (start > 0 && text[start - 1] != ' ' && text[start - 1] != ',' && text[start - 1] != ';') { --start; }
                    SizeType keep = start + 1;
                    while (output.Length() > keep) { output.Resize(output.Length() - 1); }
                    output.PushBack('*'); output.PushBack('*'); output.PushBack('*');
                    SizeType end = i;
                    while (end < text.Length() && text[end] != ' ' && text[end] != ',' && text[end] != ';') { ++end; }
                    for (SizeType k = i; k < end; ++k) { output.PushBack(text[k]); }
                    i = end - 1;
                }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
        /// <summary>把 "Bearer xxx" 中的令牌替换为 ***。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType RedactBearer(StringView text, String& output)
        {
            output.Clear();
            SizeType i = 0;
            while (i < text.Length())
            {
                if (i + 7 <= text.Length() && text.SubView(i, 7) == StringView("Bearer "))
                {
                    for (SizeType k = 0; k < 7; ++k) { output.PushBack(text[i + k]); }
                    i += 7;
                    while (i < text.Length() && text[i] != ' ' && text[i] != ',' && text[i] != '\n')
                    {
                        output.PushBack('*');
                        ++i;
                    }
                }
                else { output.PushBack(text[i++]); }
            }
            return output.Length();
        }
        /// <summary>按长度与字符集粗判是否疑似密钥（>=16 且含数字和字母）。</summary>
        /// <param name="token">候选令牌。</param>
        /// <returns>疑似返回 true。</returns>
        [[nodiscard]] static bool LooksSecret(StringView token) noexcept
        {
            if (token.Length() < 16) { return false; }
            bool digit = false, alpha = false;
            for (SizeType i = 0; i < token.Length(); ++i)
            {
                const char ch = token[i];
                if (ch >= '0' && ch <= '9') { digit = true; }
                else if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) { alpha = true; }
                else if (ch != '-' && ch != '_') { return false; }
            }
            return digit && alpha;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGREDACTION_H
