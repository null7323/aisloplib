// ASL/Net/SmtpAddressParse.h
// SMTP 邮件地址与尖括号解析工具
#ifndef ASL_NET_SMTPADDRESSPARSE_H
#define ASL_NET_SMTPADDRESSPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlEmailParse.h"
namespace ASL::Net
{
    /// <summary>SMTP 邮件地址与尖括号解析工具。</summary>
    class SmtpAddressParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SmtpAddressParse() = delete;

        /// <summary>解析 Display Name <user@domain> 形式地址。</summary>
        /// <param name="text">地址文本。</param>
        /// <param name="display">输出显示名。</param>
        /// <param name="address">输出邮箱地址。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseBracketed(StringView text, String& display, String& address) noexcept
        {
            display.Clear(); address.Clear();
            const SizeType lt = text.IndexOf('<');
            if (lt == InvalidIndex) { return false; }
            const SizeType gt = text.LastIndexOf('>');
            if (gt == InvalidIndex || gt <= lt) { return false; }
            display = String(text.SubView(0, lt).Trim());
            address = String(text.SubView(lt + 1, gt - lt - 1).Trim());
            return UrlEmailParse::IsValidAddress(StringView(address.Data(), address.Length()));
        }

        /// <summary>解析 SMTP 信封路径 <user@domain> 或 <> 空路径。</summary>
        /// <param name="path">信封回拨路径。</param>
        /// <param name="address">输出邮箱地址。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParsePath(StringView path, String& address) noexcept
        {
            address.Clear();
            if (path == StringView("<>")) { return true; }
            if (path.Length() < 5 || path[0] != '<' || path[path.Length() - 1] != '>') { return false; }
            address = String(path.SubView(1, path.Length() - 2));
            return UrlEmailParse::IsValidAddress(StringView(address.Data(), address.Length()));
        }

        /// <summary>格式化为引号显示名加尖括号地址。</summary>
        /// <param name="display">显示名。</param>
        /// <param name="email">邮箱地址。</param>
        /// <returns>规范化地址文本。</returns>
        [[nodiscard]] static String FormatAddress(StringView display, StringView email) noexcept
        {
            if (display.IsEmpty()) { return String("<") + String(email) + String(">"); }
            return String("\"") + String(display) + String("\" <") + String(email) + String(">");
        }

        /// <summary>判断是否为 SMTP 空反路径（退信）。</summary>
        /// <param name="path">MAIL FROM 路径。</param>
        /// <returns>等于 <> 返回 true。</returns>
        [[nodiscard]] static bool IsNullReversePath(StringView path) noexcept
        {
            return path == StringView("<>");
        }

        /// <summary>统计逗号分隔地址列表中的地址数。</summary>
        /// <param name="list">地址列表文本。</param>
        /// <returns>非空条目数量。</returns>
        [[nodiscard]] static SizeType CountAddresses(StringView list) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= list.Length(); ++i)
            {
                if (i != list.Length() && list[i] != ',') { continue; }
                if (!list.SubView(start, i - start).Trim().IsEmpty()) { ++count; }
                start = i + 1;
            }
            return count;
        }

    };
}
#endif  // ASL_NET_SMTPADDRESSPARSE_H
