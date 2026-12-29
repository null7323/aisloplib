// ASL/Net/UrlAuthorityParse.h
// URI authority 拆分与校验工具
#ifndef ASL_NET_URLAUTHORITYPARSE_H
#define ASL_NET_URLAUTHORITYPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "PortRangeParse.h"
namespace ASL::Net
{
    /// <summary>URI authority 拆分与校验工具。</summary>
    class UrlAuthorityParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlAuthorityParse() = delete;

        /// <summary>拆分 authority 为用户信息、主机与端口。</summary>
        /// <param name="authority">authority 文本。</param>
        /// <param name="userinfo">输出用户信息。</param>
        /// <param name="host">输出主机。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>拆分成功返回 true。</returns>
        [[nodiscard]] static bool Split(StringView authority, String& userinfo, String& host, UInt16& port) noexcept
        {
            userinfo.Clear(); host.Clear(); port = 0;
            if (authority.IsEmpty()) { return false; }
            StringView rest = authority;
            const SizeType at = rest.LastIndexOf('@');
            if (at != InvalidIndex)
            {
                userinfo = String(rest.SubView(0, at));
                rest = rest.SubView(at + 1);
            }
            if (rest.IsEmpty()) { return false; }
            if (rest[0] == '[')
            {
                const SizeType close = rest.IndexOf(']');
                if (close == InvalidIndex) { return false; }
                host = String(rest.SubView(0, close + 1));
                if (close + 1 < rest.Length())
                {
                    if (rest[close + 1] != ':' || !PortRangeParse::ParsePort(rest.SubView(close + 2), port)) { return false; }
                }
                return true;
            }
            const SizeType colon = rest.LastIndexOf(':');
            if (colon != InvalidIndex)
            {
                if (rest.IndexOf(':') != colon || !PortRangeParse::ParsePort(rest.SubView(colon + 1), port)) { return false; }
                rest = rest.SubView(0, colon);
            }
            if (rest.IsEmpty()) { return false; }
            host = String(rest);
            return true;
        }

        /// <summary>判断 authority 是否含用户信息。</summary>
        /// <param name="authority">authority 文本。</param>
        /// <returns>含 at 符号返回 true。</returns>
        [[nodiscard]] static bool HasUserInfo(StringView authority) noexcept
        {
            return authority.IndexOf('@') != InvalidIndex;
        }

        /// <summary>提取不含用户信息、方括号与端口的主机名。</summary>
        /// <param name="authority">authority 文本。</param>
        /// <returns>主机名；非法返回空串。</returns>
        [[nodiscard]] static String HostOnly(StringView authority) noexcept
        {
            String u, h; UInt16 port = 0;
            if (!Split(authority, u, h, port)) { return String(); }
            if (h.Length() >= 2 && h[0] == '[' && h[h.Length() - 1] == ']') { return h.SubString(1, h.Length() - 2); }
            return h;
        }

        /// <summary>提取 authority 中显式指定的端口。</summary>
        /// <param name="authority">authority 文本。</param>
        /// <returns>端口号；未指定或非法返回 0。</returns>
        [[nodiscard]] static UInt16 PortOnly(StringView authority) noexcept
        {
            String u, h; UInt16 port = 0;
            (void)Split(authority, u, h, port);
            return port;
        }

        /// <summary>校验端口文本合法性。</summary>
        /// <param name="text">端口文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidPortText(StringView text) noexcept
        {
            UInt16 port = 0;
            return PortRangeParse::ParsePort(text, port);
        }

    };
}
#endif  // ASL_NET_URLAUTHORITYPARSE_H
