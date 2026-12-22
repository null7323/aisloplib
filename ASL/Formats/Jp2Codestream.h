// ASL/Formats/Jp2Codestream.h
// JPEG 2000 码流头（SOC + SIZ）
#ifndef ASL_FORMATS_JP2CODESTREAM_H
#define ASL_FORMATS_JP2CODESTREAM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JPEG 2000 码流头字段。</summary>
    struct Jp2CodestreamFields
    {
        /// <summary>编码风格（SIZ 段的 Rsiz）。</summary>
        UInt16 Rsiz = 0;
        /// <summary>参考网格宽度（SIZ 段的 Xsiz）。</summary>
        UInt32 Width = 0;
        /// <summary>参考网格高度（SIZ 段的 Ysiz）。</summary>
        UInt32 Height = 0;
        /// <summary>分量个数（SIZ 段的 Csiz）。</summary>
        UInt16 Components = 0;
    };

    /// <summary>JPEG 2000 码流头解析器。</summary>
    /// <remarks>
    /// 码流以 SOC 标记 0xFF4F 开头，紧跟 SIZ 段：0xFF51 标记、2 字节大端段长
    /// Lsiz、2 字节 Rsiz、4 字节 Xsiz、4 字节 Ysiz、4 字节 XOsiz、4 字节 YOsiz
    /// 以及瓦片与分量参数；Csiz（2 字节）位于段内偏移 38，即文件偏移 40。
    /// 本类只取 Rsiz、Xsiz、Ysiz、Csiz，不解析分量位深与子采样。
    /// </remarks>
    class Jp2Codestream final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Jp2Codestream() = delete;
        /// <summary>解析所需的最小字节数。</summary>
        static constexpr SizeType HeaderSize = 42;
        /// <summary>判断是否为裸码流（以 SOC 开头）。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前两字节为 0xFF4F 返回 true。</returns>
        static bool IsRawCodestream(const Byte* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 2 && data[0] == 0xFF && data[1] == 0x4F;
        }
        /// <summary>判断码流头是否完整可用。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>SOC 与 SIZ 标记都存在返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            return IsRawCodestream(data, length) && length >= HeaderSize &&
                   data[2] == 0xFF && data[3] == 0x51;
        }
        /// <summary>解析 SOC 与 SIZ 段。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Jp2CodestreamFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            Jp2CodestreamFields result;
            result.Rsiz = ReadBig16(data + 6);
            result.Width = ReadBig32(data + 8);
            result.Height = ReadBig32(data + 12);
            result.Components = ReadBig16(data + 40);
            fields = std::move(result);
            return true;
        }
        /// <summary>求 SIZ 段声明的段长。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>段长；缓冲不足返回 0。</returns>
        [[nodiscard]] static UInt16 SegmentLength(const Byte* data, SizeType length) noexcept
        {
            return data == nullptr || length < 6 ? 0 : ReadBig16(data + 4);
        }
    private:
        /// <summary>读取 16 位大端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt16 ReadBig16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(static_cast<UInt16>(data[0]) << 8) |
                                       static_cast<UInt16>(data[1]));
        }
        /// <summary>读取 32 位大端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_JP2CODESTREAM_H
