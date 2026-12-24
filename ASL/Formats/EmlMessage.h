#pragma once

// ============================================================================
//  ASL/Formats/EmlMessage.h
//  RFC 5322 电子邮件消息解析与写出（头部折叠展开、正文、常见字段）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法消息返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>邮件头字段（保留原始顺序）。</summary>
    struct EmlHeader
    {
        /// <summary>字段名（不含冒号）。</summary>
        String Name;
        /// <summary>展开折叠后的字段值（去除首尾空白）。</summary>
        String Value;
    };

    /// <summary>电子邮件消息。</summary>
    struct EmlDocument
    {
        /// <summary>邮件头列表。</summary>
        Collections::List<EmlHeader> Headers;
        /// <summary>邮件正文（不含头体分隔空行）。</summary>
        String Body;
    };

    /// <summary>RFC 5322 邮件编解码器。</summary>
    class EmlMessage final
    {
    public:
        /// <summary>解析邮件文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, EmlDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Contains(StringView("\0", 1)))
            {
                return Fail(error, "binary input not supported");
            }
            EmlDocument document;
            SizeType start = 0;
            bool inHeaders = true;
            const SizeType inputLength = input.Length();
            while (start < inputLength)
            {
                SizeType end = start;
                while (end < input.Length() && input[end] != '\n') { ++end; }
                StringView line(input.Data() + start, end - start);
                if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                {
                    line = line.SubView(0, line.Length() - 1);
                }
                start = end < input.Length() ? end + 1 : input.Length();
                if (inHeaders)
                {
                    if (line.IsEmpty())
                    {
                        inHeaders = false;
                        continue;
                    }
                    if (line[0] == ' ' || line[0] == '\t')
                    {
                        if (document.Headers.IsEmpty())
                        {
                            return Fail(error, "continuation without header");
                        }
                        document.Headers[document.Headers.Count() - 1].Value.PushBack(' ');
                        document.Headers[document.Headers.Count() - 1].Value.Append(
                            String(line.Trim()));
                        continue;
                    }
                    const SizeType colon = line.IndexOf(':');
                    if (colon == InvalidIndex || colon == 0)
                    {
                        return Fail(error, "malformed header");
                    }
                    const StringView name = line.SubView(0, colon);
                    for (SizeType i = 0; i < name.Length(); ++i)
                    {
                        const unsigned char ch = static_cast<unsigned char>(name[i]);
                        if (ch <= 0x20 || ch >= 0x7F || ch == ':')
                        {
                            return Fail(error, "invalid header name");
                        }
                    }
                    EmlHeader header;
                    header.Name = String(name);
                    header.Value = String(line.SubView(colon + 1).Trim());
                    document.Headers.PushBack(std::move(header));
                }
                else
                {
                    if (!document.Body.IsEmpty()) { document.Body.PushBack('\n'); }
                    document.Body.Append(String(line));
                }
            }
            if (document.Headers.IsEmpty()) { return Fail(error, "missing headers"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 CRLF 规范邮件文本；非法消息返回空串。</summary>
        [[nodiscard]] static String Write(const EmlDocument& document)
        {
            if (document.Headers.IsEmpty()) { return String(); }
            String output;
            for (SizeType i = 0; i < document.Headers.Count(); ++i)
            {
                const EmlHeader& header = document.Headers[i];
                if (header.Name.IsEmpty() || header.Name.Contains(StringView(":")) ||
                    header.Name.Contains(StringView("\r")) ||
                    header.Name.Contains(StringView("\n")))
                {
                    return String();
                }
                output.Append(header.Name);
                output.Append(String(": "));
                output.Append(header.Value);
                output.Append(String("\r\n"));
            }
            output.Append(String("\r\n"));
            if (!document.Body.IsEmpty())
            {
                SizeType start = 0;
                while (start <= document.Body.Length())
                {
                    const SizeType end = document.Body.IndexOf('\n', start);
                    StringView line = end == InvalidIndex
                        ? document.Body.SubView(start)
                        : document.Body.SubView(start, end - start);
                    if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                    {
                        line = line.SubView(0, line.Length() - 1);
                    }
                    output.Append(String(line));
                    output.Append(String("\r\n"));
                    if (end == InvalidIndex) { break; }
                    start = end + 1;
                }
            }
            return output;
        }

        /// <summary>获取指定名称的首个头字段值（大小写不敏感）。</summary>
        [[nodiscard]] static String GetHeader(const EmlDocument& document,
                                              StringView name)
        {
            for (SizeType i = 0; i < document.Headers.Count(); ++i)
            {
                if (document.Headers[i].Name.Equals(String(name),
                                                     StringComparison::OrdinalIgnoreCase))
                {
                    return document.Headers[i].Value;
                }
            }
            return String();
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }
    };
}  // namespace ASL::Formats
