// ============================================================================
//  ASL/Formats/Syslog.h
//  RFC 5424 syslog 消息读写
//
//    * 优先级 <PRI> 0..191 分解为 facility/severity，版本 1..999；
//    * 头部 6 个空格分隔字段（TIMESTAMP HOSTNAME APP-NAME PROCID MSGID SD），
//      '-' 作为 NILVALUE；
//    * STRUCTURED-DATA 支持 '-' 或一个/多个 [...] 元素（含 \" \] \\ 转义）；
//    * 可选 MSG 为 SD 后第一个空格起的全部剩余内容（可含空白）。
// ============================================================================
#ifndef ASL_FORMATS_SYSLOG_H
#define ASL_FORMATS_SYSLOG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>解析后的 syslog 消息。</summary>
    struct SyslogMessage final
    {
        /// <summary>设施码 0..23。</summary>
        Int32 Facility = 1;
        /// <summary>严重级别 0..7。</summary>
        Int32 Severity = 6;
        /// <summary>版本（通常 1）。</summary>
        Int32 Version = 1;
        /// <summary>时间戳或 "-"。</summary>
        String Timestamp;
        /// <summary>主机名或 "-"。</summary>
        String Hostname;
        /// <summary>应用名或 "-"。</summary>
        String AppName;
        /// <summary>进程 ID 或 "-"。</summary>
        String ProcId;
        /// <summary>消息 ID 或 "-"。</summary>
        String MsgId;
        /// <summary>结构化数据（"-" 或 [...] 串）。</summary>
        String StructuredData = String("-");
        /// <summary>可选消息正文。</summary>
        String Message;
    };

    /// <summary>RFC 5424 syslog 读写器。</summary>
    class Syslog final
    {
    public:
        /// <summary>解析 syslog 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SyslogMessage& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (text.IsEmpty() || text[0] != '<')
            {
                return Fail(error, "missing '<' priority");
            }
            SizeType close = 1;
            while (close < text.Length() && text[close] != '>') { ++close; }
            if (close >= text.Length() || close == 1) { return Fail(error, "missing '>' priority"); }
            Int32 priority = 0;
            if (!ParseInt(StringView(text.Data() + 1, close - 1), priority) ||
                priority < 0 || priority > 191)
            {
                return Fail(error, "priority out of range");
            }
            SizeType pos = close + 1;
            SizeType versionEnd = pos;
            while (versionEnd < text.Length() && text[versionEnd] != ' ') { ++versionEnd; }
            Int32 version = 0;
            if (!ParseInt(StringView(text.Data() + pos, versionEnd - pos), version) ||
                version < 1 || version > 999)
            {
                return Fail(error, "invalid version");
            }
            pos = versionEnd;
            SyslogMessage message;
            message.Facility = priority / 8;
            message.Severity = priority % 8;
            message.Version = version;
            String* headers[5] = {&message.Timestamp, &message.Hostname, &message.AppName,
                                  &message.ProcId, &message.MsgId};
            for (int i = 0; i < 5; ++i)
            {
                if (pos >= text.Length() || text[pos] != ' ')
                {
                    return Fail(error, "missing header field");
                }
                ++pos;
                const SizeType start = pos;
                while (pos < text.Length() && text[pos] != ' ') { ++pos; }
                if (pos == start) { return Fail(error, "empty header field"); }
                *headers[i] = String(text.Data() + start, pos - start);
            }
            if (pos >= text.Length() || text[pos] != ' ')
            {
                return Fail(error, "missing structured data");
            }
            ++pos;
            if (pos < text.Length() && text[pos] == '-')
            {
                message.StructuredData = String("-");
                ++pos;
            }
            else if (pos < text.Length() && text[pos] == '[')
            {
                const SizeType start = pos;
                int depth = 0;
                bool inQuote = false;
                bool complete = false;
                const SizeType textLength = text.Length();
                while (pos < textLength)
                {
                    const char ch = text[pos++];
                    if (ch == '\\' && pos < text.Length())
                    {
                        ++pos;
                        continue;
                    }
                    if (ch == '"') { inQuote = !inQuote; continue; }
                    if (inQuote) { continue; }
                    if (ch == '[') { ++depth; }
                    else if (ch == ']')
                    {
                        --depth;
                        if (depth == 0)
                        {
                            complete = true;
                            if (pos >= text.Length() || text[pos] != '[') { break; }
                        }
                    }
                }
                if (!complete || depth != 0 || inQuote)
                {
                    return Fail(error, "unterminated structured data");
                }
                message.StructuredData = String(text.Data() + start, pos - start);
            }
            else
            {
                return Fail(error, "invalid structured data");
            }
            if (pos < text.Length())
            {
                if (text[pos] != ' ') { return Fail(error, "missing space after structured data"); }
                ++pos;
                message.Message = String(text.Data() + pos, text.Length() - pos);
            }
            output = std::move(message);
            return true;
        }

        /// <summary>写出 syslog 文本。</summary>
        /// <param name="message">消息。</param>
        /// <returns>文本；字段非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SyslogMessage& message)
        {
            if (message.Facility < 0 || message.Facility > 23 ||
                message.Severity < 0 || message.Severity > 7 ||
                message.Version < 1 || message.Version > 999)
            {
                return String();
            }
            const String* fields[5] = {&message.Timestamp, &message.Hostname, &message.AppName,
                                       &message.ProcId, &message.MsgId};
            for (const String* field : fields)
            {
                if (!ValidHeader(*field)) { return String(); }
            }
            if (!ValidStructured(message.StructuredData)) { return String(); }
            String out("<");
            AppendInt(out, message.Facility * 8 + message.Severity);
            out.PushBack('>');
            AppendInt(out, message.Version);
            for (const String* field : fields)
            {
                out.PushBack(' ');
                out.Append(field->IsEmpty() ? String("-") : *field);
            }
            out.PushBack(' ');
            out.Append(message.StructuredData.IsEmpty() ? String("-") : message.StructuredData);
            if (!message.Message.IsEmpty())
            {
                out.PushBack(' ');
                out.Append(message.Message);
            }
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* text)
        {
            if (error != nullptr) { *error = String(text); }
            return false;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& value)
        {
            if (text.IsEmpty() || text.Length() > 5) { return false; }
            Int32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                result = result * 10 + (text[i] - '0');
            }
            value = result;
            return true;
        }

        [[nodiscard]] static bool ValidHeader(const String& field)
        {
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(field[i]);
                if (ch <= 32 || ch == 127) { return false; }
            }
            return true;
        }

        [[nodiscard]] static bool ValidStructured(const String& data)
        {
            if (data.IsEmpty() || data == String("-")) { return true; }
            if (data[0] != '[') { return false; }
            int depth = 0;
            bool inQuote = false;
            const SizeType dataLength = data.Length();
            for (SizeType i = 0; i < dataLength; ++i)
            {
                const char ch = data[i];
                if (ch == '\\')
                {
                    if (i + 1 >= data.Length()) { return false; }
                    ++i;
                    continue;
                }
                if (ch == '"') { inQuote = !inQuote; continue; }
                if (inQuote) { continue; }
                if (ch == '[') { ++depth; }
                else if (ch == ']')
                {
                    --depth;
                    if (depth < 0) { return false; }
                }
                else if (ch == ' ' && depth == 0) { return false; }
            }
            return depth == 0 && !inQuote;
        }

        static void AppendInt(String& out, Int32 value)
        {
            char buffer[16];
            int length = 0;
            unsigned int number = static_cast<unsigned int>(value);
            if (number == 0) { buffer[length++] = '0'; }
            while (number > 0) { buffer[length++] = static_cast<char>('0' + number % 10); number /= 10; }
            while (length > 0) { out.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats
#endif
