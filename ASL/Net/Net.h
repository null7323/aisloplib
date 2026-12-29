#pragma once

// ============================================================================
//  ASL/Net/Net.h
//  Net 门类汇总头 —— URI、HTTP、邮件与网络协议
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  Uri / UriBuilder、Http 头与缓存/协商/范围/Cookie/CORS、MimeTypes、
//  JWT / TLS / MQTT / WebSocket / Html 解析。含子目录汇总头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "MimeTypes.h"
#include "Uri.h"
#include "UriBuilder.h"
#include "Web.h"
#include "WebClient.h"

// ---- 子目录 ----
#include "Html/HtmlParser.h"
#include "Http/CachePolicy.h"
#include "Http/Chunked.h"
#include "Http/ConditionalRequests.h"
#include "Http/Hpack.h"
#include "Http/Http2Connection.h"
#include "Http/Http2Priority.h"
#include "Http/ContentNegotiation.h"
#include "Http/CookieSession.h"
#include "Http/CorsPolicy.h"
#include "Http/ForwardedHeaders.h"
#include "Http/Headers.h"
#include "Http/Http.h"
#include "Http/Http2Framing.h"
#include "Http/HttpClient.h"
#include "Http/HttpDate.h"
#include "Http/HttpServerCodec.h"
#include "Http/Multipart.h"
#include "Http/ProblemDetails.h"
#include "Http/RangeRequests.h"
#include "Http/RetryAfter.h"
#include "Http/SecurityHeaders.h"
#include "Mail/Mail.h"
#include "Mqtt/MqttCodec.h"
#include "NetworkInformation/NetworkInformation.h"
#include "Security/Jwt.h"
#include "Security/SslStream.h"
#include "Security/Tls13Client.h"
#include "Sockets/Sockets.h"
#include "WebSockets/WebSockets.h"
#include "DnsCache.h"
#include "MacAddress.h"
#include "NetworkProtocols.h"
#include "Socks5.h"
#include "Stun.h"
#include "QuicPacket.h"
#include "Http3Frame.h"
#include "QpackStatic.h"
#include "TurnMessage.h"
#include "ProxyProtocol.h"
#include "RedisResp.h"
#include "DigestAuth.h"
#include "ImapParser.h"
#include "NtpPacket.h"
#include "Syslog.h"
#include "MemcachedText.h"
#include "RadiusPacket.h"
#include "DhcpPacket.h"
#include "TftpPacket.h"
#include "SnmpMessage.h"
#include "RtpPacket.h"
#include "RtcpPacket.h"
#include "CoapMessage.h"
#include "IrcMessage.h"
#include "SipMessage.h"
#include "ModbusFrame.h"
#include "Icmpv6Packet.h"

// ---- 合并自 Net/Base64UrlOps.h ----
// ============================================================================
//  ASL/Net/Base64UrlOps.h
//  URL 安全无填充 Base64：'-'/'_' 字母表、严格尾位校验与容量预检
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  JWT、URL 参数与内容寻址令牌使用不带 '=' 填充的 URL 安全 Base64
//  （'+'→'-'、'/'→'_'）。通用 Base64 编解码会拒绝或产生不安全的 URL 字符；
//  本文件用 64 项字符表与 256 项反查表实现无填充编解码，并严格拒绝
//  非法字符与末字符未使用的非零尾位。
// ============================================================================


namespace ASL::Net
{
    /// <summary>URL 安全无填充 Base64 编解码工具。</summary>
    class Base64UrlOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64UrlOps() = delete;

        /// <summary>计算无填充编码后的字符数。</summary>
        /// <param name="byteCount">原始字节数。</param>
        /// <returns>Base64Url 字符数；0 字节返回 0。</returns>
        [[nodiscard]] static SizeType EncodedLength(SizeType byteCount) noexcept
        {
            return (byteCount * 4 + 2) / 3;
        }

        /// <summary>计算合法文本解码后的精确字节数。</summary>
        /// <param name="text">Base64Url 文本。</param>
        /// <returns>字节数；长度模 4 为 1 或含非法字符返回 0。</returns>
        [[nodiscard]] static SizeType DecodedLength(StringView text) noexcept
        {
            const SizeType n = text.Length();
            const SizeType rem = n % 4;
            if (rem == 1) { return 0; }
            for (SizeType i = 0; i < n; ++i)
            {
                if (ReverseTable()[static_cast<unsigned char>(text[i])] == 255u)
                {
                    return 0;
                }
            }
            if (rem == 2 &&
                (ReverseTable()[static_cast<unsigned char>(text[n - 1])] & 0x0Fu) != 0)
            {
                return 0;
            }
            if (rem == 3 &&
                (ReverseTable()[static_cast<unsigned char>(text[n - 1])] & 0x03u) != 0)
            {
                return 0;
            }
            return (n / 4) * 3 + (rem == 2 ? 1 : (rem == 3 ? 2 : 0));
        }

        /// <summary>编码字节串为 URL 安全无填充 Base64。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字符数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Encode(const UInt8* data, SizeType length,
                                               String& output)
        {
            output.Clear();
            if (data == nullptr || length == 0) { return 0; }
            static const char* alphabet =
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
            output.Reserve(EncodedLength(length));
            SizeType i = 0;
            while (i + 3 <= length)
            {
                const UInt32 value = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8) |
                                     static_cast<UInt32>(data[i + 2]);
                output.PushBack(alphabet[(value >> 18) & 63u]);
                output.PushBack(alphabet[(value >> 12) & 63u]);
                output.PushBack(alphabet[(value >> 6) & 63u]);
                output.PushBack(alphabet[value & 63u]);
                i += 3;
            }
            const SizeType remainder = length - i;
            if (remainder == 1)
            {
                const UInt32 value = static_cast<UInt32>(data[i]) << 16;
                output.PushBack(alphabet[(value >> 18) & 63u]);
                output.PushBack(alphabet[(value >> 12) & 63u]);
            }
            else if (remainder == 2)
            {
                const UInt32 value = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8);
                output.PushBack(alphabet[(value >> 18) & 63u]);
                output.PushBack(alphabet[(value >> 12) & 63u]);
                output.PushBack(alphabet[(value >> 6) & 63u]);
            }
            return output.Length();
        }

        /// <summary>解码 URL 安全无填充 Base64。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写出字节数；非法字符、尾位非零或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType Decode(StringView text, UInt8* output,
                                               SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            const SizeType decoded = DecodedLength(text);
            if (decoded == 0 || decoded > capacity) { return 0; }
            const UInt8* table = ReverseTable();
            SizeType written = 0;
            SizeType i = 0;
            const SizeType fullGroups = (text.Length() / 4) * 4;
            while (i < fullGroups)
            {
                const UInt32 a = table[static_cast<unsigned char>(text[i])];
                const UInt32 b = table[static_cast<unsigned char>(text[i + 1])];
                const UInt32 c = table[static_cast<unsigned char>(text[i + 2])];
                const UInt32 d = table[static_cast<unsigned char>(text[i + 3])];
                const UInt32 value = (a << 18) | (b << 12) | (c << 6) | d;
                output[written++] = static_cast<UInt8>(value >> 16);
                output[written++] = static_cast<UInt8>((value >> 8) & 0xFFu);
                output[written++] = static_cast<UInt8>(value & 0xFFu);
                i += 4;
            }
            const SizeType rem = text.Length() - i;
            if (rem == 2)
            {
                const UInt32 a = table[static_cast<unsigned char>(text[i])];
                const UInt32 b = table[static_cast<unsigned char>(text[i + 1])];
                output[written++] = static_cast<UInt8>((a << 2) | (b >> 4));
            }
            else if (rem == 3)
            {
                const UInt32 a = table[static_cast<unsigned char>(text[i])];
                const UInt32 b = table[static_cast<unsigned char>(text[i + 1])];
                const UInt32 c = table[static_cast<unsigned char>(text[i + 2])];
                output[written++] = static_cast<UInt8>((a << 2) | (b >> 4));
                output[written++] = static_cast<UInt8>(((b & 0x0Fu) << 4) | (c >> 2));
            }
            return written;
        }

    private:
        [[nodiscard]] static const UInt8* ReverseTable() noexcept
        {
            struct TableData
            {
                UInt8 values[256];
                TableData()
                {
                    for (SizeType i = 0; i < 256; ++i) { values[i] = 255u; }
                    const char* alphabet =
                        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
                    for (UInt32 i = 0; i < 64; ++i)
                    {
                        values[static_cast<unsigned char>(alphabet[i])] =
                            static_cast<UInt8>(i);
                    }
                }
            };
            static const TableData table;
            return table.values;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/BasicAuth.h ----
// ============================================================================
//  ASL/Net/BasicAuth.h
//  HTTP Basic 认证头生成与解析（基于查表 Base64，拒绝控制字符）
// ============================================================================

#include "../Cryptography/Encoding.h"

namespace ASL::Net
{
    /// <summary>HTTP Basic 认证凭据编解码工具。</summary>
    class BasicAuth final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BasicAuth() = delete;

        /// <summary>生成 Authorization 头的 Basic 凭据值。</summary>
        /// <param name="user">用户名：非空且不含冒号与控制字符。</param>
        /// <param name="password">口令：不含控制字符。</param>
        /// <param name="header">输出：形如 "Basic dXNlcjpwYXNz"。</param>
        /// <returns>参数合法返回 true；失败时 header 为空。</returns>
        [[nodiscard]] static bool Generate(StringView user, StringView password,
                                            String& header)
        {
            header.Clear();
            header.Reserve(password.Length());
            if (user.IsEmpty() || HasControl(user) || HasControl(password))
            {
                return false;
            }
            const SizeType userLength = user.Length();
            for (SizeType index = 0; index < userLength; ++index)
            {
                if (user[index] == ':') { return false; }
            }
            String plain;
            for (SizeType index = 0; index < user.Length(); ++index)
            {
                plain.PushBack(user[index]);
            }
            plain.PushBack(':');
            const SizeType passwordLength = password.Length();
            for (SizeType index = 0; index < passwordLength; ++index)
            {
                plain.PushBack(password[index]);
            }
            header = String("Basic ");
            header.Append(Cryptography::Base64::Encode(plain.Data(), plain.Length(), false));
            return true;
        }

        /// <summary>解析 Authorization 头的 Basic 凭据值。</summary>
        /// <param name="header">头部值，方案名大小写不敏感。</param>
        /// <param name="user">输出用户名。</param>
        /// <param name="password">输出口令（允许包含冒号）。</param>
        /// <returns>方案、Base64 与分隔冒号均合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, String& user,
                                         String& password)
        {
            user.Clear();
            user.Reserve(header.Length());
            password.Clear();
            password.Reserve(header.Length());
            const StringView trimmed = TrimAscii(header);
            const SizeType schemeLength = 5;
            if (trimmed.Length() <= schemeLength) { return false; }
            if (!EqualsIgnoreCase(trimmed.SubString(0, schemeLength),
                                  StringView("Basic")))
            {
                return false;
            }
            const char separator = trimmed[schemeLength];
            if (separator != ' ' && separator != '\t') { return false; }
            SizeType tokenStart = schemeLength;
            while (tokenStart < trimmed.Length() &&
                   (trimmed[tokenStart] == ' ' || trimmed[tokenStart] == '\t'))
            {
                ++tokenStart;
            }
            if (tokenStart >= trimmed.Length()) { return false; }
            Collections::List<UInt8> decoded;
            if (!Cryptography::Base64::Decode(trimmed.SubString(tokenStart), decoded))
            {
                return false;
            }
            SizeType colon = InvalidIndex;
            for (SizeType index = 0; index < decoded.Count(); ++index)
            {
                const UInt8 value = decoded[index];
                if (value == 0 || value == '\r' || value == '\n') { return false; }
                if (value == ':' && colon == InvalidIndex) { colon = index; }
            }
            if (colon == InvalidIndex || colon == 0) { return false; }
            for (SizeType index = 0; index < colon; ++index)
            {
                user.PushBack(static_cast<char>(decoded[index]));
            }
            for (SizeType index = colon + 1; index < decoded.Count(); ++index)
            {
                password.PushBack(static_cast<char>(decoded[index]));
            }
            return true;
        }

        /// <summary>判断头部是否以 Basic 方案开头（大小写不敏感）。</summary>
        /// <param name="header">头部文本。</param>
        /// <returns>方案为 Basic 且后接空白或结束返回 true。</returns>
        [[nodiscard]] static bool IsBasicScheme(StringView header) noexcept
        {
            const StringView trimmed = TrimAscii(header);
            if (trimmed.Length() < 5) { return false; }
            if (!EqualsIgnoreCase(trimmed.SubString(0, 5), StringView("Basic")))
            {
                return false;
            }
            return trimmed.Length() == 5 || trimmed[5] == ' ' || trimmed[5] == '\t';
        }

    private:
        /// <summary>检查是否含 ASCII 控制字符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含 0x00-0x1F 或 0x7F 返回 true。</returns>
        [[nodiscard]] static bool HasControl(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(text[index]);
                if (ch < 0x20 || ch == 0x7F) { return true; }
            }
            return false;
        }

        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimAscii(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/ChunkedFrame.h ----
// ============================================================================
//  ASL/Net/ChunkedFrame.h
//  HTTP chunked 分块帧编解码：十六进制长度行、CRLF 校验与终止块
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP/1.1 chunked 传输把正文拆成"十六进制长度 + CRLF + 数据 + CRLF"，
//  错误解析会让后续帧全部错位。本文件在视图上单块解码，只在长度行、
//  数据区和尾随 CRLF 全部合法后追加输出并推进游标，失败不改调用方状态，
//  并支持扩展参数 ';' 跳过。
// ============================================================================


namespace ASL::Net
{
    /// <summary>HTTP chunked 单块帧编解码工具。</summary>
    class ChunkedFrame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChunkedFrame() = delete;

        /// <summary>解析分块长度行（可含 ';' 扩展参数）。</summary>
        /// <param name="line">长度行（不含 CRLF）。</param>
        /// <param name="size">成功时写入块字节数。</param>
        /// <returns>合法十六进制且无溢出返回 true。</returns>
        [[nodiscard]] static bool HexSize(StringView line,
                                            SizeType& size) noexcept
        {
            SizeType pos = 0;
            SizeType value = 0;
            const SizeType lineLength = line.Length();
            while (pos < lineLength)
            {
                const int digit = HexValue(line[pos]);
                if (digit < 0) { break; }
                if (value > (static_cast<SizeType>(-1) - 15) / 16)
                {
                    return false;
                }
                value = value * 16 + static_cast<SizeType>(digit);
                ++pos;
            }
            if (pos == 0) { return false; }
            if (pos < line.Length() && line[pos] != ';') { return false; }
            size = value;
            return true;
        }

        /// <summary>把一段数据编码为完整分块帧。</summary>
        /// <param name="data">块数据。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EncodeChunk(StringView data,
                                                    String& output)
        {
            output.Clear();
            char digits[20];
            SizeType count = 0;
            UInt64 value = static_cast<UInt64>(data.Length());
            static const char* hex = "0123456789abcdef";
            do
            {
                digits[count++] = hex[value & 0xFu];
                value >>= 4;
            } while (value != 0);
            output.Reserve(count + data.Length() + 4);
            for (SizeType i = count; i > 0; --i)
            {
                output.PushBack(digits[i - 1]);
            }
            output.PushBack('\r');
            output.PushBack('\n');
            const SizeType dataLength = data.Length();
            for (SizeType i = 0; i < dataLength; ++i)
            {
                output.PushBack(data[i]);
            }
            output.PushBack('\r');
            output.PushBack('\n');
            return output.Length();
        }

        /// <summary>写出零长度终止块。</summary>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>固定为 5（"0\r\n\r\n"）。</returns>
        [[nodiscard]] static SizeType EncodeFinal(String& output)
        {
            output.Clear();
            output.Reserve(5);
            output.PushBack('0');
            output.PushBack('\r');
            output.PushBack('\n');
            output.PushBack('\r');
            output.PushBack('\n');
            return 5;
        }

        /// <summary>从 offset 解码一个非空分块帧。</summary>
        /// <param name="input">字节流。</param>
        /// <param name="offset">读写偏移，成功时推进到下一帧起点。</param>
        /// <param name="output">成功时追加解码数据；失败保持不变。</param>
        /// <returns>成功返回 true；长度行、数据或尾随 CRLF 非法返回 false。</returns>
        [[nodiscard]] static bool DecodeChunk(StringView input,
                                                SizeType& offset,
                                                String& output)
        {
            if (offset >= input.Length()) { return false; }
            SizeType lineEnd = offset;
            while (lineEnd < input.Length() && input[lineEnd] != '\r' &&
                   input[lineEnd] != '\n')
            {
                ++lineEnd;
            }
            if (lineEnd >= input.Length() || input[lineEnd] != '\r' ||
                lineEnd + 1 >= input.Length() || input[lineEnd + 1] != '\n')
            {
                return false;
            }
            SizeType size = 0;
            if (!HexSize(input.SubView(offset, lineEnd - offset), size) ||
                size == 0)
            {
                return false;
            }
            const SizeType dataStart = lineEnd + 2;
            if (size > input.Length() - dataStart || size == 0)
            {
                return false;
            }
            const SizeType dataEnd = dataStart + size;
            if (dataEnd + 2 > input.Length() ||
                input[dataEnd] != '\r' || input[dataEnd + 1] != '\n')
            {
                return false;
            }
            String decoded;
            decoded.Reserve(size);
            for (SizeType i = dataStart; i < dataEnd; ++i)
            {
                decoded.PushBack(input[i]);
            }
            output.Reserve(output.Length() + size);
            for (SizeType i = 0; i < decoded.Length(); ++i)
            {
                output.PushBack(decoded[i]);
            }
            offset = dataEnd + 2;
            return true;
        }

        /// <summary>判断输入是否以零长度终止块开头。</summary>
        /// <param name="input">字节流。</param>
        /// <returns>以 "0\r\n" 开头返回 true。</returns>
        [[nodiscard]] static bool IsFinal(StringView input) noexcept
        {
            return input.Length() >= 3 && input[0] == '0' &&
                   input[1] == '\r' && input[2] == '\n';
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/CookieParse.h ----
// ============================================================================
//  ASL/Net/CookieParse.h
//  Cookie 请求头零拷贝解析：分号切分 + OWS 修剪 + 首个 '=' 拆分
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 请求的 Cookie 头是一串 "name=value; name2=value2"，热路径解析若先
//  构造整段副本再拆分会产生多次分配。本文件直接返回指向头文本的
//  StringView 视图，按分号分段并仅修剪空格/制表 OWS，在每段第一个 '='
//  处拆分名称与值，支持按名称查首值；非法段失败时输出列表保持不变。
// ============================================================================


namespace ASL::Net
{
}  // namespace ASL::Net

// ---- 合并自 Net/HeaderTable.h ----
// ============================================================================
//  ASL/Net/HeaderTable.h
//  HTTP 头名表快速路径：ASCII 忽略大小写哈希查找、更新与删除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 头名大小写不敏感，常规实现每次请求都会构造小写副本再查表。
//  本文件在调用方提供的头名/哈希/值数组上缓存小写 FNV 哈希，比较时
//  逐字节忽略 ASCII 大小写，Upsert 同键覆盖并返回稳定下标，零分配。
// ============================================================================


namespace ASL::Net
{
    /// <summary>大小写不敏感 HTTP 头名表操作工具。</summary>
    class HeaderTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderTable() = delete;

        /// <summary>把 ASCII 大写字母折叠为小写。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>小写字符；非 ASCII 大写原样返回。</returns>
        [[nodiscard]] static char LowerAscii(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
        }

        /// <summary>计算头名的大小写不敏感哈希。</summary>
        /// <param name="name">头名。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 Hash(StringView name) noexcept
        {
            UInt32 state = 2166136261u;
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                state ^= static_cast<UInt32>(
                    static_cast<unsigned char>(LowerAscii(name[i])));
                state *= 16777619u;
            }
            return state;
        }

        /// <summary>判断两个头名是否忽略 ASCII 大小写相等。</summary>
        /// <param name="left">左头名。</param>
        /// <param name="right">右头名。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                if (LowerAscii(left[i]) != LowerAscii(right[i])) { return false; }
            }
            return true;
        }

        /// <summary>按大小写不敏感方式查找头名下标。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="hashes">对应哈希数组。</param>
        /// <param name="count">表项数。</param>
        /// <param name="name">待查找头名。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType Find(const StringView* names,
                                             const UInt32* hashes,
                                             SizeType count,
                                             StringView name) noexcept
        {
            if (names == nullptr || hashes == nullptr) { return count; }
            const UInt32 target = Hash(name);
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == target &&
                    EqualsIgnoreCase(names[i], name))
                {
                    return i;
                }
            }
            return count;
        }

        /// <summary>按大小写不敏感方式设置或追加头。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，追加成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        /// <returns>写入下标；表满或空指针返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Upsert(StringView* names, UInt32* hashes,
                                               UInt64* values, SizeType& count,
                                               SizeType capacity,
                                               StringView name, UInt64 value)
        {
            if (names == nullptr || hashes == nullptr || values == nullptr ||
                count >= capacity)
            {
                return count;
            }
            const SizeType existing = Find(names, hashes, count, name);
            if (existing < count)
            {
                values[existing] = value;
                return existing;
            }
            names[count] = name;
            hashes[count] = Hash(name);
            values[count] = value;
            const SizeType id = count;
            ++count;
            return id;
        }

        /// <summary>按下标删除头并前移后续元素。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，成功时减 1。</param>
        /// <param name="index">目标下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool RemoveAt(StringView* names, UInt32* hashes,
                                             UInt64* values, SizeType& count,
                                             SizeType index) noexcept
        {
            if (names == nullptr || hashes == nullptr || values == nullptr ||
                index >= count)
            {
                return false;
            }
            for (SizeType i = index; i + 1 < count; ++i)
            {
                names[i] = names[i + 1];
                hashes[i] = hashes[i + 1];
                values[i] = values[i + 1];
            }
            --count;
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/HostPort.h ----
// ============================================================================
//  ASL/Net/HostPort.h
//  host:port 文本解析与格式化：支持 [IPv6]:port、裸主机与可选端口
// ============================================================================


namespace ASL::Net
{
    /// <summary>主机与端口文本工具（不做 DNS 解析与地址合法性校验）。</summary>
    class HostPort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostPort() = delete;

        /// <summary>解析 host[:port] 或 [IPv6][:port]。</summary>
        /// <param name="text">输入文本；不允许空白字符。</param>
        /// <param name="host">输出主机（IPv6 不含方括号）；失败时为空。</param>
        /// <param name="port">输出端口；缺省为 0，失败为 0。</param>
        /// <param name="requirePort">是否要求必须显式给出端口。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, String& host, UInt16& port,
                                        bool requirePort = false)
        {
            host.Clear();
            host.Reserve(text.Length());
            port = 0;
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(text[index]);
                if (ch <= 0x20 || ch >= 0x7F) { return false; }
            }
            SizeType hostStart = 0;
            SizeType hostEnd = 0;
            SizeType portStart = InvalidIndex;
            if (text[0] == '[')
            {
                SizeType close = 1;
                while (close < text.Length() && text[close] != ']') { ++close; }
                if (close >= text.Length() || close == 1) { return false; }
                hostStart = 1;
                hostEnd = close;
                if (close + 1 < text.Length())
                {
                    if (text[close + 1] != ':') { return false; }
                    portStart = close + 2;
                    if (portStart >= text.Length()) { return false; }
                }
                else if (requirePort)
                {
                    return false;
                }
            }
            else
            {
                SizeType colon = InvalidIndex;
                for (SizeType index = 0; index < text.Length(); ++index)
                {
                    if (text[index] != ':') { continue; }
                    if (colon != InvalidIndex) { return false; }
                    colon = index;
                }
                if (colon == InvalidIndex)
                {
                    if (requirePort) { return false; }
                    hostStart = 0;
                    hostEnd = text.Length();
                }
                else
                {
                    if (colon == 0 || colon + 1 >= text.Length()) { return false; }
                    hostStart = 0;
                    hostEnd = colon;
                    portStart = colon + 1;
                }
            }
            UInt16 parsedPort = 0;
            if (portStart != InvalidIndex)
            {
                if (!ParsePort(text, portStart, parsedPort)) { return false; }
            }
            for (SizeType index = hostStart; index < hostEnd; ++index)
            {
                host.PushBack(text[index]);
            }
            port = parsedPort;
            return true;
        }

        /// <summary>格式化主机与端口为文本。</summary>
        /// <param name="host">主机名或 IPv6 地址。</param>
        /// <param name="port">端口（0..65535）。</param>
        /// <param name="includePort">是否写出端口；为 false 时仅输出主机。</param>
        /// <returns>格式化文本；空主机返回空串。</returns>
        [[nodiscard]] static String Format(StringView host, UInt16 port,
                                           bool includePort = true)
        {
            if (host.IsEmpty()) { return String(); }
            bool needsBrackets = false;
            SizeType colonCount = 0;
            const SizeType hostLength = host.Length();
            for (SizeType index = 0; index < hostLength; ++index)
            {
                if (host[index] == ':') { ++colonCount; }
            }
            needsBrackets = colonCount != 0;
            String output;
            output.Reserve(host.Length() + 8);
            if (needsBrackets) { output.PushBack('['); }
            for (SizeType index = 0; index < host.Length(); ++index)
            {
                output.PushBack(host[index]);
            }
            if (needsBrackets) { output.PushBack(']'); }
            if (!includePort) { return output; }
            output.PushBack(':');
            AppendPort(port, output);
            return output;
        }

        /// <summary>把端口追加到输出末尾（十进制）。</summary>
        /// <param name="port">端口值。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendPort(UInt16 port, String& output)
        {
            char buffer[8];
            SizeType count = 0;
            UInt32 value = port;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0);
            while (count > 0)
            {
                output.PushBack(buffer[--count]);
            }
        }

    private:
        /// <summary>解析十进制端口片段。</summary>
        /// <param name="text">完整文本。</param>
        /// <param name="start">数字起始下标。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>纯数字且不超过 65535 返回 true。</returns>
        [[nodiscard]] static bool ParsePort(StringView text, SizeType start,
                                            UInt16& port) noexcept
        {
            UInt32 value = 0;
            if (start >= text.Length()) { return false; }
            for (SizeType index = start; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10u + static_cast<UInt32>(ch - '0');
                if (value > 65535u) { return false; }
            }
            port = static_cast<UInt16>(value);
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/HttpStatus.h ----
// ============================================================================
//  ASL/Net/HttpStatus.h
//   HTTP 状态码分类、原因短语与三位码解析：区间判断 + 常量映射
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 客户端、反向代理与访问日志渲染状态码时常需要原因短语和类别
//  判断（1xx 信息、2xx 成功、3xx 重定向、4xx 客户端错误、5xx 服务端
//  错误）。本文件用区间除法做 O(1) 分类，常见标准码直接查 switch 返回
//  静态短语，避免构造字符串，并提供严格三位数字解析。
// ============================================================================


namespace ASL::Net
{
    /// <summary>HTTP 状态码分类、原因短语与解析工具。</summary>
    class HttpStatus final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpStatus() = delete;

        /// <summary>返回状态码对应的标准原因短语。</summary>
        /// <param name="status">三位状态码。</param>
        /// <returns>静态原因短语；未知状态码返回 "Unknown"。</returns>
        [[nodiscard]] static const char* Reason(UInt16 status) noexcept
        {
            switch (status)
            {
            case 100: return "Continue";
            case 101: return "Switching Protocols";
            case 200: return "OK";
            case 201: return "Created";
            case 202: return "Accepted";
            case 204: return "No Content";
            case 206: return "Partial Content";
            case 301: return "Moved Permanently";
            case 302: return "Found";
            case 303: return "See Other";
            case 304: return "Not Modified";
            case 307: return "Temporary Redirect";
            case 308: return "Permanent Redirect";
            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 408: return "Request Timeout";
            case 409: return "Conflict";
            case 413: return "Payload Too Large";
            case 414: return "URI Too Long";
            case 415: return "Unsupported Media Type";
            case 416: return "Range Not Satisfiable";
            case 418: return "I'm a teapot";
            case 422: return "Unprocessable Entity";
            case 429: return "Too Many Requests";
            case 500: return "Internal Server Error";
            case 501: return "Not Implemented";
            case 502: return "Bad Gateway";
            case 503: return "Service Unavailable";
            case 504: return "Gateway Timeout";
            default: return "Unknown";
            }
        }

        /// <summary>返回状态码所属类别（1..5）。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>status/100；不在 100..599 范围返回 0。</returns>
        [[nodiscard]] static UInt8 Category(UInt16 status) noexcept
        {
            if (status < 100u || status > 599u) { return 0; }
            return static_cast<UInt8>(status / 100u);
        }

        /// <summary>判断是否为 1xx 信息响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>1xx 返回 true。</returns>
        [[nodiscard]] static bool IsInformational(UInt16 status) noexcept
        {
            return Category(status) == 1;
        }

        /// <summary>判断是否为 2xx 成功响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(UInt16 status) noexcept
        {
            return Category(status) == 2;
        }

        /// <summary>判断是否为 3xx 重定向响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>3xx 返回 true。</returns>
        [[nodiscard]] static bool IsRedirect(UInt16 status) noexcept
        {
            return Category(status) == 3;
        }

        /// <summary>判断是否为 4xx 客户端错误。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>4xx 返回 true。</returns>
        [[nodiscard]] static bool IsClientError(UInt16 status) noexcept
        {
            return Category(status) == 4;
        }

        /// <summary>判断是否为 5xx 服务端错误。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>5xx 返回 true。</returns>
        [[nodiscard]] static bool IsServerError(UInt16 status) noexcept
        {
            return Category(status) == 5;
        }

        /// <summary>判断是否为错误响应（4xx 或 5xx）。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>4xx 或 5xx 返回 true。</returns>
        [[nodiscard]] static bool IsError(UInt16 status) noexcept
        {
            return IsClientError(status) || IsServerError(status);
        }

        /// <summary>把严格三位数字文本解析为状态码。</summary>
        /// <param name="text">输入文本，必须恰好三个 ASCII 数字。</param>
        /// <param name="status">成功时写入状态码。</param>
        /// <returns>解析成功返回 true；长度不符或含非数字返回 false。</returns>
        [[nodiscard]] static bool TryParseCode(StringView text,
                                                 UInt16& status) noexcept
        {
            if (text.Length() != 3) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
            }
            status = static_cast<UInt16>((text[0] - '0') * 100 +
                                          (text[1] - '0') * 10 +
                                          (text[2] - '0'));
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/Ipv4Parse.h ----
// ============================================================================
//  ASL/Net/Ipv4Parse.h
//  IPv4 点分十进制严格解析与快速格式化：单遍三段计数 + 主机序 UInt32
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  路由表、日志与配置热路径里每秒要解析/输出大量 IPv4 地址。先用
//  String::Split 再逐个解析会为每个地址分配多次；本文件单遍扫描最多
//  3 位数字一段，直接累加为 32 位主机序整数，非法字符/超范围/非法前导零
//  立即失败且不改输出；格式化逆过程同样不经 snprintf，按 4 段直接写缓冲。
// ============================================================================


namespace ASL::Net
{
    /// <summary>IPv4 文本地址解析与格式化工具。</summary>
    class Ipv4Parse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv4Parse() = delete;

        /// <summary>解析严格点分十进制 IPv4 地址。</summary>
        /// <param name="text">形如 "192.168.0.1" 的文本。</param>
        /// <param name="address">成功时写入主机序 UInt32（高字节为第一段），失败保持不变。</param>
        /// <returns>恰好 4 段且每段 0..255、无前导零（单个 0 除外）、无空白返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32& address) noexcept
        {
            UInt32 result = 0;
            SizeType pos = 0;
            const SizeType length = text.Length();
            for (int part = 0; part < 4; ++part)
            {
                if (pos >= length) { return false; }
                const SizeType start = pos;
                UInt32 value = 0;
                SizeType digits = 0;
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (digits == 3) { return false; }
                    value = value * 10u + static_cast<UInt32>(text[pos] - '0');
                    ++pos;
                    ++digits;
                }
                if (digits == 0 || value > 255u) { return false; }
                if (digits > 1 && text[start] == '0') { return false; }
                result = (result << 8) | value;
                if (part < 3)
                {
                    if (pos >= length || text[pos] != '.') { return false; }
                    ++pos;
                }
            }
            if (pos != length) { return false; }
            address = result;
            return true;
        }

        /// <summary>检查文本是否为合法严格 IPv4 地址。</summary>
        /// <param name="text">待检查文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt32 ignored = 0;
            return Parse(text, ignored);
        }

        /// <summary>把主机序 UInt32 地址格式化为点分十进制。</summary>
        /// <param name="address">高字节为第 1 段的 32 位地址。</param>
        /// <returns>点分十进制文本，无多余前导零。</returns>
        [[nodiscard]] static String Format(UInt32 address)
        {
            String output;
            output.Reserve(15);
            for (int part = 3; part >= 0; --part)
            {
                const UInt32 value = (address >> (part * 8)) & 0xFFu;
                if (value == 0)
                {
                    output.PushBack('0');
                }
                else if (value < 10)
                {
                    output.PushBack(static_cast<char>('0' + value));
                }
                else if (value < 100)
                {
                    output.PushBack(static_cast<char>('0' + value / 10));
                    output.PushBack(static_cast<char>('0' + value % 10));
                }
                else
                {
                    output.PushBack(static_cast<char>('0' + value / 100));
                    output.PushBack(static_cast<char>('0' + (value / 10) % 10));
                    output.PushBack(static_cast<char>('0' + value % 10));
                }
                if (part != 0) { output.PushBack('.'); }
            }
            return output;
        }

        /// <summary>把点分十进制文本追加到目标字符串（先校验，失败不改目标）。</summary>
        /// <param name="text">IPv4 文本。</param>
        /// <param name="output">追加目标。</param>
        /// <returns>合法并追加成功返回 true。</returns>
        static bool AppendNormalized(StringView text, String& output)
        {
            UInt32 address = 0;
            if (!Parse(text, address)) { return false; }
            output.Append(StringView(Format(address)));
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/Ipv6Text.h ----
// ============================================================================
//  ASL/Net/Ipv6Text.h
//  IPv6 文本解析快速路径：压缩 ::、IPv4 尾部映射与 128 位前缀比较
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  网络配置、访问日志与 ACL 需要把 2001:db8::1、::ffff:192.0.2.1 等文本
//  转成 16 字节地址。通用 inet_pton 依赖平台且调用频繁；本文件在单遍
//  扫描中解析十六进制分组、记录 :: 压缩位置并支持 IPv4 嵌入尾部，所有
//  校验通过后才写入输出，失败不污染调用方缓冲，另提供前缀位比较。
// ============================================================================


namespace ASL::Net
{
    /// <summary>IPv6 文本解析与前缀比较工具。</summary>
    class Ipv6Text final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv6Text() = delete;

        /// <summary>把 IPv6 文本解析为 16 字节大端地址。</summary>
        /// <param name="text">IPv6 文本，支持 :: 压缩与内嵌 IPv4 尾部。</param>
        /// <param name="output">长度至少 16 字节的输出缓冲，失败时保持不变。</param>
        /// <returns>解析成功返回 true；格式非法返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt8* output) noexcept
        {
            if (output == nullptr || text.IsEmpty()) { return false; }
            const SizeType length = text.Length();
            UInt16 groups[8] = {};
            SizeType groupCount = 0;
            bool compressed = false;
            SizeType compressedIndex = 0;
            SizeType pos = 0;
            if (text[0] == ':')
            {
                if (length < 2 || text[1] != ':') { return false; }
                compressed = true;
                compressedIndex = 0;
                pos = 2;
            }
            while (pos < length)
            {
                if (groupCount >= 8) { return false; }
                const SizeType start = pos;
                UInt32 value = 0;
                SizeType digits = 0;
                while (pos < length)
                {
                    const int digit = HexValue(text[pos]);
                    if (digit < 0) { break; }
                    value = (value << 4) | static_cast<UInt32>(digit);
                    ++digits;
                    ++pos;
                    if (digits > 4) { return false; }
                }
                if (pos < length && text[pos] == '.')
                {
                    if (digits == 0 || groupCount + 2 > 8) { return false; }
                    UInt16 high = 0;
                    UInt16 low = 0;
                    if (!ParseIpv4Tail(text, start, high, low)) { return false; }
                    groups[groupCount++] = high;
                    groups[groupCount++] = low;
                    pos = length;
                    break;
                }
                if (digits == 0) { return false; }
                groups[groupCount++] = static_cast<UInt16>(value);
                if (pos == length) { break; }
                if (text[pos] != ':') { return false; }
                ++pos;
                if (pos < length && text[pos] == ':')
                {
                    if (compressed) { return false; }
                    compressed = true;
                    compressedIndex = groupCount;
                    ++pos;
                    if (pos == length) { break; }
                }
                else if (pos == length)
                {
                    return false;
                }
            }
            if (compressed)
            {
                const SizeType zeros = 8 - groupCount;
                if (zeros == 0) { return false; }
                for (SizeType i = groupCount; i > compressedIndex; --i)
                {
                    groups[i - 1 + zeros] = groups[i - 1];
                }
                for (SizeType i = compressedIndex; i < compressedIndex + zeros; ++i)
                {
                    groups[i] = 0;
                }
                groupCount = 8;
            }
            else if (groupCount != 8)
            {
                return false;
            }
            for (SizeType i = 0; i < 8; ++i)
            {
                output[i * 2] = static_cast<UInt8>(groups[i] >> 8);
                output[i * 2 + 1] = static_cast<UInt8>(groups[i] & 0xFFu);
            }
            return true;
        }

        /// <summary>判断文本是否为合法 IPv6 地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt8 address[16] = {};
            return Parse(text, address);
        }

        /// <summary>比较两个 128 位地址的前 bits 位是否相同。</summary>
        /// <param name="left">左地址 16 字节。</param>
        /// <param name="right">右地址 16 字节。</param>
        /// <param name="bits">比较的前缀位数，超过 128 按 128 处理。</param>
        /// <returns>前缀相同返回 true；空指针返回 false。</returns>
        [[nodiscard]] static bool PrefixEqual(const UInt8* left, const UInt8* right,
                                               UInt32 bits) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            if (bits > 128) { bits = 128; }
            const SizeType fullBytes = bits / 8;
            for (SizeType i = 0; i < fullBytes; ++i)
            {
                if (left[i] != right[i]) { return false; }
            }
            const UInt32 remaining = bits % 8;
            if (remaining != 0)
            {
                const UInt8 mask = static_cast<UInt8>(0xFFu << (8u - remaining));
                if (((left[fullBytes] ^ right[fullBytes]) & mask) != 0)
                {
                    return false;
                }
            }
            return true;
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        [[nodiscard]] static bool ParseIpv4Tail(StringView text, SizeType start,
                                                  UInt16& high,
                                                  UInt16& low) noexcept
        {
            UInt32 octets[4] = {};
            const SizeType length = text.Length();
            SizeType pos = start;
            for (SizeType index = 0; index < 4; ++index)
            {
                if (pos >= length || text[pos] < '0' || text[pos] > '9')
                {
                    return false;
                }
                UInt32 value = 0;
                SizeType digits = 0;
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    value = value * 10u + static_cast<UInt32>(text[pos] - '0');
                    ++digits;
                    ++pos;
                    if (digits > 3 || value > 255u) { return false; }
                }
                octets[index] = value;
                if (index < 3)
                {
                    if (pos >= length || text[pos] != '.') { return false; }
                    ++pos;
                }
                else if (pos != length)
                {
                    return false;
                }
            }
            high = static_cast<UInt16>((octets[0] << 8) | octets[1]);
            low = static_cast<UInt16>((octets[2] << 8) | octets[3]);
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/MediaType.h ----
// ============================================================================
//  ASL/Net/MediaType.h
//  Content-Type 媒体类型与参数解析：大小写归一、引用值反转义
// ============================================================================


namespace ASL::Net
{
    /// <summary>媒体类型（type/subtype; name=value）解析工具。</summary>
    class MediaType final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MediaType() = delete;

        /// <summary>解析媒体类型主类型与子类型（小写归一）。</summary>
        /// <param name="text">Content-Type 文本。</param>
        /// <param name="type">输出主类型（小写）；失败时为空。</param>
        /// <param name="subtype">输出子类型（小写）；失败时为空。</param>
        /// <returns>含合法 token/token 返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, String& type,
                                         String& subtype)
        {
            type.Clear();
            subtype.Clear();
            const StringView trimmed = Trim(text);
            if (trimmed.IsEmpty()) { return false; }
            SizeType end = 0;
            while (end < trimmed.Length() && trimmed[end] != ';') { ++end; }
            const StringView media = Trim(trimmed.SubString(0, end));
            SizeType slash = InvalidIndex;
            for (SizeType index = 0; index < media.Length(); ++index)
            {
                if (media[index] != '/') { continue; }
                if (slash != InvalidIndex) { return false; }
                slash = index;
            }
            if (slash == InvalidIndex || slash == 0 || slash + 1 >= media.Length())
            {
                return false;
            }
            const StringView left = media.SubString(0, slash);
            const StringView right = media.SubString(slash + 1);
            if (!IsToken(left) || !IsToken(right)) { return false; }
            AppendLower(left, type);
            AppendLower(right, subtype);
            return true;
        }

        /// <summary>提取指定参数值（参数名大小写不敏感，引用值反转义）。</summary>
        /// <param name="text">Content-Type 文本。</param>
        /// <param name="name">参数名。</param>
        /// <param name="value">输出参数值；未找到时为空。</param>
        /// <returns>找到合法参数返回 true。</returns>
        [[nodiscard]] static bool Parameter(StringView text, StringView name,
                                              String& value)
        {
            value.Clear();
            value.Reserve(name.Length());
            SizeType position = 0;
            while (position < text.Length() && text[position] != ';') { ++position; }
            if (position >= text.Length()) { return false; }
            ++position;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                while (position < text.Length() &&
                       (text[position] == ' ' || text[position] == '\t'))
                {
                    ++position;
                }
                if (position >= text.Length()) { break; }
                if (text[position] == ';')
                {
                    ++position;
                    continue;
                }
                const SizeType nameStart = position;
                while (position < text.Length() && text[position] != '=' &&
                       text[position] != ';')
                {
                    ++position;
                }
                if (position >= text.Length() || text[position] == ';')
                {
                    if (position < text.Length()) { ++position; }
                    continue;
                }
                const StringView paramName =
                    Trim(text.SubString(nameStart, position - nameStart));
                ++position;
                while (position < text.Length() &&
                       (text[position] == ' ' || text[position] == '\t'))
                {
                    ++position;
                }
                String parsed;
                if (position < text.Length() && text[position] == '"')
                {
                    ++position;
                    bool closed = false;
                    while (position < text.Length())
                    {
                        const char ch = text[position++];
                        if (ch == '"')
                        {
                            closed = true;
                            break;
                        }
                        if (ch == '\\' && position < text.Length())
                        {
                            parsed.PushBack(text[position++]);
                        }
                        else
                        {
                            parsed.PushBack(ch);
                        }
                    }
                    if (!closed) { return false; }
                    while (position < text.Length() && text[position] != ';')
                    {
                        ++position;
                    }
                }
                else
                {
                    const SizeType valueStart = position;
                    while (position < text.Length() && text[position] != ';')
                    {
                        ++position;
                    }
                    const StringView raw =
                        Trim(text.SubString(valueStart, position - valueStart));
                    for (SizeType index = 0; index < raw.Length(); ++index)
                    {
                        parsed.PushBack(raw[index]);
                    }
                }
                if (EqualsIgnoreCase(paramName, name))
                {
                    value = parsed;
                    return true;
                }
                if (position < text.Length() && text[position] == ';') { ++position; }
            }
            return false;
        }

    private:
        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>判断是否为 HTTP token 字符。</summary>
        /// <param name="ch">字节。</param>
        /// <returns>合法 token 字符返回 true。</returns>
        [[nodiscard]] static bool IsTokenChar(char ch) noexcept
        {
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                (ch >= '0' && ch <= '9'))
            {
                return true;
            }
            switch (ch)
            {
            case '!': case '#': case '$': case '%': case '&': case '\'': case '*':
            case '+': case '-': case '.': case '^': case '_': case '`': case '|':
            case '~':
                return true;
            default:
                return false;
            }
        }

        /// <summary>判断整个视图是否非空且全为 token 字符。</summary>
        /// <param name="text">待检查文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsToken(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (!IsTokenChar(text[index])) { return false; }
            }
            return true;
        }

        /// <summary>追加小写文本。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendLower(StringView text, String& output)
        {
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                char ch = text[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                output.PushBack(ch);
            }
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/PortRange.h ----
// ============================================================================
//  ASL/Net/PortRange.h
//  端口范围列表：解析 "80,443,8000-8080" 并做成员判定
// ============================================================================


namespace ASL::Net
{
    /// <summary>端口范围列表校验与成员判定（逗号分隔，支持 a-b 区间）。</summary>
    class PortRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PortRange() = delete;

        /// <summary>判断端口是否落在列表任一范围内。</summary>
        /// <param name="spec">端口范围列表，例如 "80,443,8000-8080"。</param>
        /// <param name="port">待判定端口。</param>
        /// <returns>规范合法且命中返回 true；规范非法返回 false。</returns>
        [[nodiscard]] static bool Contains(StringView spec, UInt16 port) noexcept
        {
            bool valid = false;
            const bool matched = Scan(spec, port, valid);
            return matched && valid;
        }

        /// <summary>校验端口范围列表语法。</summary>
        /// <param name="spec">端口范围列表。</param>
        /// <param name="rangeCount">可选输出：范围段数量。</param>
        /// <returns>至少一段且全部合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView spec,
                                          SizeType* rangeCount = nullptr) noexcept
        {
            if (spec.IsEmpty()) { return false; }
            SizeType count = 0;
            SizeType start = 0;
            while (start <= spec.Length())
            {
                SizeType end = start;
                while (end < spec.Length() && spec[end] != ',') { ++end; }
                UInt16 low = 0;
                UInt16 high = 0;
                if (!ParseRange(spec.SubString(start, end - start), low, high)) { return false; }
                ++count;
                if (end >= spec.Length()) { break; }
                start = end + 1;
            }
            if (rangeCount != nullptr) { *rangeCount = count; }
            return count != 0;
        }

        /// <summary>统计实际覆盖的端口数量（重叠区间会重复计数）。</summary>
        /// <param name="spec">端口范围列表。</param>
        /// <returns>各段长度之和；非法返回 0。</returns>
        [[nodiscard]] static SizeType CoveredCount(StringView spec) noexcept
        {
            if (!IsValid(spec)) { return 0; }
            SizeType total = 0;
            SizeType start = 0;
            while (start <= spec.Length())
            {
                SizeType end = start;
                while (end < spec.Length() && spec[end] != ',') { ++end; }
                UInt16 low = 0;
                UInt16 high = 0;
                if (ParseRange(spec.SubString(start, end - start), low, high))
                {
                    total += static_cast<SizeType>(high - low) + 1;
                }
                if (end >= spec.Length()) { break; }
                start = end + 1;
            }
            return total;
        }

        /// <summary>解析单个范围段 "a" 或 "a-b"。</summary>
        /// <param name="token">范围段（允许两侧 ASCII 空白）。</param>
        /// <param name="low">输出下界。</param>
        /// <param name="high">输出上界。</param>
        /// <returns>格式合法且 low &lt;= high 返回 true。</returns>
        [[nodiscard]] static bool ParseRange(StringView token, UInt16& low,
                                             UInt16& high) noexcept
        {
            SizeType start = 0;
            SizeType end = token.Length();
            while (start < end && (token[start] == ' ' || token[start] == '\t')) { ++start; }
            while (end > start && (token[end - 1] == ' ' || token[end - 1] == '\t')) { --end; }
            if (start == end) { return false; }
            SizeType dash = InvalidIndex;
            for (SizeType index = start; index < end; ++index)
            {
                if (token[index] != '-') { continue; }
                if (dash != InvalidIndex) { return false; }
                dash = index;
            }
            UInt16 first = 0;
            if (dash == InvalidIndex)
            {
                if (!ParsePort(token, start, end, first)) { return false; }
                low = first;
                high = first;
                return true;
            }
            SizeType leftEnd = dash;
            while (leftEnd > start && (token[leftEnd - 1] == ' ' || token[leftEnd - 1] == '\t'))
            {
                --leftEnd;
            }
            SizeType rightStart = dash + 1;
            while (rightStart < end && (token[rightStart] == ' ' || token[rightStart] == '\t'))
            {
                ++rightStart;
            }
            UInt16 second = 0;
            if (!ParsePort(token, start, leftEnd, first) ||
                !ParsePort(token, rightStart, end, second))
            {
                return false;
            }
            if (first > second) { return false; }
            low = first;
            high = second;
            return true;
        }

    private:
        /// <summary>扫描列表：命中任一范围时返回 true，并报告是否全部合法。</summary>
        /// <param name="spec">范围列表。</param>
        /// <param name="port">待查端口。</param>
        /// <param name="valid">输出：语法是否合法。</param>
        /// <returns>端口命中任一合法段返回 true。</returns>
        [[nodiscard]] static bool Scan(StringView spec, UInt16 port,
                                       bool& valid) noexcept
        {
            valid = false;
            if (spec.IsEmpty()) { return false; }
            bool matched = false;
            bool allValid = true;
            SizeType start = 0;
            while (start <= spec.Length())
            {
                SizeType end = start;
                while (end < spec.Length() && spec[end] != ',') { ++end; }
                UInt16 low = 0;
                UInt16 high = 0;
                if (!ParseRange(spec.SubString(start, end - start), low, high))
                {
                    allValid = false;
                }
                else if (port >= low && port <= high)
                {
                    matched = true;
                }
                if (end >= spec.Length()) { break; }
                start = end + 1;
            }
            valid = allValid;
            return matched;
        }

        /// <summary>解析十进制端口。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起点。</param>
        /// <param name="end">终点（不含）。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>非空纯数字且不超过 65535 返回 true。</returns>
        [[nodiscard]] static bool ParsePort(StringView text, SizeType start,
                                            SizeType end, UInt16& port) noexcept
        {
            if (start >= end) { return false; }
            UInt32 value = 0;
            for (SizeType index = start; index < end; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10u + static_cast<UInt32>(ch - '0');
                if (value > 65535u) { return false; }
            }
            port = static_cast<UInt16>(value);
            return true;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/QueryStringOps.h ----
// ============================================================================
//  ASL/Net/QueryStringOps.h
//  查询串解析快速路径：零分配键值视图 + 精确百分号解码预校验
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 路由、OAuth 回调与表单处理需要把 a=1&b=two 拆成键值对。先整体
//  解码再按 & 切分会破坏转义后的分隔符；本文件返回原始键值视图，交由
//  调用方按需对单键/单值解码，NextPair 跳过空段与可选前导 ?，百分号
//  解码先做完整合法性校验再写出，失败不改输出且 '+' 处理可选。
// ============================================================================


namespace ASL::Net
{
    /// <summary>URL 查询串键值遍历与百分号解码工具。</summary>
    class QueryStringOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QueryStringOps() = delete;

        /// <summary>读取下一个查询键值对。</summary>
        /// <param name="query">查询串（可含前导 ?）。</param>
        /// <param name="offset">读写字节偏移，首次传入 0。</param>
        /// <param name="key">输出等号前的原始键视图。</param>
        /// <param name="value">输出等号后的原始值视图；无等号时为空。</param>
        /// <returns>读到键值对返回 true；结束时返回 false。</returns>
        [[nodiscard]] static bool NextPair(StringView query, SizeType& offset,
                                             StringView& key,
                                             StringView& value) noexcept
        {
            key = StringView();
            value = StringView();
            const SizeType length = query.Length();
            if (length == 0) { offset = 0; return false; }
            if (offset == 0 && query[0] == '?') { ++offset; }
            SizeType pos = offset;
            while (pos < length && query[pos] == '&') { ++pos; }
            if (pos >= length)
            {
                offset = length;
                return false;
            }
            const SizeType start = pos;
            while (pos < length && query[pos] != '&') { ++pos; }
            const SizeType end = pos;
            offset = (pos < length) ? pos + 1 : length;
            SizeType equals = start;
            while (equals < end && query[equals] != '=') { ++equals; }
            if (equals == end)
            {
                key = query.SubView(start, end - start);
            }
            else
            {
                key = query.SubView(start, equals - start);
                value = query.SubView(equals + 1, end - equals - 1);
            }
            return true;
        }

        /// <summary>统计查询串中非空键值对数量。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>键值对个数。</returns>
        [[nodiscard]] static SizeType CountPairs(StringView query) noexcept
        {
            SizeType offset = 0;
            SizeType count = 0;
            StringView key;
            StringView value;
            while (NextPair(query, offset, key, value)) { ++count; }
            return count;
        }

        /// <summary>按键查找第一个匹配的原始值视图。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="wantedKey">要查找的完整键（未解码）。</param>
        /// <param name="value">找到时写入原始值视图。</param>
        /// <returns>找到返回 true；否则返回 false 且不改 value。</returns>
        [[nodiscard]] static bool Find(StringView query, StringView wantedKey,
                                         StringView& value) noexcept
        {
            SizeType offset = 0;
            StringView key;
            StringView current;
            while (NextPair(query, offset, key, current))
            {
                if (key == wantedKey)
                {
                    value = current;
                    return true;
                }
            }
            return false;
        }

        /// <summary>对单个组件做百分号解码。</summary>
        /// <param name="input">原始组件视图。</param>
        /// <param name="plusAsSpace">是否把 '+' 解码为空格。</param>
        /// <param name="output">输出字符串，先清空后写入；非法输入保持不变。</param>
        /// <returns>解码成功返回 true；存在不完整或非法 % 转义返回 false。</returns>
        [[nodiscard]] static bool PercentDecode(StringView input, bool plusAsSpace,
                                                  String& output)
        {
            const SizeType length = input.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                if (input[i] == '%')
                {
                    if (i + 2 >= length || HexValue(input[i + 1]) < 0 ||
                        HexValue(input[i + 2]) < 0)
                    {
                        return false;
                    }
                }
            }
            output.Clear();
            output.Reserve(length);
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = input[i];
                if (ch == '%')
                {
                    const int high = HexValue(input[i + 1]);
                    const int low = HexValue(input[i + 2]);
                    output.PushBack(static_cast<char>((high << 4) | low));
                    i += 2;
                }
                else if (ch == '+' && plusAsSpace)
                {
                    output.PushBack(' ');
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            return true;
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/StatusLine.h ----
// ============================================================================
//  ASL/Net/StatusLine.h
//  HTTP 状态行解析与生成：HTTP/版本、三位状态码与原因短语视图
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 客户端在读取响应头之前只需从首行拆出版本、状态码与原因短语。
//  用流提取器会构造多个临时字符串；本文件返回指向原行的零拷贝视图，
//  严格校验 HTTP/ 前缀与三位数字，另提供一次 Reserve 的状态行生成。
// ============================================================================


namespace ASL::Net
{
    /// <summary>HTTP 状态行解析与生成工具。</summary>
    class StatusLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StatusLine() = delete;

        /// <summary>判断文本是否符合 HTTP/主.次 版本格式。</summary>
        /// <param name="version">版本视图。</param>
        /// <returns>符合返回 true。</returns>
        [[nodiscard]] static bool IsHttpVersion(StringView version) noexcept
        {
            if (version.Length() < 8) { return false; }
            if (version[0] != 'H' || version[1] != 'T' || version[2] != 'T' ||
                version[3] != 'P' || version[4] != '/')
            {
                return false;
            }
            if (version[5] < '0' || version[5] > '9' || version[6] != '.' ||
                version[7] < '0' || version[7] > '9')
            {
                return false;
            }
            return version.Length() == 8;
        }

        /// <summary>解析 HTTP 状态行。</summary>
        /// <param name="line">状态行文本（不含末尾 CRLF）。</param>
        /// <param name="version">成功时写入版本视图。</param>
        /// <param name="status">成功时写入三位状态码。</param>
        /// <param name="reason">成功时写入原因短语视图，可为空。</param>
        /// <returns>格式合法返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool Parse(StringView line, StringView& version,
                                          UInt16& status,
                                          StringView& reason) noexcept
        {
            SizeType space = 0;
            while (space < line.Length() && line[space] != ' ') { ++space; }
            if (space >= line.Length()) { return false; }
            const StringView parsedVersion = line.SubView(0, space);
            if (!IsHttpVersion(parsedVersion)) { return false; }
            SizeType pos = space;
            while (pos < line.Length() && line[pos] == ' ') { ++pos; }
            if (pos + 3 > line.Length()) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (line[pos + i] < '0' || line[pos + i] > '9') { return false; }
            }
            const UInt16 parsedStatus = static_cast<UInt16>(
                (line[pos] - '0') * 100 + (line[pos + 1] - '0') * 10 +
                (line[pos + 2] - '0'));
            pos += 3;
            StringView parsedReason;
            if (pos < line.Length())
            {
                if (line[pos] != ' ') { return false; }
                while (pos < line.Length() && line[pos] == ' ') { ++pos; }
                parsedReason = line.SubView(pos);
            }
            version = parsedVersion;
            status = parsedStatus;
            reason = parsedReason;
            return true;
        }

        /// <summary>生成 HTTP 状态行。</summary>
        /// <param name="version">版本文本，如 "HTTP/1.1"。</param>
        /// <param name="status">三位状态码。</param>
        /// <param name="reason">原因短语，可为空。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Build(StringView version, UInt16 status,
                                              StringView reason, String& output)
        {
            output.Clear();
            output.Reserve(version.Length() + 5 + reason.Length());
            const SizeType versionLength = version.Length();
            for (SizeType i = 0; i < versionLength; ++i)
            {
                output.PushBack(version[i]);
            }
            output.PushBack(' ');
            output.PushBack(static_cast<char>('0' + (status / 100) % 10));
            output.PushBack(static_cast<char>('0' + (status / 10) % 10));
            output.PushBack(static_cast<char>('0' + status % 10));
            if (!reason.IsEmpty())
            {
                output.PushBack(' ');
                const SizeType reasonLength = reason.Length();
                for (SizeType i = 0; i < reasonLength; ++i)
                {
                    output.PushBack(reason[i]);
                }
            }
            return output.Length();
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/UrlCodec.h ----
// ============================================================================
//  ASL/Net/UrlCodec.h
//  URL 百分号编解码快速路径：256 项安全位图 + 大写十六进制表 + 批量写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  构造查询串、路径段与表单正文时需要逐字节判断是否属于 RFC 3986 的
//  unreserved 集合。逐字符范围判断比较分支多；本文件以 256 项位图一次
//  判定可直写字节，其余字节查表写 %XX，并支持表单空格 '+' 与保留 '/' 的
//  路径编码。解码对非法 % 序列返回 false 且不修改输出。
// ============================================================================


namespace ASL::Net
{
    /// <summary>URL 百分号编解码器。</summary>
    class UrlCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlCodec() = delete;

        /// <summary>返回 256 项安全字节位图（unreserved 字符置 1）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* SafeTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    for (char c = 'a'; c <= 'z'; ++c) { values[static_cast<unsigned char>(c)] = 1; }
                    for (char c = 'A'; c <= 'Z'; ++c) { values[static_cast<unsigned char>(c)] = 1; }
                    for (char c = '0'; c <= '9'; ++c) { values[static_cast<unsigned char>(c)] = 1; }
                    values['-'] = 1; values['_'] = 1; values['.'] = 1; values['~'] = 1;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>执行百分号编码。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="spaceAsPlus">true 时空格编码为 '+'（application/x-www-form-urlencoded）。</param>
        /// <param name="keepSlash">true 时保留 '/' 不编码（路径整体编码）。</param>
        /// <returns>编码后的文本。</returns>
        [[nodiscard]] static String Encode(StringView text, bool spaceAsPlus = false,
                                            bool keepSlash = false)
        {
            String output;
            AppendEncoded(text, output, spaceAsPlus, keepSlash);
            return output;
        }

        /// <summary>把百分号编码结果追加到目标字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="spaceAsPlus">空格是否编码为 '+'。</param>
        /// <param name="keepSlash">是否保留 '/'。</param>
        static void AppendEncoded(StringView text, String& output,
                                   bool spaceAsPlus = false, bool keepSlash = false)
        {
            if (text.IsEmpty()) { return; }
            const UInt8* table = SafeTable();
            output.Reserve(output.Length() + text.Length() * 3);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char value = static_cast<unsigned char>(text[i]);
                if (table[value] != 0 ||
                    (keepSlash && value == static_cast<unsigned char>('/')))
                {
                    output.PushBack(static_cast<char>(value));
                    continue;
                }
                if (spaceAsPlus && value == static_cast<unsigned char>(' '))
                {
                    output.PushBack('+');
                    continue;
                }
                static const char digits[] = "0123456789ABCDEF";
                output.PushBack('%');
                output.PushBack(digits[value >> 4]);
                output.PushBack(digits[value & 0x0Fu]);
            }
        }

        /// <summary>解码百分号编码文本到目标（失败时目标保持不变）。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="plusAsSpace">true 时 '+' 还原为空格。</param>
        /// <returns>全部 % 后均为两个十六进制字符返回 true，否则 false 且不追加。</returns>
        static bool DecodeInto(StringView text, String& output,
                                bool plusAsSpace = false)
        {
            String decoded;
            decoded.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '%')
                {
                    if (i + 2 >= text.Length()) { return false; }
                    const int high = HexValue(text[i + 1]);
                    const int low = HexValue(text[i + 2]);
                    if (high < 0 || low < 0) { return false; }
                    decoded.PushBack(static_cast<char>((high << 4) | low));
                    i += 2;
                }
                else if (plusAsSpace && ch == '+')
                {
                    decoded.PushBack(' ');
                }
                else
                {
                    decoded.PushBack(ch);
                }
            }
            output.Append(StringView(decoded));
            return true;
        }

        /// <summary>解码百分号编码文本；失败返回空串。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="plusAsSpace">'+' 是否还原为空格。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static String DecodeOrEmpty(StringView text,
                                                   bool plusAsSpace = false)
        {
            String output;
            return DecodeInto(text, output, plusAsSpace) ? output : String();
        }

    private:
        static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/UrlPathJoin.h ----
// ============================================================================
//  ASL/Net/UrlPathJoin.h
//  URL 路径合并与点段消除（RFC 3986 风格词法解析，不处理查询串）
// ============================================================================

#include "PacketScanPerfKernels.h"

namespace ASL::Net
{
    /// <summary>URL 路径拼接与点段（. / ..）消除。</summary>
    class UrlPathJoin final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPathJoin() = delete;

        /// <summary>消除路径中的 "." 与 ".." 段并规范斜杠。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出路径（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType RemoveDotSegments(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            const SizeType length = path.Length();
            if (length == 0) { return 0; }
            const bool leadingSlash = path[0] == '/';
            Collections::List<StringView> segments;
            SizeType position = 0;
            while (position < length)
            {
                while (position < length && path[position] == '/') { ++position; }
                if (position >= length) { break; }
                SizeType end = position;
                while (end < length && path[end] != '/') { ++end; }
                const StringView segment = path.SubString(position, end - position);
                if (segment == StringView("."))
                {
                    // 当前目录段直接丢弃
                }
                else if (segment == StringView(".."))
                {
                    if (!segments.IsEmpty() &&
                        segments[segments.Count() - 1] != StringView(".."))
                    {
                        segments.RemoveAt(segments.Count() - 1);
                    }
                    else if (!leadingSlash)
                    {
                        segments.PushBack(segment);
                    }
                }
                else
                {
                    segments.PushBack(segment);
                }
                position = end;
            }
            bool trailingSlash = path[length - 1] == '/';
            if (length >= 2 && path[length - 2] == '/' && path[length - 1] == '.')
            {
                trailingSlash = true;
            }
            if (length >= 3 && path[length - 3] == '/' &&
                path[length - 2] == '.' && path[length - 1] == '.')
            {
                trailingSlash = true;
            }
            if (leadingSlash) { output.PushBack('/'); }
            for (SizeType index = 0; index < segments.Count(); ++index)
            {
                if (index != 0) { output.PushBack('/'); }
                const StringView segment = segments[index];
                for (SizeType i = 0; i < segment.Length(); ++i)
                {
                    output.PushBack(segment[i]);
                }
            }
            if (trailingSlash && !output.IsEmpty() &&
                output[output.Length() - 1] != '/')
            {
                output.PushBack('/');
            }
            if (output.IsEmpty() && leadingSlash) { output.PushBack('/'); }
            return output.Length();
        }

        /// <summary>按相对引用解析路径（忽略引用的查询串与片段）。</summary>
        /// <param name="basePath">基础路径（目录或文件路径）。</param>
        /// <param name="reference">相对/绝对路径引用。</param>
        /// <param name="output">解析结果（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Resolve(StringView basePath, StringView reference,
                                String& output)
        {
            output.Clear();
            SizeType referenceEnd = reference.Length();
            const SizeType referenceLength = reference.Length();
            for (SizeType index = 0; index < referenceLength; ++index)
            {
                if (reference[index] == '?' || reference[index] == '#')
                {
                    referenceEnd = index;
                    break;
                }
            }
            const StringView path = reference.SubString(0, referenceEnd);
            if (path.IsEmpty())
            {
                return RemoveDotSegments(basePath, output);
            }
            if (path[0] == '/')
            {
                return RemoveDotSegments(path, output);
            }
            SizeType lastSlash = InvalidIndex;
            const SizeType basePathLength = basePath.Length();
            for (SizeType index = 0; index < basePathLength; ++index)
            {
                if (basePath[index] == '/') { lastSlash = index; }
            }
            String merged;
            if (lastSlash != InvalidIndex)
            {
                merged.Append(basePath.SubString(0, lastSlash + 1));
            }
            merged.Append(path);
            return RemoveDotSegments(StringView(merged), output);
        }
    };
}  // namespace ASL::Net

// ---- 合并自 Net/HttpDateParseFast.h（已移除 Fast 后缀）----
namespace ASL::Net
{
    /// <summary>HTTP 日期（RFC 7231 IMF-fixdate）的定长解析。</summary>
    /// <remarks>
    /// 格式固定为 "Sun, 06 Nov 1994 08:49:37 GMT"，因此按位置取字段，
    /// 不做分词、不分配；月份走 12 项名称表，数字字段做范围校验。
    /// </remarks>
    struct HttpDateTime
    {
        /// <summary>年（如 1994）。</summary>
        Int32 Year = 0;
        /// <summary>月（1-12）。</summary>
        Int32 Month = 0;
        /// <summary>日（1-31）。</summary>
        Int32 Day = 0;
        /// <summary>时（0-23）。</summary>
        Int32 Hour = 0;
        /// <summary>分（0-59）。</summary>
        Int32 Minute = 0;
        /// <summary>秒（0-60，允许闰秒）。</summary>
        Int32 Second = 0;
    };

    /// <summary>HTTP 日期解析器。</summary>
    class HttpDateParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpDateParse() = delete;
        /// <summary>解析 IMF-fixdate。</summary>
        /// <param name="text">日期文本（29 字节）。</param>
        /// <param name="value">输出时间。</param>
        /// <returns>格式与取值合法返回 true。</returns>
        static bool Parse(StringView text, HttpDateTime& value)
        {
            value = HttpDateTime();
            if (text.Length() < 29) { return false; }
            const char* data = text.Data();
            for (SizeType i = 0; i < 3; ++i)
            {
                const char ch = data[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))) { return false; }
            }
            if (data[3] != ',' || data[4] != ' ') { return false; }
            Int32 day = 0;
            if (!ReadFixed(data + 5, 2, day)) { return false; }
            if (data[7] != ' ') { return false; }
            const Int32 month = MonthOf(data + 8);
            if (month == 0 || data[11] != ' ') { return false; }
            Int32 year = 0;
            if (!ReadFixed(data + 12, 4, year)) { return false; }
            if (data[16] != ' ') { return false; }
            Int32 hour = 0;
            Int32 minute = 0;
            Int32 second = 0;
            if (!ReadFixed(data + 17, 2, hour) || data[19] != ':') { return false; }
            if (!ReadFixed(data + 20, 2, minute) || data[22] != ':') { return false; }
            if (!ReadFixed(data + 23, 2, second) || data[25] != ' ') { return false; }
            if (!(data[26] == 'G' && data[27] == 'M' && data[28] == 'T')) { return false; }
            if (day < 1 || day > 31 || hour > 23 || minute > 59 || second > 60) { return false; }
            value.Year = year;
            value.Month = month;
            value.Day = day;
            value.Hour = hour;
            value.Minute = minute;
            value.Second = second;
            return true;
        }
        /// <summary>判断文本是否像 HTTP 日期。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>格式匹配返回 true。</returns>
        static bool LooksLikeDate(StringView text) noexcept
        {
            HttpDateTime value;
            return Parse(text, value);
        }
    private:
        /// <summary>读取定长十进制数字。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="digits">位数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadFixed(const char* source, SizeType digits, Int32& value) noexcept
        {
            Int32 result = 0;
            for (SizeType i = 0; i < digits; ++i)
            {
                const char ch = source[i];
                if (ch < '0' || ch > '9') { return false; }
                result = result * 10 + (ch - '0');
            }
            value = result;
            return true;
        }
        /// <summary>月份名称转编号。</summary>
        /// <param name="source">三字母月份。</param>
        /// <returns>1-12；未知返回 0。</returns>
        static Int32 MonthOf(const char* source) noexcept
        {
            static const char* kNames[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                             "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
            for (Int32 month = 0; month < 12; ++month)
            {
                const char* name = kNames[month];
                if (source[0] == name[0] && source[1] == name[1] && source[2] == name[2])
                {
                    return month + 1;
                }
            }
            return 0;
        }
    };
}
#include "Ipv4SubnetInfo.h"
#include "Ipv6AddressParse.h"
#include "IpAddressClassify.h"
#include "CidrListMatch.h"
#include "PortRangeParse.h"
#include "MacAddressParse.h"
#include "SocketAddressFormat.h"
#include "SubnetMaskOps.h"
#include "UrlSchemeValidate.h"
#include "UrlPathCombine.h"
#include "UrlQueryMerge.h"
#include "UrlFragmentParse.h"
#include "UrlPercentFast.h"
#include "UrlHostLabelCheck.h"
#include "UrlAuthorityParse.h"
#include "UrlEmailParse.h"
#include "IpPrefixNormalize.h"
#include "Ipv4HostRange.h"
#include "UrlBaseResolve.h"
#include "UrlQuerySort.h"
#include "HttpHeaderBuild.h"
#include "HttpStatusReason.h"
#include "HttpAcceptParse.h"
#include "HttpCacheKey.h"
#include "HttpRetryPolicy.h"
#include "HttpRangeMerge.h"
#include "HttpMultipartBuild.h"
#include "HttpCookieBuild.h"
#include "HttpTrailerParse.h"
#include "HttpDateParseLite.h"
#include "HttpAuthChallenge.h"
#include "HttpMediaTypeParse.h"
#include "AuthBasicCodec.h"
#include "AuthBearerToken.h"
#include "TlsCipherSuite.h"
#include "TlsCertFingerprint.h"
#include "SecurityHeaderBuild.h"
#include "OriginPolicyCheck.h"
#include "TcpFrameFraming.h"
#include "LineDelimiterFraming.h"
#include "WebSocketFrameLite.h"
#include "ConnectionPoolPolicy.h"
#include "RateLimiterTokenBucket.h"
#include "RateLimiterSlidingWindow.h"
#include "CircuitBreakerState.h"
#include "LoadBalancerPick.h"
#include "DnsNameValidate.h"
#include "DnsRecordFormat.h"
#include "MqttTopicMatch.h"
#include "MqttVarintCodec.h"
#include "StunAttributeParse.h"
#include "RtpHeaderParse.h"
#include "SntpTimestamp.h"
#include "SmtpAddressParse.h"
#include "SshHostKeyFormat.h"
#include "GitSmartHttpParse.h"
#include "ProxyUrlParse.h"
#include "Socks5Handshake.h"
#include "ProxyProtocolV2.h"
#include "NetworkByteOrder.h"
