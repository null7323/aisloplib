// ASL/Net/NetSecurityTools.h
// 认证、TLS 与安全响应头工具（由 6 个单类小头合并）
#ifndef ASL_NET_NETSECURITYTOOLS_H
#define ASL_NET_NETSECURITYTOOLS_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "NetUrlTools.h"
#include "NetHttpTools.h"
namespace ASL::Net
{
    /// <summary>HTTP Basic 认证凭据编解码工具。</summary>
    class AuthBasicCodec final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        AuthBasicCodec() = delete;

        /// <summary>将用户名与密码编码为 Base64 凭据。</summary>
        /// <param name="user">用户名。</param>
        /// <param name="password">密码。</param>
        /// <returns>Base64 文本。</returns>
        [[nodiscard]] static String Encode(StringView user, StringView password) noexcept
        {
            String raw = String(user) + String(":") + String(password);
            static const char kTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            StringBuilder out;
            for (SizeType i = 0; i < raw.Length(); i += 3)
            {
                const UInt32 b0 = static_cast<unsigned char>(raw[i]);
                const UInt32 b1 = i + 1 < raw.Length() ? static_cast<unsigned char>(raw[i + 1]) : 0;
                const UInt32 b2 = i + 2 < raw.Length() ? static_cast<unsigned char>(raw[i + 2]) : 0;
                const UInt32 triple = (b0 << 16) | (b1 << 8) | b2;
                out.Append(kTable[(triple >> 18) & 0x3Fu]);
                out.Append(kTable[(triple >> 12) & 0x3Fu]);
                out.Append(i + 1 < raw.Length() ? kTable[(triple >> 6) & 0x3Fu] : '=');
                out.Append(i + 2 < raw.Length() ? kTable[triple & 0x3Fu] : '=');
            }
            return out.ToStringMove();
        }

        /// <summary>解码 Base64 凭据文本。</summary>
        /// <param name="base64">Base64 文本。</param>
        /// <param name="raw">输出 user:password 文本。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView base64, String& raw) noexcept
        {
            raw.Clear();
            if (base64.Length() % 4 != 0) { return false; }
            auto val = [](char c) -> Int32
            {
                if (c >= 'A' && c <= 'Z') { return c - 'A'; }
                if (c >= 'a' && c <= 'z') { return c - 'a' + 26; }
                if (c >= '0' && c <= '9') { return c - '0' + 52; }
                if (c == '+') { return 62; }
                if (c == '/') { return 63; }
                return -1;
            };
            for (SizeType i = 0; i < base64.Length(); i += 4)
            {
                const Int32 a = val(base64[i]), b = val(base64[i + 1]);
                if (a < 0 || b < 0) { return false; }
                const bool p2 = base64[i + 2] == '=', p3 = base64[i + 3] == '=';
                if (p2 && !p3) { return false; }
                // 填充只允许出现在最后一组；并校验规范填充位（防止多解编码）。
                if ((p2 || p3) && i + 4 != base64.Length()) { return false; }
                if (p2)
                {
                    if ((b & 0x0F) != 0) { return false; }
                }
                else if (p3)
                {
                    const Int32 cVal = val(base64[i + 2]);
                    if (cVal < 0 || (cVal & 0x03) != 0) { return false; }
                }
                const Int32 c = p2 ? 0 : val(base64[i + 2]);
                const Int32 d = p3 ? 0 : val(base64[i + 3]);
                if (c < 0 || d < 0) { return false; }
                const UInt32 triple = (static_cast<UInt32>(a) << 18) | (static_cast<UInt32>(b) << 12) |
                                      (static_cast<UInt32>(c) << 6) | static_cast<UInt32>(d);
                raw.PushBack(static_cast<char>((triple >> 16) & 0xFFu));
                if (!p2) { raw.PushBack(static_cast<char>((triple >> 8) & 0xFFu)); }
                if (!p3) { raw.PushBack(static_cast<char>(triple & 0xFFu)); }
            }
            return true;
        }

        /// <summary>解码并拆分 Base64 凭据为用户名与密码。</summary>
        /// <param name="base64">Base64 凭据。</param>
        /// <param name="user">输出用户名。</param>
        /// <param name="password">输出密码。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseCredentials(StringView base64, String& user, String& password) noexcept
        {
            String raw;
            if (!Decode(base64, raw)) { return false; }
            const SizeType colon = raw.IndexOf(':');
            if (colon == InvalidIndex) { return false; }
            user = raw.SubString(0, colon);
            password = raw.SubString(colon + 1);
            return true;
        }

        /// <summary>判断 Authorization 头是否为 Basic 方案。</summary>
        /// <param name="header">Authorization 头值。</param>
        /// <returns>Basic 方案返回 true。</returns>
        [[nodiscard]] static bool IsBasicHeader(StringView header) noexcept
        {
            return HttpAuthChallenge::IsScheme(header, StringView("Basic"));
        }

        /// <summary>构造完整 Authorization: Basic 头值。</summary>
        /// <param name="user">用户名。</param>
        /// <param name="password">密码。</param>
        /// <returns>形如 Basic 后接 Base64 凭据的头值。</returns>
        [[nodiscard]] static String Header(StringView user, StringView password) noexcept
        {
            return String("Basic ") + Encode(user, password);
        }

    };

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

    /// <summary>TLS 加密套件名称解析与分类工具。</summary>
    class TlsCipherSuite final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        TlsCipherSuite() = delete;

        /// <summary>判断是否为常见 TLS 加密套件名。</summary>
        /// <param name="name">套件名，如 TLS_AES_128_GCM_SHA256。</param>
        /// <returns>已知套件返回 true。</returns>
        [[nodiscard]] static bool IsKnownSuite(StringView name) noexcept
        {
            return name == StringView("TLS_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_CHACHA20_POLY1305_SHA256") ||
                   name == StringView("TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256");
        }

        /// <summary>判断是否为 TLS 1.3 套件。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>TLS 1.3 套件返回 true。</returns>
        [[nodiscard]] static bool IsTls13Suite(StringView name) noexcept
        {
            return name == StringView("TLS_AES_128_GCM_SHA256") ||
                   name == StringView("TLS_AES_256_GCM_SHA384") ||
                   name == StringView("TLS_CHACHA20_POLY1305_SHA256");
        }

        /// <summary>判断是否使用 AEAD 认证加密模式。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>含 GCM 或 CHACHA20 返回 true。</returns>
        [[nodiscard]] static bool IsAead(StringView name) noexcept
        {
            return name.Contains(StringView("GCM")) || name.Contains(StringView("CHACHA20")) ||
                   name.Contains(StringView("CCM"));
        }

        /// <summary>从套件名推断对称密钥位数。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>128 或 256；未知返回 0。</returns>
        [[nodiscard]] static Int32 KeyBits(StringView name) noexcept
        {
            if (name.Contains(StringView("AES_256")) || name.Contains(StringView("AES256"))) { return 256; }
            if (name.Contains(StringView("AES_128")) || name.Contains(StringView("AES128")) ||
                name.Contains(StringView("CHACHA20"))) { return 128; }
            return 0;
        }

        /// <summary>判断套件是否为已不推荐的弱算法。</summary>
        /// <param name="name">套件名。</param>
        /// <returns>含 RC4、DES、3DES、NULL 或 MD5 返回 true。</returns>
        [[nodiscard]] static bool IsWeak(StringView name) noexcept
        {
            return name.Contains(StringView("RC4")) || name.Contains(StringView("DES")) ||
                   name.Contains(StringView("NULL")) || name.Contains(StringView("MD5")) ||
                   name.Contains(StringView("EXPORT"));
        }

    };

    /// <summary>TLS 证书指纹格式化与比对工具。</summary>
    class TlsCertFingerprint final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        TlsCertFingerprint() = delete;

        /// <summary>将 32 字节 SHA-256 摘要格式化为冒号分隔十六进制指纹。</summary>
        /// <param name="digest">32 字节摘要。</param>
        /// <returns>大写冒号分隔指纹。</returns>
        [[nodiscard]] static String FormatSha256(const UInt8 digest[32]) noexcept
        {
            static const char kHex[] = "0123456789ABCDEF";
            StringBuilder out;
            for (SizeType i = 0; i < 32; ++i)
            {
                if (i > 0) { out.Append(':'); }
                out.Append(kHex[digest[i] >> 4]);
                out.Append(kHex[digest[i] & 0xFu]);
            }
            return out.ToStringMove();
        }

        /// <summary>将摘要格式化为 base64 证书固定值。</summary>
        /// <param name="digest">32 字节摘要。</param>
        /// <returns>Base64 文本。</returns>
        [[nodiscard]] static String FormatPinned(const UInt8 digest[32]) noexcept
        {
            String raw(reinterpret_cast<const char*>(digest), 32);
            static const char kTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            StringBuilder out;
            for (SizeType i = 0; i < 32; i += 3)
            {
                const UInt32 b0 = static_cast<unsigned char>(raw[i]);
                const UInt32 b1 = i + 1 < 32 ? static_cast<unsigned char>(raw[i + 1]) : 0;
                const UInt32 b2 = i + 2 < 32 ? static_cast<unsigned char>(raw[i + 2]) : 0;
                const UInt32 triple = (b0 << 16) | (b1 << 8) | b2;
                out.Append(kTable[(triple >> 18) & 0x3Fu]);
                out.Append(kTable[(triple >> 12) & 0x3Fu]);
                out.Append(i + 1 < 32 ? kTable[(triple >> 6) & 0x3Fu] : '=');
                out.Append(i + 2 < 32 ? kTable[triple & 0x3Fu] : '=');
            }
            return out.ToStringMove();
        }

        /// <summary>常量时间比较两个 32 字节摘要。</summary>
        /// <param name="a">左侧摘要。</param>
        /// <param name="b">右侧摘要。</param>
        /// <returns>完全相同返回 true。</returns>
        [[nodiscard]] static bool EqualsDigest(const UInt8 a[32], const UInt8 b[32]) noexcept
        {
            unsigned char diff = 0;
            for (SizeType i = 0; i < 32; ++i) { diff |= static_cast<unsigned char>(a[i] ^ b[i]); }
            return diff == 0;
        }

        /// <summary>解析冒号分隔或无分隔的十六进制指纹。</summary>
        /// <param name="text">指纹文本。</param>
        /// <param name="digest">输出 32 字节摘要。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseHex(StringView text, UInt8 digest[32]) noexcept
        {
            SizeType nibbles = 0;
            UInt8 current = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == ':') { continue; }
                const Int32 v = UrlPercentFast::HexValue(ch);
                if (v < 0) { return false; }
                current = static_cast<UInt8>((current << 4) | static_cast<UInt8>(v));
                if (nibbles % 2 == 1)
                {
                    if (nibbles / 2 >= 32) { return false; }
                    digest[nibbles / 2] = current;
                    current = 0;
                }
                ++nibbles;
            }
            return nibbles == 64;
        }

        /// <summary>比对摘要与十六进制或 Base64 固定值。</summary>
        /// <param name="digest">证书摘要。</param>
        /// <param name="pinned">固定指纹文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesPinned(const UInt8 digest[32], StringView pinned) noexcept
        {
            if (pinned.IndexOf(':') != InvalidIndex || pinned.Length() == 64)
            {
                UInt8 other[32];
                return ParseHex(pinned, other) && EqualsDigest(digest, other);
            }
            return FormatPinned(digest) == String(pinned.Data(), pinned.Length());
        }

    };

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

    /// <summary>Bearer 令牌子工具。</summary>
    class HttpBearer final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpBearer() = delete;
        /// <summary>解析 Authorization 中的 Bearer 令牌子。</summary>
        /// <param name="header">头部值。</param>
        /// <param name="token">输出令牌。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, String& token)
        {
            token.Clear();
            token.Reserve(header.Length());
            const StringView t = Trim(header);
            if (t.Length() <= 6 || !EqualsIgnoreCase(t.SubString(0, 6), StringView("Bearer"))) { return false; }
            if (t[6] != ' ' && t[6] != '\t') { return false; }
            SizeType start = 7;
            while (start < t.Length() && (t[start] == ' ' || t[start] == '\t')) { ++start; }
            if (start >= t.Length()) { return false; }
            for (SizeType i = start; i < t.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(t[i]);
                if (ch <= 0x20 || ch >= 0x7F) { return false; }
                token.PushBack(t[i]);
            }
            return true;
        }
        /// <summary>生成 Authorization 的 Bearer 头部值。</summary>
        /// <param name="token">令牌（非空、无空白与控制字符）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>合法返回输出长度，否则 0。</returns>
        [[nodiscard]] static SizeType Format(StringView token, String& output)
        {
            output.Clear();
            output.Reserve(token.Length());
            if (token.IsEmpty()) { return 0; }
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(token[i]);
                if (ch <= 0x20 || ch >= 0x7F) { return 0; }
            }
            output.Append(StringView("Bearer "));
            for (SizeType i = 0; i < token.Length(); ++i) { output.PushBack(token[i]); }
            return output.Length();
        }
    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>裁剪视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType s = 0, e = text.Length();
            while (s < e && (text[s] == ' ' || text[s] == '\t')) { ++s; }
            while (e > s && (text[e - 1] == ' ' || text[e - 1] == '\t')) { --e; }
            return text.SubString(s, e - s);
        }
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };

    /// <summary>网络输入安全审计工具：头注入、请求走私、开放重定向、SSRF 与路径穿越检查。</summary>
    class NetSecurityAudit final
    {
    private:
        [[nodiscard]] static bool EqualIgnoreCase(StringView a, StringView b) noexcept
        {
            if (a.Length() != b.Length()) { return false; }
            for (SizeType i = 0; i < a.Length(); ++i)
            {
                char x = a[i], y = b[i];
                if (x >= 'A' && x <= 'Z') { x = static_cast<char>(x + 32); }
                if (y >= 'A' && y <= 'Z') { y = static_cast<char>(y + 32); }
                if (x != y) { return false; }
            }
            return true;
        }

        [[nodiscard]] static bool IsTokenChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9') || ch == '!' || ch == '#' || ch == '$' ||
                   ch == '%' || ch == '&' || ch == '\'' || ch == '*' || ch == '+' ||
                   ch == '-' || ch == '.' || ch == '^' || ch == '_' || ch == '`' ||
                   ch == '|' || ch == '~';
        }

    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        NetSecurityAudit() = delete;

        /// <summary>校验文本是否为合法 HTTP token（头名/方法名）。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>非空且仅含 token 字符返回 true。</returns>
        [[nodiscard]] static bool IsToken(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (!IsTokenChar(text[i])) { return false; }
            }
            return true;
        }

        /// <summary>检测头名与头值组合是否可能造成 HTTP 头注入/响应拆分。</summary>
        /// <param name="name">头字段名。</param>
        /// <param name="value">头字段值。</param>
        /// <returns>头名非法或头值含 CR、LF、NUL 返回 true。</returns>
        [[nodiscard]] static bool HasHeaderInjection(StringView name, StringView value) noexcept
        {
            if (!IsToken(name)) { return true; }
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                const char ch = value[i];
                if (ch == '\r' || ch == '\n' || ch == '\0') { return true; }
            }
            return false;
        }

        /// <summary>审计原始头部块中的请求走私与解析歧义迹象。</summary>
        /// <param name="rawHeaderBlock">请求或响应头部文本（头行以 CRLF 分隔）。</param>
        /// <returns>位掩码：1 表示同时出现 Content-Length 与 Transfer-Encoding；2 表示多个 Content-Length 值不一致；4 表示头名非法（含空白或非 token 字符）；8 表示 Transfer-Encoding 非 chunked 或以 chunked 之外的值结尾；16 表示存在过时折行（obs-fold）。</returns>
        [[nodiscard]] static UInt32 DetectRequestSmuggling(StringView rawHeaderBlock) noexcept
        {
            UInt32 flags = 0;
            bool hasCl = false, hasTe = false;
            String firstCl;
            SizeType start = 0;
            SizeType i = 0;
            while (i <= rawHeaderBlock.Length())
            {
                if (i != rawHeaderBlock.Length() && rawHeaderBlock[i] != '\n') { ++i; continue; }
                SizeType end = i;
                if (end > start && rawHeaderBlock[end - 1] == '\r') { --end; }
                if (end == start)
                {
                    if (i == rawHeaderBlock.Length()) { break; }
                    ++i; start = i; continue;
                }
                const StringView line = rawHeaderBlock.SubView(start, end - start);
                if (line[0] == ' ' || line[0] == '\t') { flags |= 16u; }
                else
                {
                    const SizeType colon = line.IndexOf(':');
                    if (colon == InvalidIndex || colon == 0)
                    {
                        flags |= 4u;
                    }
                    else
                    {
                        const StringView rawName = line.SubView(0, colon);
                        const StringView name = rawName.Trim();
                        StringView value = line.SubView(colon + 1).Trim();
                        if (!IsToken(rawName)) { flags |= 4u; }
                        if (EqualIgnoreCase(name, StringView("Content-Length")))
                        {
                            if (!hasCl) { firstCl = String(value); hasCl = true; }
                            else if (!EqualIgnoreCase(StringView(firstCl.Data(), firstCl.Length()), value)) { flags |= 2u; }
                        }
                        else if (EqualIgnoreCase(name, StringView("Transfer-Encoding")))
                        {
                            hasTe = true;
                            // 取最后一个编码（逗号分隔）判断是否为 chunked。
                            StringView last = value;
                            const SizeType comma = value.LastIndexOf(',');
                            if (comma != InvalidIndex) { last = value.SubView(comma + 1).Trim(); }
                            if (!EqualIgnoreCase(last, StringView("chunked"))) { flags |= 8u; }
                        }
                    }
                }
                if (i == rawHeaderBlock.Length()) { break; }
                ++i; start = i;
            }
            if (hasCl && hasTe) { flags |= 1u; }
            return flags;
        }

        /// <summary>判断重定向目标是否可能逃逸白名单（开放重定向）。</summary>
        /// <param name="target">Location 或跳转目标文本。</param>
        /// <param name="allowedHost">允许的绝对主机名；为空表示只允许相对路径。</param>
        /// <returns>存在开放重定向风险返回 true；安全的相对路径或白名单绝对地址返回 false。</returns>
        [[nodiscard]] static bool IsOpenRedirectTarget(StringView target, StringView allowedHost) noexcept
        {
            if (target.IsEmpty()) { return true; }
            for (SizeType i = 0; i < target.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(target[i]);
                if (ch < 0x20 || ch == 0x7F || ch == '\\') { return true; }
            }
            if (target.Length() >= 2 && target[0] == '/' && target[1] == '/') { return true; }
            if (target.IndexOf('@') != InvalidIndex) { return true; }
            // 识别 scheme：冒号前必须是合法 scheme 字符才当作绝对 URL。
            const SizeType colon = target.IndexOf(':');
            bool hasScheme = false;
            if (colon != InvalidIndex && colon > 0 && ((target[0] >= 'a' && target[0] <= 'z') || (target[0] >= 'A' && target[0] <= 'Z')))
            {
                hasScheme = true;
                for (SizeType i = 1; i < colon; ++i)
                {
                    const char ch = target[i];
                    if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '+' || ch == '-' || ch == '.'))
                    {
                        hasScheme = false; break;
                    }
                }
            }
            if (!hasScheme) { return false; }
            const StringView scheme = target.SubView(0, colon);
            if (!EqualIgnoreCase(scheme, StringView("http")) && !EqualIgnoreCase(scheme, StringView("https"))) { return true; }
            if (target.Length() < colon + 3 || target[colon + 1] != '/' || target[colon + 2] != '/') { return true; }
            const StringView rest = target.SubView(colon + 3);
            SizeType authorityEnd = rest.Length();
            for (SizeType i = 0; i < rest.Length(); ++i)
            {
                if (rest[i] == '/' || rest[i] == '?' || rest[i] == '#') { authorityEnd = i; break; }
            }
            StringView authority = rest.SubView(0, authorityEnd);
            if (authority.IsEmpty()) { return true; }
            if (allowedHost.IsEmpty()) { return true; }
            StringView host = authority;
            if (host[0] == '[')
            {
                const SizeType close = host.IndexOf(']');
                if (close == InvalidIndex) { return true; }
                host = host.SubView(0, close + 1);
            }
            else
            {
                const SizeType portColon = host.LastIndexOf(':');
                if (portColon != InvalidIndex) { host = host.SubView(0, portColon); }
            }
            return !EqualIgnoreCase(host, allowedHost);
        }

        /// <summary>判断 IPv4 地址是否属于 SSRF 高风险范围。</summary>
        /// <param name="address">IPv4 主机序整数。</param>
        /// <returns>回环、私网、链路本地、未指定、组播、CGNAT 与文档/保留段返回 true。</returns>
        [[nodiscard]] static bool IsSsrfAddress(UInt32 address) noexcept
        {
            const UInt32 a = address >> 24, b = (address >> 16) & 0xFFu, c = (address >> 8) & 0xFFu;
            if (a == 0u || a == 10u || a == 127u || a >= 240u) { return true; }
            if (a == 100u && b >= 64u && b <= 127u) { return true; }
            if (a == 169u && b == 254u) { return true; }
            if (a == 172u && b >= 16u && b <= 31u) { return true; }
            if (a == 192u && b == 168u) { return true; }
            if (a == 192u && b == 0u && (c == 0u || c == 2u)) { return true; }
            if (a == 198u && (b == 18u || b == 19u)) { return true; }
            if (a == 198u && b == 51u && c == 100u) { return true; }
            if (a == 203u && b == 0u && c == 113u) { return true; }
            return false;
        }

        /// <summary>识别非规范的 IP 字面量写法（十进制整数、八进制、十六进制、省略段）。</summary>
        /// <param name="host">主机文本。</param>
        /// <returns>疑似混淆 IP 字面量返回 true。</returns>
        [[nodiscard]] static bool IsSuspiciousIpLiteral(StringView host) noexcept
        {
            if (host.IsEmpty()) { return false; }
            if (host[0] == '0' && host.Length() > 1 && (host[1] == 'x' || host[1] == 'X')) { return true; }
            bool anyNonDigitExceptDots = false;
            SizeType digits = 0, dots = 0;
            for (SizeType i = 0; i < host.Length(); ++i)
            {
                const char ch = host[i];
                if (ch >= '0' && ch <= '9') { ++digits; continue; }
                if (ch == '.') { ++dots; continue; }
                anyNonDigitExceptDots = true;
                break;
            }
            if (anyNonDigitExceptDots) { return false; }
            if (dots == 0) { return digits >= 8; }
            if (dots < 3) { return true; }
            SizeType start = 0;
            for (SizeType i = 0; i <= host.Length(); ++i)
            {
                if (i != host.Length() && host[i] != '.') { continue; }
                const SizeType len = i - start;
                if (len > 3) { return true; }
                if (len > 1 && host[start] == '0') { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断 URL 是否使用脚本执行或内联数据等危险 scheme。</summary>
        /// <param name="uri">URL 文本。</param>
        /// <returns>javascript、data、vbscript、file、blob scheme 返回 true。</returns>
        [[nodiscard]] static bool IsDangerousUrlScheme(StringView uri) noexcept
        {
            SizeType i = 0;
            while (i < uri.Length() && static_cast<unsigned char>(uri[i]) <= 0x20) { ++i; }
            const StringView trimmed = uri.SubView(i);
            const SizeType colon = trimmed.IndexOf(':');
            if (colon == InvalidIndex || colon == 0) { return false; }
            String scheme;
            for (SizeType k = 0; k < colon; ++k)
            {
                char ch = trimmed[k];
                if (ch == ' ' || ch == '\t') { continue; }
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch + 32); }
                scheme.PushBack(ch);
            }
            return scheme == String("javascript") || scheme == String("data") ||
                   scheme == String("vbscript") || scheme == String("file") ||
                   scheme == String("blob");
        }

        /// <summary>检测路径（含百分号编码与反斜杠变体）中的目录穿越。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>存在上跳或绝对路径逃逸风险返回 true。</returns>
        [[nodiscard]] static bool HasPathTraversal(StringView path) noexcept
        {
            String decoded;
            decoded.Reserve(path.Length());
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (path[i] == '%' && i + 2 < path.Length())
                {
                    auto hex = [](char ch) -> Int32
                    {
                        if (ch >= '0' && ch <= '9') { return ch - '0'; }
                        if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
                        if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
                        return -1;
                    };
                    const Int32 hi = hex(path[i + 1]), lo = hex(path[i + 2]);
                    if (hi >= 0 && lo >= 0)
                    {
                        decoded.PushBack(static_cast<char>((hi << 4) | lo));
                        i += 2;
                        continue;
                    }
                }
                decoded.PushBack(path[i]);
            }
            for (SizeType i = 0; i < decoded.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(decoded[i]);
                if (ch == 0 || ch < 0x20 || ch == '\\') { return true; }
            }
            SizeType start = 0;
            for (SizeType i = 0; i <= decoded.Length(); ++i)
            {
                if (i != decoded.Length() && decoded[i] != '/') { continue; }
                if (decoded.SubView(start, i - start) == StringView("..")) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>校验文件名是否可安全用于本地文件落地（禁止路径分隔符、保留名与控制字符）。</summary>
        /// <param name="name">文件名文本。</param>
        /// <returns>安全返回 true。</returns>
        [[nodiscard]] static bool IsSafeFilename(StringView name) noexcept
        {
            if (name.IsEmpty() || name.Length() > 255) { return false; }
            if (name == StringView(".") || name == StringView("..")) { return false; }
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(name[i]);
                if (ch < 0x20 || ch == 0x7F) { return false; }
                if (ch == '/' || ch == '\\' || ch == ':' || ch == '*' || ch == '?' ||
                    ch == '"' || ch == '<' || ch == '>' || ch == '|') { return false; }
            }
            if (name[name.Length() - 1] == ' ' || name[name.Length() - 1] == '.') { return false; }
            String base;
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                const char ch = name[i];
                if (ch == '.') { break; }
                base.PushBack(ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + 32) : ch);
            }
            if (base == String("con") || base == String("prn") || base == String("aux") || base == String("nul")) { return false; }
            if (base.Length() == 4 && (base.SubString(0, 3) == String("com") || base.SubString(0, 3) == String("lpt")) &&
                base[3] >= '1' && base[3] <= '9')
            {
                return false;
            }
            return true;
        }

        /// <summary>不区分长度提前返回的常量时间字符串比较（用于令牌/签名比对）。</summary>
        /// <param name="a">左文本。</param>
        /// <param name="b">右文本。</param>
        /// <returns>长度与内容完全一致返回 true。</returns>
        [[nodiscard]] static bool ConstantTimeEquals(StringView a, StringView b) noexcept
        {
            if (a.Length() != b.Length()) { return false; }
            unsigned char diff = 0;
            for (SizeType i = 0; i < a.Length(); ++i)
            {
                diff |= static_cast<unsigned char>(a[i] ^ b[i]);
            }
            return diff == 0;
        }

        /// <summary>审计 Set-Cookie 头的安全属性缺失情况。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <returns>位掩码：1 缺少 Secure；2 缺少 HttpOnly；4 SameSite=None 但缺少 Secure；8 缺少 SameSite 属性。</returns>
        [[nodiscard]] static UInt32 AuditSetCookie(StringView setCookie) noexcept
        {
            UInt32 flags = 0;
            bool secure = false, httpOnly = false, hasSameSite = false, sameSiteNone = false;
            SizeType start = 0;
            SizeType count = 0;
            for (SizeType i = 0; i <= setCookie.Length(); ++i)
            {
                if (i != setCookie.Length() && setCookie[i] != ';') { continue; }
                const StringView part = setCookie.SubView(start, i - start).Trim();
                if (count > 0 && !part.IsEmpty())
                {
                    const SizeType eq = part.IndexOf('=');
                    const StringView key = (eq == InvalidIndex ? part : part.SubView(0, eq)).Trim();
                    const StringView value = eq == InvalidIndex ? StringView() : part.SubView(eq + 1).Trim();
                    if (EqualIgnoreCase(key, StringView("Secure"))) { secure = true; }
                    else if (EqualIgnoreCase(key, StringView("HttpOnly"))) { httpOnly = true; }
                    else if (EqualIgnoreCase(key, StringView("SameSite")))
                    {
                        hasSameSite = true;
                        if (EqualIgnoreCase(value, StringView("None"))) { sameSiteNone = true; }
                    }
                }
                ++count;
                start = i + 1;
            }
            if (!secure) { flags |= 1u; }
            if (!httpOnly) { flags |= 2u; }
            if (sameSiteNone && !secure) { flags |= 4u; }
            if (!hasSameSite) { flags |= 8u; }
            return flags;
        }
    };
}
#endif  // ASL_NET_NETSECURITYTOOLS_H
