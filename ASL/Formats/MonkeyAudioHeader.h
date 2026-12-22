// ASL/Formats/MonkeyAudioHeader.h
// Monkey's Audio 文件头
#ifndef ASL_FORMATS_MONKEYAUDIOHEADER_H
#define ASL_FORMATS_MONKEYAUDIOHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>Monkey's Audio 头摘要。</summary>
    struct MonkeyAudioHeader
    {
        /// <summary>是否命中 MAC 标识。</summary>
        bool HasMagic = false;
        /// <summary>格式版本（如 3980）。</summary>
        UInt16 Version = 0;
        /// <summary>描述符字节数。</summary>
        UInt32 DescriptorBytes = 0;
        /// <summary>头部字节数。</summary>
        UInt32 HeaderBytes = 0;
        /// <summary>压缩等级（1000 普通、2000 快速、3000 高压缩）。</summary>
        UInt16 CompressionLevel = 0;
        /// <summary>每帧块数。</summary>
        UInt32 BlocksPerFrame = 0;
        /// <summary>总帧数。</summary>
        UInt32 TotalFrames = 0;
        /// <summary>位深。</summary>
        UInt16 BitsPerSample = 0;
        /// <summary>声道数。</summary>
        UInt16 Channels = 0;
        /// <summary>采样率。</summary>
        UInt32 SampleRate = 0;
    };

    /// <summary>Monkey's Audio 头解析器。</summary>
    /// <remarks>
    /// 魔数是 "MAC " 加 16 位版本；3.98 起版本号大于 3980 的文件在固定 6 字节之后
    /// 跟一个变长描述符，描述符长度写在偏移 8 处，音频头随后开始。
    /// 因此必须先读描述符长度，再按它跳到压缩参数区。
    /// </remarks>
    class MonkeyAudioHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MonkeyAudioHeaderParser() = delete;
        /// <summary>解析文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, MonkeyAudioHeader& header)
        {
            if (data == nullptr || length < 6) { return false; }
            if (data[0] != 'M' || data[1] != 'A' || data[2] != 'C' || data[3] != ' ')
            {
                return false;
            }
            MonkeyAudioHeader result;
            result.HasMagic = true;
            result.Version = ReadUInt16(data + 4);
            if (result.Version >= 3980)
            {
                if (length < 12) { return false; }
                result.DescriptorBytes = ReadUInt32(data + 8);
                if (length >= 24)
                {
                    result.HeaderBytes = ReadUInt32(data + 12);
                }
                const SizeType headerStart = 6 + static_cast<SizeType>(result.DescriptorBytes);
                if (headerStart + 24 > length) { return false; }
                result.CompressionLevel = ReadUInt16(data + headerStart);
                result.BlocksPerFrame = ReadUInt32(data + headerStart + 4);
                result.TotalFrames = ReadUInt32(data + headerStart + 12);
                result.BitsPerSample = ReadUInt16(data + headerStart + 16);
                result.Channels = ReadUInt16(data + headerStart + 18);
                result.SampleRate = ReadUInt32(data + headerStart + 20);
            }
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否为高压缩等级。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>压缩等级为 3000 返回 true。</returns>
        [[nodiscard]] static bool IsHighCompression(const MonkeyAudioHeader& header) noexcept
        {
            return header.CompressionLevel == 3000;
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
#endif  // ASL_FORMATS_MONKEYAUDIOHEADER_H
