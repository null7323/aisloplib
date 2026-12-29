// ASL/Net/TlsCipherSuite.h
// TLS 加密套件名称解析与分类工具
#ifndef ASL_NET_TLSCIPHERSUITE_H
#define ASL_NET_TLSCIPHERSUITE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>TLS 加密套件名称解析与分类工具。</summary>
    class TlsCipherSuite final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        TlsCipherSuite() = delete;

        /// <summary>判断是否为常见 TLS 加密套件名。</summary>
        /// <param name="name">套件名，如 TLS_AES_128_GCM_SHA256。</param>
        /// <returns>已知套件返回 true。</returns>
        [[nodiscard]] static bool IsKnownSuite(StringView name) noexcept
        {
            return name == StringView("TLS_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_CHACHA20_POLY1305_SHA256") ||
                   name == StringView("TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256");
        }

        /// <summary>判断是否为 TLS 1.3 套件。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>TLS 1.3 套件返回 true。</returns>
        [[nodiscard]] static bool IsTls13Suite(StringView name) noexcept
        {
            return name == StringView("TLS_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_CHACHA20_POLY1305_SHA256");
        }

        /// <summary>判断是否使用 AEAD 认证加密模式。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>含 GCM 或 CHACHA20 返回 true。</returns>
        [[nodiscard]] static bool IsAead(StringView name) noexcept
        {
            return name.Contains(StringView("GCM")) || name.Contains(StringView("CHACHA20")) ||
                   name.Contains(StringView("CCM"));
        }

        /// <summary>从套件名推断对称密钥位数。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>128 或 256；未知返回 0。</returns>
        [[nodiscard]] static Int32 KeyBits(StringView name) noexcept
        {
            if (name.Contains(StringView("AES_256")) || name.Contains(StringView("AES256"))) { return 256; }
            if (name.Contains(StringView("AES_128")) || name.Contains(StringView("AES128")) ||
                name.Contains(StringView("CHACHA20"))) { return 128; }
            return 0;
        }

        /// <summary>判断套件是否为已不推荐的弱算法。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>含 RC4、DES、3DES、NULL 或 MD5 返回 true。</returns>
        [[nodiscard]] static bool IsWeak(StringView name) noexcept
        {
            return name.Contains(StringView("RC4")) || name.Contains(StringView("DES")) ||
                   name.Contains(StringView("NULL")) || name.Contains(StringView("MD5")) ||
                   name.Contains(StringView("EXPORT"));
        }

    };
}
#endif  // ASL_NET_TLSCIPHERSUITE_H
