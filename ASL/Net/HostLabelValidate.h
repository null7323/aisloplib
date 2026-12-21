// ASL/Net/HostLabelValidate.h
// DNS 主机名标签合法性校验（字母数字与连字符，长度上限）
#ifndef ASL_NET_HOSTLABELVALIDATE_H
#define ASL_NET_HOSTLABELVALIDATE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>主机名标签校验工具。</summary>
    class HostLabelValidate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostLabelValidate() = delete;
        /// <summary>校验点分主机名是否合法。</summary>
        /// <param name="host">主机名（总长不超过 253）。</param>
        /// <returns>标签 1..63、首尾字母数字且字符集合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView host) noexcept
        {
            if (host.IsEmpty() || host.Length() > 253) { return false; }
            SizeType start = 0;
            while (start <= host.Length())
            {
                SizeType end = start;
                while (end < host.Length() && host[end] != '.') { ++end; }
                const SizeType len = end - start;
                if (len == 0 || len > 63) { return false; }
                if (!IsAlnum(host[start]) || !IsAlnum(host[end - 1])) { return false; }
                for (SizeType i = start; i < end; ++i)
                {
                    const char ch = host[i];
                    if (!IsAlnum(ch) && ch != '-') { return false; }
                }
                if (end >= host.Length()) { break; }
                start = end + 1;
            }
            return true;
        }
    private:
        /// <summary>是否 ASCII 字母数字。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] static bool IsAlnum(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9');
        }
    };
}
#endif  // ASL_NET_HOSTLABELVALIDATE_H
