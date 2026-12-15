#pragma once

// ============================================================================
//  ASL/Net/SipMessage.h
//  SIP（RFC 3261）请求/响应报文解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  SIP 是文本协议：起始行（请求行或状态行）、若干头部、空行、可选正文。
//  头部允许折行（续行以空格或制表符开头），名称大小写不敏感，正文长度由
//  Content-Length 决定而不是由传输边界决定。本模块只处理单条报文，不含
//  事务状态机、对话框、认证或传输层。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 起始行版本必须为 SIP/2.0；请求方法为 token，请求 URI 不得含空白；
//    响应状态码 100..699，原因短语可空；
//  * 头部名称必须为 token，不含空白；值允许空，续行合并为单个空格；
//  * 头部最多 100 个，报文总长不超过 65535 字节；
//  * 有正文时必须给出 Content-Length 且与实际长度一致；无正文时也接受
//    Content-Length: 0；
//  * 格式化使用 CRLF，正文非空且缺少 Content-Length 时自动补上。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Net
{
    /// <summary>一个 SIP 头部字段。</summary>
    struct SipHeader final
    {
        /// <summary>字段名（保持原始大小写）。</summary>
        std::string Name;
        /// <summary>字段值（已去掉前导空白，折行已合并）。</summary>
        std::string Value;
    };

    /// <summary>一条 SIP 请求或响应。</summary>
    struct SipMessage final
    {
        /// <summary>true 表示请求，false 表示响应。</summary>
        bool IsRequest = true;
        /// <summary>请求方法（请求时有效）。</summary>
        std::string Method;
        /// <summary>请求 URI（请求时有效）。</summary>
        std::string RequestUri;
        /// <summary>状态码（响应时有效）。</summary>
        Int32 StatusCode = 0;
        /// <summary>原因短语（响应时有效，可为空）。</summary>
        std::string ReasonPhrase;
        /// <summary>协议版本，固定为 SIP/2.0。</summary>
        std::string Version = "SIP/2.0";
        /// <summary>头部字段，保持出现顺序。</summary>
        std::vector<SipHeader> Headers;
        /// <summary>正文（可为空，内容不做解释）。</summary>
        std::vector<UInt8> Body;
    };

    /// <summary>SIP 报文解析与格式化。</summary>
    class SipCodec final
    {
    public:
        /// <summary>报文最大字节数。</summary>
        static constexpr SizeType MaximumSize = 65535;
        /// <summary>头部最大数量。</summary>
        static constexpr SizeType MaximumHeaders = 100;
        /// <summary>起始行最大字节数。</summary>
        static constexpr SizeType MaximumStartLine = 4096;

        /// <summary>构造 <c>SipCodec</c>：按参数初始化实例。</summary>
        SipCodec() = delete;

        /// <summary>解析一条 SIP 报文。</summary>
        /// <param name="text">报文文本（可含 CRLF 或 LF）。</param>
        /// <param name="message">输出；失败时保持原值。</param>
        /// <returns>起始行、头部与正文长度都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        SipMessage& message)
        {
            if (text.empty() || text.size() > MaximumSize)
            {
                return false;
            }
            SipMessage parsed;
            SizeType position = 0;
            std::string line;
            if (!NextLine(text, position, line) || line.empty()
                || line.size() > MaximumStartLine)
            {
                return false;
            }
            if (line.rfind("SIP/2.0", 0) == 0)
            {
                if (!ParseStatusLine(line, parsed))
                {
                    return false;
                }
            }
            else if (!ParseRequestLine(line, parsed))
            {
                return false;
            }

            bool sawTerminator = false;
            while (NextLine(text, position, line))
            {
                if (line.empty())
                {
                    sawTerminator = true;
                    break;
                }
                if (line[0] == ' ' || line[0] == '\t')
                {
                    if (parsed.Headers.empty())
                    {
                        return false;
                    }
                    std::string continuation = TrimLeft(line);
                    if (!IsValueValid(continuation))
                    {
                        return false;
                    }
                    parsed.Headers.back().Value.push_back(' ');
                    parsed.Headers.back().Value += continuation;
                    continue;
                }
                const SizeType colon = line.find(':');
                if (colon == std::string::npos || colon == 0)
                {
                    return false;
                }
                SipHeader header;
                header.Name = line.substr(0, colon);
                if (!IsToken(header.Name))
                {
                    return false;
                }
                header.Value = TrimLeft(line.substr(colon + 1));
                if (!IsValueValid(header.Value))
                {
                    return false;
                }
                if (parsed.Headers.size() >= MaximumHeaders)
                {
                    return false;
                }
                parsed.Headers.push_back(std::move(header));
            }
            if (!sawTerminator)
            {
                return false;
            }
            parsed.Body.assign(text.begin() + static_cast<std::ptrdiff_t>(position),
                               text.end());

            const std::string* contentLength =
                FindHeader(parsed, "Content-Length");
            if (contentLength != nullptr)
            {
                SizeType declared = 0;
                if (!ParseLength(*contentLength, declared)
                    || declared != parsed.Body.size())
                {
                    return false;
                }
            }
            else if (!parsed.Body.empty())
            {
                return false;
            }
            message = std::move(parsed);
            return true;
        }

        /// <summary>格式化一条 SIP 报文。</summary>
        /// <param name="message">报文内容。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>起始行与头部字段合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const SipMessage& message,
                                         std::string& output)
        {
            output.clear();
            if (message.Version != "SIP/2.0")
            {
                return false;
            }
            std::string text;
            if (message.IsRequest)
            {
                if (!IsToken(message.Method) || message.RequestUri.empty()
                    || message.RequestUri.size() > MaximumStartLine
                    || !IsUriValid(message.RequestUri))
                {
                    return false;
                }
                text = message.Method;
                text.push_back(' ');
                text += message.RequestUri;
                text += " SIP/2.0\r\n";
            }
            else
            {
                if (message.StatusCode < 100 || message.StatusCode > 699
                    || !IsReasonValid(message.ReasonPhrase))
                {
                    return false;
                }
                text = "SIP/2.0 ";
                text += static_cast<char>('0' + message.StatusCode / 100);
                text += static_cast<char>('0' + (message.StatusCode / 10) % 10);
                text += static_cast<char>('0' + message.StatusCode % 10);
                if (!message.ReasonPhrase.empty())
                {
                    text.push_back(' ');
                    text += message.ReasonPhrase;
                }
                text += "\r\n";
            }
            bool hasContentLength = false;
            SizeType declaredLength = 0;
            for (const SipHeader& header : message.Headers)
            {
                if (!IsToken(header.Name) || !IsValueValid(header.Value))
                {
                    return false;
                }
                if (EqualsIgnoreCase(header.Name, "Content-Length"))
                {
                    hasContentLength = true;
                    if (!ParseLength(header.Value, declaredLength)
                        || declaredLength != message.Body.size())
                    {
                        return false;
                    }
                }
                text += header.Name;
                text += ": ";
                text += header.Value;
                text += "\r\n";
            }
            if (!message.Body.empty() && !hasContentLength)
            {
                text += "Content-Length: ";
                text += std::to_string(message.Body.size());
                text += "\r\n";
            }
            text += "\r\n";
            if (text.size() + message.Body.size() > MaximumSize)
            {
                return false;
            }
            text.append(reinterpret_cast<const char*>(message.Body.data()),
                        message.Body.size());
            output = std::move(text);
            return true;
        }

        /// <summary>按名称查找第一个头部（大小写不敏感）。</summary>
        /// <param name="message">报文。</param>
        /// <param name="name">字段名。</param>
        /// <returns>找到时返回指向值的指针，否则返回 nullptr。</returns>
        [[nodiscard]] static const std::string* FindHeader(
            const SipMessage& message, const std::string& name)
        {
            for (const SipHeader& header : message.Headers)
            {
                if (EqualsIgnoreCase(header.Name, name))
                {
                    return &header.Value;
                }
            }
            return nullptr;
        }

        /// <summary>收集同名头部的全部值（大小写不敏感）。</summary>
        /// <param name="message">报文。</param>
        /// <param name="name">字段名。</param>
        /// <returns>按出现顺序排列的值。</returns>
        [[nodiscard]] static std::vector<std::string> FindHeaders(
            const SipMessage& message, const std::string& name)
        {
            std::vector<std::string> values;
            for (const SipHeader& header : message.Headers)
            {
                if (EqualsIgnoreCase(header.Name, name))
                {
                    values.push_back(header.Value);
                }
            }
            return values;
        }

    private:
        /// <summary>取下一行，兼容 CRLF 与 LF。</summary>
        [[nodiscard]] static bool NextLine(const std::string& text,
                                           SizeType& position,
                                           std::string& line)
        {
            if (position >= text.size())
            {
                return false;
            }
            const SizeType start = position;
            while (position < text.size() && text[position] != '\n')
            {
                ++position;
            }
            SizeType end = position;
            if (position < text.size())
            {
                ++position;
            }
            if (end > start && text[end - 1] == '\r')
            {
                --end;
            }
            line.assign(text, start, end - start);
            return true;
        }

        /// <summary>解析请求行。</summary>
        [[nodiscard]] static bool ParseRequestLine(const std::string& line,
                                                   SipMessage& message)
        {
            const SizeType first = line.find(' ');
            if (first == std::string::npos)
            {
                return false;
            }
            const SizeType second = line.find(' ', first + 1);
            if (second == std::string::npos)
            {
                return false;
            }
            message.IsRequest = true;
            message.Method = line.substr(0, first);
            message.RequestUri = line.substr(first + 1, second - first - 1);
            message.Version = line.substr(second + 1);
            return message.Version == "SIP/2.0" && IsToken(message.Method)
                   && !message.RequestUri.empty()
                   && message.RequestUri.size() <= MaximumStartLine
                   && IsUriValid(message.RequestUri);
        }

        /// <summary>解析状态行。</summary>
        [[nodiscard]] static bool ParseStatusLine(const std::string& line,
                                                  SipMessage& message)
        {
            if (line.size() < 11 || line.compare(0, 8, "SIP/2.0 ") != 0)
            {
                return false;
            }
            const SizeType codeStart = 8;
            const SizeType codeEnd = codeStart + 3;
            if (codeEnd > line.size())
            {
                return false;
            }
            const char digit0 = line[codeStart];
            const char digit1 = line[codeStart + 1];
            const char digit2 = line[codeStart + 2];
            if (digit0 < '1' || digit0 > '6' || digit1 < '0' || digit1 > '9'
                || digit2 < '0' || digit2 > '9')
            {
                return false;
            }
            if (line.size() > codeEnd && line[codeEnd] != ' ')
            {
                return false;
            }
            message.IsRequest = false;
            message.Version = "SIP/2.0";
            message.StatusCode = (digit0 - '0') * 100 + (digit1 - '0') * 10
                                 + (digit2 - '0');
            if (line.size() > codeEnd + 1)
            {
                message.ReasonPhrase = line.substr(codeEnd + 1);
                if (!IsReasonValid(message.ReasonPhrase))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>是否为合法 token（RFC 3261 的 token 子集）。</summary>
        [[nodiscard]] static bool IsToken(const std::string& text) noexcept
        {
            if (text.empty() || text.size() > 256)
            {
                return false;
            }
            for (char character : text)
            {
                if (!IsTokenChar(character))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>单个 token 字符。</summary>
        [[nodiscard]] static bool IsTokenChar(char character) noexcept
        {
            if ((character >= 'a' && character <= 'z')
                || (character >= 'A' && character <= 'Z')
                || (character >= '0' && character <= '9'))
            {
                return true;
            }
            switch (character)
            {
                case '-':
                case '.':
                case '!':
                case '%':
                case '*':
                case '_':
                case '+':
                case '`':
                case '\'':
                case '~':
                    return true;
                default:
                    return false;
            }
        }

        /// <summary>URI 是否不含空白与控制字符。</summary>
        [[nodiscard]] static bool IsUriValid(const std::string& uri) noexcept
        {
            for (char character : uri)
            {
                const unsigned char code =
                    static_cast<unsigned char>(character);
                if (code <= 0x20 || code == 0x7F)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>头部值是否不含换行与控制字符（制表符除外）。</summary>
        [[nodiscard]] static bool IsValueValid(const std::string& value) noexcept
        {
            for (char character : value)
            {
                const unsigned char code =
                    static_cast<unsigned char>(character);
                if ((code < 0x20 && code != '\t') || code == 0x7F)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>原因短语是否合法。</summary>
        [[nodiscard]] static bool IsReasonValid(
            const std::string& reason) noexcept
        {
            return reason.size() <= 256 && IsValueValid(reason);
        }

        /// <summary>去掉前导空格与制表符。</summary>
        [[nodiscard]] static std::string TrimLeft(const std::string& text)
        {
            SizeType start = 0;
            while (start < text.size()
                   && (text[start] == ' ' || text[start] == '\t'))
            {
                ++start;
            }
            return text.substr(start);
        }

        /// <summary>解析 Content-Length（纯十进制，最多 5 位）。</summary>
        [[nodiscard]] static bool ParseLength(const std::string& text,
                                              SizeType& value) noexcept
        {
            if (text.empty() || text.size() > 5)
            {
                return false;
            }
            SizeType parsed = 0;
            for (char character : text)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                parsed = parsed * 10 + static_cast<SizeType>(character - '0');
            }
            if (parsed > MaximumSize)
            {
                return false;
            }
            value = parsed;
            return true;
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        [[nodiscard]] static bool EqualsIgnoreCase(const std::string& left,
                                                   const std::string& right) noexcept
        {
            if (left.size() != right.size())
            {
                return false;
            }
            for (SizeType index = 0; index < left.size(); ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z')
                {
                    a = static_cast<char>(a - 'A' + 'a');
                }
                if (b >= 'A' && b <= 'Z')
                {
                    b = static_cast<char>(b - 'A' + 'a');
                }
                if (a != b)
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Net
