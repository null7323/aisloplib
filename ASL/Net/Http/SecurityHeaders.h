#pragma once

// ============================================================================
//  ASL/Net/Http/SecurityHeaders.h
//  安全响应头策略与 Content-Security-Policy 构建
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    CorsPolicy 解决「谁能跨源读」，本头解决「浏览器拿到响应后该限制什么」：
//    CSP、HSTS、nosniff、X-Frame-Options、Referrer-Policy、Permissions-Policy
//    以及 COOP / COEP / CORP。手写这些头最容易出错的地方不是拼写，而是：
//      * 把用户输入拼进 CSP 指令却不过滤分号 / CRLF，造成**头注入**或指令注入；
//      * 在 HTTP 明文响应里发 Strict-Transport-Security（等于无效且误导）；
//      * preload 不满足 max-age >= 31536000 且 includeSubDomains 就申报预加载；
//      * 同时下发 CSP frame-ancestors 与 X-Frame-Options 却以为两者等价；
//      * 动态生成头值时没有固定顺序，导致缓存 / 测试不稳定。
//
//  设计约定
//  --------------------------------------------------------------------------
//    * 只生成「头名 → 头值」列表，不碰传输层；头值一律经过注入字符校验；
//    * 指令名统一小写，输出时按指令名字典序排列，保证结果可重现；
//    * 配置问题不以异常抛出，而是返回 false 或写进 Warnings，方便启动时审计；
//    * 非 HTTPS 请求不输出 HSTS，并在结果里标记 HstsSuppressed。
//
//  参考
//  --------------------------------------------------------------------------
//    CSP Level 3、RFC 6797 (HSTS)、RFC 8941 / Permissions-Policy、
//    Fetch 的 COOP / COEP / CORP、RFC 9110 §5.6 的头字段语法。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>Referrer-Policy 取值。</summary>
    enum class ReferrerPolicyValue : UInt8
    {
        /// <summary>不下发该头。</summary>
        None,
        /// <summary>no-referrer。</summary>
        NoReferrer,
        /// <summary>no-referrer-when-downgrade。</summary>
        NoReferrerWhenDowngrade,
        /// <summary>origin。</summary>
        Origin,
        /// <summary>origin-when-cross-origin。</summary>
        OriginWhenCrossOrigin,
        /// <summary>same-origin。</summary>
        SameOrigin,
        /// <summary>strict-origin。</summary>
        StrictOrigin,
        /// <summary>strict-origin-when-cross-origin。</summary>
        StrictOriginWhenCrossOrigin,
        /// <summary>unsafe-url（不推荐，仅用于兼容）。</summary>
        UnsafeUrl
    };

    /// <summary>X-Frame-Options 取值。</summary>
    enum class FrameOptionValue : UInt8
    {
        /// <summary>不下发该头。</summary>
        None,
        /// <summary>DENY。</summary>
        Deny,
        /// <summary>SAMEORIGIN。</summary>
        SameOrigin
    };

    /// <summary>Cross-Origin-Opener-Policy 取值。</summary>
    enum class CoopValue : UInt8
    {
        /// <summary>不下发该头。</summary>
        None,
        /// <summary>unsafe-none。</summary>
        UnsafeNone,
        /// <summary>require-corp。</summary>
        RequireCorp,
        /// <summary>same-origin。</summary>
        SameOrigin
    };

    /// <summary>Cross-Origin-Embedder-Policy 取值。</summary>
    enum class CoepValue : UInt8
    {
        /// <summary>不下发该头。</summary>
        None,
        /// <summary>unsafe-none。</summary>
        UnsafeNone,
        /// <summary>require-corp。</summary>
        RequireCorp
    };

    /// <summary>Cross-Origin-Resource-Policy 取值。</summary>
    enum class CorpValue : UInt8
    {
        /// <summary>不下发该头。</summary>
        None,
        /// <summary>same-origin。</summary>
        SameOrigin,
        /// <summary>same-site。</summary>
        SameSite,
        /// <summary>cross-origin。</summary>
        CrossOrigin
    };

    /// <summary>一条待下发的响应头。</summary>
    struct SecurityHeader
    {
        /// <summary>头名。</summary>
        String Name;
        /// <summary>头值。</summary>
        String Value;
    };

    /// <summary>安全头决策结果。</summary>
    struct SecurityHeaderResult
    {
        /// <summary>按固定顺序排列的头列表。</summary>
        Collections::List<SecurityHeader> Headers;
        /// <summary>配置告警（不影响头值，供启动自检使用）。</summary>
        Collections::List<String> Warnings;
        /// <summary>因明文 HTTP 而未下发 HSTS。</summary>
        bool HstsSuppressed = false;
        /// <summary>是否下发了 CSP。</summary>
        bool HasContentSecurityPolicy = false;

        /// <summary>按头名（大小写不敏感）查找头值。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">找到时写入头值。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGet(const String& name, String& value) const
        {
            const std::string needle = AsciiLower(std::string(name.Data(), name.Length()));
            const SizeType HeadersCount = Headers.Count();
            for (SizeType i = 0; i < HeadersCount; ++i)
            {
                const SecurityHeader& header = Headers[i];
                const std::string current(header.Name.Data(), header.Name.Length());
                if (AsciiLower(current) == needle)
                {
                    value = header.Value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>头数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return Headers.Count(); }

    private:
        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string AsciiLower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }
    };

    /// <summary>Content-Security-Policy 构建器。</summary>
    class ContentSecurityPolicy final
    {
    private:
        /// <summary>带值指令（指令名 → 源表达式列表）。</summary>
        std::vector<std::pair<std::string, std::vector<std::string>>> directives_;
        /// <summary>无值指令（upgrade-insecure-requests 等）。</summary>
        std::vector<std::string> flags_;

        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>去掉首尾 OWS。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            std::string::size_type begin = 0;
            std::string::size_type end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(begin, end - begin);
        }

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>是否为合法的指令名 / 无值标志名（小写字母、数字与连字符）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsDirectiveName(const std::string& text)
        {
            if (text.empty() || text.size() > 64) { return false; }
            for (SizeType i = 0; i < text.size(); ++i)
            {
                const char c = text[static_cast<std::string::size_type>(i)];
                const bool alpha = (c >= 'a' && c <= 'z');
                const bool digit = (c >= '0' && c <= '9');
                const bool hyphen = (c == '-');
                if (alpha || digit || hyphen) { continue; }
                return false;
            }
            return text[0] >= 'a' && text[0] <= 'z';
        }

        /// <summary>是否为合法的 CSP 源表达式（拒绝空白、分号、逗号与控制字符）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsSourceExpression(const std::string& text)
        {
            if (text.empty() || text.size() > 512) { return false; }
            for (const char c : text)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u <= 0x20 || u == 0x7F || c == ';' || c == ',') { return false; }
            }
            return true;
        }

        /// <summary>是否为合法的 nonce / hash 内容。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsTokenPayload(const std::string& text)
        {
            if (text.empty() || text.size() > 256) { return false; }
            for (const char c : text)
            {
                const bool alpha = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = (c >= '0' && c <= '9');
                if (alpha || digit || c == '+' || c == '/' || c == '-' || c == '_' || c == '=')
                {
                    continue;
                }
                return false;
            }
            return true;
        }

        /// <summary>查找指令下标。</summary>
        /// <param name="name">指令名（已小写）。</param>
        /// <returns>下标；不存在时返回 directives_.size()。</returns>
        [[nodiscard]] std::vector<std::pair<std::string, std::vector<std::string>>>::size_type
            Find(const std::string& name) const
        {
            for (std::vector<std::pair<std::string, std::vector<std::string>>>::size_type i = 0;
                 i < directives_.size(); ++i)
            {
                if (directives_[i].first == name) { return i; }
            }
            return directives_.size();
        }

        /// <summary>向指令追加一个已校验的源表达式（自动去重）。</summary>
        /// <param name="name">指令名（已小写）。</param>
        /// <param name="source">源表达式。</param>
        void AppendSource(const std::string& name, const std::string& source)
        {
            const auto index = Find(name);
            if (index == directives_.size())
            {
                directives_.emplace_back(name, std::vector<std::string>());
            }
            std::vector<std::string>& sources = directives_[Find(name)].second;
            if (std::find(sources.begin(), sources.end(), source) == sources.end())
            {
                sources.push_back(source);
            }
        }

    public:
        /// <summary>构造空策略。</summary>
        ContentSecurityPolicy() = default;

        /// <summary>追加一个源表达式（指令名大小写不敏感）。</summary>
        /// <param name="directive">指令名，如 default-src / script-src。</param>
        /// <param name="source">源表达式，如 'self' 或 https://cdn.example.com。</param>
        /// <returns>校验通过时 true；含注入字符或空值时 false。</returns>
        bool AddSource(const String& directive, const String& source)
        {
            const std::string name = Lower(Trim(ToStd(directive)));
            const std::string value = Trim(ToStd(source));
            if (!IsDirectiveName(name) || !IsSourceExpression(value)) { return false; }
            AppendSource(name, value);
            return true;
        }

        /// <summary>整体替换一个指令的源列表（全部校验通过才生效）。</summary>
        /// <param name="directive">指令名。</param>
        /// <param name="sources">源表达式列表。</param>
        /// <returns>全部合法时 true；失败时不改动现有策略。</returns>
        bool SetDirective(const String& directive, const Collections::List<String>& sources)
        {
            const std::string name = Lower(Trim(ToStd(directive)));
            if (!IsDirectiveName(name)) { return false; }
            std::vector<std::string> validated;
            for (SizeType i = 0; i < sources.Count(); ++i)
            {
                const std::string value = Trim(ToStd(sources[i]));
                if (!IsSourceExpression(value)) { return false; }
                if (std::find(validated.begin(), validated.end(), value) == validated.end())
                {
                    validated.push_back(value);
                }
            }
            const auto index = Find(name);
            if (index == directives_.size())
            {
                directives_.emplace_back(name, std::move(validated));
            }
            else
            {
                directives_[index].second = std::move(validated);
            }
            return true;
        }

        /// <summary>追加 nonce 源（自动包成 'nonce-...' 形式）。</summary>
        /// <param name="directive">指令名。</param>
        /// <param name="nonce">Base64 形式的 nonce 内容。</param>
        /// <returns>合法时 true。</returns>
        bool AddNonce(const String& directive, const String& nonce)
        {
            const std::string payload = Trim(ToStd(nonce));
            if (!IsTokenPayload(payload)) { return false; }
            return AddSource(directive, MakeString("'nonce-" + payload + "'"));
        }

        /// <summary>追加哈希源（自动包成 'sha256-...' 形式）。</summary>
        /// <param name="directive">指令名。</param>
        /// <param name="algorithm">sha256 / sha384 / sha512。</param>
        /// <param name="digest">Base64 形式的摘要内容。</param>
        /// <returns>合法时 true。</returns>
        bool AddHash(const String& directive, const String& algorithm, const String& digest)
        {
            const std::string name = Lower(Trim(ToStd(directive)));
            const std::string algo = Lower(Trim(ToStd(algorithm)));
            const std::string payload = Trim(ToStd(digest));
            if (!IsDirectiveName(name) || !IsTokenPayload(payload)) { return false; }
            if (algo != "sha256" && algo != "sha384" && algo != "sha512") { return false; }
            if (algo.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") !=
                std::string::npos)
            {
                return false;
            }
            AppendSource(name, "'" + algo + "-" + payload + "'");
            return true;
        }

        /// <summary>追加无值指令（如 upgrade-insecure-requests）。</summary>
        /// <param name="flag">标志名。</param>
        /// <returns>合法时 true。</returns>
        bool AddFlag(const String& flag)
        {
            const std::string name = Lower(Trim(ToStd(flag)));
            if (!IsDirectiveName(name)) { return false; }
            if (std::find(flags_.begin(), flags_.end(), name) == flags_.end())
            {
                flags_.push_back(name);
            }
            return true;
        }

        /// <summary>增删 upgrade-insecure-requests 标志。</summary>
        /// <param name="enabled">是否启用。</param>
        /// <returns>操作成功时 true。</returns>
        bool UpgradeInsecureRequests(bool enabled)
        {
            const std::string name = "upgrade-insecure-requests";
            auto it = std::find(flags_.begin(), flags_.end(), name);
            if (enabled)
            {
                if (it == flags_.end()) { flags_.push_back(name); }
                return true;
            }
            if (it != flags_.end()) { flags_.erase(it); }
            return true;
        }

        /// <summary>移除一个带值指令。</summary>
        /// <param name="directive">指令名。</param>
        /// <returns>原本存在时 true。</returns>
        bool RemoveDirective(const String& directive)
        {
            const std::string name = Lower(Trim(ToStd(directive)));
            const auto index = Find(name);
            if (index == directives_.size()) { return false; }
            directives_.erase(directives_.begin() + static_cast<std::ptrdiff_t>(index));
            return true;
        }

        /// <summary>是否存在某带值指令。</summary>
        /// <param name="directive">指令名。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool HasDirective(const String& directive) const
        {
            return Find(Lower(Trim(ToStd(directive)))) != directives_.size();
        }

        /// <summary>取出某指令的源列表。</summary>
        /// <param name="directive">指令名。</param>
        /// <returns>源列表（不存在时为空）。</returns>
        [[nodiscard]] Collections::List<String> SourcesOf(const String& directive) const
        {
            Collections::List<String> result;
            const auto index = Find(Lower(Trim(ToStd(directive))));
            if (index == directives_.size()) { return result; }
            for (const std::string& source : directives_[index].second)
            {
                result.Add(MakeString(source));
            }
            return result;
        }

        /// <summary>带值指令数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType DirectiveCount() const noexcept
        {
            return static_cast<SizeType>(directives_.size());
        }

        /// <summary>无值标志数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType FlagCount() const noexcept
        {
            return static_cast<SizeType>(flags_.size());
        }

        /// <summary>是否没有任何指令。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return directives_.empty() && flags_.empty();
        }

        /// <summary>清空全部指令。</summary>
        void Clear() noexcept
        {
            directives_.clear();
            flags_.clear();
        }

        /// <summary>序列化为 CSP 头值（按指令名字典序，"; " 分隔）。</summary>
        /// <returns>头值；空策略返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (IsEmpty()) { return String(); }
            std::vector<std::pair<std::string, std::vector<std::string>>> ordered = directives_;
            std::sort(ordered.begin(), ordered.end(),
                      [](const auto& left, const auto& right) { return left.first < right.first; });
            std::vector<std::string> flags = flags_;
            std::sort(flags.begin(), flags.end());
            std::string result;
            for (const auto& entry : ordered)
            {
                if (!result.empty()) { result += "; "; }
                result += entry.first;
                for (const std::string& source : entry.second)
                {
                    result += " ";
                    result += source;
                }
            }
            for (const std::string& flag : flags)
            {
                if (!result.empty()) { result += "; "; }
                result += flag;
            }
            return MakeString(result);
        }
    };

    /// <summary>安全响应头策略配置与生成。</summary>
    class SecurityHeaderPolicy final
    {
    private:
        /// <summary>CSP 构建器。</summary>
        ContentSecurityPolicy csp_;
        /// <summary>是否只上报不阻断。</summary>
        bool cspReportOnly_ = false;
        /// <summary>HSTS max-age（秒）。</summary>
        Int64 hstsMaxAge_ = 0;
        /// <summary>HSTS 是否包含子域。</summary>
        bool hstsIncludeSubDomains_ = false;
        /// <summary>HSTS 是否申报 preload。</summary>
        bool hstsPreload_ = false;
        /// <summary>是否配置 HSTS。</summary>
        bool hstsConfigured_ = false;
        /// <summary>是否下发 nosniff。</summary>
        bool contentTypeNoSniff_ = false;
        /// <summary>X-Frame-Options 配置。</summary>
        FrameOptionValue frameOption_ = FrameOptionValue::None;
        /// <summary>Referrer-Policy 配置。</summary>
        ReferrerPolicyValue referrerPolicy_ = ReferrerPolicyValue::None;
        /// <summary>Permissions-Policy 项（feature → allowlist）。</summary>
        std::vector<std::pair<std::string, std::string>> permissions_;
        /// <summary>COOP 配置。</summary>
        CoopValue coop_ = CoopValue::None;
        /// <summary>COEP 配置。</summary>
        CoepValue coep_ = CoepValue::None;
        /// <summary>CORP 配置。</summary>
        CorpValue corp_ = CorpValue::None;

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            std::string::size_type begin = 0;
            std::string::size_type end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(begin, end - begin);
        }

        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>头值是否不含控制字符、CRLF 与分号。</summary>
        /// <param name="text">文本。</param>
        /// <returns>安全时 true。</returns>
        [[nodiscard]] static bool IsSafeHeaderValue(const std::string& text)
        {
            if (text.empty() || text.size() > 2048) { return false; }
            for (const char c : text)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20 || u == 0x7F || c == ';') { return false; }
            }
            return true;
        }

        /// <summary>Referrer-Policy 枚举转头值。</summary>
        /// <param name="value">枚举值。</param>
        /// <returns>头值；None 返回空串。</returns>
        [[nodiscard]] static String ReferrerText(ReferrerPolicyValue value)
        {
            switch (value)
            {
                case ReferrerPolicyValue::NoReferrer: return String("no-referrer");
                case ReferrerPolicyValue::NoReferrerWhenDowngrade:
                    return String("no-referrer-when-downgrade");
                case ReferrerPolicyValue::Origin: return String("origin");
                case ReferrerPolicyValue::OriginWhenCrossOrigin:
                    return String("origin-when-cross-origin");
                case ReferrerPolicyValue::SameOrigin: return String("same-origin");
                case ReferrerPolicyValue::StrictOrigin: return String("strict-origin");
                case ReferrerPolicyValue::StrictOriginWhenCrossOrigin:
                    return String("strict-origin-when-cross-origin");
                case ReferrerPolicyValue::UnsafeUrl: return String("unsafe-url");
                default: return String();
            }
        }

        /// <summary>COOP 枚举转头值。</summary>
        /// <param name="value">枚举值。</param>
        /// <returns>头值；None 返回空串。</returns>
        [[nodiscard]] static String CoopText(CoopValue value)
        {
            switch (value)
            {
                case CoopValue::UnsafeNone: return String("unsafe-none");
                case CoopValue::RequireCorp: return String("require-corp");
                case CoopValue::SameOrigin: return String("same-origin");
                default: return String();
            }
        }

        /// <summary>COEP 枚举转头值。</summary>
        /// <param name="value">枚举值。</param>
        /// <returns>头值；None 返回空串。</returns>
        [[nodiscard]] static String CoepText(CoepValue value)
        {
            switch (value)
            {
                case CoepValue::UnsafeNone: return String("unsafe-none");
                case CoepValue::RequireCorp: return String("require-corp");
                default: return String();
            }
        }

        /// <summary>CORP 枚举转头值。</summary>
        /// <param name="value">枚举值。</param>
        /// <returns>头值；None 返回空串。</returns>
        [[nodiscard]] static String CorpText(CorpValue value)
        {
            switch (value)
            {
                case CorpValue::SameOrigin: return String("same-origin");
                case CorpValue::SameSite: return String("same-site");
                case CorpValue::CrossOrigin: return String("cross-origin");
                default: return String();
            }
        }

        /// <summary>向结果追加一条头。</summary>
        /// <param name="result">结果。</param>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        static void AppendHeader(SecurityHeaderResult& result, const String& name,
                                 const String& value)
        {
            SecurityHeader header;
            header.Name = name;
            header.Value = value;
            result.Headers.Add(header);
        }

    public:
        /// <summary>构造空策略。</summary>
        SecurityHeaderPolicy() = default;

        /// <summary>取得 CSP 构建器（可就地追加指令）。</summary>
        /// <returns>可写引用。</returns>
        [[nodiscard]] ContentSecurityPolicy& Csp() noexcept { return csp_; }

        /// <summary>取得 CSP 构建器。</summary>
        /// <returns>只读引用。</returns>
        [[nodiscard]] const ContentSecurityPolicy& Csp() const noexcept { return csp_; }

        /// <summary>设置是否只上报 CSP 违规（Content-Security-Policy-Report-Only）。</summary>
        /// <param name="reportOnly">只上报时 true。</param>
        void SetCspReportOnly(bool reportOnly) noexcept { cspReportOnly_ = reportOnly; }

        /// <summary>是否为只上报模式。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool IsCspReportOnly() const noexcept { return cspReportOnly_; }

        /// <summary>配置 HSTS；maxAgeSeconds 小于等于 0 表示关闭。</summary>
        /// <param name="maxAgeSeconds">max-age 秒数。</param>
        /// <param name="includeSubDomains">是否包含子域。</param>
        /// <param name="preload">是否申报预加载列表。</param>
        /// <returns>配置合法时 true；preload 条件不满足时 false 且不改动配置。</returns>
        bool SetHsts(Int64 maxAgeSeconds, bool includeSubDomains = false,
                     bool preload = false)
        {
            if (maxAgeSeconds <= 0)
            {
                hstsConfigured_ = false;
                hstsMaxAge_ = 0;
                hstsIncludeSubDomains_ = false;
                hstsPreload_ = false;
                return true;
            }
            // preload 列表要求 max-age >= 31536000 且 includeSubDomains
            if (preload && (maxAgeSeconds < 31536000 || !includeSubDomains)) { return false; }
            hstsConfigured_ = true;
            hstsMaxAge_ = maxAgeSeconds;
            hstsIncludeSubDomains_ = includeSubDomains;
            hstsPreload_ = preload;
            return true;
        }

        /// <summary>是否配置了 HSTS。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool HasHsts() const noexcept { return hstsConfigured_; }

        /// <summary>设置 X-Content-Type-Options: nosniff。</summary>
        /// <param name="enabled">是否下发。</param>
        void SetContentTypeNoSniff(bool enabled) noexcept { contentTypeNoSniff_ = enabled; }

        /// <summary>设置 X-Frame-Options。</summary>
        /// <param name="value">取值。</param>
        void SetFrameOptions(FrameOptionValue value) noexcept { frameOption_ = value; }

        /// <summary>设置 Referrer-Policy。</summary>
        /// <param name="value">取值。</param>
        void SetReferrerPolicy(ReferrerPolicyValue value) noexcept { referrerPolicy_ = value; }

        /// <summary>追加一条 Permissions-Policy 特性允许列表。</summary>
        /// <param name="feature">特性名，如 geolocation / camera。</param>
        /// <param name="allowlist">允许列表原文；空串表示 () 全拒绝。</param>
        /// <returns>校验通过时 true；同名特性会被覆盖。</returns>
        bool AddPermission(const String& feature, const String& allowlist)
        {
            const std::string name = Lower(Trim(ToStd(feature)));
            const std::string value = Trim(ToStd(allowlist));
            if (name.empty() || name.size() > 64) { return false; }
            for (const char c : name)
            {
                const bool alpha = (c >= 'a' && c <= 'z');
                const bool digit = (c >= '0' && c <= '9');
                if (!alpha && !digit && c != '-') { return false; }
            }
            if (!value.empty() && !IsSafeHeaderValue(value)) { return false; }
            for (auto& entry : permissions_)
            {
                if (entry.first == name)
                {
                    entry.second = value;
                    return true;
                }
            }
            permissions_.emplace_back(name, value);
            return true;
        }

        /// <summary>清空 Permissions-Policy 配置。</summary>
        void ClearPermissions() noexcept { permissions_.clear(); }

        /// <summary>Permissions-Policy 特性数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType PermissionCount() const noexcept
        {
            return static_cast<SizeType>(permissions_.size());
        }

        /// <summary>设置 Cross-Origin-Opener-Policy。</summary>
        /// <param name="value">取值。</param>
        void SetCoop(CoopValue value) noexcept { coop_ = value; }

        /// <summary>设置 Cross-Origin-Embedder-Policy。</summary>
        /// <param name="value">取值。</param>
        void SetCoep(CoepValue value) noexcept { coep_ = value; }

        /// <summary>设置 Cross-Origin-Resource-Policy。</summary>
        /// <param name="value">取值。</param>
        void SetCorp(CorpValue value) noexcept { corp_ = value; }

        /// <summary>套用一组保守的默认配置（nosniff / DENY / 严格 Referrer / CSP 'self'）。</summary>
        void UseRecommendedDefaults()
        {
            contentTypeNoSniff_ = true;
            frameOption_ = FrameOptionValue::Deny;
            referrerPolicy_ = ReferrerPolicyValue::StrictOriginWhenCrossOrigin;
            corp_ = CorpValue::SameOrigin;
            (void)csp_.AddSource(String("default-src"), String("'self'"));
            (void)csp_.AddSource(String("object-src"), String("'none'"));
            (void)csp_.AddSource(String("base-uri"), String("'self'"));
        }

        /// <summary>生成应下发的响应头。</summary>
        /// <param name="isSecure">当前请求是否为 HTTPS（决定 HSTS 是否下发）。</param>
        /// <returns>固定顺序的头列表与配置告警。</returns>
        [[nodiscard]] SecurityHeaderResult Evaluate(bool isSecure) const
        {
            SecurityHeaderResult result;

            if (hstsConfigured_)
            {
                if (!isSecure)
                {
                    result.HstsSuppressed = true;
                    result.Warnings.Add(String("HSTS 只在 HTTPS 响应下发"));
                }
                else
                {
                    std::string value = "max-age=" + std::to_string(hstsMaxAge_);
                    if (hstsIncludeSubDomains_) { value += "; includeSubDomains"; }
                    if (hstsPreload_) { value += "; preload"; }
                    AppendHeader(result, String("Strict-Transport-Security"),
                                 MakeString(value));
                }
            }

            if (!csp_.IsEmpty())
            {
                result.HasContentSecurityPolicy = true;
                AppendHeader(result,
                             cspReportOnly_ ? String("Content-Security-Policy-Report-Only")
                                            : String("Content-Security-Policy"),
                             csp_.ToString());
                if (csp_.HasDirective(String("frame-ancestors")) &&
                    frameOption_ != FrameOptionValue::None)
                {
                    result.Warnings.Add(String("frame-ancestors 优先于 X-Frame-Options"));
                }
                const Collections::List<String> scripts = csp_.SourcesOf(String("script-src"));
                for (SizeType i = 0; i < scripts.Count(); ++i)
                {
                    if (scripts[i] == String("'unsafe-inline'") ||
                        scripts[i] == String("'unsafe-eval'"))
                    {
                        result.Warnings.Add(String("script-src 含不安全源表达式"));
                        break;
                    }
                }
            }

            if (contentTypeNoSniff_)
            {
                AppendHeader(result, String("X-Content-Type-Options"), String("nosniff"));
            }
            if (frameOption_ == FrameOptionValue::Deny)
            {
                AppendHeader(result, String("X-Frame-Options"), String("DENY"));
            }
            else if (frameOption_ == FrameOptionValue::SameOrigin)
            {
                AppendHeader(result, String("X-Frame-Options"), String("SAMEORIGIN"));
            }

            const String referrer = ReferrerText(referrerPolicy_);
            if (!referrer.IsEmpty())
            {
                AppendHeader(result, String("Referrer-Policy"), referrer);
            }

            if (!permissions_.empty())
            {
                std::vector<std::pair<std::string, std::string>> ordered = permissions_;
                std::sort(ordered.begin(), ordered.end(),
                          [](const auto& left, const auto& right)
                          { return left.first < right.first; });
                std::string value;
                for (const auto& entry : ordered)
                {
                    if (!value.empty()) { value += ", "; }
                    value += entry.first + "=(" + entry.second + ")";
                }
                AppendHeader(result, String("Permissions-Policy"), MakeString(value));
            }

            const String coop = CoopText(coop_);
            if (!coop.IsEmpty())
            {
                AppendHeader(result, String("Cross-Origin-Opener-Policy"), coop);
            }
            const String coep = CoepText(coep_);
            if (!coep.IsEmpty())
            {
                AppendHeader(result, String("Cross-Origin-Embedder-Policy"), coep);
            }
            const String corp = CorpText(corp_);
            if (!corp.IsEmpty())
            {
                AppendHeader(result, String("Cross-Origin-Resource-Policy"), corp);
            }
            return result;
        }
    };
}  // namespace ASL::Net::Http
