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
        /// <summary>计算 CRC-16 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验值。</returns>
        [[nodiscard]] static UInt16 Compute(const UInt8* data,
                                              SizeType length) noexcept
        {
            return Update(0xFFFFu, data, length);
        }
        public:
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

        public:
        /// <summary>无分支最小值（算术选择，适合不可预测数据）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较小者。</returns>
        [[nodiscard]] static Int32 BlMin(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return right + (d & (d >> 31));
        }

        /// <summary>无分支最大值（算术选择）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较大者。</returns>
        [[nodiscard]] static Int32 BlMax(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return left - (d & (d >> 31));
        }

        /// <summary>无分支区间钳位（lower 不大于 upper）。</summary>
        /// <param name="value">待钳位值。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>钳位结果。</returns>
        [[nodiscard]] static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
        {
            return BlMin(BlMax(value, lower), upper);
        }

        /// <summary>无分支绝对值（INT32_MIN 按位返回其本身）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int32 BlAbs(Int32 value) noexcept
        {
            const Int32 mask = value >> 31; return (value ^ mask) - mask;
        }

        /// <summary>无分支符号函数：负数 -1，零 0，正数 1。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>符号值。</returns>
        [[nodiscard]] static Int32 BlSign(Int32 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

    };
}
#endif  // ASL_CRYPTOGRAPHY_CRC16_H
