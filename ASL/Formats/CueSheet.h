// ============================================================================
//  ASL/Formats/CueSheet.h
//  CUE 表（.cue）解析与生成，用于 CD 镜像/无损音频的分轨描述。
//
//  支持命令：
//    * 全局：CATALOG、TITLE、PERFORMER、SONGWRITER、REM、FILE；
//    * 轨道：TRACK <n> AUDIO、TITLE/PERFORMER/SONGWRITER、FLAGS、PREGAP、
//      INDEX <nn> mm:ss:ff（75 帧/秒，同时提供时间与帧换算）；
//    * 值可用双引号包裹以包含空格；未知命令与空行忽略。
//  仅支持单个 FILE（多文件镜像请分别解析）。
// ============================================================================
#ifndef ASL_FORMATS_CUESHEET_H
#define ASL_FORMATS_CUESHEET_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>INDEX 条目：序号 + 起始帧。</summary>
    struct CueIndex
    {
        /// <summary>索引号（通常 0 = pregap、1 = 音轨起点）。</summary>
        Int32 Number = 0;
        /// <summary>起始位置（帧，75 帧/秒）。</summary>
        Int32 Frames = 0;
    };

    /// <summary>单条音轨。</summary>
    struct CueTrack
    {
        /// <summary>轨道号（1 起）。</summary>
        Int32 Number = 0;
        /// <summary>轨道类型（通常为 AUDIO）。</summary>
        String Type = String("AUDIO");
        /// <summary>标题。</summary>
        String Title;
        /// <summary>表演者。</summary>
        String Performer;
        /// <summary>作曲/词作者。</summary>
        String Songwriter;
        /// <summary>FLAGS（如 DCP、PRE、4CH）。</summary>
        String Flags;
        /// <summary>PREGAP 帧数（0 = 未声明）。</summary>
        Int32 PregapFrames = 0;
        /// <summary>INDEX 列表。</summary>
        Collections::List<CueIndex> Indexes;

        /// <summary>取指定索引号的帧位置。</summary>
        /// <param name="number">索引号。</param>
        /// <returns>帧数；未找到返回 -1。</returns>
        [[nodiscard]] Int32 IndexFrames(Int32 number) const
        {
            const SizeType IndexesCount = Indexes.Count();
            for (SizeType index = 0; index < IndexesCount; ++index)
            {
                if (Indexes[index].Number == number) { return Indexes[index].Frames; }
            }
            return -1;
        }
    };

    /// <summary>CUE 文档。</summary>
    class CueSheet
    {
    public:
        /// <summary>CATALOG（UPC/EAN）。</summary>
        String Catalog;
        /// <summary>专辑标题。</summary>
        String Title;
        /// <summary>专辑表演者。</summary>
        String Performer;
        /// <summary>专辑作曲/词作者。</summary>
        String Songwriter;
        /// <summary>文件名称。</summary>
        String FileName;
        /// <summary>文件类型（如 WAVE、BINARY）。</summary>
        String FileType;
        /// <summary>REM 注释行。</summary>
        Collections::List<String> Comments;
        /// <summary>音轨列表。</summary>
        Collections::List<CueTrack> Tracks;

        /// <summary>把 mm:ss:ff 转为帧数。</summary>
        /// <param name="text">时间文本。</param>
        /// <param name="ok">是否解析成功。</param>
        /// <returns>帧数；失败返回 0。</returns>
        static Int32 ParseTimeToFrames(StringView text, bool& ok)
        {
            Int32 values[3] = { 0, 0, 0 };
            Int32 part = 0;
            SizeType digits = 0;
            ok = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c == ':')
                {
                    if (digits == 0 || part >= 2) { return 0; }
                    ++part;
                    digits = 0;
                    continue;
                }
                if (c < '0' || c > '9') { return 0; }
                values[part] = values[part] * 10 + (c - '0');
                ++digits;
            }
            if (part != 2 || digits == 0) { return 0; }
            if (values[1] >= 60 || values[2] >= 75) { return 0; }
            ok = true;
            return (values[0] * 60 + values[1]) * 75 + values[2];
        }

        /// <summary>把帧数格式化为 mm:ss:ff。</summary>
        /// <param name="frames">帧数。</param>
        /// <returns>时间文本。</returns>
        static String FramesToTime(Int32 frames)
        {
            if (frames < 0) { frames = 0; }
            const Int32 minutes = frames / (75 * 60);
            const Int32 seconds = (frames / 75) % 60;
            const Int32 rest = frames % 75;
            String result;
            AppendPadded(result, minutes, 2);
            result.PushBack(':');
            AppendPadded(result, seconds, 2);
            result.PushBack(':');
            AppendPadded(result, rest, 2);
            return result;
        }

        /// <summary>解析 CUE 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, CueSheet& out)
        {
            CueSheet result;
            CueTrack current;
            bool inTrack = false;
            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                String line(text.Data() + index, end - index);
                line = line.Trim();
                if (!line.IsEmpty() && !ParseLine(line, result, current, inTrack))
                {
                    return false;
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            if (inTrack) { result.Tracks.PushBack(current); }
            out = std::move(result);
            return true;
        }

        /// <summary>生成 CUE 文本。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] String ToString() const
        {
            String output;
            if (!Catalog.IsEmpty()) { AppendField(output, "CATALOG", Catalog); }
            if (!Title.IsEmpty()) { AppendField(output, "TITLE", Title); }
            if (!Performer.IsEmpty()) { AppendField(output, "PERFORMER", Performer); }
            if (!Songwriter.IsEmpty()) { AppendField(output, "SONGWRITER", Songwriter); }
            const SizeType CommentsCount = Comments.Count();
            for (SizeType index = 0; index < CommentsCount; ++index)
            {
                output.Append("REM ");
                output.Append(Comments[index]);
                output.PushBack('\n');
            }
            if (!FileName.IsEmpty())
            {
                output.Append("FILE ");
                AppendQuoted(output, FileName);
                output.PushBack(' ');
                output.Append(FileType.IsEmpty() ? String("WAVE") : FileType);
                output.PushBack('\n');
            }
            const SizeType TracksCount = Tracks.Count();
            for (SizeType index = 0; index < TracksCount; ++index)
            {
                const CueTrack& track = Tracks[index];
                output.Append("  TRACK ");
                AppendPadded(output, track.Number, 2);
                output.PushBack(' ');
                output.Append(track.Type.IsEmpty() ? String("AUDIO") : track.Type);
                output.PushBack('\n');
                if (!track.Title.IsEmpty())
                {
                    output.Append("    TITLE ");
                    AppendQuoted(output, track.Title);
                    output.PushBack('\n');
                }
                if (!track.Performer.IsEmpty())
                {
                    output.Append("    PERFORMER ");
                    AppendQuoted(output, track.Performer);
                    output.PushBack('\n');
                }
                if (!track.Songwriter.IsEmpty())
                {
                    output.Append("    SONGWRITER ");
                    AppendQuoted(output, track.Songwriter);
                    output.PushBack('\n');
                }
                if (!track.Flags.IsEmpty())
                {
                    output.Append("    FLAGS ");
                    output.Append(track.Flags);
                    output.PushBack('\n');
                }
                if (track.PregapFrames > 0)
                {
                    output.Append("    PREGAP ");
                    output.Append(FramesToTime(track.PregapFrames));
                    output.PushBack('\n');
                }
                for (SizeType index2 = 0; index2 < track.Indexes.Count(); ++index2)
                {
                    output.Append("    INDEX ");
                    AppendPadded(output, track.Indexes[index2].Number, 2);
                    output.PushBack(' ');
                    output.Append(FramesToTime(track.Indexes[index2].Frames));
                    output.PushBack('\n');
                }
            }
            return output;
        }

    private:
        /// <summary>把一行拆成 token（支持双引号包裹）。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="tokens">输出 token。</param>
        static void TokenizeLine(StringView line, Collections::List<String>& tokens)
        {
            SizeType index = 0;
            const SizeType lineLength = line.Length();
            while (index < lineLength)
            {
                while (index < line.Length() &&
                       (line.Data()[index] == ' ' || line.Data()[index] == '\t'))
                {
                    ++index;
                }
                if (index >= line.Length()) { break; }
                if (line.Data()[index] == '"')
                {
                    ++index;
                    String token;
                    while (index < line.Length() && line.Data()[index] != '"')
                    {
                        token.PushBack(line.Data()[index]);
                        ++index;
                    }
                    if (index < line.Length()) { ++index; }
                    tokens.PushBack(token);
                    continue;
                }
                String token;
                while (index < line.Length() && line.Data()[index] != ' ' &&
                       line.Data()[index] != '\t')
                {
                    token.PushBack(line.Data()[index]);
                    ++index;
                }
                tokens.PushBack(token);
            }
        }

        /// <summary>解析一行；未知命令视为忽略。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="sheet">文档。</param>
        /// <param name="current">当前轨道。</param>
        /// <param name="inTrack">是否已有当前轨道。</param>
        /// <returns>语法错误返回 false。</returns>
        static bool ParseLine(const String& line, CueSheet& sheet, CueTrack& current,
                              bool& inTrack)
        {
            Collections::List<String> tokens;
            TokenizeLine(StringView(line), tokens);
            if (tokens.Count() == 0) { return true; }
            String command(tokens[0]);
            command = command.ToUpper();
            const auto rest = [&tokens](SizeType start)
            {
                String value;
                for (SizeType index = start; index < tokens.Count(); ++index)
                {
                    if (!value.IsEmpty()) { value.PushBack(' '); }
                    value.Append(tokens[index]);
                }
                return value;
            };
            if (command == String("REM"))
            {
                sheet.Comments.PushBack(rest(1));
                return true;
            }
            if (command == String("CATALOG"))
            {
                if (tokens.Count() < 2) { return false; }
                sheet.Catalog = tokens[1];
                return true;
            }
            if (command == String("TITLE") || command == String("SONGWRITER"))
            {
                const String value = rest(1);
                if (inTrack)
                {
                    if (command == String("TITLE")) { current.Title = value; }
                    else { current.Songwriter = value; }
                }
                else if (command == String("TITLE")) { sheet.Title = value; }
                else { sheet.Songwriter = value; }
                return true;
            }
            if (command == String("PERFORMER"))
            {
                const String value = rest(1);
                if (inTrack) { current.Performer = value; }
                else { sheet.Performer = value; }
                return true;
            }
            if (command == String("FILE"))
            {
                if (tokens.Count() < 2) { return false; }
                sheet.FileName = tokens[1];
                if (tokens.Count() >= 3) { sheet.FileType = tokens[2].ToUpper(); }
                return true;
            }
            if (command == String("TRACK"))
            {
                if (tokens.Count() < 3) { return false; }
                Int32 number = 0;
                if (!ParseNumber(tokens[1], number) || number <= 0) { return false; }
                if (inTrack) { sheet.Tracks.PushBack(current); }
                current = CueTrack();
                current.Number = number;
                current.Type = tokens[2].ToUpper();
                inTrack = true;
                return true;
            }
            if (command == String("FLAGS"))
            {
                if (!inTrack) { return false; }
                current.Flags = rest(1);
                return true;
            }
            if (command == String("PREGAP") || command == String("POSTGAP"))
            {
                if (!inTrack || tokens.Count() < 2) { return false; }
                bool ok = false;
                const Int32 frames = ParseTimeToFrames(StringView(tokens[1]), ok);
                if (!ok) { return false; }
                current.PregapFrames = frames;
                return true;
            }
            if (command == String("INDEX"))
            {
                if (!inTrack || tokens.Count() < 3) { return false; }
                Int32 number = 0;
                if (!ParseNumber(tokens[1], number)) { return false; }
                bool ok = false;
                const Int32 frames = ParseTimeToFrames(StringView(tokens[2]), ok);
                if (!ok) { return false; }
                CueIndex entry;
                entry.Number = number;
                entry.Frames = frames;
                current.Indexes.PushBack(entry);
                return true;
            }
            return true;   // 未知命令忽略
        }

        /// <summary>解析非负整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseNumber(const String& text, Int32& value)
        {
            if (text.IsEmpty()) { return false; }
            Int32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c < '0' || c > '9') { return false; }
                result = result * 10 + (c - '0');
            }
            value = result;
            return true;
        }

        /// <summary>追加补零整数。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">整数。</param>
        /// <param name="width">最小宽度。</param>
        static void AppendPadded(String& out, Int32 value, Int32 width)
        {
            char digits[12] = {};
            Int32 count = 0;
            if (value <= 0) { digits[count++] = '0'; }
            while (value > 0 && count < 11)
            {
                digits[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            for (Int32 pad = width - count; pad > 0; --pad) { out.PushBack('0'); }
            while (count > 0) { out.PushBack(digits[--count]); }
        }

        /// <summary>写 key + 引号值。</summary>
        /// <param name="out">输出。</param>
        /// <param name="key">命令。</param>
        /// <param name="value">值。</param>
        static void AppendField(String& out, const char* key, const String& value)
        {
            out.Append(key);
            out.PushBack(' ');
            AppendQuoted(out, value);
            out.PushBack('\n');
        }

        /// <summary>需要时给值加引号。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">值。</param>
        static void AppendQuoted(String& out, const String& value)
        {
            bool needQuote = value.IsEmpty();
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char c = value.Data()[index];
                if (c == ' ' || c == '\t' || c == '"') { needQuote = true; }
            }
            if (!needQuote)
            {
                out.Append(value);
                return;
            }
            out.PushBack('"');
            out.Append(value);
            out.PushBack('"');
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_CUESHEET_H
