// ASL/Formats/GeoTiffTag.h
// GeoTIFF 键目录标签（34735）的读取
#ifndef ASL_FORMATS_GEOTIFFTAG_H
#define ASL_FORMATS_GEOTIFFTAG_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>GeoKey 目录字段。</summary>
    struct GeoTiffTagInfo
    {
        /// <summary>键目录版本，固定为 1。</summary>
        UInt16 DirectoryVersion = 0;
        /// <summary>键修订主版本，固定为 1。</summary>
        UInt16 KeyRevision = 0;
        /// <summary>键修订次版本，通常为 0。</summary>
        UInt16 MinorRevision = 0;
        /// <summary>GeoKey 条目数量。</summary>
        UInt16 KeyCount = 0;
        /// <summary>首个键的编号（1024 为 GTModelTypeGeoKey）。</summary>
        UInt16 FirstKeyId = 0;
        /// <summary>首个键的值来源标签，0 表示值直接写在 Value 中。</summary>
        UInt16 FirstTagLocation = 0;
        /// <summary>首个键的值个数。</summary>
        UInt16 FirstCount = 0;
        /// <summary>首个键的值，或指向其他 TIFF 标签的偏移。</summary>
        UInt16 FirstValue = 0;
    };

    /// <summary>GeoTIFF 键目录解析器。</summary>
    /// <remarks>
    /// GeoKeyDirectoryTag（34735）是 UInt16 数组：前 4 个元素为版本、修订与
    /// 键数量，之后每个键占 4 个 UInt16（键编号、值来源标签、值个数、值）。
    /// 本解析器只读取头部与首个键，足以判断坐标系是否写入文件。
    /// </remarks>
    class GeoTiffTag final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GeoTiffTag() = delete;
        /// <summary>解析键目录载荷。</summary>
        /// <param name="data">指向键目录首字节的缓冲。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>头部完整时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, GeoTiffTagInfo& info) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            GeoTiffTagInfo result;
            result.DirectoryVersion = ReadBig16(data);
            result.KeyRevision = ReadBig16(data + 2);
            result.MinorRevision = ReadBig16(data + 4);
            result.KeyCount = ReadBig16(data + 6);
            if (result.KeyCount == 0) { return false; }
            if (length < 16) { return false; }
            result.FirstKeyId = ReadBig16(data + 8);
            result.FirstTagLocation = ReadBig16(data + 10);
            result.FirstCount = ReadBig16(data + 12);
            result.FirstValue = ReadBig16(data + 14);
            info = std::move(result);
            return true;
        }
        /// <summary>在 TIFF 目录项列表中查找 34735 标签。</summary>
        /// <param name="entries">目录项数组，每项 12 字节。</param>
        /// <param name="entryCount">目录项个数。</param>
        /// <param name="payloadOffset">输出标签值偏移。</param>
        /// <param name="payloadCount">输出标签值个数。</param>
        /// <returns>找到 GeoKeyDirectoryTag 时返回 true。</returns>
        static bool FindGeoKeyDirectory(const Byte* entries, SizeType entryCount,
                                        SizeType& payloadOffset, SizeType& payloadCount) noexcept
        {
            if (entries == nullptr || entryCount == 0) { return false; }
            for (SizeType index = 0; index < entryCount; ++index)
            {
                const Byte* entry = entries + index * 12;
                if (ReadBig16(entry) != 34735) { continue; }
                payloadOffset = ReadBig32(entry + 8);
                payloadCount = ReadBig32(entry + 4);
                return true;
            }
            return false;
        }
    private:
        /// <summary>按大端读取 16 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt16 ReadBig16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
        /// <summary>按大端读取 32 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            UInt32 value = 0;
            for (int index = 0; index < 4; ++index) { value = (value << 8) | data[index]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_GEOTIFFTAG_H
