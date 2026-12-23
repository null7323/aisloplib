// ASL/Formats/Lz4BlockHeader.h
// LZ4 帧头解析
#ifndef ASL_FORMATS_LZ4BLOCKHEADER_H
#define ASL_FORMATS_LZ4BLOCKHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>LZ4 帧头解析工具。</summary>
    class Lz4BlockHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Lz4BlockHeader() = delete;
        /// <summary>LZ4 帧头信息。</summary>
        struct Info
        {
            /// <summary>帧魔数。</summary>
            UInt32 Magic = 0;
            /// <summary>版本号（应为 1）。</summary>
            UInt8 Version = 0;
            /// <summary>块是否独立。</summary>
            bool BlockIndependence = false;
            /// <summary>块校验和标志。</summary>
            bool BlockChecksum = false;
            /// <summary>内容大小标志。</summary>
            bool ContentSize = false;
            /// <summary>内容校验和标志。</summary>
            bool ContentChecksum = false;
            /// <summary>字典 ID 标志。</summary>
            bool DictionaryId = false;
            /// <summary>最大块大小代码。</summary>
            UInt8 BlockMaxSizeCode = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回魔数常量。</summary>
        /// <returns>魔数 0x184D2204。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept { return 0x184D2204u; }
        /// <summary>解析 LZ4 帧头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (data == nullptr || length < 6) { return false; }
            const UInt32 magic = static_cast<UInt32>(data[0]) |
                (static_cast<UInt32>(data[1]) << 8) | (static_cast<UInt32>(data[2]) << 16) |
                (static_cast<UInt32>(data[3]) << 24);
            if (magic != Magic()) { return false; }
            const UInt8 descriptor = data[4];
            const UInt8 version = static_cast<UInt8>((descriptor >> 6) & 3u);
            if (version != 1) { return false; }
            info.Magic = magic;
            info.Version = version;
            info.BlockIndependence = (descriptor & 0x20u) != 0;
            info.BlockChecksum = (descriptor & 0x10u) != 0;
            info.ContentSize = (descriptor & 0x08u) != 0;
            info.ContentChecksum = (descriptor & 0x04u) != 0;
            info.DictionaryId = (descriptor & 0x01u) != 0;
            info.BlockMaxSizeCode = static_cast<UInt8>((data[5] >> 4) & 7u);
            info.Valid = true;
            return true;
        }
        /// <summary>判断数据是否带 LZ4 帧魔数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 4 &&
                   data[0] == 0x04 && data[1] == 0x22 && data[2] == 0x4D && data[3] == 0x18;
        }
        /// <summary>按块大小代码返回最大块字节数。</summary>
        /// <param name="code">块大小代码（4-7）。</param>
        /// <returns>字节数；非法返回 0。</returns>
        [[nodiscard]] static SizeType BlockMaxSize(UInt8 code) noexcept
        {
            switch (code)
            {
            case 4: return 64u * 1024u;
            case 5: return 256u * 1024u;
            case 6: return 1024u * 1024u;
            case 7: return 4u * 1024u * 1024u;
            default: return 0;
            }
        }
    };
}
#endif  // ASL_FORMATS_LZ4BLOCKHEADER_H
