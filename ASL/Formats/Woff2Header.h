// ASL/Formats/Woff2Header.h
// WOFF2 字体容器文件头
#ifndef ASL_FORMATS_WOFF2HEADER_H
#define ASL_FORMATS_WOFF2HEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WOFF2 文件头字段。</summary>
    struct Woff2HeaderInfo
    {
        /// <summary>原始字体格式（flavor），如 OTTO 表示 CFF 轮廓。</summary>
        UInt32 Flavor = 0;
        /// <summary>整个 WOFF2 文件的字节长度。</summary>
        UInt32 Length = 0;
        /// <summary>表目录项数量。</summary>
        UInt16 NumTables = 0;
        /// <summary>保留字段，必须为 0。</summary>
        UInt16 Reserved = 0;
        /// <summary>解压后 sfnt 的总字节数。</summary>
        UInt32 TotalSfntSize = 0;
    };

    /// <summary>WOFF2 文件头解析器。</summary>
    /// <remarks>
    /// WOFF2 头固定 48 字节，全部字段按大端存放，开头是魔数 wOF2。
    /// 紧随其后是 flavor、文件长度、表数量、保留字段与解压后的 sfnt
    /// 大小；本解析器只读取这前 20 字节，足以判断文件与解压规模。
    /// </remarks>
    class Woff2Header final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Woff2Header() = delete;
        /// <summary>解析文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数正确且缓冲不小于 20 字节时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Woff2HeaderInfo& info) noexcept
        {
            if (!Validate(data, length)) { return false; }
            Woff2HeaderInfo result;
            result.Flavor = ReadBig32(data + 4);
            result.Length = ReadBig32(data + 8);
            result.NumTables = ReadBig16(data + 12);
            result.Reserved = ReadBig16(data + 14);
            result.TotalSfntSize = ReadBig32(data + 16);
            info = std::move(result);
            return true;
        }
        /// <summary>校验魔数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前 4 字节为 wOF2 且缓冲不小于 20 字节时返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 20) { return false; }
            return data[0] == 'w' && data[1] == 'O' && data[2] == 'F' && data[3] == '2';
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
#endif  // ASL_FORMATS_WOFF2HEADER_H
