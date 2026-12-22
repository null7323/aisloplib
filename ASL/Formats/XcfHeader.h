// ASL/Formats/XcfHeader.h
// GIMP 图像文件 XCF 头部
#ifndef ASL_FORMATS_XCFHEADER_H
#define ASL_FORMATS_XCFHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>XCF 头部字段。</summary>
    struct XcfFields
    {
        /// <summary>版本串：v001 起用整数坐标，早期为 file。</summary>
        String Version;
        /// <summary>图像宽度（大端）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（大端）。</summary>
        UInt32 Height = 0;
        /// <summary>基础类型：0 RGB、1 灰度、2 索引。</summary>
        UInt32 BaseType = 0;
    };

    /// <summary>XCF 头部解析器。</summary>
    /// <remarks>
    /// 偏移 0 起是 9 字节魔数 "gimp xcf "，偏移 9 起是 4 字符版本串（v001 或
    /// file），偏移 13 是它的 NUL 终止符，偏移 14、18、22 分别是大端表示的宽、
    /// 高与基础类型。
    /// </remarks>
    class XcfHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XcfHeader() = delete;
        /// <summary>解析 XCF 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数、版本串与尺寸都合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, XcfFields& fields)
        {
            if (!HasMagic(data, length) || length < 26) { return false; }
            if (data[13] != 0) { return false; }
            XcfFields result;
            String version;
            for (SizeType index = 0; index < 4; ++index)
            {
                version.PushBack(static_cast<char>(data[9 + index]));
            }
            if (version[0] != 'v' && version != "file") { return false; }
            result.Version = std::move(version);
            result.Width = ReadBigEndian32(data + 14);
            result.Height = ReadBigEndian32(data + 18);
            result.BaseType = ReadBigEndian32(data + 22);
            if (result.Width == 0 || result.Height == 0) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断缓冲是否以 "gimp xcf " 开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前 9 字节匹配时返回 true。</returns>
        [[nodiscard]] static bool HasMagic(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 9) { return false; }
            const char magic[9] = {'g', 'i', 'm', 'p', ' ', 'x', 'c', 'f', ' '};
            for (SizeType index = 0; index < 9; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return true;
        }
        /// <summary>判断是否为 RGB 图像。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>基础类型为 0 时返回 true。</returns>
        [[nodiscard]] static bool IsRgb(const XcfFields& fields) noexcept
        {
            return fields.BaseType == 0;
        }
    private:
        /// <summary>按大端读取 32 位整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的数值。</returns>
        static UInt32 ReadBigEndian32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_XCFHEADER_H
