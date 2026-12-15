#pragma once

// ============================================================================
//  ASL/Formats/Sdp.h
//  SDP（RFC 4566）会话描述解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  SDP 是纯文本的会话描述：每行 `x=值`，首行必须 `v=0`。会话级行描述
//  发起者（o=）、会话名（s=）、连接（c=）、时间（t=）与属性（a=）；`m=` 行
//  开启一个媒体段（类型、端口、协议、格式列表），其后的行归属该媒体。本模块
//  保留所有行原始顺序与内容，只额外解析 `m=` 的四个基本字段，不解释属性
//  语义、不处理 offer/answer 状态。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 首行必须是 v=0 且只出现一次；行类型为小写字母，值不得为空；
//  * `m=` 至少三段，单空格分隔；端口 0..65535，可带 `/数量`（1..65535）；
//  * 空行被跳过；未知但合法的小写行原样保留；
//  * 输入可为 CRLF 或 LF，可带 UTF-8 BOM；格式化固定 CRLF；
//  * 值中不得含换行；媒体类型/协议/格式不得含空白。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个媒体段。</summary>
    struct SdpMedia final
    {
        /// <summary>媒体类型（audio/video/...）。</summary>
        std::string Type;
        /// <summary>端口（0 表示禁用）。</summary>
        UInt16 Port = 0;
        /// <summary>端口数量（默认 1）。</summary>
        UInt16 PortCount = 1;
        /// <summary>传输协议（如 RTP/AVP）。</summary>
        std::string Protocol;
        /// <summary>负载格式列表。</summary>
        std::vector<std::string> Formats;
        /// <summary>该媒体段随后出现的行（类型字符 + 值）。</summary>
        std::vector<std::pair<char, std::string>> Lines;
    };

    /// <summary>一份 SDP 文档。</summary>
    struct SdpDocument final
    {
        /// <summary>会话级行（不含 v= 与 m=）。</summary>
        std::vector<std::pair<char, std::string>> SessionLines;
        /// <summary>媒体段列表。</summary>
        std::vector<SdpMedia> Media;
    };

    /// <summary>SDP 解析与格式化。</summary>
    class SdpCodec final
    {
    public:
        /// <summary>输入最大字节数。</summary>
        static constexpr SizeType MaximumSize = 1u << 20;

        /// <summary>构造 <c>SdpCodec</c>：按参数初始化实例。</summary>
        SdpCodec() = delete;

        /// <summary>解析 SDP 文本。</summary>
        /// <param name="text">完整文本。</param>
        /// <param name="document">输出；失败时保持原值。</param>
        /// <returns>首行、行类型与媒体行均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        SdpDocument& document)
        {
            if (text.size() > MaximumSize)
            {
                return false;
            }
            std::vector<std::string> lines;
            SplitLines(text, lines);
            SdpDocument parsed;
            bool sawVersion = false;
            bool sawAny = false;
            SdpMedia* current = nullptr;
            for (const std::string& line : lines)
            {
                if (line.empty())
                {
                    continue;
                }
                if (line.size() < 2 || line[1] != '=')
                {
                    return false;
                }
                const char type = line[0];
                if (type < 'a' || type > 'z')
                {
                    return false;
                }
                const std::string value = line.substr(2);
                if (value.empty())
                {
                    return false;
                }
                if (type == 'v')
                {
                    if (sawAny || sawVersion || value != "0")
                    {
                        return false;
                    }
                    sawVersion = true;
                    sawAny = true;
                    continue;
                }
                if (!sawVersion)
                {
                    return false;
                }
                sawAny = true;
                if (type == 'm')
                {
                    SdpMedia media;
                    if (!ParseMedia(value, media))
                    {
                        return false;
                    }
                    parsed.Media.push_back(std::move(media));
                    current = &parsed.Media.back();
                }
                else if (current != nullptr)
                {
                    current->Lines.push_back({type, value});
                }
                else
                {
                    parsed.SessionLines.push_back({type, value});
                }
            }
            if (!sawVersion)
            {
                return false;
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>格式化为 CRLF 文本。</summary>
        /// <param name="document">文档内容。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>行与媒体字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const SdpDocument& document,
                                         std::string& output)
        {
            output.clear();
            output = "v=0\r\n";
            for (const auto& line : document.SessionLines)
            {
                if (!ValidateLine(line.first, line.second))
                {
                    output.clear();
                    return false;
                }
                output += line.first;
                output += '=';
                output += line.second;
                output += "\r\n";
            }
            for (const SdpMedia& media : document.Media)
            {
                if (!ValidateToken(media.Type) || !ValidateToken(media.Protocol)
                    || media.PortCount == 0 || media.Formats.empty())
                {
                    output.clear();
                    return false;
                }
                output += "m=";
                output += media.Type;
                output += ' ';
                output += std::to_string(media.Port);
                if (media.PortCount != 1)
                {
                    output += '/';
                    output += std::to_string(media.PortCount);
                }
                output += ' ';
                output += media.Protocol;
                for (const std::string& format : media.Formats)
                {
                    if (!ValidateToken(format))
                    {
                        output.clear();
                        return false;
                    }
                    output += ' ';
                    output += format;
                }
                output += "\r\n";
                for (const auto& line : media.Lines)
                {
                    if (!ValidateLine(line.first, line.second))
                    {
                        output.clear();
                        return false;
                    }
                    output += line.first;
                    output += '=';
                    output += line.second;
                    output += "\r\n";
                }
            }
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

        /// <summary>解析 m= 行。</summary>
        [[nodiscard]] static bool ParseMedia(const std::string& value,
                                             SdpMedia& media)
        {
            std::vector<std::string> tokens;
            SizeType offset = 0;
            while (true)
            {
                const SizeType space = value.find(' ', offset);
                std::string token = space == std::string::npos
                    ? value.substr(offset)
                    : value.substr(offset, space - offset);
                if (token.empty())
                {
                    return false;
                }
                tokens.push_back(std::move(token));
                if (space == std::string::npos)
                {
                    break;
                }
                offset = space + 1;
            }
            if (tokens.size() < 3)
            {
                return false;
            }
            media.Type = tokens[0];
            if (!ValidateToken(media.Type))
            {
                return false;
            }
            const SizeType slash = tokens[1].find('/');
            const std::string portText = slash == std::string::npos
                ? tokens[1]
                : tokens[1].substr(0, slash);
            UInt32 port = 0;
            if (!ParseNumber(portText, 0xFFFFu, port))
            {
                return false;
            }
            media.Port = static_cast<UInt16>(port);
            if (slash != std::string::npos)
            {
                UInt32 count = 0;
                if (!ParseNumber(tokens[1].substr(slash + 1), 0xFFFFu, count)
                    || count == 0)
                {
                    return false;
                }
                media.PortCount = static_cast<UInt16>(count);
            }
            media.Protocol = tokens[2];
            if (!ValidateToken(media.Protocol))
            {
                return false;
            }
            for (SizeType index = 3; index < tokens.size(); ++index)
            {
                if (!ValidateToken(tokens[index]))
                {
                    return false;
                }
                media.Formats.push_back(tokens[index]);
            }
            if (media.Formats.empty())
            {
                return false;
            }
            return true;
        }

        /// <summary>解析十进制数字。</summary>
        [[nodiscard]] static bool ParseNumber(const std::string& text,
                                              UInt32 limit, UInt32& value)
        {
            if (text.empty() || text.size() > 10)
            {
                return false;
            }
            UInt64 result = 0;
            for (char character : text)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                result = result * 10u
                         + static_cast<UInt64>(character - '0');
                if (result > limit)
                {
                    return false;
                }
            }
            value = static_cast<UInt32>(result);
            return true;
        }

        /// <summary>媒体字段不得含空白或控制字符。</summary>
        [[nodiscard]] static bool ValidateToken(const std::string& text)
        {
            if (text.empty())
            {
                return false;
            }
            for (char character : text)
            {
                if (character <= ' ' || character == 127)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>行类型小写且值非空、无换行。</summary>
        [[nodiscard]] static bool ValidateLine(char type,
                                               const std::string& value)
        {
            if (type < 'a' || type > 'z' || value.empty())
            {
                return false;
            }
            return value.find('\r') == std::string::npos
                   && value.find('\n') == std::string::npos;
        }
    };
}  // namespace ASL::Formats
