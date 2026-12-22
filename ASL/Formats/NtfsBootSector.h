// ASL/Formats/NtfsBootSector.h
// NTFS 引导扇区与 BPB
#ifndef ASL_FORMATS_NTFSBOOTSECTOR_H
#define ASL_FORMATS_NTFSBOOTSECTOR_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>NTFS 引导扇区摘要。</summary>
    struct NtfsBootSector
    {
        /// <summary>OEM 标识是否为 "NTFS    "。</summary>
        bool HasNtfsId = false;
        /// <summary>每扇区字节数。</summary>
        UInt16 BytesPerSector = 0;
        /// <summary>每簇扇区数。</summary>
        UInt8 SectorsPerCluster = 0;
        /// <summary>保留扇区数。</summary>
        UInt16 ReservedSectors = 0;
        /// <summary>总扇区数（64 位）。</summary>
        UInt64 TotalSectors = 0;
        /// <summary>MFT 起始簇号。</summary>
        UInt64 MftCluster = 0;
        /// <summary>MFT 镜像起始簇号。</summary>
        UInt64 MftMirrorCluster = 0;
        /// <summary>每条文件记录字节数（负数表示 2^n）。</summary>
        Int32 ClustersPerFileRecord = 0;
        /// <summary>卷序列号。</summary>
        UInt64 VolumeSerial = 0;
    };

    /// <summary>NTFS 引导扇区解析器。</summary>
    class NtfsBootSectorCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NtfsBootSectorCodec() = delete;
        /// <summary>解析引导扇区。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="sector">输出摘要。</param>
        /// <returns>识别为 NTFS 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, NtfsBootSector& sector) noexcept
        {
            sector = NtfsBootSector();
            if (data == nullptr || count < 512) { return false; }
            static const char kId[8] = {'N', 'T', 'F', 'S', ' ', ' ', ' ', ' '};
            for (SizeType i = 0; i < 8; ++i)
            {
                if (data[3 + i] != static_cast<Byte>(kId[i])) { return false; }
            }
            sector.HasNtfsId = true;
            sector.BytesPerSector = Read16(data + 11);
            sector.SectorsPerCluster = data[13];
            sector.ReservedSectors = Read16(data + 14);
            sector.TotalSectors = Read64(data + 40);
            sector.MftCluster = Read64(data + 48);
            sector.MftMirrorCluster = Read64(data + 56);
            sector.ClustersPerFileRecord = static_cast<Int32>(static_cast<Int8>(data[64]));
            sector.VolumeSerial = Read64(data + 72);
            return true;
        }
        /// <summary>每簇字节数。</summary>
        /// <param name="sector">摘要。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt32 ClusterSize(const NtfsBootSector& sector) noexcept
        {
            return static_cast<UInt32>(sector.BytesPerSector) * sector.SectorsPerCluster;
        }
        /// <summary>文件记录大小（字节）。</summary>
        /// <param name="sector">摘要。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt32 FileRecordSize(const NtfsBootSector& sector) noexcept
        {
            if (sector.ClustersPerFileRecord < 0)
            {
                const Int32 shift = -sector.ClustersPerFileRecord;
                return shift >= 0 && shift < 31 ? (1u << shift) : 1024u;
            }
            return static_cast<UInt32>(sector.ClustersPerFileRecord) * ClusterSize(sector);
        }
    private:
        /// <summary>读 16 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* source) noexcept
        {
            return static_cast<UInt16>(source[0] | (source[1] << 8));
        }
        /// <summary>读 64 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | source[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_NTFSBOOTSECTOR_H
