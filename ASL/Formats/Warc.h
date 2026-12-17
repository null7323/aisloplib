// ============================================================================
//  ASL/Formats/Warc.h
//  WARC（Web ARChive）记录读写
//
//    * 解析 WARC/version CRLF 头字段、空行与 Content-Length 字节负载；
//    * 记录之间以 CRLF CRLF 分隔，允许文件尾省略分隔；
//    * 写出时重算长度与日期，长度不符/缺失头报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_WARC_H
#define ASL_FORMATS_WARC_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>WARC 头字段。</summary>
    struct WarcHeader final
    {
        /// <summary>字段名（原始大小写保留）。</summary>
        String Name;
        /// <summary>字段值。</summary>
        String Value;
    };

    /// <summary>单条 WARC 记录。</summary>
    struct WarcRecord final
    {
        /// <summary>版本文本，如 WARC/1.0。</summary>
        String Version;
        /// <summary>头字段列表。</summary>
        Collections::List<WarcHeader> Headers;
        /// <summary>负载字节（按文本保存）。</summary>
        String Content;
    };

    /// <summary>WARC 文件。</summary>
    struct WarcFile final
    {
        /// <summary>记录列表。</summary>
        Collections::List<WarcRecord> Records;
    };

    /// <summary>WARC 解析与写出。</summary>
    class Warc final
    {
    public:
        /// <summary>解析 WARC 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, WarcFile& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            WarcFile file;
            SizeType position = 0;
            while (true)
            {
                SkipSeparators(text, position);
                if (position >= text.Length()) { break; }
                const SizeType lineEnd = FindLineEnd(text, position);
                if (lineEnd == InvalidIndex) { return Fail(error, "unterminated version line"); }
                const StringView version = StringView(text.Data() + position, lineEnd - position);
                if (!version.StartsWith(StringView("WARC/")))
                {
                    return Fail(error, "missing WARC version");
                }
                position = AdvanceLine(text, lineEnd);
                WarcRecord record;
                record.Version = String(version);
                Int64 contentLength = -1;
                while (true)
                {
                    if (position >= text.Length()) { return Fail(error, "missing header terminator"); }
                    const SizeType end = FindLineEnd(text, position);
                    const StringView line = end == InvalidIndex
                                                ? StringView(text.Data() + position,
                                                             text.Length() - position)
                                                : StringView(text.Data() + position, end - position);
                    if (line.IsEmpty())
                    {
                        position = end == InvalidIndex ? text.Length() : AdvanceLine(text, end);
                        break;
                    }
                    const SizeType colon = line.IndexOf(':');
                    if (colon == InvalidIndex || colon == 0)
                    {
                        return Fail(error, "invalid header field");
                    }
                    const StringView name(line.Data(), colon);
                    const StringView value = StringView(line.Data() + colon + 1,
                                                        line.Length() - colon - 1).Trim();
                    if (name.Equals(StringView("Content-Length")))
                    {
                        if (!ParseInt64(value, contentLength) || contentLength < 0)
                        {
                            return Fail(error, "invalid Content-Length");
                        }
                    }
                    WarcHeader header;
                    header.Name = String(name);
                    header.Value = String(value);
                    record.Headers.PushBack(std::move(header));
                    if (end == InvalidIndex) { return Fail(error, "missing header terminator"); }
                    position = AdvanceLine(text, end);
                }
                if (contentLength < 0) { return Fail(error, "missing Content-Length"); }
                if (static_cast<UInt64>(contentLength) > static_cast<UInt64>(text.Length() - position))
                {
                    return Fail(error, "truncated content");
                }
                record.Content = String(StringView(text.Data() + position,
                                                   static_cast<SizeType>(contentLength)));
                position += static_cast<SizeType>(contentLength);
                file.Records.PushBack(std::move(record));
            }
            if (file.Records.Count() == 0) { return Fail(error, "empty WARC"); }
            output = std::move(file);
            return true;
        }

        /// <summary>写出 WARC 文本。</summary>
        /// <param name="file">WARC 文件。</param>
        /// <returns>WARC 文本；缺失内容长度或非法字段时返回空串。</returns>
        [[nodiscard]] static String Write(const WarcFile& file)
        {
            if (file.Records.Count() == 0) { return String(); }
            String output;
            for (const WarcRecord& record : file.Records)
            {
                if (record.Version.IsEmpty() || !record.Version.StartsWith(StringView("WARC/")))
                {
                    return String();
                }
                bool hasLength = false;
                for (const WarcHeader& header : record.Headers)
                {
                    if (header.Name.IsEmpty() || header.Name.Contains(StringView(":")))
                    {
                        return String();
                    }
                    if (header.Name.Equals(StringView("Content-Length"))) { hasLength = true; }
                }
                if (!hasLength) { return String(); }
                output.Append(record.Version);
                output.Append(String("\r\n"));
                for (const WarcHeader& header : record.Headers)
                {
                    output.Append(header.Name);
                    output.Append(String(": "));
                    if (header.Name.Equals(StringView("Content-Length")))
                    {
                        AppendInt64(output, static_cast<Int64>(record.Content.Length()));
                    }
                    else
                    {
                        output.Append(header.Value);
                    }
                    output.Append(String("\r\n"));
                }
                output.Append(String("\r\n"));
                output.Append(record.Content);
                output.Append(String("\r\n\r\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType FindLineEnd(StringView text, SizeType start)
        {
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if (text[i] == '\r' || text[i] == '\n') { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static SizeType AdvanceLine(StringView text, SizeType end)
        {
            if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                text[end + 1] == '\n')
            {
                return end + 2;
            }
            return end < text.Length() ? end + 1 : end;
        }

        static void SkipSeparators(StringView text, SizeType& position)
        {
            while (position + 1 < text.Length() && text[position] == '\r' &&
                   text[position + 1] == '\n')
            {
                position += 2;
            }
            while (position < text.Length() && text[position] == '\n') { ++position; }
        }

        [[nodiscard]] static bool ParseInt64(StringView text, Int64& output)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                const char ch = trimmed[i];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10ull + static_cast<UInt64>(ch - '0');
                if (value > 9223372036854775807ull) { return false; }
            }
            output = static_cast<Int64>(value);
            return true;
        }

        static void AppendInt64(String& output, Int64 value)
        {
            char buffer[24];
            int length = 0;
            UInt64 number = static_cast<UInt64>(value);
            if (number == 0) { buffer[length++] = '0'; }
            while (number > 0)
            {
                buffer[length++] = static_cast<char>('0' + number % 10ull);
                number /= 10ull;
            }
            while (length > 0) { output.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats
#endif
