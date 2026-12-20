// ============================================================================
//  ASL/Cryptography/Crc8Fast.h
//  CRC-8/SMBUS 查表路径：多项式 0x07、初值 0x00，单字节一次查表
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单总线传感器、EEPROM 头与短报文常使用 CRC-8（多项式 0x07）。逐位
//  计算每字节需要 8 轮判断；本文件预置 256 项 UInt8 表，单字节仅一次
//  索引异或，支持任意初值与分段增量更新，便于流式校验。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_CRC8FAST_H
#define ASL_CRYPTOGRAPHY_CRC8FAST_H

#include "../Core/Types.h"

namespace ASL::Cryptography
{
    /// <summary>CRC-8（多项式 0x07）查表计算工具。</summary>
    class Crc8Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc8Fast() = delete;

        /// <summary>返回 256 项 CRC-8 表。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* Table() noexcept
        {
            struct TableData
            {
                UInt8 values[256];
                TableData()
                {
                    for (UInt32 i = 0; i < 256; ++i)
                    {
                        UInt8 crc = static_cast<UInt8>(i);
                        for (UInt32 bit = 0; bit < 8; ++bit)
                        {
                            if ((crc & 0x80u) != 0)
                            {
                                crc = static_cast<UInt8>(
                                    static_cast<UInt8>(crc << 1) ^ 0x07u);
                            }
                            else
                            {
                                crc = static_cast<UInt8>(crc << 1);
                            }
                        }
                        values[i] = crc;
                    }
                }
            };
            static const TableData table;
            return table.values;
        }

        /// <summary>在已有 CRC 状态上继续累计字节。</summary>
        /// <param name="crc">当前 CRC 状态，新计算使用 0x00。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的 CRC 状态。</returns>
        [[nodiscard]] static UInt8 Update(UInt8 crc, const UInt8* data,
                                            SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return crc; }
            const UInt8* table = Table();
            for (SizeType i = 0; i < length; ++i)
            {
                crc = table[crc ^ data[i]];
            }
            return crc;
        }

        /// <summary>使用给定初值计算字节串 CRC-8。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="initial">初始 CRC 状态。</param>
        /// <returns>CRC 结果。</returns>
        [[nodiscard]] static UInt8 ComputeWithInit(const UInt8* data,
                                                     SizeType length,
                                                     UInt8 initial) noexcept
        {
            return Update(initial, data, length);
        }

        /// <summary>以标准初值 0x00 计算字节串 CRC-8/SMBUS。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 结果；空输入返回 0。</returns>
        [[nodiscard]] static UInt8 Compute(const UInt8* data,
                                             SizeType length) noexcept
        {
            return Update(0x00u, data, length);
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_CRC8FAST_H
