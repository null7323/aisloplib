// ASL/Formats/MidiFileHeader.h
// SMF 头与音轨块
#ifndef ASL_FORMATS_MIDIFILEHEADER_H
#define ASL_FORMATS_MIDIFILEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SMF 文件头摘要。</summary>
    struct MidiFileHeader
    {
        /// <summary>是否命中 MThd 标识。</summary>
        bool HasMagic = false;
        /// <summary>格式类型（0 单轨、1 多轨同步、2 多序列）。</summary>
        UInt16 Format = 0;
        /// <summary>音轨块个数。</summary>
        UInt16 TrackCount = 0;
        /// <summary>时间分割（正数表示每四分音符的 tick 数）。</summary>
        UInt16 Division = 0;
        /// <summary>头长度（通常 6）。</summary>
        UInt32 HeaderLength = 0;
    };

    /// <summary>SMF 音轨块头。</summary>
    struct MidiTrackChunk
    {
        /// <summary>是否命中 MTrk 标识。</summary>
        bool HasMagic = false;
        /// <summary>块体字节数。</summary>
        UInt32 Length = 0;
        /// <summary>块体起始偏移。</summary>
        SizeType DataOffset = 0;
    };

    /// <summary>SMF 解析器。</summary>
    /// <remarks>
    /// 头块是 "MThd" + 长度（大端，通常 6）+ 格式 + 音轨数 + 时间分割；
    /// 音轨块是 "MTrk" + 长度 + 事件流。长度字段决定跳过多少字节，
    /// 因此即使事件流内容不解码，也能安全地逐块遍历整个文件。
    /// </remarks>
    class MidiFileHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MidiFileHeaderParser() = delete;
        /// <summary>解析头块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseHeader(const Byte* data, SizeType length, MidiFileHeader& header)
        {
            if (data == nullptr || length < 14) { return false; }
            if (data[0] != 'M' || data[1] != 'T' || data[2] != 'h' || data[3] != 'd')
            {
                return false;
            }
            MidiFileHeader result;
            result.HasMagic = true;
            result.HeaderLength = ReadUInt32(data + 4);
            result.Format = ReadUInt16(data + 8);
            result.TrackCount = ReadUInt16(data + 10);
            result.Division = ReadUInt16(data + 12);
            header = std::move(result);
            return true;
        }
        /// <summary>在给定偏移处解析音轨块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">块起点。</param>
        /// <param name="track">输出音轨块。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseTrack(const Byte* data, SizeType length, SizeType offset,
                               MidiTrackChunk& track)
        {
            if (data == nullptr || offset + 8 > length) { return false; }
            if (data[offset] != 'M' || data[offset + 1] != 'T' || data[offset + 2] != 'r' ||
                data[offset + 3] != 'k')
            {
                return false;
            }
            MidiTrackChunk result;
            result.HasMagic = true;
            result.Length = ReadUInt32(data + offset + 4);
            result.DataOffset = offset + 8;
            if (result.DataOffset + result.Length > length) { return false; }
            track = std::move(result);
            return true;
        }
    private:
        /// <summary>读取大端 16 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
        /// <summary>读取大端 32 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_MIDIFILEHEADER_H
