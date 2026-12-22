// ASL/Formats/SquashFsSuper.h
// SquashFS 超级块
#ifndef ASL_FORMATS_SQUASHFSSUPER_H
#define ASL_FORMATS_SQUASHFSSUPER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>SquashFS 超级块摘要。</summary>
    struct SquashFsSuperBlock
    {
        /// <summary>魔数是否匹配。</summary>
        bool HasMagic = false;
        /// <summary>格式版本（主.次）。</summary>
        UInt16 MajorVersion = 0;
        /// <summary>次版本。</summary>
        UInt16 MinorVersion = 0;
        /// <summary>块大小（字节）。</summary>
        UInt32 BlockSize = 0;
        /// <summary>inode 总数。</summary>
        UInt32 InodeCount = 0;
        /// <summary>创建时间（Unix 秒）。</summary>
        UInt32 CreationTime = 0;
        /// <summary>压缩算法 ID（1 gzip、2 lzma、3 lzo、4 xz、5 lz4、6 zstd）。</summary>
        UInt16 CompressionId = 0;
        /// <summary>压缩选项标志。</summary>
        UInt16 Flags = 0;
    };

    /// <summary>SquashFS 超级块解析器。</summary>
    class SquashFsSuper final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SquashFsSuper() = delete;
        /// <summary>解析超级块（96 字节）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="block">输出摘要。</param>
        /// <returns>魔数匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SquashFsSuperBlock& block) noexcept
        {
            block = SquashFsSuperBlock();
            if (data == nullptr || count < 96) { return false; }
            const UInt32 magic = Read32(data);
            if (magic != 0x73717368u) { return false; }
            block.HasMagic = true;
            block.InodeCount = Read32(data + 4);
            block.CreationTime = Read32(data + 8);
            block.BlockSize = Read32(data + 12);
            block.CompressionId = Read16(data + 20);
            block.Flags = Read16(data + 24);
            block.MajorVersion = Read16(data + 28);
            block.MinorVersion = Read16(data + 30);
            return true;
        }
        /// <summary>压缩算法名称。</summary>
        /// <param name="compressionId">压缩算法 ID。</param>
        /// <returns>静态名称；未知返回 "unknown"。</returns>
        [[nodiscard]] static const char* CompressionName(UInt16 compressionId) noexcept
        {
            switch (compressionId)
            {
            case 1: return "gzip";
            case 2: return "lzma";
            case 3: return "lzo";
            case 4: return "xz";
            case 5: return "lz4";
            case 6: return "zstd";
            default: return "unknown";
            }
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
#endif  // ASL_FORMATS_SQUASHFSSUPER_H
