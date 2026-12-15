#pragma once

// ============================================================================
//  ASL/Net/IrcMessage.h
//  IRC（RFC 1459 / 2812）协议行解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  IRC 是 CRLF 分隔的文本协议：一行可选 `:prefix`、命令、最多 14 个中间
//  参数，以及以空格和 `:` 引导的尾参数（可含空格）。命令大小写不敏感，
//  但本模块保留原始文本；数字回复（如 001）作为普通命令处理。本模块只做
//  单行编解码，不含连接注册、频道状态或 CTCP。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 行最长 512 字节（含 CRLF）；输入可带或不带 CRLF；
//  * prefix 不得为空且不含空格；命令不得为空；参数总数最多 15；
//  * 中间参数不得为空、不得以 `:` 开头、不得含空格；
//  * 尾参数以 `:` 开头，可以为空；解析时保存 HasTrailing；
//  * 任何字段都不得包含 NUL、CR、LF；格式化输出以 CRLF 结束。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Net
{
    /// <summary>一条 IRC 消息。</summary>
    struct IrcMessage final
    {
        /// <summary>前缀（不含冒号）。</summary>
        std::string Prefix;
        /// <summary>命令。</summary>
        std::string Command;
        /// <summary>中间参数（不含尾参数）。</summary>
        std::vector<std::string> Params;
        /// <summary>是否带尾参数。</summary>
        bool HasTrailing = false;
        /// <summary>尾参数（可为空）。</summary>
        std::string Trailing;
    };

    /// <summary>IRC 行解析与格式化。</summary>
    class IrcCodec final
    {
    public:
        /// <summary>最大行长（含 CRLF）。</summary>
        static constexpr SizeType MaximumSize = 512;
        /// <summary>参数总数上限。</summary>
        static constexpr SizeType MaximumParams = 15;

        /// <summary>构造 <c>IrcCodec</c>：按参数初始化实例。</summary>
        IrcCodec() = delete;

        /// <summary>解析一行 IRC 消息。</summary>
        /// <param name="line">输入行（可带 CRLF）。</param>
        /// <param name="message">输出；失败时保持原值。</param>
        /// <returns>结构合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& line,
                                        IrcMessage& message)
        {
            if (line.size() > MaximumSize)
            {
                return false;
            }
            std::string text = line;
            if (text.size() >= 2 && text[text.size() - 2] == '\r'
                && text.back() == '\n')
            {
                text.resize(text.size() - 2);
            }
            else if (!text.empty() && text.back() == '\n')
            {
                text.pop_back();
                if (!text.empty() && text.back() == '\r')
                {
                    text.pop_back();
                }
            }
            if (text.empty())
            {
                return false;
            }
            for (char character : text)
            {
                if (character == '\0' || character == '\r'
                    || character == '\n')
                {
                    return false;
                }
            }
            IrcMessage parsed;
            SizeType offset = 0;
            if (text[0] == ':')
            {
                const SizeType space = text.find(' ', 1);
                if (space == std::string::npos || space == 1)
                {
                    return false;
                }
                parsed.Prefix = text.substr(1, space - 1);
                offset = space + 1;
            }
            SizeType commandEnd = text.find(' ', offset);
            if (commandEnd == std::string::npos)
            {
                commandEnd = text.size();
            }
            parsed.Command = text.substr(offset, commandEnd - offset);
            if (parsed.Command.empty())
            {
                return false;
            }
            offset = commandEnd;
            while (offset < text.size())
            {
                ++offset;  // 跳过空格
                if (offset >= text.size())
                {
                    return false;
                }
                if (text[offset] == ':')
                {
                    if (parsed.Params.size() + 1 > MaximumParams)
                    {
                        return false;
                    }
                    parsed.HasTrailing = true;
                    parsed.Trailing = text.substr(offset + 1);
                    break;
                }
                SizeType end = text.find(' ', offset);
                if (end == std::string::npos)
                {
                    end = text.size();
                }
                if (end == offset || parsed.Params.size() >= MaximumParams)
                {
                    return false;
                }
                parsed.Params.push_back(text.substr(offset, end - offset));
                offset = end;
            }
            message = std::move(parsed);
            return true;
        }

        /// <summary>格式化为 CRLF 结尾的行。</summary>
        /// <param name="message">消息内容。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>字段合法且总长不超过 512 时返回 true。</returns>
        [[nodiscard]] static bool Format(const IrcMessage& message,
                                         std::string& output)
        {
            output.clear();
            if (message.Command.empty()
                || ContainsSeparator(message.Command))
            {
                return false;
            }
            if (message.Params.size()
                + (message.HasTrailing ? 1u : 0u) > MaximumParams)
            {
                return false;
            }
            std::string text;
            if (!message.Prefix.empty())
            {
                if (ContainsSeparator(message.Prefix)
                    || message.Prefix[0] == ':')
                {
                    return false;
                }
                text += ':';
                text += message.Prefix;
                text += ' ';
            }
            text += message.Command;
            for (const std::string& parameter : message.Params)
            {
                if (parameter.empty() || parameter[0] == ':'
                    || ContainsSeparator(parameter))
                {
                    return false;
                }
                text += ' ';
                text += parameter;
            }
            if (message.HasTrailing)
            {
                if (message.Trailing.find('\0') != std::string::npos
                    || message.Trailing.find('\r') != std::string::npos
                    || message.Trailing.find('\n') != std::string::npos)
                {
                    return false;
                }
                text += " :";
                text += message.Trailing;
            }
            if (text.size() + 2 > MaximumSize)
            {
                return false;
            }
            output = text;
            output += "\r\n";
            return true;
        }

    private:
        /// <summary>是否含空格、NUL、CR 或 LF。</summary>
        [[nodiscard]] static bool ContainsSeparator(const std::string& text)
        {
            return text.find(' ') != std::string::npos
                   || text.find('\0') != std::string::npos
                   || text.find('\r') != std::string::npos
                   || text.find('\n') != std::string::npos;
        }
    };
}  // namespace ASL::Net
