// ASL/Formats/LdapDn.h
// LDAP 可分辨名称（DN）
#ifndef ASL_FORMATS_LDAPDN_H
#define ASL_FORMATS_LDAPDN_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DN 字段。</summary>
    struct LdapDnInfo
    {
        /// <summary>全部 RDN 原文（按书写顺序，未反转义）。</summary>
        Collections::List<String> Rdns;
        /// <summary>第一个 cn 属性的值（未反转义）。</summary>
        String FirstCn;
        /// <summary>RDN 数量。</summary>
        SizeType Count = 0;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>LDAP DN 解析器。</summary>
    /// <remarks>
    /// 形如 cn=foo,ou=bar,dc=example,dc=com。逗号是 RDN 分隔符，
    /// 反斜杠转义的 "\," 属于值本身；本解析器只按未转义的逗号切分，
    /// 不展开多值 RDN（cn=a+uid=b 整体作为一条 RDN）。
    /// </remarks>
    class LdapDn final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LdapDn() = delete;

        /// <summary>解析 DN。</summary>
        /// <param name="dn">DN 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>RDN 数量；空串返回 0。</returns>
        static SizeType Parse(StringView dn, LdapDnInfo& info)
        {
            LdapDnInfo result;
            const StringView text = dn.Trim();
            SizeType start = 0;
            for (SizeType index = 0; index <= text.Length(); ++index)
            {
                const bool atEnd = index == text.Length();
                if (!atEnd)
                {
                    const char ch = text.Data()[index];
                    if (ch == '\\')
                    {
                        ++index;
                        continue;
                    }
                    if (ch != ',') { continue; }
                }
                const StringView piece = text.SubString(start, index - start).Trim();
                if (!piece.IsEmpty())
                {
                    if (result.FirstCn.IsEmpty() && IsCn(AttributeOf(piece)))
                    {
                        result.FirstCn = ValueOf(piece);
                    }
                    result.Rdns.PushBack(String(piece));
                    ++result.Count;
                }
                start = index + 1;
            }
            result.IsValid = result.Count > 0;
            const SizeType count = result.IsValid ? result.Count : 0;
            info = std::move(result);
            return count;
        }

        /// <summary>取一条 RDN 的属性名。</summary>
        /// <param name="rdn">形如 cn=foo 的文本。</param>
        /// <returns>等号之前的部分；无等号返回整段。</returns>
        static String AttributeOf(StringView rdn)
        {
            const SizeType equals = rdn.IndexOf('=');
            return String((equals == StringView::NPos ? rdn : rdn.SubString(0, equals)).Trim());
        }

        /// <summary>取一条 RDN 的值。</summary>
        /// <param name="rdn">形如 cn=foo 的文本。</param>
        /// <returns>等号之后的部分；无等号返回空串。</returns>
        static String ValueOf(StringView rdn)
        {
            const SizeType equals = rdn.IndexOf('=');
            if (equals == StringView::NPos) { return String(); }
            return String(rdn.SubString(equals + 1).Trim());
        }

    private:
        /// <summary>判断属性名是否是 cn（大小写不敏感）。</summary>
        /// <param name="attribute">属性名。</param>
        /// <returns>是 cn 返回 true。</returns>
        static bool IsCn(const String& attribute) noexcept
        {
            if (attribute.Length() != 2) { return false; }
            const char first = attribute.Data()[0];
            const char second = attribute.Data()[1];
            const bool firstOk = first == 'c' || first == 'C';
            const bool secondOk = second == 'n' || second == 'N';
            return firstOk && secondOk;
        }
    };
}
#endif  // ASL_FORMATS_LDAPDN_H
