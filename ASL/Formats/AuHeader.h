// ASL/Formats/AuHeader.h
// Sun/NeXT au 音频头
#ifndef ASL_FORMATS_AUHEADER_H
#define ASL_FORMATS_AUHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>au 文件头摘要。</summary>
    struct AuFileHeader
    {
        /// <summary>是否命中 .snd 魔数。</summary>
        bool HasMagic = false;
        /// <summary>数据起始偏移。</summary>
        UInt32 DataOffset = 0;
        /// <summary>数据长度（0xFFFFFFFF 表示未知）。</summary>
        UInt32 DataSize = 0;
        /// <summary>编码方式（1 μ-law、2 8 位线性、3 16 位线性 ...）。</summary>
        UInt32 Encoding = 0;
        /// <summary>采样率。</summary>
        UInt32 SampleRate = 0;
        /// <summary>声道数。</summary>
        UInt32 Channels = 0;
        /// <summary>音色提示文本（注解区）。</summary>
        String Annotation;
    };

    /// <summary>au 头解析器。</summary>
    /// <remarks>
    /// 所有字段都是大端 32 位整数：魔数 ".snd"、数据偏移、数据长度、编码、
    /// 采样率、声道数。数据偏移通常为 24 或更大，超出的部分常常是注解文本，
    /// 因此把 28 字节到数据偏移之间的内容当作注释读出，便于展示来源信息。
    /// </remarks>
    class AuHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AuHeaderParser() = delete;
        /// <summary>解析 au 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AuFileHeader& header)
        {
            if (data == nullptr || length < 24) { return false; }
            if (data[0] != '.' || data[1] != 's' || data[2] != 'n' || data[3] != 'd')
            {
                return false;
            }
            AuFileHeader result;
            result.HasMagic = true;
            result.DataOffset = ReadUInt32(data + 4);
            result.DataSize = ReadUInt32(data + 8);
            result.Encoding = ReadUInt32(data + 12);
            result.SampleRate = ReadUInt32(data + 16);
            result.Channels = ReadUInt32(data + 20);
            if (result.DataOffset > 24 && result.DataOffset <= length)
            {
                for (SizeType index = 24; index < result.DataOffset; ++index)
                {
                    const Byte value = data[index];
                    if (value == 0) { break; }
                    result.Annotation.PushBack(static_cast<char>(value));
                }
            }
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否为未压缩的 16 位线性 PCM。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>编码为 3 返回 true。</returns>
        [[nodiscard]] static bool IsLinear16(const AuFileHeader& header) noexcept
        {
            return header.Encoding == 3;
        }
    private:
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
#endif  // ASL_FORMATS_AUHEADER_H
