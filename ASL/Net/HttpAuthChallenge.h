// ASL/Net/HttpAuthChallenge.h
// WWW-Authenticate 挑战头解析工具
#ifndef ASL_NET_HTTPAUTHCHALLENGE_H
#define ASL_NET_HTTPAUTHCHALLENGE_H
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
    /// <summary>WWW-Authenticate 挑战头解析工具。</summary>
    class HttpAuthChallenge final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpAuthChallenge() = delete;

        /// <summary>提取认证挑战的方案名。</summary>
        /// <param name="challenge">WWW-Authenticate 头值。</param>
        /// <returns>方案名视图；空输入返回空视图。</returns>
        [[nodiscard]] static StringView Scheme(StringView challenge) noexcept
        {
            const SizeType space = challenge.IndexOf(' ');
            return space == InvalidIndex ? challenge.Trim() : challenge.SubView(0, space).Trim();
        }

        /// <summary>判断挑战头是否使用指定认证方案。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <param name="expected">期望方案名。</param>
        /// <returns>方案匹配返回 true。</returns>
        [[nodiscard]] static bool IsScheme(StringView challenge, StringView expected) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(Scheme(challenge), expected);
        }

        /// <summary>提取挑战头中的带引号或无引号参数值。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <param name="key">参数名。</param>
        /// <returns>参数值视图；不存在返回空视图。</returns>
        [[nodiscard]] static StringView Param(StringView challenge, StringView key) noexcept
        {
            const SizeType first = challenge.IndexOf(' ');
            if (first == InvalidIndex) { return StringView(); }
            const StringView params = challenge.SubView(first + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= params.Length(); ++i)
            {
                if (i != params.Length() && params[i] != ',') { continue; }
                const StringView part = params.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && UrlSchemeValidate::EqualsAscii(part.SubView(0, eq).Trim(), key))
                {
                    StringView value = part.SubView(eq + 1).Trim();
                    if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                    {
                        value = value.SubView(1, value.Length() - 2);
                    }
                    return value;
                }
                start = i + 1;
            }
            return StringView();
        }

        /// <summary>判断挑战头是否包含指定参数。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <param name="key">参数名。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasParam(StringView challenge, StringView key) noexcept
        {
            const SizeType first = challenge.IndexOf(' ');
            if (first == InvalidIndex) { return false; }
            const StringView params = challenge.SubView(first + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= params.Length(); ++i)
            {
                if (i != params.Length() && params[i] != ',') { continue; }
                const StringView part = params.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                const StringView k = eq == InvalidIndex ? part : part.SubView(0, eq).Trim();
                if (UrlSchemeValidate::EqualsAscii(k, key)) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>提取挑战头中的 realm 参数。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <returns>realm 文本；未指定返回空视图。</returns>
        [[nodiscard]] static StringView Realm(StringView challenge) noexcept
        {
            return Param(challenge, StringView("realm"));
        }

    };
}
#endif  // ASL_NET_HTTPAUTHCHALLENGE_H
