// ASL/Formats/OgvPage.h
// Ogg 页头（OggS）
#ifndef ASL_FORMATS_OGVPAGE_H
#define ASL_FORMATS_OGVPAGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Ogg 页头字段。</summary>
    struct OgvPageFields
    {
        /// <summary>码流版本（固定为 0）。</summary>
        UInt8 Version = 0;
        /// <summary>头类型标志：0x01 续页，0x02 首页，0x04 末页。</summary>
        UInt8 HeaderType = 0;
        /// <summary>粒度位置（64 位小端，音视频帧号或采样偏移）。</summary>
        UInt64 GranulePosition = 0;
        /// <summary>码流序号（32 位小端）。</summary>
        UInt32 SerialNumber = 0;
        /// <summary>页序号（32 位小端）。</summary>
        UInt32 SequenceNumber = 0;
        /// <summary>页校验值（32 位小端，CRC-32）。</summary>
        UInt32 Checksum = 0;
        /// <summary>段数（0-255）。</summary>
        UInt8 SegmentCount = 0;
    };

    /// <summary>Ogg 页头解析器。</summary>
    /// <remarks>
    /// 页头 27 字节：4 字节 "OggS"、1 字节版本、1 字节头类型、8 字节粒度位置、
    /// 4 字节码流序号、4 字节页序号、4 字节校验值、1 字节段数；随后是段数
    /// 个段长度表字节（可继续跟 255 表示更长）。本类只解析固定的 27 字节头，
    /// 不校验 CRC，也不拼接数据包。
    /// </remarks>
    class OgvPage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OgvPage() = delete;
        /// <summary>固定页头字节数。</summary>
        static constexpr SizeType HeaderSize = 27;
        /// <summary>判断是否为 Ogg 页。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>"OggS" 与版本 0 都满足返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            const char magic[] = "OggS";
            for (SizeType index = 0; index < 4; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return data[4] == 0;
        }
        /// <summary>解析 Ogg 页头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, OgvPageFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            OgvPageFields result;
            result.Version = data[4];
            result.HeaderType = data[5];
            result.GranulePosition = ReadLittle64(data + 6);
            result.SerialNumber = ReadLittle32(data + 14);
            result.SequenceNumber = ReadLittle32(data + 18);
            result.Checksum = ReadLittle32(data + 22);
            result.SegmentCount = data[26];
            fields = std::move(result);
            return true;
        }
        /// <summary>判断是否首页。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>头类型第 1 位置位返回 true。</returns>
        [[nodiscard]] static bool IsFirstPage(const OgvPageFields& fields) noexcept
        {
            return (fields.HeaderType & 0x02) != 0;
        }
        /// <summary>判断是否末页。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>头类型第 2 位置位返回 true。</returns>
        [[nodiscard]] static bool IsLastPage(const OgvPageFields& fields) noexcept
        {
            return (fields.HeaderType & 0x04) != 0;
        }
    private:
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
        /// <summary>读取 64 位小端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt64 ReadLittle64(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                value |= static_cast<UInt64>(data[index]) << (index * 8);
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_OGVPAGE_H
