// ASL/Net/AuthBasicCodec.h
// HTTP Basic 认证凭据编解码工具
#ifndef ASL_NET_AUTHBASICCODEC_H
#define ASL_NET_AUTHBASICCODEC_H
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
}
#endif  // ASL_NET_AUTHBASICCODEC_H
