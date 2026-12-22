// ASL/Formats/OpenExrHeader.h
// OpenEXR 文件头
#ifndef ASL_FORMATS_OPENEXRHEADER_H
#define ASL_FORMATS_OPENEXRHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OpenEXR 文件头字段。</summary>
    struct OpenExrHeaderFields
    {
        /// <summary>版本字段（小端 32 位，低 8 位是版本号，高位是标志位）。</summary>
        UInt32 Version = 0;
        /// <summary>是否找到 dataWindow 属性。</summary>
        bool HasDataWindow = false;
        /// <summary>图像宽度（dataWindow 的宽度）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（dataWindow 的高度）。</summary>
        UInt32 Height = 0;
    };

    /// <summary>OpenEXR 文件头解析器。</summary>
    /// <remarks>
    /// 文件以 4 字节魔数 0x76 0x2F 0x31 0x01 开头，紧跟 4 字节小端版本字段
    /// （低 8 位是版本号，高位是标志位）。之后是若干属性，每个属性由
    /// "名称\0"、"类型\0"、4 字节小端长度与值组成。本类只扫描 dataWindow
    /// 属性（类型 box2i，16 字节，四个小端 int32：xMin、yMin、xMax、yMax），
    /// 并用 xMax-xMin+1、yMax-yMin+1 作为宽高，不解析通道与压缩方式。
    /// </remarks>
    class OpenExrHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpenExrHeader() = delete;
        /// <summary>解析所需的最小字节数。</summary>
        static constexpr SizeType HeaderSize = 8;
        /// <summary>判断是否为 OpenEXR 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            return data != nullptr && length >= HeaderSize && data[0] == 0x76 && data[1] == 0x2F &&
                   data[2] == 0x31 && data[3] == 0x01;
        }
        /// <summary>解析 OpenEXR 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数匹配返回 true（dataWindow 缺失时宽高为 0）。</returns>
        static bool Parse(const Byte* data, SizeType length, OpenExrHeaderFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            OpenExrHeaderFields result;
            result.Version = ReadLittle32(data + 4);
            for (SizeType index = 8; index + 22 <= length; ++index)
            {
                if (!Matches(data + index, "dataWindow", 10)) { continue; }
                SizeType cursor = index + 10;
                while (cursor < length && data[cursor] != 0) { ++cursor; }
                ++cursor;
                while (cursor < length && data[cursor] != 0) { ++cursor; }
                ++cursor;
                if (cursor + 20 > length) { break; }
                const UInt32 size = ReadLittle32(data + cursor);
                cursor += 4;
                if (size < 16) { break; }
                const Int32 xMin = static_cast<Int32>(ReadLittle32(data + cursor));
                const Int32 yMin = static_cast<Int32>(ReadLittle32(data + cursor + 4));
                const Int32 xMax = static_cast<Int32>(ReadLittle32(data + cursor + 8));
                const Int32 yMax = static_cast<Int32>(ReadLittle32(data + cursor + 12));
                result.Width = static_cast<UInt32>(xMax - xMin + 1);
                result.Height = static_cast<UInt32>(yMax - yMin + 1);
                result.HasDataWindow = true;
                break;
            }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断是否为平铺（tiled）文件。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>版本字段的第 9 位置位返回 true。</returns>
        [[nodiscard]] static bool IsTiled(const OpenExrHeaderFields& fields) noexcept
        {
            return (fields.Version & 0x200u) != 0;
        }
    private:
        /// <summary>比较字节缓冲与 ASCII 文本。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="text">待比较文本。</param>
        /// <param name="length">比较长度。</param>
        /// <returns>完全相同返回 true。</returns>
        static bool Matches(const Byte* data, const char* text, SizeType length) noexcept
        {
            for (SizeType index = 0; index < length; ++index)
            {
                if (data[index] != static_cast<Byte>(text[index])) { return false; }
            }
            return true;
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
#endif  // ASL_FORMATS_OPENEXRHEADER_H
