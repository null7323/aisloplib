// ASL/Cryptography/Crc8.h
// CRC-8/SMBus 校验
#ifndef ASL_CRYPTOGRAPHY_CRC8_H
#define ASL_CRYPTOGRAPHY_CRC8_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>CRC-8/SMBus 校验工具。</summary>
    class Crc8 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc8() = delete;
        /// <summary>计算 CRC-8/SMBus（多项式 0x07、初值 0x00）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>8 位校验值。</returns>
        [[nodiscard]] static UInt8 Compute(const UInt8* data, SizeType length)
        {
            UInt8 crc = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= data[i];
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc & 0x80u) ? static_cast<UInt8>((crc << 1) ^ 0x07u)
                                       : static_cast<UInt8>(crc << 1);
                }
            }
            return crc;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_CRC8_H
