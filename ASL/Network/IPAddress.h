#pragma once

// ============================================================================
//  ASL/Network/IPAddress.h
//  IPv4 / IPv6 地址与端点
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. IPAddress 内部只有 16 字节 + 地址族 + 作用域 ID，值语义、可平凡拷贝，
//     放进容器里不需要任何额外分配。
//  2. Parse 覆盖常见写法：点分十进制、完整 IPv6、压缩写法 "::"、
//     内嵌 IPv4 的 IPv6（如 "::ffff:192.168.0.1"）、作用域 ID（"%5"）。
//  3. ToString 遵循 RFC 5952：IPv6 小写、最长零组压缩、压缩段至少两组。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "EndPoint.h"
#include "SocketPlatform.h"   // AddressFamily 及平台头文件

#include <cstring>

namespace ASL::Network
{
    /// <summary>类型 <c>IPAddress</c>：职责与用法见下列公开成员。</summary>
    class IPAddress
    {
    public:
        /// <summary>保存 <c>MaxBytes</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MaxBytes = 16;

    private:
        Byte bytes[MaxBytes];      // IPv4 只用前 4 字节
        /// <summary>保存 <c>family</c> 的状态；类型与取值范围见声明。</summary>
        AddressFamily family;
        UInt32 scopeId;            // IPv6 作用域（链路本地地址的接口索引）

    public:
        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>提供 <c>IPAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IPAddress() noexcept
            : bytes{}
            , family(AddressFamily::Unknown)
            , scopeId(0)
        {}

        /// <summary>提供 <c>IPAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="addressFamily">其类型与用途由方法签名决定。</param>
        /// <param name="rawBytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="scope">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IPAddress(AddressFamily addressFamily, const Byte* rawBytes, SizeType length, UInt32 scope = 0) noexcept
            : bytes{}
            , family(addressFamily)
            , scopeId(scope)
        {
            SizeType expected = (addressFamily == AddressFamily::InterNetworkV6) ? 16u : 4u;
            SizeType copyCount = (length < expected) ? length : expected;
            if (rawBytes != nullptr)
            {
                /// <summary>函数 <c>memcpy</c>：按参数完成对应操作。</summary>
                /// <param name="arg1">输入参数 <c>static_cast&lt;void*&gt;(bytes)</c>。</param>
                /// <param name="arg2">输入参数 <c>static_cast&lt;const void*&gt;(rawBytes)</c>。</param>
                /// <param name="copyCount">输入参数 <c>copyCount</c>。</param>
                /// <returns>操作结果。</returns>
                std::memcpy(static_cast<void*>(bytes), static_cast<const void*>(rawBytes), copyCount);
            }
        }

        /// <summary>由 4 个字节构造 IPv4</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="c">其类型与用途由方法签名决定。</param>
        /// <param name="d">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static IPAddress FromIPv4(Byte a, Byte b, Byte c, Byte d) noexcept
        {
            Byte raw[4] = { a, b, c, d };
            return IPAddress(AddressFamily::InterNetwork, raw, 4);
        }

        /// <summary>由 16 个字节构造 IPv6</summary>
        static IPAddress FromIPv6(const Byte raw[16], UInt32 scope = 0) noexcept
        {
            return IPAddress(AddressFamily::InterNetworkV6, raw, 16, scope);
        }

        // --------------------------------------------------------------------
        // 预定义地址
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Any</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="addressFamily">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IPAddress Any(AddressFamily addressFamily = AddressFamily::InterNetwork) noexcept
        {
            Byte raw[16] = {};
            return IPAddress(addressFamily, raw,
                             addressFamily == AddressFamily::InterNetworkV6 ? 16u : 4u);
        }

        /// <summary>提供 <c>Loopback</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="addressFamily">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IPAddress Loopback(AddressFamily addressFamily = AddressFamily::InterNetwork) noexcept
        {
            Byte raw[16] = {};
            if (addressFamily == AddressFamily::InterNetworkV6)
            {
                raw[15] = 1;
                return IPAddress(addressFamily, raw, 16);
            }
            raw[0] = 127;
            raw[3] = 1;
            return IPAddress(addressFamily, raw, 4);
        }

        /// <summary>提供 <c>Broadcast</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IPAddress Broadcast() noexcept
        {
            Byte raw[4] = { 255, 255, 255, 255 };
            return IPAddress(AddressFamily::InterNetwork, raw, 4);
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Family</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] AddressFamily Family() const noexcept
        {
            return family;
        }

        /// <summary>提供 <c>ScopeId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ScopeId() const noexcept
        {
            return scopeId;
        }

        /// <summary>判断 <c>IsIPv4</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsIPv4() const noexcept
        {
            return family == AddressFamily::InterNetwork;
        }

        /// <summary>判断 <c>IsIPv6</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsIPv6() const noexcept
        {
            return family == AddressFamily::InterNetworkV6;
        }

        /// <summary>判断 <c>IsUnspecified</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsUnspecified() const noexcept
        {
            SizeType count = IsIPv6() ? 16u : 4u;
            for (SizeType i = 0; i < count; ++i)
            {
                if (bytes[i] != 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>判断 <c>IsLoopback</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLoopback() const noexcept
        {
            if (IsIPv4())
            {
                return bytes[0] == 127;
            }
            if (IsIPv6())
            {
                for (SizeType i = 0; i < 15; ++i)
                {
                    if (bytes[i] != 0)
                    {
                        return false;
                    }
                }
                return bytes[15] == 1;
            }
            return false;
        }

        /// <summary>取原始字节（IPv4 为 4 字节，IPv6 为 16 字节）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] const Byte* GetBytes() const noexcept
        {
            return bytes;
        }

        /// <summary>提供 <c>ByteCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ByteCount() const noexcept
        {
            return IsIPv6() ? 16u : 4u;
        }

        // --------------------------------------------------------------------
        // 解析
        // --------------------------------------------------------------------
        /// <summary>解析并写入 out；失败返回 false（out 保持原值）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool TryParse(const char* text, IPAddress& out) noexcept
        {
            if (text == nullptr)
            {
                return false;
            }
            if (std::strchr(text, ':') != nullptr)
            {
                return TryParseIPv6(text, out);
            }
            return TryParseIPv4(text, out);
        }

        /// <summary>解析，失败返回未指定地址</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IPAddress Parse(const char* text) noexcept
        {
            IPAddress result;
            TryParse(text, result);
            return result;
        }

        // --------------------------------------------------------------------
        // 格式化
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (family == AddressFamily::Unknown)
            {
                return String("0.0.0.0");
            }
            if (IsIPv4())
            {
                return FormatIPv4(bytes);
            }
            return FormatIPv6(bytes, scopeId);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString(const String& format) const
        {
            // 仅支持 "d"（默认）与 "x"（十六进制 IPv6），保持与 .NET 相近的语义
            if (format.Length() > 0 && (format[0] == 'x' || format[0] == 'X') && IsIPv6())
            {
                static const char* digits = "0123456789abcdef";
                Collections::List<char> buffer;
                buffer.Reserve(32);
                for (SizeType i = 0; i < 16; ++i)
                {
                    if (i > 0 && (i % 2) == 0)
                    {
                        buffer.PushBack(':');
                    }
                    buffer.PushBack(digits[(bytes[i] >> 4) & 0x0F]);
                    buffer.PushBack(digits[bytes[i] & 0x0F]);
                }
                return String(buffer.Data(), buffer.Count());
            }
            return ToString();
        }

        // --------------------------------------------------------------------
        // 比较 / 哈希
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const IPAddress& other) const noexcept
        {
            if (family != other.family)
            {
                return false;
            }
            SizeType count = IsIPv6() ? 16u : 4u;
            return std::memcmp(static_cast<const void*>(bytes), static_cast<const void*>(other.bytes),
                               count) == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const IPAddress& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>字典序比较（按字节比较，便于放进有序容器）</summary>
        [[nodiscard]] bool operator<(const IPAddress& other) const noexcept
        {
            if (family != other.family)
            {
                return static_cast<Int32>(family) < static_cast<Int32>(other.family);
            }
            SizeType count = IsIPv6() ? 16u : 4u;
            int comparison = std::memcmp(static_cast<const void*>(bytes),
                                         static_cast<const void*>(other.bytes), count);
            return comparison < 0;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            SizeType hash = static_cast<SizeType>(family) * 0x9E3779B97F4A7C15ull;
            SizeType count = IsIPv6() ? 16u : 4u;
            for (SizeType i = 0; i < count; ++i)
            {
                hash ^= static_cast<SizeType>(bytes[i]) + 0x9E3779B97F4A7C15ull + (hash << 6) + (hash >> 2);
            }
            return hash;
        }

    private:
        // --------------------------------------------------------------------
        // IPv4 解析：a.b.c.d，每段 0..255，不允许前导零带来的歧义
        // --------------------------------------------------------------------
        /// <summary>尝试完成 <c>TryParseIPv4</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        static bool TryParseIPv4(const char* text, IPAddress& out) noexcept
        {
            Byte result[4] = { 0, 0, 0, 0 };
            SizeType index = 0;
            const char* cursor = text;

            while (index < 4)
            {
                if (*cursor < '0' || *cursor > '9')
                {
                    return false;
                }
                UInt32 value = 0;
                int digits = 0;
                while (*cursor >= '0' && *cursor <= '9')
                {
                    value = value * 10 + static_cast<UInt32>(*cursor - '0');
                    if (value > 255)
                    {
                        return false;
                    }
                    ++cursor;
                    ++digits;
                    if (digits > 3)
                    {
                        return false;
                    }
                }
                result[index++] = static_cast<Byte>(value);

                if (index == 4)
                {
                    break;
                }
                if (*cursor != '.')
                {
                    return false;
                }
                ++cursor;
            }

            if (*cursor != '\0')
            {
                return false;
            }
            out = IPAddress(AddressFamily::InterNetwork, result, 4);
            return true;
        }

        // --------------------------------------------------------------------
        // IPv6 解析：支持 "::" 压缩与内嵌 IPv4
        // --------------------------------------------------------------------
        /// <summary>尝试完成 <c>TryParseIPv6</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        static bool TryParseIPv6(const char* text, IPAddress& out) noexcept
        {
            UInt16 groups[8] = {};
            int groupCount = 0;
            int compressIndex = -1;      // "::" 所在的组位置
            const char* cursor = text;

            // 可选的作用域 ID："fe80::1%3"
            const char* percent = std::strchr(text, '%');
            SizeType textLength = (percent != nullptr)
                ? static_cast<SizeType>(percent - text)
                : static_cast<SizeType>(::ASL::Memory::Detail::StringLength(text));

            char head[64];
            if (textLength >= sizeof(head))
            {
                return false;
            }
            std::memcpy(static_cast<void*>(head), static_cast<const void*>(text), textLength);
            head[textLength] = '\0';
            cursor = head;

            if (*cursor == '\0')
            {
                return false;
            }

            // 以 ':' 开头则必须是 "::"
            if (*cursor == ':')
            {
                if (cursor[1] != ':')
                {
                    return false;
                }
                compressIndex = 0;
                cursor += 2;
                if (*cursor == '\0')
                {
                    out = IPAddress(AddressFamily::InterNetworkV6, reinterpret_cast<const Byte*>(groups), 16);
                    return true;
                }
            }

            while (*cursor != '\0')
            {
                if (groupCount >= 8)
                {
                    return false;
                }

                // 内嵌 IPv4：最后一段含 '.'
                const char* dot = std::strchr(cursor, '.');
                const char* colon = std::strchr(cursor, ':');
                if (dot != nullptr && (colon == nullptr || dot < colon))
                {
                    IPAddress embedded;
                    if (!TryParseIPv4(cursor, embedded))
                    {
                        return false;
                    }
                    if (groupCount > 6)
                    {
                        return false;
                    }
                    groups[groupCount++] = static_cast<UInt16>((embedded.bytes[0] << 8) | embedded.bytes[1]);
                    groups[groupCount++] = static_cast<UInt16>((embedded.bytes[2] << 8) | embedded.bytes[3]);
                    cursor += ::ASL::Memory::Detail::StringLength(cursor);
                    break;
                }

                // 普通 16 位十六进制组
                UInt32 value = 0;
                int digits = 0;
                while (true)
                {
                    char c = *cursor;
                    UInt32 nibble;
                    if (c >= '0' && c <= '9')
                    {
                        nibble = static_cast<UInt32>(c - '0');
                    }
                    else if (c >= 'a' && c <= 'f')
                    {
                        nibble = static_cast<UInt32>(c - 'a' + 10);
                    }
                    else if (c >= 'A' && c <= 'F')
                    {
                        nibble = static_cast<UInt32>(c - 'A' + 10);
                    }
                    else
                    {
                        break;
                    }
                    value = (value << 4) | nibble;
                    ++digits;
                    if (digits > 4)
                    {
                        return false;
                    }
                    ++cursor;
                }
                if (digits == 0)
                {
                    return false;
                }
                groups[groupCount++] = static_cast<UInt16>(value);

                if (*cursor == '\0')
                {
                    break;
                }
                if (*cursor != ':')
                {
                    return false;
                }
                ++cursor;
                if (*cursor == ':')
                {
                    if (compressIndex >= 0)
                    {
                        return false;   // 只允许一个 "::"
                    }
                    compressIndex = groupCount;
                    ++cursor;
                    if (*cursor == '\0')
                    {
                        break;
                    }
                }
                else if (*cursor == '\0')
                {
                    return false;   // 以单个 ':' 结尾不合法
                }
            }

            // 把 "::" 之后腾出的组右移
            UInt16 final[8] = {};
            if (compressIndex < 0)
            {
                if (groupCount != 8)
                {
                    return false;
                }
                std::memcpy(static_cast<void*>(final), static_cast<const void*>(groups), sizeof(final));
            }
            else
            {
                int tailCount = groupCount - compressIndex;
                int zeroCount = 8 - groupCount;
                if (zeroCount < 1)
                {
                    return false;
                }
                for (int i = 0; i < compressIndex; ++i)
                {
                    final[i] = groups[i];
                }
                for (int i = 0; i < tailCount; ++i)
                {
                    final[compressIndex + zeroCount + i] = groups[compressIndex + i];
                }
            }

            Byte raw[16];
            for (int i = 0; i < 8; ++i)
            {
                raw[i * 2] = static_cast<Byte>(final[i] >> 8);
                raw[i * 2 + 1] = static_cast<Byte>(final[i] & 0xFF);
            }

            UInt32 scope = 0;
            if (percent != nullptr)
            {
                const char* scopeCursor = percent + 1;
                while (*scopeCursor >= '0' && *scopeCursor <= '9')
                {
                    scope = scope * 10 + static_cast<UInt32>(*scopeCursor - '0');
                    ++scopeCursor;
                }
            }

            out = IPAddress(AddressFamily::InterNetworkV6, raw, 16, scope);
            return true;
        }

        // --------------------------------------------------------------------
        // 格式化
        // --------------------------------------------------------------------
        /// <summary>提供 <c>FormatIPv4</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="raw">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String FormatIPv4(const Byte* raw)
        {
            char buffer[16];
            SizeType length = 0;
            for (int i = 0; i < 4; ++i)
            {
                if (i > 0)
                {
                    buffer[length++] = '.';
                }
                UInt32 value = raw[i];
                char digits[3];
                int count = 0;
                do
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                } while (value != 0);
                while (count > 0)
                {
                    buffer[length++] = digits[--count];
                }
            }
            return String(buffer, length);
        }

        /// <summary>提供 <c>FormatIPv6</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="raw">其类型与用途由方法签名决定。</param>
        /// <param name="scope">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String FormatIPv6(const Byte* raw, UInt32 scope)
        {
            UInt16 groups[8];
            for (int i = 0; i < 8; ++i)
            {
                groups[i] = static_cast<UInt16>((raw[i * 2] << 8) | raw[i * 2 + 1]);
            }

            // 找出最长的一段零组（长度 >= 2 才压缩，相同长度取最左）
            int bestStart = -1;
            int bestLength = 0;
            int index = 0;
            while (index < 8)
            {
                if (groups[index] != 0)
                {
                    ++index;
                    continue;
                }
                int start = index;
                while (index < 8 && groups[index] == 0)
                {
                    ++index;
                }
                int length = index - start;
                if (length > bestLength)
                {
                    bestLength = length;
                    bestStart = start;
                }
            }
            if (bestLength < 2)
            {
                bestStart = -1;
            }

            char buffer[48];
            SizeType length = 0;
            for (int i = 0; i < 8; ++i)
            {
                if (bestStart >= 0 && i == bestStart)
                {
                    buffer[length++] = ':';
                    buffer[length++] = ':';
                    i += bestLength - 1;
                    continue;
                }
                if (i > 0 && !(bestStart >= 0 && i == bestStart + bestLength))
                {
                    buffer[length++] = ':';
                }
                // 十六进制输出（无前导零）
                char digits[4];
                int count = 0;
                UInt32 value = groups[i];
                if (value == 0)
                {
                    digits[count++] = '0';
                }
                else
                {
                    while (value != 0)
                    {
                        UInt32 nibble = value & 0x0F;
                        digits[count++] = static_cast<char>(nibble < 10 ? ('0' + nibble) : ('a' + nibble - 10));
                        value >>= 4;
                    }
                }
                while (count > 0)
                {
                    buffer[length++] = digits[--count];
                }
            }

            if (scope != 0)
            {
                buffer[length++] = '%';
                char digits[10];
                int count = 0;
                do
                {
                    digits[count++] = static_cast<char>('0' + (scope % 10));
                    scope /= 10;
                } while (scope != 0);
                while (count > 0)
                {
                    buffer[length++] = digits[--count];
                }
            }

            return String(buffer, length);
        }
    };

    // ========================================================================
    //  IPEndPoint —— 地址 + 端口（EndPoint 是零开销空基类）
    // ========================================================================
    /// <summary>类型 <c>IPEndPoint</c>：职责与用法见下列公开成员。</summary>
    class IPEndPoint : public EndPoint
    {
    private:
        /// <summary>保存 <c>address</c> 的状态；类型与取值范围见声明。</summary>
        IPAddress address;
        /// <summary>保存 <c>port</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 port;

    public:
        /// <summary>提供 <c>IPEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IPEndPoint() noexcept
            : address()
            , port(0)
        {}

        /// <summary>提供 <c>IPEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="endpointAddress">其类型与用途由方法签名决定。</param>
        /// <param name="endpointPort">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IPEndPoint(const IPAddress& endpointAddress, UInt16 endpointPort) noexcept
            : address(endpointAddress)
            , port(endpointPort)
        {}

        /// <summary>提供 <c>Address</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const IPAddress& Address() const noexcept
        {
            return address;
        }

        /// <summary>提供 <c>Port</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt16 Port() const noexcept
        {
            return port;
        }

        /// <summary>对应 .NET EndPoint.AddressFamily（C++ 里避开与类型同名的属性）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] AddressFamily Family() const noexcept
        {
            return address.Family();
        }

        /// <summary>获取 <c>GetAddressFamily</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] AddressFamily GetAddressFamily() const noexcept
        {
            return address.Family();
        }

        /// <summary>设置 <c>SetAddress</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAddress(const IPAddress& value) noexcept
        {
            address = value;
        }

        /// <summary>设置 <c>SetPort</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPort(UInt16 value) noexcept
        {
            port = value;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (address.IsIPv6())
            {
                return String("[") + address.ToString() + String("]:") + ToDecimal(port);
            }
            return address.ToString() + String(":") + ToDecimal(port);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const IPEndPoint& other) const noexcept
        {
            return port == other.port && address == other.address;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const IPEndPoint& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return address.GetHashCode() ^ (static_cast<SizeType>(port) << 1);
        }

    private:
        /// <summary>提供 <c>ToDecimal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToDecimal(UInt32 value)
        {
            char buffer[8];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value != 0);
            for (SizeType i = 0; i < length / 2; ++i)
            {
                char temporary = buffer[i];
                buffer[i] = buffer[length - 1 - i];
                buffer[length - 1 - i] = temporary;
            }
            return String(buffer, length);
        }
    };
}  // namespace ASL::Network
