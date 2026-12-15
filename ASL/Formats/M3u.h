#pragma once

// ============================================================================
//  ASL/Formats/M3u.h
//  M3U / M3U8 播放列表解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  M3U 是逐行文本：`#EXTM3U` 声明扩展格式，`#EXTINF:时长,标题` 描述下一行
//  媒体，其余 `#` 开头的行为标签（HLS 的 EXT-X-* 等），非注释行是 URI。
//  本模块保留标签与顺序信息：出现在 EXTINF 之后、URI 之前的标签归属该条目；
//  其余标签放在全局 Headers 中。不解析 HLS 分片加密、字节范围语义或编码。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 首行可带 UTF-8 BOM；行尾支持 CRLF/LF；空行跳过；
//  * EXTINF 后必须跟一个 URI，否则解析失败；连续两个 EXTINF 失败；
//  * 时长可为负数与小数（不接受指数），标题可含逗号；
//  * URI、标题、标签不得含 CR/LF；输入上限 1 MiB；
//  * 格式化时时长去掉多余尾零，条目顺序与标签归属保持不变。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个播放列表条目。</summary>
    struct M3uEntry final
    {
        /// <summary>媒体地址。</summary>
        std::string Uri;
        /// <summary>是否带 EXTINF。</summary>
        bool HasDuration = false;
        /// <summary>时长（秒）。</summary>
        double Duration = 0.0;
        /// <summary>标题。</summary>
        std::string Title;
        /// <summary>紧跟 EXTINF 的标签（不含 `#`）。</summary>
        std::vector<std::string> Tags;
    };

    /// <summary>一份播放列表。</summary>
    struct M3uPlaylist final
    {
        /// <summary>是否出现 #EXTM3U。</summary>
        bool Extended = false;
        /// <summary>全局标签（不含 `#`）。</summary>
        std::vector<std::string> Headers;
        /// <summary>条目列表。</summary>
        std::vector<M3uEntry> Entries;
    };

    /// <summary>M3U 解析与格式化。</summary>
    class M3uCodec final
    {
    public:
        /// <summary>输入最大字节数。</summary>
        static constexpr SizeType MaximumSize = 1u << 20;

        /// <summary>构造 <c>M3uCodec</c>：按参数初始化实例。</summary>
        M3uCodec() = delete;

        /// <summary>解析播放列表。</summary>
        /// <param name="text">完整文本。</param>
        /// <param name="playlist">输出；失败时保持原值。</param>
        /// <returns>EXTINF 与 URI 配对合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        M3uPlaylist& playlist)
        {
            if (text.size() > MaximumSize)
            {
                return false;
            }
            std::vector<std::string> lines;
            SplitLines(text, lines);
            M3uPlaylist parsed;
            bool pendingExtInf = false;
            M3uEntry pending;
            std::vector<std::string> pendingTags;
            bool first = true;
            for (const std::string& line : lines)
            {
                if (line.empty())
                {
                    continue;
                }
                if (first && line == "#EXTM3U")
                {
                    parsed.Extended = true;
                    first = false;
                    continue;
                }
                first = false;
                if (line.compare(0, 8, "#EXTINF:") == 0)
                {
                    if (pendingExtInf)
                    {
                        return false;
                    }
                    if (!ParseExtInf(line.substr(8), pending))
                    {
                        return false;
                    }
                    pending.HasDuration = true;
                    pendingTags.clear();
                    pendingExtInf = true;
                    continue;
                }
                if (line[0] == '#')
                {
                    if (pendingExtInf)
                    {
                        pendingTags.push_back(line.substr(1));
                    }
                    else
                    {
                        parsed.Headers.push_back(line.substr(1));
                    }
                    continue;
                }
                M3uEntry entry;
                if (pendingExtInf)
                {
                    entry = std::move(pending);
                    entry.Tags = std::move(pendingTags);
                    pending = M3uEntry{};
                    pendingExtInf = false;
                }
                entry.Uri = line;
                parsed.Entries.push_back(std::move(entry));
            }
            if (pendingExtInf)
            {
                return false;
            }
            playlist = std::move(parsed);
            return true;
        }

        /// <summary>格式化为 CRLF 文本。</summary>
        /// <param name="playlist">播放列表。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const M3uPlaylist& playlist,
                                         std::string& output)
        {
            output.clear();
            if (playlist.Extended)
            {
                output += "#EXTM3U\r\n";
            }
            for (const std::string& header : playlist.Headers)
            {
                if (header.empty() || !ValidText(header))
                {
                    output.clear();
                    return false;
                }
                output += '#';
                output += header;
                output += "\r\n";
            }
            for (const M3uEntry& entry : playlist.Entries)
            {
                if (entry.Uri.empty() || !ValidText(entry.Uri)
                    || entry.Uri[0] == '#')
                {
                    output.clear();
                    return false;
                }
                if (entry.HasDuration)
                {
                    if (!ValidText(entry.Title))
                    {
                        output.clear();
                        return false;
                    }
                    output += "#EXTINF:";
                    output += FormatDuration(entry.Duration);
                    output += ',';
                    output += entry.Title;
                    output += "\r\n";
                }
                for (const std::string& tag : entry.Tags)
                {
                    if (tag.empty() || !ValidText(tag))
                    {
                        output.clear();
                        return false;
                    }
                    output += '#';
                    output += tag;
                    output += "\r\n";
                }
                output += entry.Uri;
                output += "\r\n";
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

        /// <summary>解析 EXTINF 的时长与标题。</summary>
        [[nodiscard]] static bool ParseExtInf(const std::string& text,
                                              M3uEntry& entry)
        {
            const SizeType comma = text.find(',');
            const std::string durationText = comma == std::string::npos
                ? text
                : text.substr(0, comma);
            entry.Title = comma == std::string::npos
                ? std::string()
                : text.substr(comma + 1);
            return ParseDuration(durationText, entry.Duration);
        }

        /// <summary>解析十进制时长。</summary>
        [[nodiscard]] static bool ParseDuration(const std::string& text,
                                                double& value)
        {
            if (text.empty() || text.size() > 32)
            {
                return false;
            }
            SizeType offset = 0;
            bool negative = false;
            if (text[offset] == '-' || text[offset] == '+')
            {
                negative = text[offset] == '-';
                ++offset;
            }
            bool sawDigit = false;
            double result = 0.0;
            while (offset < text.size() && text[offset] >= '0'
                   && text[offset] <= '9')
            {
                result = result * 10.0 + static_cast<double>(text[offset] - '0');
                sawDigit = true;
                ++offset;
            }
            if (offset < text.size() && text[offset] == '.')
            {
                ++offset;
                double scale = 0.1;
                while (offset < text.size() && text[offset] >= '0'
                       && text[offset] <= '9')
                {
                    result += static_cast<double>(text[offset] - '0') * scale;
                    scale *= 0.1;
                    sawDigit = true;
                    ++offset;
                }
            }
            if (!sawDigit || offset != text.size()
                || !std::isfinite(result) || result > 1e15)
            {
                return false;
            }
            value = negative ? -result : result;
            return true;
        }

        /// <summary>格式化时长并去掉多余尾零。</summary>
        [[nodiscard]] static std::string FormatDuration(double value)
        {
            std::string text = std::to_string(value);
            const SizeType dot = text.find('.');
            if (dot != std::string::npos)
            {
                SizeType end = text.size();
                while (end > dot + 1 && text[end - 1] == '0')
                {
                    --end;
                }
                if (end == dot + 1)
                {
                    end = dot;
                }
                text.resize(end);
            }
            return text;
        }

        /// <summary>文本不含 NUL/CR/LF。</summary>
        [[nodiscard]] static bool ValidText(const std::string& text)
        {
            return text.find('\0') == std::string::npos
                   && text.find('\r') == std::string::npos
                   && text.find('\n') == std::string::npos;
        }
    };
}  // namespace ASL::Formats
