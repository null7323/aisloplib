// ASL/Cryptography/Crc8TableFast.h
// 查表 CRC-8（多项式 0x07）
#ifndef ASL_CRYPTOGRAPHY_CRC8TABLEFAST_H
#define ASL_CRYPTOGRAPHY_CRC8TABLEFAST_H
#include "../Core/Types.h"
namespace ASL::Cryptography
{
    /// <summary>CRC-8（poly 0x07，init 0x00）查表实现。</summary>
    /// <remarks>
    /// 8 位 CRC 常见于传感器总线与短报文校验；256 项表把逐位循环
    /// 压缩成一次查表与一次异或，适合逐字节流式更新。
    /// </remarks>
    class Crc8TableFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc8TableFast() = delete;
        /// <summary>多项式。</summary>
        static constexpr Byte Polynomial = 0x07u;
        /// <summary>计算 CRC。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>CRC-8 值。</returns>
        [[nodiscard]] static Byte Compute(const Byte* data, SizeType count) noexcept
        {
            return Update(0x00u, data, count);
        }
        /// <summary>在已有 CRC 上追加数据。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>更新后的 CRC。</returns>
        static Byte Update(Byte crc, const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return crc; }
            const Byte* table = Table();
            Byte value = crc;
            for (SizeType i = 0; i < count; ++i)
            {
                value = table[value ^ data[i]];
            }
            return value;
        }
        /// <summary>单字节更新。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="value">字节。</param>
        /// <returns>更新后的 CRC。</returns>
        [[nodiscard]] static Byte Step(Byte crc, Byte value) noexcept
        {
            return Table()[crc ^ value];
        }
    private:
        /// <summary>取查表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const Byte* Table() noexcept
        {
            static Byte table[256];
            static bool ready = false;
            if (!ready)
            {
                for (UInt32 i = 0; i < 256; ++i)
                {
                    Byte value = static_cast<Byte>(i);
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        value = (value & 0x80u) != 0
                            ? static_cast<Byte>((value << 1) ^ Polynomial)
                            : static_cast<Byte>(value << 1);
                    }
                    table[i] = value;
                }
                ready = true;
            }
            return table;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_CRC8TABLEFAST_H
