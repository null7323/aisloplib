// ASL/Formats/WavRiffChunk.h
// WAV/RIFF 块结构
#ifndef ASL_FORMATS_WAVRIFFCHUNK_H
#define ASL_FORMATS_WAVRIFFCHUNK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>RIFF 文件头摘要。</summary>
    struct WavRiffHeader
    {
        /// <summary>是否命中 RIFF 标识。</summary>
        bool HasRiff = false;
        /// <summary>RIFF 长度字段。</summary>
        UInt32 RiffSize = 0;
        /// <summary>表单类型（WAVE / AVI / WEBP ...）。</summary>
        String FormType;
    };

    /// <summary>一个 RIFF 子块。</summary>
    struct WavRiffChunk
    {
        /// <summary>块标识（fmt /data /LIST ...）。</summary>
        String Id;
        /// <summary>块体长度。</summary>
        UInt32 Size = 0;
        /// <summary>块体起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>下一个块的偏移（已按偶数字节对齐）。</summary>
        SizeType NextOffset = 0;
    };

    /// <summary>RIFF 块解析器。</summary>
    /// <remarks>
    /// RIFF 子块只有"4 字节标识 + 4 字节小端长度 + 块体"，
    /// 但块体长度为奇数时尾部还有一个不对齐的填充字节，
    /// 因此下一个块的偏移要按 2 字节向上取整，否则后续标识会全部错位。
    /// </remarks>
    class WavRiffChunkParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WavRiffChunkParser() = delete;
        /// <summary>解析 RIFF 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseHeader(const Byte* data, SizeType length, WavRiffHeader& header)
        {
            if (data == nullptr || length < 12) { return false; }
            if (data[0] != 'R' || data[1] != 'I' || data[2] != 'F' || data[3] != 'F')
            {
                return false;
            }
            WavRiffHeader result;
            result.HasRiff = true;
            result.RiffSize = static_cast<UInt32>(data[4]) | (static_cast<UInt32>(data[5]) << 8) |
                              (static_cast<UInt32>(data[6]) << 16) |
                              (static_cast<UInt32>(data[7]) << 24);
            for (SizeType index = 8; index < 12; ++index)
            {
                result.FormType.PushBack(static_cast<char>(data[index]));
            }
            header = std::move(result);
            return true;
        }
        /// <summary>在给定偏移处解析一个子块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">子块起点。</param>
        /// <param name="chunk">输出子块。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseChunk(const Byte* data, SizeType length, SizeType offset,
                               WavRiffChunk& chunk)
        {
            if (data == nullptr || offset + 8 > length) { return false; }
            WavRiffChunk result;
            for (SizeType index = 0; index < 4; ++index)
            {
                const Byte value = data[offset + index];
                if (value < 0x20 || value > 0x7E) { return false; }
                result.Id.PushBack(static_cast<char>(value));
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
#endif  // ASL_FORMATS_WAVRIFFCHUNK_H
