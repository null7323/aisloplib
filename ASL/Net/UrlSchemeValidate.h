// ASL/Net/UrlSchemeValidate.h
// URI scheme 校验与默认端口工具
#ifndef ASL_NET_URLSCHEMEVALIDATE_H
#define ASL_NET_URLSCHEMEVALIDATE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "SocketAddressFormat.h"
namespace ASL::Net
{
    /// <summary>URI scheme 校验与默认端口工具。</summary>
    class UrlSchemeValidate final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlSchemeValidate() = delete;

        /// <summary>按 RFC3986 校验 scheme 语法。</summary>
        /// <param name="scheme">协议名文本。</param>
        /// <returns>首字符为字母且仅含字母、数字、加号、点、连字符返回 true。</returns>
        [[nodiscard]] static bool IsValidScheme(StringView scheme) noexcept
        {
            if (scheme.IsEmpty()) { return false; }
            const char first = scheme[0];
            if (!((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z'))) { return false; }
            for (SizeType i = 1; i < scheme.Length(); ++i)
            {
                const char ch = scheme[i];
                const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                (ch >= '0' && ch <= '9') || ch == '+' || ch == '.' || ch == '-';
                if (!ok) { return false; }
            }
            return true;
        }

        /// <summary>判断是否为常见分层 URI scheme。</summary>
        /// <param name="scheme">协议名文本。</param>
        /// <returns>分层 scheme 返回 true。</returns>
        [[nodiscard]] static bool IsHierarchical(StringView scheme) noexcept
        {
            return EqualsAscii(scheme, StringView("http")) || EqualsAscii(scheme, StringView("https")) ||
                   EqualsAscii(scheme, StringView("ftp")) || EqualsAscii(scheme, StringView("file")) ||
                   EqualsAscii(scheme, StringView("ws")) || EqualsAscii(scheme, StringView("wss"));
        }

        /// <summary>返回 scheme 对应的标准默认端口。</summary>
        /// <param name="scheme">协议名文本。</param>
        /// <returns>默认端口；未知返回 0。</returns>
        [[nodiscard]] static UInt16 DefaultPort(StringView scheme) noexcept
        {
            return SocketAddressFormat::DefaultPort(scheme);
        }

        /// <summary>ASCII 大小写不敏感比较 URI 字符串。</summary>
        /// <param name="a">左侧文本。</param>
        /// <param name="b">右侧文本。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        [[nodiscard]] static bool EqualsAscii(StringView a, StringView b) noexcept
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

        /// <summary>从完整 URI 中提取 scheme 部分。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <param name="scheme">输出小写 scheme。</param>
        /// <returns>存在合法 scheme 返回 true。</returns>
        [[nodiscard]] static bool ExtractScheme(StringView uri, String& scheme) noexcept
        {
            scheme.Clear();
            const SizeType colon = uri.IndexOf(':');
            if (colon == InvalidIndex || !IsValidScheme(uri.SubView(0, colon))) { return false; }
            for (SizeType i = 0; i < colon; ++i)
            {
                char ch = uri[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch + 32); }
                scheme.PushBack(ch);
            }
            return true;
        }

    };
}
#endif  // ASL_NET_URLSCHEMEVALIDATE_H
