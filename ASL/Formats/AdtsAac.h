// ASL/Formats/AdtsAac.h
// ADTS AAC 帧头
#ifndef ASL_FORMATS_ADTSAAC_H
#define ASL_FORMATS_ADTSAAC_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>ADTS 帧头信息。</summary>
    struct AdtsHeader
    {
        /// <summary>MPEG 版本（0 = MPEG-4，1 = MPEG-2）。</summary>
        UInt8 MpegVersion = 0;
        /// <summary>是否带 CRC（protection_absent 取反）。</summary>
        bool HasCrc = false;
        /// <summary>profile（0 = Main，1 = LC，2 = SSR）。</summary>
        UInt8 Profile = 0;
        /// <summary>采样率（Hz）；未知为 0。</summary>
        UInt32 SampleRate = 0;
        /// <summary>声道配置。</summary>
        UInt8 ChannelConfig = 0;
        /// <summary>帧长度（含头部）。</summary>
        UInt16 FrameLength = 0;
        /// <summary>帧内 AAC 数据长度。</summary>
        UInt16 PayloadLength = 0;
        /// <summary>缓冲区充满度（0x7FF 表示可变码率）。</summary>
        UInt16 BufferFullness = 0;
        /// <summary>每帧 AAC 帧数（0 表示 1 帧）。</summary>
        UInt8 RawDataBlocks = 0;
    };

    /// <summary>ADTS 帧头解析器。</summary>
    class AdtsAac final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AdtsAac() = delete;
        /// <summary>解析 offset 处的 ADTS 帧头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="header">输出帧头。</param>
        /// <returns>头部合法返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SizeType offset, AdtsHeader& header) noexcept
        {
            header = AdtsHeader();
            if (data == nullptr || offset + 7 > count) { return false; }
            const Byte* p = data + offset;
            if (p[0] != 0xFF || (p[1] & 0xF0) != 0xF0) { return false; }
            if ((p[1] & 0x06) != 0) { return false; }
            header.MpegVersion = static_cast<UInt8>((p[1] >> 3) & 0x01);
            header.HasCrc = (p[1] & 0x01) == 0;
            header.Profile = static_cast<UInt8>((p[2] >> 6) & 0x03);
            const UInt8 frequencyIndex = static_cast<UInt8>((p[2] >> 2) & 0x0F);
            header.SampleRate = SampleRateOf(frequencyIndex);
            header.ChannelConfig = static_cast<UInt8>(((p[2] & 0x01) << 2) | ((p[3] >> 6) & 0x03));
            header.FrameLength = static_cast<UInt16>(((p[3] & 0x03) << 11) | (p[4] << 3)
                                                    | ((p[5] >> 5) & 0x07));
            header.BufferFullness = static_cast<UInt16>(((p[5] & 0x1F) << 6) | ((p[6] >> 2) & 0x3F));
            header.RawDataBlocks = static_cast<UInt8>(p[6] & 0x03);
            const SizeType headerSize = header.HasCrc ? 9 : 7;
            if (header.FrameLength < headerSize) { return false; }
            header.PayloadLength = static_cast<UInt16>(header.FrameLength - headerSize);
            return true;
        }
        /// <summary>统计从 offset 起连续有效的帧数。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>帧数。</returns>
        static SizeType CountFrames(const Byte* data, SizeType count) noexcept
        {
            SizeType total = 0;
            SizeType offset = 0;
            AdtsHeader header;
            while (offset + 7 <= count)
            {
                if (!Parse(data, count, offset, header)) { break; }
                ++total;
                offset += header.FrameLength;
            }
            return total;
        }
        /// <summary>采样率索引转频率。</summary>
        /// <param name="index">索引 0-12。</param>
        /// <returns>频率（Hz）；未知返回 0。</returns>
        [[nodiscard]] static UInt32 SampleRateOf(UInt8 index) noexcept
        {
            static const UInt32 kRates[13] = {96000, 88200, 64000, 48000, 44100, 32000, 24000,
                                              22050, 16000, 12000, 11025, 8000, 7350};
            return index < 13 ? kRates[index] : 0;
        }
    };
}
#endif  // ASL_FORMATS_ADTSAAC_H
