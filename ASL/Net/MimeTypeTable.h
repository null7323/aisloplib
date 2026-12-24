// ASL/Net/MimeTypeTable.h
// 扩展名与 MIME 类型映射工具
#ifndef ASL_NET_MIMETYPETABLE_H
#define ASL_NET_MIMETYPETABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>扩展名与 MIME 类型映射工具。</summary>
    class MimeTypeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MimeTypeTable() = delete;
        /// <summary>按扩展名（不含点，忽略大小写）查 MIME。</summary>
        /// <param name="ext">扩展名。</param>
        /// <returns>MIME 视图，未知返回 application/octet-stream。</returns>
        [[nodiscard]] static StringView ForExtension(StringView ext) noexcept
        {
            char lower[8] = {};
            SizeType len = ext.Length() < 7 ? ext.Length() : 7;
            for (SizeType i = 0; i < len; ++i)
            {
                char ch = ext[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                lower[i] = ch;
            }
            const StringView view(lower, len);
            if (view == StringView("html") || view == StringView("htm")) { return StringView("text/html"); }
            if (view == StringView("css")) { return StringView("text/css"); }
            if (view == StringView("js")) { return StringView("text/javascript"); }
            if (view == StringView("json")) { return StringView("application/json"); }
            if (view == StringView("png")) { return StringView("image/png"); }
            if (view == StringView("jpg") || view == StringView("jpeg")) { return StringView("image/jpeg"); }
            if (view == StringView("svg")) { return StringView("image/svg+xml"); }
            if (view == StringView("txt")) { return StringView("text/plain"); }
            if (view == StringView("zip")) { return StringView("application/zip"); }
            if (view == StringView("gz")) { return StringView("application/gzip"); }
            return StringView("application/octet-stream");
        }
        /// <summary>是否 text/* 或常见文本类型。</summary>
        /// <param name="mime">MIME 类型。</param>
        /// <returns>文本返回 true。</returns>
        [[nodiscard]] static bool IsText(StringView mime) noexcept
        {
            if (mime.StartsWith(StringView("text/"))) { return true; }
            return mime == StringView("application/json") || mime == StringView("application/xml") ||
                   mime == StringView("application/javascript");
        }
        /// <summary>是否 image/*。</summary>
        /// <param name="mime">MIME 类型。</param>
        /// <returns>图片返回 true。</returns>
        [[nodiscard]] static bool IsImage(StringView mime) noexcept
        {
            return mime.StartsWith(StringView("image/"));
        }
    };
}
#endif  // ASL_NET_MIMETYPETABLE_H
