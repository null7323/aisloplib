// ============================================================================
//  ASL/Formats/Exports.h
//  /etc/exports NFS 导出表读写
//
//    * 解析 导出路径 + 一个或多个 客户端规格 行，支持 # 注释与 CRLF；
//    * 客户端规格形如 host(options) 或 *(ro,no_root_squash)；
//    * 写出规范空格分隔形式；缺路径/客户端/括号不匹配报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_EXPORTS_H
#define ASL_FORMATS_EXPORTS_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>NFS 导出条目。</summary>
    struct ExportsEntry final
    {
        /// <summary>导出路径。</summary>
        String Path;
        /// <summary>客户端规格列表（含括号选项）。</summary>
        Collections::List<String> Clients;
    };

    /// <summary>exports 文件。</summary>
    struct ExportsDocument final
    {
        /// <summary>导出条目列表。</summary>
        Collections::List<ExportsEntry> Entries;
    };

    /// <summary>exports 解析与写出。</summary>
    class Exports final
    {
    public:
        /// <summary>解析 exports 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, ExportsDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            ExportsDocument document;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n'
                            ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
                const SizeType hash = line.IndexOf('#');
                if (hash != InvalidIndex) { line = StringView(line.Data(), hash); }
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                const Collections::List<String> tokens = Split(line);
                if (tokens.Count() < 2) { return Fail(error, "missing client specification"); }
                ExportsEntry entry;
                entry.Path = tokens[0];
                for (SizeType i = 1; i < tokens.Count(); ++i)
                {
                    if (!ValidClient(tokens[i])) { return Fail(error, "invalid client specification"); }
                    entry.Clients.PushBack(tokens[i]);
                }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 exports 文本。</summary>
        /// <param name="document">exports 文件。</param>
        /// <returns>exports 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const ExportsDocument& document)
        {
            String output;
            for (const ExportsEntry& entry : document.Entries)
            {
                if (entry.Path.IsEmpty() || entry.Clients.Count() == 0) { return String(); }
                output.Append(entry.Path);
                for (const String& client : entry.Clients)
                {
                    if (!ValidClient(client)) { return String(); }
                    output.PushBack(' ');
                    output.Append(client);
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

        [[nodiscard]] static bool ValidClient(StringView client)
        {
            if (client.IsEmpty()) { return false; }
            const SizeType open = client.IndexOf('(');
            const SizeType close = client.IndexOf(')');
            if (open == InvalidIndex && close == InvalidIndex) { return true; }
            if (open == InvalidIndex || close == InvalidIndex || close != client.Length() - 1 ||
                close <= open + 1)
            {
                return false;
            }
            for (SizeType i = open + 1; i < close; ++i)
            {
                if (client[i] == '(' || client[i] == ')') { return false; }
            }
            return true;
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
