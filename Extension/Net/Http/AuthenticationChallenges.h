#pragma once

// ============================================================================
//  Extension/Net/Http/AuthenticationChallenges.h
//  WWW-Authenticate / Proxy-Authenticate challenge 列表解析
//
//  这里只负责 HTTP 认证挑战的结构化解析，不实现 Basic/Digest/Bearer 等
//  具体认证算法，也不自动重试请求或保存凭据。解析结果保持头部中的出现顺序。
// ============================================================================

#include "../../../ASL/Collections/List.h"
#include "../../../ASL/Core/Types.h"
#include "../../../ASL/Net/Http/Headers.h"
#include "../../../ASL/Net/Http/HttpClient.h"
#include "../../../ASL/String.h"

#include <utility>

namespace ASL::Net::Http
{
    namespace AuthenticationChallengeDetail
    {
        /// <summary>忽略大小写比较两个字符串。</summary>
        [[nodiscard]] inline bool EqualsIgnoreCase(const String& left, const String& right) noexcept;
    }

    /// <summary>一个 HTTP 认证挑战。</summary>
    struct AuthenticationChallenge final
    {
        /// <summary>认证方案，例如 Basic、Bearer 或 Digest。</summary>
        String Scheme;
        /// <summary>token68 内容；参数式挑战为空。</summary>
        String Token68;
        /// <summary>auth-param 列表；值保留头部原始引号。</summary>
        Collections::List<Headers::NameValueHeaderValue> Parameters;

        /// <summary>是否为 token68 形式。</summary>
        [[nodiscard]] bool HasToken68() const noexcept { return !Token68.IsEmpty(); }
        /// <summary>是否包含认证参数。</summary>
        [[nodiscard]] bool HasParameters() const noexcept { return !Parameters.IsEmpty(); }

        /// <summary>按名称查找参数并去除外层引号。</summary>
        /// <param name="name">参数名（大小写不敏感）。</param>
        /// <returns>找到时返回值，否则返回空串。</returns>
        [[nodiscard]] String Parameter(const String& name) const
        {
            for (const auto& parameter : Parameters)
            {
                if (AuthenticationChallengeDetail::EqualsIgnoreCase(parameter.Name(), name))
                {
                    return Headers::HeadersDetail::Unquote(parameter.Value());
                }
            }
            return String();
        }

        /// <summary>按名称查找参数的原始值（保留引号与转义）。</summary>
        /// <param name="name">参数名（大小写不敏感）。</param>
        /// <param name="value">找到时写入原始值。</param>
        /// <returns>找到时为 true。</returns>
        [[nodiscard]] bool TryGetParameterRaw(const String& name, String& value) const
        {
            for (const auto& parameter : Parameters)
            {
                if (AuthenticationChallengeDetail::EqualsIgnoreCase(parameter.Name(), name))
                {
                    value = parameter.Value();
                    return true;
                }
            }
            return false;
        }
    };

    namespace AuthenticationChallengeDetail
    {
        /// <summary>忽略大小写比较两个字符串（内部重载）。</summary>
        [[nodiscard]] inline bool EqualsIgnoreCase(const String& left, const String& right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        /// <summary>判断字符是否为 HTTP 控制字符。</summary>
        [[nodiscard]] inline bool IsControl(char value) noexcept
        {
            const unsigned char c = static_cast<unsigned char>(value);
            return c < 0x20u || c == 0x7Fu;
        }

        /// <summary>判断字符是否可用于 token68。</summary>
        [[nodiscard]] inline bool IsToken68Char(char value) noexcept
        {
            const unsigned char c = static_cast<unsigned char>(value);
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || value == '-' || value == '.' ||
                   value == '_' || value == '~' || value == '+' || value == '/' ||
                   value == '=';
        }

        /// <summary>判断字符串是否只有尾随填充（=）。</summary>
        [[nodiscard]] inline bool IsOnlyTrailingPadding(const String& value) noexcept
        {
            bool padding = false;
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                if (value[i] == '=') { padding = true; }
                else if (padding) { return false; }
            }
            return true;
        }

        /// <summary>从认证参数文本中读取一个 name=value 片段。</summary>
        [[nodiscard]] inline bool ReadAuthParam(const String& text, SizeType& pos,
                                                 Headers::NameValueHeaderValue& result)
        {
            Headers::HeadersDetail::SkipOws(text, pos);
            String name;
            if (!Headers::HeadersDetail::TryReadToken(text, pos, name)) { return false; }
            Headers::HeadersDetail::SkipOws(text, pos);
            if (pos >= text.Length() || text[pos] != '=') { return false; }
            ++pos;
            Headers::HeadersDetail::SkipOws(text, pos);
            if (pos >= text.Length()) { return false; }

            String value;
            if (text[pos] == '"')
            {
                if (!Headers::HeadersDetail::TryReadQuotedStringRaw(text, pos, value))
                {
                    return false;
                }
            }
            else if (!Headers::HeadersDetail::TryReadToken(text, pos, value))
            {
                return false;
            }
            result = Headers::NameValueHeaderValue(name, value);
            return true;
        }
    }

    /// <summary>认证挑战解析器。</summary>
    class AuthenticationChallengeParser final
    {
    private:
        AuthenticationChallengeParser() = delete;

    public:
        /// <summary>解析一个 WWW-Authenticate 或 Proxy-Authenticate 头值。</summary>
        /// <param name="value">完整头值，可包含多个 challenge。</param>
        /// <param name="result">成功时替换为解析结果；失败时保持不变。</param>
        /// <returns>语法有效时为 true。</returns>
        [[nodiscard]] static bool TryParse(
            const String& value,
            Collections::List<AuthenticationChallenge>& result)
        {
            Collections::List<AuthenticationChallenge> parsed;
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                if (AuthenticationChallengeDetail::IsControl(value[i])) { return false; }
            }

            SizeType pos = 0;
            while (true)
            {
                Headers::HeadersDetail::SkipOws(value, pos);
                if (pos >= value.Length() || value[pos] == ',') { return false; }

                String scheme;
                if (!Headers::HeadersDetail::TryReadToken(value, pos, scheme)) { return false; }
                AuthenticationChallenge challenge;
                challenge.Scheme = scheme;
                Headers::HeadersDetail::SkipOws(value, pos);
                if (pos >= value.Length())
                {
                    parsed.PushBack(std::move(challenge));
                    break;
                }
                if (value[pos] == ',')
                {
                    parsed.PushBack(std::move(challenge));
                    ++pos;
                    continue;
                }

                const SizeType itemStart = pos;
                String firstToken;
                if (!Headers::HeadersDetail::TryReadToken(value, pos, firstToken))
                {
                    return false;
                }
                (void)firstToken;
                Headers::HeadersDetail::SkipOws(value, pos);
                const bool isParameterForm = pos < value.Length() && value[pos] == '=';
                pos = itemStart;

                if (!isParameterForm)
                {
                    const SizeType tokenStart = pos;
                    while (pos < value.Length() &&
                           AuthenticationChallengeDetail::IsToken68Char(value[pos]))
                    {
                        ++pos;
                    }
                    if (pos == tokenStart ||
                        !AuthenticationChallengeDetail::IsOnlyTrailingPadding(
                            value.SubString(tokenStart, pos - tokenStart)))
                    {
                        return false;
                    }
                    challenge.Token68 = value.SubString(tokenStart, pos - tokenStart);
                    Headers::HeadersDetail::SkipOws(value, pos);
                    if (pos < value.Length() && value[pos] != ',') { return false; }
                    parsed.PushBack(std::move(challenge));
                    if (pos >= value.Length()) { break; }
                    ++pos;
                    continue;
                }

                // 参数式 challenge：逗号后若下一个 token 不带 '='，它是新的 scheme。
                pos = itemStart;
                while (true)
                {
                    Headers::NameValueHeaderValue parameter;
                    if (!AuthenticationChallengeDetail::ReadAuthParam(value, pos, parameter))
                    {
                        return false;
                    }
                    challenge.Parameters.PushBack(std::move(parameter));
                    Headers::HeadersDetail::SkipOws(value, pos);
                    if (pos >= value.Length())
                    {
                        parsed.PushBack(std::move(challenge));
                        result = std::move(parsed);
                        return true;
                    }
                    if (value[pos] != ',') { return false; }

                    const SizeType commaEnd = pos + 1;
                    SizeType lookahead = commaEnd;
                    Headers::HeadersDetail::SkipOws(value, lookahead);
                    if (lookahead >= value.Length()) { return false; }
                    String nextName;
                    SizeType afterName = lookahead;
                    if (!Headers::HeadersDetail::TryReadToken(value, afterName, nextName))
                    {
                        return false;
                    }
                    Headers::HeadersDetail::SkipOws(value, afterName);
                    if (afterName < value.Length() && value[afterName] == '=')
                    {
                        pos = commaEnd;
                        continue;
                    }

                    parsed.PushBack(std::move(challenge));
                    pos = commaEnd;
                    break;
                }
            }
            result = std::move(parsed);
            return !result.IsEmpty();
        }

        /// <summary>从头部集合中合并解析同名头部的全部值。</summary>
        /// <param name="headers">HTTP 头部集合。</param>
        /// <param name="headerName">头名（大小写不敏感）。</param>
        /// <param name="result">成功时替换为解析结果。</param>
        /// <returns>找到且全部解析成功时为 true。</returns>
        [[nodiscard]] static bool TryParseHeaders(
            const HttpHeaders& headers,
            const String& headerName,
            Collections::List<AuthenticationChallenge>& result)
        {
            Collections::List<AuthenticationChallenge> parsed;
            bool found = false;
            for (const auto& entry : headers.Entries())
            {
                if (!AuthenticationChallengeDetail::EqualsIgnoreCase(entry.first, headerName))
                {
                    continue;
                }
                found = true;
                Collections::List<AuthenticationChallenge> current;
                if (!TryParse(entry.second, current)) { return false; }
                for (auto& challenge : current) { parsed.PushBack(std::move(challenge)); }
            }
            if (!found || parsed.IsEmpty()) { return false; }
            result = std::move(parsed);
            return true;
        }

        /// <summary>按方案名称查找第一个 challenge。</summary>
        /// <param name="challenges">挑战列表。</param>
        /// <param name="scheme">方案名（大小写不敏感）。</param>
        /// <param name="result">找到时写入挑战。</param>
        /// <returns>找到时为 true。</returns>
        [[nodiscard]] static bool TryFindScheme(
            const Collections::List<AuthenticationChallenge>& challenges,
            const String& scheme,
            AuthenticationChallenge& result)
        {
            for (const auto& challenge : challenges)
            {
                if (AuthenticationChallengeDetail::EqualsIgnoreCase(challenge.Scheme, scheme))
                {
                    result = challenge;
                    return true;
                }
            }
            return false;
        }
    };
}
