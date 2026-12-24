// ASL/Formats/SetCookieHeader.h
// Set-Cookie 响应头
#ifndef ASL_FORMATS_SETCOOKIEHEADER_H
#define ASL_FORMATS_SETCOOKIEHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Set-Cookie 头字段。</summary>
    struct SetCookieHeaderInfo
    {
        /// <summary>cookie 名。</summary>
        String Name;
        /// <summary>cookie 值。</summary>
        String Value;
        /// <summary>Expires 属性的原样文本。</summary>
        String Expires;
        /// <summary>Max-Age 属性值（秒）。</summary>
        Int64 MaxAge = 0;
        /// <summary>是否出现 Max-Age 属性（MaxAge 为 0 时据此区分）。</summary>
        bool HasMaxAge = false;
        /// <summary>Domain 属性。</summary>
        String Domain;
        /// <summary>Path 属性。</summary>
        String Path;
        /// <summary>HttpOnly 标志。</summary>
        bool HttpOnly = false;
        /// <summary>Secure 标志。</summary>
        bool Secure = false;
    };

    /// <summary>Set-Cookie 头解析器。</summary>
    /// <remarks>
    /// 第一段是 name=value，其后是分号分隔的属性。属性名大小写不敏感，
    /// 值两侧空白会被裁掉；属性值里不再按逗号拆分（Expires 含逗号）。
    /// </remarks>
    class SetCookieHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SetCookieHeader() = delete;

        /// <summary>解析 Set-Cookie 头。</summary>
        /// <param name="header">头值（不含 "Set-Cookie:" 前缀）。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>存在合法的 name=value 段返回 true。</returns>
        static bool Parse(StringView header, SetCookieHeaderInfo& info)
        {
            const Collections::List<StringView> parts = header.Split(';');
            if (parts.Count() == 0) { return false; }
            const StringView pair = parts[0].Trim();
            const SizeType equals = pair.IndexOf('=');
            if (equals == StringView::NPos || equals == 0) { return false; }
            SetCookieHeaderInfo result;
            result.Name = String(pair.SubString(0, equals).Trim());
            result.Value = String(pair.SubString(equals + 1).Trim());
            for (SizeType index = 1; index < parts.Count(); ++index)
            {
                const StringView item = parts[index].Trim();
                if (item.IsEmpty()) { continue; }
                const SizeType split = item.IndexOf('=');
                const StringView key = (split == StringView::NPos ? item : item.SubString(0, split)).Trim();
                const StringView value = split == StringView::NPos ? StringView() : item.SubString(split + 1).Trim();
                if (SameIgnoreCase(key, "expires")) { result.Expires = String(value); }
                else if (SameIgnoreCase(key, "max-age"))
                {
                    result.MaxAge = ToInt64(value);
                    result.HasMaxAge = true;
                }
                else if (SameIgnoreCase(key, "domain")) { result.Domain = String(value); }
                else if (SameIgnoreCase(key, "path")) { result.Path = String(value); }
                else if (SameIgnoreCase(key, "httponly")) { result.HttpOnly = true; }
                else if (SameIgnoreCase(key, "secure")) { result.Secure = true; }
            }
            info = std::move(result);
            return true;
        }

        /// <summary>判断是否是会话 cookie。</summary>
        /// <param name="info">字段。</param>
        /// <returns>既无 Max-Age 也无 Expires 返回 true。</returns>
        [[nodiscard]] static bool IsSessionCookie(const SetCookieHeaderInfo& info) noexcept
        {
            return !info.HasMaxAge && info.Expires.IsEmpty();
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="text">待比较文本。</param>
        /// <param name="pattern">小写单词，如 "httponly"。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        static bool SameIgnoreCase(StringView text, StringView pattern) noexcept
        {
            if (text.Length() != pattern.Length()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                char left = text.Data()[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left + 32); }
                if (left != pattern.Data()[index]) { return false; }
            }
            return true;
        }

        /// <summary>解析十进制整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值；无法解析返回 0。</returns>
        static Int64 ToInt64(StringView text) noexcept
        {
            SizeType index = 0;
            bool negative = false;
            if (index < text.Length() && text.Data()[index] == '-')
            {
                negative = true;
                ++index;
            }
            Int64 value = 0;
            for (; index < text.Length(); ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { break; }
                value = value * 10 + static_cast<Int64>(ch - '0');
            }
            return negative ? -value : value;
        }
    };
}
#endif  // ASL_FORMATS_SETCOOKIEHEADER_H
