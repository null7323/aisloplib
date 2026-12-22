// ASL/Formats/SevenZipHeader.h
// 7z 签名头与起始头
#ifndef ASL_FORMATS_SEVENZIPHEADER_H
#define ASL_FORMATS_SEVENZIPHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>7z 起始头信息。</summary>
    struct SevenZipHeader
    {
        /// <summary>签名是否匹配。</summary>
        bool HasSignature = false;
        /// <summary>格式主版本。</summary>
        UInt8 MajorVersion = 0;
        /// <summary>格式次版本。</summary>
        UInt8 MinorVersion = 0;
        /// <summary>起始头 CRC 是否校验通过。</summary>
        bool StartHeaderCrcValid = false;
        /// <summary>下一头相对起始头的偏移。</summary>
        UInt64 NextHeaderOffset = 0;
        /// <summary>下一头长度。</summary>
        UInt64 NextHeaderSize = 0;
        /// <summary>下一头 CRC。</summary>
        UInt32 NextHeaderCrc = 0;
    };

    /// <summary>7z 头解析器。</summary>
    class SevenZipHeaderCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SevenZipHeaderCodec() = delete;
        /// <summary>解析 32 字节签名头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出信息。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SevenZipHeader& header) noexcept
        {
            header = SevenZipHeader();
            if (data == nullptr || count < 32) { return false; }
            static const Byte kSignature[6] = {0x37, 0x7A, 0xBC, 0xAF, 0x27, 0x1C};
            for (SizeType i = 0; i < 6; ++i)
            {
                if (data[i] != kSignature[i]) { return false; }
            }
            header.HasSignature = true;
            header.MajorVersion = data[6];
            header.MinorVersion = data[7];
            const UInt32 stored = Read32(data + 8);
            header.StartHeaderCrcValid = stored == Crc32(data + 12, 20);
            header.NextHeaderOffset = Read64(data + 12);
            header.NextHeaderSize = Read64(data + 20);
            header.NextHeaderCrc = Read32(data + 28);
            return true;
        }
        /// <summary>下一头在文件中的绝对偏移。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>偏移（相对文件起始）。</returns>
        [[nodiscard]] static UInt64 NextHeaderPosition(const SevenZipHeader& header) noexcept
        {
            return 32ull + header.NextHeaderOffset;
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读 64 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            return static_cast<UInt64>(Read32(source)) | (static_cast<UInt64>(Read32(source + 4)) << 32);
        }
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
#endif  // ASL_FORMATS_SEVENZIPHEADER_H
