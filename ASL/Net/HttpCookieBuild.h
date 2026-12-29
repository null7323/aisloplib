// ASL/Net/HttpCookieBuild.h
// Set-Cookie 响应头构造与解析工具
#ifndef ASL_NET_HTTPCOOKIEBUILD_H
#define ASL_NET_HTTPCOOKIEBUILD_H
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
    /// <summary>Set-Cookie 响应头构造与解析工具。</summary>
    class HttpCookieBuild final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpCookieBuild() = delete;

        /// <summary>构造 Set-Cookie 头值。</summary>
        /// <param name="name">Cookie 名。</param>
        /// <param name="value">Cookie 值。</param>
        /// <param name="httpOnly">是否 HttpOnly。</param>
        /// <param name="secure">是否 Secure。</param>
        /// <param name="sameSite">SameSite 属性值，可空。</param>
        /// <returns>Set-Cookie 头值文本。</returns>
        [[nodiscard]] static String Build(StringView name, StringView value, bool httpOnly, bool secure, StringView sameSite) noexcept
        {
            StringBuilder out;
            out.Append(name); out.Append('='); out.Append(value);
            if (secure) { out.Append(StringView("; Secure")); }
            if (httpOnly) { out.Append(StringView("; HttpOnly")); }
            if (!sameSite.IsEmpty()) { out.Append(StringView("; SameSite=")); out.Append(sameSite); }
            return out.ToStringMove();
        }

        /// <summary>提取 Set-Cookie 中的 Cookie 名。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <returns>Cookie 名视图；格式非法返回空视图。</returns>
        [[nodiscard]] static StringView NameOf(StringView setCookie) noexcept
        {
            const SizeType eq = setCookie.IndexOf('=');
            if (eq == InvalidIndex || eq == 0) { return StringView(); }
            return setCookie.SubView(0, eq).Trim();
        }

        /// <summary>提取 Set-Cookie 中的 Cookie 值。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <returns>Cookie 值视图；格式非法返回空视图。</returns>
        [[nodiscard]] static StringView ValueOf(StringView setCookie) noexcept
        {
            const SizeType eq = setCookie.IndexOf('=');
            if (eq == InvalidIndex || eq + 1 >= setCookie.Length()) { return StringView(); }
            const StringView rest = setCookie.SubView(eq + 1);
            const SizeType semi = rest.IndexOf(';');
            return (semi == InvalidIndex ? rest : rest.SubView(0, semi)).Trim();
        }

        /// <summary>判断 Set-Cookie 是否设置指定属性（大小写不敏感）。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <param name="attribute">属性名，如 HttpOnly。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasAttribute(StringView setCookie, StringView attribute) noexcept
        {
            const SizeType firstSemi = setCookie.IndexOf(';');
            if (firstSemi == InvalidIndex) { return false; }
            const StringView attrs = setCookie.SubView(firstSemi + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= attrs.Length(); ++i)
            {
                if (i != attrs.Length() && attrs[i] != ';') { continue; }
                const StringView part = attrs.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                const StringView key = eq == InvalidIndex ? part : part.SubView(0, eq);
                if (UrlSchemeValidate::EqualsAscii(key, attribute)) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>校验 Cookie 名是否为合法 HTTP token。</summary>
        /// <param name="name">Cookie 名。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidName(StringView name) noexcept
        {
            return HttpHeaderBuild::IsToken(name);
        }

    };
}
#endif  // ASL_NET_HTTPCOOKIEBUILD_H
