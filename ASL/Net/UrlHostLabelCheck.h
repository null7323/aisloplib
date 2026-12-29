// ASL/Net/UrlHostLabelCheck.h
// DNS 主机名标签合法性校验工具
#ifndef ASL_NET_URLHOSTLABELCHECK_H
#define ASL_NET_URLHOSTLABELCHECK_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "Ipv4SubnetInfo.h"
namespace ASL::Net
{
    /// <summary>DNS 主机名标签合法性校验工具。</summary>
    class UrlHostLabelCheck final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlHostLabelCheck() = delete;

        /// <summary>按 LDH 规则校验单个主机名标签。</summary>
        /// <param name="label">标签文本。</param>
        /// <returns>长度 1-63 且首尾为字母数字、中间可含连字符返回 true。</returns>
        [[nodiscard]] static bool IsValidLabel(StringView label) noexcept
        {
            if (label.IsEmpty() || label.Length() > 63) { return false; }
            auto alnum = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); };
            if (!alnum(label[0]) || !alnum(label[label.Length() - 1])) { return false; }
            for (SizeType i = 1; i + 1 < label.Length(); ++i)
            {
                if (!alnum(label[i]) && label[i] != '-') { return false; }
            }
            return true;
        }

        /// <summary>校验完整主机名（允许单个结尾根点）。</summary>
        /// <param name="host">主机名文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidHostname(StringView host) noexcept
        {
            if (host.IsEmpty() || host.Length() > 253) { return false; }
            StringView s = host;
            if (s[s.Length() - 1] == '.') { s = s.SubView(0, s.Length() - 1); }
            if (s.IsEmpty()) { return false; }
            SizeType start = 0;
            for (SizeType i = 0; i <= s.Length(); ++i)
            {
                if (i != s.Length() && s[i] != '.') { continue; }
                if (!IsValidLabel(s.SubView(start, i - start))) { return false; }
                start = i + 1;
            }
            return true;
        }

        /// <summary>统计主机名标签数量（忽略结尾根点）。</summary>
        /// <param name="host">主机名文本。</param>
        /// <returns>标签数量。</returns>
        [[nodiscard]] static SizeType LabelCount(StringView host) noexcept
        {
            if (host.IsEmpty()) { return 0; }
            SizeType len = host.Length();
            if (host[len - 1] == '.') { --len; }
            if (len == 0) { return 0; }
            SizeType count = 1;
            for (SizeType i = 0; i < len; ++i) { if (host[i] == '.') { ++count; } }
            return count;
        }

        /// <summary>返回主机名去除结尾根点后的长度。</summary>
        /// <param name="host">主机名文本。</param>
        /// <returns>有效长度。</returns>
        [[nodiscard]] static SizeType TotalLength(StringView host) noexcept
        {
            if (!host.IsEmpty() && host[host.Length() - 1] == '.') { return host.Length() - 1; }
            return host.Length();
        }

        /// <summary>判断主机名是否为 IPv4 字面量。</summary>
        /// <param name="host">主机名文本。</param>
        /// <returns>是 IPv4 字面量返回 true。</returns>
        [[nodiscard]] static bool IsIpv4Literal(StringView host) noexcept
        {
            UInt32 address = 0;
            return Ipv4SubnetInfo::ParseAddress(host, address);
        }

    };
}
#endif  // ASL_NET_URLHOSTLABELCHECK_H
