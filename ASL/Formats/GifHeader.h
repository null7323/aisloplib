// ASL/Formats/GifHeader.h
// GIF 文件头与屏幕描述符
#ifndef ASL_FORMATS_GIFHEADER_H
#define ASL_FORMATS_GIFHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>GIF 头摘要。</summary>
    struct GifHeader
    {
        /// <summary>版本文本（87a / 89a）。</summary>
        String Version;
        /// <summary>逻辑屏幕宽度。</summary>
        UInt16 Width = 0;
        /// <summary>逻辑屏幕高度。</summary>
        UInt16 Height = 0;
        /// <summary>是否带全局调色板。</summary>
        bool HasGlobalColorTable = false;
        /// <summary>全局调色板颜色数（2 的幂）。</summary>
        SizeType GlobalColorCount = 0;
        /// <summary>背景色索引。</summary>
        UInt8 BackgroundIndex = 0;
        /// <summary>像素宽高比字节（0 表示未指定）。</summary>
        UInt8 PixelAspectRatio = 0;
        /// <summary>调色板与图像数据的起始偏移。</summary>
        SizeType DataOffset = 0;
    };

    /// <summary>GIF 头解析器。</summary>
    /// <remarks>
    /// 头是 6 字节签名（GIF87a/GIF89a）加 7 字节逻辑屏幕描述符。
    /// 描述符的 packed 字段低 3 位给出"颜色数 = 2^(n+1)"，
    /// 因此全局调色板字节数要据此推进，否则后续块解析会错位。
    /// </remarks>
    class GifHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GifHeaderParser() = delete;
        /// <summary>解析 GIF 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, GifHeader& header)
        {
            if (data == nullptr || length < 13) { return false; }
            if (data[0] != 'G' || data[1] != 'I' || data[2] != 'F') { return false; }
            GifHeader result;
            for (SizeType index = 3; index < 6; ++index)
            {
                result.Version.PushBack(static_cast<char>(data[index]));
            }
            result.Width = static_cast<UInt16>(static_cast<UInt16>(data[6]) |
                                                (static_cast<UInt16>(data[7]) << 8));
            result.Height = static_cast<UInt16>(static_cast<UInt16>(data[8]) |
                                                 (static_cast<UInt16>(data[9]) << 8));
            const UInt8 packed = data[10];
            result.HasGlobalColorTable = (packed & 0x80u) != 0;
            result.GlobalColorCount = result.HasGlobalColorTable
                                          ? (static_cast<SizeType>(1) << ((packed & 0x07u) + 1u))
                                          : 0;
            result.BackgroundIndex = data[11];
            result.PixelAspectRatio = data[12];
            SizeType offset = 13 + result.GlobalColorCount * 3;
            if (offset > length) { return false; }
            result.DataOffset = offset;
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否为 89a 版本（支持动画扩展）。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>版本为 89a 返回 true。</returns>
        [[nodiscard]] static bool SupportsAnimation(const GifHeader& header) noexcept
        {
            return header.Version == String(StringView("89a"));
        }
    };
}
#endif  // ASL_FORMATS_GIFHEADER_H
