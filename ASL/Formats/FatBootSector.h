// ASL/Formats/FatBootSector.h
// FAT12 / FAT16 / FAT32 BPB
#ifndef ASL_FORMATS_FATBOOTSECTOR_H
#define ASL_FORMATS_FATBOOTSECTOR_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>FAT 引导扇区摘要。</summary>
    struct FatBootSector
    {
        /// <summary>每扇区字节数。</summary>
        UInt16 BytesPerSector = 0;
        /// <summary>每簇扇区数。</summary>
        UInt8 SectorsPerCluster = 0;
        /// <summary>保留扇区数。</summary>
        UInt16 ReservedSectors = 0;
        /// <summary>FAT 个数。</summary>
        UInt8 FatCount = 0;
        /// <summary>每个 FAT 的扇区数（FAT12/16）。</summary>
        UInt16 SectorsPerFat = 0;
        /// <summary>FAT32 下每个 FAT 的扇区数。</summary>
        UInt32 SectorsPerFat32 = 0;
        /// <summary>根目录项数（FAT12/16）。</summary>
        UInt16 RootEntryCount = 0;
        /// <summary>总扇区数（16 位字段，0 表示使用 32 位字段）。</summary>
        UInt16 TotalSectors16 = 0;
        /// <summary>总扇区数（32 位字段）。</summary>
        UInt32 TotalSectors32 = 0;
        /// <summary>根目录起始簇（FAT32）。</summary>
        UInt32 RootCluster = 0;
        /// <summary>判定出的 FAT 类型（12/16/32）。</summary>
        UInt8 FatBits = 0;
    };

    /// <summary>FAT 引导扇区解析器。</summary>
    class FatBootSectorCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FatBootSectorCodec() = delete;
        /// <summary>解析 BPB。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="sector">输出摘要。</param>
        /// <returns>BPB 合理返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, FatBootSector& sector) noexcept
        {
            sector = FatBootSector();
            if (data == nullptr || count < 512) { return false; }
            if (!(data[510] == 0x55 && data[511] == 0xAA)) { return false; }
            sector.BytesPerSector = Read16(data + 11);
            sector.SectorsPerCluster = data[13];
            sector.ReservedSectors = Read16(data + 14);
            sector.FatCount = data[16];
            sector.RootEntryCount = Read16(data + 17);
            sector.TotalSectors16 = Read16(data + 19);
            sector.SectorsPerFat = Read16(data + 22);
            sector.TotalSectors32 = Read32(data + 32);
            if (sector.BytesPerSector == 0 || sector.SectorsPerCluster == 0)
            {
                return false;
            }
            if (sector.SectorsPerFat == 0)
            {
                sector.SectorsPerFat32 = Read32(data + 36);
                sector.RootCluster = Read32(data + 44);
                sector.FatBits = 32;
            }
            else
            {
                const UInt32 total = TotalSectors(sector);
                const UInt32 clusterCount = sector.SectorsPerFat == 0 ? 0
                    : total / sector.SectorsPerCluster;
                sector.FatBits = clusterCount < 4085 ? 12 : 16;
            }
            return true;
        }
        /// <summary>总扇区数。</summary>
        /// <param name="sector">摘要。</param>
        /// <returns>扇区数。</returns>
        [[nodiscard]] static UInt32 TotalSectors(const FatBootSector& sector) noexcept
        {
            return sector.TotalSectors16 != 0 ? sector.TotalSectors16 : sector.TotalSectors32;
        }
        /// <summary>簇大小（字节）。</summary>
        /// <param name="sector">摘要。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt32 ClusterSize(const FatBootSector& sector) noexcept
        {
            return static_cast<UInt32>(sector.BytesPerSector) * sector.SectorsPerCluster;
        }
    private:
        /// <summary>读 16 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* source) noexcept
        {
            return static_cast<UInt16>(source[0] | (source[1] << 8));
        }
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
#endif  // ASL_FORMATS_FATBOOTSECTOR_H
