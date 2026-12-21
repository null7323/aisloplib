// ============================================================================
//  ASL/Net/BasicAuthFast.h
//  HTTP Basic 认证头生成与解析（基于查表 Base64，拒绝控制字符）
// ============================================================================
#ifndef ASL_NET_BASICAUTHFAST_H
#define ASL_NET_BASICAUTHFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Cryptography/Encoding.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>HTTP Basic 认证凭据编解码工具。</summary>
    class BasicAuthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BasicAuthFast() = delete;

        /// <summary>生成 Authorization 头的 Basic 凭据值。</summary>
        /// <param name="user">用户名：非空且不含冒号与控制字符。</param>
        /// <param name="password">口令：不含控制字符。</param>
        /// <param name="header">输出：形如 "Basic dXNlcjpwYXNz"。</param>
        /// <returns>参数合法返回 true；失败时 header 为空。</returns>
        [[nodiscard]] static bool Generate(StringView user, StringView password,
                                            String& header)
        {
            header.Clear();
            if (user.IsEmpty() || HasControl(user) || HasControl(password))
            {
                return false;
            }
            for (SizeType index = 0; index < user.Length(); ++index)
            {
                if (user[index] == ':') { return false; }
            }
            String plain;
            for (SizeType index = 0; index < user.Length(); ++index)
            {
                plain.PushBack(user[index]);
            }
            plain.PushBack(':');
            for (SizeType index = 0; index < password.Length(); ++index)
            {
                plain.PushBack(password[index]);
            }
            header = String("Basic ");
            header.Append(Cryptography::Base64::Encode(plain.Data(), plain.Length(), false));
            return true;
        }

        /// <summary>解析 Authorization 头的 Basic 凭据值。</summary>
        /// <param name="header">头部值，方案名大小写不敏感。</param>
        /// <param name="user">输出用户名。</param>
        /// <param name="password">输出口令（允许包含冒号）。</param>
        /// <returns>方案、Base64 与分隔冒号均合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, String& user,
                                         String& password)
        {
            user.Clear();
            password.Clear();
            const StringView trimmed = TrimAscii(header);
            const SizeType schemeLength = 5;
            if (trimmed.Length() <= schemeLength) { return false; }
            if (!EqualsIgnoreCase(trimmed.SubString(0, schemeLength),
                                  StringView("Basic")))
            {
                return false;
            }
            const char separator = trimmed[schemeLength];
            if (separator != ' ' && separator != '\t') { return false; }
            SizeType tokenStart = schemeLength;
            while (tokenStart < trimmed.Length() &&
                   (trimmed[tokenStart] == ' ' || trimmed[tokenStart] == '\t'))
            {
                ++tokenStart;
            }
            if (tokenStart >= trimmed.Length()) { return false; }
            Collections::List<UInt8> decoded;
            if (!Cryptography::Base64::Decode(trimmed.SubString(tokenStart), decoded))
            {
                return false;
            }
            SizeType colon = InvalidIndex;
            for (SizeType index = 0; index < decoded.Count(); ++index)
            {
                const UInt8 value = decoded[index];
                if (value == 0 || value == '\r' || value == '\n') { return false; }
                if (value == ':' && colon == InvalidIndex) { colon = index; }
            }
            if (colon == InvalidIndex || colon == 0) { return false; }
            for (SizeType index = 0; index < colon; ++index)
            {
                user.PushBack(static_cast<char>(decoded[index]));
            }
            for (SizeType index = colon + 1; index < decoded.Count(); ++index)
            {
                password.PushBack(static_cast<char>(decoded[index]));
            }
            return true;
        }

        /// <summary>判断头部是否以 Basic 方案开头（大小写不敏感）。</summary>
        /// <param name="header">头部文本。</param>
        /// <returns>方案为 Basic 且后接空白或结束返回 true。</returns>
        [[nodiscard]] static bool IsBasicScheme(StringView header) noexcept
        {
            const StringView trimmed = TrimAscii(header);
            if (trimmed.Length() < 5) { return false; }
            if (!EqualsIgnoreCase(trimmed.SubString(0, 5), StringView("Basic")))
            {
                return false;
            }
            return trimmed.Length() == 5 || trimmed[5] == ' ' || trimmed[5] == '\t';
        }

    private:
        /// <summary>检查是否含 ASCII 控制字符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含 0x00-0x1F 或 0x7F 返回 true。</returns>
        [[nodiscard]] static bool HasControl(StringView text) noexcept
        {
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(text[index]);
                if (ch < 0x20 || ch == 0x7F) { return true; }
            }
            return false;
        }

        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimAscii(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType index = 0; index < left.Length(); ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_BASICAUTHFAST_H
