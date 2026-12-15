#pragma once

// ============================================================================
//  ASL/Formats/WebVtt.h
//  WebVTT 字幕解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  WebVTT 是 HTML5 的标准字幕格式：首行必须是 WEBVTT（可带描述），随后以
//  空行分隔注释（NOTE）、样式（STYLE）、区域（REGION）与 cue。cue 由可选
//  标识行、时间行 `start --> end [settings]` 与一至多行文本组成，时间戳用
//  点号毫秒（mm:ss.ttt 或 hh:mm:ss.ttt）。本模块只处理文本层，不解析
//  cue 样式设置或 ::cue 规则。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 首行必须是 WEBVTT（后接空白或行尾），否则整份文档拒绝；
//  * 时间戳毫秒固定 3 位小数点；分钟/秒固定 2 位并限 0..59；
//  * 起止时间倒置、缺结束时间、逗号毫秒、位数不符均返回 false；
//  * NOTE 注释按块保存，STYLE/REGION 块被跳过；
//  * cue 标识不得包含 `-->` 或换行；空文本 cue 允许；
//  * 输入可带 UTF-8 BOM 与 CRLF/LF，格式化固定 CRLF。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一条 WebVTT cue。</summary>
    struct WebVttCue final
    {
        /// <summary>可选标识。</summary>
        std::string Id;
        /// <summary>起始时间（毫秒）。</summary>
        UInt64 StartMilliseconds = 0;
        /// <summary>结束时间（毫秒）。</summary>
        UInt64 EndMilliseconds = 0;
        /// <summary>时间行后的设置文本。</summary>
        std::string Settings;
        /// <summary>文本，多行以 `\n` 分隔。</summary>
        std::string Text;
    };

    /// <summary>一份 WebVTT 文档。</summary>
    struct WebVttDocument final
    {
        /// <summary>WEBVTT 行之后的描述文本。</summary>
        std::string Header;
        /// <summary>cue 列表。</summary>
        std::vector<WebVttCue> Cues;
        /// <summary>NOTE 块文本（不含 NOTE 前缀）。</summary>
        std::vector<std::string> Notes;
    };

    /// <summary>WebVTT 解析与格式化。</summary>
    class WebVttCodec final
    {
    public:
        /// <summary>输入最大字节数。</summary>
        static constexpr SizeType MaximumSize = 16u << 20;

        /// <summary>构造 <c>WebVttCodec</c>：按参数初始化实例。</summary>
        WebVttCodec() = delete;

        /// <summary>解析 WebVTT 文档。</summary>
        /// <param name="text">完整文件内容。</param>
        /// <param name="document">输出；失败时保持原值。</param>
        /// <returns>头部与全部块合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        WebVttDocument& document)
        {
            if (text.size() > MaximumSize)
            {
                return false;
            }
            std::vector<std::string> lines;
            SizeType offset = 0;
            if (text.size() >= 3
                && static_cast<UInt8>(text[0]) == 0xEF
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
            if (lines.empty())
            {
                return false;
            }
            const std::string& first = lines[0];
            if (first.compare(0, 6, "WEBVTT") != 0
                || (first.size() > 6 && first[6] != ' '
                    && first[6] != '\t'))
            {
                return false;
            }
            WebVttDocument parsed;
            parsed.Header = first.size() > 6 ? Trim(first.substr(6)) : "";
            SizeType index = 1;
            while (index < lines.size())
            {
                while (index < lines.size() && lines[index].empty())
                {
                    ++index;
                }
                if (index >= lines.size())
                {
                    break;
                }
                if (IsKeyword(lines[index], "NOTE"))
                {
                    std::string note;
                    const std::string& header = lines[index];
                    if (header.size() > 4)
                    {
                        note = Trim(header.substr(4));
                    }
                    ++index;
                    while (index < lines.size() && !lines[index].empty())
                    {
                        if (!note.empty())
                        {
                            note += '\n';
                        }
                        note += lines[index];
                        ++index;
                    }
                    parsed.Notes.push_back(std::move(note));
                    continue;
                }
                if (IsKeyword(lines[index], "STYLE")
                    || IsKeyword(lines[index], "REGION"))
                {
                    while (index < lines.size() && !lines[index].empty())
                    {
                        ++index;
                    }
                    continue;
                }
                WebVttCue cue;
                if (lines[index].find("-->") == std::string::npos)
                {
                    cue.Id = lines[index];
                    if (cue.Id.find('\r') != std::string::npos)
                    {
                        return false;
                    }
                    ++index;
                    if (index >= lines.size())
                    {
                        return false;
                    }
                }
                if (!ParseTimingLine(lines[index], cue))
                {
                    return false;
                }
                ++index;
                bool hasText = false;
                while (index < lines.size() && !lines[index].empty())
                {
                    if (hasText)
                    {
                        cue.Text += '\n';
                    }
                    cue.Text += lines[index];
                    hasText = true;
                    ++index;
                }
                parsed.Cues.push_back(std::move(cue));
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>格式化为 CRLF WebVTT 文本。</summary>
        /// <param name="document">文档内容。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const WebVttDocument& document,
                                         std::string& output)
        {
            output.clear();
            if (document.Header.find('\r') != std::string::npos
                || document.Header.find('\n') != std::string::npos)
            {
                return false;
            }
            output = "WEBVTT";
            if (!document.Header.empty())
            {
                output += ' ';
                output += document.Header;
            }
            output += "\r\n\r\n";
            for (const std::string& note : document.Notes)
            {
                output += "NOTE";
                if (!note.empty())
                {
                    output += ' ';
                    output += note;
                }
                output += "\r\n\r\n";
            }
            for (const WebVttCue& cue : document.Cues)
            {
                if (cue.StartMilliseconds > cue.EndMilliseconds)
                {
                    output.clear();
                    return false;
                }
                if (!cue.Id.empty())
                {
                    if (cue.Id.find("-->") != std::string::npos
                        || cue.Id.find('\r') != std::string::npos
                        || cue.Id.find('\n') != std::string::npos)
                    {
                        output.clear();
                        return false;
                    }
                    output += cue.Id;
                    output += "\r\n";
                }
                output += FormatTime(cue.StartMilliseconds);
                output += " --> ";
                output += FormatTime(cue.EndMilliseconds);
                if (!cue.Settings.empty())
                {
                    if (cue.Settings.find('\r') != std::string::npos
                        || cue.Settings.find('\n') != std::string::npos)
                    {
                        output.clear();
                        return false;
                    }
                    output += ' ';
                    output += cue.Settings;
                }
                output += "\r\n";
                for (char character : cue.Text)
                {
                    if (character != '\r')
                    {
                        output += character;
                    }
                }
                output += "\r\n\r\n";
            }
            return true;
        }

        /// <summary>把毫秒格式化为 HH:MM:SS.mmm。</summary>
        /// <param name="milliseconds">毫秒数。</param>
        /// <returns>时间文本。</returns>
        [[nodiscard]] static std::string FormatTime(UInt64 milliseconds)
        {
            std::string result;
            const UInt64 hours = milliseconds / 3600000u;
            const UInt64 minutes = (milliseconds / 60000u) % 60u;
            const UInt64 seconds = (milliseconds / 1000u) % 60u;
            const UInt64 millis = milliseconds % 1000u;
            AppendPadded(result, hours, 2);
            result += ':';
            AppendPadded(result, minutes, 2);
            result += ':';
            AppendPadded(result, seconds, 2);
            result += '.';
            AppendPadded(result, millis, 3);
            return result;
        }

    private:
        /// <summary>去掉两端空格与制表符。</summary>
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

        /// <summary>是否为指定关键字块（后接空白或行尾）。</summary>
        [[nodiscard]] static bool IsKeyword(const std::string& line,
                                            const char* keyword)
        {
            const SizeType length = std::char_traits<char>::length(keyword);
            if (line.compare(0, length, keyword) != 0)
            {
                return false;
            }
            if (line.size() == length)
            {
                return true;
            }
            return line[length] == ' ' || line[length] == '\t';
        }

        /// <summary>解析时间行。</summary>
        [[nodiscard]] static bool ParseTimingLine(const std::string& line,
                                                  WebVttCue& cue)
        {
            const SizeType arrow = line.find("-->");
            if (arrow == std::string::npos)
            {
                return false;
            }
            const std::string startText = Trim(line.substr(0, arrow));
            const std::string rest = Trim(line.substr(arrow + 3));
            if (startText.empty() || rest.empty())
            {
                return false;
            }
            SizeType endLength = 0;
            while (endLength < rest.size() && rest[endLength] != ' '
                   && rest[endLength] != '\t')
            {
                ++endLength;
            }
            const std::string endText = rest.substr(0, endLength);
            cue.Settings = Trim(rest.substr(endLength));
            UInt64 start = 0;
            UInt64 end = 0;
            if (!ParseTime(startText, start) || !ParseTime(endText, end)
                || start > end)
            {
                return false;
            }
            cue.StartMilliseconds = start;
            cue.EndMilliseconds = end;
            return true;
        }

        /// <summary>解析 mm:ss.ttt 或 hh:mm:ss.ttt。</summary>
        [[nodiscard]] static bool ParseTime(const std::string& text,
                                            UInt64& milliseconds)
        {
            const SizeType dot = text.rfind('.');
            if (dot == std::string::npos || text.size() - dot - 1 != 3)
            {
                return false;
            }
            const std::string clock = text.substr(0, dot);
            const std::string fraction = text.substr(dot + 1);
            UInt64 millis = 0;
            for (char character : fraction)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                millis = millis * 10u + static_cast<UInt64>(character - '0');
            }
            std::vector<std::string> parts;
            SizeType start = 0;
            while (true)
            {
                const SizeType colon = clock.find(':', start);
                if (colon == std::string::npos)
                {
                    parts.push_back(clock.substr(start));
                    break;
                }
                parts.push_back(clock.substr(start, colon - start));
                start = colon + 1;
            }
            if (parts.size() != 2 && parts.size() != 3)
            {
                return false;
            }
            UInt32 hours = 0;
            UInt32 minutes = 0;
            UInt32 seconds = 0;
            if (parts.size() == 3)
            {
                if (parts[0].size() < 2 || parts[0].size() > 4)
                {
                    return false;
                }
                for (char character : parts[0])
                {
                    if (character < '0' || character > '9')
                    {
                        return false;
                    }
                    hours = hours * 10u
                            + static_cast<UInt32>(character - '0');
                }
            }
            if (!ParseUnsigned(parts[parts.size() - 2], minutes)
                || !ParseUnsigned(parts[parts.size() - 1], seconds))
            {
                return false;
            }
            if (minutes > 59 || seconds > 59 || hours > 100000u)
            {
                return false;
            }
            milliseconds = ((static_cast<UInt64>(hours) * 60u + minutes) * 60u
                            + seconds) * 1000u + millis;
            return true;
        }

        /// <summary>解析固定两位数字。</summary>
        [[nodiscard]] static bool ParseUnsigned(const std::string& text,
                                                UInt32& value)
        {
            if (text.size() != 2)
            {
                return false;
            }
            UInt32 result = 0;
            for (char character : text)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                result = result * 10u
                         + static_cast<UInt32>(character - '0');
            }
            value = result;
            return true;
        }

        /// <summary>追加定宽补零数字。</summary>
        static void AppendPadded(std::string& output, UInt64 value,
                                 SizeType width)
        {
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length] = static_cast<char>('0' + value % 10u);
                value /= 10u;
                ++length;
            } while (value != 0);
            while (length < width)
            {
                buffer[length] = '0';
                ++length;
            }
            while (length > 0)
            {
                --length;
                output += buffer[length];
            }
        }
    };
}  // namespace ASL::Formats
