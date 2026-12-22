// ASL/Formats/OpusHead.h
// Ogg Opus 标识头
#ifndef ASL_FORMATS_OPUSHEAD_H
#define ASL_FORMATS_OPUSHEAD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OpusHead 头字段。</summary>
    struct OpusHeadInfo
    {
        /// <summary>头部版本（当前为 1）。</summary>
        UInt8 Version = 1;
        /// <summary>声道数。</summary>
        UInt8 ChannelCount = 0;
        /// <summary>解码前应丢弃的采样数（16 位小端）。</summary>
        UInt16 PreSkip = 0;
        /// <summary>原始输入采样率（32 位小端）。</summary>
        UInt32 InputSampleRate = 0;
        /// <summary>输出增益（Q7.8 定点，16 位小端）。</summary>
        Int16 OutputGain = 0;
        /// <summary>声道映射族。</summary>
        UInt8 MappingFamily = 0;
    };

    /// <summary>Ogg Opus 标识头解析器。</summary>
    /// <remarks>
    /// OpusHead 包固定以 8 字节魔数 "OpusHead" 开头，随后依次是 1 字节版本、
    /// 1 字节声道数、2 字节预跳过采样数（小端）、4 字节输入采样率（小端）、
    /// 2 字节输出增益（小端）、1 字节映射族，最后是随映射族变化的映射表。
    /// 前 19 字节是解析所需的最小长度。
    /// </remarks>
    class OpusHeadParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpusHeadParser() = delete;
        /// <summary>标识头的最小字节数。</summary>
        static constexpr SizeType HeaderSize = 19;
        /// <summary>判断是否为 OpusHead 标识头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数与长度都满足返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            const char magic[] = "OpusHead";
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return true;
        }
        /// <summary>解析 OpusHead。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, OpusHeadInfo& info)
        {
            if (!IsValid(data, length)) { return false; }
            OpusHeadInfo result;
            result.Version = data[8];
            result.ChannelCount = data[9];
            result.PreSkip = ReadLittle16(data + 10);
            result.InputSampleRate = ReadLittle32(data + 12);
            result.OutputGain = static_cast<Int16>(ReadLittle16(data + 16));
            result.MappingFamily = data[18];
            info = std::move(result);
            return true;
        }
        /// <summary>判断是否为立体声。</summary>
        /// <param name="info">头字段。</param>
        /// <returns>声道数为 2 返回 true。</returns>
        [[nodiscard]] static bool IsStereo(const OpusHeadInfo& info) noexcept
        {
            return info.ChannelCount == 2;
        }
    private:
        /// <summary>读取 16 位小端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt16 ReadLittle16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       static_cast<UInt16>(static_cast<UInt16>(data[1]) << 8));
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
#endif  // ASL_FORMATS_OPUSHEAD_H
