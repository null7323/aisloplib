// ASL/Formats/Id3v1Tag.h
// ID3v1 尾部标签
#ifndef ASL_FORMATS_ID3V1TAG_H
#define ASL_FORMATS_ID3V1TAG_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ID3v1 标签字段。</summary>
    struct Id3v1Fields
    {
        /// <summary>标题（30 字节）。</summary>
        String Title;
        /// <summary>艺术家（30 字节）。</summary>
        String Artist;
        /// <summary>专辑（30 字节）。</summary>
        String Album;
        /// <summary>年份（4 字节）。</summary>
        String Year;
        /// <summary>备注（28 字节，v1.1 起最后两字节为音轨号）。</summary>
        String Comment;
        /// <summary>音轨号（ID3v1.1，0 表示未设置）。</summary>
        UInt8 Track = 0;
        /// <summary>流派编号。</summary>
        UInt8 Genre = 0;
    };

    /// <summary>ID3v1 标签解析器。</summary>
    /// <remarks>
    /// 标签固定在文件最后 128 字节，以 "TAG" 开头：30+30+30 字节的标题、艺术家、
    /// 专辑，4 字节年份，30 字节备注，最后 1 字节流派。备注倒数第二个字节为 0
    /// 且最后一个字节非 0 时按 ID3v1.1 解释成音轨号，此时备注只取 28 字节。
    /// </remarks>
    class Id3v1TagParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Id3v1TagParser() = delete;
        /// <summary>解析文件末尾的 ID3v1 标签。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>命中 TAG 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Id3v1Fields& fields)
        {
            if (data == nullptr || length < 128) { return false; }
            const Byte* tag = data + length - 128;
            if (tag[0] != 'T' || tag[1] != 'A' || tag[2] != 'G') { return false; }
            Id3v1Fields result;
            result.Title = ReadField(tag + 3, 30);
            result.Artist = ReadField(tag + 33, 30);
            result.Album = ReadField(tag + 63, 30);
            result.Year = ReadField(tag + 93, 4);
            const SizeType commentBytes = tag[125] == 0 && tag[126] != 0 ? 28 : 30;
            result.Comment = ReadField(tag + 97, commentBytes);
            if (commentBytes == 28) { result.Track = tag[126]; }
            result.Genre = tag[127];
            fields = std::move(result);
            return true;
        }
        /// <summary>判断标签是否含音轨号。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>音轨号非零返回 true。</returns>
        [[nodiscard]] static bool HasTrack(const Id3v1Fields& fields) noexcept
        {
            return fields.Track != 0;
        }
    private:
        /// <summary>读取定长字段，遇到 NUL 或尾部空格结束。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="capacity">字段长度。</param>
        /// <returns>字段文本。</returns>
        static String ReadField(const Byte* data, SizeType capacity)
        {
            SizeType length = capacity;
            for (SizeType index = 0; index < capacity; ++index)
            {
                if (data[index] == 0)
                {
                    length = index;
                    break;
                }
            }
            while (length > 0 && data[length - 1] == ' ') { --length; }
            String result;
            for (SizeType index = 0; index < length; ++index)
            {
                result.PushBack(static_cast<char>(data[index]));
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_ID3V1TAG_H
