// ASL/Net/IpPrefixKernels.h
// IPv4 前缀掩码与归属判定内核
#ifndef ASL_NET_IPPREFIXKERNELS_H
#define ASL_NET_IPPREFIXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>IPv4 前缀掩码与归属判定内核内核。</summary>
    class IpPrefixKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IpPrefixKernels() = delete;
        /// <summary>生成前缀网络掩码。</summary>
        /// <param name="prefix">前缀长度 0..32。</param>
        /// <returns>网络掩码，非法前缀返回 0。</returns>
        [[nodiscard]] static UInt32 MaskFor(UInt32 prefix) noexcept
        {
            if (prefix > 32) { return 0; }
            return (prefix == 0) ? 0u : (0xFFFFFFFFu << (32 - prefix));
        }
        /// <summary>解析 CIDR 记法为网络号与前缀长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="network">输出网络号。</param>
        /// <param name="prefix">输出前缀长度。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseCidr(StringView text, UInt32& network, UInt32& prefix) noexcept
        {
            network = 0; prefix = 0;
            SizeType slash = text.Length();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '/') { if (slash != text.Length()) { return false; } slash = i; break; }
            }
            if (slash == text.Length()) { return false; }
            UInt32 value = 0;
            SizeType parts = 0, i = 0;
            while (i < slash)
            {
                const SizeType start = i;
                UInt32 octet = 0;
                while (i < slash && text[i] != '.')
                {
                    if (text[i] < '0' || text[i] > '9') { return false; }
                    octet = octet * 10u + static_cast<UInt32>(text[i] - '0');
                    ++i;
                    if (octet > 255u || i - start > 3) { return false; }
                }
                if (i == start || ++parts > 4) { return false; }
                value = (value << 8) | octet;
                if (i < slash) { ++i; if (i == slash) { return false; } }
            }
            if (parts != 4 || slash + 1 >= text.Length()) { return false; }
            UInt32 bits = 0;
            for (SizeType k = slash + 1; k < text.Length(); ++k)
            {
                if (text[k] < '0' || text[k] > '9') { return false; }
                bits = bits * 10u + static_cast<UInt32>(text[k] - '0');
                if (bits > 32u) { return false; }
            }
            const UInt32 mask = MaskFor(bits);
            if (bits > 0 && (value & ~mask) != 0u) { return false; }
            network = value; prefix = bits;
            return true;
        }
        /// <summary>判断地址是否属于规范网络前缀。</summary>
        /// <param name="network">网络号。</param>
        /// <param name="prefix">前缀长度。</param>
        /// <param name="address">待查地址。</param>
        /// <returns>归属返回 true。</returns>
        [[nodiscard]] static bool Contains(UInt32 network, UInt32 prefix, UInt32 address) noexcept
        {
            if (prefix > 32) { return false; }
            const UInt32 mask = MaskFor(prefix);
            return (address & mask) == (network & mask);
        }
    };
}
#endif  // ASL_NET_IPPREFIXKERNELS_H
