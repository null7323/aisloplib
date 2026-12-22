// ASL/Formats/GopherUrl.h
// Gopher URL
#ifndef ASL_FORMATS_GOPHERURL_H
#define ASL_FORMATS_GOPHERURL_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Gopher URL 字段。</summary>
    struct GopherUrlInfo
    {
        /// <summary>条目类型字符（0 文本、1 目录、7 搜索等）。</summary>
        char Type = '1';
        /// <summary>主机名。</summary>
        String Host;
        /// <summary>端口，缺省 70。</summary>
        UInt16 Port = 70;
        /// <summary>选择器（类型字符之后的路径）。</summary>
        String Selector;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>Gopher URL 解析器。</summary>
    /// <remarks>
    /// 形如 gopher://example.com:70/1/about：路径首字符是条目类型，
    /// 其后（可选的 "/" 之后）是选择器。端口缺省 70，路径缺省时类型取 '1'。
    /// </remarks>
    class GopherUrl final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GopherUrl() = delete;

        /// <summary>默认端口。</summary>
        static constexpr UInt16 DefaultPort = 70;

        /// <summary>解析 Gopher URL。</summary>
        /// <param name="url">URL 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>scheme 与主机都存在返回 true。</returns>
        static bool Parse(StringView url, GopherUrlInfo& info)
        {
            const StringView prefix("gopher://");
            if (!url.StartsWith(prefix)) { return false; }
            const StringView rest = url.SubString(prefix.Length());
            const SizeType slash = rest.IndexOf('/');
            const StringView authority = slash == StringView::NPos ? rest : rest.SubString(0, slash);
            const StringView path = slash == StringView::NPos ? StringView() : rest.SubString(slash + 1);
            if (authority.IsEmpty()) { return false; }
            GopherUrlInfo result;
            const SizeType colon = authority.LastIndexOf(':');
            if (colon != StringView::NPos)
            {
                const StringView portText = authority.SubString(colon + 1);
                if (portText.IsEmpty() || portText.Length() > 5) { return false; }
                SizeType port = 0;
                for (SizeType index = 0; index < portText.Length(); ++index)
                {
                    const char ch = portText.Data()[index];
                    if (ch < '0' || ch > '9') { return false; }
                    port = port * 10 + static_cast<SizeType>(ch - '0');
                }
                if (port == 0 || port > 65535) { return false; }
                result.Port = static_cast<UInt16>(port);
                result.Host = String(authority.SubString(0, colon));
            }
            else
            {
                result.Host = String(authority);
            }
            if (result.Host.IsEmpty()) { return false; }
            if (!path.IsEmpty())
            {
                result.Type = path.Data()[0];
                StringView selector = path.SubString(1);
                if (!selector.IsEmpty() && selector.Data()[0] == '/') { selector = selector.SubString(1); }
                result.Selector = String(selector);
            }
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>判断类型字符是否在 RFC 1436 的定义内。</summary>
        /// <param name="type">类型字符。</param>
        /// <returns>属于 0-9、+、T、g、I、h、s 之一返回 true。</returns>
        static bool IsKnownType(char type) noexcept
        {
            if (type >= '0' && type <= '9') { return true; }
            return type == '+' || type == 'T' || type == 'g' || type == 'I'
                || type == 'h' || type == 's';
        }
    };
}
#endif  // ASL_FORMATS_GOPHERURL_H
