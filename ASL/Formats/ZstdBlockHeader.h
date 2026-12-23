// ASL/Formats/ZstdBlockHeader.h
// Zstandard 帧头解析
#ifndef ASL_FORMATS_ZSTDBLOCKHEADER_H
#define ASL_FORMATS_ZSTDBLOCKHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Zstandard 帧头解析工具。</summary>
    class ZstdBlockHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZstdBlockHeader() = delete;
        /// <summary>Zstandard 帧头信息。</summary>
        struct Info
        {
            /// <summary>帧魔数。</summary>
            UInt32 Magic = 0;
            /// <summary>帧头描述字节。</summary>
            UInt8 Descriptor = 0;
            /// <summary>窗口描述字节。</summary>
            UInt8 WindowDescriptor = 0;
            /// <summary>内容大小标志。</summary>
            UInt8 ContentSizeFlag = 0;
            /// <summary>是否单段帧。</summary>
            bool SingleSegment = false;
            /// <summary>是否带内容校验和。</summary>
            bool ContentChecksum = false;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回帧魔数。</summary>
        /// <returns>魔数 0xFD2FB528。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept { return 0xFD2FB528u; }
        /// <summary>判断数据是否以 Zstandard 魔数开头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 4 && data[0] == 0x28 && data[1] == 0xB5 &&
                   data[2] == 0x2F && data[3] == 0xFD;
        }
        /// <summary>解析帧头描述与窗口描述。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length) || length < 5) { return false; }
            info.Magic = Magic();
            info.Descriptor = data[4];
            info.ContentSizeFlag = static_cast<UInt8>((data[4] >> 6) & 3u);
            info.SingleSegment = (data[4] & 0x20u) != 0;
            info.ContentChecksum = (data[4] & 0x04u) != 0;
            if (!info.SingleSegment && length >= 6) { info.WindowDescriptor = data[5]; }
            info.Valid = true;
            return true;
        }
        /// <summary>由窗口描述字节计算窗口大小。</summary>
        /// <param name="descriptor">窗口描述字节。</param>
        /// <returns>窗口字节数。</returns>
        [[nodiscard]] static UInt64 WindowSize(UInt8 descriptor) noexcept
        {
            const UInt32 exponent = 10u + (descriptor >> 3);
            return 1ull << exponent;
        }
    };
}
#endif  // ASL_FORMATS_ZSTDBLOCKHEADER_H
