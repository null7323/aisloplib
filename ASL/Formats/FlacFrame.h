// ASL/Formats/FlacFrame.h
// FLAC 帧头
#ifndef ASL_FORMATS_FLACFRAME_H
#define ASL_FORMATS_FLACFRAME_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>FLAC 帧头摘要。</summary>
    struct FlacFrameHeader
    {
        /// <summary>块大小（样本数）。</summary>
        UInt32 BlockSize = 0;
        /// <summary>采样率。</summary>
        UInt32 SampleRate = 0;
        /// <summary>声道数。</summary>
        UInt32 Channels = 0;
        /// <summary>位深。</summary>
        UInt32 BitsPerSample = 0;
        /// <summary>帧或样本号（可变块为帧号）。</summary>
        UInt64 Number = 0;
        /// <summary>头长度（字节）。</summary>
        SizeType HeaderSize = 0;
    };

    /// <summary>FLAC 帧头解析器。</summary>
    class FlacFrame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FlacFrame() = delete;
        /// <summary>解析 offset 处的帧头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>同步码正确且字段可读返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SizeType offset,
                          FlacFrameHeader& header) noexcept
        {
            header = FlacFrameHeader();
            if (data == nullptr || offset + 5 > count) { return false; }
            const Byte* p = data + offset;
            if (p[0] != 0xFF || (p[1] & 0xFEu) != 0xF8u) { return false; }
            const UInt8 blockSizeCode = static_cast<UInt8>((p[2] >> 4) & 0x0Fu);
            const UInt8 sampleRateCode = static_cast<UInt8>(p[2] & 0x0Fu);
            const UInt8 channelCode = static_cast<UInt8>((p[3] >> 4) & 0x0Fu);
            const UInt8 sampleSizeCode = static_cast<UInt8>((p[3] >> 1) & 0x07u);
            header.Channels = channelCode < 8 ? static_cast<UInt32>(channelCode + 1) : 2;
            header.BitsPerSample = SampleSize(sampleSizeCode);
            header.SampleRate = SampleRate(sampleRateCode);
            SizeType cursor = offset + 4;
            UInt64 number = 0;
            if (!ReadUtf8(data, count, cursor, number)) { return false; }
            header.Number = number;
            SizeType extra = 0;
            if (blockSizeCode == 6) { extra += 1; }
            else if (blockSizeCode == 7) { extra += 2; }
            if (sampleRateCode == 12) { extra += 1; }
            else if (sampleRateCode == 13 || sampleRateCode == 14) { extra += 2; }
            if (cursor + extra > count) { return false; }
            UInt32 blockSize = 0;
            switch (blockSizeCode)
            {
            case 1: blockSize = 192; break;
            case 2: blockSize = 576; break;
            case 3: blockSize = 1152; break;
            case 4: blockSize = 2304; break;
            case 5: blockSize = 4608; break;
            case 6: blockSize = static_cast<UInt32>(data[cursor]) + 1; break;
            case 7: blockSize = (static_cast<UInt32>(data[cursor]) << 8 | data[cursor + 1]) + 1; break;
            default: blockSize = 0; break;
            }
            if (blockSizeCode >= 8 && blockSizeCode <= 15)
            {
                blockSize = 256u << (blockSizeCode - 8);
            }
            header.BlockSize = blockSize;
            if (sampleRateCode == 12)
            {
                header.SampleRate = static_cast<UInt32>(data[cursor]) * 1000u;
            }
            header.HeaderSize = (cursor + extra) - offset;
            return true;
        }
    private:
        /// <summary>采样位深代码。</summary>
        /// <param name="code">代码。</param>
        /// <returns>位深。</returns>
        [[nodiscard]] static UInt32 SampleSize(UInt8 code) noexcept
        {
            switch (code)
            {
            case 1: return 8;
            case 2: return 12;
            case 4: return 16;
            case 5: return 20;
            case 6: return 24;
            default: return 16;
            }
        }
        /// <summary>采样率代码。</summary>
        /// <param name="code">代码。</param>
        /// <returns>采样率；0 表示由流信息定义。</returns>
        [[nodiscard]] static UInt32 SampleRate(UInt8 code) noexcept
        {
            static const UInt32 kRates[12] = {0, 88200, 176400, 192000, 8000, 16000, 22050,
                                              24000, 32000, 44100, 48000, 96000};
            return code < 12 ? kRates[code] : 0;
        }
        /// <summary>读取 UTF-8 风格编码的帧号。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="cursor">游标（就地推进）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadUtf8(const Byte* data, SizeType count, SizeType& cursor,
                             UInt64& value) noexcept
        {
            if (cursor >= count) { return false; }
            const Byte lead = data[cursor++];
            if ((lead & 0x80u) == 0)
            {
                value = lead;
                return true;
            }
            SizeType extra = 0;
            UInt64 result = 0;
            if ((lead & 0xE0u) == 0xC0u) { extra = 1; result = lead & 0x1Fu; }
            else if ((lead & 0xF0u) == 0xE0u) { extra = 2; result = lead & 0x0Fu; }
            else if ((lead & 0xF8u) == 0xF0u) { extra = 3; result = lead & 0x07u; }
            else if ((lead & 0xFCu) == 0xF8u) { extra = 4; result = lead & 0x03u; }
            else if ((lead & 0xFEu) == 0xFCu) { extra = 5; result = lead & 0x01u; }
            else { return false; }
            if (cursor + extra > count) { return false; }
            for (SizeType index = 0; index < extra; ++index)
            {
                const Byte byte = data[cursor++];
                if ((byte & 0xC0u) != 0x80u) { return false; }
                result = (result << 6) | (byte & 0x3Fu);
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_FLACFRAME_H
