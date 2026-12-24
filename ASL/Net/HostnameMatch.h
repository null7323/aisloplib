// ============================================================================
//  ASL/Net/HostnameMatch.h
//  主机名模式匹配：精确、.example.com 后缀与 *.example.com 单层以上通配
// ============================================================================
#ifndef ASL_NET_HOSTNAMEMATCH_H
#define ASL_NET_HOSTNAMEMATCH_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>主机名通配匹配工具（忽略大小写）。</summary>
    class HostnameMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostnameMatch() = delete;

        /// <summary>判断主机名是否匹配模式。</summary>
        /// <param name="pattern">模式：精确、*.后缀、.后缀 或 *。</param>
        /// <param name="host">待匹配主机名。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView host) noexcept
        {
            if (pattern.IsEmpty() || host.IsEmpty()) { return false; }
            if (pattern == StringView("*")) { return true; }
            if (pattern.Length() > 2 && pattern[0] == '*' && pattern[1] == '.')
            {
                const StringView suffix = pattern.SubString(1);
                if (host.Length() <= suffix.Length()) { return false; }
                return EqualsIgnoreCase(host.SubString(host.Length() - suffix.Length()), suffix);
            }
            if (pattern[0] == '.')
            {
                if (EqualsIgnoreCase(host, pattern.SubString(1))) { return true; }
                if (host.Length() <= pattern.Length()) { return false; }
                return EqualsIgnoreCase(host.SubString(host.Length() - pattern.Length()),
                                        pattern);
            }
            return EqualsIgnoreCase(host, pattern);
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
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HOSTNAMEMATCH_H
