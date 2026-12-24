// ============================================================================
//  ASL/Formats/ResolvConf.h
//  /etc/resolv.conf 解析配置读写
//
//    * 解析空白分隔指令行（nameserver/search/domain/options 等）；
//    * 支持 #/; 注释与 CRLF；要求每条至少一个参数；
//    * 写出规范空格分隔形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_RESOLVCONF_H
#define ASL_FORMATS_RESOLVCONF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>resolv.conf 指令条目。</summary>
    struct ResolvEntry final
    {
        /// <summary>指令关键字（如 nameserver）。</summary>
        String Key;
        /// <summary>参数列表。</summary>
        Collections::List<String> Args;
    };

    /// <summary>resolv.conf 文档。</summary>
    struct ResolvDocument final
    {
        /// <summary>指令条目列表。</summary>
        Collections::List<ResolvEntry> Entries;
    };

    /// <summary>resolv.conf 解析与写出。</summary>
    class ResolvConf final
    {
    public:
        /// <summary>解析 resolv.conf 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, ResolvDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            ResolvDocument document;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n' ? end + 2 : (end < text.Length() ? end + 1 : text.Length());
                const SizeType hash = line.IndexOf('#');
                const SizeType semi = line.IndexOf(';');
                SizeType cut = hash;
                if (cut == InvalidIndex || (semi != InvalidIndex && semi < cut)) { cut = semi; }
                if (cut != InvalidIndex) { line = StringView(line.Data(), cut); }
                const Collections::List<String> tokens = Split(line);
                if (tokens.Count() == 0) { continue; }
                if (tokens.Count() < 2) { return Fail(error, "missing argument"); }
                ResolvEntry entry;
                entry.Key = tokens[0];
                for (SizeType i = 1; i < tokens.Count(); ++i) { entry.Args.PushBack(tokens[i]); }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 resolv.conf 文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const ResolvDocument& document)
        {
            String output;
            for (const ResolvEntry& entry : document.Entries)
            {
                if (entry.Key.IsEmpty() || entry.Args.Count() == 0) { return String(); }
                output.Append(entry.Key);
                for (const String& arg : entry.Args)
                {
                    if (arg.IsEmpty()) { return String(); }
                    output.PushBack(' ');
                    output.Append(arg);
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
