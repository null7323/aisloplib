// ASL/Formats/DjvuHeader.h
// DjVu 文档的 AT&T FORM 头
#ifndef ASL_FORMATS_DJVUHEADER_H
#define ASL_FORMATS_DJVUHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DjVu 头部字段。</summary>
    struct DjvuFields
    {
        /// <summary>form 声明的主体长度（字节，大端）。</summary>
        UInt32 FormLength = 0;
        /// <summary>形式类型：DJVU、DJVM、DJVI 或 PM44。</summary>
        String FormType;
        /// <summary>是否为多页文档（DJVM）。</summary>
        bool IsMultiPage = false;
    };

    /// <summary>DjVu 头部解析器。</summary>
    /// <remarks>
    /// 文件以 IFF 风格的 "AT&amp;TFORM" 开头：偏移 0 是 "AT&amp;T"，偏移 4 是 "FORM"，
    /// 偏移 8 起是 4 字节大端主体长度，偏移 12 起是 4 字符形式类型。DJVU 为单页
    /// 文档，DJVM 为多页文档，PM44 是很早期的形式。
    /// </remarks>
    class DjvuHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DjvuHeader() = delete;
        /// <summary>解析 DjVu 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数与形式类型都合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, DjvuFields& fields)
        {
            if (!HasMagic(data, length) || length < 16) { return false; }
            DjvuFields result;
            result.FormLength = ReadBigEndian32(data + 8);
            String form;
            for (SizeType index = 0; index < 4; ++index)
            {
                form.PushBack(static_cast<char>(data[12 + index]));
            }
            result.FormType = std::move(form);
            if (!IsKnownForm(result.FormType)) { return false; }
            result.IsMultiPage = result.FormType == "DJVM";
            fields = std::move(result);
            return true;
        }
        /// <summary>判断缓冲是否以 "AT&amp;TFORM" 开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前 8 字节匹配时返回 true。</returns>
        [[nodiscard]] static bool HasMagic(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            const char magic[8] = {'A', 'T', '&', 'T', 'F', 'O', 'R', 'M'};
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return true;
        }
        /// <summary>判断形式类型是否已知。</summary>
        /// <param name="form">四字符形式类型。</param>
        /// <returns>属于 DJVU / DJVM / DJVI / PM44 时返回 true。</returns>
        [[nodiscard]] static bool IsKnownForm(StringView form) noexcept
        {
            return form == "DJVU" || form == "DJVM" || form == "DJVI" || form == "PM44";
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
#endif  // ASL_FORMATS_DJVUHEADER_H
