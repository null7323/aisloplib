// ASL/Formats/MoneroAddressCodec.h
// Monero（CryptoNote）地址
#ifndef ASL_FORMATS_MONEROADDRESSCODEC_H
#define ASL_FORMATS_MONEROADDRESSCODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Monero 地址字段。</summary>
    struct MoneroAddressCodecInfo
    {
        /// <summary>网络前缀字节（18 标准、19 集成、42 子地址）。</summary>
        UInt8 NetworkPrefix = 0;
        /// <summary>是否为子地址。</summary>
        bool IsSubAddress = false;
        /// <summary>是否为集成地址。</summary>
        bool IsIntegrated = false;
        /// <summary>地址字符数（标准 95，集成 106）。</summary>
        SizeType Length = 0;
    };

    /// <summary>Monero 地址解析器。</summary>
    /// <remarks>
    /// CryptoNote 的 Base58 变体把字节流按 8 字节一块编码成 11 个字符（末块不足时更短），
    /// 前 8 字节由"网络前缀 + 花费公钥前 7 字节"组成。因此首块 11 个字符还原出的
    /// 大端整数最高字节就是网络前缀，本类据此判定地址类型，不校验 4 字节校验和。
    /// </remarks>
    class MoneroAddressCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MoneroAddressCodec() = delete;

        /// <summary>解析地址前缀与类型。</summary>
        /// <param name="address">地址文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>长度与前缀均合法返回 true。</returns>
        static bool Parse(StringView address, MoneroAddressCodecInfo& info) noexcept
        {
            info = MoneroAddressCodecInfo();
            if (address.Length() != 95 && address.Length() != 106) { return false; }
            UInt8 prefix = 0;
            if (!ReadPrefix(address, prefix)) { return false; }
            info.NetworkPrefix = prefix;
            info.IsSubAddress = prefix == 42;
            info.IsIntegrated = prefix == 19;
            info.Length = address.Length();
            return IsKnownPrefix(prefix);
        }

        /// <summary>检查地址结构是否可用。</summary>
        /// <param name="address">地址文本。</param>
        /// <returns>结构与前缀合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView address) noexcept
        {
            MoneroAddressCodecInfo info;
            return Parse(address, info);
        }

        /// <summary>判断前缀是否为主网已知前缀。</summary>
        /// <param name="prefix">网络前缀字节。</param>
        /// <returns>18、19、42 之一返回 true。</returns>
        [[nodiscard]] static bool IsKnownPrefix(UInt8 prefix) noexcept
        {
            return prefix == 18 || prefix == 19 || prefix == 42;
        }

        /// <summary>判断前缀是否为子地址前缀。</summary>
        /// <param name="prefix">网络前缀字节。</param>
        /// <returns>前缀为 42 返回 true。</returns>
        [[nodiscard]] static bool IsSubAddressPrefix(UInt8 prefix) noexcept
        {
            return prefix == 42;
        }

    private:
        /// <summary>把首块 11 个字符还原成 8 字节并取最高字节。</summary>
        [[nodiscard]] static bool ReadPrefix(StringView text, UInt8& prefix) noexcept
        {
            if (text.Length() < 11) { return false; }
            const UInt64 limit = ~static_cast<UInt64>(0);
            UInt64 value = 0;
            for (SizeType index = 0; index < 11; ++index)
            {
                const int digit = AlphabetIndex(text.Data()[index]);
                if (digit < 0) { return false; }
                if (value > (limit - static_cast<UInt64>(digit)) / 58) { return false; }
                value = value * 58 + static_cast<UInt64>(digit);
            }
            if ((value >> 56) == 0) { return false; }
            prefix = static_cast<UInt8>(value >> 56);
            return true;
        }

        /// <summary>Base58 字母表反查，非法返回 -1。</summary>
        [[nodiscard]] static int AlphabetIndex(char ch) noexcept
        {
            static constexpr const char* alphabet =
                "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";
            for (SizeType index = 0; alphabet[index] != '\0'; ++index)
            {
                if (alphabet[index] == ch) { return static_cast<int>(index); }
            }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_MONEROADDRESSCODEC_H
