#pragma once

// ============================================================================
//  ASL/Formats/SubRip.h
//  SubRip（.srt）字幕解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  SubRip 以空行分隔字幕块，每块是「序号 / 时间行 / 一至多行文本」：
//      1
//      00:00:01,000 --> 00:00:04,000
//      Hello
//      World
//  时间行的毫秒分隔符有逗号与点号两种写法。本模块只处理文本层，不含
//  字体、样式标签（如 {\i1}）或编码探测。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 输入可为 CRLF 或 LF，可带 UTF-8 BOM；
//  * 序号为非零十进制，时间行必须含 `-->`，起止时间按毫秒保存；
//  * 时间格式 HH:MM:SS,mmm，小时至少两位，毫秒 1..3 位右侧补零；
//  * 起止时间倒置、缺文本、空序号、坏时间格式均返回 false；
//  * 格式化固定 CRLF，文本中的 `\r` 被丢弃，块之间空一行。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一条字幕。</summary>
    struct SubRipCue final
    {
        /// <summary>序号（非零）。</summary>
        UInt32 Index = 0;
        /// <summary>起始时间（毫秒）。</summary>
        UInt64 StartMilliseconds = 0;
        /// <summary>结束时间（毫秒）。</summary>
        UInt64 EndMilliseconds = 0;
        /// <summary>文本，多行以 `\n` 分隔。</summary>
        std::string Text;
    };

    /// <summary>SubRip 解析与格式化。</summary>
    class SubRipCodec final
    {
    public:
        /// <summary>输入最大字节数。</summary>
        static constexpr SizeType MaximumSize = 16u << 20;

        /// <summary>构造 <c>SubRipCodec</c>：按参数初始化实例。</summary>
        SubRipCodec() = delete;

        /// <summary>解析字幕文本。</summary>
        /// <param name="text">完整文件内容。</param>
        /// <param name="cues">输出字幕列表（覆盖旧内容）。</param>
        /// <returns>全部块合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        std::vector<SubRipCue>& cues)
        {
            cues.clear();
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
            std::vector<SubRipCue> parsed;
            SizeType lineIndex = 0;
            while (lineIndex < lines.size())
            {
                while (lineIndex < lines.size() && lines[lineIndex].empty())
                {
                    ++lineIndex;
                }
                if (lineIndex >= lines.size())
                {
                    break;
                }
                UInt32 index = 0;
                if (!ParseUnsigned(lines[lineIndex], index) || index == 0)
                {
                    return false;
                }
                ++lineIndex;
                if (lineIndex >= lines.size())
                {
                    return false;
                }
                std::string startText;
                std::string endText;
                if (!SplitArrow(lines[lineIndex], startText, endText))
                {
                    return false;
                }
                UInt64 start = 0;
                UInt64 end = 0;
                if (!ParseTime(startText, start)
                    || !ParseTime(endText, end) || start > end)
                {
                    return false;
                }
                ++lineIndex;
                std::string body;
                bool hasText = false;
                while (lineIndex < lines.size() && !lines[lineIndex].empty())
                {
                    if (hasText)
                    {
                        body += '\n';
                    }
                    body += lines[lineIndex];
                    hasText = true;
                    ++lineIndex;
                }
                if (!hasText)
                {
                    return false;
                }
                SubRipCue cue;
                cue.Index = index;
                cue.StartMilliseconds = start;
                cue.EndMilliseconds = end;
                cue.Text = std::move(body);
                parsed.push_back(std::move(cue));
            }
            cues = std::move(parsed);
            return true;
        }

        /// <summary>格式化为 .srt 文本（CRLF）。</summary>
        /// <param name="cues">字幕列表。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>序号与时间合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const std::vector<SubRipCue>& cues,
                                         std::string& output)
        {
            output.clear();
            for (const SubRipCue& cue : cues)
            {
                if (cue.Index == 0 || cue.StartMilliseconds > cue.EndMilliseconds
                    || cue.Text.empty())
                {
                    output.clear();
                    return false;
                }
                AppendUnsigned(output, cue.Index);
                output += "\r\n";
                output += FormatTime(cue.StartMilliseconds);
                output += " --> ";
                output += FormatTime(cue.EndMilliseconds);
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

        /// <summary>把毫秒格式化为 HH:MM:SS,mmm。</summary>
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
            result += ',';
            AppendPadded(result, millis, 3);
            return result;
        }

    private:
        /// <summary>无符号十进制解析（允许前导零）。</summary>
        [[nodiscard]] static bool ParseUnsigned(const std::string& text,
                                                UInt32& value)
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
                if (result > 0xFFFFFFFFu)
                {
                    return false;
                }
            }
            value = static_cast<UInt32>(result);
            return true;
        }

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

        /// <summary>拆分 `起始 --> 结束`。</summary>
        [[nodiscard]] static bool SplitArrow(const std::string& line,
                                             std::string& start,
                                             std::string& end)
        {
            const SizeType arrow = line.find("-->");
            if (arrow == std::string::npos)
            {
                return false;
            }
            start = Trim(line.substr(0, arrow));
            end = Trim(line.substr(arrow + 3));
            return !start.empty() && !end.empty();
        }

        /// <summary>解析时间戳为毫秒。</summary>
        [[nodiscard]] static bool ParseTime(const std::string& text,
                                            UInt64& milliseconds)
        {
            SizeType separator = text.rfind(',');
            if (separator == std::string::npos)
            {
                separator = text.rfind('.');
            }
            if (separator == std::string::npos)
            {
                return false;
            }
            const std::string clock = text.substr(0, separator);
            const std::string fraction = text.substr(separator + 1);
            if (fraction.empty() || fraction.size() > 3)
            {
                return false;
            }
            UInt64 millis = 0;
            for (char character : fraction)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                millis = millis * 10u
                         + static_cast<UInt64>(character - '0');
            }
            for (SizeType index = fraction.size(); index < 3; ++index)
            {
                millis *= 10u;
            }
            const SizeType firstColon = clock.find(':');
            if (firstColon == std::string::npos)
            {
                return false;
            }
            const SizeType secondColon = clock.find(':', firstColon + 1);
            if (secondColon == std::string::npos
                || clock.find(':', secondColon + 1) != std::string::npos)
            {
                return false;
            }
            UInt32 hours = 0;
            UInt32 minutes = 0;
            UInt32 seconds = 0;
            if (!ParseUnsigned(clock.substr(0, firstColon), hours)
                || !ParseUnsigned(clock.substr(firstColon + 1,
                                               secondColon - firstColon - 1),
                                  minutes)
                || !ParseUnsigned(clock.substr(secondColon + 1), seconds))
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

        /// <summary>追加无符号十进制。</summary>
        static void AppendUnsigned(std::string& output, UInt32 value)
        {
            char buffer[10];
            SizeType length = 0;
            do
            {
                buffer[length] = static_cast<char>('0' + value % 10u);
                value /= 10u;
                ++length;
            } while (value != 0);
            while (length > 0)
            {
                --length;
                output += buffer[length];
            }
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
