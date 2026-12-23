// ASL/Formats/Ext4FsSuperblock.h
// ext4 超级块解析
#ifndef ASL_FORMATS_EXT4FSSUPERBLOCK_H
#define ASL_FORMATS_EXT4FSSUPERBLOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ext4 超级块解析工具。</summary>
    class Ext4FsSuperblock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ext4FsSuperblock() = delete;
        /// <summary>ext4 超级块信息。</summary>
        struct Info
        {
            /// <summary>inode 总数。</summary>
            UInt32 InodesCount = 0;
            /// <summary>块总数。</summary>
            UInt32 BlocksCount = 0;
            /// <summary>空闲块数。</summary>
            UInt32 FreeBlocks = 0;
            /// <summary>块大小（字节）。</summary>
            UInt32 BlockSize = 0;
            /// <summary>inode 大小（字节）。</summary>
            UInt16 InodeSize = 0;
            /// <summary>魔数（0xEF53）。</summary>
            UInt16 Magic = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回超级块大小。</summary>
        /// <returns>1024 字节。</returns>
        [[nodiscard]] static SizeType SuperblockSize() noexcept { return 1024; }
        /// <summary>返回魔数常量。</summary>
        /// <returns>魔数 0xEF53。</returns>
        [[nodiscard]] static UInt16 MagicValue() noexcept { return 0xEF53u; }
        /// <summary>判断数据是否为 ext4 超级块。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 1024) { return false; }
            return static_cast<UInt16>(data[56] | (data[57] << 8)) == MagicValue();
        }
        /// <summary>解析 ext4 超级块关键字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.InodesCount = Read32LE(data);
            info.BlocksCount = Read32LE(data + 4);
            info.FreeBlocks = Read32LE(data + 12);
            const UInt32 logBlockSize = Read32LE(data + 24);
            info.BlockSize = logBlockSize <= 6 ? (1024u << logBlockSize) : 0;
            info.Magic = MagicValue();
            info.InodeSize = static_cast<UInt16>(data[88] | (data[89] << 8));
            info.Valid = true;
            return true;
        }
    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_EXT4FSSUPERBLOCK_H
