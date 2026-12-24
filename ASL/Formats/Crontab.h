// ============================================================================
//  ASL/Formats/Crontab.h
//  crontab 计划任务文件读写
//
//    * 解析 5 字段时间表达式 + 命令，或 @reboot/@daily 等特殊表达式；
//    * 忽略空行与 # 注释，校验字段非空与命令存在；
//    * 写出规范空格分隔形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_CRONTAB_H
#define ASL_FORMATS_CRONTAB_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>crontab 条目。</summary>
    struct CrontabEntry final
    {
        /// <summary>分钟字段。</summary>
        String Minute;
        /// <summary>小时字段。</summary>
        String Hour;
        /// <summary>日期字段。</summary>
        String DayOfMonth;
        /// <summary>月份字段。</summary>
        String Month;
        /// <summary>星期字段。</summary>
        String DayOfWeek;
        /// <summary>是否为 @ 特殊表达式。</summary>
        bool Special = false;
        /// <summary>特殊表达式名（不含 @）；普通条目为空。</summary>
        String SpecialName;
        /// <summary>待执行命令（含参数）。</summary>
        String Command;
    };

    /// <summary>crontab 文件。</summary>
    struct CrontabDocument final
    {
        /// <summary>条目列表。</summary>
        Collections::List<CrontabEntry> Entries;
    };

    /// <summary>crontab 解析与写出。</summary>
    class Crontab final
    {
    public:
        /// <summary>解析 crontab 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, CrontabDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            CrontabDocument document;
            SizeType start = 0;
            Int32 lineNumber = 0;
            while (start <= text.Length())
            {
                ++lineNumber;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }
                line = line.Trim();
                if (line.IsEmpty() || line[0] == '#') { continue; }
                const Collections::List<String> tokens = Tokenize(line);
                if (tokens.Count() == 0) { continue; }
                CrontabEntry entry;
                SizeType fieldCount = 0;
                if (tokens[0] == String("@"))
                {
                    if (tokens.Count() < 3) { return Fail(error, lineNumber, "invalid @ special"); }
                    entry.Special = true;
                    entry.SpecialName = tokens[1];
                    fieldCount = 2;
                }
                else if (tokens[0].StartsWith(StringView("@")))
                {
                    if (tokens[0].Length() < 2 || tokens.Count() < 2)
                    {
                        return Fail(error, lineNumber, "invalid @ special");
                    }
                    entry.Special = true;
                    entry.SpecialName = tokens[0].SubString(1);
                    fieldCount = 1;
                }
                else
                {
                    if (tokens.Count() < 6) { return Fail(error, lineNumber, "missing fields"); }
                    entry.Minute = tokens[0];
                    entry.Hour = tokens[1];
                    entry.DayOfMonth = tokens[2];
                    entry.Month = tokens[3];
                    entry.DayOfWeek = tokens[4];
                    fieldCount = 5;
                    if (!ValidField(entry.Minute) || !ValidField(entry.Hour) ||
                        !ValidField(entry.DayOfMonth) || !ValidField(entry.Month) ||
                        !ValidField(entry.DayOfWeek))
                    {
                        return Fail(error, lineNumber, "invalid time field");
                    }
                }
                // Reconstruct command from tokens (whitespace normalized).
                for (SizeType i = fieldCount; i < tokens.Count(); ++i)
                {
                    if (i != fieldCount) { entry.Command.PushBack(' '); }
                    entry.Command.Append(tokens[i]);
                }
                if (entry.Command.IsEmpty()) { return Fail(error, lineNumber, "missing command"); }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 crontab 文本。</summary>
        /// <param name="document">crontab 文件。</param>
        /// <returns>crontab 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const CrontabDocument& document)
        {
            String output;
            for (const CrontabEntry& entry : document.Entries)
            {
                if (entry.Command.IsEmpty()) { return String(); }
                if (entry.Special)
                {
                    if (entry.SpecialName.IsEmpty()) { return String(); }
                    output.PushBack('@');
                    output.Append(entry.SpecialName);
                    output.PushBack(' ');
                }
                else
                {
                    if (!ValidField(entry.Minute) || !ValidField(entry.Hour) ||
                        !ValidField(entry.DayOfMonth) || !ValidField(entry.Month) ||
                        !ValidField(entry.DayOfWeek))
                    {
                        return String();
                    }
                    output.Append(entry.Minute);
                    output.PushBack(' ');
                    output.Append(entry.Hour);
                    output.PushBack(' ');
                    output.Append(entry.DayOfMonth);
                    output.PushBack(' ');
                    output.Append(entry.Month);
                    output.PushBack(' ');
                    output.Append(entry.DayOfWeek);
                    output.PushBack(' ');
                }
                output.Append(entry.Command);
                output.PushBack('\n');
            }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            String text("line ");
            char buffer[16];
            int n = 0;
            Int32 value = line;
            do { buffer[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
            while (n > 0) { text.PushBack(buffer[--n]); }
            text.Append(String(": "));
            text.Append(String(message));
            *error = std::move(text);
            return false;
        }

        [[nodiscard]] static Collections::List<String> Tokenize(StringView line)
        {
            Collections::List<String> tokens;
            SizeType i = 0;
            const SizeType lineLength = line.Length();
            while (i < lineLength)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                if (i >= line.Length()) { break; }
                if (line[i] == '#') { break; }
                if (line[i] == '\'')
                {
                    const SizeType start = i++;
                    while (i < line.Length() && line[i] != '\'') { ++i; }
                    if (i < line.Length()) { ++i; }
                    tokens.PushBack(String(StringView(line.Data() + start, i - start)));
                    continue;
                }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                tokens.PushBack(String(StringView(line.Data() + start, i - start)));
            }
            return tokens;
        }

        [[nodiscard]] static bool ValidField(StringView field)
        {
            if (field.IsEmpty()) { return false; }
            bool digit = false;
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                const char ch = field[i];
                if (ch >= '0' && ch <= '9') { digit = true; continue; }
                if (ch != '*' && ch != '/' && ch != ',' && ch != '-' &&
                    !(ch >= 'A' && ch <= 'Z') && !(ch >= 'a' && ch <= 'z'))
                {
                    return false;
                }
            }
            return digit || field == StringView("*") || field.Length() > 1;
        }
    };
}  // namespace ASL::Formats
#endif
