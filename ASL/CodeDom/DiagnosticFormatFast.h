// ============================================================================
//  ASL/CodeDom/DiagnosticFormatFast.h
//  编译器诊断格式化与前缀解析：统一行列/级别前缀与尾部消息提取
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  多语言代码生成器与诊断解析器都在处理 line:col: error/warning: ... 形式
//  的文本。逐段用字符串分割构造中间对象会产生不必要分配；本文件直接把
//  行列与级别写入输出缓冲，并可把已有诊断行的前缀拆出供结构化消费。
// ============================================================================
#ifndef ASL_CODEDOM_DIAGNOSTICFORMATFAST_H
#define ASL_CODEDOM_DIAGNOSTICFORMATFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>编译器诊断文本格式化与前缀解析工具。</summary>
    class DiagnosticFormatFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DiagnosticFormatFast() = delete;

        /// <summary>识别 error/warning 级别词。</summary>
        /// <param name="token">级别词。</param>
        /// <param name="isError">成功时写入是否为 error。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool IsSeverity(StringView token,
                                               bool& isError) noexcept
        {
            if (token == StringView("error"))
            {
                isError = true;
                return true;
            }
            if (token == StringView("warning"))
            {
                isError = false;
                return true;
            }
            return false;
        }

        /// <summary>格式化诊断前缀与消息。</summary>
        /// <param name="line">1 基行号。</param>
        /// <param name="column">1 基列号。</param>
        /// <param name="isError">true 写 error，false 写 warning。</param>
        /// <param name="code">诊断编号，可为空。</param>
        /// <param name="message">诊断消息。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(UInt32 line, UInt32 column,
                                               bool isError, StringView code,
                                               StringView message,
                                               String& output)
        {
            output.Clear();
            AppendUInt(output, line);
            output.PushBack(':');
            AppendUInt(output, column);
            output.PushBack(':');
            output.PushBack(' ');
            Append(output, isError ? StringView("error") : StringView("warning"));
            if (!code.IsEmpty())
            {
                output.PushBack(' ');
                Append(output, code);
            }
            output.PushBack(':');
            output.PushBack(' ');
            Append(output, message);
            return output.Length();
        }

        /// <summary>解析诊断行前缀 line:col: error/warning: 并提取剩余消息。</summary>
        /// <param name="text">诊断行。</param>
        /// <param name="line">成功时写入行号。</param>
        /// <param name="column">成功时写入列号。</param>
        /// <param name="isError">成功时写入级别。</param>
        /// <param name="rest">成功时写入级别后的剩余文本视图。</param>
        /// <returns>前缀合法返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool TryParsePrefix(StringView text,
                                                   UInt32& line,
                                                   UInt32& column,
                                                   bool& isError,
                                                   StringView& rest) noexcept
        {
            SizeType pos = 0;
            UInt32 parsedLine = 0;
            UInt32 parsedColumn = 0;
            if (!ReadUInt(text, pos, parsedLine) || pos >= text.Length() ||
                text[pos] != ':')
            {
                return false;
            }
            ++pos;
            if (!ReadUInt(text, pos, parsedColumn) || pos + 1 >= text.Length() ||
                text[pos] != ':')
            {
                return false;
            }
            ++pos;
            while (pos < text.Length() && text[pos] == ' ') { ++pos; }
            const SizeType severityStart = pos;
            while (pos < text.Length() && text[pos] >= 'a' && text[pos] <= 'z')
            {
                ++pos;
            }
            bool severityIsError = false;
            if (!IsSeverity(text.SubView(severityStart, pos - severityStart),
                            severityIsError))
            {
                return false;
            }
            if (pos >= text.Length()) { return false; }
            if (pos < text.Length() && text[pos] == ':') { ++pos; }
            while (pos < text.Length() && text[pos] == ' ') { ++pos; }
            line = parsedLine;
            column = parsedColumn;
            isError = severityIsError;
            rest = text.SubView(pos);
            return true;
        }

    private:
        static void AppendUInt(String& output, UInt32 value)
        {
            char digits[12];
            SizeType count = 0;
            do
            {
                digits[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0);
            for (SizeType i = count; i > 0; --i) { output.PushBack(digits[i - 1]); }
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(text[i]);
            }
        }

        [[nodiscard]] static bool ReadUInt(StringView text, SizeType& pos,
                                             UInt32& value) noexcept
        {
            if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9')
            {
                return false;
            }
            UInt32 result = 0;
            while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
            {
                const UInt32 digit = static_cast<UInt32>(text[pos] - '0');
                if (result > (0xFFFFFFFFu - digit) / 10u) { return false; }
                result = result * 10u + digit;
                ++pos;
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_DIAGNOSTICFORMATFAST_H
