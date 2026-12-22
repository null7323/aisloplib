// ASL/Formats/Ext4Superblock.h
// ext2/ext3/ext4 超级块
#ifndef ASL_FORMATS_EXT4SUPERBLOCK_H
#define ASL_FORMATS_EXT4SUPERBLOCK_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>ext 文件系统超级块摘要。</summary>
    struct Ext4SuperBlock
    {
        /// <summary>魔数是否正确（0xEF53）。</summary>
        bool HasMagic = false;
        /// <summary>inode 总数。</summary>
        UInt32 InodesCount = 0;
        /// <summary>块总数（低 32 位）。</summary>
        UInt32 BlocksCountLow = 0;
        /// <summary>保留块数。</summary>
        UInt32 ReservedBlocksCount = 0;
        /// <summary>空闲块数。</summary>
        UInt32 FreeBlocksCount = 0;
        /// <summary>空闲 inode 数。</summary>
        UInt32 FreeInodesCount = 0;
        /// <summary>每块字节数。</summary>
        UInt32 BlockSize = 0;
        /// <summary>卷标。</summary>
        char VolumeName[17] = {};
        /// <summary>兼容特性标志。</summary>
        UInt32 FeatureCompat = 0;
        /// <summary>不兼容特性标志。</summary>
        UInt32 FeatureIncompat = 0;
        /// <summary>只读兼容特性标志。</summary>
        UInt32 FeatureRoCompat = 0;
        /// <summary>是否为 64 位特性。</summary>
        bool Is64Bit = false;
    };

    /// <summary>ext 超级块解析器。</summary>
    class Ext4Superblock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        static constexpr SizeType SuperBlockOffset = 1024;
        /// <summary>解析超级块。</summary>
        /// <param name="data">镜像数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="block">输出摘要。</param>
        /// <returns>魔数匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, Ext4SuperBlock& block) noexcept
        {
            block = Ext4SuperBlock();
            if (data == nullptr || count < SuperBlockOffset + 1024) { return false; }
            const Byte* super = data + SuperBlockOffset;
            if (Read16(super + 56) != 0xEF53u) { return false; }
            block.HasMagic = true;
            block.InodesCount = Read32(super + 0);
            block.BlocksCountLow = Read32(super + 4);
            block.ReservedBlocksCount = Read32(super + 8);
            block.FreeBlocksCount = Read32(super + 12);
            block.FreeInodesCount = Read32(super + 16);
            block.BlockSize = static_cast<UInt32>(1024) << Read32(super + 24);
            for (SizeType i = 0; i < 16; ++i)
            {
                block.VolumeName[i] = static_cast<char>(super[120 + i]);
            }
            block.FeatureCompat = Read32(super + 92);
            block.FeatureIncompat = Read32(super + 96);
            block.FeatureRoCompat = Read32(super + 100);
            block.Is64Bit = (block.FeatureIncompat & 0x80u) != 0;
            return true;
        }
        /// <summary>块大小是否合法（1KB-64KB 且为 2 的幂）。</summary>
        /// <param name="block">摘要。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsBlockSizeValid(const Ext4SuperBlock& block) noexcept
        {
            const UInt32 size = block.BlockSize;
            return size >= 1024 && size <= 65536 && (size & (size - 1)) == 0;
        }
        /// <summary>使用率（已用块 / 总块）。</summary>
        /// <param name="block">摘要。</param>
        /// <returns>0-1；总块为 0 返回 0。</returns>
        [[nodiscard]] static double UsedRatio(const Ext4SuperBlock& block) noexcept
        {
            if (block.BlocksCountLow == 0) { return 0.0; }
            const double used = static_cast<double>(block.BlocksCountLow - block.FreeBlocksCount);
            return used / static_cast<double>(block.BlocksCountLow);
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
#endif  // ASL_FORMATS_EXT4SUPERBLOCK_H
