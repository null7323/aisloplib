// ============================================================================
//  ASL/Formats/HostsFile.h
//  hosts 主机映射文件读写
//
//    * 解析 "地址 主机名 [别名...]"，支持 # 注释与 CRLF；
//    * 要求每条至少地址与一个主机名，地址/主机名不含空白；
//    * 写出规范空格分隔形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_HOSTSFILE_H
#define ASL_FORMATS_HOSTSFILE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>hosts 映射条目。</summary>
    struct HostsEntry final
    {
        /// <summary>IP 地址文本。</summary>
        String Address;
        /// <summary>规范主机名与别名列表。</summary>
        Collections::List<String> Names;
    };

    /// <summary>hosts 文件。</summary>
    struct HostsDocument final
    {
        /// <summary>映射条目列表。</summary>
        Collections::List<HostsEntry> Entries;
    };

    /// <summary>hosts 解析与写出。</summary>
    class HostsFile final
    {
    public:
        /// <summary>解析 hosts 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, HostsDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            HostsDocument document;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }
                const SizeType hash = line.IndexOf('#');
                if (hash != InvalidIndex) { line = StringView(line.Data(), hash); }
                const Collections::List<String> tokens = Split(line);
                if (tokens.Count() == 0) { continue; }
                if (tokens.Count() < 2) { return Fail(error, "missing hostname"); }
                HostsEntry entry;
                entry.Address = tokens[0];
                for (SizeType i = 1; i < tokens.Count(); ++i)
                {
                    entry.Names.PushBack(tokens[i]);
                }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 hosts 文本。</summary>
        /// <param name="document">hosts 文件。</param>
        /// <returns>hosts 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const HostsDocument& document)
        {
            String output;
            for (const HostsEntry& entry : document.Entries)
            {
                if (entry.Address.IsEmpty() || entry.Names.Count() == 0) { return String(); }
                output.Append(entry.Address);
                for (const String& name : entry.Names)
                {
                    if (name.IsEmpty()) { return String(); }
                    output.PushBack(' ');
                    output.Append(name);
                }
                output.PushBack('\n');
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static Collections::List<String> Split(StringView line)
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
    };
}  // namespace ASL::Formats
#endif
