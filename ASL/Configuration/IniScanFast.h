// ============================================================================
//  ASL/Configuration/IniScanFast.h
//  INI 配置快速扫描：单遍分行、节跟踪、注释跳过与首匹配查询
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  工具配置与插件设置常用轻量 INI 文本。逐字符状态机在本场景过重，而
//  简单的按 '=' 切分又漏掉节上下文与行号定位。本文件按行扫描：跳过 UTF-8
//  BOM、空行与 ';'/'#' 注释，识别 [section] 并跟踪当前节，在首个 '=' 处
//  拆分键值并去除首尾空白，错误携带行号且失败不修改既有条目列表。
// ============================================================================
#ifndef ASL_CONFIGURATION_INISCANFAST_H
#define ASL_CONFIGURATION_INISCANFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Configuration
{
    /// <summary>INI 文件解析器与条目查询工具。</summary>
    class IniScanFast final
    {
    public:
        /// <summary>解析出的一条键值配置项。</summary>
        struct Entry
        {
            /// <summary>所属节名（全局节为空串）。</summary>
            String Section;
            /// <summary>键名（已去除两端空白）。</summary>
            String Key;
            /// <summary>值文本（已去除两端空白，保留内部内容）。</summary>
            String Value;
            /// <summary>物理行号（从 1 开始，含注释与空行）。</summary>
            SizeType Line = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        IniScanFast() = delete;

        /// <summary>解析 INI 文本为条目列表。</summary>
        /// <param name="text">INI 文本。</param>
        /// <param name="output">成功时覆盖写入条目；失败保持不变。</param>
        /// <param name="error">可选：失败时写入含行号的错误说明。</param>
        /// <returns>全部行合法返回 true；空节名、未闭合节头或缺少等号返回 false。</returns>
        static bool Parse(StringView text, Collections::List<Entry>& output,
                           String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Entry> collected;
            String section;
            SizeType pos = 0;
            if (text.Length() >= 3 &&
                static_cast<UInt8>(text[0]) == 0xEFu &&
                static_cast<UInt8>(text[1]) == 0xBBu &&
                static_cast<UInt8>(text[2]) == 0xBFu)
            {
                pos = 3;
            }
            SizeType lineNumber = 0;
            while (pos < text.Length())
            {
                SizeType end = pos;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r')
                {
                    ++end;
                }
                ++lineNumber;
                const StringView line = Trim(text.SubView(pos, end - pos));
                if (end < text.Length())
                {
                    if (text[end] == '\r' && end + 1 < text.Length() &&
                        text[end + 1] == '\n')
                    {
                        pos = end + 2;
                    }
                    else
                    {
                        pos = end + 1;
                    }
                }
                else
                {
                    pos = text.Length();
                }
                if (line.IsEmpty() || line[0] == ';' || line[0] == '#') { continue; }
                if (line[0] == '[')
                {
                    if (line[line.Length() - 1] != ']' || line.Length() <= 2)
                    {
                        return Fail(error, lineNumber, "invalid section header");
                    }
                    const StringView name = Trim(line.SubView(1, line.Length() - 2));
                    if (name.IsEmpty())
                    {
                        return Fail(error, lineNumber, "empty section name");
                    }
                    section = String(name);
                    continue;
                }
                const SizeType equals = line.IndexOf('=');
                if (equals == InvalidIndex)
                {
                    return Fail(error, lineNumber, "missing '='");
                }
                const StringView key = Trim(line.SubView(0, equals));
                if (key.IsEmpty())
                {
                    return Fail(error, lineNumber, "empty key");
                }
                Entry entry;
                entry.Section = section;
                entry.Key = String(key);
                entry.Value = String(Trim(line.SubView(equals + 1)));
                entry.Line = lineNumber;
                collected.PushBack(std::move(entry));
            }
            output = std::move(collected);
            return true;
        }

        /// <summary>按节名与键名查询首个匹配值。</summary>
        /// <param name="entries">已解析条目列表。</param>
        /// <param name="section">节名，全局节传空视图。</param>
        /// <param name="key">键名（区分大小写精确匹配）。</param>
        /// <param name="value">命中时写入值副本，未命中保持不变。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool TryGet(const Collections::List<Entry>& entries,
                                          StringView section, StringView key,
                                          String& value)
        {
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (StringView(entries[i].Section) == section &&
                    StringView(entries[i].Key) == key)
                {
                    value = entries[i].Value;
                    return true;
                }
            }
            return false;
        }

    private:
        static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return StringView(text.Data() + begin, end - begin);
        }

        static bool Fail(String* error, SizeType line, const char* message)
        {
            if (error != nullptr)
            {
                *error = String("line ") + String(std::to_string(line).c_str()) +
                         String(": ") + String(message);
            }
            return false;
        }
    };
}  // namespace ASL::Configuration

#endif  // ASL_CONFIGURATION_INISCANFAST_H
