// ASL/Formats/BitcoinAddressCodec.h
// Base58Check 比特币地址
#ifndef ASL_FORMATS_BITCOINADDRESSCODEC_H
#define ASL_FORMATS_BITCOINADDRESSCODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>比特币地址字段。</summary>
    struct BitcoinAddressCodecInfo
    {
        /// <summary>版本字节（0 主网 P2PKH，5 主网 P2SH，111/196 测试网）。</summary>
        UInt8 Version = 0;
        /// <summary>20 字节公钥或脚本哈希。</summary>
        Byte Payload[20] = {};
        /// <summary>4 字节校验和（双 SHA-256 前 4 字节，原样保留）。</summary>
        Byte Checksum[4] = {};
        /// <summary>结构是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>Base58Check 地址编解码器。</summary>
    /// <remarks>
    /// 地址解码后共 25 字节：1 字节版本号 + 20 字节哈希 + 4 字节校验和；文本首字符为
    /// '1' 时表示前导零字节，因此主网 P2PKH 地址的版本号是 0。本类不计算 SHA-256，
    /// 只校验字符集、解码长度与版本号，校验和原样交给调用方比对。
    /// </remarks>
    class BitcoinAddressCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitcoinAddressCodec() = delete;

        /// <summary>解码地址。</summary>
        /// <param name="address">Base58 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解码长度恰为 25 且版本号已知返回 true。</returns>
        static bool Parse(StringView address, BitcoinAddressCodecInfo& info) noexcept
        {
            info = BitcoinAddressCodecInfo();
            Byte decoded[32] = {};
            if (DecodeBase58(address, decoded, 32) != 25) { return false; }
            const UInt8 version = decoded[0];
            if (version != 0 && version != 5 && version != 111 && version != 196) { return false; }
            info.Version = version;
            for (SizeType index = 0; index < 20; ++index) { info.Payload[index] = decoded[1 + index]; }
            for (SizeType index = 0; index < 4; ++index) { info.Checksum[index] = decoded[21 + index]; }
            info.IsValid = true;
            return true;
        }

        /// <summary>检查地址结构是否可用。</summary>
        /// <param name="address">Base58 文本。</param>
        /// <returns>结构合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView address) noexcept
        {
            BitcoinAddressCodecInfo info;
            return Parse(address, info);
        }

        /// <summary>取地址版本字节。</summary>
        /// <param name="address">Base58 文本。</param>
        /// <returns>版本字节；解析失败返回 0xFF。</returns>
        [[nodiscard]] static UInt8 Version(StringView address) noexcept
        {
            BitcoinAddressCodecInfo info;
            return Parse(address, info) ? info.Version : static_cast<UInt8>(0xFF);
        }

    private:
        /// <summary>Base58 解码，前导 '1' 记为 0 字节；失败返回 0。</summary>
        [[nodiscard]] static SizeType DecodeBase58(StringView text, Byte* output, SizeType capacity) noexcept
        {
            SizeType zeros = 0;
            while (zeros < text.Length() && text.Data()[zeros] == '1') { ++zeros; }
            Byte buffer[64] = {};
            SizeType length = 0;
            for (SizeType index = zeros; index < text.Length(); ++index)
            {
                const int digit = AlphabetIndex(text.Data()[index]);
                if (digit < 0) { return 0; }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType position = 0; position < length; ++position)
                {
                    carry += static_cast<UInt32>(buffer[position]) * 58u;
                    buffer[position] = static_cast<Byte>(carry & 0xFF);
                    carry >>= 8;
                }
                while (carry != 0)
                {
                    if (length >= 64) { return 0; }
                    buffer[length++] = static_cast<Byte>(carry & 0xFF);
                    carry >>= 8;
                }
            }
            const SizeType total = zeros + length;
            if (total > capacity) { return 0; }
            for (SizeType index = 0; index < zeros; ++index) { output[index] = 0; }
            for (SizeType index = 0; index < length; ++index) { output[zeros + index] = buffer[length - 1 - index]; }
            return total;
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
#endif  // ASL_FORMATS_BITCOINADDRESSCODEC_H
