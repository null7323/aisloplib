// ============================================================================
//  ASL/Formats/Fstab.h
//  /etc/fstab 挂载表读写
//
//    * 解析 6 列：设备、挂载点、文件系统、挂载选项、dump、pass；
//    * 支持 # 注释与 CRLF；dump/pass 必须为非负十进制整数；
//    * 写出规范空格分隔形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_FSTAB_H
#define ASL_FORMATS_FSTAB_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>fstab 挂载条目。</summary>
    struct FstabEntry final
    {
        /// <summary>设备或远端资源。</summary>
        String Device;
        /// <summary>挂载点路径。</summary>
        String MountPoint;
        /// <summary>文件系统类型。</summary>
        String FileSystem;
        /// <summary>逗号分隔挂载选项。</summary>
        String Options;
        /// <summary>dump 备份标志（通常 0 或 1）。</summary>
        Int32 Dump = 0;
        /// <summary>fsck 检查顺序（通常 0/1/2）。</summary>
        Int32 Pass = 0;
    };

    /// <summary>fstab 文档。</summary>
    struct FstabDocument final
    {
        /// <summary>挂载条目列表。</summary>
        Collections::List<FstabEntry> Entries;
    };

    /// <summary>fstab 解析与写出。</summary>
    class Fstab final
    {
    public:
        /// <summary>解析 fstab 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, FstabDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            FstabDocument document;
            SizeType start = 0;
            Int32 line = 0;
            while (start <= text.Length())
            {
                ++line;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView content(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }
                const SizeType hash = content.IndexOf('#');
                if (hash != InvalidIndex) { content = StringView(content.Data(), hash); }
                const Collections::List<String> tokens = Tokenize(content);
                if (tokens.Count() == 0) { continue; }
                if (tokens.Count() != 6) { return Fail(error, line, "expected 6 fields"); }
                if (tokens[0].IsEmpty() || tokens[1].IsEmpty() || tokens[2].IsEmpty())
                {
                    return Fail(error, line, "empty field");
                }
                Int32 dump = 0;
                Int32 pass = 0;
                if (!ParseInt(tokens[4], dump) || dump < 0 ||
                    !ParseInt(tokens[5], pass) || pass < 0)
                {
                    return Fail(error, line, "invalid numeric field");
                }
                FstabEntry entry;
                entry.Device = tokens[0];
                entry.MountPoint = tokens[1];
                entry.FileSystem = tokens[2];
                entry.Options = tokens[3];
                entry.Dump = dump;
                entry.Pass = pass;
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 fstab 文本。</summary>
        /// <param name="document">fstab 文档。</param>
        /// <returns>fstab 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const FstabDocument& document)
        {
            String output;
            for (const FstabEntry& entry : document.Entries)
            {
                if (entry.Device.IsEmpty() || entry.MountPoint.IsEmpty() ||
                    entry.FileSystem.IsEmpty() || entry.Dump < 0 || entry.Pass < 0)
                {
                    return String();
                }
                output.Append(entry.Device);
                output.PushBack(' ');
                output.Append(entry.MountPoint);
                output.PushBack(' ');
                output.Append(entry.FileSystem);
                output.PushBack(' ');
                output.Append(entry.Options.IsEmpty() ? String("defaults") : entry.Options);
                output.PushBack(' ');
                AppendInt(output, entry.Dump);
                output.PushBack(' ');
                AppendInt(output, entry.Pass);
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
                const SizeType begin = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                tokens.PushBack(String(StringView(line.Data() + begin, i - begin)));
            }
            return tokens;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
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

        static void AppendInt(String& output, Int32 value)
        {
            char buffer[16];
            int n = 0;
            if (value == 0) { buffer[n++] = '0'; }
            while (value > 0)
            {
                buffer[n++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (n > 0) { output.PushBack(buffer[--n]); }
        }
    };
}  // namespace ASL::Formats
#endif
