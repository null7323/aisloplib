// ASL/Net/TlsCertFingerprint.h
// TLS 证书指纹格式化与比对工具
#ifndef ASL_NET_TLSCERTFINGERPRINT_H
#define ASL_NET_TLSCERTFINGERPRINT_H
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
    /// <summary>TLS 证书指纹格式化与比对工具。</summary>
    class TlsCertFingerprint final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        TlsCertFingerprint() = delete;

        /// <summary>将 32 字节 SHA-256 摘要格式化为冒号分隔十六进制指纹。</summary>
        /// <param name="digest">32 字节摘要。</param>
        /// <returns>大写冒号分隔指纹。</returns>
        [[nodiscard]] static String FormatSha256(const UInt8 digest[32]) noexcept
        {
            static const char kHex[] = "0123456789ABCDEF";
            StringBuilder out;
            for (SizeType i = 0; i < 32; ++i)
            {
                if (i > 0) { out.Append(':'); }
                out.Append(kHex[digest[i] >> 4]);
                out.Append(kHex[digest[i] & 0xFu]);
            }
            return out.ToStringMove();
        }

        /// <summary>将摘要格式化为 base64 证书固定值。</summary>
        /// <param name="digest">32 字节摘要。</param>
        /// <returns>Base64 文本。</returns>
        [[nodiscard]] static String FormatPinned(const UInt8 digest[32]) noexcept
        {
            String raw(reinterpret_cast<const char*>(digest), 32);
            static const char kTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            StringBuilder out;
            for (SizeType i = 0; i < 32; i += 3)
            {
                const UInt32 b0 = static_cast<unsigned char>(raw[i]);
                const UInt32 b1 = i + 1 < 32 ? static_cast<unsigned char>(raw[i + 1]) : 0;
                const UInt32 b2 = i + 2 < 32 ? static_cast<unsigned char>(raw[i + 2]) : 0;
                const UInt32 triple = (b0 << 16) | (b1 << 8) | b2;
                out.Append(kTable[(triple >> 18) & 0x3Fu]);
                out.Append(kTable[(triple >> 12) & 0x3Fu]);
                out.Append(i + 1 < 32 ? kTable[(triple >> 6) & 0x3Fu] : '=');
                out.Append(i + 2 < 32 ? kTable[triple & 0x3Fu] : '=');
            }
            return out.ToStringMove();
        }

        /// <summary>常量时间比较两个 32 字节摘要。</summary>
        /// <param name="a">左侧摘要。</param>
        /// <param name="b">右侧摘要。</param>
        /// <returns>完全相同返回 true。</returns>
        [[nodiscard]] static bool EqualsDigest(const UInt8 a[32], const UInt8 b[32]) noexcept
        {
            unsigned char diff = 0;
            for (SizeType i = 0; i < 32; ++i) { diff |= static_cast<unsigned char>(a[i] ^ b[i]); }
            return diff == 0;
        }

        /// <summary>解析冒号分隔或无分隔的十六进制指纹。</summary>
        /// <param name="text">指纹文本。</param>
        /// <param name="digest">输出 32 字节摘要。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseHex(StringView text, UInt8 digest[32]) noexcept
        {
            SizeType nibbles = 0;
            UInt8 current = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == ':') { continue; }
                const Int32 v = UrlPercentFast::HexValue(ch);
                if (v < 0) { return false; }
                current = static_cast<UInt8>((current << 4) | static_cast<UInt8>(v));
                if (nibbles % 2 == 1)
                {
                    if (nibbles / 2 >= 32) { return false; }
                    digest[nibbles / 2] = current;
                    current = 0;
                }
                ++nibbles;
            }
            return nibbles == 64;
        }

        /// <summary>比对摘要与十六进制或 Base64 固定值。</summary>
        /// <param name="digest">证书摘要。</param>
        /// <param name="pinned">固定指纹文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesPinned(const UInt8 digest[32], StringView pinned) noexcept
        {
            if (pinned.IndexOf(':') != InvalidIndex || pinned.Length() == 64)
            {
                UInt8 other[32];
                return ParseHex(pinned, other) && EqualsDigest(digest, other);
            }
            return FormatPinned(digest) == String(pinned.Data(), pinned.Length());
        }

    };
}
#endif  // ASL_NET_TLSCERTFINGERPRINT_H
