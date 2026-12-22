// ASL/Formats/PcapngBlock.h
// pcapng 块结构
#ifndef ASL_FORMATS_PCAPNGBLOCK_H
#define ASL_FORMATS_PCAPNGBLOCK_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>pcapng 块头。</summary>
    struct PcapngBlock
    {
        /// <summary>块类型（0x0A0D0D0A 为节头块）。</summary>
        UInt32 Type = 0;
        /// <summary>块总长度（含块头与尾部长度字段）。</summary>
        UInt32 TotalLength = 0;
        /// <summary>块体长度。</summary>
        UInt32 BodyLength = 0;
        /// <summary>是否大端字节序。</summary>
        bool BigEndian = false;
    };

    /// <summary>pcapng 块解析器。</summary>
    /// <remarks>
    /// 块由"类型、总长、块体、总长"组成，且总长必须是 4 的倍数。
    /// 字节序由节头块（SHB）里的字节序魔数决定：该魔数在小端下读出为
    /// 0x1A2B3C4D。解析时把两种字节序都试一次即可判定，无需外部提示。
    /// </remarks>
    class PcapngBlockParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PcapngBlockParser() = delete;
        /// <summary>解析一个块头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="block">输出块信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PcapngBlock& block)
        {
            if (data == nullptr || length < 12) { return false; }
            PcapngBlock result;
            const bool littleTypeKnown = ReadUInt32(data, false) == 0x0A0D0D0Au;
            result.BigEndian = !littleTypeKnown && ReadUInt32(data, true) == 0x0A0D0D0Au;
            result.Type = ReadUInt32(data, result.BigEndian);
            if (!littleTypeKnown)
            {
                const UInt32 byteOrderMagic = ReadUInt32(data + 8, false);
                result.BigEndian = byteOrderMagic == 0x1A2B3C4Du ? false : true;
                result.Type = ReadUInt32(data, result.BigEndian);
            }
            result.TotalLength = ReadUInt32(data + 4, result.BigEndian);
            if (result.TotalLength < 12 || result.TotalLength > length) { return false; }
            if ((result.TotalLength & 3u) != 0) { return false; }
            result.BodyLength = result.TotalLength - 12;
            block = std::move(result);
            return true;
        }
        /// <summary>判断是否为节头块。</summary>
        /// <param name="block">块信息。</param>
        /// <returns>是节头块返回 true。</returns>
        [[nodiscard]] static bool IsSectionHeader(const PcapngBlock& block) noexcept
        {
            return block.Type == 0x0A0D0D0Au;
        }
        /// <summary>求块长度按 4 字节对齐后的值。</summary>
        /// <param name="length">原始长度。</param>
        /// <returns>对齐后的长度。</returns>
        [[nodiscard]] static UInt32 AlignLength(UInt32 length) noexcept
        {
            return (length + 3u) & ~3u;
        }
    private:
        /// <summary>读取 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="bigEndian">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data, bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                       (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
            }
            return (static_cast<UInt32>(data[3]) << 24) | (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[1]) << 8) | static_cast<UInt32>(data[0]);
        }
    };
}
#endif  // ASL_FORMATS_PCAPNGBLOCK_H
