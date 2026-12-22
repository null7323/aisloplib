// ASL/Formats/DicomHeader.h
// DICOM 文件头与数据元素
#ifndef ASL_FORMATS_DICOMHEADER_H
#define ASL_FORMATS_DICOMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DICOM 文件头摘要。</summary>
    struct DicomHeader
    {
        /// <summary>第 128 字节处是否命中 DICM 标识。</summary>
        bool HasMagic = false;
        /// <summary>首个数据元素相对文件起点的偏移。</summary>
        SizeType FirstElementOffset = 0;
    };

    /// <summary>DICOM 数据元素头。</summary>
    struct DicomDataElement
    {
        /// <summary>组号。</summary>
        UInt16 Group = 0;
        /// <summary>元素号。</summary>
        UInt16 Element = 0;
        /// <summary>值表示（如 PN、UI、OB）。</summary>
        String ValueRepresentation;
        /// <summary>值长度（0xFFFFFFFF 表示未定长序列）。</summary>
        UInt32 Length = 0;
        /// <summary>值起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>下一个元素偏移。</summary>
        SizeType NextOffset = 0;
    };

    /// <summary>DICOM 解析器。</summary>
    /// <remarks>
    /// 文件前 128 字节是导言，第 128..131 字节必须是 "DICM"。之后每个元素是
    /// 组号、元素号、值表示、长度（均小端）。显式 VR 下 OB/OW/SQ/UN 会多出
    /// 2 字节保留位与 4 字节长度，其余 VR 的长度只有 2 字节，必须分开处理。
    /// </remarks>
    class DicomHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DicomHeaderParser() = delete;
        /// <summary>检查并解析文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>命中 DICM 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, DicomHeader& header)
        {
            if (data == nullptr || length < 132) { return false; }
            if (data[128] != 'D' || data[129] != 'I' || data[130] != 'C' || data[131] != 'M')
            {
                return false;
            }
            DicomHeader result;
            result.HasMagic = true;
            result.FirstElementOffset = 132;
            header = std::move(result);
            return true;
        }
        /// <summary>解析一个数据元素头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">元素起点。</param>
        /// <param name="explicitVr">是否显式 VR。</param>
        /// <param name="element">输出元素。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseElement(const Byte* data, SizeType length, SizeType offset, bool explicitVr,
                                 DicomDataElement& element)
        {
            if (data == nullptr || offset + 8 > length) { return false; }
            DicomDataElement result;
            result.Group = static_cast<UInt16>(data[offset] | (static_cast<UInt16>(data[offset + 1]) << 8));
            result.Element = static_cast<UInt16>(data[offset + 2] |
                                                 (static_cast<UInt16>(data[offset + 3]) << 8));
            SizeType cursor = offset + 4;
            if (explicitVr)
            {
                for (SizeType index = 0; index < 2; ++index)
                {
                    const Byte value = data[cursor + index];
                    if (value < 'A' || value > 'Z') { return false; }
                    result.ValueRepresentation.PushBack(static_cast<char>(value));
                }
                cursor += 2;
                const bool longForm = result.ValueRepresentation == String(StringView("OB")) ||
                                      result.ValueRepresentation == String(StringView("OW")) ||
                                      result.ValueRepresentation == String(StringView("SQ")) ||
                                      result.ValueRepresentation == String(StringView("UN"));
                if (longForm)
                {
                    if (cursor + 6 > length) { return false; }
                    result.Length = ReadUInt32(data + cursor + 2);
                    cursor += 6;
                }
                else
                {
                    if (cursor + 2 > length) { return false; }
                    result.Length = static_cast<UInt32>(data[cursor]) |
                                    (static_cast<UInt32>(data[cursor + 1]) << 8);
                    cursor += 2;
                }
            }
            else
            {
                if (cursor + 4 > length) { return false; }
                result.Length = ReadUInt32(data + cursor);
                cursor += 4;
            }
            result.DataOffset = cursor;
            const SizeType advance = result.Length == 0xFFFFFFFFu ? 0 : result.Length;
            result.NextOffset = cursor + advance;
            element = std::move(result);
            return true;
        }
    private:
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
#endif  // ASL_FORMATS_DICOMHEADER_H
