// ASL/Net/Ipv6AddressParse.h
// IPv6 地址解析与规范化工具
#ifndef ASL_NET_IPV6ADDRESSPARSE_H
#define ASL_NET_IPV6ADDRESSPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "Ipv4SubnetInfo.h"
#include "UrlPercentFast.h"
namespace ASL::Net
{
    /// <summary>IPv6 地址解析与规范化工具。</summary>
    class Ipv6AddressParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        Ipv6AddressParse() = delete;

        /// <summary>解析标准或双冒号压缩的 IPv6 地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <param name="groups">输出 8 个 16 位分组。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseGroups(StringView text, UInt16 groups[8]) noexcept
        {
            if (text.IsEmpty() || text.Length() > 45) { return false; }
            String normalized(text.Data(), text.Length());
            if (normalized.Contains(StringView(".")))
            {
                const SizeType lastColon = normalized.LastIndexOf(':');
                if (lastColon == InvalidIndex) { return false; }
                UInt32 ip4 = 0;
                if (!Ipv4SubnetInfo::ParseAddress(normalized.SubString(lastColon + 1), ip4)) { return false; }
                char hex[16];
                const int n = std::snprintf(hex, sizeof(hex), "%x:%x",
                                            static_cast<unsigned>(ip4 >> 16), static_cast<unsigned>(ip4 & 0xFFFFu));
                normalized = normalized.SubString(0, lastColon + 1) + String(hex, static_cast<SizeType>(n));
            }
            auto parseSide = [](StringView part, UInt16* out, SizeType& count) -> bool
            {
                count = 0;
                if (part.IsEmpty()) { return true; }
                SizeType start = 0;
                for (SizeType i = 0; i <= part.Length(); ++i)
                {
                    if (i != part.Length() && part[i] != ':') { continue; }
                    const StringView seg = part.SubView(start, i - start);
                    if (seg.IsEmpty() || seg.Length() > 4 || count >= 8) { return false; }
                    UInt32 value = 0;
                    for (SizeType k = 0; k < seg.Length(); ++k)
                    {
                        const Int32 v = UrlPercentFast::HexValue(seg[k]);
                        if (v < 0) { return false; }
                        value = value * 16 + static_cast<UInt32>(v);
                    }
                    out[count++] = static_cast<UInt16>(value);
                    start = i + 1;
                }
                return true;
            };
            const SizeType dd = normalized.IndexOf(StringView("::"));
            UInt16 left[8] = {}, right[8] = {};
            SizeType leftCount = 0, rightCount = 0;
            if (dd != InvalidIndex)
            {
                if (normalized.IndexOf(StringView("::"), dd + 2) != InvalidIndex) { return false; }
                if (!parseSide(StringView(normalized.Data(), dd), left, leftCount)) { return false; }
                if (!parseSide(StringView(normalized.Data() + dd + 2, normalized.Length() - dd - 2), right, rightCount)) { return false; }
                const SizeType zeros = 8 - leftCount - rightCount;
                if (zeros == 0) { return false; }
                for (SizeType i = 0; i < 8; ++i)
                {
                    groups[i] = i < leftCount ? left[i] : (i < leftCount + zeros ? 0 : right[i - leftCount - zeros]);
                }
                return true;
            }
            if (!parseSide(StringView(normalized.Data(), normalized.Length()), left, leftCount)) { return false; }
            if (leftCount != 8) { return false; }
            for (SizeType i = 0; i < 8; ++i) { groups[i] = left[i]; }
            return true;
        }

        /// <summary>判断 IPv6 文本是否为回环地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <returns>是回环地址返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(StringView text) noexcept
        {
            UInt16 groups[8];
            if (!ParseGroups(text, groups)) { return false; }
            for (SizeType i = 0; i < 7; ++i) { if (groups[i] != 0) { return false; } }
            return groups[7] == 1;
        }

        /// <summary>判断 IPv6 文本是否为 IPv4 映射地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <returns>形如 ::ffff:a.b.c.d 返回 true。</returns>
        [[nodiscard]] static bool IsIpv4Mapped(StringView text) noexcept
        {
            UInt16 groups[8];
            if (!ParseGroups(text, groups)) { return false; }
            for (SizeType i = 0; i < 5; ++i) { if (groups[i] != 0) { return false; } }
            return groups[5] == 0xFFFFu;
        }

        /// <summary>将 8 个 16 位分组格式化为最短压缩 IPv6 文本。</summary>
        /// <param name="groups">8 个 16 位分组。</param>
        /// <returns>压缩后的 IPv6 文本。</returns>
        [[nodiscard]] static String FormatGroups(const UInt16 groups[8]) noexcept
        {
            SizeType bestStart = 8, bestLen = 0;
            for (SizeType i = 0; i < 8;)
            {
                if (groups[i] != 0) { ++i; continue; }
                SizeType j = i;
                while (j < 8 && groups[j] == 0) { ++j; }
                if (j - i > bestLen) { bestStart = i; bestLen = j - i; }
                i = j;
            }
            StringBuilder out;
            for (SizeType i = 0; i < 8;)
            {
                if (i == bestStart && bestLen >= 2)
                {
                    out.Append(StringView("::"));
                    i += bestLen;
                    continue;
                }
                if (i > 0 && i != bestStart + bestLen) { out.Append(':'); }
                char buf[5];
                UInt32 v = groups[i];
                SizeType n = 0;
                do { buf[n++] = static_cast<char>((v & 0xFu) < 10 ? '0' + (v & 0xFu) : 'a' + (v & 0xFu) - 10); v >>= 4; } while (v != 0);
                while (n > 0) { out.Append(buf[--n]); }
                ++i;
            }
            return out.ToStringMove();
        }

        /// <summary>将 IPv6 前缀长度转换为 8 组掩码。</summary>
        /// <param name="prefix">前缀长度（0-128）。</param>
        /// <param name="mask">输出 8 组掩码。</param>
        /// <returns>前缀合法返回 true。</returns>
        [[nodiscard]] static bool PrefixToMask(Int32 prefix, UInt16 mask[8]) noexcept
        {
            if (prefix < 0 || prefix > 128) { return false; }
            for (SizeType i = 0; i < 8; ++i)
            {
                const Int32 bits = prefix - static_cast<Int32>(i) * 16;
                if (bits >= 16) { mask[i] = 0xFFFFu; }
                else if (bits <= 0) { mask[i] = 0; }
                else { mask[i] = static_cast<UInt16>(0xFFFFu << (16 - bits)); }
            }
            return true;
        }

    };
}
#endif  // ASL_NET_IPV6ADDRESSPARSE_H
