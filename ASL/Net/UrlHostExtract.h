// ASL/Net/UrlHostExtract.h
// 从绝对 URL 提取主机名（剥离用户信息、端口与 IPv6 方括号）
#ifndef ASL_NET_URLHOSTEXTRACT_H
#define ASL_NET_URLHOSTEXTRACT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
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
}
#endif  // ASL_NET_URLHOSTEXTRACT_H
