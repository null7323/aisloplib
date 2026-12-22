// ASL/Formats/WebpImage.h
// WebP 容器（VP8 / VP8L / VP8X）
#ifndef ASL_FORMATS_WEBPIMAGE_H
#define ASL_FORMATS_WEBPIMAGE_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>WebP 图像信息。</summary>
    struct WebpInfo
    {
        /// <summary>是否带 VP8X 扩展块。</summary>
        bool Extended = false;
        /// <summary>是否有 alpha。</summary>
        bool HasAlpha = false;
        /// <summary>是否为动画。</summary>
        bool Animated = false;
        /// <summary>画布宽度（VP8X 中为 1 基）。</summary>
        UInt32 CanvasWidth = 0;
        /// <summary>画布高度。</summary>
        UInt32 CanvasHeight = 0;
        /// <summary>位流类型（"VP8 "、"VP8L" 或空）。</summary>
        char BitstreamType[5] = {0, 0, 0, 0, 0};
    };

    /// <summary>WebP 容器解析器。</summary>
    class WebpImage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WebpImage() = delete;
        /// <summary>解析 RIFF/WEBP 头部与首个位流块。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>是合法 WebP 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, WebpInfo& info) noexcept
        {
            info = WebpInfo();
            if (data == nullptr || count < 20) { return false; }
            if (!(data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F')) { return false; }
            if (!(data[8] == 'W' && data[9] == 'E' && data[10] == 'B' && data[11] == 'P')) { return false; }
            SizeType offset = 12;
            bool foundBitstream = false;
            while (offset + 8 <= count)
            {
                char type[5] = {0, 0, 0, 0, 0};
                for (SizeType i = 0; i < 4; ++i) { type[i] = static_cast<char>(data[offset + i]); }
                const UInt32 size = Read32(data + offset + 4);
                if (offset + 8ull + size > count) { break; }
                if (type[0] == 'V' && type[1] == 'P' && type[2] == '8' && type[3] == 'X')
                {
                    if (size < 10) { return false; }
                    const Byte* payload = data + offset + 8;
                    info.Extended = true;
                    info.HasAlpha = (payload[0] & 0x10) != 0;
                    info.Animated = (payload[0] & 0x02) != 0;
                    info.CanvasWidth = Read24(payload + 4) + 1;
                    info.CanvasHeight = Read24(payload + 7) + 1;
                }
                else if (type[0] == 'V' && type[1] == 'P' && type[2] == '8' && type[3] == ' ')
                {
                    for (SizeType i = 0; i < 4; ++i) { info.BitstreamType[i] = type[i]; }
                    foundBitstream = true;
                }
                else if (type[0] == 'V' && type[1] == 'P' && type[2] == '8' && type[3] == 'L')
                {
                    for (SizeType i = 0; i < 4; ++i) { info.BitstreamType[i] = type[i]; }
                    info.HasAlpha = true;
                    foundBitstream = true;
                }
                offset += 8 + static_cast<SizeType>(size);
                if (offset % 2 == 1) { ++offset; }
            }
            return foundBitstream || info.Extended;
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读 24 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read24(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16);
        }
    };
}
#endif  // ASL_FORMATS_WEBPIMAGE_H
