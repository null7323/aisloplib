#pragma once

// ============================================================================
//  ASL/Net/MemcachedText.h
//  Memcached 文本协议响应解析
//
//  背景
//  --------------------------------------------------------------------------
//  Memcached 的文本协议以 CRLF 分行：存储类命令返回 STORED / NOT_STORED /
//  EXISTS / NOT_FOUND，取值命令返回若干 `VALUE key flags bytes [cas]` 块，
//  每块后跟定长数据与 CRLF，最后以 END 结束；统计命令返回多行 STAT 对。
//  本模块只解析服务端响应，不含命令拼装、连接池与二进制协议。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 所有行必须以 CRLF 结束，缺少终结符或数据字节不足返回 false；
//  * VALUE 的 bytes 上限 1 MiB，key 非空；cas 可选，必须为无符号整数；
//  * 多 VALUE 响应以 END 结束，END 之前必须有至少一个 VALUE；
//  * STAT 响应以 END 结束，每行是 `STAT 名称 值`；
//  * CLIENT_ERROR / SERVER_ERROR 必须带非空消息；ERROR 为精确单行；
//  * 数值响应（incr/decr）解析为无符号 64 位。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>Memcached 响应种类。</summary>
    enum class MemcachedStatus : UInt8
    {
        /// <summary>STORED。</summary>
        Stored = 0,
        /// <summary>NOT_STORED。</summary>
        NotStored = 1,
        /// <summary>EXISTS。</summary>
        Exists = 2,
        /// <summary>NOT_FOUND。</summary>
        NotFound = 3,
        /// <summary>DELETED。</summary>
        Deleted = 4,
        /// <summary>TOUCHED。</summary>
        Touched = 5,
        /// <summary>OK。</summary>
        Ok = 6,
        /// <summary>END。</summary>
        End = 7,
        /// <summary>ERROR。</summary>
        Error = 8,
        /// <summary>CLIENT_ERROR。</summary>
        ClientError = 9,
        /// <summary>SERVER_ERROR。</summary>
        ServerError = 10,
        /// <summary>VERSION。</summary>
        Version = 11,
        /// <summary>单个或多个 VALUE 块。</summary>
        Value = 12,
        /// <summary>incr/decr 数值。</summary>
        Number = 13,
        /// <summary>STAT 多行。</summary>
        Stat = 14
    };

    /// <summary>一个 VALUE 块。</summary>
    struct MemcachedValue final
    {
        /// <summary>键。</summary>
        std::string Key;
        /// <summary>客户端标志。</summary>
        UInt32 Flags = 0;
        /// <summary>是否带 CAS 令牌。</summary>
        bool HasCas = false;
        /// <summary>CAS 令牌。</summary>
        UInt64 Cas = 0;
        /// <summary>数据字节。</summary>
        std::string Data;
    };

    /// <summary>解析后的响应。</summary>
    struct MemcachedResponse final
    {
        /// <summary>响应种类。</summary>
        MemcachedStatus Status = MemcachedStatus::Error;
        /// <summary>错误消息（CLIENT_ERROR / SERVER_ERROR）。</summary>
        std::string Error;
        /// <summary>版本号（VERSION）。</summary>
        std::string Version;
        /// <summary>数值（Number）。</summary>
        UInt64 Number = 0;
        /// <summary>VALUE 块列表。</summary>
        std::vector<MemcachedValue> Values;
        /// <summary>STAT 键值对。</summary>
        std::vector<std::pair<std::string, std::string>> Stats;
        /// <summary>消耗的字节数。</summary>
        SizeType Consumed = 0;
    };

    /// <summary>Memcached 文本协议响应解析器。</summary>
    class MemcachedTextParser final
    {
    public:
        /// <summary>单个数据块最大字节数。</summary>
        static constexpr SizeType MaximumData = 1u << 20;

        /// <summary>构造 <c>MemcachedTextParser</c>：按参数初始化实例。</summary>
        MemcachedTextParser() = delete;

        /// <summary>解析一个响应。</summary>
        /// <param name="data">响应起始地址。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="response">输出；失败时保持原值。</param>
        /// <returns>响应完整且合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const char* data, SizeType size,
                                        MemcachedResponse& response)
        {
            if (data == nullptr || size == 0)
            {
                return false;
            }
            MemcachedResponse parsed;
            SizeType offset = 0;
            std::string line;
            if (!ReadLine(data, size, offset, line))
            {
                return false;
            }
            if (line == "STORED")
            {
                parsed.Status = MemcachedStatus::Stored;
            }
            else if (line == "NOT_STORED")
            {
                parsed.Status = MemcachedStatus::NotStored;
            }
            else if (line == "EXISTS")
            {
                parsed.Status = MemcachedStatus::Exists;
            }
            else if (line == "NOT_FOUND")
            {
                parsed.Status = MemcachedStatus::NotFound;
            }
            else if (line == "DELETED")
            {
                parsed.Status = MemcachedStatus::Deleted;
            }
            else if (line == "TOUCHED")
            {
                parsed.Status = MemcachedStatus::Touched;
            }
            else if (line == "OK")
            {
                parsed.Status = MemcachedStatus::Ok;
            }
            else if (line == "END")
            {
                parsed.Status = MemcachedStatus::End;
            }
            else if (line == "ERROR")
            {
                parsed.Status = MemcachedStatus::Error;
            }
            else if (StartsWith(line, "CLIENT_ERROR "))
            {
                parsed.Status = MemcachedStatus::ClientError;
                parsed.Error = line.substr(13);
                if (parsed.Error.empty())
                {
                    return false;
                }
            }
            else if (StartsWith(line, "SERVER_ERROR "))
            {
                parsed.Status = MemcachedStatus::ServerError;
                parsed.Error = line.substr(13);
                if (parsed.Error.empty())
                {
                    return false;
                }
            }
            else if (StartsWith(line, "VERSION "))
            {
                parsed.Status = MemcachedStatus::Version;
                parsed.Version = line.substr(8);
                if (parsed.Version.empty())
                {
                    return false;
                }
            }
            else if (StartsWith(line, "VALUE "))
            {
                parsed.Status = MemcachedStatus::Value;
                while (true)
                {
                    if (!ParseValueHeader(line, parsed.Values))
                    {
                        return false;
                    }
                    MemcachedValue& slot = parsed.Values.back();
                    const SizeType dataSize = slot.Data.size();
                    if (size - offset < dataSize + 2)
                    {
                        return false;
                    }
                    if (data[offset + dataSize] != '\r'
                        || data[offset + dataSize + 1] != '\n')
                    {
                        return false;
                    }
                    slot.Data.assign(data + offset, dataSize);
                    offset += dataSize + 2;
                    if (!ReadLine(data, size, offset, line))
                    {
                        return false;
                    }
                    if (line == "END")
                    {
                        break;
                    }
                    if (!StartsWith(line, "VALUE "))
                    {
                        return false;
                    }
                }
            }
            else if (StartsWith(line, "STAT "))
            {
                parsed.Status = MemcachedStatus::Stat;
                while (true)
                {
                    const SizeType firstSpace = line.find(' ', 5);
                    if (firstSpace == std::string::npos || firstSpace == 5)
                    {
                        return false;
                    }
                    parsed.Stats.push_back(
                        {line.substr(5, firstSpace - 5),
                         line.substr(firstSpace + 1)});
                    if (!ReadLine(data, size, offset, line))
                    {
                        return false;
                    }
                    if (line == "END")
                    {
                        break;
                    }
                    if (!StartsWith(line, "STAT "))
                    {
                        return false;
                    }
                }
            }
            else
            {
                if (line.empty())
                {
                    return false;
                }
                UInt64 number = 0;
                if (!ParseUnsigned(line, number))
                {
                    return false;
                }
                parsed.Status = MemcachedStatus::Number;
                parsed.Number = number;
            }
            parsed.Consumed = offset;
            response = std::move(parsed);
            return true;
        }

        /// <summary>解析字符串形式的响应。</summary>
        /// <param name="text">响应文本。</param>
        /// <param name="response">输出。</param>
        /// <returns>响应完整且合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        MemcachedResponse& response)
        {
            return Parse(text.data(), text.size(), response);
        }

    private:
        /// <summary>读取一行（必须以 CRLF 结束）。</summary>
        [[nodiscard]] static bool ReadLine(const char* data, SizeType size,
                                           SizeType& offset, std::string& line)
        {
            if (offset >= size)
            {
                return false;
            }
            SizeType end = offset;
            while (end + 1 < size)
            {
                if (data[end] == '\r' && data[end + 1] == '\n')
                {
                    line.assign(data + offset, end - offset);
                    offset = end + 2;
                    return true;
                }
                if (data[end] == '\r' || data[end] == '\n')
                {
                    return false;
                }
                ++end;
            }
            return false;
        }

        /// <summary>是否以指定前缀开头。</summary>
        [[nodiscard]] static bool StartsWith(const std::string& text,
                                             const char* prefix)
        {
            const SizeType length = std::char_traits<char>::length(prefix);
            return text.size() >= length
                   && text.compare(0, length, prefix) == 0;
        }

        /// <summary>解析无符号 64 位十进制。</summary>
        [[nodiscard]] static bool ParseUnsigned(const std::string& text,
                                                UInt64& value)
        {
            if (text.empty())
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
                const UInt64 digit = static_cast<UInt64>(character - '0');
                if (result > (static_cast<UInt64>(-1) - digit) / 10u)
                {
                    return false;
                }
                result = result * 10u + digit;
            }
            value = result;
            return true;
        }

        /// <summary>解析 VALUE 头并追加占位值。</summary>
        [[nodiscard]] static bool ParseValueHeader(
            const std::string& line, std::vector<MemcachedValue>& values)
        {
            // VALUE <key> <flags> <bytes> [<cas>]
            const SizeType keyBegin = 6;
            const SizeType keyEnd = line.find(' ', keyBegin);
            if (keyEnd == std::string::npos || keyEnd == keyBegin)
            {
                return false;
            }
            MemcachedValue value;
            value.Key = line.substr(keyBegin, keyEnd - keyBegin);
            const SizeType flagsEnd = line.find(' ', keyEnd + 1);
            if (flagsEnd == std::string::npos || flagsEnd == keyEnd + 1)
            {
                return false;
            }
            UInt64 flags = 0;
            if (!ParseUnsigned(line.substr(keyEnd + 1, flagsEnd - keyEnd - 1),
                               flags)
                || flags > 0xFFFFFFFFu)
            {
                return false;
            }
            value.Flags = static_cast<UInt32>(flags);
            const SizeType bytesEnd = line.find(' ', flagsEnd + 1);
            const std::string bytesText = bytesEnd == std::string::npos
                ? line.substr(flagsEnd + 1)
                : line.substr(flagsEnd + 1, bytesEnd - flagsEnd - 1);
            UInt64 bytes = 0;
            if (!ParseUnsigned(bytesText, bytes) || bytes > MaximumData)
            {
                return false;
            }
            if (bytesEnd != std::string::npos)
            {
                UInt64 cas = 0;
                if (!ParseUnsigned(line.substr(bytesEnd + 1), cas))
                {
                    return false;
                }
                value.HasCas = true;
                value.Cas = cas;
            }
            value.Data.assign(static_cast<SizeType>(bytes), '\0');
            values.push_back(std::move(value));
            return true;
        }
    };
}  // namespace ASL::Net
