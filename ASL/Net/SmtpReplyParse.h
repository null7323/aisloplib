// ASL/Net/SmtpReplyParse.h
// SMTP 回复码与多行文本解析工具
#ifndef ASL_NET_SMTPREPLYPARSE_H
#define ASL_NET_SMTPREPLYPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>SMTP 回复码与多行文本解析工具内核。</summary>
    class SmtpReplyParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SmtpReplyParse() = delete;
        /// <summary>解析单行 SMTP 回复码。</summary>
        /// <param name="line">输入行（不含换行）。</param>
        /// <param name="code">输出三位状态码。</param>
        /// <param name="finalLine">输出是否为结束行（空格分隔）。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool IsReplyLine(StringView line, UInt16& code, bool& finalLine)
        {
            if (line.Length() < 4) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (line[i] < '0' || line[i] > '9') { return false; }
            }
            code = static_cast<UInt16>((line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0'));
            finalLine = (line[3] == ' ');
            return line[3] == ' ' || line[3] == '-';
        }
        /// <summary>判断回复码是否表示成功（2xx）。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(UInt16 code) noexcept
        {
            return code >= 200 && code < 300;
        }
        /// <summary>统计多行响应中的结束回复数。</summary>
        /// <param name="text">输入响应文本。</param>
        /// <returns>结束回复数量，格式非法返回 0。</returns>
        [[nodiscard]] static SizeType CountReplies(StringView text)
        {
            SizeType count = 0, cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType end = cursor;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                SizeType trimmed = end;
                if (trimmed > cursor && text[trimmed - 1] == '\r') { --trimmed; }
                UInt16 code = 0; bool finalLine = false;
                if (!IsReplyLine(text.SubView(cursor, trimmed - cursor), code, finalLine)) { return 0; }
                if (finalLine) { ++count; }
                cursor = (end < text.Length()) ? end + 1 : end;
            }
            return count;
        }
    };
}
#endif  // ASL_NET_SMTPREPLYPARSE_H
