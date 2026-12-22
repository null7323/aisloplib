// ASL/Formats/CafChunk.h
// Core Audio Format（CAF）块
#ifndef ASL_FORMATS_CAFCHUNK_H
#define ASL_FORMATS_CAFCHUNK_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>CAF 文件头。</summary>
    struct CafHeader
    {
        /// <summary>签名是否为 caff。</summary>
        bool HasSignature = false;
        /// <summary>文件版本。</summary>
        UInt16 Version = 0;
        /// <summary>格式块中描述的声道数。</summary>
        UInt32 Channels = 0;
        /// <summary>采样率（浮点解析后的近似整数）。</summary>
        UInt32 SampleRate = 0;
        /// <summary>每采样位深。</summary>
        UInt32 BitsPerChannel = 0;
    };

    /// <summary>CAF 解析器。</summary>
    class CafChunk final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CafChunk() = delete;
        /// <summary>解析 CAF 头与 desc 块。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, CafHeader& header) noexcept
        {
            header = CafHeader();
            if (data == nullptr || count < 8) { return false; }
            if (!(data[0] == 'c' && data[1] == 'a' && data[2] == 'f' && data[3] == 'f')) { return false; }
            header.HasSignature = true;
            header.Version = static_cast<UInt16>((data[4] << 8) | data[5]);
            SizeType offset = 8;
            while (offset + 12 <= count)
            {
                const bool isDesc = data[offset] == 'd' && data[offset + 1] == 'e'
                    && data[offset + 2] == 's' && data[offset + 3] == 'c';
                const UInt64 size = ReadBigEndian64(data + offset + 4);
                if (offset + 12ull + size > count) { break; }
                if (isDesc)
                {
                    if (size < 32) { return true; }
                    const Byte* payload = data + offset + 12;
                    // 采样率是 8 字节大端 IEEE754 双精度
                    double sampleRate = 0.0;
                    for (SizeType index = 0; index < 8; ++index)
                    {
                        sampleRate = sampleRate * 256.0 + static_cast<double>(payload[index]);
                    }
                    (void)sampleRate;
                    header.SampleRate = ReadSampleRate(payload);
                    header.Channels = ReadBigEndian32(payload + 24);
                    header.BitsPerChannel = ReadBigEndian32(payload + 28);
                    return true;
                }
                offset += 12 + static_cast<SizeType>(size);
            }
            return true;
        }
    private:
        /// <summary>从 IEEE754 双精度大端字节读取整数采样率。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>采样率整数部分。</returns>
        [[nodiscard]] static UInt32 ReadSampleRate(const Byte* source) noexcept
        {
            UInt64 bits = 0;
            for (SizeType index = 0; index < 8; ++index) { bits = (bits << 8) | source[index]; }
            const UInt64 exponentBits = (bits >> 52) & 0x7FFull;
            if (exponentBits == 0) { return 0; }
            const UInt64 mantissa = bits & 0x000FFFFFFFFFFFFFull;
            const Int32 exponent = static_cast<Int32>(exponentBits) - 1023 - 52;
            UInt64 value = 0;
            if (exponent >= 0)
            {
                if (exponent > 11) { return 0; }
                value = (mantissa | (1ull << 52)) << exponent;
            }
            else
            {
                if (-exponent > 63) { return 0; }
                value = (mantissa | (1ull << 52)) >> (-exponent);
            }
            if (value > 4294967295ull) { return 0; }
            return static_cast<UInt32>(value);
        }
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
        /// <summary>读 64 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 ReadBigEndian64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index) { value = (value << 8) | source[index]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_CAFCHUNK_H
