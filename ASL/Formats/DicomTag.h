// ASL/Formats/DicomTag.h
// DICOM 数据元素（显式/隐式 VR）
#ifndef ASL_FORMATS_DICOMTAG_H
#define ASL_FORMATS_DICOMTAG_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>DICOM 数据元素。</summary>
    struct DicomElement
    {
        /// <summary>组号。</summary>
        UInt16 Group = 0;
        /// <summary>元素号。</summary>
        UInt16 Element = 0;
        /// <summary>VR（显式 VR 时的两个字符；隐式 VR 为空）。</summary>
        char Vr[2] = {' ', ' '};
        /// <summary>值长度。</summary>
        UInt32 Length = 0;
        /// <summary>值在输入中的偏移。</summary>
        SizeType ValueOffset = 0;
        /// <summary>元素总长度（含头部）。</summary>
        SizeType TotalSize = 0;
    };

    /// <summary>DICOM 数据元素解析器。</summary>
    class DicomTag final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DicomTag() = delete;
        /// <summary>解析一个数据元素头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="element">输出元素。</param>
        /// <param name="explicitVr">是否显式 VR（DICOM 3.0 默认）。</param>
        /// <param name="littleEndian">是否小端。</param>
        /// <returns>头部完整返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SizeType offset, DicomElement& element,
                          bool explicitVr = true, bool littleEndian = true) noexcept
        {
            if (data == nullptr || offset + 8 > count) { return false; }
            element = DicomElement();
            element.Group = Read16(data + offset, littleEndian);
            element.Element = Read16(data + offset + 2, littleEndian);
            SizeType headerSize = 8;
            if (explicitVr)
            {
                element.Vr[0] = static_cast<char>(data[offset + 4]);
                element.Vr[1] = static_cast<char>(data[offset + 5]);
                if (IsLongVr(element.Vr))
                {
                    if (offset + 12 > count) { return false; }
                    element.Length = Read32(data + offset + 8, littleEndian);
                    headerSize = 12;
                }
                else
                {
                    element.Length = Read16(data + offset + 6, littleEndian);
                }
            }
            else
            {
                element.Length = Read32(data + offset + 4, littleEndian);
            }
            if (offset + headerSize + element.Length > count)
            {
                // 未定义长度（0xFFFFFFFF）或截断：只返回头部信息。
                if (element.Length != 0xFFFFFFFFu) { return false; }
                element.Length = 0;
            }
            element.ValueOffset = offset + headerSize;
            element.TotalSize = headerSize + element.Length;
            return true;
        }
        /// <summary>是否为组长度元素（组号偶数、元素号 0x0000）。</summary>
        /// <param name="element">元素。</param>
        /// <returns>是组长度返回 true。</returns>
        [[nodiscard]] static bool IsGroupLength(const DicomElement& element) noexcept
        {
            return (element.Group & 1u) == 0u && element.Element == 0x0000;
        }
        /// <summary>是否为私有元素（组号为奇数）。</summary>
        /// <param name="element">元素。</param>
        /// <returns>私有返回 true。</returns>
        [[nodiscard]] static bool IsPrivate(const DicomElement& element) noexcept
        {
            return (element.Group & 1u) != 0u;
        }
        /// <summary>统计缓冲中可连续解析的元素个数。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="explicitVr">是否显式 VR。</param>
        /// <param name="littleEndian">是否小端。</param>
        /// <returns>元素个数。</returns>
        static SizeType CountElements(const Byte* data, SizeType count, bool explicitVr = true,
                                      bool littleEndian = true) noexcept
        {
            SizeType total = 0;
            SizeType offset = 0;
            DicomElement element;
            while (offset < count)
            {
                if (!Parse(data, count, offset, element, explicitVr, littleEndian)) { break; }
                if (element.TotalSize == 0) { break; }
                ++total;
                offset += element.TotalSize;
            }
            return total;
        }
    private:
        /// <summary>读 16 位。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="littleEndian">是否小端。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* source, bool littleEndian) noexcept
        {
            return littleEndian ? static_cast<UInt16>(source[0] | (source[1] << 8))
                                : static_cast<UInt16>((source[0] << 8) | source[1]);
        }
        /// <summary>读 32 位。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="littleEndian">是否小端。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source, bool littleEndian) noexcept
        {
            if (littleEndian)
            {
                return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                    | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
            }
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
        /// <summary>是否为 32 位长度的 VR（OB/OW/OF/SQ/UT/UN）。</summary>
        /// <param name="vr">VR 两字符。</param>
        /// <returns>长 VR 返回 true。</returns>
        [[nodiscard]] static bool IsLongVr(const char* vr) noexcept
        {
            return (vr[0] == 'O' && (vr[1] == 'B' || vr[1] == 'W' || vr[1] == 'F'))
                || (vr[0] == 'S' && vr[1] == 'Q') || (vr[0] == 'U' && (vr[1] == 'T' || vr[1] == 'N'));
        }
    };
}
#endif  // ASL_FORMATS_DICOMTAG_H
