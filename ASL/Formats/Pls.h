// ============================================================================
//  ASL/Formats/Pls.h
//  PLS 播放列表（[playlist] INI 形态）读写
//
//    * 解析 [playlist] 段中的 Version / NumberOfEntries / FileN / TitleN / LengthN；
//    * 键名大小写不敏感，N 为正整数下标，重复下标报错；
//    * NumberOfEntries 若出现必须与实际条目数一致；
//    * 写出时输出 Version=2、NumberOfEntries 与按条目顺序编号的键。
// ============================================================================
#ifndef ASL_FORMATS_PLS_H
#define ASL_FORMATS_PLS_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>PLS 播放列表条目。</summary>
    struct PlsEntry final
    {
        /// <summary>条目下标（从 1 开始）。</summary>
        Int32 Index = 1;
        /// <summary>媒体文件路径（必填）。</summary>
        String File;
        /// <summary>显示标题（可空）。</summary>
        String Title;
        /// <summary>时长秒数；-1 表示未知。</summary>
        Int32 LengthSeconds = -1;
    };

    /// <summary>PLS 播放列表文档。</summary>
    struct PlsPlaylist final
    {
        /// <summary>版本号（通常 2）。</summary>
        Int32 Version = 2;
        /// <summary>条目列表。</summary>
        Collections::List<PlsEntry> Entries;
    };

    /// <summary>PLS 播放列表解析与写出。</summary>
    class Pls final
    {
    public:
        /// <summary>解析 PLS 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, PlsPlaylist& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            PlsPlaylist playlist;
            bool inPlaylist = false;
            bool sawSection = false;
            Int32 declaredCount = -1;
            struct RawEntry final
            {
                Int32 Index = 0;
                String File;
                String Title;
                Int32 Length = -1;
                bool HasFile = false;
                bool HasTitle = false;
                bool HasLength = false;
            };
            Collections::List<RawEntry> raw;
            SizeType start = 0;
            Int32 lineNumber = 0;
            while (start <= text.Length())
            {
                ++lineNumber;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r')
                {
                    ++end;
                }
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
                String trimmed;
                for (SizeType index = 0; index < line.Length(); ++index)
                {
                    const char ch = line[index];
                    if (ch != ' ' && ch != '\t') { trimmed.PushBack(ch); }
                }
                if (lineNumber == 1 && line.Length() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF)
                {
                    line = StringView(line.Data() + 3, line.Length() - 3);
                    trimmed = String();
                    for (SizeType index = 0; index < line.Length(); ++index)
                    {
                        const char ch = line[index];
                        if (ch != ' ' && ch != '\t') { trimmed.PushBack(ch); }
                    }
                }
                if (trimmed.IsEmpty() || trimmed[0] == ';' || trimmed[0] == '#') { continue; }
                if (trimmed[0] == '[')
                {
                    if (!trimmed.EndsWith(StringView("]")))
                    {
                        SetError(error, lineNumber, "bracket not closed");
                        return false;
                    }
                    const StringView name = StringView(trimmed.Data() + 1, trimmed.Length() - 2);
                    if (!EqualsAsciiIgnoreCase(name, StringView("playlist")))
                    {
                        inPlaylist = false;
                        continue;
                    }
                    inPlaylist = true;
                    sawSection = true;
                    continue;
                }
                if (!inPlaylist) { continue; }
                const SizeType equals = trimmed.IndexOf('=');
                if (equals == InvalidIndex || equals == 0)
                {
                    SetError(error, lineNumber, "missing key=value");
                    return false;
                }
                const StringView key(trimmed.Data(), equals);
                const StringView value(trimmed.Data() + equals + 1, trimmed.Length() - equals - 1);
                String normalized = LowerAscii(key);
                if (normalized == String("version"))
                {
                    Int32 parsed = 0;
                    if (!ParseInt(value, parsed) || parsed < 1)
                    {
                        SetError(error, lineNumber, "invalid Version");
                        return false;
                    }
                    playlist.Version = parsed;
                }
                else if (normalized == String("numberofentries"))
                {
                    Int32 parsed = 0;
                    if (!ParseInt(value, parsed) || parsed < 0)
                    {
                        SetError(error, lineNumber, "invalid NumberOfEntries");
                        return false;
                    }
                    declaredCount = parsed;
                }
                else if (normalized.StartsWith(StringView("file")) ||
                         normalized.StartsWith(StringView("title")) ||
                         normalized.StartsWith(StringView("length")))
                {
                    const int kind = normalized[0] == 'f' ? 0
                                         : (normalized[0] == 't' ? 1 : 2);
                    const StringView digits = StringView(
                        normalized.Data() + (kind == 2 ? 6 : (kind == 0 ? 4 : 5)),
                        normalized.Length() - (kind == 2 ? 6 : (kind == 0 ? 4 : 5)));
                    Int32 index = 0;
                    if (!ParseInt(digits, index) || index < 1)
                    {
                        SetError(error, lineNumber, "invalid entry index");
                        return false;
                    }
                    bool found = false;
                    for (auto& item : raw)
                    {
                        if (item.Index == index) { found = true; break; }
                    }
                    if (!found)
                    {
                        RawEntry item;
                        item.Index = index;
                        raw.PushBack(std::move(item));
                    }
                    RawEntry* target = nullptr;
                    for (auto& item : raw)
                    {
                        if (item.Index == index) { target = &item; break; }
                    }
                    if (target == nullptr) { continue; }
                    bool* seen = kind == 0 ? &target->HasFile
                                           : (kind == 1 ? &target->HasTitle : &target->HasLength);
                    if (*seen)
                    {
                        SetError(error, lineNumber, "duplicate entry key");
                        return false;
                    }
                    *seen = true;
                    if (kind == 0)
                    {
                        target->File = String(value.Data(), value.Length());
                    }
                    else if (kind == 1)
                    {
                        target->Title = String(value.Data(), value.Length());
                    }
                    else
                    {
                        Int32 length = 0;
                        if (!ParseInt(value, length))
                        {
                            SetError(error, lineNumber, "invalid LengthN");
                            return false;
                        }
                        target->Length = length;
                    }
                }
            }
            if (!sawSection)
            {
                SetError(error, 0, "missing [playlist] section");
                return false;
            }
            if (declaredCount >= 0 && static_cast<SizeType>(declaredCount) != raw.Count())
            {
                SetError(error, 0, "NumberOfEntries does not match entry count");
                return false;
            }
            for (const auto& item : raw)
            {
                if (!item.HasFile || item.File.IsEmpty())
                {
                    SetError(error, 0, "entry missing FileN");
                    return false;
                }
                PlsEntry entry;
                entry.Index = item.Index;
                entry.File = item.File;
                entry.Title = item.Title;
                entry.LengthSeconds = item.HasLength ? item.Length : -1;
                playlist.Entries.PushBack(std::move(entry));
            }
            output = std::move(playlist);
            return true;
        }

        /// <summary>写出 PLS 文本。</summary>
        /// <param name="playlist">播放列表。</param>
        /// <returns>PLS 文本；下标非法时返回空串。</returns>
        [[nodiscard]] static String Write(const PlsPlaylist& playlist)
        {
            String output;
            output.Append(String("[playlist]\n"));
            output.Append(String("Version="));
            AppendInt(output, playlist.Version < 1 ? 2 : playlist.Version);
            output.Append(String("\nNumberOfEntries="));
            AppendInt(output, static_cast<Int32>(playlist.Entries.Count()));
            output.Append(String("\n"));
            for (const PlsEntry& entry : playlist.Entries)
            {
                if (entry.Index < 1 || entry.File.IsEmpty()) { return String(); }
                output.Append(String("File"));
                AppendInt(output, entry.Index);
                output.Append(String("="));
                output.Append(entry.File);
                output.Append(String("\n"));
                if (!entry.Title.IsEmpty())
                {
                    output.Append(String("Title"));
                    AppendInt(output, entry.Index);
                    output.Append(String("="));
                    output.Append(entry.Title);
                    output.Append(String("\n"));
                }
                output.Append(String("Length"));
                AppendInt(output, entry.Index);
                output.Append(String("="));
                AppendInt(output, entry.LengthSeconds);
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        [[nodiscard]] static bool EqualsAsciiIgnoreCase(StringView left, StringView right)
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        [[nodiscard]] static String LowerAscii(StringView text)
        {
            String output;
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                char ch = text[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                output.PushBack(ch);
            }
            return output;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
        {
            if (text.IsEmpty()) { return false; }
            SizeType index = 0;
            bool negative = false;
            if (text[0] == '-') { negative = true; index = 1; }
            else if (text[0] == '+') { index = 1; }
            if (index >= text.Length()) { return false; }
            Int64 value = 0;
            for (; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10 + (ch - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(negative ? -value : value);
            return true;
        }

        static void AppendInt(String& output, Int32 value)
        {
            char buffer[16];
            int length = 0;
            bool negative = value < 0;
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

        static void SetError(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return; }
            *error = line > 0 ? String("line ") + ToString(line) + String(": ") + String(message)
                              : String(message);
        }

        [[nodiscard]] static String ToString(Int32 value)
        {
            String text;
            AppendInt(text, value);
            return text;
        }
    };
}  // namespace ASL::Formats
#endif
