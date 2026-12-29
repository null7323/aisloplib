// ASL/Net/ProxyProtocolV2.h
// PROXY protocol v2 头解析与构造工具
#ifndef ASL_NET_PROXYPROTOCOLV2_H
#define ASL_NET_PROXYPROTOCOLV2_H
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
}
#endif  // ASL_NET_PROXYPROTOCOLV2_H
