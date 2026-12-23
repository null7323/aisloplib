// ASL/Formats/SquashFsHeader.h
// SquashFS 超级块头解析
#ifndef ASL_FORMATS_SQUASHFSHEADER_H
#define ASL_FORMATS_SQUASHFSHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SquashFS 超级块头解析工具。</summary>
    class SquashFsHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SquashFsHeader() = delete;
        /// <summary>解析后的 SquashFS 超级块信息。</summary>
        struct Info
        {
            /// <summary>魔数原始值。</summary>
            UInt32 Magic = 0;
            /// <summary>inode 总数。</summary>
            UInt32 InodeCount = 0;
            /// <summary>修改时间戳。</summary>
            UInt32 ModificationTime = 0;
            /// <summary>块大小。</summary>
            UInt32 BlockSize = 0;
            /// <summary>压缩算法编号。</summary>
            UInt16 Compression = 0;
            /// <summary>是否小端布局。</summary>
            bool LittleEndian = false;
            /// <summary>是否大端布局。</summary>
            bool Valid = false;
        };
        /// <summary>返回小端魔数。</summary>
        /// <returns>魔数 0x73717368。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept { return 0x73717368u; }
        /// <summary>判断数据是否为 SquashFS 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>长度足够且魔数匹配返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 24) { return false; }
            return Read32(data, true) == Magic() || Read32(data, false) == Magic();
        }
        /// <summary>解析超级块头字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (data == nullptr || length < 24) { return false; }
            const bool little = Read32(data, true) == Magic();
            const bool big = Read32(data, false) == Magic();
            if (!little && !big) { return false; }
            info.Magic = Magic();
            info.InodeCount = Read32(data + 4, little);
            info.ModificationTime = Read32(data + 8, little);
            info.BlockSize = Read32(data + 12, little);
            info.Compression = static_cast<UInt16>(Read16(data + 20, little));
            info.LittleEndian = little;
            info.Valid = true;
            return true;
        }
        /// <summary>返回压缩算法名称。</summary>
        /// <param name="id">压缩编号。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView CompressionName(UInt16 id) noexcept
        {
            switch (id)
            {
            case 1: return StringView("gzip");
            case 2: return StringView("lzma");
            case 3: return StringView("lzo");
            case 4: return StringView("xz");
            case 5: return StringView("lz4");
            case 6: return StringView("zstd");
            default: return StringView("unknown");
            }
        }
    private:
        /// <summary>按字节序读取 16 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="little">是否小端。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt16 Read16(const UInt8* data, bool little) noexcept
        {
            return little ? static_cast<UInt16>(data[0] | (data[1] << 8))
                          : static_cast<UInt16>((data[0] << 8) | data[1]);
        }
        /// <summary>按字节序读取 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="little">是否小端。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32(const UInt8* data, bool little) noexcept
        {
            if (little)
            {
                return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                       (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
            }
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_SQUASHFSHEADER_H
