// ASL/Net/UrlEmailParse.h
// mailto URI 与邮箱地址解析工具
#ifndef ASL_NET_URLEMAILPARSE_H
#define ASL_NET_URLEMAILPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlHostLabelCheck.h"
#include "UrlPercentFast.h"
#include "UrlQueryMerge.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>mailto URI 与邮箱地址解析工具。</summary>
    class UrlEmailParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlEmailParse() = delete;

        /// <summary>解析 mailto URI 与 subject 查询参数。</summary>
        /// <param name="uri">mailto 文本。</param>
        /// <param name="address">输出邮箱地址。</param>
        /// <param name="subject">输出主题。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseMailto(StringView uri, String& address, String& subject) noexcept
        {
            address.Clear(); subject.Clear();
            if (uri.Length() < 7 || !UrlSchemeValidate::EqualsAscii(uri.SubView(0, 7), StringView("mailto:"))) { return false; }
            StringView rest = uri.SubView(7);
            const SizeType question = rest.IndexOf('?');
            StringView raw = question == InvalidIndex ? rest : rest.SubView(0, question);
            String local, domain;
            if (!SplitAddress(raw, local, domain)) { return false; }
            address = String(raw);
            subject.Clear();
            if (question != InvalidIndex)
            {
                const StringView query = rest.SubView(question + 1);
                if (UrlQueryMerge::HasKey(query, StringView("subject")))
                {
                    subject = UrlPercentFast::Decode(ExtractParam(query, StringView("subject")), true);
                }
            }
            return true;
        }

        /// <summary>拆分邮箱地址本地部分与域名。</summary>
        /// <param name="email">邮箱地址。</param>
        /// <param name="local">输出本地部分。</param>
        /// <param name="domain">输出域名。</param>
        /// <returns>存在唯一 at 符号且两侧非空返回 true。</returns>
        [[nodiscard]] static bool SplitAddress(StringView email, String& local, String& domain) noexcept
        {
            local.Clear(); domain.Clear();
            const SizeType at = email.IndexOf('@');
            if (at == InvalidIndex || at == 0 || at + 1 >= email.Length()) { return false; }
            if (email.SubView(at + 1).IndexOf('@') != InvalidIndex) { return false; }
            local = String(email.SubView(0, at));
            domain = String(email.SubView(at + 1));
            return true;
        }

        /// <summary>执行邮箱地址的基础语法校验。</summary>
        /// <param name="email">邮箱地址。</param>
        /// <returns>本地部分与域名合法返回 true。</returns>
        [[nodiscard]] static bool IsValidAddress(StringView email) noexcept
        {
            String local, domain;
            if (!SplitAddress(email, local, domain)) { return false; }
            if (local.Length() > 64 || local[0] == '.' || local[local.Length() - 1] == '.') { return false; }
            for (SizeType i = 1; i + 1 < local.Length(); ++i) { if (local[i] == '.' && local[i + 1] == '.') { return false; } }
            return UrlHostLabelCheck::IsValidHostname(StringView(domain.Data(), domain.Length()));
        }

        /// <summary>构造 mailto URI，必要时百分号编码主题。</summary>
        /// <param name="address">邮箱地址。</param>
        /// <param name="subject">主题文本。</param>
        /// <returns>mailto URI。</returns>
        [[nodiscard]] static String BuildMailto(StringView address, StringView subject) noexcept
        {
            String result = String("mailto:") + String(address);
            if (!subject.IsEmpty()) { result += String("?subject=") + UrlPercentFast::Encode(subject, true); }
            return result;
        }

        /// <summary>从查询串中提取指定键的原始值。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">参数名。</param>
        /// <returns>参数值视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView ExtractParam(StringView query, StringView key) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && part.SubView(0, eq) == key) { return part.SubView(eq + 1); }
                start = i + 1;
            }
            return StringView();
        }

    };
}
#endif  // ASL_NET_URLEMAILPARSE_H
