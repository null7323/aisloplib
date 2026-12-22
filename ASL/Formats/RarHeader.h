// ASL/Formats/RarHeader.h
// RAR 4 / RAR 5 签名头
#ifndef ASL_FORMATS_RARHEADER_H
#define ASL_FORMATS_RARHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>RAR 签名信息。</summary>
    struct RarSignature
    {
        /// <summary>版本号（4 或 5）。</summary>
        UInt8 Version = 0;
        /// <summary>签名长度。</summary>
        SizeType SignatureSize = 0;
        /// <summary>RAR5 起始头 CRC 是否校验通过。</summary>
        bool StartCrcValid = false;
        /// <summary>RAR4 是否带加密标记（主头 flags 位 0x0080）。</summary>
        bool EncryptedHeaders = false;
    };

    /// <summary>RAR 签名解析器。</summary>
    class RarHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RarHeader() = delete;
        /// <summary>解析 RAR 签名。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="signature">输出信息。</param>
        /// <returns>识别成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, RarSignature& signature) noexcept
        {
            signature = RarSignature();
            if (data == nullptr || count < 7) { return false; }
            if (!(data[0] == 'R' && data[1] == 'a' && data[2] == 'r' && data[3] == '!'
                  && data[4] == 0x1A && data[5] == 0x07))
            {
                return false;
            }
            if (data[6] == 0x00)
            {
                signature.Version = 4;
                signature.SignatureSize = 7;
                if (count >= 13)
                {
                    const UInt16 flags = static_cast<UInt16>(data[10] | (data[11] << 8));
                    signature.EncryptedHeaders = (flags & 0x0080u) != 0;
                }
                return true;
            }
            if (data[6] == 0x01 && count >= 8 && data[7] == 0x00)
            {
                signature.Version = 5;
                signature.SignatureSize = 8;
                if (count >= 12)
                {
                    const UInt32 stored = static_cast<UInt32>(data[8])
                        | (static_cast<UInt32>(data[9]) << 8) | (static_cast<UInt32>(data[10]) << 16)
                        | (static_cast<UInt32>(data[11]) << 24);
                    signature.StartCrcValid = stored == Crc32(data + 8, 4);
                }
                return true;
            }
            return false;
        }
    private:
        /// <summary>CRC-32（IEEE）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const Byte* data, SizeType count) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < count; ++i)
            {
                crc ^= data[i];
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }
    };
}
#endif  // ASL_FORMATS_RARHEADER_H
