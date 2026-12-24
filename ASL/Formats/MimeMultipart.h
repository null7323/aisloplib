// ============================================================================
//  ASL/Formats/MimeMultipart.h
//  MIME multipart 解析与生成（multipart/form-data、multipart/mixed 等）。
//
//    * 从 Content-Type 提取 boundary（支持引号与参数）；
//    * 解析前言/正文各部分/结尾，每部分含头部列表与原始正文；
//    * 头部名大小写不敏感查找，支持折行（以空格/Tab 续行）；
//    * `Build` 生成标准 CRLF 分隔的多段文本，可与 `Parse` 往返。
//  解析时会把 CRLF 归一化为 LF（正文按文本处理，二进制载荷请先 Base64）。
// ============================================================================
#ifndef ASL_FORMATS_MIMEMULTIPART_H
#define ASL_FORMATS_MIMEMULTIPART_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>MIME 多段中的一段。</summary>
    struct MimePart
    {
        /// <summary>头部（原始名 + 值，按出现顺序）。</summary>
        Collections::List<std::pair<String, String>> Headers;
        /// <summary>正文。</summary>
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
        /// <returns>头部值。</returns>
        [[nodiscard]] String HeaderValue(StringView name) const
        {
            const String* value = FindHeader(name);
            return value == nullptr ? String() : *value;
        }

        /// <summary>设置头部（存在则覆盖，否则追加）。</summary>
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

    /// <summary>多段 MIME 文档。</summary>
    class MimeMultipart
    {
    public:
        /// <summary>分段边界字符串（不含前导 "--"）。</summary>
        String Boundary;
        /// <summary>第一个边界之前的前言。</summary>
        String Preamble;
        /// <summary>结束边界之后的结尾。</summary>
        String Epilogue;
        /// <summary>各段。</summary>
        Collections::List<MimePart> Parts;

        /// <summary>从 Content-Type 提取 boundary 参数。</summary>
        /// <param name="contentType">Content-Type 头值。</param>
        /// <returns>边界；未找到返回空串。</returns>
        [[nodiscard]] static String ExtractBoundary(StringView contentType)
        {
            const String text = String(contentType.Data(), contentType.Length()).Trim();
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text.Data()[end] != ';') { ++end; }
                String piece(text.Data() + start, end - start);
                piece = piece.Trim();
                const SizeType equals = piece.IndexOf('=');
                if (equals != InvalidIndex)
                {
                    String key(piece.Data(), equals);
                    key = key.Trim();
                    if (MimePart::EqualsIgnoreCase(StringView(key), StringView("boundary")))
                    {
                        String value(piece.Data() + equals + 1, piece.Length() - equals - 1);
                        value = value.Trim();
                        if (value.Length() >= 2 && value.Data()[0] == '"' &&
                            value.Data()[value.Length() - 1] == '"')
                        {
                            value = String(value.Data() + 1, value.Length() - 2);
                        }
                        return value;
                    }
                }
                if (end >= text.Length()) { break; }
                start = end + 1;
            }
            return String();
        }

        /// <summary>按 Content-Type 解析多段文本。</summary>
        /// <param name="content">完整正文。</param>
        /// <param name="contentType">Content-Type 头值（需含 boundary）。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView content, StringView contentType, MimeMultipart& out)
        {
            const String boundary = ExtractBoundary(contentType);
            if (boundary.IsEmpty()) { return false; }
            return ParseWithBoundary(content, StringView(boundary), out);
        }

        /// <summary>按给定 boundary 解析多段文本。</summary>
        /// <param name="content">完整正文。</param>
        /// <param name="boundary">边界字符串。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseWithBoundary(StringView content, StringView boundary,
                                      MimeMultipart& out)
        {
            if (boundary.Length() == 0) { return false; }
            const String text = NormalizeNewlines(content);
            String marker("--");
            marker.Append(boundary);
            String closing(marker);
            closing.Append("--");
            const SizeType first = FindDelimiterLine(text, marker, 0);
            if (first == InvalidIndex) { return false; }
            MimeMultipart result;
            result.Boundary = String(boundary);
            result.Preamble = TrimTrailingNewline(String(text.Data(), first));
            SizeType cursor = LineEnd(text, first);
            if (cursor < text.Length()) { ++cursor; }
            bool closed = false;
            while (true)
            {
                const SizeType next = FindDelimiterLine(text, marker, cursor);
                if (next == InvalidIndex) { return false; }
                const String segment(text.Data() + cursor, next - cursor);
                MimePart part;
                ParsePart(TrimTrailingNewline(segment), part);
                result.Parts.PushBack(part);
                const SizeType nextLineEnd = LineEnd(text, next);
                const StringView line(text.Data() + next, nextLineEnd - next);
                closed = line.Length() >= closing.Length() &&
                         StringView(line.Data(), closing.Length()) ==
                             StringView(closing.Data(), closing.Length());
                if (closed)
                {
                    SizeType epilogueStart = nextLineEnd;
                    if (epilogueStart < text.Length()) { ++epilogueStart; }
                    result.Epilogue = String(text.Data() + epilogueStart,
                                             text.Length() - epilogueStart);
                    break;
                }
                cursor = nextLineEnd;
                if (cursor < text.Length()) { ++cursor; }
            }
            if (!closed) { return false; }
            out = std::move(result);
            return true;
        }

        /// <summary>生成 Content-Type 头值（带 boundary）。</summary>
        /// <returns>Content-Type 文本。</returns>
        [[nodiscard]] String ContentType() const
        {
            String result("multipart/form-data; boundary=");
            result.Append(Boundary);
            return result;
        }

        /// <summary>生成多段文本（CRLF 分隔）。</summary>
        /// <returns>完整正文。</returns>
        [[nodiscard]] String Build() const
        {
            String output;
            if (!Preamble.IsEmpty())
            {
                output.Append(Preamble);
                output.Append("\r\n");
            }
            const SizeType PartsCount = Parts.Count();
            for (SizeType index = 0; index < PartsCount; ++index)
            {
                output.Append("--");
                output.Append(Boundary);
                output.Append("\r\n");
                const MimePart& part = Parts[index];
                for (SizeType header = 0; header < part.Headers.Count(); ++header)
                {
                    output.Append(part.Headers[header].first);
                    output.Append(": ");
                    output.Append(part.Headers[header].second);
                    output.Append("\r\n");
                }
                output.Append("\r\n");
                output.Append(part.Body);
                output.Append("\r\n");
            }
            output.Append("--");
            output.Append(Boundary);
            output.Append("--\r\n");
            if (!Epilogue.IsEmpty()) { output.Append(Epilogue); }
            return output;
        }

    private:
        /// <summary>把 CRLF 归一化为 LF。</summary>
        /// <param name="text">输入。</param>
        /// <returns>归一化文本。</returns>
        static String NormalizeNewlines(StringView text)
        {
            String result;
            result.Reserve(text.Length());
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

        /// <summary>查找位于行首的边界标记。</summary>
        /// <param name="text">归一化文本。</param>
        /// <param name="marker">标记（"--boundary"）。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>行首下标；未找到返回 InvalidIndex。</returns>
        static SizeType FindDelimiterLine(const String& text, const String& marker,
                                          SizeType start)
        {
            SizeType index = start;
            while (index <= text.Length())
            {
                const SizeType found = text.IndexOf(StringView(marker), index);
                if (found == InvalidIndex) { return InvalidIndex; }
                if (found == 0 || text.Data()[found - 1] == '\n') { return found; }
                index = found + 1;
            }
            return InvalidIndex;
        }

        /// <summary>返回行尾（'\n' 或文本长度）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">行首下标。</param>
        /// <returns>行尾下标。</returns>
        static SizeType LineEnd(const String& text, SizeType start)
        {
            const SizeType found = text.IndexOf('\n', start);
            return found == InvalidIndex ? text.Length() : found;
        }

        /// <summary>去掉末尾一个换行（"\n" 或 "\r\n"）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>去尾换行后的文本。</returns>
        static String TrimTrailingNewline(const String& text)
        {
            SizeType length = text.Length();
            if (length > 0 && text.Data()[length - 1] == '\n') { --length; }
            if (length > 0 && text.Data()[length - 1] == '\r') { --length; }
            return String(text.Data(), length);
        }

        /// <summary>解析单段（头部 + 正文）。</summary>
        /// <param name="segment">去尾换行的段文本。</param>
        /// <param name="part">输出。</param>
        static void ParsePart(const String& segment, MimePart& part)
        {
            const SizeType separator = FindHeaderSeparator(segment);
            const String headerBlock = separator == InvalidIndex
                                           ? segment
                                           : String(segment.Data(), separator);
            if (separator != InvalidIndex)
            {
                SizeType bodyStart = separator;
                if (bodyStart < segment.Length() && segment.Data()[bodyStart] == '\n')
                {
                    ++bodyStart;
                    if (bodyStart < segment.Length() && segment.Data()[bodyStart] == '\n')
                    {
                        ++bodyStart;
                    }
                }
                part.Body = String(segment.Data() + bodyStart,
                                   segment.Length() - bodyStart);
            }
            SizeType index = 0;
            String current;
            const auto flush = [&part, &current]()
            {
                if (current.IsEmpty()) { return; }
                const SizeType colon = current.IndexOf(':');
                if (colon == InvalidIndex)
                {
                    current = String();
                    return;
                }
                String name(current.Data(), colon);
                name = name.Trim();
                String value(current.Data() + colon + 1, current.Length() - colon - 1);
                value = value.Trim();
                part.Headers.PushBack({ name, value });
                current = String();
            };
            while (index <= headerBlock.Length())
            {
                const SizeType end = [&headerBlock, index]()
                {
                    const SizeType found = headerBlock.IndexOf('\n', index);
                    return found == InvalidIndex ? headerBlock.Length() : found;
                }();
                const StringView line(headerBlock.Data() + index, end - index);
                if (line.Length() > 0 && (line.Data()[0] == ' ' || line.Data()[0] == '\t'))
                {
                    String continuation = String(line).Trim();
                    if (!current.IsEmpty() && !continuation.IsEmpty())
                    {
                        current.PushBack(' ');
                        current.Append(continuation);
                    }
                }
                else
                {
                    flush();
                    current = String(line);
                }
                if (end >= headerBlock.Length()) { break; }
                index = end + 1;
            }
            flush();
        }

        /// <summary>查找头部与正文之间的空行位置（返回空行第一个 '\n' 的下标）。</summary>
        /// <param name="text">段文本。</param>
        /// <returns>下标；没有正文返回 InvalidIndex。</returns>
        static SizeType FindHeaderSeparator(const String& text)
        {
            // 段以空行开头：没有头部，空行即为分隔符
            if (text.Length() > 0 && text.Data()[0] == '\n') { return 0; }
            for (SizeType index = 0; index + 1 < text.Length(); ++index)
            {
                if (text.Data()[index] != '\n') { continue; }
                if (text.Data()[index + 1] == '\n') { return index; }
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_MIMEMULTIPART_H
