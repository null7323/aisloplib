// ============================================================================
//  ASL/Formats/Lrc.h
//  LRC 歌词文件读写
//
//    * 元数据标签 [ti:] [ar:] [al:] [by:] [offset:]；
//    * 时间标签 [mm:ss.xx] 或 [mm:ss.xxx]，同一行可带多个时间标签；
//    * 解析保留行顺序与原始毫秒精度，写出统一为 mm:ss.xx（截断到 10ms）；
//    * 非法时间标签（秒 >= 60、非数字）报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_LRC_H
#define ASL_FORMATS_LRC_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>一行带时间戳的歌词。</summary>
    struct LrcLine final
    {
        /// <summary>时间（毫秒，相对歌曲开头）。</summary>
        Int32 TimeMs = 0;
        /// <summary>歌词文本。</summary>
        String Text;
    };

    /// <summary>LRC 歌词文档。</summary>
    struct LrcDocument final
    {
        /// <summary>标题 [ti]。</summary>
        String Title;
        /// <summary>艺术家 [ar]。</summary>
        String Artist;
        /// <summary>专辑 [al]。</summary>
        String Album;
        /// <summary>制作者 [by]。</summary>
        String By;
        /// <summary>偏移毫秒 [offset]。</summary>
        Int32 OffsetMs = 0;
        /// <summary>歌词行。</summary>
        Collections::List<LrcLine> Lines;
    };

    /// <summary>LRC 读写器。</summary>
    class Lrc final
    {
    public:
        /// <summary>解析 LRC 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, LrcDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            LrcDocument doc;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n')
                {
                    start = end + 2;
                }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }

                SizeType cursor = 0;
                Collections::List<Int32> times;
                bool malformed = false;
                while (cursor < line.Length() && line[cursor] == '[')
                {
                    const SizeType close = line.IndexOf(']', cursor + 1);
                    if (close == InvalidIndex)
                    {
                        malformed = true;
                        break;
                    }
                    const StringView body(line.Data() + cursor + 1, close - cursor - 1);
                    const SizeType colon = body.IndexOf(':');
                    if (colon == InvalidIndex)
                    {
                        malformed = true;
                        break;
                    }
                    const StringView key(body.Data(), colon);
                    const StringView value(body.Data() + colon + 1, body.Length() - colon - 1);
                    if (IsAllDigits(key) && value.Contains('.'))
                    {
                        Int32 millis = 0;
                        if (!ParseTime(value, millis))
                        {
                            malformed = true;
                            break;
                        }
                        times.PushBack(millis);
                    }
                    else if (IsAllDigits(key))
                    {
                        // \(mm:ss\) 无小数部分也合法（取整秒）
                        Int32 millis = 0;
                        if (!ParseTime(value, millis))
                        {
                            malformed = true;
                            break;
                        }
                        times.PushBack(millis);
                    }
                    else
                    {
                        const String lowerKey = Lower(key);
                        if (lowerKey == String("ti")) { doc.Title = Trim(value); }
                        else if (lowerKey == String("ar")) { doc.Artist = Trim(value); }
                        else if (lowerKey == String("al")) { doc.Album = Trim(value); }
                        else if (lowerKey == String("by")) { doc.By = Trim(value); }
                        else if (lowerKey == String("offset"))
                        {
                            Int32 offset = 0;
                            if (!ParseSigned(value, offset))
                            {
                                if (error != nullptr) { *error = String("invalid offset"); }
                                return false;
                            }
                            doc.OffsetMs = offset;
                        }
                    }
                    cursor = close + 1;
                }
                if (malformed)
                {
                    if (error != nullptr) { *error = String("invalid LRC tag"); }
                    return false;
                }
                StringView lyric(line.Data() + cursor, line.Length() - cursor);
                if (!times.IsEmpty())
                {
                    for (Int32 time : times)
                    {
                        LrcLine entry;
                        entry.TimeMs = time;
                        entry.Text = String(lyric.Data(), lyric.Length());
                        doc.Lines.PushBack(std::move(entry));
                    }
                }
                else if (cursor > 0 && !lyric.IsEmpty() && doc.Title.IsEmpty() &&
                         doc.Artist.IsEmpty())
                {
                    // 只含未知标签且无元数据的行：按无时间歌词忽略
                }
            }
            output = std::move(doc);
            return true;
        }

        /// <summary>写出 LRC 文本。</summary>
        /// <param name="doc">歌词文档。</param>
        /// <returns>LRC 文本；时间负数时返回空串。</returns>
        [[nodiscard]] static String Write(const LrcDocument& doc)
        {
            for (const LrcLine& line : doc.Lines)
            {
                if (line.TimeMs < 0) { return String(); }
            }
            String out;
            if (!doc.Title.IsEmpty()) { out.Append(String("[ti:") + doc.Title + String("]\n")); }
            if (!doc.Artist.IsEmpty()) { out.Append(String("[ar:") + doc.Artist + String("]\n")); }
            if (!doc.Album.IsEmpty()) { out.Append(String("[al:") + doc.Album + String("]\n")); }
            if (!doc.By.IsEmpty()) { out.Append(String("[by:") + doc.By + String("]\n")); }
            if (doc.OffsetMs != 0)
            {
                out.Append(String("[offset:"));
                if (doc.OffsetMs > 0) { out.PushBack('+'); }
                AppendInt(out, doc.OffsetMs);
                out.Append(String("]\n"));
            }
            for (const LrcLine& line : doc.Lines)
            {
                const Int32 minutes = line.TimeMs / 60000;
                const Int32 seconds = (line.TimeMs / 1000) % 60;
                const Int32 hundredths = (line.TimeMs % 1000) / 10;
                out.PushBack('[');
                AppendPadded(out, minutes, 2);
                out.PushBack(':');
                AppendPadded(out, seconds, 2);
                out.PushBack('.');
                AppendPadded(out, hundredths, 2);
                out.Append(String("]"));
                out.Append(line.Text);
                out.PushBack('\n');
            }
            return out;
        }

    private:
        [[nodiscard]] static bool IsAllDigits(StringView text)
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
            }
            return true;
        }

        [[nodiscard]] static String Lower(StringView text)
        {
            String out;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char ch = text[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                out.PushBack(ch);
            }
            return out;
        }

        [[nodiscard]] static String Trim(StringView text)
        {
            SizeType left = 0, right = text.Length();
            while (left < right && (text[left] == ' ' || text[left] == '\t')) { ++left; }
            while (right > left && (text[right - 1] == ' ' || text[right - 1] == '\t')) { --right; }
            return String(text.Data() + left, right - left);
        }

        [[nodiscard]] static bool ParseTime(StringView value, Int32& millis)
        {
            const SizeType dot = value.IndexOf('.');
            const StringView secondsPart = dot == InvalidIndex
                                               ? value
                                               : StringView(value.Data(), dot);
            if (!IsAllDigits(secondsPart)) { return false; }
            Int32 seconds = 0;
            if (!ParseInt(secondsPart, seconds) || seconds >= 60) { return false; }
            Int32 fraction = 0;
            if (dot != InvalidIndex)
            {
                const StringView frac(value.Data() + dot + 1, value.Length() - dot - 1);
                if (frac.IsEmpty() || frac.Length() > 3 || !IsAllDigits(frac)) { return false; }
                Int32 raw = 0;
                ParseInt(frac, raw);
                if (frac.Length() == 2) { fraction = raw * 10; }
                else if (frac.Length() == 1) { fraction = raw * 100; }
                else { fraction = raw; }
            }
            millis = seconds * 1000 + fraction;
            return true;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& value)
        {
            if (text.IsEmpty() || text.Length() > 9) { return false; }
            Int64 result = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch < '0' || ch > '9') { return false; }
                result = result * 10 + (ch - '0');
            }
            value = static_cast<Int32>(result);
            return true;
        }

        [[nodiscard]] static bool ParseSigned(StringView text, Int32& value)
        {
            StringView t = TrimView(text);
            if (t.IsEmpty()) { return false; }
            bool negative = t[0] == '-';
            if (t[0] == '-' || t[0] == '+')
            {
                t = StringView(t.Data() + 1, t.Length() - 1);
            }
            Int32 parsed = 0;
            if (!ParseInt(t, parsed)) { return false; }
            value = negative ? -parsed : parsed;
            return true;
        }

        [[nodiscard]] static StringView TrimView(StringView text)
        {
            SizeType left = 0, right = text.Length();
            while (left < right && (text[left] == ' ' || text[left] == '\t')) { ++left; }
            while (right > left && (text[right - 1] == ' ' || text[right - 1] == '\t')) { --right; }
            return StringView(text.Data() + left, right - left);
        }

        static void AppendInt(String& out, Int32 value)
        {
            char buffer[16];
            int len = 0;
            const bool negative = value < 0;
            unsigned int number = negative ? static_cast<unsigned int>(-(value + 1)) + 1u
                                           : static_cast<unsigned int>(value);
            if (number == 0) { buffer[len++] = '0'; }
            while (number > 0) { buffer[len++] = static_cast<char>('0' + number % 10); number /= 10; }
            if (negative) { out.PushBack('-'); }
            while (len > 0) { out.PushBack(buffer[--len]); }
        }

        static void AppendPadded(String& out, Int32 value, int width)
        {
            char buffer[16];
            int len = 0;
            unsigned int number = static_cast<unsigned int>(value);
            if (number == 0) { buffer[len++] = '0'; }
            while (number > 0) { buffer[len++] = static_cast<char>('0' + number % 10); number /= 10; }
            while (len < width) { buffer[len++] = '0'; }
            while (len > 0) { out.PushBack(buffer[--len]); }
        }
    };
}  // namespace ASL::Formats
#endif
