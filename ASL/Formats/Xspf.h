// ============================================================================
//  ASL/Formats/Xspf.h
//  XSPF（XML Shareable Playlist Format）播放列表读写
//
//    * playlist/title、playlist/creator、trackList/track 的 location/title/creator/duration；
//    * 解析支持 XML 声明、注释、CDATA、命名空间前缀与实体解码；
//    * duration 为毫秒非负整数；缺 location 的 track 报错；
//    * 写出规范 XSPF 1.0 文档并转义 XML 特殊字符。
// ============================================================================
#ifndef ASL_FORMATS_XSPF_H
#define ASL_FORMATS_XSPF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>XSPF 曲目。</summary>
    struct XspfTrack final
    {
        /// <summary>媒体位置 URI。</summary>
        String Location;
        /// <summary>标题。</summary>
        String Title;
        /// <summary>创作者。</summary>
        String Creator;
        /// <summary>时长毫秒；-1 表示未提供。</summary>
        Int32 DurationMs = -1;
    };

    /// <summary>XSPF 播放列表。</summary>
    struct XspfPlaylist final
    {
        /// <summary>列表标题。</summary>
        String Title;
        /// <summary>列表创作者。</summary>
        String Creator;
        /// <summary>曲目列表。</summary>
        Collections::List<XspfTrack> Tracks;
    };

    /// <summary>XSPF 读写器。</summary>
    class Xspf final
    {
    public:
        /// <summary>解析 XSPF 文档。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, XspfPlaylist& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            XspfPlaylist result;
            Collections::List<String> stack;
            String textBuffer;
            bool sawRoot = false;
            bool inTrack = false;
            SizeType pos = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                if (text[pos] != '<')
                {
                    SizeType end = pos;
                    while (end < text.Length() && text[end] != '<') { ++end; }
                    textBuffer.Append(DecodeEntities(
                        StringView(text.Data() + pos, end - pos)));
                    pos = end;
                    continue;
                }
                if (StartsWithAt(text, pos, "<!--"))
                {
                    const SizeType close = FindAt(text, pos + 4, "-->");
                    if (close == InvalidIndex) { return Fail(error, "unterminated comment"); }
                    pos = close + 3;
                    continue;
                }
                if (StartsWithAt(text, pos, "<![CDATA["))
                {
                    const SizeType close = FindAt(text, pos + 9, "]]>");
                    if (close == InvalidIndex) { return Fail(error, "unterminated CDATA"); }
                    textBuffer.Append(StringView(text.Data() + pos + 9, close - pos - 9));
                    pos = close + 3;
                    continue;
                }
                const SizeType close = FindTagEnd(text, pos + 1);
                if (close == InvalidIndex) { return Fail(error, "unterminated tag"); }
                SizeType cursor = pos + 1;
                bool closing = false;
                if (cursor < close && text[cursor] == '/')
                {
                    closing = true;
                    ++cursor;
                }
                if (cursor >= close || text[cursor] == '!' || text[cursor] == '?')
                {
                    pos = close + 1;
                    continue;
                }
                SizeType nameEnd = cursor;
                while (nameEnd < close && text[nameEnd] != ' ' && text[nameEnd] != '\t' &&
                       text[nameEnd] != '\r' && text[nameEnd] != '\n' && text[nameEnd] != '/')
                {
                    ++nameEnd;
                }
                String name = LocalName(StringView(text.Data() + cursor, nameEnd - cursor));
                const bool selfClosing = close > pos && text[close - 1] == '/';
                if (name.IsEmpty()) { return Fail(error, "empty tag name"); }
                if (closing)
                {
                    if (stack.IsEmpty() || stack[stack.Count() - 1] != name)
                    {
                        return Fail(error, "mismatched closing tag");
                    }
                    const bool topTrackField = stack.Count() >= 2 &&
                                               stack[stack.Count() - 2] == String("track");
                    const bool topPlaylistField = stack.Count() == 2 &&
                                                  stack[0] == String("playlist");
                    String value = textBuffer;
                    textBuffer = String();
                    if (topTrackField && inTrack)
                    {
                        XspfTrack& track = result.Tracks[result.Tracks.Count() - 1];
                        if (name == String("location")) { track.Location = value; }
                        else if (name == String("title")) { track.Title = value; }
                        else if (name == String("creator")) { track.Creator = value; }
                        else if (name == String("duration"))
                        {
                            Int32 duration = 0;
                            if (!ParseInt(StringView(value), duration) || duration < 0)
                            {
                                return Fail(error, "invalid duration");
                            }
                            track.DurationMs = duration;
                        }
                    }
                    else if (topPlaylistField)
                    {
                        if (name == String("title")) { result.Title = value; }
                        else if (name == String("creator")) { result.Creator = value; }
                    }
                    if (name == String("track")) { inTrack = false; }
                    stack.PopBack();
                }
                else
                {
                    if (stack.IsEmpty() && name != String("playlist"))
                    {
                        return Fail(error, "root element must be playlist");
                    }
                    if (stack.IsEmpty()) { sawRoot = true; }
                    textBuffer = String();
                    if (name == String("track"))
                    {
                        const SizeType parent = stack.Count();
                        if (parent < 2 || stack[parent - 1] != String("trackList"))
                        {
                            return Fail(error, "track outside trackList");
                        }
                        if (inTrack) { return Fail(error, "nested track"); }
                        result.Tracks.PushBack(XspfTrack());
                        inTrack = true;
                    }
                    if (!selfClosing) { stack.PushBack(name); }
                    else if (name == String("track"))
                    {
                        return Fail(error, "track must not be self-closing");
                    }
                }
                pos = close + 1;
            }
            if (!stack.IsEmpty()) { return Fail(error, "unclosed element"); }
            if (!sawRoot) { return Fail(error, "missing playlist element"); }
            for (const XspfTrack& track : result.Tracks)
            {
                if (track.Location.IsEmpty())
                {
                    return Fail(error, "track missing location");
                }
            }
            output = result;
            return true;
        }

        /// <summary>写出 XSPF 文档。</summary>
        /// <param name="playlist">播放列表。</param>
        /// <returns>XML 文本；曲目缺 location 或 duration 非法时返回空串。</returns>
        [[nodiscard]] static String Write(const XspfPlaylist& playlist)
        {
            for (const XspfTrack& track : playlist.Tracks)
            {
                if (track.Location.IsEmpty() || track.DurationMs < -1) { return String(); }
            }
            String out("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                       "<playlist version=\"1\" xmlns=\"http://xspf.org/ns/0/\">\n");
            AppendTag(out, 1, String("title"), playlist.Title);
            AppendTag(out, 1, String("creator"), playlist.Creator);
            out.Append(String("  <trackList>\n"));
            for (const XspfTrack& track : playlist.Tracks)
            {
                out.Append(String("    <track>\n"));
                AppendTag(out, 3, String("location"), track.Location);
                AppendTag(out, 3, String("title"), track.Title);
                AppendTag(out, 3, String("creator"), track.Creator);
                if (track.DurationMs >= 0)
                {
                    out.Append(String("      <duration>"));
                    out.Append(ToString(track.DurationMs));
                    out.Append(String("</duration>\n"));
                }
                out.Append(String("    </track>\n"));
            }
            out.Append(String("  </trackList>\n</playlist>\n"));
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool StartsWithAt(StringView text, SizeType pos,
                                               const char* token)
        {
            SizeType index = 0;
            while (token[index] != '\0')
            {
                if (pos + index >= text.Length() || text[pos + index] != token[index])
                {
                    return false;
                }
                ++index;
            }
            return true;
        }

        [[nodiscard]] static SizeType FindAt(StringView text, SizeType start,
                                             const char* token)
        {
            SizeType length = 0;
            while (token[length] != '\0') { ++length; }
            for (SizeType pos = start; pos + length <= text.Length(); ++pos)
            {
                if (StartsWithAt(text, pos, token)) { return pos; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static SizeType FindTagEnd(StringView text, SizeType start)
        {
            char quote = 0;
            for (SizeType pos = start; pos < text.Length(); ++pos)
            {
                const char ch = text[pos];
                if (quote != 0)
                {
                    if (ch == quote) { quote = 0; }
                }
                else if (ch == '"' || ch == '\'') { quote = ch; }
                else if (ch == '>') { return pos; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static String LocalName(StringView raw)
        {
            const SizeType colon = raw.IndexOf(':');
            const StringView local = colon == InvalidIndex
                                         ? raw
                                         : StringView(raw.Data() + colon + 1,
                                                      raw.Length() - colon - 1);
            String out;
            for (SizeType index = 0; index < local.Length(); ++index)
            {
                const char ch = local[index];
                if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                    (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.')
                {
                    out.PushBack(ch);
                }
            }
            return out;
        }

        [[nodiscard]] static String DecodeEntities(StringView text)
        {
            String out;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] != '&') { out.PushBack(text[index]); continue; }
                const SizeType semi = text.IndexOf(';', index + 1);
                if (semi == InvalidIndex || semi - index > 10)
                {
                    out.PushBack('&');
                    continue;
                }
                const StringView name(text.Data() + index + 1, semi - index - 1);
                char ch = 0;
                if (name == StringView("amp")) { ch = '&'; }
                else if (name == StringView("lt")) { ch = '<'; }
                else if (name == StringView("gt")) { ch = '>'; }
                else if (name == StringView("quot")) { ch = '"'; }
                else if (name == StringView("apos")) { ch = '\''; }
                if (ch != 0)
                {
                    out.PushBack(ch);
                    index = semi;
                    continue;
                }
                if (name.Length() > 1 && name[0] == '#')
                {
                    Int32 code = 0;
                    bool hex = name.Length() > 2 && (name[1] == 'x' || name[1] == 'X');
                    for (SizeType k = 1 + (hex ? 1 : 0); k < name.Length(); ++k)
                    {
                        char digit = name[k];
                        int value = -1;
                        if (digit >= '0' && digit <= '9') { value = digit - '0'; }
                        else if (hex && digit >= 'a' && digit <= 'f') { value = 10 + digit - 'a'; }
                        else if (hex && digit >= 'A' && digit <= 'F') { value = 10 + digit - 'A'; }
                        if (value < 0) { code = -1; break; }
                        code = code * (hex ? 16 : 10) + value;
                        if (code > 0x10FFFF) { code = -1; break; }
                    }
                    if (code > 0 && code <= 0x10FFFF)
                    {
                        AppendUtf8(out, code);
                        index = semi;
                        continue;
                    }
                }
                out.PushBack('&');
            }
            return out;
        }

        static void AppendUtf8(String& out, Int32 code)
        {
            if (code < 0x80) { out.PushBack(static_cast<char>(code)); }
            else if (code < 0x800)
            {
                out.PushBack(static_cast<char>(0xC0 | (code >> 6)));
                out.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
            }
            else if (code < 0x10000)
            {
                out.PushBack(static_cast<char>(0xE0 | (code >> 12)));
                out.PushBack(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                out.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
            }
            else
            {
                out.PushBack(static_cast<char>(0xF0 | (code >> 18)));
                out.PushBack(static_cast<char>(0x80 | ((code >> 12) & 0x3F)));
                out.PushBack(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                out.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
            }
        }

        [[nodiscard]] static String EscapeXml(StringView text)
        {
            String out;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                switch (text[index])
                {
                case '&': out.Append(String("&amp;")); break;
                case '<': out.Append(String("&lt;")); break;
                case '>': out.Append(String("&gt;")); break;
                case '"': out.Append(String("&quot;")); break;
                case '\'': out.Append(String("&apos;")); break;
                default: out.PushBack(text[index]); break;
                }
            }
            return out;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
        {
            if (text.IsEmpty()) { return false; }
            Int64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10 + (ch - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(value);
            return true;
        }

        [[nodiscard]] static String ToString(Int32 value)
        {
            char buffer[16];
            int length = 0;
            unsigned int number = static_cast<unsigned int>(value);
            if (number == 0) { buffer[length++] = '0'; }
            while (number > 0)
            {
                buffer[length++] = static_cast<char>('0' + number % 10);
                number /= 10;
            }
            String out;
            while (length > 0) { out.PushBack(buffer[--length]); }
            return out;
        }

        static void AppendTag(String& out, int indent, const String& name,
                              const String& value)
        {
            if (value.IsEmpty()) { return; }
            for (int i = 0; i < indent; ++i) { out.Append(String("  ")); }
            out.Append(String("<") + name + String(">"));
            out.Append(EscapeXml(StringView(value)));
            out.Append(String("</") + name + String(">\n"));
        }
    };
}  // namespace ASL::Formats
#endif
