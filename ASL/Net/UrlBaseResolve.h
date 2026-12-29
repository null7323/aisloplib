// ASL/Net/UrlBaseResolve.h
// 相对 URI 解析与同源判断工具
#ifndef ASL_NET_URLBASERESOLVE_H
#define ASL_NET_URLBASERESOLVE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "OriginPolicyCheck.h"
#include "UrlPathCombine.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>相对 URI 解析与同源判断工具。</summary>
    class UrlBaseResolve final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlBaseResolve() = delete;

        /// <summary>判断 URI 是否带有合法 scheme。</summary>
        /// <param name="uri">URI 文本。</param>
        /// <returns>绝对 URI 返回 true。</returns>
        [[nodiscard]] static bool IsAbsolute(StringView uri) noexcept
        {
            String scheme;
            return UrlSchemeValidate::ExtractScheme(uri, scheme);
        }

        /// <summary>去除 URI 中的查询串与片段。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>不含查询与片段的 URI。</returns>
        [[nodiscard]] static String StripQueryAndFragment(StringView uri) noexcept
        {
            SizeType cut = uri.Length();
            const SizeType q = uri.IndexOf('?');
            if (q != InvalidIndex && q < cut) { cut = q; }
            const SizeType h = uri.IndexOf('#');
            if (h != InvalidIndex && h < cut) { cut = h; }
            return String(uri.SubView(0, cut));
        }

        /// <summary>返回基础 URI 的目录部分（到最后一个斜杠为止）。</summary>
        /// <param name="uri">基础 URI。</param>
        /// <returns>目录 URI 文本。</returns>
        [[nodiscard]] static String DirectoryOf(StringView uri) noexcept
        {
            const String clean = StripQueryAndFragment(uri);
            const SizeType slash = clean.LastIndexOf('/');
            return slash == InvalidIndex ? String() : clean.SubString(0, slash + 1);
        }

        /// <summary>按 RFC3986 基础规则解析相对 URI 引用。</summary>
        /// <param name="base">基础绝对 URI。</param>
        /// <param name="relative">相对引用。</param>
        /// <returns>解析后的绝对 URI。</returns>
        [[nodiscard]] static String Resolve(StringView base, StringView relative) noexcept
        {
            if (IsAbsolute(relative)) { return String(relative.Data(), relative.Length()); }
            if (relative.Length() >= 2 && relative[0] == '/' && relative[1] == '/')
            {
                String scheme;
                if (!UrlSchemeValidate::ExtractScheme(base, scheme)) { return String(); }
                return String(scheme) + String(":") + String(relative);
            }
            const String cleanBase = StripQueryAndFragment(base);
            const SizeType hash = relative.IndexOf('#');
            const StringView frag = hash == InvalidIndex ? StringView() : relative.SubView(hash);
            const StringView beforeFrag = hash == InvalidIndex ? relative : relative.SubView(0, hash);
            const SizeType q = beforeFrag.IndexOf('?');
            const StringView pathPart = q == InvalidIndex ? beforeFrag : beforeFrag.SubView(0, q);
            const StringView queryPart = q == InvalidIndex ? StringView() : beforeFrag.SubView(q);
            String root;
            const SizeType schemeEnd = cleanBase.IndexOf("://");
            if (schemeEnd != InvalidIndex)
            {
                const SizeType authorityEnd = cleanBase.IndexOf('/', schemeEnd + 3);
                root = authorityEnd == InvalidIndex ? String(cleanBase) : cleanBase.SubString(0, authorityEnd);
            }
            String path;
            if (pathPart.IsEmpty()) { path = cleanBase.SubString(root.Length()); }
            else if (pathPart[0] == '/') { path = String(pathPart); }
            else { path = UrlPathCombine::Join(DirectoryOf(cleanBase).SubString(root.Length()), String(pathPart)); }
            return root + UrlPathCombine::Normalize(StringView(path.Data(), path.Length())) + String(queryPart) + String(frag);
        }

        /// <summary>判断两个 URI 是否同源。</summary>
        /// <param name="a">URI A。</param>
        /// <param name="b">URI B。</param>
        /// <returns>同源返回 true。</returns>
        [[nodiscard]] static bool SameOrigin(StringView a, StringView b) noexcept
        {
            return OriginPolicyCheck::SameOrigin(a, b);
        }

    };
}
#endif  // ASL_NET_URLBASERESOLVE_H
