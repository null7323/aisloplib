// ASL/Formats/NesRomHeader.h
// iNES 卡带头解析
#ifndef ASL_FORMATS_NESROMHEADER_H
#define ASL_FORMATS_NESROMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>iNES 卡带头解析内核。</summary>
    class NesRomHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NesRomHeader() = delete;
        /// <summary>校验 NES 魔数与长度。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 16) { return false; }
            return data[0] == 'N' && data[1] == 'E' && data[2] == 'S' && data[3] == 0x1Au;
        }
        /// <summary>解析 PRG/CHR 银行数与 mapper 编号。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="prgBanks">输出 PRG ROM 16KB 银行数。</param>
        /// <param name="chrBanks">输出 CHR ROM 8KB 银行数。</param>
        /// <param name="mapper">输出 mapper 编号。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, UInt32& prgBanks, UInt32& chrBanks, UInt8& mapper) noexcept
        {
            if (!IsValid(data, length)) { return false; }
            prgBanks = data[4];
            chrBanks = data[5];
            mapper = static_cast<UInt8>((data[6] >> 4) | (data[7] & 0xF0u));
            return true;
        }
        /// <summary>计算 PRG 与 CHR ROM 总字节数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>总字节数，头非法返回 0。</returns>
        [[nodiscard]] static UInt32 TotalRomBytes(const UInt8* data, SizeType length) noexcept
        {
            UInt32 prg = 0, chr = 0; UInt8 mapper = 0;
            if (!Parse(data, length, prg, chr, mapper)) { return 0; }
            return prg * 16384u + chr * 8192u;
        }
    };
}
#endif  // ASL_FORMATS_NESROMHEADER_H
