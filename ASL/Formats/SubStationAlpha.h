#pragma once

// ============================================================================
//  ASL/Formats/SubStationAlpha.h
//  SubStation Alpha（.ass / .ssa）字幕解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  ASS 由若干节组成：`[Script Info]` 存放键值元数据，`[V4+ Styles]`（SSA 为
//  `[V4 Styles]`）用 `Format:` 声明样式字段顺序、`Style:` 给出各行，
//  `[Events]` 同样以 `Format:` 声明字段、`Dialogue:` 给出字幕事件。事件
//  最后一个字段是文本，允许包含逗号；其余字段不得含逗号。本模块只做结构
//  解析与写回，不渲染 ASS 覆盖标签（如 \pos、\bord）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 节名与 `Format:`/`Style:`/`Dialogue:` 前缀大小写不敏感；
//  * `Style:`/`Dialogue:` 必须出现在对应 `Format:` 之后，字段数必须吻合；
//  * 事件最后一个字段（通常是 Text）按剩余内容整体保存，可含逗号；
//  * 空行与以 `;` 开头的注释行被忽略；`Comment:` 事件不保存；
//  * `[Fonts]`/`[Graphics]` 等未知节整体跳过；
//  * 格式化固定 CRLF，字段值不得含换行，非文本字段不得含逗号。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一份 ASS/SSA 文档的结构化内容。</summary>
    struct AssDocument final
    {
        /// <summary>Script Info 键值对（保持顺序）。</summary>
        std::vector<std::pair<std::string, std::string>> ScriptInfo;
        /// <summary>样式字段名。</summary>
        std::vector<std::string> StyleFormat;
        /// <summary>样式行（字段数等于 StyleFormat）。</summary>
        std::vector<std::vector<std::string>> Styles;
        /// <summary>事件字段名。</summary>
        std::vector<std::string> EventFormat;
        /// <summary>事件行（字段数等于 EventFormat）。</summary>
        std::vector<std::vector<std::string>> Events;
    };

    /// <summary>ASS/SSA 解析与格式化。</summary>
    class AssCodec final
    {
    public:
        /// <summary>构造 <c>AssCodec</c>：按参数初始化实例。</summary>
        AssCodec() = delete;

        /// <summary>解析 ASS/SSA 文本。</summary>
        /// <param name="text">完整文件内容。</param>
        /// <param name="document">输出；失败时保持原值。</param>
        /// <returns>节结构与字段数合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        AssDocument& document)
        {
            std::vector<std::string> lines;
            SplitLines(text, lines);
            enum class Section : UInt8
            {
                None,
                ScriptInfo,
                Styles,
                Events,
                Ignored
            };
            AssDocument parsed;
            Section section = Section::None;
            for (const std::string& raw : lines)
            {
                const std::string line = Trim(raw);
                if (line.empty() || line[0] == ';')
                {
                    continue;
                }
                if (line.front() == '[' && line.back() == ']')
                {
                    const std::string name = Lower(Trim(
                        line.substr(1, line.size() - 2)));
                    if (name == "script info")
                    {
                        section = Section::ScriptInfo;
                    }
                    else if (name == "v4+ styles" || name == "v4 styles")
                    {
                        section = Section::Styles;
                    }
                    else if (name == "events")
                    {
                        section = Section::Events;
                    }
                    else
                    {
                        section = Section::Ignored;
                    }
                    continue;
                }
                if (section == Section::Ignored)
                {
                    continue;
                }
                if (section == Section::ScriptInfo)
                {
                    const SizeType colon = line.find(':');
                    if (colon == std::string::npos)
                    {
                        return false;
                    }
                    std::string key = Trim(line.substr(0, colon));
                    if (key.empty())
                    {
                        return false;
                    }
                    parsed.ScriptInfo.push_back(
                        {std::move(key), Trim(line.substr(colon + 1))});
                    continue;
                }
                if (StartsWithNoCase(line, "Format:"))
                {
                    std::vector<std::string> fields;
                    if (!SplitFields(line.substr(7), fields)
                        || fields.size() < 2)
                    {
                        return false;
                    }
                    if (section == Section::Styles)
                    {
                        parsed.StyleFormat = std::move(fields);
                    }
                    else if (section == Section::Events)
                    {
                        parsed.EventFormat = std::move(fields);
                    }
                    else
                    {
                        return false;
                    }
                    continue;
                }
                if (section == Section::Styles)
                {
                    if (!StartsWithNoCase(line, "Style:"))
                    {
                        continue;
                    }
                    if (parsed.StyleFormat.empty())
                    {
                        return false;
                    }
                    std::vector<std::string> fields;
                    SplitAll(line.substr(6), fields);
                    if (fields.size() != parsed.StyleFormat.size())
                    {
                        return false;
                    }
                    parsed.Styles.push_back(std::move(fields));
                    continue;
                }
                if (section == Section::Events)
                {
                    if (!StartsWithNoCase(line, "Dialogue:"))
                    {
                        continue;
                    }
                    if (parsed.EventFormat.empty())
                    {
                        return false;
                    }
                    std::vector<std::string> fields;
                    if (!SplitWithTail(line.substr(9), parsed.EventFormat.size(),
                                       fields))
                    {
                        return false;
                    }
                    parsed.Events.push_back(std::move(fields));
                }
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>格式化为 CRLF 文本。</summary>
        /// <param name="document">文档内容。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const AssDocument& document,
                                         std::string& output)
        {
            output.clear();
            output += "[Script Info]\r\n";
            for (const auto& entry : document.ScriptInfo)
            {
                if (entry.first.empty() || !ValidSingleLine(entry.first)
                    || entry.first.find(':') != std::string::npos
                    || !ValidSingleLine(entry.second))
                {
                    output.clear();
                    return false;
                }
                output += entry.first;
                output += ": ";
                output += entry.second;
                output += "\r\n";
            }
            output += "\r\n";
            if (!document.StyleFormat.empty())
            {
                output += "[V4+ Styles]\r\n";
                output += "Format: ";
                output += JoinFields(document.StyleFormat);
                output += "\r\n";
                for (const std::vector<std::string>& style : document.Styles)
                {
                    if (style.size() != document.StyleFormat.size())
                    {
                        output.clear();
                        return false;
                    }
                    for (const std::string& field : style)
                    {
                        if (!ValidSingleLine(field)
                            || field.find(',') != std::string::npos)
                        {
                            output.clear();
                            return false;
                        }
                    }
                    output += "Style: ";
                    output += JoinFields(style);
                    output += "\r\n";
                }
                output += "\r\n";
            }
            if (!document.EventFormat.empty())
            {
                output += "[Events]\r\n";
                output += "Format: ";
                output += JoinFields(document.EventFormat);
                output += "\r\n";
                for (const std::vector<std::string>& event : document.Events)
                {
                    if (event.size() != document.EventFormat.size())
                    {
                        output.clear();
                        return false;
                    }
                    for (SizeType index = 0; index < event.size(); ++index)
                    {
                        if (!ValidSingleLine(event[index]))
                        {
                            output.clear();
                            return false;
                        }
                        if (index + 1 < event.size()
                            && event[index].find(',') != std::string::npos)
                        {
                            output.clear();
                            return false;
                        }
                    }
                    output += "Dialogue: ";
                    output += JoinFields(event);
                    output += "\r\n";
                }
            }
            return true;
        }

        /// <summary>查找字段下标。</summary>
        /// <param name="format">字段名列表。</param>
        /// <param name="name">字段名（大小写不敏感）。</param>
        /// <param name="index">输出下标。</param>
        /// <returns>找到时返回 true。</returns>
        [[nodiscard]] static bool FindField(const std::vector<std::string>& format,
                                            const std::string& name,
                                            SizeType& index)
        {
            const SizeType formatSize = format.size();
            for (SizeType position = 0; position < formatSize; ++position)
            {
                if (Lower(format[position]) == Lower(name))
                {
                    index = position;
                    return true;
                }
            }
            return false;
        }

        /// <summary>读取字段值。</summary>
        /// <param name="format">字段名列表。</param>
        /// <param name="fields">字段值列表。</param>
        /// <param name="name">字段名（大小写不敏感）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>字段存在且下标有效时返回 true。</returns>
        [[nodiscard]] static bool Field(const std::vector<std::string>& format,
                                        const std::vector<std::string>& fields,
                                        const std::string& name,
                                        std::string& value)
        {
            SizeType index = 0;
            if (!FindField(format, name, index) || index >= fields.size())
            {
                return false;
            }
            value = fields[index];
            return true;
        }

    private:
        /// <summary>按 CRLF/LF 拆行并去掉 BOM。</summary>
        static void SplitLines(const std::string& text,
                               std::vector<std::string>& lines)
        {
            lines.clear();
            SizeType offset = 0;
            if (text.size() >= 3 && static_cast<UInt8>(text[0]) == 0xEF
                && static_cast<UInt8>(text[1]) == 0xBB
                && static_cast<UInt8>(text[2]) == 0xBF)
            {
                offset = 3;
            }
            while (offset < text.size())
            {
                SizeType end = offset;
                while (end < text.size() && text[end] != '\n')
                {
                    ++end;
                }
                std::string line = text.substr(offset, end - offset);
                if (!line.empty() && line.back() == '\r')
                {
                    line.pop_back();
                }
                lines.push_back(std::move(line));
                if (end >= text.size())
                {
                    break;
                }
                offset = end + 1;
            }
        }

        /// <summary>去两端空白（空格与制表）。</summary>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType begin = 0;
            SizeType end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
            {
                ++begin;
            }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
            {
                --end;
            }
            return text.substr(begin, end - begin);
        }

        /// <summary>ASCII 转小写。</summary>
        [[nodiscard]] static std::string Lower(std::string text)
        {
            for (char& character : text)
            {
                if (character >= 'A' && character <= 'Z')
                {
                    character = static_cast<char>(character - 'A' + 'a');
                }
            }
            return text;
        }

        /// <summary>大小写不敏感前缀判断。</summary>
        [[nodiscard]] static bool StartsWithNoCase(const std::string& text,
                                                   const char* prefix)
        {
            const SizeType length = std::char_traits<char>::length(prefix);
            if (text.size() < length)
            {
                return false;
            }
            return Lower(text.substr(0, length)) == Lower(prefix);
        }

        /// <summary>按逗号拆分并去空白，要求每段非空。</summary>
        [[nodiscard]] static bool SplitFields(const std::string& text,
                                              std::vector<std::string>& fields)
        {
            fields.clear();
            SizeType offset = 0;
            while (true)
            {
                const SizeType comma = text.find(',', offset);
                std::string field = Trim(comma == std::string::npos
                    ? text.substr(offset)
                    : text.substr(offset, comma - offset));
                if (field.empty())
                {
                    return false;
                }
                fields.push_back(std::move(field));
                if (comma == std::string::npos)
                {
                    break;
                }
                offset = comma + 1;
            }
            return true;
        }

        /// <summary>按逗号拆分全部字段（保留空字段，去空白）。</summary>
        static void SplitAll(const std::string& text,
                             std::vector<std::string>& fields)
        {
            fields.clear();
            SizeType offset = 0;
            while (true)
            {
                const SizeType comma = text.find(',', offset);
                fields.push_back(Trim(comma == std::string::npos
                    ? text.substr(offset)
                    : text.substr(offset, comma - offset)));
                if (comma == std::string::npos)
                {
                    break;
                }
                offset = comma + 1;
            }
        }

        /// <summary>拆出 count 个字段，最后一个吞掉剩余逗号。</summary>
        [[nodiscard]] static bool SplitWithTail(const std::string& text,
                                                SizeType count,
                                                std::vector<std::string>& fields)
        {
            fields.clear();
            if (count == 0)
            {
                return false;
            }
            SizeType offset = 0;
            for (SizeType index = 0; index + 1 < count; ++index)
            {
                const SizeType comma = text.find(',', offset);
                if (comma == std::string::npos)
                {
                    return false;
                }
                fields.push_back(Trim(text.substr(offset, comma - offset)));
                offset = comma + 1;
            }
            fields.push_back(Trim(text.substr(offset)));
            return true;
        }

        /// <summary>字段不含换行。</summary>
        [[nodiscard]] static bool ValidSingleLine(const std::string& text)
        {
            return text.find('\r') == std::string::npos
                   && text.find('\n') == std::string::npos;
        }

        /// <summary>用逗号连接字段。</summary>
        [[nodiscard]] static std::string JoinFields(
            const std::vector<std::string>& fields)
        {
            std::string result;
            const SizeType fieldsSize = fields.size();
            for (SizeType index = 0; index < fieldsSize; ++index)
            {
                if (index != 0)
                {
                    result += ',';
                }
                result += fields[index];
            }
            return result;
        }
    };
}  // namespace ASL::Formats
