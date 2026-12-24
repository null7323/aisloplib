#pragma once

// ============================================================================
//  ASL/CodeDom/DiagnosticParser.h
//  把编译器诊断输出解析成结构化记录（GCC / Clang / MSVC 三种风格）
//
//  为什么需要
//  --------------------------------------------------------------------------
//  构建脚本、CI 面板、代码检查工具都需要从编译器输出里提取
//  "哪个文件、第几行、什么级别、什么错误码"。直接对字符串做正则匹配
//  在三种编译器之间会打架（尤其是 Windows 路径里的冒号），所以这里用
//  结构判定而不是纯正则。
//
//  支持的格式
//  --------------------------------------------------------------------------
//    GCC / Clang   path/to/file.cpp:12:5: error: 'x' was not declared
//                  path/to/file.cpp:12:5: warning: unused variable 'y' [-Wunused]
//                  fatal error: 头文件找不到（无文件位置）
//    MSVC          path\to\file.cpp(12,5): error C2065: 'x': undeclared identifier
//                  path\to\file.cpp(12): warning C4996: ...
//                  error C1083: Cannot open include file（无文件位置）
//
//  设计
//  --------------------------------------------------------------------------
//  * 先试 MSVC 的 `(line,col):` 结构，再试 GCC 的 `:line:col:`；
//    GCC 分支从右往左找冒号三元组，因此 `C:\src\a.cpp:12:5:` 也能正确切分；
//  * 严重级识别 error / warning / note / fatal error / remark；
//  * 错误码：MSVC 取 `C2065` 这类 token；GCC 取消息末尾的 `[-Wfoo]`；
//  * 不认识的行返回 false 而不是猜——调用方可以把它们当"上下文行"保留；
//  * `ParseAll` 按行扫描，空行与非诊断行自动跳过。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"

#include <utility>

namespace ASL::CodeDom
{
    /// <summary>诊断严重级。</summary>
    enum class DiagnosticSeverity : UInt8
    {
        /// <summary>提示（note / remark）。</summary>
        Note = 0,
        /// <summary>警告。</summary>
        Warning,
        /// <summary>错误。</summary>
        Error,
        /// <summary>致命错误（编译立即中止）。</summary>
        Fatal
    };

    /// <summary>一条结构化诊断。</summary>
    struct CompilerDiagnostic final
    {
        /// <summary>文件路径（可能为空，表示与具体位置无关）。</summary>
        String File;
        /// <summary>行号，1 起；未知为 0。</summary>
        Int32 Line = 0;
        /// <summary>列号，1 起；未知为 0。</summary>
        Int32 Column = 0;
        /// <summary>严重级。</summary>
        DiagnosticSeverity Severity = DiagnosticSeverity::Error;
        /// <summary>错误码（MSVC 的 <c>C2065</c>、GCC 的 <c>-Wunused</c>），可能为空。</summary>
        String Code;
        /// <summary>消息正文（已去掉位置前缀与严重级）。</summary>
        String Message;
        /// <summary>原始行，便于原样展示。</summary>
        String Raw;

        /// <summary>是否属于"必须让构建失败"的级别。</summary>
        /// <returns>Error 或 Fatal 时 true。</returns>
        [[nodiscard]] bool IsError() const noexcept
        {
            return Severity == DiagnosticSeverity::Error || Severity == DiagnosticSeverity::Fatal;
        }

        /// <summary>形如 <c>file:line:col</c> 的位置描述。</summary>
        /// <returns>位置字符串；无文件时返回空串。</returns>
        [[nodiscard]] String Location() const
        {
            if (File.IsEmpty())
            {
                return String();
            }
            String result = File;
            result.PushBack(':');
            char buffer[24] = {};
            int length = 0;
            Int32 value = Line;
            if (value == 0) { buffer[length++] = '0'; }
            while (value > 0)
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            }
            while (length > 0) { result.PushBack(buffer[--length]); }
            if (Column > 0)
            {
                result.PushBack(':');
                length = 0;
                value = Column;
                while (value > 0)
                {
                    buffer[length++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (length > 0) { result.PushBack(buffer[--length]); }
            }
            return result;
        }
    };

    /// <summary>编译器输出解析器。</summary>
    class DiagnosticParser final
    {
    private:
        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">输入。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
            {
                ++begin;
            }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
            {
                --end;
            }
            return text.SubString(begin, end - begin);
        }

        /// <summary>从指定位置解析一个非负十进制整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">起始位置，成功后前移到数字之后。</param>
        /// <param name="value">输出值。</param>
        /// <returns>至少有一位数字时 true。</returns>
        [[nodiscard]] static bool ParseNumber(const String& text, SizeType& position, Int32& value)
        {
            if (position >= text.Length() || text[position] < '0' || text[position] > '9')
            {
                return false;
            }
            Int64 parsed = 0;
            while (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                parsed = parsed * 10 + static_cast<Int64>(text[position] - '0');
                if (parsed > 0x7FFFFFFF)
                {
                    return false;
                }
                ++position;
            }
            value = static_cast<Int32>(parsed);
            return true;
        }

        /// <summary>识别严重级关键字，成功时前移位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">起始位置。</param>
        /// <param name="severity">输出严重级。</param>
        /// <returns>识别成功时 true。</returns>
        [[nodiscard]] static bool ParseSeverity(const String& text, SizeType& position,
                                                DiagnosticSeverity& severity)
        {
            static const struct
            {
                const char* Keyword;
                SizeType Length;
                DiagnosticSeverity Value;
            } keywords[] = {
                {"fatal error", 11, DiagnosticSeverity::Fatal},
                {"error", 5, DiagnosticSeverity::Error},
                {"warning", 7, DiagnosticSeverity::Warning},
                {"note", 4, DiagnosticSeverity::Note},
                {"remark", 6, DiagnosticSeverity::Note}
            };
            for (const auto& entry : keywords)
            {
                const SizeType length = entry.Length;
                if (position + length > text.Length())
                {
                    continue;
                }
                bool matched = true;
                for (SizeType index = 0; index < length; ++index)
                {
                    if (text[position + index] != entry.Keyword[index])
                    {
                        matched = false;
                        break;
                    }
                }
                if (!matched)
                {
                    continue;
                }
                // 关键字后面必须是分隔符，避免把 "errors" 当成 "error"
                const SizeType after = position + length;
                if (after < text.Length())
                {
                    const char next = text[after];
                    if (next != ':' && next != ' ' && next != '\t' && next != '[')
                    {
                        continue;
                    }
                }
                severity = entry.Value;
                position = after;
                return true;
            }
            return false;
        }

        /// <summary>从消息末尾提取 GCC 的错误码，如 <c>[-Wunused]</c>。</summary>
        /// <param name="message">消息。</param>
        /// <param name="code">输出错误码（不含方括号的短横线前缀保留）。</param>
        /// <returns>提取成功时 true。</returns>
        [[nodiscard]] static bool ExtractGccCode(const String& message, String& code)
        {
            if (message.Length() < 4 || message[message.Length() - 1] != ']')
            {
                return false;
            }
            SizeType open = message.Length() - 1;
            while (open > 0 && message[open] != '[')
            {
                --open;
            }
            if (open == 0 || message[open] != '[')
            {
                return false;
            }
            const String inner = message.SubString(open + 1, message.Length() - open - 2);
            // 形如 -Wunused 或 -Werror,-Wmacro-redefined：只取第一个
            SizeType comma = 0;
            while (comma < inner.Length() && inner[comma] != ',')
            {
                ++comma;
            }
            const String first = inner.SubString(0, comma);
            if (first.IsEmpty() || first[0] != '-')
            {
                return false;
            }
            code = first;
            return true;
        }

        /// <summary>尝试按 MSVC 的 <c>file(line,col):</c> 解析。</summary>
        /// <param name="line">原始行。</param>
        /// <param name="diagnostic">输出。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool TryParseMsvc(const String& line, CompilerDiagnostic& diagnostic)
        {
            const SizeType open = line.IndexOf(String("("));
            if (open == 0 || open >= line.Length())
            {
                return false;
            }
            SizeType position = open + 1;
            Int32 lineNumber = 0;
            if (!ParseNumber(line, position, lineNumber))
            {
                return false;
            }
            Int32 column = 0;
            if (position < line.Length() && line[position] == ',')
            {
                ++position;
                if (!ParseNumber(line, position, column))
                {
                    return false;
                }
            }
            if (position + 2 > line.Length() || line[position] != ')' || line[position + 1] != ':')
            {
                return false;
            }
            position += 2;
            while (position < line.Length() && (line[position] == ' ' || line[position] == '\t'))
            {
                ++position;
            }
            DiagnosticSeverity severity = DiagnosticSeverity::Error;
            if (!ParseSeverity(line, position, severity))
            {
                return false;
            }
            while (position < line.Length() && (line[position] == ' ' || line[position] == '\t'))
            {
                ++position;
            }
            // 错误码形如 C2065 / LNK2019
            String code;
            SizeType codeEnd = position;
            while (codeEnd < line.Length() &&
                   ((line[codeEnd] >= 'A' && line[codeEnd] <= 'Z') ||
                    (line[codeEnd] >= '0' && line[codeEnd] <= '9')))
            {
                ++codeEnd;
            }
            if (codeEnd > position && codeEnd < line.Length() && line[codeEnd] == ':')
            {
                code = line.SubString(position, codeEnd - position);
                position = codeEnd + 1;
            }
            diagnostic.File = Trim(line.SubString(0, open));
            diagnostic.Line = lineNumber;
            diagnostic.Column = column;
            diagnostic.Severity = severity;
            diagnostic.Code = code;
            diagnostic.Message = Trim(line.SubString(position, line.Length() - position));
            diagnostic.Raw = line;
            return true;
        }

        /// <summary>尝试按 GCC/Clang 的 <c>file:line:col:</c> 解析。</summary>
        /// <param name="line">原始行。</param>
        /// <param name="diagnostic">输出。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool TryParseGcc(const String& line, CompilerDiagnostic& diagnostic)
        {
            // 从右往左找 ":<line>:<col>:" 结构，避开 Windows 路径里的盘符冒号
            for (SizeType index = line.Length(); index > 0; --index)
            {
                const SizeType colon = index - 1;
                if (line[colon] != ':')
                {
                    continue;
                }
                SizeType position = colon + 1;
                Int32 lineNumber = 0;
                if (!ParseNumber(line, position, lineNumber))
                {
                    continue;
                }
                if (position >= line.Length() || line[position] != ':')
                {
                    continue;
                }
                ++position;
                Int32 column = 0;
                if (!ParseNumber(line, position, column))
                {
                    continue;
                }
                if (position >= line.Length() || line[position] != ':')
                {
                    continue;
                }
                ++position;
                while (position < line.Length() &&
                       (line[position] == ' ' || line[position] == '\t'))
                {
                    ++position;
                }
                DiagnosticSeverity severity = DiagnosticSeverity::Error;
                if (!ParseSeverity(line, position, severity))
                {
                    continue;
                }
                if (position < line.Length() && line[position] == ':')
                {
                    ++position;
                }
                const String message = Trim(line.SubString(position, line.Length() - position));
                String code;
                (void)ExtractGccCode(message, code);
                diagnostic.File = line.SubString(0, colon);
                diagnostic.Line = lineNumber;
                diagnostic.Column = column;
                diagnostic.Severity = severity;
                diagnostic.Code = code;
                diagnostic.Message = message;
                diagnostic.Raw = line;
                return true;
            }
            return false;
        }

        /// <summary>解析没有文件位置的行（如 <c>fatal error: xxx</c>）。</summary>
        /// <param name="line">原始行。</param>
        /// <param name="diagnostic">输出。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool TryParseBare(const String& line, CompilerDiagnostic& diagnostic)
        {
            SizeType position = 0;
            while (position < line.Length() && (line[position] == ' ' || line[position] == '\t'))
            {
                ++position;
            }
            DiagnosticSeverity severity = DiagnosticSeverity::Error;
            if (!ParseSeverity(line, position, severity))
            {
                return false;
            }
            if (position < line.Length() && line[position] == ':')
            {
                ++position;
            }
            diagnostic.File = String();
            diagnostic.Line = 0;
            diagnostic.Column = 0;
            diagnostic.Severity = severity;
            diagnostic.Code = String();
            diagnostic.Message = Trim(line.SubString(position, line.Length() - position));
            diagnostic.Raw = line;
            return true;
        }

    public:
        /// <summary>严重级的名字（小写，与编译器输出一致）。</summary>
        /// <param name="severity">严重级。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static const char* Name(DiagnosticSeverity severity) noexcept
        {
            switch (severity)
            {
                case DiagnosticSeverity::Note: return "note";
                case DiagnosticSeverity::Warning: return "warning";
                case DiagnosticSeverity::Error: return "error";
                default: return "fatal error";
            }
        }

        /// <summary>解析一行编译器输出。</summary>
        /// <param name="line">单行文本（不含换行符）。</param>
        /// <param name="diagnostic">输出。</param>
        /// <returns>是诊断行时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& line, CompilerDiagnostic& diagnostic)
        {
            if (line.IsEmpty())
            {
                return false;
            }
            if (TryParseMsvc(line, diagnostic))
            {
                return true;
            }
            if (TryParseGcc(line, diagnostic))
            {
                return true;
            }
            return TryParseBare(line, diagnostic);
        }

        /// <summary>解析多行输出，把能识别的行追加到列表。</summary>
        /// <param name="text">完整输出。</param>
        /// <param name="diagnostics">输出列表。</param>
        /// <returns>识别出的诊断条数。</returns>
        static SizeType ParseAll(const String& text, Collections::List<CompilerDiagnostic>& diagnostics)
        {
            SizeType found = 0;
            SizeType position = 0;
            while (position <= text.Length())
            {
                SizeType end = position;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r')
                {
                    ++end;
                }
                const String line = text.SubString(position, end - position);
                CompilerDiagnostic diagnostic;
                if (TryParse(line, diagnostic))
                {
                    diagnostics.PushBack(std::move(diagnostic));
                    ++found;
                }
                // 跳过 CRLF 或 LF
                position = end;
                if (position < text.Length() && text[position] == '\r')
                {
                    ++position;
                }
                if (position < text.Length() && text[position] == '\n')
                {
                    ++position;
                }
                if (end >= text.Length())
                {
                    break;
                }
            }
            return found;
        }

        /// <summary>诊断列表里是否含错误。</summary>
        /// <param name="diagnostics">诊断列表。</param>
        /// <returns>存在 Error/Fatal 时 true。</returns>
        [[nodiscard]] static bool HasErrors(const Collections::List<CompilerDiagnostic>& diagnostics)
        {
            for (SizeType index = 0; index < diagnostics.Count(); ++index)
            {
                if (diagnostics[index].IsError())
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>把 <c>kind</c> 字段映射为严重级。</summary>
        /// <param name="kind">JSON 中的 kind 值，如 <c>error</c>。</param>
        /// <returns>对应严重级；无法识别时按 Error 处理。</returns>
        [[nodiscard]] static DiagnosticSeverity SeverityFromKind(const String& kind)
        {
            if (kind == String("warning"))
            {
                return DiagnosticSeverity::Warning;
            }
            if (kind == String("note") || kind == String("remark"))
            {
                return DiagnosticSeverity::Note;
            }
            if (kind == String("fatal error") || kind == String("fatal"))
            {
                return DiagnosticSeverity::Fatal;
            }
            return DiagnosticSeverity::Error;
        }

        /// <summary>找出一段文本里从 <paramref name="start"/> 处开始的 JSON 对象的结束位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start"><c>{</c> 所在下标。</param>
        /// <returns>匹配的 <c>}</c> 下标；不平衡时返回 <c>text.Length()</c>。</returns>
        [[nodiscard]] static SizeType FindObjectEnd(const String& text, SizeType start)
        {
            Int32 depth = 0;
            bool inString = false;
            bool escaped = false;
            for (SizeType index = start; index < text.Length(); ++index)
            {
                const char character = text[index];
                if (inString)
                {
                    if (escaped)
                    {
                        escaped = false;
                    }
                    else if (character == '\\')
                    {
                        escaped = true;
                    }
                    else if (character == '"')
                    {
                        inString = false;
                    }
                    continue;
                }
                if (character == '"')
                {
                    inString = true;
                    continue;
                }
                if (character == '{')
                {
                    ++depth;
                    continue;
                }
                if (character == '}')
                {
                    --depth;
                    if (depth == 0)
                    {
                        return index;
                    }
                }
            }
            return text.Length();
        }

        /// <summary>解析单个 JSON 诊断对象（GCC / Clang 的 <c>-fdiagnostics-format=json</c>）。</summary>
        /// <param name="slice">完整的单个 JSON 对象文本。</param>
        /// <param name="diagnostic">输出。</param>
        /// <returns>结构可识别时 true。</returns>
        [[nodiscard]] static bool TryParseJsonObject(const String& slice,
                                                     CompilerDiagnostic& diagnostic)
        {
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(slice, document))
            {
                return false;
            }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsObject())
            {
                return false;
            }
            Serialization::JsonElement field;
            if (!root.TryGetProperty(String("kind"), field) || !field.IsString())
            {
                return false;
            }
            diagnostic.Severity = SeverityFromKind(field.GetString());
            if (root.TryGetProperty(String("message"), field) && field.IsString())
            {
                diagnostic.Message = field.GetString();
            }
            // options 只在警告里出现，GCC 用它给出 -W 开关名
            if (root.TryGetProperty(String("option"), field) && field.IsString())
            {
                diagnostic.Code = field.GetString();
            }
            // locations 是数组，取第一项的 caret 位置（clang 里还可能只有 ranges）
            if (root.TryGetProperty(String("locations"), field) && field.IsArray() &&
                field.GetArrayLength() > 0)
            {
                Serialization::JsonElement first = field[0];
                Serialization::JsonElement caret;
                if (first.TryGetProperty(String("caret"), caret) && caret.IsObject())
                {
                    Serialization::JsonElement part;
                    if (caret.TryGetProperty(String("file"), part) && part.IsString())
                    {
                        diagnostic.File = part.GetString();
                    }
                    if (caret.TryGetProperty(String("line"), part) && part.IsNumber())
                    {
                        diagnostic.Line = part.GetInt32();
                    }
                    if (caret.TryGetProperty(String("column"), part) && part.IsNumber())
                    {
                        diagnostic.Column = part.GetInt32();
                    }
                }
            }
            diagnostic.Raw = slice;
            return true;
        }

        /// <summary>解析 JSON 格式的诊断流（多个对象可直接拼接，无需分隔符）。</summary>
        /// <param name="text">编译器输出。</param>
        /// <param name="diagnostics">输出列表。</param>
        /// <returns>成功解析的诊断条数；非 JSON 内容会被跳过。</returns>
        static SizeType ParseAllJson(const String& text,
                                     Collections::List<CompilerDiagnostic>& diagnostics)
        {
            SizeType found = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char character = text[index];
                if (character != '{')
                {
                    // 跳过对象之间的换行与 "In file included from ..." 之类的噪声
                    ++index;
                    continue;
                }
                const SizeType end = FindObjectEnd(text, index);
                if (end >= text.Length())
                {
                    break;   // 尾部不完整，整体丢弃
                }
                const String slice = text.SubString(index, end - index + 1);
                CompilerDiagnostic diagnostic;
                if (TryParseJsonObject(slice, diagnostic))
                {
                    diagnostics.PushBack(std::move(diagnostic));
                    ++found;
                }
                index = end + 1;
            }
            return found;
        }
    };
}  // namespace ASL::CodeDom
