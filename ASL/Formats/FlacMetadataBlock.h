// ASL/Formats/FlacMetadataBlock.h
// FLAC 元数据块
#ifndef ASL_FORMATS_FLACMETADATABLOCK_H
#define ASL_FORMATS_FLACMETADATABLOCK_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>FLAC 元数据块头。</summary>
    struct FlacMetadataBlock
    {
        /// <summary>块类型（0 STREAMINFO、4 VORBIS_COMMENT ...）。</summary>
        UInt8 Type = 0;
        /// <summary>是否为最后一个元数据块。</summary>
        bool IsLast = false;
        /// <summary>块体字节数（24 位）。</summary>
        UInt32 Length = 0;
        /// <summary>块体起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>下一个块的偏移。</summary>
        SizeType NextOffset = 0;
    };

    /// <summary>FLAC 元数据块解析器。</summary>
    /// <remarks>
    /// 文件以 "fLaC" 开头，之后是若干元数据块：1 位"最后块"标志 + 7 位类型 +
    /// 24 位大端长度 + 块体。路由器靠这 1 位判断何时停止，因此解析顺序
    /// 必须从第一个块开始依次进行，不能随机跳转。
    /// </remarks>
    class FlacMetadataBlockParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FlacMetadataBlockParser() = delete;
        /// <summary>检查流标记。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>命中 fLaC 返回 true。</returns>
        [[nodiscard]] static bool HasStreamMarker(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == 'f' && data[1] == 'L' && data[2] == 'a' && data[3] == 'C';
        }
        /// <summary>在给定偏移处解析元数据块头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">块头起点。</param>
        /// <param name="block">输出块信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseBlock(const Byte* data, SizeType length, SizeType offset,
                               FlacMetadataBlock& block)
        {
            if (data == nullptr || offset + 4 > length) { return false; }
            FlacMetadataBlock result;
            result.IsLast = (data[offset] & 0x80u) != 0;
            result.Type = static_cast<UInt8>(data[offset] & 0x7Fu);
            result.Length = (static_cast<UInt32>(data[offset + 1]) << 16) |
                            (static_cast<UInt32>(data[offset + 2]) << 8) |
                            static_cast<UInt32>(data[offset + 3]);
            result.DataOffset = offset + 4;
            if (result.DataOffset + result.Length > length) { return false; }
            result.NextOffset = result.DataOffset + result.Length;
            block = result;
            return true;
        }
        /// <summary>统计元数据块个数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>块个数；不是 FLAC 返回 0。</returns>
        [[nodiscard]] static SizeType CountBlocks(const Byte* data, SizeType length) noexcept
        {
            if (!HasStreamMarker(data, length)) { return 0; }
            SizeType offset = 4;
            SizeType total = 0;
            while (offset + 4 <= length)
            {
                const bool last = (data[offset] & 0x80u) != 0;
                const SizeType blockLength = (static_cast<SizeType>(data[offset + 1]) << 16) |
                                             (static_cast<SizeType>(data[offset + 2]) << 8) |
                                             static_cast<SizeType>(data[offset + 3]);
                offset += 4 + blockLength;
                ++total;
                if (last || offset > length) { break; }
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_FLACMETADATABLOCK_H
