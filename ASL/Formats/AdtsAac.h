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

        public:
        /// <summary>将 8 位通道量化到 16 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize4(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 8u) / 17u * 17u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>将 8 位通道量化到 32 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize5(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 4u) / 9u * 9u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>定点近似感知亮度（77R + 150G + 29B 右移 8 位）。</summary>
        /// <param name="red">红通道。</param>
        /// <param name="green">绿通道。</param>
        /// <param name="blue">蓝通道。</param>
        /// <returns>近似亮度（0 到 255）。</returns>
        [[nodiscard]] static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
        {
            return static_cast<UInt8>((77u * red + 150u * green + 29u * blue) >> 8);
        }

        /// <summary>无溢出取平均（适合 16 位通道或深度值）。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>平均值。</returns>
        [[nodiscard]] static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt32>(left) + right) >> 1);
        }

        /// <summary>基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。</summary>
        /// <param name="ratio">正幅值比。</param>
        /// <returns>近似分贝值；非正数返回 -300。</returns>
        [[nodiscard]] static double ApproxDecibel(double ratio) noexcept
        {
            if (!(ratio > 0.0)) { return -300.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = ratio;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double m = value.asDouble;
            const double s = (m - 1.0) / (m + 1.0);
            const double s2 = s * s;
            const double log2 = static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
            return 6.020599913279624 * log2;
        }

    };
}
#endif  // ASL_FORMATS_ADTSAAC_H
