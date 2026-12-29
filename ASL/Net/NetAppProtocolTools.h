// ASL/Net/NetAppProtocolTools.h
// DNS、MQTT、STUN、RTP、SMTP、代理与 PROXY 协议工具（由 14 个单类小头合并）
#ifndef ASL_NET_NETAPPPROTOCOLTOOLS_H
#define ASL_NET_NETAPPPROTOCOLTOOLS_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "NetAddressTools.h"
#include "NetUrlTools.h"
namespace ASL::Net
{
    /// <summary>DNS 域名与标签合法性工具。</summary>
    class DnsNameValidate final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        DnsNameValidate() = delete;

        /// <summary>校验 DNS 标签（1-63 字节 LDH 规则）。</summary>
        /// <param name="label">标签文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidLabel(StringView label) noexcept
        {
            return UrlHostLabelCheck::IsValidLabel(label);
        }

        /// <summary>校验完整 DNS 域名（允许结尾根点）。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidName(StringView name) noexcept
        {
            return UrlHostLabelCheck::IsValidHostname(name);
        }

        /// <summary>判断域名是否包含 punycode ACE 前缀。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>含 xn-- 标签返回 true。</returns>
        [[nodiscard]] static bool IsIdnAce(StringView name) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= name.Length(); ++i)
            {
                if (i != name.Length() && name[i] != '.') { continue; }
                const StringView label = name.SubView(start, i - start);
                if (label.Length() >= 4 && UrlSchemeValidate::EqualsAscii(label.SubView(0, 4), StringView("xn--"))) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断是否为通配符证书域名（首标签为星号）。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>以星号标签开头返回 true。</returns>
        [[nodiscard]] static bool IsWildcard(StringView name) noexcept
        {
            return !name.IsEmpty() && name[0] == '*' && (name.Length() == 1 || name[1] == '.');
        }

        /// <summary>统计域名标签数量。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>标签数。</returns>
        [[nodiscard]] static SizeType LabelCount(StringView name) noexcept
        {
            return UrlHostLabelCheck::LabelCount(name);
        }

    };

    /// <summary>DNS 资源记录文本格式化工具。</summary>
    class DnsRecordFormat final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        DnsRecordFormat() = delete;

        /// <summary>格式化 A 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="address">IPv4 地址。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>形如 name ttl IN A x.x.x.x 的记录行。</returns>
        [[nodiscard]] static String A(StringView name, UInt32 address, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN A ") + Ipv4SubnetInfo::ToText(address);
        }

        /// <summary>格式化 AAAA 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="ipv6">IPv6 文本。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>AAAA 记录行。</returns>
        [[nodiscard]] static String Aaaa(StringView name, StringView ipv6, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN AAAA ") + String(ipv6);
        }

        /// <summary>格式化 CNAME 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="target">目标域名。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>CNAME 记录行。</returns>
        [[nodiscard]] static String Cname(StringView name, StringView target, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN CNAME ") + String(target);
        }

        /// <summary>格式化 TXT 记录文本（自动加引号）。</summary>
        /// <param name="name">域名。</param>
        /// <param name="value">TXT 内容。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>TXT 记录行。</returns>
        [[nodiscard]] static String Txt(StringView name, StringView value, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN TXT \"") + String(value) + String("\"");
        }

        /// <summary>格式化 MX 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="exchange">邮件交换主机。</param>
        /// <param name="preference">优先级。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>MX 记录行。</returns>
        [[nodiscard]] static String Mx(StringView name, StringView exchange, UInt32 preference, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN MX ") + Runtime::Convert::ToString(static_cast<Int32>(preference)) +
                   String(" ") + String(exchange);
        }

    };

    /// <summary>MQTT 主题过滤与通配符匹配工具。</summary>
    class MqttTopicMatch final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        MqttTopicMatch() = delete;

        /// <summary>按 MQTT 单级 + 与多级 # 通配符匹配主题。</summary>
        /// <param name="filter">订阅过滤器。</param>
        /// <param name="topic">发布主题。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView filter, StringView topic) noexcept
        {
            SizeType f = 0, t = 0;
            SizeType starF = InvalidIndex, starT = 0;
            while (t < topic.Length())
            {
                if (f < filter.Length() && (filter[f] == '+' || filter[f] == topic[t]))
                {
                    if (filter[f] == '+')
                    {
                        while (t < topic.Length() && topic[t] != '/') { ++t; }
                    }
                    else { ++t; }
                    ++f;
                    continue;
                }
                if (f < filter.Length() && filter[f] == '#')
                {
                    return f == 0 || filter[f - 1] == '/';
                }
                if (starF != InvalidIndex)
                {
                    f = starF + 1;
                    t = ++starT;
                    continue;
                }
                return false;
            }
            while (f < filter.Length() && (filter[f] == '/' || filter[f] == '#')) { ++f; }
            return f == filter.Length();
        }

        /// <summary>校验 MQTT 订阅过滤器通配符用法。</summary>
        /// <param name="filter">过滤器文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidFilter(StringView filter) noexcept
        {
            if (filter.IsEmpty()) { return false; }
            for (SizeType i = 0; i < filter.Length(); ++i)
            {
                if (filter[i] == '+')
                {
                    if (i > 0 && filter[i - 1] != '/') { return false; }
                    if (i + 1 < filter.Length() && filter[i + 1] != '/') { return false; }
                }
                else if (filter[i] == '#')
                {
                    if (i + 1 != filter.Length()) { return false; }
                    if (i > 0 && filter[i - 1] != '/') { return false; }
                }
                else if (filter[i] == 0) { return false; }
            }
            return true;
        }

        /// <summary>校验 MQTT 发布主题（不允许通配符）。</summary>
        /// <param name="topic">主题文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidTopic(StringView topic) noexcept
        {
            if (topic.IsEmpty()) { return false; }
            for (SizeType i = 0; i < topic.Length(); ++i)
            {
                if (topic[i] == '+' || topic[i] == '#' || topic[i] == 0) { return false; }
            }
            return true;
        }

        /// <summary>统计 MQTT 主题层级数。</summary>
        /// <param name="topic">主题文本。</param>
        /// <returns>层级数量。</returns>
        [[nodiscard]] static SizeType LevelCount(StringView topic) noexcept
        {
            if (topic.IsEmpty()) { return 0; }
            SizeType count = 1;
            for (SizeType i = 0; i < topic.Length(); ++i) { if (topic[i] == '/') { ++count; } }
            return count;
        }

        /// <summary>判断是否为系统主题（以 $SYS/ 开头）。</summary>
        /// <param name="topic">主题文本。</param>
        /// <returns>系统主题返回 true。</returns>
        [[nodiscard]] static bool IsSystemTopic(StringView topic) noexcept
        {
            return topic.StartsWith(StringView("$SYS/"));
        }

    };

    /// <summary>MQTT 剩余长度变长整数编解码工具。</summary>
    class MqttVarintCodec final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        MqttVarintCodec() = delete;

        /// <summary>将 MQTT 剩余长度编码为 1-4 字节变长整数。</summary>
        /// <param name="value">剩余长度（0-268435455）。</param>
        /// <param name="out">输出 4 字节缓冲。</param>
        /// <returns>写入字节数；value 超限返回 0。</returns>
        [[nodiscard]] static SizeType Encode(UInt32 value, UInt8 out[4]) noexcept
        {
            if (value > 268435455u) { return 0; }
            SizeType n = 0;
            do
            {
                UInt8 byte = static_cast<UInt8>(value % 128u);
                value /= 128u;
                if (value != 0) { byte |= 0x80u; }
                out[n++] = byte;
            } while (value != 0);
            return n;
        }

        /// <summary>解码 MQTT 变长整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="value">输出数值。</param>
        /// <param name="consumed">输出消费字节数。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView data, UInt32& value, SizeType& consumed) noexcept
        {
            value = 0; consumed = 0;
            UInt32 multiplier = 1;
            for (SizeType i = 0; i < 4 && i < data.Length(); ++i)
            {
                const UInt8 byte = static_cast<UInt8>(data[i]);
                ++consumed;
                // 非最短编码（如 0x80 0x00）与第 4 字节续位均视为非法。
                if (i > 0 && byte == 0x00u) { return false; }
                value += static_cast<UInt32>(byte & 0x7Fu) * multiplier;
                if ((byte & 0x80u) == 0) { return true; }
                if (i == 3) { return false; }
                multiplier *= 128u;
            }
            return false;
        }

        /// <summary>计算变长整数编码所需字节数。</summary>
        /// <param name="value">剩余长度。</param>
        /// <returns>字节数；超限返回 0。</returns>
        [[nodiscard]] static SizeType EncodedSize(UInt32 value) noexcept
        {
            if (value <= 268435455u)
            {
                if (value < 128u) { return 1; }
                if (value < 16384u) { return 2; }
                if (value < 2097152u) { return 3; }
                return 4;
            }
            return 0;
        }

        /// <summary>判断是否为 MQTT 允许的最大剩余长度。</summary>
        /// <param name="value">剩余长度。</param>
        /// <returns>等于上限返回 true。</returns>
        [[nodiscard]] static bool IsMaxLength(UInt32 value) noexcept
        {
            return value == 268435455u;
        }

        /// <summary>返回 MQTT 协议规定的最大剩余长度。</summary>
        /// <returns>268435455。</returns>
        [[nodiscard]] static UInt32 MaxLength() noexcept
        {
            return 268435455u;
        }

    };

    /// <summary>STUN 属性 TLV 解析工具。</summary>
    class StunAttributeParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        StunAttributeParse() = delete;

        /// <summary>从指定偏移读取下一条 STUN 属性头。</summary>
        /// <param name="data">STUN 属性区字节。</param>
        /// <param name="offset">当前偏移。</param>
        /// <param name="type">输出属性类型。</param>
        /// <param name="length">输出属性长度。</param>
        /// <param name="valueOffset">输出属性值起始偏移。</param>
        /// <returns>存在完整属性返回 true。</returns>
        [[nodiscard]] static bool Next(StringView data, SizeType offset, UInt16& type, UInt16& length, SizeType& valueOffset) noexcept
        {
            if (offset + 4 > data.Length()) { return false; }
            type = static_cast<UInt16>((static_cast<UInt8>(data[offset]) << 8) | static_cast<UInt8>(data[offset + 1]));
            length = static_cast<UInt16>((static_cast<UInt8>(data[offset + 2]) << 8) | static_cast<UInt8>(data[offset + 3]));
            valueOffset = offset + 4;
            const SizeType padded = (static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3);
            return padded <= data.Length() - valueOffset;
        }

        /// <summary>按属性头给出的长度取属性值视图（不含填充）。</summary>
        /// <param name="data">STUN 属性区字节。</param>
        /// <param name="valueOffset">属性值起始偏移。</param>
        /// <param name="length">属性值长度。</param>
        /// <returns>属性值视图；越界返回空视图。</returns>
        [[nodiscard]] static StringView Value(StringView data, SizeType valueOffset, UInt16 length) noexcept
        {
            if (valueOffset + static_cast<SizeType>(length) > data.Length()) { return StringView(); }
            return data.SubView(valueOffset, length);
        }

        /// <summary>统计属性区内的完整属性数量。</summary>
        /// <param name="data">STUN 属性区字节。</param>
        /// <returns>属性数量。</returns>
        [[nodiscard]] static SizeType Count(StringView data) noexcept
        {
                        SizeType offset = 0, count = 0, valueOffset = 0;
                        UInt16 type = 0, length = 0;
            while (Next(data, offset, type, length, valueOffset))
            {
                offset = valueOffset + ((static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3));
                ++count;
            }
            return count;
        }

        /// <summary>判断属性类型是否为 XOR-MAPPED-ADDRESS 或 MAPPED-ADDRESS。</summary>
        /// <param name="type">属性类型。</param>
        /// <returns>地址类属性返回 true。</returns>
        [[nodiscard]] static bool IsMappedAddress(UInt16 type) noexcept
        {
            return type == 0x0001u || type == 0x0020u;
        }

        /// <summary>计算 STUN 属性 4 字节对齐后的填充长度。</summary>
        /// <param name="length">原始属性值长度。</param>
        /// <returns>对齐后长度。</returns>
        [[nodiscard]] static UInt16 PaddedLength(UInt16 length) noexcept
        {
            return static_cast<UInt16>((static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3));
        }

    };

    /// <summary>RTP 固定头解析工具。</summary>
    class RtpHeaderParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        RtpHeaderParse() = delete;

        /// <summary>解析 12 字节 RTP 固定头（含 CSRC 计数）。</summary>
        /// <param name="data">RTP 包起始字节。</param>
        /// <param name="version">输出版本号。</param>
        /// <param name="payloadType">输出负载类型。</param>
        /// <param name="sequence">输出序列号。</param>
        /// <param name="timestamp">输出时间戳。</param>
        /// <param name="ssrc">输出同步源。</param>
        /// <param name="headerSize">输出总头长。</param>
        /// <returns>头完整返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView data, UInt8& version, UInt8& payloadType, UInt16& sequence, UInt32& timestamp, UInt32& ssrc, SizeType& headerSize) noexcept
        {
            version = 0; payloadType = 0; sequence = 0; timestamp = 0; ssrc = 0; headerSize = 0;
            if (data.Length() < 12) { return false; }
            const UInt8 b0 = static_cast<UInt8>(data[0]), b1 = static_cast<UInt8>(data[1]);
            version = b0 >> 6;
            const SizeType csrcCount = b0 & 0x0Fu;
            headerSize = 12 + csrcCount * 4;
            if (data.Length() < headerSize) { return false; }
            payloadType = b1 & 0x7Fu;
            sequence = static_cast<UInt16>((static_cast<UInt8>(data[2]) << 8) | static_cast<UInt8>(data[3]));
            timestamp = 0;
            for (SizeType i = 4; i < 8; ++i) { timestamp = (timestamp << 8) | static_cast<UInt8>(data[i]); }
            ssrc = 0;
            for (SizeType i = 8; i < 12; ++i) { ssrc = (ssrc << 8) | static_cast<UInt8>(data[i]); }
            return true;
        }

        /// <summary>判断 RTP 版本号是否为 2。</summary>
        /// <param name="version">版本号。</param>
        /// <returns>版本 2 返回 true。</returns>
        [[nodiscard]] static bool IsVersion2(UInt8 version) noexcept
        {
            return version == 2;
        }

        /// <summary>从 RTP 固定头第二字节读取标记位。</summary>
        /// <param name="b1">固定头偏移 1 处字节。</param>
        /// <returns>标记位置位返回 true。</returns>
        [[nodiscard]] static bool IsMarker(UInt8 b1) noexcept
        {
            return (b1 & 0x80u) != 0;
        }

        /// <summary>计算考虑 16 位回绕的序列号增量。</summary>
        /// <param name="next">后一个序列号。</param>
        /// <param name="prev">前一个序列号。</param>
        /// <returns>无符号增量。</returns>
        [[nodiscard]] static UInt16 SequenceDelta(UInt16 next, UInt16 prev) noexcept
        {
            return static_cast<UInt16>(next - prev);
        }

        /// <summary>判断负载类型是否属于 0-34 静态保留范围。</summary>
        /// <param name="payloadType">7 位负载类型。</param>
        /// <returns>静态负载类型返回 true。</returns>
        [[nodiscard]] static bool IsPayloadTypeFixed(UInt8 payloadType) noexcept
        {
            return payloadType <= 34;
        }

    };

    /// <summary>SNTP/NTP 时间戳换算工具。</summary>
    class SntpTimestamp final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SntpTimestamp() = delete;

        /// <summary>将 Unix 秒与小数部分转换为 NTP 64 位时间戳。</summary>
        /// <param name="unixSeconds">Unix 秒。</param>
        /// <param name="fraction">小数部分（0-4294967295）。</param>
        /// <returns>NTP 64 位时间戳。</returns>
        [[nodiscard]] static UInt64 ToNtp(Int64 unixSeconds, UInt32 fraction) noexcept
        {
            return (static_cast<UInt64>(unixSeconds + 2208988800ll) << 32) | static_cast<UInt64>(fraction);
        }

        /// <summary>从 NTP 64 位时间戳提取 Unix 秒。</summary>
        /// <param name="ntp">NTP 时间戳。</param>
        /// <returns>Unix 秒。</returns>
        [[nodiscard]] static Int64 ToUnixSeconds(UInt64 ntp) noexcept
        {
            return static_cast<Int64>(ntp >> 32) - 2208988800ll;
        }

        /// <summary>提取 NTP 时间戳的小数部分。</summary>
        /// <param name="ntp">NTP 时间戳。</param>
        /// <returns>32 位小数。</returns>
        [[nodiscard]] static UInt32 FractionOf(UInt64 ntp) noexcept
        {
            return static_cast<UInt32>(ntp & 0xFFFFFFFFull);
        }

        /// <summary>将 NTP 时间戳转为双精度 Unix 秒。</summary>
        /// <param name="ntp">NTP 时间戳。</param>
        /// <returns>Unix 秒（含小数）。</returns>
        [[nodiscard]] static double ToUnixDouble(UInt64 ntp) noexcept
        {
            return static_cast<double>(ToUnixSeconds(ntp)) +
                   static_cast<double>(FractionOf(ntp)) / 4294967296.0;
        }

        /// <summary>判断 NTP stratum 是否处于合法范围。</summary>
        /// <param name="stratum">层数值。</param>
        /// <returns>0-15 返回 true。</returns>
        [[nodiscard]] static bool IsValidStratum(UInt8 stratum) noexcept
        {
            return stratum <= 15;
        }

    };

    /// <summary>SMTP 邮件地址与尖括号解析工具。</summary>
    class SmtpAddressParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SmtpAddressParse() = delete;

        /// <summary>解析 Display Name 加尖括号地址形式。</summary>
        /// <param name="text">地址文本。</param>
        /// <param name="display">输出显示名。</param>
        /// <param name="address">输出邮箱地址。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseBracketed(StringView text, String& display, String& address) noexcept
        {
            display.Clear(); address.Clear();
            const SizeType lt = text.IndexOf('<');
            if (lt == InvalidIndex) { return false; }
            const SizeType gt = text.LastIndexOf('>');
            if (gt == InvalidIndex || gt <= lt) { return false; }
            display = String(text.SubView(0, lt).Trim());
            address = String(text.SubView(lt + 1, gt - lt - 1).Trim());
            return UrlEmailParse::IsValidAddress(StringView(address.Data(), address.Length()));
        }

        /// <summary>解析 SMTP 信封路径或空尖括号路径。</summary>
        /// <param name="path">信封回拨路径。</param>
        /// <param name="address">输出邮箱地址。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParsePath(StringView path, String& address) noexcept
        {
            address.Clear();
            if (path == StringView("<>")) { return true; }
            if (path.Length() < 5 || path[0] != '<' || path[path.Length() - 1] != '>') { return false; }
            address = String(path.SubView(1, path.Length() - 2));
            return UrlEmailParse::IsValidAddress(StringView(address.Data(), address.Length()));
        }

        /// <summary>格式化为引号显示名加尖括号地址。</summary>
        /// <param name="display">显示名。</param>
        /// <param name="email">邮箱地址。</param>
        /// <returns>规范化地址文本。</returns>
        [[nodiscard]] static String FormatAddress(StringView display, StringView email) noexcept
        {
            if (display.IsEmpty()) { return String("<") + String(email) + String(">"); }
            return String("\"") + String(display) + String("\" <") + String(email) + String(">");
        }

        /// <summary>判断是否为 SMTP 空反路径（退信）。</summary>
        /// <param name="path">MAIL FROM 路径。</param>
        /// <returns>等于空尖括号对返回 true。</returns>
        [[nodiscard]] static bool IsNullReversePath(StringView path) noexcept
        {
            return path == StringView("<>");
        }

        /// <summary>统计逗号分隔地址列表中的地址数。</summary>
        /// <param name="list">地址列表文本。</param>
        /// <returns>非空条目数量。</returns>
        [[nodiscard]] static SizeType CountAddresses(StringView list) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= list.Length(); ++i)
            {
                if (i != list.Length() && list[i] != ',') { continue; }
                if (!list.SubView(start, i - start).Trim().IsEmpty()) { ++count; }
                start = i + 1;
            }
            return count;
        }

    };

    /// <summary>SSH known_hosts 条目解析工具。</summary>
    class SshHostKeyFormat final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SshHostKeyFormat() = delete;

        /// <summary>解析 known_hosts 单行（跳过注释与空行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="hosts">输出主机字段。</param>
        /// <param name="keyType">输出密钥类型。</param>
        /// <param name="base64">输出 Base64 公钥。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseLine(StringView line, String& hosts, String& keyType, String& base64) noexcept
        {
            hosts.Clear(); keyType.Clear(); base64.Clear();
            const StringView trimmed = line.Trim();
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            SizeType fields[3]; SizeType start = 0, found = 0;
            for (SizeType i = 0; i <= trimmed.Length(); ++i)
            {
                const bool sep = i == trimmed.Length() || trimmed[i] == ' ' || trimmed[i] == '\t';
                if (!sep) { continue; }
                if (i > start)
                {
                    if (found >= 3) { return false; }
                    fields[found++] = i - start;
                    if (found == 1) { hosts = String(trimmed.SubView(start, i - start)); }
                    else if (found == 2) { keyType = String(trimmed.SubView(start, i - start)); }
                    else { base64 = String(trimmed.SubView(start, i - start)); }
                }
                start = i + 1;
            }
            return found == 3 && !keyType.IsEmpty() && !base64.IsEmpty();
        }

        /// <summary>判断 known_hosts 主机字段是否为哈希形式。</summary>
        /// <param name="hosts">主机字段。</param>
        /// <returns>以竖线开头返回 true。</returns>
        [[nodiscard]] static bool IsHashedHost(StringView hosts) noexcept
        {
            return !hosts.IsEmpty() && hosts[0] == '|';
        }

        /// <summary>在逗号分隔的主机字段中查找精确匹配。</summary>
        /// <param name="hosts">主机字段。</param>
        /// <param name="host">目标主机名。</param>
        /// <returns>存在匹配返回 true。</returns>
        [[nodiscard]] static bool HostMatches(StringView hosts, StringView host) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= hosts.Length(); ++i)
            {
                if (i != hosts.Length() && hosts[i] != ',') { continue; }
                if (hosts.SubView(start, i - start) == host) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断是否为常见 SSH 公钥算法名。</summary>
        /// <param name="keyType">算法名。</param>
        /// <returns>已知算法返回 true。</returns>
        [[nodiscard]] static bool IsKnownKeyType(StringView keyType) noexcept
        {
            return keyType == StringView("ssh-ed25519") ||
                   keyType == StringView("ssh-rsa") ||
                   keyType == StringView("ecdsa-sha2-nistp256") ||
                   keyType == StringView("ecdsa-sha2-nistp384") ||
                   keyType == StringView("sk-ssh-ed25519@openssh.com");
        }

        /// <summary>格式化 known_hosts 条目。</summary>
        /// <param name="hosts">主机字段。</param>
        /// <param name="keyType">算法名。</param>
        /// <param name="base64">公钥文本。</param>
        /// <returns>单行条目。</returns>
        [[nodiscard]] static String FormatEntry(StringView hosts, StringView keyType, StringView base64) noexcept
        {
            return String(hosts) + String(" ") + String(keyType) + String(" ") + String(base64);
        }

    };

    /// <summary>Git Smart HTTP 服务路径识别工具。</summary>
    class GitSmartHttpParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        GitSmartHttpParse() = delete;

        /// <summary>判断是否为 info/refs 服务发现路径。</summary>
        /// <param name="path">请求路径。</param>
        /// <returns>是 info/refs 返回 true。</returns>
        [[nodiscard]] static bool IsInfoRefs(StringView path) noexcept
        {
            return path == StringView("/info/refs") || path.EndsWith(StringView("/info/refs"));
        }

        /// <summary>判断是否为 git-upload-pack 路径。</summary>
        /// <param name="path">请求路径。</param>
        /// <returns>是上传包路径返回 true。</returns>
        [[nodiscard]] static bool IsUploadPack(StringView path) noexcept
        {
            return path.EndsWith(StringView("/git-upload-pack")) || path == StringView("/git-upload-pack");
        }

        /// <summary>判断是否为 git-receive-pack 路径。</summary>
        /// <param name="path">请求路径。</param>
        /// <returns>是接收包路径返回 true。</returns>
        [[nodiscard]] static bool IsReceivePack(StringView path) noexcept
        {
            return path.EndsWith(StringView("/git-receive-pack")) || path == StringView("/git-receive-pack");
        }

        /// <summary>从 info/refs 查询串提取 service 参数。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>服务名视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView ServiceFromQuery(StringView query) noexcept
        {
            return UrlEmailParse::ExtractParam(query, StringView("service"));
        }

        /// <summary>返回 Git Smart HTTP 对应的 Content-Type。</summary>
        /// <param name="service">git-upload-pack 或 git-receive-pack。</param>
        /// <returns>Content-Type 头值。</returns>
        [[nodiscard]] static String ContentType(StringView service) noexcept
        {
            if (service == StringView("git-upload-pack")) { return String("application/x-git-upload-pack-advertisement"); }
            if (service == StringView("git-receive-pack")) { return String("application/x-git-receive-pack-advertisement"); }
            return String("application/x-git-upload-pack-request");
        }

    };

    /// <summary>代理 URL 解析与类型识别工具。</summary>
    class ProxyUrlParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ProxyUrlParse() = delete;

        /// <summary>解析 http/https/socks5/socks5h 代理 URL。</summary>
        /// <param name="url">代理 URL。</param>
        /// <param name="scheme">输出协议。</param>
        /// <param name="host">输出代理主机。</param>
        /// <param name="port">输出端口。</param>
        /// <param name="userinfo">输出认证信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView url, String& scheme, String& host, UInt16& port, String& userinfo) noexcept
        {
            scheme.Clear(); host.Clear(); userinfo.Clear(); port = 0;
            String s;
            if (!UrlSchemeValidate::ExtractScheme(url, s)) { return false; }
            if (s != String("http") && s != String("https") && s != String("socks5") && s != String("socks5h")) { return false; }
            const SizeType start = s.Length() + 3;
            if (url.Length() <= start || url.SubView(s.Length(), 3) != StringView("://")) { return false; }
            StringView auth = url.SubView(start);
            const SizeType slash = auth.IndexOf('/');
            if (slash != InvalidIndex) { auth = auth.SubView(0, slash); }
            String u, h;
            if (!UrlAuthorityParse::Split(auth, u, h, port)) { return false; }
            scheme = s;
            userinfo = u;
            host = UrlAuthorityParse::HostOnly(auth);
            if (port == 0) { port = UrlSchemeValidate::DefaultPort(StringView(s.Data(), s.Length())); }
            return port != 0 && !host.IsEmpty();
        }

        /// <summary>判断协议是否为 SOCKS5 代理。</summary>
        /// <param name="scheme">协议名。</param>
        /// <returns>socks5 或 socks5h 返回 true。</returns>
        [[nodiscard]] static bool IsSocks(StringView scheme) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(scheme, StringView("socks5")) ||
                   UrlSchemeValidate::EqualsAscii(scheme, StringView("socks5h"));
        }

        /// <summary>判断协议是否为 HTTP 代理。</summary>
        /// <param name="scheme">协议名。</param>
        /// <returns>http 或 https 返回 true。</returns>
        [[nodiscard]] static bool IsHttpProxy(StringView scheme) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(scheme, StringView("http")) ||
                   UrlSchemeValidate::EqualsAscii(scheme, StringView("https"));
        }

        /// <summary>判断代理 URL 是否携带认证信息。</summary>
        /// <param name="userinfo">用户信息文本。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool NeedsAuth(StringView userinfo) noexcept
        {
            return !userinfo.IsEmpty();
        }

        /// <summary>由组成部分构造代理 URL。</summary>
        /// <param name="scheme">协议名。</param>
        /// <param name="host">代理主机。</param>
        /// <param name="port">端口。</param>
        /// <param name="userinfo">可选认证信息。</param>
        /// <returns>代理 URL 文本。</returns>
        [[nodiscard]] static String Format(StringView scheme, StringView host, UInt16 port, StringView userinfo) noexcept
        {
            StringBuilder out;
            out.Append(scheme); out.Append(StringView("://"));
            if (!userinfo.IsEmpty()) { out.Append(userinfo); out.Append('@'); }
            out.Append(SocketAddressFormat::BracketIpv6(host));
            out.Append(':');
            out.Append(Runtime::Convert::ToString(static_cast<Int32>(port)));
            return out.ToStringMove();
        }

    };

    /// <summary>SOCKS5 握手帧编解码工具。</summary>
    class Socks5Handshake final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        Socks5Handshake() = delete;

        /// <summary>构造 SOCKS5 方法协商问候帧。</summary>
        /// <param name="methods">支持的认证方法编号列表。</param>
        /// <returns>问候帧字节串。</returns>
        [[nodiscard]] static String Greeting(const Collections::List<UInt8>& methods) noexcept
        {
            String frame;
            frame.PushBack(static_cast<char>(0x05));
            frame.PushBack(static_cast<char>(methods.Count() & 0xFFu));
            for (SizeType i = 0; i < methods.Count(); ++i) { frame.PushBack(static_cast<char>(methods[i])); }
            return frame;
        }

        /// <summary>解析服务端方法选择响应。</summary>
        /// <param name="frame">响应字节。</param>
        /// <param name="method">输出选定方法。</param>
        /// <returns>响应合法返回 true。</returns>
        [[nodiscard]] static bool ParseGreetingResponse(StringView frame, UInt8& method) noexcept
        {
            method = 0xFFu;
            if (frame.Length() < 2 || static_cast<UInt8>(frame[0]) != 0x05) { return false; }
            method = static_cast<UInt8>(frame[1]);
            return method != 0xFFu;
        }

        /// <summary>构造 SOCKS5 IPv4 或域名 CONNECT 请求帧。</summary>
        /// <param name="host">目标主机（IPv4 或域名）。</param>
        /// <param name="port">目标端口。</param>
        /// <returns>CONNECT 请求字节串。</returns>
        [[nodiscard]] static String ConnectRequest(StringView host, UInt16 port) noexcept
        {
            String frame;
            frame.PushBack(static_cast<char>(0x05));
            frame.PushBack(static_cast<char>(0x01));
            frame.PushBack(static_cast<char>(0x00));
            UInt32 ip = 0;
            if (Ipv4SubnetInfo::ParseAddress(host, ip))
            {
                frame.PushBack(static_cast<char>(0x01));
                for (Int32 shift = 24; shift >= 0; shift -= 8) { frame.PushBack(static_cast<char>((ip >> shift) & 0xFFu)); }
            }
            else
            {
                if (host.IsEmpty() || host.Length() > 255) { return String(); }
                frame.PushBack(static_cast<char>(0x03));
                frame.PushBack(static_cast<char>(host.Length() & 0xFFu));
                frame.Append(host);
            }
            frame.PushBack(static_cast<char>((port >> 8) & 0xFFu));
            frame.PushBack(static_cast<char>(port & 0xFFu));
            return frame;
        }

        /// <summary>解析 SOCKS5 请求回复前 4 字节。</summary>
        /// <param name="frame">回复字节。</param>
        /// <param name="status">输出回复状态码。</param>
        /// <param name="addressType">输出绑定地址类型。</param>
        /// <returns>回复头合法返回 true。</returns>
        [[nodiscard]] static bool ParseReply(StringView frame, UInt8& status, UInt8& addressType) noexcept
        {
            status = 0xFFu; addressType = 0;
            if (frame.Length() < 4 || static_cast<UInt8>(frame[0]) != 0x05) { return false; }
            status = static_cast<UInt8>(frame[1]);
            addressType = static_cast<UInt8>(frame[3]);
            return status == 0x00;
        }

        /// <summary>返回 SOCKS5 回复状态码说明。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>说明文本。</returns>
        [[nodiscard]] static StringView StatusText(UInt8 status) noexcept
        {
            switch (status)
            {
            case 0x00: return StringView("succeeded");
            case 0x01: return StringView("general SOCKS server failure");
            case 0x02: return StringView("connection not allowed");
            case 0x03: return StringView("network unreachable");
            case 0x04: return StringView("host unreachable");
            case 0x05: return StringView("connection refused");
            case 0x07: return StringView("command not supported");
            case 0x08: return StringView("address type not supported");
            default: return StringView("unknown");
            }
        }

    };

    /// <summary>PROXY protocol v2 头解析与构造工具。</summary>
    class ProxyProtocolV2 final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ProxyProtocolV2() = delete;

        /// <summary>返回 PROXY protocol v2 固定 12 字节签名。</summary>
        /// <returns>12 字节签名文本。</returns>
        [[nodiscard]] static String Signature() noexcept
        {
            const char sig[12] = {'\r', '\n', '\r', '\n', '\0', '\r', '\n', 'Q', 'U', 'I', 'T', '\n'};
            return String(sig, 12);
        }

        /// <summary>判断接收缓冲是否以 PROXY v2 签名开头。</summary>
        /// <param name="data">接收缓冲。</param>
        /// <returns>签名匹配返回 true。</returns>
        [[nodiscard]] static bool HasSignature(StringView data) noexcept
        {
            return data.Length() >= 12 && data.SubView(0, 12) == Signature();
        }

        /// <summary>读取 v2 头的命令与地址族字节。</summary>
        /// <param name="data">至少 16 字节的 v2 头。</param>
        /// <returns>第 13 字节值；数据不足返回 0。</returns>
        [[nodiscard]] static UInt8 CommandAndFamily(StringView data) noexcept
        {
            return data.Length() >= 16 ? static_cast<UInt8>(data[12]) : 0;
        }

        /// <summary>读取 v2 头声明的地址区长度。</summary>
        /// <param name="data">至少 16 字节的 v2 头。</param>
        /// <returns>地址区字节数；数据不足返回 0。</returns>
        [[nodiscard]] static UInt16 AddressLength(StringView data) noexcept
        {
            if (data.Length() < 16) { return 0; }
            return static_cast<UInt16>((static_cast<UInt8>(data[14]) << 8) | static_cast<UInt8>(data[15]));
        }

        /// <summary>判断 PROXY v2 头是否完整到达。</summary>
        /// <param name="data">接收缓冲。</param>
        /// <returns>签名与地址区均完整返回 true。</returns>
        [[nodiscard]] static bool IsComplete(StringView data) noexcept
        {
            if (!HasSignature(data) || data.Length() < 16) { return false; }
            return data.Length() >= 16 + static_cast<SizeType>(AddressLength(data));
        }

    };

    /// <summary>SMTP 回复码与多行文本解析工具内核。</summary>
    class SmtpReplyParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SmtpReplyParse() = delete;
        /// <summary>解析单行 SMTP 回复码。</summary>
        /// <param name="line">输入行（不含换行）。</param>
        /// <param name="code">输出三位状态码。</param>
        /// <param name="finalLine">输出是否为结束行（空格分隔）。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool IsReplyLine(StringView line, UInt16& code, bool& finalLine)
        {
            if (line.Length() < 4) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (line[i] < '0' || line[i] > '9') { return false; }
            }
            code = static_cast<UInt16>((line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0'));
            finalLine = (line[3] == ' ');
            return line[3] == ' ' || line[3] == '-';
        }
        /// <summary>判断回复码是否表示成功（2xx）。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(UInt16 code) noexcept
        {
            return code >= 200 && code < 300;
        }
        /// <summary>统计多行响应中的结束回复数。</summary>
        /// <param name="text">输入响应文本。</param>
        /// <returns>结束回复数量，格式非法返回 0。</returns>
        [[nodiscard]] static SizeType CountReplies(StringView text)
        {
            SizeType count = 0, cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType end = cursor;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                SizeType trimmed = end;
                if (trimmed > cursor && text[trimmed - 1] == '\r') { --trimmed; }
                UInt16 code = 0; bool finalLine = false;
                if (!IsReplyLine(text.SubView(cursor, trimmed - cursor), code, finalLine)) { return 0; }
                if (finalLine) { ++count; }
                cursor = (end < text.Length()) ? end + 1 : end;
            }
            return count;
        }
    };
}
#endif  // ASL_NET_NETAPPPROTOCOLTOOLS_H
