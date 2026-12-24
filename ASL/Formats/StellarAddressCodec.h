// ASL/Formats/StellarAddressCodec.h
// Stellar StrKey 地址
#ifndef ASL_FORMATS_STELLARADDRESSCODEC_H
#define ASL_FORMATS_STELLARADDRESSCODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Stellar 地址字段。</summary>
    struct StellarAddressCodecInfo
    {
        /// <summary>版本字节（0x30 账户，0x90 种子，0x60 多路账户）。</summary>
        UInt8 VersionByte = 0;
        /// <summary>是否为账户公钥（版本 0x30，文本以 G 开头）。</summary>
        bool IsPublicKey = false;
        /// <summary>是否为密钥种子（版本 0x90，文本以 S 开头）。</summary>
        bool IsSeed = false;
        /// <summary>校验是否通过。</summary>
        bool IsValid = false;
    };

    /// <summary>Stellar StrKey 地址解析器。</summary>
    /// <remarks>
    /// 地址固定 56 个字符，是 35 字节内容的 RFC 4648 base32（无填充）编码：1 字节版本
    /// 加 32 字节负载，再加 2 字节小端 CRC16-XModem。CRC 覆盖前 33 字节，不匹配即
    /// 视为无效地址。
    /// </remarks>
    class StellarAddressCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StellarAddressCodec() = delete;

        /// <summary>解析地址。</summary>
        /// <param name="address">地址文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>长度、base32 字符集与 CRC 全部通过返回 true。</returns>
        static bool Parse(StringView address, StellarAddressCodecInfo& info) noexcept
        {
            info = StellarAddressCodecInfo();
            if (address.Length() != 56) { return false; }
            Byte decoded[36] = {};
            SizeType written = 0;
            if (!DecodeBase32(address, decoded, 36, written) || written != 35) { return false; }
            const UInt32 stored = static_cast<UInt32>(decoded[33])
                                | (static_cast<UInt32>(decoded[34]) << 8);
            if (Crc16XModem(decoded, 33) != stored) { return false; }
            info.VersionByte = decoded[0];
            info.IsPublicKey = decoded[0] == 0x30;
            info.IsSeed = decoded[0] == 0x90;
            info.IsValid = true;
            return true;
        }

        /// <summary>检查地址是否可用。</summary>
        /// <param name="address">地址文本。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView address) noexcept
        {
            StellarAddressCodecInfo info;
            return Parse(address, info);
        }

        /// <summary>取版本字节。</summary>
        /// <param name="address">地址文本。</param>
        /// <returns>版本字节；解析失败返回 0xFF。</returns>
        [[nodiscard]] static UInt8 VersionByte(StringView address) noexcept
        {
            StellarAddressCodecInfo info;
            return Parse(address, info) ? info.VersionByte : static_cast<UInt8>(0xFF);
        }

        /// <summary>计算 CRC16-XModem。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验值。</returns>
        [[nodiscard]] static UInt16 Crc16XModem(const Byte* data, SizeType length) noexcept
        {
            UInt32 crc = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                crc ^= static_cast<UInt32>(data[index]) << 8;
                for (SizeType bit = 0; bit < 8; ++bit)
                {
                    if ((crc & 0x8000u) != 0)
                    {
                        crc = ((crc << 1) ^ 0x1021u) & 0xFFFFu;
                    }
                    else
                    {
                        crc = (crc << 1) & 0xFFFFu;
                    }
                }
            }
            return static_cast<UInt16>(crc);
        }

    private:
        /// <summary>base32 解码，失败返回 false。</summary>
        [[nodiscard]] static bool DecodeBase32(StringView text, Byte* output, SizeType capacity,
                                               SizeType& written) noexcept
        {
            static constexpr const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
            UInt32 buffer = 0;
            SizeType bits = 0;
            written = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                int digit = -1;
                for (SizeType position = 0; position < 32; ++position)
                {
                    if (alphabet[position] == text.Data()[index])
                    {
                        digit = static_cast<int>(position);
                        break;
                    }
                }
                if (digit < 0) { return false; }
                buffer = (buffer << 5) | static_cast<UInt32>(digit);
                bits += 5;
                if (bits >= 8)
                {
                    bits -= 8;
                    if (written >= capacity) { return false; }
                    output[written++] = static_cast<Byte>((buffer >> bits) & 0xFFu);
                }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_STELLARADDRESSCODEC_H
