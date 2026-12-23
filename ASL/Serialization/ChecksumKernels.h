// ASL/Serialization/ChecksumKernels.h
// CRC32/Adler32/Fletcher 校验内核
#ifndef ASL_SERIALIZATION_CHECKSUMKERNELS_H
#define ASL_SERIALIZATION_CHECKSUMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>CRC32/Adler32/Fletcher 校验内核工具。</summary>
    class ChecksumKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChecksumKernels() = delete;
        /// <summary>计算标准 CRC-32（IEEE 802.3，反射多项式 0xEDB88320）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Crc32(const UInt8* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= data[i];
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }
        /// <summary>计算 Adler-32 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">初始值，默认 1。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Adler32(const UInt8* data, SizeType length, UInt32 seed = 1u) noexcept
        {
            if (data == nullptr) { return seed; }
            UInt32 a = seed & 0xFFFFu;
            UInt32 b = (seed >> 16) & 0xFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                a = (a + data[i]) % 65521u;
                b = (b + a) % 65521u;
            }
            return (b << 16) | a;
        }
        /// <summary>计算 Fletcher-16 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验值。</returns>
        [[nodiscard]] static UInt16 Fletcher16(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt32 sum1 = 0, sum2 = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                sum1 = (sum1 + data[i]) % 255u;
                sum2 = (sum2 + sum1) % 255u;
            }
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }
        /// <summary>计算字节累加和（32 位回绕）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>累加和。</returns>
        [[nodiscard]] static UInt32 Sum32(const UInt8* data, SizeType length) noexcept
        {
            UInt32 total = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { total += data[i]; }
            return total;
        }
        /// <summary>计算字节异或值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>异或结果。</returns>
        [[nodiscard]] static UInt8 XorBytes(const UInt8* data, SizeType length) noexcept
        {
            UInt8 value = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { value = static_cast<UInt8>(value ^ data[i]); }
            return value;
        }
    };
}
#endif  // ASL_SERIALIZATION_CHECKSUMKERNELS_H
