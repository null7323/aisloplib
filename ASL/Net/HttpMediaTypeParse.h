// ASL/Net/HttpMediaTypeParse.h
// Content-Type 媒体类型与参数解析工具
#ifndef ASL_NET_HTTPMEDIATYPEPARSE_H
#define ASL_NET_HTTPMEDIATYPEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "HttpHeaderBuild.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>Content-Type 媒体类型与参数解析工具。</summary>
    class HttpMediaTypeParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpMediaTypeParse() = delete;

        /// <summary>拆分媒体类型主类型与子类型（忽略参数）。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <param name="type">输出主类型。</param>
        /// <param name="subtype">输出子类型。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Split(StringView header, String& type, String& subtype) noexcept
        {
            type.Clear(); subtype.Clear();
            const SizeType semi = header.IndexOf(';');
            const StringView main = (semi == InvalidIndex ? header : header.SubView(0, semi)).Trim();
            const SizeType slash = main.IndexOf('/');
            if (slash == InvalidIndex || slash == 0 || slash + 1 >= main.Length()) { return false; }
            if (!HttpHeaderBuild::IsToken(main.SubView(0, slash)) || !HttpHeaderBuild::IsToken(main.SubView(slash + 1))) { return false; }
            type = String(main.SubView(0, slash));
            subtype = String(main.SubView(slash + 1));
            return true;
        }

        /// <summary>提取媒体类型参数值（大小写不敏感）。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <param name="key">参数名，如 charset。</param>
        /// <returns>参数值；未找到返回空视图。</returns>
        [[nodiscard]] static StringView Parameter(StringView header, StringView key) noexcept
        {
            const SizeType semi = header.IndexOf(';');
            if (semi == InvalidIndex) { return StringView(); }
            const StringView params = header.SubView(semi + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= params.Length(); ++i)
            {
                if (i != params.Length() && params[i] != ';') { continue; }
                const StringView part = params.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && UrlSchemeValidate::EqualsAscii(part.SubView(0, eq).Trim(), key))
                {
                    StringView value = part.SubView(eq + 1).Trim();
                    if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                    { value = value.SubView(1, value.Length() - 2); }
                    return value;
                }
                start = i + 1;
            }
            return StringView();
        }

        /// <summary>提取 Content-Type 的 charset 参数。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <returns>字符集名；未指定返回空视图。</returns>
        [[nodiscard]] static StringView Charset(StringView header) noexcept
        {
            return Parameter(header, StringView("charset"));
        }

        /// <summary>判断是否为 application/json 类型（含 +json 后缀）。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <returns>JSON 类型返回 true。</returns>
        [[nodiscard]] static bool IsJson(StringView header) noexcept
        {
            String type, subtype;
            if (!Split(header, type, subtype)) { return false; }
            return UrlSchemeValidate::EqualsAscii(StringView(type.Data(), type.Length()), StringView("application")) &&
                   (UrlSchemeValidate::EqualsAscii(StringView(subtype.Data(), subtype.Length()), StringView("json")) ||
                    subtype.Length() > 5 && UrlSchemeValidate::EqualsAscii(StringView(subtype.Data() + subtype.Length() - 5, 5), StringView("+json")));
        }

        /// <summary>返回不含分号参数的纯媒体类型。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <returns>纯媒体类型文本。</returns>
        [[nodiscard]] static String StripParameters(StringView header) noexcept
        {
            const SizeType semi = header.IndexOf(';');
            return String((semi == InvalidIndex ? header : header.SubView(0, semi)).Trim());
        }

    };
}
#endif  // ASL_NET_HTTPMEDIATYPEPARSE_H
