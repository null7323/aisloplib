// ASL/Formats/NtfsVolumeHeader.h
// NTFS 卷启动扇区解析
#ifndef ASL_FORMATS_NTFSVOLUMEHEADER_H
#define ASL_FORMATS_NTFSVOLUMEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>NTFS 卷启动扇区解析工具。</summary>
    class NtfsVolumeHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NtfsVolumeHeader() = delete;
        /// <summary>NTFS 卷头信息。</summary>
        struct Info
        {
            /// <summary>每扇区字节数。</summary>
            UInt16 BytesPerSector = 0;
            /// <summary>每簇扇区数。</summary>
            UInt8 SectorsPerCluster = 0;
            /// <summary>总扇区数。</summary>
            UInt64 TotalSectors = 0;
            /// <summary>MFT 起始簇。</summary>
            UInt64 MftCluster = 0;
            /// <summary>MFT 记录字节数。</summary>
            UInt32 MftRecordSize = 0;
            /// <summary>卷序列号。</summary>
            UInt64 VolumeSerial = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>判断数据是否为 NTFS 启动扇区。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 80) { return false; }
            static const char oem[8] = {'N','T','F','S',' ',' ',' ',' '};
            for (SizeType i = 0; i < 8; ++i) { if (data[3 + i] != static_cast<UInt8>(oem[i])) { return false; } }
            return true;
        }
        /// <summary>解析 NTFS 卷头关键字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.BytesPerSector = static_cast<UInt16>(data[11] | (data[12] << 8));
            info.SectorsPerCluster = data[13];
            info.TotalSectors = Read64LE(data + 40);
            info.MftCluster = Read64LE(data + 48);
            info.VolumeSerial = Read64LE(data + 72);
            const UInt64 clusterBytes = static_cast<UInt64>(info.BytesPerSector) * info.SectorsPerCluster;
            const signed char recordClusters = static_cast<signed char>(data[64]);
            if (recordClusters >= 0) { info.MftRecordSize = static_cast<UInt32>(recordClusters * clusterBytes); }
            else { info.MftRecordSize = 1u << static_cast<UInt32>(-recordClusters); }
            info.Valid = true;
            return true;
        }
        /// <summary>计算簇字节数。</summary>
        /// <param name="info">已解析头信息。</param>
        /// <returns>簇字节数。</returns>
        [[nodiscard]] static UInt32 ClusterSize(const Info& info) noexcept
        {
            return static_cast<UInt32>(info.BytesPerSector) * info.SectorsPerCluster;
        }
    private:
        /// <summary>读取小端 64 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt64 Read64LE(const UInt8* data) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | data[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_NTFSVOLUMEHEADER_H
