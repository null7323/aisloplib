#pragma once

// ============================================================================
//  ASL/Net/RedisResp.h
//  Redis RESP2 / RESP3 值编解码（客户端/服务端通用）
//
//  背景
//  --------------------------------------------------------------------------
//  Redis 协议以 CRLF 分隔、首字节标识类型：+ 简单字符串、- 错误、: 整数、
//  $ 批量字符串、* 数组；RESP3 增加 _ null、, double、# boolean、( big number、
//  ! blob error、= verbatim、% map、~ set、> push、| attribute。
//  本模块只做「值」的解析与序列化，不实现命令语义或连接管理。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 解析要求输入以完整值开头；返回 consumed，可处理流水线（多次调用）；
//  * 批量字符串/数组长度 -1 解析为 Null；其他负数或超长视为错误；
//  * 嵌套深度上限 64，超过返回 false（防止恶意深嵌套爆栈）；
//  * map/attribute 的键值对按扁平顺序存放在 Elements（0/1、2/3…）；
//  * Null 序列化为 RESP3 的 `_\r\n`；RESP2 的 `$-1`/`*-1` 解析仍为 Null；
//  * double 用 std::strtod 解析，必须消耗完整文本且结果有限。
// ============================================================================

#include "../Core/Types.h"

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>RESP 值类型。</summary>
    enum class RespType : UInt8
    {
        /// <summary>枚举值 <c>SimpleString</c>。</summary>
        SimpleString = 0,
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = 1,
        /// <summary>枚举值 <c>Integer</c>。</summary>
        Integer = 2,
        /// <summary>枚举值 <c>BulkString</c>。</summary>
        BulkString = 3,
        /// <summary>枚举值 <c>Array</c>。</summary>
        Array = 4,
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 5,
        /// <summary>枚举值 <c>Double</c>。</summary>
        Double = 6,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 7,
        /// <summary>枚举值 <c>BigNumber</c>。</summary>
        BigNumber = 8,
        /// <summary>枚举值 <c>BlobError</c>。</summary>
        BlobError = 9,
        /// <summary>枚举值 <c>VerbatimString</c>。</summary>
        VerbatimString = 10,
        /// <summary>枚举值 <c>Map</c>。</summary>
        Map = 11,
        /// <summary>枚举值 <c>Set</c>。</summary>
        Set = 12,
        /// <summary>枚举值 <c>Push</c>。</summary>
        Push = 13,
        /// <summary>枚举值 <c>Attribute</c>。</summary>
        Attribute = 14
    };

    /// <summary>RESP 值。</summary>
    struct RespValue final
    {
        /// <summary>类型。</summary>
        RespType Type = RespType::Null;
        /// <summary>文本（简单字符串/错误/批量字符串/大数/verbatim）。</summary>
        std::string Text;
        /// <summary>整数。</summary>
        Int64 Integer = 0;
        /// <summary>浮点。</summary>
        Float64 Double = 0.0;
        /// <summary>布尔。</summary>
        bool Boolean = false;
        /// <summary>子元素（数组/集合/push/map 扁平键值/attribute）。</summary>
        std::vector<RespValue> Elements;

        /// <summary>便捷构造：简单字符串。</summary>
        [[nodiscard]] static RespValue Simple(std::string text)
        {
            RespValue value;
            value.Type = RespType::SimpleString;
            value.Text = std::move(text);
            return value;
        }

        /// <summary>便捷构造：批量字符串。</summary>
        [[nodiscard]] static RespValue Bulk(std::string text)
        {
            RespValue value;
            value.Type = RespType::BulkString;
            value.Text = std::move(text);
            return value;
        }

        /// <summary>便捷构造：整数。</summary>
        [[nodiscard]] static RespValue IntegerValue(Int64 number)
        {
            RespValue value;
            value.Type = RespType::Integer;
            value.Integer = number;
            return value;
        }

        /// <summary>便捷构造：Null。</summary>
        [[nodiscard]] static RespValue NullValue()
        {
            return RespValue{};
        }
    };

    /// <summary>RESP 编解码器。</summary>
    class RespCodec final
    {
    public:
        /// <summary>嵌套深度上限。</summary>
        static constexpr SizeType MaximumDepth = 64;

        /// <summary>构造 <c>RespCodec</c>：按参数初始化实例。</summary>
        RespCodec() = delete;

        /// <summary>解析一个值。</summary>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        RespValue& value, SizeType& consumed)
        {
            consumed = 0;
            return ParseAt(data, size, value, consumed, 0);
        }

        /// <summary>序列化一个值。</summary>
        [[nodiscard]] static bool Serialize(const RespValue& value,
                                            std::vector<UInt8>& output)
        {
            output.clear();
            return Write(value, output);
        }

        /// <summary>vector 版本解析。</summary>
        [[nodiscard]] static bool Parse(const std::vector<UInt8>& bytes,
                                        RespValue& value, SizeType& consumed)
        {
            return Parse(bytes.data(), bytes.size(), value, consumed);
        }

    private:
        /// <summary>读取一行（到 CRLF），返回内容与下一位置。</summary>
        [[nodiscard]] static bool ReadLine(const UInt8* data, SizeType size,
                                           SizeType offset, std::string& line,
                                           SizeType& next) noexcept
        {
            SizeType end = offset;
            while (end + 1 < size)
            {
                if (data[end] == '\r' && data[end + 1] == '\n')
                {
                    line.assign(reinterpret_cast<const char*>(data + offset),
                                end - offset);
                    next = end + 2;
                    return true;
                }
                ++end;
            }
            return false;
        }

        /// <summary>解析十进制长度；-1 表示 Null。</summary>
        [[nodiscard]] static bool ParseLength(const std::string& text,
                                              Int64& length) noexcept
        {
            if (text.empty())
            {
                return false;
            }
            const SizeType start = (text[0] == '-') ? 1 : 0;
            if (start == text.size())
            {
                return false;
            }
            for (SizeType index = start; index < text.size(); ++index)
            {
                if (text[index] < '0' || text[index] > '9')
                {
                    return false;
                }
            }
            errno = 0;
            char* end = nullptr;
            const long long value = std::strtoll(text.c_str(), &end, 10);
            if (errno != 0 || end == text.c_str()
                || static_cast<SizeType>(end - text.c_str()) != text.size())
            {
                return false;
            }
            length = static_cast<Int64>(value);
            return true;
        }

        /// <summary>递归解析。</summary>
        [[nodiscard]] static bool ParseAt(const UInt8* data, SizeType size,
                                          RespValue& value, SizeType& consumed,
                                          SizeType depth)
        {
            value = RespValue{};
            consumed = 0;
            if (data == nullptr || size == 0 || depth > MaximumDepth)
            {
                return false;
            }
            const UInt8 marker = data[0];
            SizeType offset = 1;
            std::string line;
            SizeType next = 0;
            auto readLine = [&](std::string& text)
            {
                if (!ReadLine(data, size, offset, text, next))
                {
                    return false;
                }
                offset = next;
                return true;
            };
            switch (marker)
            {
            case '+':
                if (!readLine(line))
                {
                    return false;
                }
                value.Type = RespType::SimpleString;
                value.Text = std::move(line);
                consumed = offset;
                return true;
            case '-':
                if (!readLine(line))
                {
                    return false;
                }
                value.Type = RespType::Error;
                value.Text = std::move(line);
                consumed = offset;
                return true;
            case ':':
            {
                if (!readLine(line))
                {
                    return false;
                }
                Int64 number = 0;
                if (!ParseLength(line, number))
                {
                    return false;
                }
                value.Type = RespType::Integer;
                value.Integer = number;
                consumed = offset;
                return true;
            }
            case '$':
            {
                if (!readLine(line))
                {
                    return false;
                }
                Int64 length = 0;
                if (!ParseLength(line, length))
                {
                    return false;
                }
                if (length == -1)
                {
                    value = RespValue{};
                    consumed = offset;
                    return true;
                }
                if (length < 0 || static_cast<UInt64>(length) > size - offset)
                {
                    return false;
                }
                const SizeType bytes = static_cast<SizeType>(length);
                if (size - offset < bytes + 2
                    || data[offset + bytes] != '\r'
                    || data[offset + bytes + 1] != '\n')
                {
                    return false;
                }
                value.Type = RespType::BulkString;
                value.Text.assign(
                    reinterpret_cast<const char*>(data + offset), bytes);
                consumed = offset + bytes + 2;
                return true;
            }
            case '*':
            {
                if (!readLine(line))
                {
                    return false;
                }
                Int64 count = 0;
                if (!ParseLength(line, count))
                {
                    return false;
                }
                if (count == -1)
                {
                    value = RespValue{};
                    consumed = offset;
                    return true;
                }
                if (count < 0 || static_cast<UInt64>(count) > size)
                {
                    return false;
                }
                value.Type = RespType::Array;
                value.Elements.reserve(static_cast<SizeType>(count));
                for (Int64 index = 0; index < count; ++index)
                {
                    RespValue element;
                    SizeType part = 0;
                    if (!ParseAt(data + offset, size - offset, element, part,
                                 depth + 1))
                    {
                        return false;
                    }
                    offset += part;
                    value.Elements.push_back(std::move(element));
                }
                consumed = offset;
                return true;
            }
            case '_':
                if (!readLine(line) || !line.empty())
                {
                    return false;
                }
                value = RespValue{};
                consumed = offset;
                return true;
            case ',':
            {
                if (!readLine(line) || line.empty())
                {
                    return false;
                }
                errno = 0;
                char* end = nullptr;
                const double number = std::strtod(line.c_str(), &end);
                if (errno != 0 || end == line.c_str()
                    || static_cast<SizeType>(end - line.c_str()) != line.size()
                    || !std::isfinite(number))
                {
                    return false;
                }
                value.Type = RespType::Double;
                value.Double = number;
                consumed = offset;
                return true;
            }
            case '#':
                if (!readLine(line) || line.size() != 1
                    || (line[0] != 't' && line[0] != 'f'))
                {
                    return false;
                }
                value.Type = RespType::Boolean;
                value.Boolean = line[0] == 't';
                consumed = offset;
                return true;
            case '(':
                if (!readLine(line) || line.empty())
                {
                    return false;
                }
                value.Type = RespType::BigNumber;
                value.Text = std::move(line);
                consumed = offset;
                return true;
            case '!':
            {
                if (!readLine(line))
                {
                    return false;
                }
                Int64 length = 0;
                if (!ParseLength(line, length) || length < 0
                    || static_cast<UInt64>(length) > size - offset)
                {
                    return false;
                }
                const SizeType bytes = static_cast<SizeType>(length);
                if (size - offset < bytes + 2
                    || data[offset + bytes] != '\r'
                    || data[offset + bytes + 1] != '\n')
                {
                    return false;
                }
                value.Type = RespType::BlobError;
                value.Text.assign(
                    reinterpret_cast<const char*>(data + offset), bytes);
                consumed = offset + bytes + 2;
                return true;
            }
            case '=':
            {
                if (!readLine(line))
                {
                    return false;
                }
                Int64 length = 0;
                if (!ParseLength(line, length) || length < 4
                    || static_cast<UInt64>(length) > size - offset)
                {
                    return false;
                }
                const SizeType bytes = static_cast<SizeType>(length);
                if (size - offset < bytes + 2
                    || data[offset + bytes] != '\r'
                    || data[offset + bytes + 1] != '\n')
                {
                    return false;
                }
                value.Type = RespType::VerbatimString;
                value.Text.assign(
                    reinterpret_cast<const char*>(data + offset), bytes);
                consumed = offset + bytes + 2;
                return true;
            }
            case '%':
            case '~':
            case '>':
            case '|':
            {
                if (!readLine(line))
                {
                    return false;
                }
                Int64 count = 0;
                if (!ParseLength(line, count) || count < 0
                    || static_cast<UInt64>(count) > size)
                {
                    return false;
                }
                SizeType pairs = static_cast<SizeType>(count);
                if (marker == '%' || marker == '|')
                {
                    if (pairs > size / 2 + 1)
                    {
                        return false;
                    }
                    pairs *= 2;
                }
                value.Type = (marker == '%') ? RespType::Map
                             : (marker == '~') ? RespType::Set
                             : (marker == '>') ? RespType::Push
                                               : RespType::Attribute;
                value.Elements.reserve(pairs);
                for (SizeType index = 0; index < pairs; ++index)
                {
                    RespValue element;
                    SizeType part = 0;
                    if (!ParseAt(data + offset, size - offset, element, part,
                                 depth + 1))
                    {
                        return false;
                    }
                    offset += part;
                    value.Elements.push_back(std::move(element));
                }
                consumed = offset;
                return true;
            }
            default:
                return false;
            }
        }

        /// <summary>序列化 CRLF 文本。</summary>
        static void WriteLine(std::vector<UInt8>& output, const std::string& text)
        {
            output.insert(output.end(), text.begin(), text.end());
            output.push_back('\r');
            output.push_back('\n');
        }

        /// <summary>整数转文本。</summary>
        [[nodiscard]] static std::string ToText(Int64 value)
        {
            return std::to_string(value);
        }

        /// <summary>递归序列化。</summary>
        [[nodiscard]] static bool Write(const RespValue& value,
                                        std::vector<UInt8>& output)
        {
            switch (value.Type)
            {
            case RespType::SimpleString:
                output.push_back('+');
                WriteLine(output, value.Text);
                return true;
            case RespType::Error:
                output.push_back('-');
                WriteLine(output, value.Text);
                return true;
            case RespType::Integer:
                output.push_back(':');
                WriteLine(output, ToText(value.Integer));
                return true;
            case RespType::BulkString:
                output.push_back('$');
                WriteLine(output, ToText(static_cast<Int64>(value.Text.size())));
                output.insert(output.end(), value.Text.begin(), value.Text.end());
                output.push_back('\r');
                output.push_back('\n');
                return true;
            case RespType::Null:
                output.push_back('_');
                output.push_back('\r');
                output.push_back('\n');
                return true;
            case RespType::Double:
            {
                output.push_back(',');
                char buffer[64];
                std::snprintf(buffer, sizeof(buffer), "%.17g", value.Double);
                WriteLine(output, buffer);
                return true;
            }
            case RespType::Boolean:
                output.push_back('#');
                output.push_back(value.Boolean ? 't' : 'f');
                output.push_back('\r');
                output.push_back('\n');
                return true;
            case RespType::BigNumber:
                output.push_back('(');
                WriteLine(output, value.Text);
                return true;
            case RespType::BlobError:
                output.push_back('!');
                WriteLine(output, ToText(static_cast<Int64>(value.Text.size())));
                output.insert(output.end(), value.Text.begin(), value.Text.end());
                output.push_back('\r');
                output.push_back('\n');
                return true;
            case RespType::VerbatimString:
                output.push_back('=');
                WriteLine(output, ToText(static_cast<Int64>(value.Text.size())));
                output.insert(output.end(), value.Text.begin(), value.Text.end());
                output.push_back('\r');
                output.push_back('\n');
                return true;
            case RespType::Array:
            case RespType::Set:
            case RespType::Push:
            case RespType::Map:
            case RespType::Attribute:
            {
                output.push_back(value.Type == RespType::Array ? '*'
                                   : value.Type == RespType::Set ? '~'
                                   : value.Type == RespType::Push ? '>'
                                   : value.Type == RespType::Map ? '%' : '|');
                SizeType count = value.Elements.size();
                if (value.Type == RespType::Map || value.Type == RespType::Attribute)
                {
                    if (count % 2 != 0)
                    {
                        return false;
                    }
                    count /= 2;
                }
                WriteLine(output, ToText(static_cast<Int64>(count)));
                for (const RespValue& element : value.Elements)
                {
                    if (!Write(element, output))
                    {
                        return false;
                    }
                }
                return true;
            }
            default:
                return false;
            }
        }
    };
}  // namespace ASL::Net
