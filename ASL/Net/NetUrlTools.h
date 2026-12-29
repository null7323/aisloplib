// ASL/Net/NetUrlTools.h
// URI/URL、查询串、百分号与同源策略工具（由 18 个单类小头合并）
#ifndef ASL_NET_NETURLTOOLS_H
#define ASL_NET_NETURLTOOLS_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "NetAddressTools.h"
namespace ASL::Net
{
    /// <summary>URI scheme 校验与默认端口工具。</summary>
    class UrlSchemeValidate final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlSchemeValidate() = delete;

        /// <summary>按 RFC3986 校验 scheme 语法。</summary>
        /// <param name="scheme">协议名文本。</param>
        /// <returns>首字符为字母且仅含字母、数字、加号、点、连字符返回 true。</returns>
        [[nodiscard]] static bool IsValidScheme(StringView scheme) noexcept
        {
            if (scheme.IsEmpty()) { return false; }
            const char first = scheme[0];
            if (!((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z'))) { return false; }
            for (SizeType i = 1; i < scheme.Length(); ++i)
            {
                const char ch = scheme[i];
                const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                (ch >= '0' && ch <= '9') || ch == '+' || ch == '.' || ch == '-';
                if (!ok) { return false; }
            }
            return true;
        }

        /// <summary>判断是否为常见分层 URI scheme。</summary>
        /// <param name="scheme">协议名文本。</param>
        /// <returns>分层 scheme 返回 true。</returns>
        [[nodiscard]] static bool IsHierarchical(StringView scheme) noexcept
        {
            return EqualsAscii(scheme, StringView("http")) || EqualsAscii(scheme, StringView("https")) ||
                   EqualsAscii(scheme, StringView("ftp")) || EqualsAscii(scheme, StringView("file")) ||
                   EqualsAscii(scheme, StringView("ws")) || EqualsAscii(scheme, StringView("wss"));
        }

        /// <summary>返回 scheme 对应的标准默认端口。</summary>
        /// <param name="scheme">协议名文本。</param>
        /// <returns>默认端口；未知返回 0。</returns>
        [[nodiscard]] static UInt16 DefaultPort(StringView scheme) noexcept
        {
            return SocketAddressFormat::DefaultPort(scheme);
        }

        /// <summary>ASCII 大小写不敏感比较 URI 字符串。</summary>
        /// <param name="a">左侧文本。</param>
        /// <param name="b">右侧文本。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        [[nodiscard]] static bool EqualsAscii(StringView a, StringView b) noexcept
        {
            if (a.Length() != b.Length()) { return false; }
            for (SizeType i = 0; i < a.Length(); ++i)
            {
                char x = a[i], y = b[i];
                if (x >= 'A' && x <= 'Z') { x = static_cast<char>(x + 32); }
                if (y >= 'A' && y <= 'Z') { y = static_cast<char>(y + 32); }
                if (x != y) { return false; }
            }
            return true;
        }

        /// <summary>从完整 URI 中提取 scheme 部分。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <param name="scheme">输出小写 scheme。</param>
        /// <returns>存在合法 scheme 返回 true。</returns>
        [[nodiscard]] static bool ExtractScheme(StringView uri, String& scheme) noexcept
        {
            scheme.Clear();
            const SizeType colon = uri.IndexOf(':');
            if (colon == InvalidIndex || !IsValidScheme(uri.SubView(0, colon))) { return false; }
            for (SizeType i = 0; i < colon; ++i)
            {
                char ch = uri[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch + 32); }
                scheme.PushBack(ch);
            }
            return true;
        }

    };

    /// <summary>URL 路径拼接与点段规范化工具。</summary>
    class UrlPathCombine final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlPathCombine() = delete;

        /// <summary>按 RFC3986 remove_dot_segments 规范化路径。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>规范化后的路径。</returns>
        [[nodiscard]] static String Normalize(StringView path) noexcept
        {
            Collections::List<StringView> segments;
            SizeType start = 0;
            const bool leading = !path.IsEmpty() && path[0] == '/';
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i != path.Length() && path[i] != '/') { continue; }
                const StringView seg = path.SubView(start, i - start);
                if (seg == StringView(".."))
                {
                    if (!segments.IsEmpty() && segments[segments.Count() - 1] != StringView("..")) { segments.RemoveAt(segments.Count() - 1); }
                    else if (!leading) { segments.Add(seg); }
                }
                else if (seg != StringView(".") && !seg.IsEmpty()) { segments.Add(seg); }
                start = i + 1;
            }
            StringBuilder out;
            if (leading) { out.Append('/'); }
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                if (i > 0) { out.Append('/'); }
                out.Append(segments[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>以 base 为基准拼接相对路径并规范化。</summary>
        /// <param name="base">基础路径。</param>
        /// <param name="child">相对路径。</param>
        /// <returns>拼接后的规范路径。</returns>
        [[nodiscard]] static String Join(StringView base, StringView child) noexcept
        {
            if (child.IsEmpty()) { return Normalize(base); }
            if (child[0] == '/') { return Normalize(child); }
            SizeType cut = base.Length();
            while (cut > 0 && base[cut - 1] != '/') { --cut; }
            return Normalize(String(base.SubView(0, cut)) + String(child));
        }

        /// <summary>检测路径中是否存在会越过根目录的上行段。</summary>
        /// <param name="path">待检测路径。</param>
        /// <returns>存在越界上行段返回 true。</returns>
        [[nodiscard]] static bool HasTraversal(StringView path) noexcept
        {
            Int32 depth = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i != path.Length() && path[i] != '/') { continue; }
                const StringView seg = path.SubView(start, i - start);
                if (seg == StringView("..")) { --depth; if (depth < 0) { return true; } }
                else if (seg != StringView(".") && !seg.IsEmpty()) { ++depth; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断路径是否以斜杠结尾。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>以斜杠结尾返回 true。</returns>
        [[nodiscard]] static bool EndsWithSlash(StringView path) noexcept
        {
            return !path.IsEmpty() && path[path.Length() - 1] == '/';
        }

        /// <summary>统计规范化路径中的非空路径段数。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>路径段数量。</returns>
        [[nodiscard]] static SizeType SegmentCount(StringView path) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i != path.Length() && path[i] != '/') { continue; }
                const StringView seg = path.SubView(start, i - start);
                if (!seg.IsEmpty() && seg != StringView(".") && seg != StringView("..")) { ++count; }
                start = i + 1;
            }
            return count;
        }

    };

    /// <summary>URL 查询串增删改查工具。</summary>
    class UrlQueryMerge final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlQueryMerge() = delete;

        /// <summary>向查询串追加一个键值对，保留已有重复键。</summary>
        /// <param name="query">原查询串（可不含前导问号）。</param>
        /// <param name="key">参数名。</param>
        /// <param name="value">参数值。</param>
        /// <returns>追加后的查询串。</returns>
        [[nodiscard]] static String Append(StringView query, StringView key, StringView value) noexcept
        {
            String result(query.Data(), query.Length());
            if (!result.IsEmpty()) { result.PushBack('&'); }
            result.Append(key);
            result.PushBack('=');
            result.Append(value);
            return result;
        }

        /// <summary>设置查询参数，覆盖首个同名键并移除其余同名键。</summary>
        /// <param name="query">原查询串。</param>
        /// <param name="key">参数名。</param>
        /// <param name="value">参数值。</param>
        /// <returns>更新后的查询串。</returns>
        [[nodiscard]] static String Set(StringView query, StringView key, StringView value) noexcept
        {
            StringBuilder out;
            bool replaced = false;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                if (!part.IsEmpty())
                {
                    const SizeType eq = part.IndexOf('=');
                    const StringView k = eq == InvalidIndex ? part : part.SubView(0, eq);
                    if (k == key)
                    {
                        if (!replaced)
                        {
                            if (!out.IsEmpty()) { out.Append('&'); }
                            out.Append(key); out.Append('='); out.Append(value);
                            replaced = true;
                        }
                    }
                    else
                    {
                        if (!out.IsEmpty()) { out.Append('&'); }
                        out.Append(part);
                    }
                }
                start = i + 1;
            }
            if (!replaced)
            {
                if (!out.IsEmpty()) { out.Append('&'); }
                out.Append(key); out.Append('='); out.Append(value);
            }
            return out.ToStringMove();
        }

        /// <summary>移除查询串中所有同名参数。</summary>
        /// <param name="query">原查询串。</param>
        /// <param name="key">参数名。</param>
        /// <returns>移除后的查询串。</returns>
        [[nodiscard]] static String Remove(StringView query, StringView key) noexcept
        {
            StringBuilder out;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                if (!part.IsEmpty())
                {
                    const SizeType eq = part.IndexOf('=');
                    const StringView k = eq == InvalidIndex ? part : part.SubView(0, eq);
                    if (k != key)
                    {
                        if (!out.IsEmpty()) { out.Append('&'); }
                        out.Append(part);
                    }
                }
                start = i + 1;
            }
            return out.ToStringMove();
        }

        /// <summary>统计查询串中的键值对个数。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>非空键值对数量。</returns>
        [[nodiscard]] static SizeType Count(StringView query) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                if (i > start) { ++count; }
                start = i + 1;
            }
            return count;
        }

        /// <summary>判断查询串是否包含指定参数名。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">参数名。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasKey(StringView query, StringView key) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                const SizeType eq = part.IndexOf('=');
                const StringView k = eq == InvalidIndex ? part : part.SubView(0, eq);
                if (k == key) { return true; }
                start = i + 1;
            }
            return false;
        }

    };

    /// <summary>URI 片段解析与剔除工具。</summary>
    class UrlFragmentParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlFragmentParse() = delete;

        /// <summary>提取 URI 中井号后的片段视图。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>片段视图；无片段返回空视图。</returns>
        [[nodiscard]] static StringView Extract(StringView uri) noexcept
        {
            const SizeType hash = uri.IndexOf('#');
            if (hash == InvalidIndex) { return StringView(); }
            return uri.SubView(hash + 1);
        }

        /// <summary>返回去掉片段部分的 URI 文本。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>不含片段的 URI。</returns>
        [[nodiscard]] static String Strip(StringView uri) noexcept
        {
            const SizeType hash = uri.IndexOf('#');
            if (hash == InvalidIndex) { return String(uri.Data(), uri.Length()); }
            return String(uri.SubView(0, hash));
        }

        /// <summary>在查询样式的片段中按键取值。</summary>
        /// <param name="fragment">片段文本。</param>
        /// <param name="key">参数名。</param>
        /// <returns>参数值视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView KeyValue(StringView fragment, StringView key) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= fragment.Length(); ++i)
            {
                if (i != fragment.Length() && fragment[i] != '&') { continue; }
                const StringView part = fragment.SubView(start, i - start);
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && part.SubView(0, eq) == key) { return part.SubView(eq + 1); }
                start = i + 1;
            }
            return StringView();
        }

        /// <summary>统计片段中的参数个数。</summary>
        /// <param name="fragment">片段文本。</param>
        /// <returns>参数个数。</returns>
        [[nodiscard]] static SizeType ParamCount(StringView fragment) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= fragment.Length(); ++i)
            {
                if (i != fragment.Length() && fragment[i] != '&') { continue; }
                if (i > start) { ++count; }
                start = i + 1;
            }
            return count;
        }

        /// <summary>判断 URI 是否含非空片段。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>含非空片段返回 true。</returns>
        [[nodiscard]] static bool HasFragment(StringView uri) noexcept
        {
            return !Extract(uri).IsEmpty();
        }

    };

    /// <summary>URL 百分号编解码工具。</summary>
    class UrlPercentFast final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlPercentFast() = delete;

        /// <summary>对 URL 组件做百分号编码。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="plusForSpace">是否将空格编码为加号。</param>
        /// <returns>编码后的 ASCII 文本。</returns>
        [[nodiscard]] static String Encode(StringView text, bool plusForSpace) noexcept
        {
            static const char kHex[] = "0123456789ABCDEF";
            StringBuilder out;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char c = static_cast<unsigned char>(text[i]);
                const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
                if (unreserved) { out.Append(static_cast<char>(c)); }
                else if (plusForSpace && c == ' ') { out.Append('+'); }
                else
                {
                    out.Append('%'); out.Append(kHex[c >> 4]); out.Append(kHex[c & 0xFu]);
                }
            }
            return out.ToStringMove();
        }

        /// <summary>解码百分号转义序列。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="plusToSpace">是否将加号还原为空格。</param>
        /// <returns>解码后的文本；非法转义保持原样。</returns>
        [[nodiscard]] static String Decode(StringView text, bool plusToSpace) noexcept
        {
            auto hex = [](char ch) -> Int32
            {
                if (ch >= '0' && ch <= '9') { return ch - '0'; }
                if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
                if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
                return -1;
            };
            StringBuilder out;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (plusToSpace && text[i] == '+') { out.Append(' '); continue; }
                if (text[i] == '%' && i + 2 < text.Length())
                {
                    const Int32 hi = hex(text[i + 1]), lo = hex(text[i + 2]);
                    if (hi >= 0 && lo >= 0)
                    {
                        out.Append(static_cast<char>((hi << 4) | lo));
                        i += 2;
                        continue;
                    }
                }
                out.Append(text[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>判断文本是否包含需要百分号编码的字节。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>需要编码返回 true。</returns>
        [[nodiscard]] static bool NeedsEncoding(StringView text) noexcept
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char c = static_cast<unsigned char>(text[i]);
                const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
                if (!unreserved) { return true; }
            }
            return false;
        }

        /// <summary>将单个十六进制字符转换为 0-15 数值。</summary>
        /// <param name="ch">十六进制字符。</param>
        /// <returns>数值；非法字符返回 -1。</returns>
        [[nodiscard]] static Int32 HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        /// <summary>统计合法的百分号转义序列数量。</summary>
        /// <param name="text">编码文本。</param>
        /// <returns>合法转义数量。</returns>
        [[nodiscard]] static SizeType CountEscapes(StringView text) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i + 2 < text.Length(); ++i)
            {
                if (text[i] != '%') { continue; }
                if (HexValue(text[i + 1]) >= 0 && HexValue(text[i + 2]) >= 0) { ++count; i += 2; }
            }
            return count;
        }

    };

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

    /// <summary>Origin 同源判定与 CORS 源匹配工具。</summary>
    class OriginPolicyCheck final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        OriginPolicyCheck() = delete;

        /// <summary>判断两个 URI 是否同源（scheme、host、port 一致）。</summary>
        /// <param name="a">URI A。</param>
        /// <param name="b">URI B。</param>
        /// <returns>同源返回 true。</returns>
        [[nodiscard]] static bool SameOrigin(StringView a, StringView b) noexcept
        {
            String sa, sb, ha, hb; UInt16 pa = 0, pb = 0;
            if (!UrlSchemeValidate::ExtractScheme(a, sa) || !UrlSchemeValidate::ExtractScheme(b, sb)) { return false; }
            if (sa != sb) { return false; }
            const SizeType aa = a.IndexOf('/', sa.Length() + 3);
            const SizeType ab = b.IndexOf('/', sb.Length() + 3);
            const StringView authA = aa == InvalidIndex ? a.SubView(sa.Length() + 3) : a.SubView(sa.Length() + 3, aa - sa.Length() - 3);
            const StringView authB = ab == InvalidIndex ? b.SubView(sb.Length() + 3) : b.SubView(sb.Length() + 3, ab - sb.Length() - 3);
            String ua, ub;
            if (!UrlAuthorityParse::Split(authA, ua, ha, pa) || !UrlAuthorityParse::Split(authB, ub, hb, pb)) { return false; }
            if (pa == 0) { pa = UrlSchemeValidate::DefaultPort(StringView(sa.Data(), sa.Length())); }
            if (pb == 0) { pb = UrlSchemeValidate::DefaultPort(StringView(sb.Data(), sb.Length())); }
            return ha == hb && pa == pb;
        }

        /// <summary>判断 Origin 是否命中允许列表（支持通配符星号）。</summary>
        /// <param name="origin">请求 Origin 值。</param>
        /// <param name="allowed">允许的源列表。</param>
        /// <returns>允许返回 true。</returns>
        [[nodiscard]] static bool IsAllowedOrigin(StringView origin, const Collections::List<StringView>& allowed) noexcept
        {
            for (SizeType i = 0; i < allowed.Count(); ++i)
            {
                if (allowed[i] == StringView("*") || UrlSchemeValidate::EqualsAscii(origin, allowed[i])) { return true; }
            }
            return false;
        }

        /// <summary>判断 Origin 是否指向本机回环主机。</summary>
        /// <param name="origin">Origin 文本。</param>
        /// <returns>localhost 或 127.0.0.1 返回 true。</returns>
        [[nodiscard]] static bool IsLocalhostOrigin(StringView origin) noexcept
        {
            return origin.Contains(StringView("://localhost")) || origin.Contains(StringView("://127.0.0.1")) ||
                   origin.Contains(StringView("://[::1]"));
        }

        /// <summary>提取 Origin 中的协议名。</summary>
        /// <param name="origin">Origin 文本。</param>
        /// <returns>协议名视图；非法返回空视图。</returns>
        [[nodiscard]] static StringView SchemeOf(StringView origin) noexcept
        {
            const SizeType colon = origin.IndexOf(':');
            if (colon == InvalidIndex || !UrlSchemeValidate::IsValidScheme(origin.SubView(0, colon))) { return StringView(); }
            return origin.SubView(0, colon);
        }

        /// <summary>由完整 URI 归一化出 Origin（scheme://host[:port]）。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>Origin 文本；非法返回空串。</returns>
        [[nodiscard]] static String NormalizeOrigin(StringView uri) noexcept
        {
            String scheme;
            if (!UrlSchemeValidate::ExtractScheme(uri, scheme)) { return String(); }
            const SizeType start = scheme.Length() + 3;
            if (start > uri.Length()) { return String(); }
            const SizeType path = uri.IndexOf('/', start);
            StringView auth = path == InvalidIndex ? uri.SubView(start) : uri.SubView(start, path - start);
            String u, h; UInt16 port = 0;
            if (!UrlAuthorityParse::Split(auth, u, h, port)) { return String(); }
            const UInt16 def = UrlSchemeValidate::DefaultPort(StringView(scheme.Data(), scheme.Length()));
            String result = String(scheme) + String("://") + h;
            if (port != 0 && port != def) { result += String(":") + Runtime::Convert::ToString(static_cast<Int32>(port)); }
            return result;
        }

    };

    /// <summary>相对 URI 解析与同源判断工具。</summary>
    class UrlBaseResolve final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlBaseResolve() = delete;

        /// <summary>判断 URI 是否带有合法 scheme。</summary>
        /// <param name="uri">URI 文本。</param>
        /// <returns>绝对 URI 返回 true。</returns>
        [[nodiscard]] static bool IsAbsolute(StringView uri) noexcept
        {
            String scheme;
            return UrlSchemeValidate::ExtractScheme(uri, scheme);
        }

        /// <summary>去除 URI 中的查询串与片段。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>不含查询与片段的 URI。</returns>
        [[nodiscard]] static String StripQueryAndFragment(StringView uri) noexcept
        {
            SizeType cut = uri.Length();
            const SizeType q = uri.IndexOf('?');
            if (q != InvalidIndex && q < cut) { cut = q; }
            const SizeType h = uri.IndexOf('#');
            if (h != InvalidIndex && h < cut) { cut = h; }
            return String(uri.SubView(0, cut));
        }

        /// <summary>返回基础 URI 的目录部分（到最后一个斜杠为止）。</summary>
        /// <param name="uri">基础 URI。</param>
        /// <returns>目录 URI 文本。</returns>
        [[nodiscard]] static String DirectoryOf(StringView uri) noexcept
        {
            const String clean = StripQueryAndFragment(uri);
            const SizeType slash = clean.LastIndexOf('/');
            return slash == InvalidIndex ? String() : clean.SubString(0, slash + 1);
        }

        /// <summary>按 RFC3986 基础规则解析相对 URI 引用。</summary>
        /// <param name="base">基础绝对 URI。</param>
        /// <param name="relative">相对引用。</param>
        /// <returns>解析后的绝对 URI。</returns>
        [[nodiscard]] static String Resolve(StringView base, StringView relative) noexcept
        {
            if (IsAbsolute(relative)) { return String(relative.Data(), relative.Length()); }
            if (relative.Length() >= 2 && relative[0] == '/' && relative[1] == '/')
            {
                String scheme;
                if (!UrlSchemeValidate::ExtractScheme(base, scheme)) { return String(); }
                return String(scheme) + String(":") + String(relative);
            }
            const String cleanBase = StripQueryAndFragment(base);
            const SizeType hash = relative.IndexOf('#');
            const StringView frag = hash == InvalidIndex ? StringView() : relative.SubView(hash);
            const StringView beforeFrag = hash == InvalidIndex ? relative : relative.SubView(0, hash);
            const SizeType q = beforeFrag.IndexOf('?');
            const StringView pathPart = q == InvalidIndex ? beforeFrag : beforeFrag.SubView(0, q);
            const StringView queryPart = q == InvalidIndex ? StringView() : beforeFrag.SubView(q);
            String root;
            const SizeType schemeEnd = cleanBase.IndexOf("://");
            if (schemeEnd != InvalidIndex)
            {
                const SizeType authorityEnd = cleanBase.IndexOf('/', schemeEnd + 3);
                root = authorityEnd == InvalidIndex ? String(cleanBase) : cleanBase.SubString(0, authorityEnd);
            }
            String path;
            if (pathPart.IsEmpty()) { path = cleanBase.SubString(root.Length()); }
            else if (pathPart[0] == '/') { path = String(pathPart); }
            else { path = UrlPathCombine::Join(DirectoryOf(cleanBase).SubString(root.Length()), String(pathPart)); }
            return root + UrlPathCombine::Normalize(StringView(path.Data(), path.Length())) + String(queryPart) + String(frag);
        }

        /// <summary>判断两个 URI 是否同源。</summary>
        /// <param name="a">URI A。</param>
        /// <param name="b">URI B。</param>
        /// <returns>同源返回 true。</returns>
        [[nodiscard]] static bool SameOrigin(StringView a, StringView b) noexcept
        {
            return OriginPolicyCheck::SameOrigin(a, b);
        }

    };

    /// <summary>URL 查询串排序与去重工具。</summary>
    class UrlQuerySort final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlQuerySort() = delete;

        /// <summary>按键名字典序稳定排序查询串。</summary>
        /// <param name="query">查询串（不含前导问号）。</param>
        /// <returns>排序后的查询串。</returns>
        [[nodiscard]] static String Sort(StringView query) noexcept
        {
            Collections::List<std::pair<String, String>> items;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                if (!part.IsEmpty())
                {
                    const SizeType eq = part.IndexOf('=');
                    items.Add({String(eq == InvalidIndex ? part : part.SubView(0, eq)),
                               String(eq == InvalidIndex ? StringView() : part.SubView(eq + 1))});
                }
                start = i + 1;
            }
            for (SizeType i = 1; i < items.Count(); ++i)
            {
                for (SizeType j = i; j > 0 && items[j].first < items[j - 1].first; --j)
                {
                    const auto tmp = items[j]; items[j] = items[j - 1]; items[j - 1] = tmp;
                }
            }
            StringBuilder out;
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (i > 0) { out.Append('&'); }
                out.Append(items[i].first);
                out.Append('=');
                out.Append(items[i].second);
            }
            return out.ToStringMove();
        }

        /// <summary>判断两个查询串是否包含相同键集合（忽略顺序与值）。</summary>
        /// <param name="a">查询串 A。</param>
        /// <param name="b">查询串 B。</param>
        /// <returns>键集合相同返回 true。</returns>
        [[nodiscard]] static bool KeysEqual(StringView a, StringView b) noexcept
        {
            Collections::List<String> keysA, keysB;
            auto collect = [](StringView q, Collections::List<String>& keys)
            {
                SizeType start = 0;
                for (SizeType i = 0; i <= q.Length(); ++i)
                {
                    if (i != q.Length() && q[i] != '&') { continue; }
                    const StringView part = q.SubView(start, i - start);
                    if (!part.IsEmpty())
                    {
                        const SizeType eq = part.IndexOf('=');
                        keys.Add(String(eq == InvalidIndex ? part : part.SubView(0, eq)));
                    }
                    start = i + 1;
                }
                for (SizeType i = 1; i < keys.Count(); ++i)
                {
                    for (SizeType j = i; j > 0 && keys[j] < keys[j - 1]; --j)
                    {
                        const String tmp = keys[j]; keys[j] = keys[j - 1]; keys[j - 1] = tmp;
                    }
                }
            };
            collect(a, keysA);
            collect(b, keysB);
            if (keysA.Count() != keysB.Count()) { return false; }
            for (SizeType i = 0; i < keysA.Count(); ++i) { if (keysA[i] != keysB[i]) { return false; } }
            return true;
        }

        /// <summary>统计查询串中不同键的个数。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>唯一键数量。</returns>
        [[nodiscard]] static SizeType CountUniqueKeys(StringView query) noexcept
        {
            Collections::List<String> keys;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                if (!part.IsEmpty())
                {
                    const SizeType eq = part.IndexOf('=');
                    String key(eq == InvalidIndex ? part : part.SubView(0, eq));
                    bool found = false;
                    for (SizeType k = 0; k < keys.Count(); ++k) { if (keys[k] == key) { found = true; break; } }
                    if (!found) { keys.Add(key); }
                }
                start = i + 1;
            }
            return keys.Count();
        }

        /// <summary>取查询串中指定键的第一个值。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">参数名。</param>
        /// <returns>值视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView FirstValue(StringView query, StringView key) noexcept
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

        /// <summary>将查询串解析为键值对列表。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="out">输出键值对列表（追加）。</param>
        /// <returns>无返回值。</returns>
        static void ToEntries(StringView query, Collections::List<std::pair<String, String>>& out) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                if (i != query.Length() && query[i] != '&') { continue; }
                const StringView part = query.SubView(start, i - start);
                if (!part.IsEmpty())
                {
                    const SizeType eq = part.IndexOf('=');
                    out.Add({String(eq == InvalidIndex ? part : part.SubView(0, eq)),
                             String(eq == InvalidIndex ? StringView() : part.SubView(eq + 1))});
                }
                start = i + 1;
            }
        }

    };

    /// <summary>URL 组件百分号编解码内核内核。</summary>
    class UrlDecodeKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlDecodeKernels() = delete;
        /// <summary>判断 URL 非保留字符。</summary>
        /// <param name="ch">待判断字符。</param>
        /// <returns>无需编码返回 true。</returns>
        [[nodiscard]] static bool IsUnreserved(char ch) noexcept
        {
            return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') ||
                   (ch >= 'A' && ch <= 'Z') || ch == '-' || ch == '_' || ch == '.' || ch == '~';
        }
        /// <summary>按百分号编码非保留字符以外字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>始终成功，返回 true。</returns>
        static bool EncodeComponent(StringView text, String& output)
        {
            static const char hex[] = "0123456789ABCDEF";
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt8 byte = static_cast<UInt8>(text[i]);
                if (IsUnreserved(text[i])) { output.PushBack(text[i]); }
                else
                {
                    output.PushBack('%');
                    output.PushBack(hex[(byte >> 4) & 0xFu]);
                    output.PushBack(hex[byte & 0xFu]);
                }
            }
            return true;
        }
        /// <summary>解码 URL 百分号序列，加号保留原样。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>序列合法返回 true。</returns>
        static bool DecodeComponent(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] != '%')
                {
                    output.PushBack(text[i]);
                    continue;
                }
                if (i + 2 >= text.Length()) { output.Clear(); return false; }
                int hi = -1, lo = -1;
                const char a = text[i + 1], b = text[i + 2];
                if (a >= '0' && a <= '9') { hi = a - '0'; }
                else if (a >= 'a' && a <= 'f') { hi = a - 'a' + 10; }
                else if (a >= 'A' && a <= 'F') { hi = a - 'A' + 10; }
                if (b >= '0' && b <= '9') { lo = b - '0'; }
                else if (b >= 'a' && b <= 'f') { lo = b - 'a' + 10; }
                else if (b >= 'A' && b <= 'F') { lo = b - 'A' + 10; }
                if (hi < 0 || lo < 0) { output.Clear(); return false; }
                output.PushBack(static_cast<char>((hi << 4) | lo));
                i += 2;
            }
            return true;
        }
    };

    /// <summary>URL 主机提取工具。</summary>
    class UrlHostExtract final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlHostExtract() = delete;
        /// <summary>从含 scheme:// 的 URL 提取主机名。</summary>
        /// <param name="url">绝对 URL 文本。</param>
        /// <param name="host">输出主机（IPv6 不含方括号）。</param>
        /// <returns>含合法 scheme 与主机返回 true。</returns>
        [[nodiscard]] static bool Extract(StringView url, String& host)
        {
            host.Clear();
            host.Reserve(url.Length());
            SizeType schemeEnd = InvalidIndex;
            for (SizeType i = 0; i + 2 < url.Length(); ++i)
            {
                if (url[i] == ':' && url[i + 1] == '/' && url[i + 2] == '/')
                {
                    schemeEnd = i;
                    break;
                }
            }
            if (schemeEnd == InvalidIndex || schemeEnd == 0) { return false; }
            SizeType authorityStart = schemeEnd + 3;
            SizeType authorityEnd = authorityStart;
            while (authorityEnd < url.Length() && url[authorityEnd] != '/' &&
                   url[authorityEnd] != '?' && url[authorityEnd] != '#')
            {
                ++authorityEnd;
            }
            for (SizeType i = authorityStart; i < authorityEnd; ++i)
            {
                if (url[i] == '@') { authorityStart = i + 1; }
            }
            if (authorityStart >= authorityEnd) { return false; }
            SizeType hostStart = authorityStart;
            SizeType hostEnd = authorityEnd;
            if (url[hostStart] == '[')
            {
                SizeType close = hostStart + 1;
                while (close < authorityEnd && url[close] != ']') { ++close; }
                if (close >= authorityEnd || close == hostStart + 1) { return false; }
                hostStart += 1;
                hostEnd = close;
            }
            else
            {
                for (SizeType i = hostStart; i < authorityEnd; ++i)
                {
                    if (url[i] == ':') { hostEnd = i; break; }
                }
            }
            if (hostEnd <= hostStart) { return false; }
            for (SizeType i = hostStart; i < hostEnd; ++i) { host.PushBack(url[i]); }
            return true;
        }
    };

    /// <summary>URL 百分号解码工具。</summary>
    class UrlPercentDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPercentDecode() = delete;
        /// <summary>解码 URL 百分号编码，同时把加号转换为空格。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>编码合法返回 true；失败时清空输出并返回 false。</returns>
        [[nodiscard]] static bool Decode(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '+')
                {
                    output.PushBack(' ');
                    continue;
                }
                if (ch == '%')
                {
                    if (i + 2 >= text.Length())
                    {
                        output.Clear();
                        return false;
                    }
                    const int high = HexValue(text[i + 1]);
                    const int low = HexValue(text[i + 2]);
                    if (high < 0 || low < 0)
                    {
                        output.Clear();
                        return false;
                    }
                    output.PushBack(static_cast<char>((high << 4) | low));
                    i += 2;
                    continue;
                }
                output.PushBack(ch);
            }
            return true;
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };

    /// <summary>URL 默认端口归一化工具。</summary>
    class UrlPortNormalize final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPortNormalize() = delete;
        /// <summary>按协议补全或保留端口号；未知协议保留原端口。</summary>
        /// <param name="scheme">协议名（大小写不敏感）。</param>
        /// <param name="port">输入端口，0 表示未指定。</param>
        /// <returns>归一化后的端口，无法确定时返回 0。</returns>
        [[nodiscard]] static UInt16 Normalize(StringView scheme, UInt16 port)
        {
            char lower[16] = {};
            const SizeType n = scheme.Length() < 16 ? scheme.Length() : 16;
            for (SizeType i = 0; i < n; ++i)
            {
                const char ch = scheme[i];
                lower[i] = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
            }
            if (n == 4 && lower[0] == 'h' && lower[1] == 't' && lower[2] == 't' && lower[3] == 'p')
            { return port == 0 ? 80 : port; }
            if (n == 5 && lower[0] == 'h' && lower[1] == 't' && lower[2] == 't' && lower[3] == 'p' && lower[4] == 's')
            { return port == 0 ? 443 : port; }
            if (n == 2 && lower[0] == 'w' && lower[1] == 's')
            { return port == 0 ? 80 : port; }
            if (n == 3 && lower[0] == 'w' && lower[1] == 's' && lower[2] == 's')
            { return port == 0 ? 443 : port; }
            if (n == 3 && lower[0] == 'f' && lower[1] == 't' && lower[2] == 'p')
            { return port == 0 ? 21 : port; }
            return port;
        }
    };

    /// <summary>查询串键存在检测工具。</summary>
    class UrlQueryHasKey final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlQueryHasKey() = delete;
        /// <summary>判断查询串中是否存在指定键，忽略开头的问号。</summary>
        /// <param name="query">查询串，可带或不带 '?' 前缀。</param>
        /// <param name="key">待检测的键名。</param>
        /// <returns>键存在返回 true。</returns>
        [[nodiscard]] static bool Contains(StringView query, StringView key)
        {
            if (key.IsEmpty()) { return false; }
            SizeType start = (!query.IsEmpty() && query[0] == '?') ? 1 : 0;
            SizeType i = start;
            while (i <= query.Length())
            {
                SizeType end = i;
                while (end < query.Length() && query[end] != '&') { ++end; }
                SizeType keyEnd = i;
                while (keyEnd < end && query[keyEnd] != '=') { ++keyEnd; }
                if (query.SubView(i, keyEnd - i) == key) { return true; }
                if (end >= query.Length()) { break; }
                i = end + 1;
            }
            return false;
        }
    };

    /// <summary>URL authority 用户信息拆分工具内核。</summary>
    class UrlUserInfoSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlUserInfoSplit() = delete;
        /// <summary>按最后一个 @ 拆分用户信息与主机端口。</summary>
        /// <param name="authority">URL authority 部分。</param>
        /// <param name="userInfo">输出用户信息视图。</param>
        /// <param name="hostPort">输出 host:port 视图。</param>
        /// <returns>无返回值。</returns>
        static void Split(StringView authority, StringView& userInfo, StringView& hostPort)
        {
            SizeType at = authority.Length();
            for (SizeType i = authority.Length(); i > 0; --i)
            {
                if (authority[i - 1] == '@') { at = i - 1; break; }
            }
            userInfo = authority.SubView(0, at);
            hostPort = (at < authority.Length()) ? authority.SubView(at + 1) : authority;
        }
        /// <summary>按首个冒号拆分用户名与密码。</summary>
        /// <param name="userInfo">用户信息文本。</param>
        /// <param name="user">输出用户名。</param>
        /// <param name="password">输出密码（无冒号时为空）。</param>
        /// <returns>无返回值。</returns>
        static void SplitUserInfo(StringView userInfo, StringView& user, StringView& password)
        {
            SizeType colon = 0;
            while (colon < userInfo.Length() && userInfo[colon] != ':') { ++colon; }
            user = userInfo.SubView(0, colon);
            password = (colon < userInfo.Length()) ? userInfo.SubView(colon + 1) : StringView();
        }
        /// <summary>判断 authority 是否包含用户信息。</summary>
        /// <param name="authority">URL authority 部分。</param>
        /// <returns>包含 @ 返回 true。</returns>
        [[nodiscard]] static bool HasCredentials(StringView authority) noexcept
        {
            const SizeType authorityLength = authority.Length();
            for (SizeType i = 0; i < authorityLength; ++i)
            {
                if (authority[i] == '@') { return true; }
            }
            return false;
        }
    };

    /// <summary>查询串中键值的零拷贝定位。</summary>
    /// <remarks>
    /// 按 '&amp;' 切分后逐段比较键，命中后再找 '='；
    /// 返回值只是原文偏移，调用方需要时再做百分号解码，避免无谓分配。
    /// </remarks>
    class QueryKeyScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QueryKeyScan() = delete;
        /// <summary>统计键值对个数。</summary>
        /// <param name="query">查询串（不含 '?'）。</param>
        /// <returns>非空段个数。</returns>
        [[nodiscard]] static SizeType Count(StringView query) noexcept
        {
            if (query.Length() == 0) { return 0; }
            SizeType total = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                const bool atEnd = i == query.Length();
                if (!atEnd && query.Data()[i] != '&') { continue; }
                if (i > start) { ++total; }
                start = i + 1;
            }
            return total;
        }
        /// <summary>查找键对应的值位置。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">键名。</param>
        /// <param name="valueOffset">输出值在原文中的偏移。</param>
        /// <param name="valueLength">输出值长度。</param>
        /// <returns>命中返回 true（无等号时值长度为 0）。</returns>
        static bool Find(StringView query, StringView key, SizeType& valueOffset,
                         SizeType& valueLength) noexcept
        {
            valueOffset = 0;
            valueLength = 0;
            if (query.Length() == 0 || key.Length() == 0) { return false; }
            SizeType start = 0;
            while (start <= query.Length())
            {
                SizeType end = start;
                while (end < query.Length() && query.Data()[end] != '&') { ++end; }
                SizeType equals = start;
                while (equals < end && query.Data()[equals] != '=') { ++equals; }
                if (equals - start == key.Length())
                {
                    bool matched = true;
                    const SizeType keyLength = key.Length();
                    for (SizeType i = 0; i < keyLength; ++i)
                    {
                        if (query.Data()[start + i] != key.Data()[i])
                        {
                            matched = false;
                            break;
                        }
                    }
                    if (matched)
                    {
                        if (equals < end)
                        {
                            valueOffset = equals + 1;
                            valueLength = end - equals - 1;
                        }
                        else
                        {
                            valueOffset = end;
                            valueLength = 0;
                        }
                        return true;
                    }
                }
                if (end >= query.Length()) { break; }
                start = end + 1;
            }
            return false;
        }
        /// <summary>判断键是否存在（值可空）。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">键名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(StringView query, StringView key) noexcept
        {
            SizeType offset = 0;
            SizeType length = 0;
            return Find(query, key, offset, length);
        }
    };
}
#endif  // ASL_NET_NETURLTOOLS_H
