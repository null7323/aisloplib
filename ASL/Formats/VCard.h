#pragma once

// ============================================================================
//  ASL/Formats/VCard.h
//  vCard 3.0 / 4.0 解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  vCard 是联系人交换的文本格式：BEGIN:VCARD 与 END:VCARD 之间是一串
//  `[组.]属性;参数=值:内容` 行，长行可用「下一行以空格开头」的方式折行。
//  内容中的 `\`、`,`、`;`、换行需要在写盘时转义。本模块实现 3.0/4.0 的
//  严格子集，不含 2.1 的 QUOTED-PRINTABLE、照片二进制与同步语义。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 属性名、参数名统一转大写；组名保留原样；
//  * 参数必须写成 `NAME=value`，值可用双引号包裹以包含 `,`/`;`/`:`；
//  * 内容转义 `\\`、`\,`、`\;`、`\n`（或 `\N`），未知转义保留字符本身；
//  * 仅接受 VERSION 3.0 与 4.0，且必须有且仅有一个；
//  * 空行被忽略；折行必须出现在有效行之后；
//  * 单卡片上限 1 MiB，格式化输出固定 CRLF。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>vCard 参数（如 TYPE=work,voice）。</summary>
    struct VCardParameter final
    {
        /// <summary>参数名（大写）。</summary>
        std::string Name;
        /// <summary>参数值（保留逗号原样）。</summary>
        std::string Value;
    };

    /// <summary>vCard 属性。</summary>
    struct VCardProperty final
    {
        /// <summary>组名（可为空）。</summary>
        std::string Group;
        /// <summary>属性名（大写）。</summary>
        std::string Name;
        /// <summary>参数列表。</summary>
        std::vector<VCardParameter> Parameters;
        /// <summary>已反转义的内容。</summary>
        std::string Value;
    };

    /// <summary>一张 vCard。</summary>
    struct VCardDocument final
    {
        /// <summary>版本（"3.0" 或 "4.0"）。</summary>
        std::string Version = "4.0";
        /// <summary>除 BEGIN/END/VERSION 外的属性。</summary>
        std::vector<VCardProperty> Properties;
    };

    /// <summary>vCard 解析与格式化。</summary>
    class VCardCodec final
    {
    public:
        /// <summary>单卡片最大字节数。</summary>
        static constexpr SizeType MaximumSize = 1u << 20;

        /// <summary>构造 <c>VCardCodec</c>：按参数初始化实例。</summary>
        VCardCodec() = delete;

        /// <summary>解析一张 vCard。</summary>
        /// <param name="data">文本起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="document">输出；失败时保持原值。</param>
        /// <returns>结构完整且版本受支持时返回 true。</returns>
        [[nodiscard]] static bool Parse(const char* data, SizeType size,
                                        VCardDocument& document)
        {
            if (data == nullptr || size == 0 || size > MaximumSize)
            {
                return false;
            }
            std::vector<std::string> lines;
            if (!Unfold(data, size, lines))
            {
                return false;
            }
            VCardDocument parsed;
            bool beginSeen = false;
            bool endSeen = false;
            bool versionSeen = false;
            for (const std::string& line : lines)
            {
                if (line.empty())
                {
                    continue;
                }
                const SizeType colon = FindColon(line);
                if (colon == NoPosition)
                {
                    return false;
                }
                VCardProperty property;
                if (!ParseMeta(line.substr(0, colon), property))
                {
                    return false;
                }
                const std::string value = DecodeValue(line.substr(colon + 1));
                property.Value = value;
                if (property.Name == "BEGIN")
                {
                    if (beginSeen || endSeen || !property.Parameters.empty()
                        || !property.Group.empty() || Upper(value) != "VCARD")
                    {
                        return false;
                    }
                    beginSeen = true;
                }
                else if (property.Name == "END")
                {
                    if (!beginSeen || endSeen || !property.Parameters.empty()
                        || !property.Group.empty() || Upper(value) != "VCARD")
                    {
                        return false;
                    }
                    endSeen = true;
                }
                else if (property.Name == "VERSION")
                {
                    if (!beginSeen || endSeen || versionSeen
                        || !property.Parameters.empty()
                        || !property.Group.empty())
                    {
                        return false;
                    }
                    if (value != "3.0" && value != "4.0")
                    {
                        return false;
                    }
                    parsed.Version = value;
                    versionSeen = true;
                }
                else
                {
                    if (!beginSeen || endSeen)
                    {
                        return false;
                    }
                    parsed.Properties.push_back(std::move(property));
                }
            }
            if (!beginSeen || !endSeen || !versionSeen)
            {
                return false;
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>解析字符串形式的 vCard。</summary>
        /// <param name="text">文本。</param>
        /// <param name="document">输出。</param>
        /// <returns>结构完整且版本受支持时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        VCardDocument& document)
        {
            return Parse(text.data(), text.size(), document);
        }

        /// <summary>格式化为 CRLF 文本。</summary>
        /// <param name="document">卡片内容。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const VCardDocument& document,
                                         std::string& output)
        {
            output.clear();
            if (document.Version != "3.0" && document.Version != "4.0")
            {
                return false;
            }
            output += "BEGIN:VCARD\r\n";
            output += "VERSION:";
            output += document.Version;
            output += "\r\n";
            for (const VCardProperty& property : document.Properties)
            {
                if (!ValidateName(property.Name))
                {
                    output.clear();
                    return false;
                }
                if (!property.Group.empty())
                {
                    if (!ValidateName(property.Group))
                    {
                        output.clear();
                        return false;
                    }
                    output += property.Group;
                    output += '.';
                }
                output += property.Name;
                for (const VCardParameter& parameter : property.Parameters)
                {
                    if (!ValidateName(parameter.Name)
                        || !ValidateParameterValue(parameter.Value))
                    {
                        output.clear();
                        return false;
                    }
                    output += ';';
                    output += parameter.Name;
                    output += '=';
                    if (NeedsQuoting(parameter.Value))
                    {
                        output += '"';
                        output += parameter.Value;
                        output += '"';
                    }
                    else
                    {
                        output += parameter.Value;
                    }
                }
                output += ':';
                EncodeValue(property.Value, output);
                output += "\r\n";
            }
            output += "END:VCARD\r\n";
            return true;
        }

    private:
        /// <summary>无位置标记。</summary>
        static constexpr SizeType NoPosition = static_cast<SizeType>(-1);

        /// <summary>转大写（仅 ASCII）。</summary>
        [[nodiscard]] static std::string Upper(std::string text)
        {
            for (char& character : text)
            {
                if (character >= 'a' && character <= 'z')
                {
                    character = static_cast<char>(character - 'a' + 'A');
                }
            }
            return text;
        }

        /// <summary>把物理行展开为逻辑行（处理折行）。</summary>
        [[nodiscard]] static bool Unfold(const char* data, SizeType size,
                                         std::vector<std::string>& lines)
        {
            lines.clear();
            SizeType offset = 0;
            std::string current;
            bool have = false;
            while (offset < size)
            {
                SizeType end = offset;
                while (end < size && data[end] != '\r' && data[end] != '\n')
                {
                    ++end;
                }
                std::string line(data + offset, end - offset);
                if (end < size && data[end] == '\r')
                {
                    ++end;
                    if (end < size && data[end] == '\n')
                    {
                        ++end;
                    }
                }
                else if (end < size)
                {
                    ++end;
                }
                if (!line.empty() && (line[0] == ' ' || line[0] == '\t'))
                {
                    if (!have)
                    {
                        return false;
                    }
                    current.append(line, 1, std::string::npos);
                }
                else
                {
                    if (have)
                    {
                        lines.push_back(std::move(current));
                    }
                    current = std::move(line);
                    have = true;
                }
                offset = end;
            }
            if (have)
            {
                lines.push_back(std::move(current));
            }
            return true;
        }

        /// <summary>找到引号外的第一个冒号。</summary>
        [[nodiscard]] static SizeType FindColon(const std::string& line)
        {
            bool quoted = false;
            for (SizeType index = 0; index < line.size(); ++index)
            {
                const char character = line[index];
                if (character == '"')
                {
                    quoted = !quoted;
                }
                else if (!quoted && character == ':')
                {
                    return index;
                }
            }
            return NoPosition;
        }

        /// <summary>解析属性名、组名与参数。</summary>
        [[nodiscard]] static bool ParseMeta(const std::string& meta,
                                            VCardProperty& property)
        {
            if (meta.empty())
            {
                return false;
            }
            SizeType nameStart = 0;
            const SizeType dot = meta.find('.');
            const SizeType semicolon = meta.find(';');
            if (dot != std::string::npos
                && (semicolon == std::string::npos || dot < semicolon))
            {
                if (dot == 0)
                {
                    return false;
                }
                property.Group = meta.substr(0, dot);
                if (!ValidateName(property.Group))
                {
                    return false;
                }
                nameStart = dot + 1;
            }
            SizeType nameEnd = meta.find(';', nameStart);
            if (nameEnd == std::string::npos)
            {
                nameEnd = meta.size();
            }
            property.Name = Upper(meta.substr(nameStart, nameEnd - nameStart));
            if (!ValidateName(property.Name))
            {
                return false;
            }
            SizeType position = nameEnd;
            while (position < meta.size())
            {
                ++position;  // 跳过 ';'
                const SizeType nameBegin = position;
                while (position < meta.size() && meta[position] != '='
                       && meta[position] != ';')
                {
                    ++position;
                }
                if (position >= meta.size() || meta[position] != '=')
                {
                    return false;
                }
                VCardParameter parameter;
                parameter.Name =
                    Upper(meta.substr(nameBegin, position - nameBegin));
                if (!ValidateName(parameter.Name))
                {
                    return false;
                }
                ++position;
                if (position < meta.size() && meta[position] == '"')
                {
                    ++position;
                    bool closed = false;
                    while (position < meta.size())
                    {
                        const char character = meta[position];
                        ++position;
                        if (character == '"')
                        {
                            closed = true;
                            break;
                        }
                        if (character == '\\' && position < meta.size())
                        {
                            parameter.Value += meta[position];
                            ++position;
                            continue;
                        }
                        parameter.Value += character;
                    }
                    if (!closed || (position < meta.size()
                                    && meta[position] != ';'))
                    {
                        return false;
                    }
                }
                else
                {
                    const SizeType valueBegin = position;
                    while (position < meta.size() && meta[position] != ';')
                    {
                        ++position;
                    }
                    parameter.Value =
                        meta.substr(valueBegin, position - valueBegin);
                }
                property.Parameters.push_back(std::move(parameter));
            }
            return true;
        }

        /// <summary>反转义内容。</summary>
        [[nodiscard]] static std::string DecodeValue(const std::string& raw)
        {
            std::string value;
            value.reserve(raw.size());
            for (SizeType index = 0; index < raw.size(); ++index)
            {
                if (raw[index] != '\\' || index + 1 >= raw.size())
                {
                    value += raw[index];
                    continue;
                }
                ++index;
                switch (raw[index])
                {
                case 'n':
                case 'N':
                    value += '\n';
                    break;
                case ',':
                    value += ',';
                    break;
                case ';':
                    value += ';';
                    break;
                case '\\':
                    value += '\\';
                    break;
                default:
                    value += raw[index];
                    break;
                }
            }
            return value;
        }

        /// <summary>转义内容。</summary>
        static void EncodeValue(const std::string& value, std::string& output)
        {
            for (char character : value)
            {
                switch (character)
                {
                case '\\':
                    output += "\\\\";
                    break;
                case '\n':
                    output += "\\n";
                    break;
                case '\r':
                    break;
                case ',':
                    output += "\\,";
                    break;
                case ';':
                    output += "\\;";
                    break;
                default:
                    output += character;
                    break;
                }
            }
        }

        /// <summary>属性/参数/组名是否合法。</summary>
        [[nodiscard]] static bool ValidateName(const std::string& name)
        {
            if (name.empty())
            {
                return false;
            }
            for (char character : name)
            {
                const bool alnum = (character >= 'A' && character <= 'Z')
                                   || (character >= 'a' && character <= 'z')
                                   || (character >= '0' && character <= '9');
                if (!alnum && character != '-')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>参数值是否可输出。</summary>
        [[nodiscard]] static bool ValidateParameterValue(
            const std::string& value)
        {
            for (char character : value)
            {
                if (character == '"' || character == '\r' || character == '\n'
                    || character == '\0')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>参数值是否需要加引号。</summary>
        [[nodiscard]] static bool NeedsQuoting(const std::string& value)
        {
            if (value.empty())
            {
                return false;
            }
            if (value.front() == ' ' || value.back() == ' ')
            {
                return true;
            }
            return value.find(',') != std::string::npos
                   || value.find(';') != std::string::npos
                   || value.find(':') != std::string::npos;
        }
    };
}  // namespace ASL::Formats
