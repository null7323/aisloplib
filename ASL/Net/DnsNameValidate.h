// ASL/Net/DnsNameValidate.h
// DNS 域名与标签合法性工具
#ifndef ASL_NET_DNSNAMEVALIDATE_H
#define ASL_NET_DNSNAMEVALIDATE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlHostLabelCheck.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>DNS 域名与标签合法性工具。</summary>
    class DnsNameValidate final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        DnsNameValidate() = delete;

        /// <summary>校验 DNS 标签（1-63 字节 LDH 规则）。</summary>
        /// <param name="label">标签文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidLabel(StringView label) noexcept
        {
            return UrlHostLabelCheck::IsValidLabel(label);
        }

        /// <summary>校验完整 DNS 域名（允许结尾根点）。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidName(StringView name) noexcept
        {
            return UrlHostLabelCheck::IsValidHostname(name);
        }

        /// <summary>判断域名是否包含 punycode ACE 前缀。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>含 xn-- 标签返回 true。</returns>
        [[nodiscard]] static bool IsIdnAce(StringView name) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= name.Length(); ++i)
            {
                if (i != name.Length() && name[i] != '.') { continue; }
                const StringView label = name.SubView(start, i - start);
                if (label.Length() >= 4 && UrlSchemeValidate::EqualsAscii(label.SubView(0, 4), StringView("xn--"))) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断是否为通配符证书域名（首标签为星号）。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>以星号标签开头返回 true。</returns>
        [[nodiscard]] static bool IsWildcard(StringView name) noexcept
        {
            return !name.IsEmpty() && name[0] == '*' && (name.Length() == 1 || name[1] == '.');
        }

        /// <summary>统计域名标签数量。</summary>
        /// <param name="name">域名文本。</param>
        /// <returns>标签数。</returns>
        [[nodiscard]] static SizeType LabelCount(StringView name) noexcept
        {
            return UrlHostLabelCheck::LabelCount(name);
        }

    };
}
#endif  // ASL_NET_DNSNAMEVALIDATE_H
