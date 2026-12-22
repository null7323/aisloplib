// ASL/Cryptography/Crc16CcittFast.h
// 查表 CRC-16/CCITT-FALSE
#ifndef ASL_CRYPTOGRAPHY_CRC16CCITTFAST_H
#define ASL_CRYPTOGRAPHY_CRC16CCITTFAST_H
#include "../Core/Types.h"
namespace ASL::Cryptography
{
    /// <summary>CRC-16/CCITT-FALSE（多项式 0x1021，初值 0xFFFF）。</summary>
    /// <remarks>
    /// 用 256 项查表把逐位循环摊到编译期；表在首次调用时按位生成，
    /// 之后每次更新只需一次查表与一次异或移位。
    /// </remarks>
    class Crc16CcittFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc16CcittFast() = delete;
        /// <summary>多项式。</summary>
        static constexpr UInt16 Polynomial = 0x1021u;
        /// <summary>计算 CRC。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt16 Compute(const Byte* data, SizeType count) noexcept
        {
            return Update(0xFFFFu, data, count);
        }
        /// <summary>在已有 CRC 上追加数据。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>更新后的 CRC。</returns>
        static UInt16 Update(UInt16 crc, const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return crc; }
            const UInt16* table = Table();
            UInt16 value = crc;
            for (SizeType i = 0; i < count; ++i)
            {
                value = static_cast<UInt16>((value << 8)
                                            ^ table[((value >> 8) ^ data[i]) & 0xFFu]);
            }
            return value;
        }
        /// <summary>单字节更新（供流式调用）。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="value">字节。</param>
        /// <returns>更新后的 CRC。</returns>
        [[nodiscard]] static UInt16 Step(UInt16 crc, Byte value) noexcept
        {
            const UInt16* table = Table();
            return static_cast<UInt16>((crc << 8) ^ table[((crc >> 8) ^ value) & 0xFFu]);
        }
    private:
        /// <summary>取查表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const UInt16* Table() noexcept
        {
            static UInt16 table[256];
            static bool ready = false;
            if (!ready)
            {
                for (UInt32 i = 0; i < 256; ++i)
                {
                    UInt16 value = static_cast<UInt16>(i << 8);
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        value = (value & 0x8000u) != 0
                            ? static_cast<UInt16>((value << 1) ^ Polynomial)
                            : static_cast<UInt16>(value << 1);
                    }
                    table[i] = value;
                }
                ready = true;
            }
            return table;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_CRC16CCITTFAST_H
