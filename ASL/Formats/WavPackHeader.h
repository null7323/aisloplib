// ASL/Formats/WavPackHeader.h
// WavPack 块头
#ifndef ASL_FORMATS_WAVPACKHEADER_H
#define ASL_FORMATS_WAVPACKHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>WavPack 块头摘要。</summary>
    struct WavPackHeader
    {
        /// <summary>是否命中 wvpk 标识。</summary>
        bool HasMagic = false;
        /// <summary>格式版本（4 或 5）。</summary>
        UInt16 Version = 0;
        /// <summary>整条流的样本总数。</summary>
        UInt32 TotalSamples = 0;
        /// <summary>本块包含的样本数。</summary>
        UInt32 BlockSamples = 0;
        /// <summary>标志位（采样率索引、声道数、压缩模式等）。</summary>
        UInt32 Flags = 0;
        /// <summary>块总字节数（含 32 字节头）。</summary>
        SizeType BlockSize = 0;
    };

    /// <summary>WavPack 块头解析器。</summary>
    /// <remarks>
    /// 块头固定 32 字节：ckID、ckSize、version、两个单字节索引、total_samples、
    /// block_index、block_samples、flags、crc。ckSize 不含前 8 字节，
    /// 因此块总长要加回去，才能定位下一个块。
    /// </remarks>
    class WavPackHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WavPackHeaderParser() = delete;
        /// <summary>解析块头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, WavPackHeader& header)
        {
            if (data == nullptr || length < 32) { return false; }
            if (data[0] != 'w' || data[1] != 'v' || data[2] != 'p' || data[3] != 'k')
            {
                return false;
            }
            WavPackHeader result;
            result.HasMagic = true;
            const UInt32 blockSize = ReadUInt32(data + 4);
            result.BlockSize = static_cast<SizeType>(blockSize) + 8u;
            result.Version = ReadUInt16(data + 8);
            result.TotalSamples = ReadUInt32(data + 12);
            result.BlockSamples = ReadUInt32(data + 20);
            result.Flags = ReadUInt32(data + 24);
            header = std::move(result);
            return true;
        }
        /// <summary>从标志位取声道数。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>声道数（1 或 2）。</returns>
        [[nodiscard]] static UInt32 Channels(const WavPackHeader& header) noexcept
        {
            return (header.Flags & 0x4u) != 0 ? 2u : 1u;
        }
    private:
        /// <summary>读取小端 16 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       (static_cast<UInt16>(data[1]) << 8));
        }
        /// <summary>读取小端 32 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_WAVPACKHEADER_H
