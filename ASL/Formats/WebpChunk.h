// ASL/Formats/WebpChunk.h
// WebP 容器块
#ifndef ASL_FORMATS_WEBPCHUNK_H
#define ASL_FORMATS_WEBPCHUNK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WebP 容器头。</summary>
    struct WebpHeader
    {
        /// <summary>是否命中 RIFF 标识。</summary>
        bool HasRiff = false;
        /// <summary>RIFF 长度字段。</summary>
        UInt32 RiffSize = 0;
        /// <summary>是否命中 WEBP 表单类型。</summary>
        bool HasWebp = false;
    };

    /// <summary>WebP 子块。</summary>
    struct WebpChunk
    {
        /// <summary>四字符块名（VP8 / VP8L / VP8X / ALPH / ANIM ...）。</summary>
        String FourCc;
        /// <summary>块体字节数。</summary>
        UInt32 Size = 0;
        /// <summary>块体起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>下一个块的偏移（已按偶数字节对齐）。</summary>
        SizeType NextOffset = 0;
    };

    /// <summary>WebP 块解析器。</summary>
    /// <remarks>
    /// WebP 沿用 RIFF 布局：RIFF + 长度 + WEBP，之后是若干"四字符块名 + 小端长度 +
    /// 块体"，长度为奇数时补一个填充字节。无损图是单个 VP8L，有损图是 VP8，
    /// 带 alpha、动画或元数据的扩展格式则以 VP8X 开头。
    /// </remarks>
    class WebpChunkParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WebpChunkParser() = delete;
        /// <summary>解析容器头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseHeader(const Byte* data, SizeType length, WebpHeader& header)
        {
            if (data == nullptr || length < 12) { return false; }
            if (data[0] != 'R' || data[1] != 'I' || data[2] != 'F' || data[3] != 'F')
            {
                return false;
            }
            if (data[8] != 'W' || data[9] != 'E' || data[10] != 'B' || data[11] != 'P')
            {
                return false;
            }
            WebpHeader result;
            result.HasRiff = true;
            result.HasWebp = true;
            result.RiffSize = static_cast<UInt32>(data[4]) | (static_cast<UInt32>(data[5]) << 8) |
                              (static_cast<UInt32>(data[6]) << 16) |
                              (static_cast<UInt32>(data[7]) << 24);
            header = result;
            return true;
        }
        /// <summary>在给定偏移处解析子块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">子块起点。</param>
        /// <param name="chunk">输出子块。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseChunk(const Byte* data, SizeType length, SizeType offset,
                               WebpChunk& chunk)
        {
            if (data == nullptr || offset + 8 > length) { return false; }
            WebpChunk result;
            for (SizeType index = 0; index < 4; ++index)
            {
                const Byte value = data[offset + index];
                if (value < 0x20 || value > 0x7E) { return false; }
                result.FourCc.PushBack(static_cast<char>(value));
            }
            result.Size = static_cast<UInt32>(data[offset + 4]) |
                          (static_cast<UInt32>(data[offset + 5]) << 8) |
                          (static_cast<UInt32>(data[offset + 6]) << 16) |
                          (static_cast<UInt32>(data[offset + 7]) << 24);
            result.DataOffset = offset + 8;
            const SizeType padded = result.Size + (result.Size & 1u);
            result.NextOffset = result.DataOffset + padded;
            chunk = std::move(result);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_WEBPCHUNK_H
