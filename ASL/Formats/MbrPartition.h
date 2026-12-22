// ASL/Formats/MbrPartition.h
// MBR 分区表
#ifndef ASL_FORMATS_MBRPARTITION_H
#define ASL_FORMATS_MBRPARTITION_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>MBR 分区项。</summary>
    struct MbrPartitionEntry
    {
        /// <summary>引导标志（0x80 可引导）。</summary>
        UInt8 BootFlag = 0;
        /// <summary>分区类型。</summary>
        UInt8 Type = 0;
        /// <summary>起始 LBA。</summary>
        UInt32 StartLba = 0;
        /// <summary>扇区数。</summary>
        UInt32 SectorCount = 0;

        /// <summary>是否可引导。</summary>
        /// <returns>可引导返回 true。</returns>
        [[nodiscard]] bool IsBootable() const noexcept { return BootFlag == 0x80; }

        /// <summary>是否扩展分区（类型 0x05 / 0x0F / 0x85）。</summary>
        /// <returns>是扩展分区返回 true。</returns>
        [[nodiscard]] bool IsExtended() const noexcept
        {
            return Type == 0x05 || Type == 0x0F || Type == 0x85;
        }
    };

    /// <summary>MBR 摘要。</summary>
    struct MbrTable
    {
        /// <summary>签名是否有效（0x55AA）。</summary>
        bool HasSignature = false;
        /// <summary>磁盘签名（偏移 0x1B8）。</summary>
        UInt32 DiskSignature = 0;
        /// <summary>四个主分区项。</summary>
        MbrPartitionEntry Entries[4] = {};

        /// <summary>非空分区数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType PartitionCount() const noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                if (Entries[i].Type != 0 && Entries[i].SectorCount != 0) { ++total; }
            }
            return total;
        }
    };

    /// <summary>MBR 解析器。</summary>
    class MbrPartitionCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MbrPartitionCodec() = delete;
        /// <summary>解析 MBR（前 512 字节）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="table">输出摘要。</param>
        /// <returns>签名有效返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, MbrTable& table) noexcept
        {
            table = MbrTable();
            if (data == nullptr || count < 512) { return false; }
            if (!(data[510] == 0x55 && data[511] == 0xAA)) { return false; }
            table.HasSignature = true;
            table.DiskSignature = static_cast<UInt32>(data[0x1B8]) | (static_cast<UInt32>(data[0x1B9]) << 8)
                | (static_cast<UInt32>(data[0x1BA]) << 16) | (static_cast<UInt32>(data[0x1BB]) << 24);
            for (SizeType i = 0; i < 4; ++i)
            {
                const Byte* entry = data + 446 + i * 16;
                table.Entries[i].BootFlag = entry[0];
                table.Entries[i].Type = entry[4];
                table.Entries[i].StartLba = Read32(entry + 8);
                table.Entries[i].SectorCount = Read32(entry + 12);
            }
            return true;
        }
        /// <summary>判断是否包含 GPT 保护分区（类型 0xEE）。</summary>
        /// <param name="table">MBR 摘要。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasProtectiveMbr(const MbrTable& table) noexcept
        {
            for (SizeType i = 0; i < 4; ++i)
            {
                if (table.Entries[i].Type == 0xEE) { return true; }
            }
            return false;
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_MBRPARTITION_H
