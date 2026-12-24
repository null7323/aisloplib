// ASL/Net/HttpViaParse.h
// HTTP Via 代理链解析工具
#ifndef ASL_NET_HTTPVIAPARSE_H
#define ASL_NET_HTTPVIAPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP Via 代理链解析工具内核。</summary>
    class HttpViaParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpViaParse() = delete;
        /// <summary>拆分单个 Via 跳字段。</summary>
        /// <param name="hop">单个 hop 文本。</param>
        /// <param name="protocol">输出协议。</param>
        /// <param name="host">输出主机标识。</param>
        /// <param name="comment">输出括号注释。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool SplitHop(StringView hop, StringView& protocol, StringView& host, StringView& comment)
        {
            SizeType p = 0;
            while (p < hop.Length() && hop[p] == ' ') { ++p; }
            SizeType space = p;
            while (space < hop.Length() && hop[space] != ' ' && hop[space] != '(') { ++space; }
            if (space == p) { return false; }
            protocol = hop.SubView(p, space - p);
            p = space;
            while (p < hop.Length() && hop[p] == ' ') { ++p; }
            space = p;
            while (space < hop.Length() && hop[space] != ' ' && hop[space] != '(') { ++space; }
            if (space == p) { return false; }
            host = hop.SubView(p, space - p);
            comment = hop.SubView(space);
            return true;
        }
        /// <summary>统计逗号分隔的代理跳数。</summary>
        /// <param name="headerValue">Via 头值。</param>
        /// <returns>跳数，格式非法返回 0。</returns>
        static SizeType CountHops(StringView headerValue)
        {
            if (headerValue.IsEmpty()) { return 0; }
            SizeType count = 0, i = 0;
            const SizeType headerValueLength = headerValue.Length();
            while (i < headerValueLength)
            {
                SizeType end = i;
                int depth = 0;
                while (end < headerValue.Length())
                {
                    const char ch = headerValue[end];
                    if (ch == '(') { ++depth; }
                    else if (ch == ')' && depth > 0) { --depth; }
                    else if (ch == ',' && depth == 0) { break; }
                    ++end;
                }
                StringView proto, host, comment;
                if (!SplitHop(headerValue.SubView(i, end - i), proto, host, comment)) { return 0; }
                ++count;
                if (end >= headerValue.Length()) { break; }
                i = end + 1;
                if (i >= headerValue.Length()) { return 0; }
            }
            return count;
        }
    };
}
#endif  // ASL_NET_HTTPVIAPARSE_H
