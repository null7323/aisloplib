// ASL/Net/OriginPolicyCheck.h
// Origin 同源判定与 CORS 源匹配工具
#ifndef ASL_NET_ORIGINPOLICYCHECK_H
#define ASL_NET_ORIGINPOLICYCHECK_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlAuthorityParse.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>Origin 同源判定与 CORS 源匹配工具。</summary>
    class OriginPolicyCheck final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        OriginPolicyCheck() = delete;

        /// <summary>判断两个 URI 是否同源（scheme、host、port 一致）。</summary>
        /// <param name="a">URI A。</param>
        /// <param name="b">URI B。</param>
        /// <returns>同源返回 true。</returns>
        [[nodiscard]] static bool SameOrigin(StringView a, StringView b) noexcept
        {
            String sa, sb, ha, hb; UInt16 pa = 0, pb = 0;
            if (!UrlSchemeValidate::ExtractScheme(a, sa) || !UrlSchemeValidate::ExtractScheme(b, sb)) { return false; }
            if (sa != sb) { return false; }
            const SizeType aa = a.IndexOf('/', sa.Length() + 3);
            const SizeType ab = b.IndexOf('/', sb.Length() + 3);
            const StringView authA = aa == InvalidIndex ? a.SubView(sa.Length() + 3) : a.SubView(sa.Length() + 3, aa - sa.Length() - 3);
            const StringView authB = ab == InvalidIndex ? b.SubView(sb.Length() + 3) : b.SubView(sb.Length() + 3, ab - sb.Length() - 3);
            String ua, ub;
            if (!UrlAuthorityParse::Split(authA, ua, ha, pa) || !UrlAuthorityParse::Split(authB, ub, hb, pb)) { return false; }
            if (pa == 0) { pa = UrlSchemeValidate::DefaultPort(StringView(sa.Data(), sa.Length())); }
            if (pb == 0) { pb = UrlSchemeValidate::DefaultPort(StringView(sb.Data(), sb.Length())); }
            return ha == hb && pa == pb;
        }

        /// <summary>判断 Origin 是否命中允许列表（支持通配符星号）。</summary>
        /// <param name="origin">请求 Origin 值。</param>
        /// <param name="allowed">允许的源列表。</param>
        /// <returns>允许返回 true。</returns>
        [[nodiscard]] static bool IsAllowedOrigin(StringView origin, const Collections::List<StringView>& allowed) noexcept
        {
            for (SizeType i = 0; i < allowed.Count(); ++i)
            {
                if (allowed[i] == StringView("*") || UrlSchemeValidate::EqualsAscii(origin, allowed[i])) { return true; }
            }
            return false;
        }

        /// <summary>判断 Origin 是否指向本机回环主机。</summary>
        /// <param name="origin">Origin 文本。</param>
        /// <returns>localhost 或 127.0.0.1 返回 true。</returns>
        [[nodiscard]] static bool IsLocalhostOrigin(StringView origin) noexcept
        {
            return origin.Contains(StringView("://localhost")) || origin.Contains(StringView("://127.0.0.1")) ||
                   origin.Contains(StringView("://[::1]"));
        }

        /// <summary>提取 Origin 中的协议名。</summary>
        /// <param name="origin">Origin 文本。</param>
        /// <returns>协议名视图；非法返回空视图。</returns>
        [[nodiscard]] static StringView SchemeOf(StringView origin) noexcept
        {
            const SizeType colon = origin.IndexOf(':');
            if (colon == InvalidIndex || !UrlSchemeValidate::IsValidScheme(origin.SubView(0, colon))) { return StringView(); }
            return origin.SubView(0, colon);
        }

        /// <summary>由完整 URI 归一化出 Origin（scheme://host[:port]）。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>Origin 文本；非法返回空串。</returns>
        [[nodiscard]] static String NormalizeOrigin(StringView uri) noexcept
        {
            String scheme;
            if (!UrlSchemeValidate::ExtractScheme(uri, scheme)) { return String(); }
            const SizeType start = scheme.Length() + 3;
            if (start > uri.Length()) { return String(); }
            const SizeType path = uri.IndexOf('/', start);
            StringView auth = path == InvalidIndex ? uri.SubView(start) : uri.SubView(start, path - start);
            String u, h; UInt16 port = 0;
            if (!UrlAuthorityParse::Split(auth, u, h, port)) { return String(); }
            const UInt16 def = UrlSchemeValidate::DefaultPort(StringView(scheme.Data(), scheme.Length()));
            String result = String(scheme) + String("://") + h;
            if (port != 0 && port != def) { result += String(":") + Runtime::Convert::ToString(static_cast<Int32>(port)); }
            return result;
        }

    };
}
#endif  // ASL_NET_ORIGINPOLICYCHECK_H
