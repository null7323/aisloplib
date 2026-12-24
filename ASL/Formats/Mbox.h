// ============================================================================
//  ASL/Formats/Mbox.h
//  mbox 邮件夹拆分与合并（mboxrd 变体）。
//
//    * 以行首 "From "（且位于文件开头或空行之后）作为消息分隔；
//    * 每封邮件：From_ 行 + 头部（支持折行）+ 空行 + 正文；
//    * 合并时正文中以 "From " 开头的行加 '>' 转义，拆分时还原一层（mboxrd）；
//    * 头部名大小写不敏感查找；CRLF 在解析时归一化为 LF。
// ============================================================================
#ifndef ASL_FORMATS_MBOX_H
#define ASL_FORMATS_MBOX_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>单封邮件。</summary>
    struct MboxMessage
    {
        /// <summary>From_ 行（不含换行）。</summary>
        String FromLine;
        /// <summary>头部（名称 + 值）。</summary>
        Collections::List<std::pair<String, String>> Headers;
        /// <summary>正文（行间以 '\n' 分隔，不含结尾换行）。</summary>
        String Body;

        /// <summary>按名称查找头部（大小写不敏感）。</summary>
        /// <param name="name">头部名。</param>
        /// <returns>值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const String* FindHeader(StringView name) const
        {
            const SizeType HeadersCount = Headers.Count();
            for (SizeType index = 0; index < HeadersCount; ++index)
            {
                if (EqualsIgnoreCase(StringView(Headers[index].first), name))
                {
                    return &Headers[index].second;
                }
            }
            return nullptr;
        }

        /// <summary>取头部值（不存在返回空串）。</summary>
        /// <param name="name">头部名。</param>
        /// <returns>值。</returns>
        [[nodiscard]] String HeaderValue(StringView name) const
        {
            const String* value = FindHeader(name);
            return value == nullptr ? String() : *value;
        }

        /// <summary>设置头部（存在则覆盖）。</summary>
        /// <param name="name">头部名。</param>
        /// <param name="value">值。</param>
        void SetHeader(StringView name, StringView value)
        {
            for (SizeType index = 0; index < Headers.Count(); ++index)
            {
                if (EqualsIgnoreCase(StringView(Headers[index].first), name))
                {
                    Headers[index].second = String(value);
                    return;
                }
            }
            Headers.PushBack({ String(name), String(value) });
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left.Data()[index];
                char b = right.Data()[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };

    /// <summary>mbox 邮件夹编解码器。</summary>
    class Mbox
    {
    public:
        /// <summary>拆分 mbox 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="out">输出消息列表（会先清空）。</param>
        /// <returns>格式合法返回 true；无 From_ 行返回 false。</returns>
        static bool Split(StringView text, Collections::List<MboxMessage>& out)
        {
            const String normalized = NormalizeNewlines(text);
            if (normalized.IsEmpty())
            {
                out.Clear();
                return true;
            }
            Collections::List<MboxMessage> result;
            MboxMessage current;
            bool haveMessage = false;
            bool inHeaders = true;
            bool bodyStarted = false;
            String body;
            String headerLine;
            bool previousBlank = true;
            SizeType index = 0;
            const auto flushHeader = [&current, &headerLine]()
            {
                if (headerLine.IsEmpty()) { return; }
                const SizeType colon = headerLine.IndexOf(':');
                if (colon != InvalidIndex)
                {
                    String name(headerLine.Data(), colon);
                    name = name.Trim();
                    String value(headerLine.Data() + colon + 1,
                                 headerLine.Length() - colon - 1);
                    value = value.Trim();
                    current.Headers.PushBack({ name, value });
                }
                headerLine = String();
            };
            const auto flushBody = [&body, &current]()
            {
                current.Body = body;
                body = String();
            };
            const auto finish = [&result, &current, &haveMessage, &body, &headerLine,
                                 &flushHeader, &flushBody]()
            {
                if (!haveMessage) { return; }
                flushHeader();
                flushBody();
                while (!current.Body.IsEmpty() &&
                       current.Body.Data()[current.Body.Length() - 1] == '\n')
                {
                    current.Body = String(current.Body.Data(), current.Body.Length() - 1);
                }
                result.PushBack(current);
                current = MboxMessage();
                haveMessage = false;
            };
            while (index <= normalized.Length())
            {
                SizeType end = index;
                while (end < normalized.Length() && normalized.Data()[end] != '\n')
                {
                    ++end;
                }
                String line(normalized.Data() + index, end - index);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = String(line.Data(), line.Length() - 1);
                }
                const bool isFrom = line.StartsWith(String("From "));
                if (isFrom && previousBlank)
                {
                    finish();
                    current.FromLine = line;
                    haveMessage = true;
                    inHeaders = true;
                    bodyStarted = false;
                    headerLine = String();
                    body = String();
                }
                else if (haveMessage)
                {
                    if (inHeaders)
                    {
                        if (line.IsEmpty())
                        {
                            flushHeader();
                            inHeaders = false;
                            bodyStarted = true;
                        }
                        else if (line.Data()[0] == ' ' || line.Data()[0] == '\t')
                        {
                            String continuation(line);
                            continuation = continuation.Trim();
                            if (!headerLine.IsEmpty() && !continuation.IsEmpty())
                            {
                                headerLine.PushBack(' ');
                                headerLine.Append(continuation);
                            }
                        }
                        else
                        {
                            flushHeader();
                            headerLine = line;
                        }
                    }
                    else if (bodyStarted)
                    {
                        String bodyLine(line);
                        // mboxrd：还原一层 >From 转义
                        if (bodyLine.StartsWith(String(">From ")))
                        {
                            bodyLine = String(bodyLine.Data() + 1, bodyLine.Length() - 1);
                        }
                        if (!body.IsEmpty()) { body.PushBack('\n'); }
                        body.Append(bodyLine);
                    }
                }
                else if (!line.IsEmpty())
                {
                    return false;   // 首行不是 From_ 行
                }
                previousBlank = line.IsEmpty();
                if (end >= normalized.Length()) { break; }
                index = end + 1;
            }
            finish();
            if (result.Count() == 0) { return false; }
            out = std::move(result);
            return true;
        }

        /// <summary>合并邮件为 mbox 文本（CRLF 前的 LF 分隔，正文转义 From 行）。</summary>
        /// <param name="messages">消息列表。</param>
        /// <returns>mbox 文本。</returns>
        static String Join(const Collections::List<MboxMessage>& messages)
        {
            String output;
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                const MboxMessage& message = messages[index];
                output.Append(message.FromLine.IsEmpty()
                                  ? String("From nobody@localhost Thu Jan  1 00:00:00 1970")
                                  : message.FromLine);
                output.PushBack('\n');
                for (SizeType header = 0; header < message.Headers.Count(); ++header)
                {
                    output.Append(message.Headers[header].first);
                    output.Append(": ");
                    output.Append(message.Headers[header].second);
                    output.PushBack('\n');
                }
                output.PushBack('\n');
                SizeType start = 0;
                while (start <= message.Body.Length())
                {
                    SizeType end = start;
                    while (end < message.Body.Length() && message.Body.Data()[end] != '\n')
                    {
                        ++end;
                    }
                    const StringView line(message.Body.Data() + start, end - start);
                    if (line.Length() >= 5 && StringView(line.Data(), 5) == StringView("From "))
                    {
                        output.PushBack('>');
                    }
                    output.Append(line);
                    output.PushBack('\n');
                    if (end >= message.Body.Length()) { break; }
                    start = end + 1;
                }
                output.PushBack('\n');
            }
            return output;
        }

    private:
        /// <summary>CRLF 归一化为 LF。</summary>
        /// <param name="text">输入。</param>
        /// <returns>归一化文本。</returns>
        static String NormalizeNewlines(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text.Data()[index] == '\r' && index + 1 < text.Length() &&
                    text.Data()[index + 1] == '\n')
                {
                    continue;
                }
                result.PushBack(text.Data()[index]);
            }
            return result;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_MBOX_H
