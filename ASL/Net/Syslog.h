#pragma once

// ============================================================================
//  ASL/Net/Syslog.h
//  Syslog（RFC 5424）报文解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  RFC 5424 把系统日志统一为
//    <PRI>VERSION SP TIMESTAMP SP HOSTNAME SP APP-NAME SP PROCID SP MSGID
//    SP STRUCTURED-DATA [SP MSG]
//  其中 PRI = facility × 8 + severity，STRUCTURED-DATA 是若干
//  `[SD-ID 参数="值"]` 元素，值内必须转义 `"`、`\` 与 `]`。本模块只处理
//  单个报文，不含 UDP/TLS 传输、设施策略与磁盘落盘。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * PRI 取 0..191（最多 3 位），VERSION 取 1..999；
//  * 五个头部字段允许 NILVALUE `-`，长度上限依次为 255/48/128/32，
//    时间戳最长 32 字节；
//  * 时间戳必须是 `-` 或 RFC 3339 形式的 UTC/偏移时间；
//  * SD-ID 与参数名长度 1..32，禁止 `=`、空格、`]`、`"`；
//  * 消息可带 UTF-8 BOM，解析时剥离并置 Utf8，格式化时补回；
//  * 单报文上限 1 MiB，超长或结构不完整返回 false。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>结构化数据参数。</summary>
    struct SyslogParameter final
    {
        /// <summary>参数名（PARAM-NAME）。</summary>
        std::string Name;
        /// <summary>参数值（已反转义）。</summary>
        std::string Value;
    };

    /// <summary>结构化数据元素。</summary>
    struct SyslogElement final
    {
        /// <summary>元素标识（SD-ID）。</summary>
        std::string Id;
        /// <summary>元素内的参数。</summary>
        std::vector<SyslogParameter> Parameters;
    };

    /// <summary>一个 Syslog 报文。</summary>
    struct SyslogMessage final
    {
        /// <summary>原始 PRI（0..191）。</summary>
        UInt8 Priority = 13;
        /// <summary>协议版本（1..999）。</summary>
        UInt16 Version = 1;
        /// <summary>时间戳文本，`-` 表示未提供。</summary>
        std::string Timestamp = "-";
        /// <summary>主机名，`-` 表示未提供。</summary>
        std::string HostName = "-";
        /// <summary>应用名，`-` 表示未提供。</summary>
        std::string AppName = "-";
        /// <summary>进程标识，`-` 表示未提供。</summary>
        std::string ProcId = "-";
        /// <summary>消息标识，`-` 表示未提供。</summary>
        std::string MsgId = "-";
        /// <summary>结构化数据元素。</summary>
        std::vector<SyslogElement> Elements;
        /// <summary>消息正文（BOM 已剥离）。</summary>
        std::string Message;
        /// <summary>消息正文是否为带 BOM 的 UTF-8。</summary>
        bool Utf8 = false;

        /// <summary>设施号（PRI / 8）。</summary>
        /// <returns>0..23。</returns>
        [[nodiscard]] UInt8 Facility() const noexcept
        {
            return static_cast<UInt8>(Priority / 8);
        }

        /// <summary>严重度（PRI % 8）。</summary>
        /// <returns>0..7。</returns>
        [[nodiscard]] UInt8 Severity() const noexcept
        {
            return static_cast<UInt8>(Priority % 8);
        }
    };

    /// <summary>Syslog 报文解析与格式化。</summary>
    class SyslogCodec final
    {
    public:
        /// <summary>单报文最大字节数。</summary>
        static constexpr SizeType MaximumSize = 1u << 20;

        /// <summary>构造 <c>SyslogCodec</c>：按参数初始化实例。</summary>
        SyslogCodec() = delete;

        /// <summary>解析一个 RFC 5424 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="message">输出；失败时保持原值。</param>
        /// <returns>符合 RFC 5424 时返回 true。</returns>
        [[nodiscard]] static bool Parse(const char* data, SizeType size,
                                        SyslogMessage& message)
        {
            if (data == nullptr || size == 0 || size > MaximumSize)
            {
                return false;
            }
            SyslogMessage parsed;
            SizeType offset = 0;
            if (data[offset] != '<')
            {
                return false;
            }
            ++offset;
            UInt32 priority = 0;
            SizeType digits = 0;
            while (offset < size && IsDigit(data[offset]))
            {
                priority = priority * 10 + static_cast<UInt32>(data[offset] - '0');
                ++offset;
                ++digits;
                if (digits > 3)
                {
                    return false;
                }
            }
            if (digits == 0 || priority > 191)
            {
                return false;
            }
            if (offset >= size || data[offset] != '>')
            {
                return false;
            }
            ++offset;
            UInt32 version = 0;
            digits = 0;
            while (offset < size && IsDigit(data[offset]))
            {
                version = version * 10 + static_cast<UInt32>(data[offset] - '0');
                ++offset;
                ++digits;
                if (digits > 3)
                {
                    return false;
                }
            }
            if (digits == 0 || version == 0)
            {
                return false;
            }
            if (offset >= size || data[offset] != ' ')
            {
                return false;
            }
            ++offset;
            parsed.Priority = static_cast<UInt8>(priority);
            parsed.Version = static_cast<UInt16>(version);

            std::string* fields[5] = {&parsed.Timestamp, &parsed.HostName,
                                       &parsed.AppName, &parsed.ProcId,
                                       &parsed.MsgId};
            const SizeType limits[5] = {32, 255, 48, 128, 32};
            for (SizeType index = 0; index < 5; ++index)
            {
                std::string token;
                if (!ReadField(data, size, offset, token))
                {
                    return false;
                }
                if (token != "-")
                {
                    if (token.size() > limits[index])
                    {
                        return false;
                    }
                    for (char character : token)
                    {
                        if (character < 33 || character > 126)
                        {
                            return false;
                        }
                    }
                }
                *fields[index] = std::move(token);
            }
            if (!ValidateTimestamp(parsed.Timestamp))
            {
                return false;
            }
            if (offset >= size)
            {
                return false;
            }
            if (data[offset] == '-')
            {
                ++offset;
                if (offset < size && data[offset] != ' ')
                {
                    return false;
                }
            }
            else if (data[offset] == '[')
            {
                while (offset < size && data[offset] == '[')
                {
                    if (!ParseElement(data, size, offset, parsed))
                    {
                        return false;
                    }
                }
            }
            else
            {
                return false;
            }
            if (offset < size)
            {
                if (data[offset] != ' ')
                {
                    return false;
                }
                ++offset;
                parsed.Message.assign(data + offset, size - offset);
                if (parsed.Message.size() >= 3
                    && static_cast<UInt8>(parsed.Message[0]) == 0xEF
                    && static_cast<UInt8>(parsed.Message[1]) == 0xBB
                    && static_cast<UInt8>(parsed.Message[2]) == 0xBF)
                {
                    parsed.Message.erase(0, 3);
                    parsed.Utf8 = true;
                }
            }
            message = std::move(parsed);
            return true;
        }

        /// <summary>解析字符串形式的报文。</summary>
        /// <param name="text">报文文本。</param>
        /// <param name="message">输出。</param>
        /// <returns>符合 RFC 5424 时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        SyslogMessage& message)
        {
            return Parse(text.data(), text.size(), message);
        }

        /// <summary>格式化为 RFC 5424 报文。</summary>
        /// <param name="message">报文结构。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const SyslogMessage& message,
                                         std::string& output)
        {
            output.clear();
            if (message.Priority > 191 || message.Version == 0
                || message.Version > 999)
            {
                return false;
            }
            output += '<';
            AppendUnsigned(output, message.Priority);
            output += '>';
            AppendUnsigned(output, message.Version);
            output += ' ';

            const std::string* fields[4] = {&message.HostName, &message.AppName,
                                             &message.ProcId, &message.MsgId};
            const SizeType limits[4] = {255, 48, 128, 32};
            if (!ValidateTimestamp(message.Timestamp))
            {
                return false;
            }
            output += message.Timestamp.empty() ? "-" : message.Timestamp;
            for (SizeType index = 0; index < 4; ++index)
            {
                output += ' ';
                const std::string& field = *fields[index];
                if (field.empty() || field == "-")
                {
                    output += '-';
                    continue;
                }
                if (field.size() > limits[index])
                {
                    output.clear();
                    return false;
                }
                for (char character : field)
                {
                    if (character < 33 || character > 126)
                    {
                        output.clear();
                        return false;
                    }
                }
                output += field;
            }
            output += ' ';
            if (message.Elements.empty())
            {
                output += '-';
            }
            else
            {
                for (const SyslogElement& element : message.Elements)
                {
                    if (!ValidateName(element.Id))
                    {
                        output.clear();
                        return false;
                    }
                    output += '[';
                    output += element.Id;
                    for (const SyslogParameter& parameter : element.Parameters)
                    {
                        if (!ValidateName(parameter.Name))
                        {
                            output.clear();
                            return false;
                        }
                        output += ' ';
                        output += parameter.Name;
                        output += "=\"";
                        for (char character : parameter.Value)
                        {
                            if (character == '"' || character == '\\'
                                || character == ']')
                            {
                                output += '\\';
                            }
                            output += character;
                        }
                        output += '"';
                    }
                    output += ']';
                }
            }
            if (!message.Message.empty())
            {
                output += ' ';
                if (message.Utf8)
                {
                    output += '\xEF';
                    output += '\xBB';
                    output += '\xBF';
                }
                output += message.Message;
            }
            return true;
        }

    private:
        /// <summary>是否为 ASCII 数字。</summary>
        [[nodiscard]] static bool IsDigit(char character) noexcept
        {
            return character >= '0' && character <= '9';
        }

        /// <summary>追加无符号十进制。</summary>
        static void AppendUnsigned(std::string& output, UInt32 value)
        {
            char buffer[11] = {};
            SizeType length = 0;
            do
            {
                buffer[length] = static_cast<char>('0' + value % 10);
                value /= 10;
                ++length;
            } while (value != 0);
            while (length > 0)
            {
                --length;
                output += buffer[length];
            }
        }

        /// <summary>读取到下一个空格为止的头部字段。</summary>
        [[nodiscard]] static bool ReadField(const char* data, SizeType size,
                                            SizeType& offset,
                                            std::string& token)
        {
            if (offset >= size)
            {
                return false;
            }
            const SizeType start = offset;
            while (offset < size && data[offset] != ' ')
            {
                ++offset;
            }
            if (offset == start || offset >= size)
            {
                return false;
            }
            token.assign(data + start, offset - start);
            ++offset;
            return true;
        }

        /// <summary>校验 RFC 3339 时间戳或 NILVALUE。</summary>
        [[nodiscard]] static bool ValidateTimestamp(const std::string& text)
        {
            if (text == "-")
            {
                return true;
            }
            if (text.size() < 20 || text.size() > 32)
            {
                return false;
            }
            const char* value = text.data();
            for (SizeType index = 0; index < 19; ++index)
            {
                if (index == 4 || index == 7)
                {
                    if (value[index] != '-')
                    {
                        return false;
                    }
                }
                else if (index == 10)
                {
                    if (value[index] != 'T')
                    {
                        return false;
                    }
                }
                else if (index == 13 || index == 16)
                {
                    if (value[index] != ':')
                    {
                        return false;
                    }
                }
                else if (!IsDigit(value[index]))
                {
                    return false;
                }
            }
            const UInt32 month = static_cast<UInt32>(value[5] - '0') * 10
                                 + static_cast<UInt32>(value[6] - '0');
            const UInt32 day = static_cast<UInt32>(value[8] - '0') * 10
                               + static_cast<UInt32>(value[9] - '0');
            const UInt32 hour = static_cast<UInt32>(value[11] - '0') * 10
                                + static_cast<UInt32>(value[12] - '0');
            const UInt32 minute = static_cast<UInt32>(value[14] - '0') * 10
                                  + static_cast<UInt32>(value[15] - '0');
            const UInt32 second = static_cast<UInt32>(value[17] - '0') * 10
                                  + static_cast<UInt32>(value[18] - '0');
            if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23
                || minute > 59 || second > 59)
            {
                return false;
            }
            SizeType offset = 19;
            if (offset < text.size() && value[offset] == '.')
            {
                ++offset;
                const SizeType start = offset;
                while (offset < text.size() && IsDigit(value[offset]))
                {
                    ++offset;
                }
                if (offset == start)
                {
                    return false;
                }
            }
            if (offset >= text.size())
            {
                return false;
            }
            if (value[offset] == 'Z')
            {
                ++offset;
            }
            else if (value[offset] == '+' || value[offset] == '-')
            {
                if (text.size() - offset != 6)
                {
                    return false;
                }
                for (SizeType index = 1; index < 6; ++index)
                {
                    if (index == 3)
                    {
                        if (value[offset + index] != ':')
                        {
                            return false;
                        }
                    }
                    else if (!IsDigit(value[offset + index]))
                    {
                        return false;
                    }
                }
                const UInt32 zoneHour =
                    static_cast<UInt32>(value[offset + 1] - '0') * 10
                    + static_cast<UInt32>(value[offset + 2] - '0');
                const UInt32 zoneMinute =
                    static_cast<UInt32>(value[offset + 4] - '0') * 10
                    + static_cast<UInt32>(value[offset + 5] - '0');
                if (zoneHour > 23 || zoneMinute > 59)
                {
                    return false;
                }
                offset += 6;
            }
            else
            {
                return false;
            }
            return offset == text.size();
        }

        /// <summary>校验 SD-ID / PARAM-NAME。</summary>
        [[nodiscard]] static bool ValidateName(const std::string& name)
        {
            if (name.empty() || name.size() > 32)
            {
                return false;
            }
            for (char character : name)
            {
                if (character < 33 || character > 126 || character == '='
                    || character == ']' || character == '"')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>解析一个 SD 元素。</summary>
        [[nodiscard]] static bool ParseElement(const char* data, SizeType size,
                                               SizeType& offset,
                                               SyslogMessage& message)
        {
            ++offset;
            SyslogElement element;
            const SizeType idStart = offset;
            while (offset < size && data[offset] != ']' && data[offset] != ' ')
            {
                if (data[offset] == '"' || data[offset] == '=')
                {
                    return false;
                }
                ++offset;
            }
            if (offset == idStart || offset - idStart > 32)
            {
                return false;
            }
            element.Id.assign(data + idStart, offset - idStart);
            while (offset < size && data[offset] == ' ')
            {
                ++offset;
                const SizeType nameStart = offset;
                while (offset < size && data[offset] != '='
                       && data[offset] != ']' && data[offset] != ' ')
                {
                    if (data[offset] == '"')
                    {
                        return false;
                    }
                    ++offset;
                }
                if (offset == nameStart || offset - nameStart > 32)
                {
                    return false;
                }
                if (offset >= size || data[offset] != '=')
                {
                    return false;
                }
                SyslogParameter parameter;
                parameter.Name.assign(data + nameStart, offset - nameStart);
                ++offset;
                if (offset >= size || data[offset] != '"')
                {
                    return false;
                }
                ++offset;
                bool closed = false;
                while (offset < size)
                {
                    const char character = data[offset];
                    ++offset;
                    if (character == '\\')
                    {
                        if (offset >= size)
                        {
                            return false;
                        }
                        const char escaped = data[offset];
                        ++offset;
                        if (escaped != '"' && escaped != '\\' && escaped != ']')
                        {
                            return false;
                        }
                        parameter.Value += escaped;
                        continue;
                    }
                    if (character == '"')
                    {
                        closed = true;
                        break;
                    }
                    if (character == ']')
                    {
                        return false;
                    }
                    parameter.Value += character;
                }
                if (!closed)
                {
                    return false;
                }
                element.Parameters.push_back(std::move(parameter));
            }
            if (offset >= size || data[offset] != ']')
            {
                return false;
            }
            ++offset;
            message.Elements.push_back(std::move(element));
            return true;
        }
    };
}  // namespace ASL::Net
