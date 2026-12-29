// ASL/Net/MacAddressParse.h
// MAC 地址解析与格式化工具
#ifndef ASL_NET_MACADDRESSPARSE_H
#define ASL_NET_MACADDRESSPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlPercentFast.h"
namespace ASL::Net
{
    /// <summary>MAC 地址解析与格式化工具。</summary>
    class MacAddressParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        MacAddressParse() = delete;

        /// <summary>解析冒号、连字符或点分格式 MAC 地址。</summary>
        /// <param name="text">MAC 地址文本。</param>
        /// <param name="mac">输出 6 字节地址。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt8 mac[6]) noexcept
        {
            UInt8 nibbles[12] = {};
            SizeType count = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                const Int32 v = UrlPercentFast::HexValue(ch);
                if (v >= 0)
                {
                    if (count >= 12) { return false; }
                    nibbles[count++] = static_cast<UInt8>(v);
                }
                else if (ch == ':' || ch == '-' || ch == '.')
                {
                    if (count == 0) { return false; }
                }
                else { return false; }
            }
            if (count != 12) { return false; }
            for (SizeType i = 0; i < 6; ++i) { mac[i] = static_cast<UInt8>((nibbles[i * 2] << 4) | nibbles[i * 2 + 1]); }
            return true;
        }

        /// <summary>将 6 字节 MAC 格式化为小写冒号分隔文本。</summary>
        /// <param name="mac">6 字节地址。</param>
        /// <returns>格式化文本。</returns>
        [[nodiscard]] static String Format(const UInt8 mac[6]) noexcept
        {
            static const char kHex[] = "0123456789abcdef";
            StringBuilder out;
            for (SizeType i = 0; i < 6; ++i)
            {
                if (i > 0) { out.Append(':'); }
                out.Append(kHex[mac[i] >> 4]);
                out.Append(kHex[mac[i] & 0xFu]);
            }
            return out.ToStringMove();
        }

        /// <summary>规范化任意受支持格式的 MAC 文本。</summary>
        /// <param name="text">输入 MAC 文本。</param>
        /// <returns>小写冒号文本；输入非法返回空串。</returns>
        [[nodiscard]] static String Normalize(StringView text) noexcept
        {
            UInt8 mac[6];
            if (!Parse(text, mac)) { return String(); }
            return Format(mac);
        }

        /// <summary>判断是否为组播 MAC（首字节最低位为 1）。</summary>
        /// <param name="mac">6 字节地址。</param>
        /// <returns>组播地址返回 true。</returns>
        [[nodiscard]] static bool IsMulticast(const UInt8 mac[6]) noexcept
        {
            return (mac[0] & 0x01u) != 0;
        }

        /// <summary>判断是否为本地管理地址（首字节次低位为 1）。</summary>
        /// <param name="mac">6 字节地址。</param>
        /// <returns>本地管理地址返回 true。</returns>
        [[nodiscard]] static bool IsLocallyAdministered(const UInt8 mac[6]) noexcept
        {
            return (mac[0] & 0x02u) != 0;
        }

    };
}
#endif  // ASL_NET_MACADDRESSPARSE_H
