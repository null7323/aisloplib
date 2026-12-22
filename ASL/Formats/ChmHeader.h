// ASL/Formats/ChmHeader.h
// CHM 帮助文件的 ITSF 头
#ifndef ASL_FORMATS_CHMHEADER_H
#define ASL_FORMATS_CHMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CHM 头部字段。</summary>
    struct ChmHeaderFields
    {
        /// <summary>ITSF 版本号，常见为 3。</summary>
        UInt32 Version = 0;
        /// <summary>头部长度，标准值 0x60。</summary>
        UInt32 HeaderLength = 0;
        /// <summary>语言 ID（LCID）。</summary>
        UInt32 LanguageId = 0;
    };

    /// <summary>CHM 头部解析器。</summary>
    /// <remarks>
    /// CHM 以 "ITSF" 魔数开头，其后所有字段都是小端：偏移 4 是版本号，偏移 8 是
    /// 头部长度（标准值 0x60），偏移 20 是语言 ID。版本只接受 2 与 3，其余视为
    /// 不是有效的 ITSF 头。
    /// </remarks>
    class ChmHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChmHeader() = delete;
        /// <summary>解析 CHM 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数匹配且版本合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ChmHeaderFields& fields)
        {
            if (!HasMagic(data, length) || length < 24) { return false; }
            ChmHeaderFields result;
            result.Version = ReadLittleEndian32(data + 4);
            if (result.Version < 2 || result.Version > 3) { return false; }
            result.HeaderLength = ReadLittleEndian32(data + 8);
            if (result.HeaderLength < 0x60) { return false; }
            result.LanguageId = ReadLittleEndian32(data + 20);
            fields = std::move(result);
            return true;
        }
        /// <summary>判断缓冲是否以 "ITSF" 开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前 4 字节匹配时返回 true。</returns>
        [[nodiscard]] static bool HasMagic(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == 'I' && data[1] == 'T' && data[2] == 'S' && data[3] == 'F';
        }
        /// <summary>判断头部是否声明了中文语言。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>主语言 ID 为 0x04 时返回 true。</returns>
        [[nodiscard]] static bool IsChinese(const ChmHeaderFields& fields) noexcept
        {
            return (fields.LanguageId & 0x3FFu) == 0x04u;
        }
    private:
        /// <summary>按小端读取 32 位整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的数值。</returns>
        static UInt32 ReadLittleEndian32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_CHMHEADER_H
