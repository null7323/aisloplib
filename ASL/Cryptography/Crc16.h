// ASL/Cryptography/Crc16.h
// CRC-16/CCITT-FALSE 校验
#ifndef ASL_CRYPTOGRAPHY_CRC16_H
#define ASL_CRYPTOGRAPHY_CRC16_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>CRC-16/CCITT-FALSE 校验工具。</summary>
    class Crc16 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc16() = delete;
        /// <summary>计算 CRC-16/CCITT-FALSE（多项式 0x1021、初值 0xFFFF）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验值。</returns>
        [[nodiscard]] static UInt16 Compute(const UInt8* data, SizeType length)
        {
            UInt16 crc = 0xFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<UInt16>(static_cast<UInt16>(data[i]) << 8);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc & 0x8000u) ? static_cast<UInt16>((crc << 1) ^ 0x1021u)
                                          : static_cast<UInt16>(crc << 1);
                }
            }
            return crc;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_CRC16_H
