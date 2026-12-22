// ASL/Formats/XmppJid.h
// XMPP JID（local@domain/resource）
#ifndef ASL_FORMATS_XMPPJID_H
#define ASL_FORMATS_XMPPJID_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JID 字段。</summary>
    struct XmppJidInfo
    {
        /// <summary>本地部分（@ 之前）。</summary>
        String Node;
        /// <summary>域部分（必填）。</summary>
        String Domain;
        /// <summary>资源部分（/ 之后）。</summary>
        String Resource;
        /// <summary>是否含本地部分。</summary>
        bool HasNode = false;
        /// <summary>是否含资源部分。</summary>
        bool HasResource = false;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>XMPP JID 解析器。</summary>
    /// <remarks>
    /// 格式为 [node@]domain[/resource]。分隔符是第一个 '@' 与第一个 '/'，
    /// 资源部分允许再含 '@' 与 '/'，本地部分不允许。Bare JID 去掉资源部分。
    /// </remarks>
    class XmppJid final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XmppJid() = delete;

        /// <summary>解析 JID。</summary>
        /// <param name="jid">JID 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>域部分非空且各段自洽时返回 true。</returns>
        static bool Parse(StringView jid, XmppJidInfo& info)
        {
            const StringView text = jid.Trim();
            if (text.IsEmpty()) { return false; }
            const SizeType slash = text.IndexOf('/');
            const StringView bare = slash == StringView::NPos ? text : text.SubString(0, slash);
            const StringView resource = slash == StringView::NPos ? StringView() : text.SubString(slash + 1);
            if (slash != StringView::NPos && resource.IsEmpty()) { return false; }
            if (bare.IsEmpty()) { return false; }
            const SizeType at = bare.IndexOf('@');
            XmppJidInfo result;
            if (at == StringView::NPos)
            {
                result.Domain = String(bare);
            }
            else
            {
                if (at == 0) { return false; }
                result.Node = String(bare.SubString(0, at));
                result.Domain = String(bare.SubString(at + 1));
                result.HasNode = true;
            }
            if (result.Domain.IsEmpty()) { return false; }
            if (result.Domain.Contains(StringView("@"))) { return false; }
            if (slash != StringView::NPos)
            {
                result.Resource = String(resource);
                result.HasResource = true;
            }
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>取 Bare JID（去掉资源部分）。</summary>
        /// <param name="jid">JID 文本。</param>
        /// <returns>规范化后的 bare JID；非法输入返回空串。</returns>
        static String Bare(StringView jid)
        {
            XmppJidInfo info;
            if (!Parse(jid, info)) { return String(); }
            if (!info.HasNode) { return info.Domain; }
            return info.Node + String("@") + info.Domain;
        }

        /// <summary>判断 JID 是否带资源部分。</summary>
        /// <param name="jid">JID 文本。</param>
        /// <returns>含非空资源部分返回 true。</returns>
        static bool IsFullJid(StringView jid)
        {
            XmppJidInfo info;
            return Parse(jid, info) && info.HasResource;
        }
    };
}
#endif  // ASL_FORMATS_XMPPJID_H
