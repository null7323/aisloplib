// ============================================================================
//  ASL/Cryptography/Crc16Fast.h
//  CRC-16/CCITT-FALSE 查表路径：256 项 UInt16 表 + 增量 Update
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  串口协议、Modbus 变体与固件镜像常使用 CRC-16/CCITT（多项式 0x1021，
//  初值 0xFFFF，无反射无最终异或）。逐位循环每字节 8 次分支；本文件预置
//  256 项查表，单字节只需一次移位、一次异或与一次查表，支持分段输入
//  的增量 Update，最终结果与一次性 Compute 一致。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_CRC16FAST_H
#define ASL_CRYPTOGRAPHY_CRC16FAST_H

#include "../Core/Types.h"

namespace ASL::Cryptography
{
    /// <summary>CRC-16/CCITT-FALSE 查表计算工具。</summary>
    class Crc16Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc16Fast() = delete;

        /// <summary>返回 256 项 CRC-16/CCITT 表。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt16* Table() noexcept
        {
            struct TableData
            {
                UInt16 values[256];
                TableData()
                {
                    for (UInt32 i = 0; i < 256; ++i)
                    {
                        UInt16 crc = static_cast<UInt16>(i << 8);
                        for (UInt32 bit = 0; bit < 8; ++bit)
                        {
                            if ((crc & 0x8000u) != 0)
                            {
                                crc = static_cast<UInt16>((crc << 1) ^ 0x1021u);
                            }
                            else
                            {
                                crc = static_cast<UInt16>(crc << 1);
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
        /// <param name="crc">当前 CRC 状态，新计算使用 0xFFFF。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的 CRC 状态。</returns>
        [[nodiscard]] static UInt16 Update(UInt16 crc, const UInt8* data,
                                             SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return crc; }
            const UInt16* table = Table();
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt8 index = static_cast<UInt8>(
                    (crc >> 8) ^ data[i]);
                crc = static_cast<UInt16>((crc << 8) ^ table[index]);
            }
            return crc;
        }

        /// <summary>使用给定初值计算字节串 CRC。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="initial">初始 CRC 状态。</param>
        /// <returns>CRC 结果。</returns>
        [[nodiscard]] static UInt16 ComputeWithInit(const UInt8* data,
                                                      SizeType length,
                                                      UInt16 initial) noexcept
        {
            return Update(initial, data, length);
        }

        /// <summary>以标准初值 0xFFFF 计算字节串 CRC-16/CCITT-FALSE。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 结果；空输入返回 0xFFFF。</returns>
        [[nodiscard]] static UInt16 Compute(const UInt8* data,
                                              SizeType length) noexcept
        {
            return Update(0xFFFFu, data, length);
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_CRC16FAST_H
