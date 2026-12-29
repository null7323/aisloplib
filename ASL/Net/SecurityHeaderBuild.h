// ASL/Net/SecurityHeaderBuild.h
// HTTP 安全响应头构造工具
#ifndef ASL_NET_SECURITYHEADERBUILD_H
#define ASL_NET_SECURITYHEADERBUILD_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>HTTP 安全响应头构造工具。</summary>
    class SecurityHeaderBuild final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SecurityHeaderBuild() = delete;

        /// <summary>构造 Strict-Transport-Security 头值。</summary>
        /// <param name="maxAge">有效秒数。</param>
        /// <param name="includeSubDomains">是否覆盖子域。</param>
        /// <param name="preload">是否允许预加载。</param>
        /// <returns>HSTS 头值。</returns>
        [[nodiscard]] static String Hsts(Int64 maxAge, bool includeSubDomains, bool preload) noexcept
        {
            StringBuilder out;
            out.Append(StringView("max-age="));
            out.Append(Runtime::Convert::ToString(static_cast<Int32>(maxAge)));
            if (includeSubDomains) { out.Append(StringView("; includeSubDomains")); }
            if (preload) { out.Append(StringView("; preload")); }
            return out.ToStringMove();
        }

        /// <summary>由指令列表构造 CSP 头值。</summary>
        /// <param name="directives">指令名与值列表。</param>
        /// <returns>分号分隔的 CSP 文本。</returns>
        [[nodiscard]] static String ContentSecurityPolicy(const Collections::List<std::pair<StringView, StringView>>& directives) noexcept
        {
            StringBuilder out;
            for (SizeType i = 0; i < directives.Count(); ++i)
            {
                if (i > 0) { out.Append(StringView("; ")); }
                out.Append(directives[i].first);
                if (!directives[i].second.IsEmpty()) { out.Append(' '); out.Append(directives[i].second); }
            }
            return out.ToStringMove();
        }

        /// <summary>构造 X-Frame-Options 头值并校验模式。</summary>
        /// <param name="mode">DENY 或 SAMEORIGIN。</param>
        /// <returns>合法模式返回原值，否则返回 DENY。</returns>
        [[nodiscard]] static String FrameOptions(StringView mode) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(mode, StringView("SAMEORIGIN")) ? String("SAMEORIGIN") : String("DENY");
        }

        /// <summary>构造 Referrer-Policy 头值并校验常见策略。</summary>
        /// <param name="policy">策略名。</param>
        /// <returns>合法策略返回原值，否则返回 no-referrer。</returns>
        [[nodiscard]] static String ReferrerPolicy(StringView policy) noexcept
        {
            if (policy == StringView("no-referrer") || policy == StringView("no-referrer-when-downgrade") ||
                policy == StringView("origin") || policy == StringView("origin-when-cross-origin") ||
                policy == StringView("same-origin") || policy == StringView("strict-origin") ||
                policy == StringView("strict-origin-when-cross-origin") || policy == StringView("unsafe-url"))
            {
                return String(policy.Data(), policy.Length());
            }
            return String("no-referrer");
        }

        /// <summary>构造限制指定特性的 Permissions-Policy 头值。</summary>
        /// <param name="features">特性名列表。</param>
        /// <returns>Permissions-Policy 头值。</returns>
        [[nodiscard]] static String PermissionsPolicy(const Collections::List<StringView>& features) noexcept
        {
            StringBuilder out;
            for (SizeType i = 0; i < features.Count(); ++i)
            {
                if (i > 0) { out.Append(StringView(", ")); }
                out.Append(features[i]); out.Append(StringView("=()"));
            }
            return out.ToStringMove();
        }

    };
}
#endif  // ASL_NET_SECURITYHEADERBUILD_H
