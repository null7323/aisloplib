// ASL/Formats/SpeexHeader.h
// Speex Ogg 头（80 字节）
#ifndef ASL_FORMATS_SPEEXHEADER_H
#define ASL_FORMATS_SPEEXHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Speex 头字段。</summary>
    struct SpeexHeaderFields
    {
        /// <summary>标识串（8 字节，固定为 "Speex"）。</summary>
        String Magic;
        /// <summary>版本串（20 字节，如 "1.2rc1"）。</summary>
        String Version;
        /// <summary>采样率（偏移 36，32 位小端）。</summary>
        UInt32 SampleRate = 0;
        /// <summary>编码模式：0 窄带，1 宽带，2 超宽带。</summary>
        UInt32 Mode = 0;
        /// <summary>码流模式版本（偏移 44）。</summary>
        UInt32 ModeVersion = 0;
        /// <summary>声道数（偏移 48）。</summary>
        UInt32 ChannelCount = 0;
        /// <summary>目标比特率（偏移 52）。</summary>
        UInt32 Bitrate = 0;
        /// <summary>每帧采样数（偏移 56）。</summary>
        UInt32 FrameSize = 0;
        /// <summary>是否启用可变码率（偏移 60）。</summary>
        bool Vbr = false;
    };

    /// <summary>Speex 头解析器。</summary>
    /// <remarks>
    /// Speex 标识头长度固定 80 字节：前 8 字节是 "Speex   "（带尾随空格），
    /// 8-27 字节是版本串，之后是 32 位小端整数序列：版本号、头长度、
    /// 采样率、模式、模式版本、声道数、比特率、帧长、VBR 标志等。
    /// </remarks>
    class SpeexHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SpeexHeader() = delete;
        /// <summary>头部固定字节数。</summary>
        static constexpr SizeType HeaderSize = 80;
        /// <summary>判断是否为 Speex 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配且长度足够返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            const char magic[] = "Speex   ";
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return true;
        }
        /// <summary>解析 Speex 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, SpeexHeaderFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            SpeexHeaderFields result;
            result.Magic = ReadText(data, 0, 8);
            result.Version = ReadText(data, 8, 20);
            result.SampleRate = ReadLittle32(data + 36);
            result.Mode = ReadLittle32(data + 40);
            result.ModeVersion = ReadLittle32(data + 44);
            result.ChannelCount = ReadLittle32(data + 48);
            result.Bitrate = ReadLittle32(data + 52);
            result.FrameSize = ReadLittle32(data + 56);
            result.Vbr = ReadLittle32(data + 60) != 0;
            fields = std::move(result);
            return true;
        }
        /// <summary>判断是否宽带或更宽的模式。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>模式大于等于 1 返回 true。</returns>
        [[nodiscard]] static bool IsWideband(const SpeexHeaderFields& fields) noexcept
        {
            return fields.Mode >= 1;
        }
    private:
        /// <summary>读取定长文本字段，遇 NUL 结束并去掉尾随空格。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="offset">字段起点。</param>
        /// <param name="capacity">字段长度。</param>
        /// <returns>字段文本。</returns>
        static String ReadText(const Byte* data, SizeType offset, SizeType capacity)
        {
            SizeType length = 0;
            while (length < capacity && data[offset + length] != 0) { ++length; }
            while (length > 0 && data[offset + length - 1] == ' ') { --length; }
            String text;
            for (SizeType index = 0; index < length; ++index)
            {
                text.PushBack(static_cast<char>(data[offset + index]));
            }
            return text;
        }
        /// <summary>读取 32 位小端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt32 ReadLittle32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_SPEEXHEADER_H
