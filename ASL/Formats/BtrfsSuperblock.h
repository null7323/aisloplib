// ASL/Formats/BtrfsSuperblock.h
// Btrfs 超级块解析
#ifndef ASL_FORMATS_BTRFSSUPERBLOCK_H
#define ASL_FORMATS_BTRFSSUPERBLOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Btrfs 超级块解析工具。</summary>
    class BtrfsSuperblock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BtrfsSuperblock() = delete;
        /// <summary>Btrfs 超级块信息。</summary>
        struct Info
        {
            /// <summary>超级块自身物理地址。</summary>
            UInt64 Bytenr = 0;
            /// <summary>标志位。</summary>
            UInt64 Flags = 0;
            /// <summary>代数。</summary>
            UInt64 Generation = 0;
            /// <summary>根树地址。</summary>
            UInt64 Root = 0;
            /// <summary>总字节数。</summary>
            UInt64 TotalBytes = 0;
            /// <summary>已用字节数。</summary>
            UInt64 BytesUsed = 0;
            /// <summary>扇区大小。</summary>
            UInt32 SectorSize = 0;
            /// <summary>节点大小。</summary>
            UInt32 NodeSize = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回魔数字符串。</summary>
        /// <returns>魔数 "_BHRfS_M"。</returns>
        [[nodiscard]] static StringView Magic() noexcept { return StringView("_BHRfS_M"); }
        /// <summary>判断数据是否以 Btrfs 魔数开头（偏移 64）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 72) { return false; }
            const StringView magic = Magic();
            for (SizeType i = 0; i < magic.Length(); ++i)
            {
                if (data[64 + i] != static_cast<UInt8>(magic[i])) { return false; }
            }
            return true;
        }
        /// <summary>解析 Btrfs 超级块关键字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length) || length < 160) { return false; }
            info.Bytenr = Read64LE(data + 48);
            info.Flags = Read64LE(data + 56);
            info.Generation = Read64LE(data + 72);
            info.Root = Read64LE(data + 80);
            info.TotalBytes = Read64LE(data + 112);
            info.BytesUsed = Read64LE(data + 120);
            info.SectorSize = Read32LE(data + 144);
            info.NodeSize = Read32LE(data + 148);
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
#endif  // ASL_FORMATS_BTRFSSUPERBLOCK_H
