// ASL/Formats/JpegSegment.h
// JPEG 段结构
#ifndef ASL_FORMATS_JPEGSEGMENT_H
#define ASL_FORMATS_JPEGSEGMENT_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>一个 JPEG 段。</summary>
    struct JpegMarkerSegment
    {
        /// <summary>标记字节（不含 0xFF 前缀）。</summary>
        UInt8 Marker = 0;
        /// <summary>段长度（含长度字段自身，独立标记为 0）。</summary>
        UInt16 Length = 0;
        /// <summary>段体起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>下一个段的偏移。</summary>
        SizeType NextOffset = 0;
        /// <summary>是否为独立标记（无长度字段）。</summary>
        bool Standalone = false;
    };

    /// <summary>JPEG 段解析器。</summary>
    /// <remarks>
    /// 段以 0xFF 加标记开始，标记之前可以有任意多个 0xFF 填充。
    /// 大部分标记后面紧跟 2 字节长度（含自身），但 TEM(0x01) 与 RST0..RST7(0xD0..0xD7)
    /// 以及 SOI/EOI 是独立标记，没有长度字段，跳转方式不同。
    /// </remarks>
    class JpegSegmentParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JpegSegmentParser() = delete;
        /// <summary>检查 SOI 标记。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>以 FFD8 开头返回 true。</returns>
        [[nodiscard]] static bool HasSoi(const Byte* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 2 && data[0] == 0xFF && data[1] == 0xD8;
        }
        /// <summary>在给定偏移处解析一个段。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">段起点（应指向 0xFF）。</param>
        /// <param name="segment">输出段信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseSegment(const Byte* data, SizeType length, SizeType offset,
                                 JpegMarkerSegment& segment)
        {
            if (data == nullptr || offset + 2 > length) { return false; }
            SizeType cursor = offset;
            while (cursor < length && data[cursor] == 0xFF) { ++cursor; }
            if (cursor >= length) { return false; }
            JpegMarkerSegment result;
            result.Marker = data[cursor];
            ++cursor;
            const UInt8 marker = result.Marker;
            if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD9))
            {
                result.Standalone = true;
                result.Length = 0;
                result.DataOffset = cursor;
                result.NextOffset = cursor;
                segment = result;
                return true;
            }
            if (cursor + 2 > length) { return false; }
            result.Length = static_cast<UInt16>((static_cast<UInt16>(data[cursor]) << 8) |
                                               data[cursor + 1]);
            if (result.Length < 2) { return false; }
            result.DataOffset = cursor + 2;
            result.NextOffset = cursor + result.Length;
            if (result.NextOffset > length) { return false; }
            segment = result;
            return true;
        }
        /// <summary>判断是否为帧起始标记（C0..CF，排除 C4/D8/CC 之外的伪起始）。</summary>
        /// <param name="marker">标记字节。</param>
        /// <returns>是 SOFn 返回 true。</returns>
        [[nodiscard]] static bool IsStartOfFrame(UInt8 marker) noexcept
        {
            return marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 &&
                   marker != 0xCC;
        }
    };
}
#endif  // ASL_FORMATS_JPEGSEGMENT_H
