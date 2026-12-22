// ASL/Formats/MpegAudioFrame.h
// MPEG-1/2 Layer III 音频帧头
#ifndef ASL_FORMATS_MPEGAUDIOFRAME_H
#define ASL_FORMATS_MPEGAUDIOFRAME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MPEG Layer III 帧头字段。</summary>
    struct MpegAudioFrameFields
    {
        /// <summary>版本位：3 = MPEG-1，2 = MPEG-2，0 = MPEG-2.5。</summary>
        UInt8 Version = 0;
        /// <summary>层号，恒为 3（Layer III）。</summary>
        UInt8 Layer = 3;
        /// <summary>比特率索引（1-14，0 与 15 非法）。</summary>
        UInt8 BitrateIndex = 0;
        /// <summary>采样率索引（0-2，3 非法）。</summary>
        UInt8 SampleRateIndex = 0;
        /// <summary>声道模式：0 立体声，1 联合立体声，2 双声道，3 单声道。</summary>
        UInt8 ChannelMode = 0;
        /// <summary>比特率，单位 kbps。</summary>
        UInt32 BitrateKbps = 0;
        /// <summary>采样率，单位 Hz。</summary>
        UInt32 SampleRate = 0;
        /// <summary>帧填充位。</summary>
        bool Padding = false;
        /// <summary>整帧字节数（含 4 字节帧头）。</summary>
        UInt32 FrameLength = 0;
    };

    /// <summary>MPEG Layer III 帧头解析器。</summary>
    /// <remarks>
    /// 帧头 4 字节：11 位同步字 0x7FF、2 位版本、2 位层、1 位保护、4 位比特率索引、
    /// 2 位采样率索引、1 位填充、1 位私有、2 位声道模式。本类只接受 Layer III；
    /// 帧长按 144*比特率/采样率+填充 计算，MPEG-2/2.5 的 Layer III 系数为 72。
    /// </remarks>
    class MpegAudioFrame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MpegAudioFrame() = delete;
        /// <summary>判断 4 字节是否为合法 Layer III 帧头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            if (data[0] != 0xFF || (data[1] & 0xE0) != 0xE0) { return false; }
            if (((data[1] >> 3) & 0x03) == 1) { return false; }
            if (((data[1] >> 1) & 0x03) != 1) { return false; }
            const UInt8 bitrate = (data[2] >> 4) & 0x0F;
            if (bitrate == 0 || bitrate == 15) { return false; }
            return ((data[2] >> 2) & 0x03) != 3;
        }
        /// <summary>解析帧头并计算帧长。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>合法帧头返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, MpegAudioFrameFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            MpegAudioFrameFields result;
            result.Version = static_cast<UInt8>((data[1] >> 3) & 0x03);
            result.BitrateIndex = static_cast<UInt8>((data[2] >> 4) & 0x0F);
            result.SampleRateIndex = static_cast<UInt8>((data[2] >> 2) & 0x03);
            result.ChannelMode = static_cast<UInt8>((data[3] >> 6) & 0x03);
            result.Padding = ((data[2] >> 1) & 0x01) != 0;
            result.BitrateKbps = BitrateFor(result.Version, result.BitrateIndex);
            result.SampleRate = SampleRateFor(result.Version, result.SampleRateIndex);
            const UInt32 coefficient = result.Version == 3 ? 144u : 72u;
            result.FrameLength = coefficient * result.BitrateKbps * 1000u / result.SampleRate;
            if (result.Padding) { ++result.FrameLength; }
            fields = std::move(result);
            return true;
        }
        /// <summary>由声道模式求声道数。</summary>
        /// <param name="channelMode">声道模式位（0-3）。</param>
        /// <returns>单声道返回 1，其余返回 2。</returns>
        [[nodiscard]] static UInt32 ChannelCount(UInt8 channelMode) noexcept
        {
            return channelMode == 3 ? 1u : 2u;
        }
    private:
        /// <summary>查表求采样率。</summary>
        /// <param name="version">版本位。</param>
        /// <param name="index">采样率索引。</param>
        /// <returns>采样率 Hz。</returns>
        static UInt32 SampleRateFor(UInt8 version, UInt8 index) noexcept
        {
            const UInt32 mpeg1[3] = {44100u, 48000u, 32000u};
            const UInt32 mpeg2[3] = {22050u, 24000u, 16000u};
            const UInt32 mpeg25[3] = {11025u, 12000u, 8000u};
            if (index > 2) { return 0; }
            if (version == 3) { return mpeg1[index]; }
            return version == 2 ? mpeg2[index] : mpeg25[index];
        }
        /// <summary>查表求比特率。</summary>
        /// <param name="version">版本位。</param>
        /// <param name="index">比特率索引。</param>
        /// <returns>比特率 kbps。</returns>
        static UInt32 BitrateFor(UInt8 version, UInt8 index) noexcept
        {
            const UInt16 mpeg1[15] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
            const UInt16 mpeg2[15] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
            if (index > 14) { return 0; }
            return version == 3 ? mpeg1[index] : mpeg2[index];
        }
    };
}
#endif  // ASL_FORMATS_MPEGAUDIOFRAME_H
