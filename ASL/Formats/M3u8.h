// ============================================================================
//  ASL/Formats/M3u8.h
//  HLS M3U8 播放列表读写
//
//    * 解析 #EXTM3U 头、版本/目标时长/ENDLIST；
//    * 支持 #EXTINF 媒体段与 #EXT-X-STREAM-INF master 变体；
//    * 忽略其他标签与注释，写出规范形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_M3U8_H
#define ASL_FORMATS_M3U8_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>M3U8 媒体段。</summary>
    struct M3u8Segment final
    {
        /// <summary>段时长（秒）。</summary>
        double Duration = 0;
        /// <summary>段标题；可空。</summary>
        String Title;
        /// <summary>段 URI。</summary>
        String Uri;
    };

    /// <summary>M3U8 master 变体。</summary>
    struct M3u8Variant final
    {
        /// <summary>带宽（bit/s）。</summary>
        UInt32 Bandwidth = 0;
        /// <summary>分辨率文本，如 1280x720；可空。</summary>
        String Resolution;
        /// <summary>编解码器列表；可空。</summary>
        String Codecs;
        /// <summary>变体播放列表 URI。</summary>
        String Uri;
    };

    /// <summary>M3U8 播放列表。</summary>
    struct M3u8Playlist final
    {
        /// <summary>是否为 master 列表。</summary>
        bool Master = false;
        /// <summary>EXT-X-VERSION 值；0 表示未声明。</summary>
        Int32 Version = 0;
        /// <summary>EXT-X-TARGETDURATION 值；0 表示未声明。</summary>
        Int32 TargetDuration = 0;
        /// <summary>是否声明 ENDLIST。</summary>
        bool EndList = false;
        /// <summary>媒体段列表。</summary>
        Collections::List<M3u8Segment> Segments;
        /// <summary>master 变体列表。</summary>
        Collections::List<M3u8Variant> Variants;
    };

    /// <summary>M3U8 解析与写出。</summary>
    class M3u8 final
    {
    public:
        /// <summary>解析 M3U8 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, M3u8Playlist& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            M3u8Playlist playlist;
            String pendingTag;
            bool sawHeader = false;
            Int32 lineNumber = 0;
            SizeType start = 0;
            while (start <= text.Length())
            {
                ++lineNumber;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n')
                {
                    start = end + 2;
                }
                else if (end < text.Length())
                {
                    start = end + 1;
                }
                else
                {
                    start = text.Length() + 1;
                }
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                if (lineNumber == 1 && line.Length() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF)
                {
                    line = StringView(line.Data() + 3, line.Length() - 3);
                }
                if (!sawHeader)
                {
                    if (line != StringView("#EXTM3U"))
                    {
                        return Fail(error, lineNumber, "missing #EXTM3U");
                    }
                    sawHeader = true;
                    continue;
                }
                if (line[0] == '#')
                {
                    if (line.StartsWith(StringView("#EXT-X-VERSION:")))
                    {
                        if (!ParseInt32(StringView(line.Data() + 15, line.Length() - 15),
                                        playlist.Version) || playlist.Version < 1)
                        {
                            return Fail(error, lineNumber, "invalid VERSION");
                        }
                    }
                    else if (line.StartsWith(StringView("#EXT-X-TARGETDURATION:")))
                    {
                        if (!ParseInt32(StringView(line.Data() + 22, line.Length() - 22),
                                        playlist.TargetDuration) || playlist.TargetDuration < 1)
                        {
                            return Fail(error, lineNumber, "invalid TARGETDURATION");
                        }
                    }
                    else if (line == StringView("#EXT-X-ENDLIST"))
                    {
                        playlist.EndList = true;
                    }
                    else if (line.StartsWith(StringView("#EXTINF:")))
                    {
                        if (!pendingTag.IsEmpty()) { return Fail(error, lineNumber, "nested tag"); }
                        pendingTag = String(line);
                    }
                    else if (line.StartsWith(StringView("#EXT-X-STREAM-INF:")))
                    {
                        if (!pendingTag.IsEmpty()) { return Fail(error, lineNumber, "nested tag"); }
                        playlist.Master = true;
                        pendingTag = String(line);
                    }
                    continue;
                }
                if (pendingTag.IsEmpty()) { continue; }
                if (pendingTag.StartsWith(StringView("#EXTINF:")))
                {
                    const StringView body(StringView(pendingTag).SubView(8));
                    const SizeType comma = body.IndexOf(',');
                    if (comma == InvalidIndex) { return Fail(error, lineNumber, "invalid EXTINF"); }
                    M3u8Segment segment;
                    double duration = 0;
                    if (!Parsedouble(StringView(body.Data(), comma), duration) || duration < 0)
                    {
                        return Fail(error, lineNumber, "invalid EXTINF duration");
                    }
                    segment.Duration = duration;
                    segment.Title = String(StringView(body.Data() + comma + 1,
                                                      body.Length() - comma - 1));
                    segment.Uri = String(line);
                    playlist.Segments.PushBack(std::move(segment));
                }
                else
                {
                    const StringView attributes(StringView(pendingTag).SubView(18));
                    M3u8Variant variant;
                    if (!ParseAttributes(attributes, variant, lineNumber, error))
                    {
                        return false;
                    }
                    variant.Uri = String(line);
                    playlist.Variants.PushBack(std::move(variant));
                }
                pendingTag.Clear();
            }
            if (!sawHeader) { return Fail(error, 0, "missing #EXTM3U"); }
            if (!pendingTag.IsEmpty()) { return Fail(error, 0, "tag without URI"); }
            if (playlist.Master && playlist.Segments.Count() != 0)
            {
                return Fail(error, 0, "mixed master and media playlist");
            }
            output = std::move(playlist);
            return true;
        }

        /// <summary>写出 M3U8 文本。</summary>
        /// <param name="playlist">播放列表。</param>
        /// <returns>M3U8 文本；URI 缺失或主/媒体列表混用时返回空串。</returns>
        [[nodiscard]] static String Write(const M3u8Playlist& playlist)
        {
            if (playlist.Master && playlist.Segments.Count() != 0) { return String(); }
            String output;
            output.Append(String("#EXTM3U\n"));
            if (playlist.Version > 0)
            {
                output.Append(String("#EXT-X-VERSION:"));
                AppendInt32(output, playlist.Version);
                output.Append(String("\n"));
            }
            if (playlist.TargetDuration > 0)
            {
                output.Append(String("#EXT-X-TARGETDURATION:"));
                AppendInt32(output, playlist.TargetDuration);
                output.Append(String("\n"));
            }
            for (const M3u8Variant& variant : playlist.Variants)
            {
                if (variant.Uri.IsEmpty() || variant.Bandwidth == 0) { return String(); }
                output.Append(String("#EXT-X-STREAM-INF:BANDWIDTH="));
                AppendInt32(output, static_cast<Int32>(variant.Bandwidth));
                if (!variant.Resolution.IsEmpty())
                {
                    output.Append(String(",RESOLUTION="));
                    output.Append(variant.Resolution);
                }
                if (!variant.Codecs.IsEmpty())
                {
                    output.Append(String(",CODECS=\""));
                    output.Append(variant.Codecs);
                    output.Append(String("\""));
                }
                output.Append(String("\n"));
                output.Append(variant.Uri);
                output.Append(String("\n"));
            }
            for (const M3u8Segment& segment : playlist.Segments)
            {
                if (segment.Uri.IsEmpty()) { return String(); }
                output.Append(String("#EXTINF:"));
                Appenddouble(output, segment.Duration);
                output.Append(String(","));
                output.Append(segment.Title);
                output.Append(String("\n"));
                output.Append(segment.Uri);
                output.Append(String("\n"));
            }
            if (playlist.EndList) { output.Append(String("#EXT-X-ENDLIST\n")); }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            if (line > 0)
            {
                String text("line ");
                AppendInt32(text, line);
                text.Append(String(": "));
                text.Append(String(message));
                *error = std::move(text);
            }
            else
            {
                *error = String(message);
            }
            return false;
        }

        [[nodiscard]] static bool ParseAttributes(StringView attributes, M3u8Variant& variant,
                                                   Int32 line, String* error)
        {
            SizeType start = 0;
            while (start <= attributes.Length())
            {
                SizeType comma = InvalidIndex;
                bool quoted = false;
                for (SizeType i = start; i < attributes.Length(); ++i)
                {
                    const char ch = attributes[i];
                    if (ch == '"') { quoted = !quoted; continue; }
                    if (ch == ',' && !quoted) { comma = i; break; }
                }
                const StringView part = comma == InvalidIndex
                                            ? StringView(attributes.Data() + start,
                                                         attributes.Length() - start)
                                            : StringView(attributes.Data() + start, comma - start);
                const SizeType equals = part.IndexOf('=');
                if (equals != InvalidIndex)
                {
                    const StringView key = StringView(part.Data(), equals).Trim();
                    StringView value = StringView(part.Data() + equals + 1,
                                                  part.Length() - equals - 1).Trim();
                    if (value.Length() >= 2 && value[0] == '"' &&
                        value[value.Length() - 1] == '"')
                    {
                        value = StringView(value.Data() + 1, value.Length() - 2);
                    }
                    if (key == StringView("BANDWIDTH"))
                    {
                        UInt32 bandwidth = 0;
                        if (!ParseUInt32(value, bandwidth) || bandwidth == 0)
                        {
                            return Fail(error, line, "invalid BANDWIDTH");
                        }
                        variant.Bandwidth = bandwidth;
                    }
                    else if (key == StringView("RESOLUTION"))
                    {
                        variant.Resolution = String(value);
                    }
                    else if (key == StringView("CODECS"))
                    {
                        variant.Codecs = String(value);
                    }
                }
                if (comma == InvalidIndex) { break; }
                start = comma + 1;
            }
            if (variant.Bandwidth == 0) { return Fail(error, line, "missing BANDWIDTH"); }
            return true;
        }

        [[nodiscard]] static bool ParseInt32(StringView text, Int32& output)
        {
            if (text.IsEmpty()) { return false; }
            Int64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10 + (ch - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(value);
            return true;
        }

        [[nodiscard]] static bool ParseUInt32(StringView text, UInt32& output)
        {
            Int32 value = 0;
            if (!ParseInt32(text, value)) { return false; }
            output = static_cast<UInt32>(value);
            return true;
        }

        [[nodiscard]] static bool Parsedouble(StringView text, double& output)
        {
            if (text.IsEmpty()) { return false; }
            Int64 whole = 0;
            SizeType i = 0;
            while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
            {
                whole = whole * 10 + (text[i] - '0');
                ++i;
            }
            double value = static_cast<double>(whole);
            if (i < text.Length() && text[i] == '.')
            {
                ++i;
                double scale = 0.1;
                bool digits = false;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    value += static_cast<double>(text[i] - '0') * scale;
                    scale *= 0.1;
                    ++i;
                    digits = true;
                }
                if (!digits) { return false; }
            }
            if (i != text.Length()) { return false; }
            output = value;
            return true;
        }

        static void AppendInt32(String& output, Int32 value)
        {
            char buffer[16];
            int length = 0;
            const bool negative = value < 0;
            unsigned int number = negative ? static_cast<unsigned int>(-(value + 1)) + 1u
                                           : static_cast<unsigned int>(value);
            if (number == 0) { buffer[length++] = '0'; }
            while (number > 0)
            {
                buffer[length++] = static_cast<char>('0' + number % 10);
                number /= 10;
            }
            if (negative) { output.PushBack('-'); }
            while (length > 0) { output.PushBack(buffer[--length]); }
        }

        static void Appenddouble(String& output, double value)
        {
            if (value < 0) { return; }
            const Int32 whole = static_cast<Int32>(value);
            AppendInt32(output, whole);
            const double fraction = value - static_cast<double>(whole);
            if (fraction <= 0.000001) { return; }
            output.PushBack('.');
            double scaled = fraction;
            for (int i = 0; i < 3; ++i)
            {
                scaled *= 10.0;
                const Int32 digit = static_cast<Int32>(scaled);
                output.PushBack(static_cast<char>('0' + digit));
                scaled -= static_cast<double>(digit);
            }
        }
    };
}  // namespace ASL::Formats
#endif
