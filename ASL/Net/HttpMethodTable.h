// ============================================================================
//  ASL/Net/HttpMethodTable.h
//  HTTP 方法表：安全性、幂等性与大小写不敏感归一
// ============================================================================
#ifndef ASL_NET_HTTPMETHODTABLE_H
#define ASL_NET_HTTPMETHODTABLE_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>HTTP 标准方法属性查询。</summary>
    class HttpMethodTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpMethodTable() = delete;

        /// <summary>大小写不敏感归一为标准大写方法名。</summary>
        /// <param name="method">输入方法名。</param>
        /// <param name="canonical">输出标准方法名。</param>
        /// <returns>属于已知标准方法返回 true。</returns>
        [[nodiscard]] static bool Canonical(StringView method, String& canonical)
        {
            canonical.Clear();
            static const char* const names[] = {
                "GET", "HEAD", "POST", "PUT", "DELETE", "CONNECT", "OPTIONS",
                "TRACE", "PATCH"
            };
            for (const char* name : names)
            {
                if (EqualsIgnoreCase(method, StringView(name)))
                {
                    canonical = String(name);
                    return true;
                }
            }
            return false;
        }

        /// <summary>判断是否为安全方法。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>GET/HEAD/OPTIONS/TRACE 返回 true。</returns>
        [[nodiscard]] static bool IsSafe(StringView method) noexcept
        {
            return EqualsIgnoreCase(method, StringView("GET")) ||
                   EqualsIgnoreCase(method, StringView("HEAD")) ||
                   EqualsIgnoreCase(method, StringView("OPTIONS")) ||
                   EqualsIgnoreCase(method, StringView("TRACE"));
        }

        /// <summary>判断是否为幂等方法。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>安全方法或 PUT/DELETE 返回 true。</returns>
        [[nodiscard]] static bool IsIdempotent(StringView method) noexcept
        {
            return IsSafe(method) ||
                   EqualsIgnoreCase(method, StringView("PUT")) ||
                   EqualsIgnoreCase(method, StringView("DELETE"));
        }

        /// <summary>判断是否属于标准方法表。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>已知标准方法返回 true。</returns>
        [[nodiscard]] static bool IsKnown(StringView method) noexcept
        {
            String canonical;
            return Canonical(method, canonical);
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'a' && a <= 'z') { a = static_cast<char>(a - 'a' + 'A'); }
                if (b >= 'a' && b <= 'z') { b = static_cast<char>(b - 'a' + 'A'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPMETHODTABLE_H
