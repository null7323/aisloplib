// ASL/Formats/Qcow2Header.h
// QCOW2 镜像头解析
#ifndef ASL_FORMATS_QCOW2HEADER_H
#define ASL_FORMATS_QCOW2HEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>QCOW2 镜像头解析工具。</summary>
    class Qcow2Header final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Qcow2Header() = delete;
        /// <summary>QCOW2 头信息。</summary>
        struct Info
        {
            /// <summary>版本号（2 或 3）。</summary>
            UInt32 Version = 0;
            /// <summary>簇位数。</summary>
            UInt32 ClusterBits = 0;
            /// <summary>虚拟磁盘字节数。</summary>
            UInt64 VirtualSize = 0;
            /// <summary>L1 表项数。</summary>
            UInt32 L1Size = 0;
            /// <summary>L1 表偏移。</summary>
            UInt64 L1TableOffset = 0;
            /// <summary>快照数量。</summary>
            UInt32 SnapshotCount = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回头固定长度。</summary>
        /// <returns>72 字节。</returns>
        [[nodiscard]] static SizeType HeaderSize() noexcept { return 72; }
        /// <summary>判断数据是否为 QCOW2 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 72) { return false; }
            if (data[0] != 'Q' || data[1] != 'F' || data[2] != 'I' || data[3] != 0xFB) { return false; }
            return Read32BE(data + 4) == 2 || Read32BE(data + 4) == 3;
        }
        /// <summary>解析 QCOW2 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Version = Read32BE(data + 4);
            info.ClusterBits = Read32BE(data + 20);
            info.VirtualSize = Read64BE(data + 24);
            info.L1Size = Read32BE(data + 36);
            info.L1TableOffset = Read64BE(data + 40);
            info.SnapshotCount = Read32BE(data + 60);
            info.Valid = true;
            return true;
        }
        /// <summary>由簇位数计算簇字节数。</summary>
        /// <param name="clusterBits">簇位数（9-21）。</param>
        /// <returns>簇字节数；越界返回 0。</returns>
        [[nodiscard]] static UInt64 ClusterSize(UInt32 clusterBits) noexcept
        {
            if (clusterBits < 9 || clusterBits > 21) { return 0; }
            return 1ull << clusterBits;
        }
    private:
        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32BE(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
        /// <summary>读取大端 64 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt64 Read64BE(const UInt8* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i) { value = (value << 8) | data[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_QCOW2HEADER_H
