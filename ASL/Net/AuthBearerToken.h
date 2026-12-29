// ASL/Net/AuthBearerToken.h
// Bearer 令牌提取与轻量声明检查工具
#ifndef ASL_NET_AUTHBEARERTOKEN_H
#define ASL_NET_AUTHBEARERTOKEN_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "HttpAuthChallenge.h"
namespace ASL::Net
{
    /// <summary>Bearer 令牌提取与轻量声明检查工具。</summary>
    class AuthBearerToken final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        AuthBearerToken() = delete;

        /// <summary>从 Authorization: Bearer 头提取令牌文本。</summary>
        /// <param name="header">Authorization 头值。</param>
        /// <param name="token">输出令牌。</param>
        /// <returns>提取成功返回 true。</returns>
        [[nodiscard]] static bool Extract(StringView header, String& token) noexcept
        {
            token.Clear();
            if (!HttpAuthChallenge::IsScheme(header, StringView("Bearer"))) { return false; }
            const SizeType space = header.IndexOf(' ');
            if (space == InvalidIndex) { return false; }
            token = String(header.SubView(space + 1).Trim());
            return !token.IsEmpty();
        }

        /// <summary>判断令牌是否具备 JWT 三段点分结构。</summary>
        /// <param name="token">令牌文本。</param>
        /// <returns>三段非空且仅含 base64url 字符返回 true。</returns>
        [[nodiscard]] static bool IsJwtShape(StringView token) noexcept
        {
            SizeType dots = 0, start = 0;
            for (SizeType i = 0; i <= token.Length(); ++i)
            {
                if (i != token.Length() && token[i] != '.') { continue; }
                const StringView seg = token.SubView(start, i - start);
                if (seg.IsEmpty()) { return false; }
                for (SizeType k = 0; k < seg.Length(); ++k)
                {
                    const char c = seg[k];
                    const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                    (c >= '0' && c <= '9') || c == '-' || c == '_';
                    if (!ok) { return false; }
                }
                ++dots;
                start = i + 1;
            }
            return dots == 3;
        }

        /// <summary>提取 JWT 第二段载荷文本。</summary>
        /// <param name="token">JWT 文本。</param>
        /// <returns>载荷段视图；结构非法返回空视图。</returns>
        [[nodiscard]] static StringView PayloadSegment(StringView token) noexcept
        {
            if (!IsJwtShape(token)) { return StringView(); }
            const SizeType first = token.IndexOf('.');
            const SizeType second = token.SubView(first + 1).IndexOf('.');
            return token.SubView(first + 1, second);
        }

        /// <summary>在 JSON 载荷中查找数值型声明（如 exp、iat）。</summary>
        /// <param name="payload">JWT 载荷 JSON。</param>
        /// <param name="key">声明名。</param>
        /// <returns>数值；未找到返回 -1。</returns>
        [[nodiscard]] static Int64 ParseNumericClaim(StringView payload, StringView key) noexcept
        {
            String quoted = String("\"") + String(key) + String("\":");
            const SizeType pos = payload.IndexOf(StringView(quoted.Data(), quoted.Length()));
            if (pos == InvalidIndex) { return -1; }
            StringView rest = payload.SubView(pos + quoted.Length()).Trim();
            Int64 value = 0;
            SizeType i = 0;
            if (i < rest.Length() && rest[i] == '-') { ++i; }
            for (; i < rest.Length() && rest[i] >= '0' && rest[i] <= '9'; ++i)
            {
                value = value * 10 + (rest[i] - '0');
            }
            return i == 0 || (i == 1 && rest[0] == '-') ? -1 : (rest[0] == '-' ? -value : value);
        }

        /// <summary>按 exp 声明判断令牌是否过期。</summary>
        /// <param name="payload">JWT 载荷 JSON。</param>
        /// <param name="nowEpoch">当前 Unix 秒。</param>
        /// <returns>含 exp 且已过期返回 true；无 exp 返回 false。</returns>
        [[nodiscard]] static bool IsExpiredClaim(StringView payload, Int64 nowEpoch) noexcept
        {
            const Int64 exp = ParseNumericClaim(payload, StringView("exp"));
            return exp >= 0 && exp <= nowEpoch;
        }

    };
}
#endif  // ASL_NET_AUTHBEARERTOKEN_H
