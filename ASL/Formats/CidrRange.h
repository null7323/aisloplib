// ASL/Formats/CidrRange.h
// IPv4 CIDR 网段
#ifndef ASL_FORMATS_CIDRRANGE_H
#define ASL_FORMATS_CIDRRANGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CIDR 网段字段。</summary>
    struct CidrRangeInfo
    {
        /// <summary>主机序网络地址（主机位已按前缀清零）。</summary>
        UInt32 Network = 0;
        /// <summary>前缀长度 0-32。</summary>
        UInt8 Prefix = 0;
        /// <summary>是否解析成功。</summary>
        bool IsValid = false;
    };

    /// <summary>IPv4 CIDR 解析器。</summary>
    /// <remarks>
    /// 文本形如 192.168.0.0/24。网络地址会按前缀掩掉主机位，
    /// 因此 192.168.0.77/24 与 192.168.0.0/24 落在同一个网段。
    /// 主机数按 RFC 3021 处理 /31 与 /32（不扣广播地址）。
    /// </remarks>
    class CidrRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CidrRange() = delete;

        /// <summary>解析 CIDR 文本。</summary>
        /// <param name="text">形如 192.168.0.0/24 的文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>地址与前缀都合法返回 true。</returns>
        static bool Parse(StringView text, CidrRangeInfo& info)
        {
            const SizeType slash = text.IndexOf('/');
            if (slash == StringView::NPos) { return false; }
            UInt32 address = 0;
            if (!TryParseIPv4(text.SubString(0, slash), address)) { return false; }
            const StringView prefixText = text.SubString(slash + 1).Trim();
            if (prefixText.IsEmpty()) { return false; }
            SizeType prefix = 0;
            for (SizeType index = 0; index < prefixText.Length(); ++index)
            {
                const char ch = prefixText.Data()[index];
                if (ch < '0' || ch > '9') { return false; }
                prefix = prefix * 10 + static_cast<SizeType>(ch - '0');
                if (prefix > 32) { return false; }
            }
            CidrRangeInfo result;
            result.Prefix = static_cast<UInt8>(prefix);
            result.Network = address & MaskOf(result.Prefix);
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>判断 IP 是否落在网段内。</summary>
        /// <param name="range">网段。</param>
        /// <param name="ip">IPv4 文本。</param>
        /// <returns>落在网段内返回 true。</returns>
        static bool Contains(const CidrRangeInfo& range, StringView ip)
        {
            UInt32 address = 0;
            if (!range.IsValid || !TryParseIPv4(ip, address)) { return false; }
            return (address & MaskOf(range.Prefix)) == range.Network;
        }

        /// <summary>可用主机数。</summary>
        /// <param name="range">网段。</param>
        /// <returns>主机数；/31 为 2、/32 为 1，无效网段返回 0。</returns>
        static UInt64 HostCount(const CidrRangeInfo& range) noexcept
        {
            if (!range.IsValid) { return 0; }
            if (range.Prefix >= 32) { return 1; }
            if (range.Prefix == 31) { return 2; }
            return (static_cast<UInt64>(1) << (32 - range.Prefix)) - 2;
        }

    private:
        /// <summary>前缀对应的主机序掩码。</summary>
        /// <param name="prefix">前缀长度。</param>
        /// <returns>掩码；前缀 0 返回 0。</returns>
        static UInt32 MaskOf(UInt8 prefix) noexcept
        {
            if (prefix == 0) { return 0; }
            return 0xFFFFFFFFu << (32 - prefix);
        }

        /// <summary>解析点分十进制 IPv4。</summary>
        /// <param name="text">文本。</param>
        /// <param name="address">输出主机序地址。</param>
        /// <returns>四段且每段不超 255 返回 true。</returns>
        static bool TryParseIPv4(StringView text, UInt32& address) noexcept
        {
            UInt32 result = 0;
            SizeType octets = 0;
            SizeType value = 0;
            bool digit = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch >= '0' && ch <= '9')
                {
                    value = value * 10 + static_cast<SizeType>(ch - '0');
                    if (value > 255) { return false; }
                    digit = true;
                    continue;
                }
                if (ch != '.' || !digit || octets >= 3) { return false; }
                result = (result << 8) | static_cast<UInt32>(value);
                ++octets;
                value = 0;
                digit = false;
            }
            if (!digit || octets != 3) { return false; }
            address = (result << 8) | static_cast<UInt32>(value);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_CIDRRANGE_H
