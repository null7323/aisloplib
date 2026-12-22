// ASL/Net/UrlSchemeScan.h
// URL 方案与主机单遍扫描
#ifndef ASL_NET_URLSCHEMESCAN_H
#define ASL_NET_URLSCHEMESCAN_H
#include "../Core/Types.h"
namespace ASL::Net
{
    /// <summary>URL 组成部件的零拷贝定位。</summary>
    /// <remarks>
    /// 只扫描一遍：先找 "://"，再找路径/查询/片段的起点，
    /// 输出全部是 (偏移, 长度)，调用方按需切片，不做字符串分配。
    /// </remarks>
    class UrlSchemeScan final
    {
    public:
        /// <summary>各部分在原文中的位置。</summary>
        struct Parts
        {
            /// <summary>方案（如 https）偏移。</summary>
            SizeType SchemeOffset = 0;
            /// <summary>方案长度。</summary>
            SizeType SchemeLength = 0;
            /// <summary>主机（含端口）偏移。</summary>
            SizeType AuthorityOffset = 0;
            /// <summary>主机（含端口）长度。</summary>
            SizeType AuthorityLength = 0;
            /// <summary>路径偏移（不含查询）。</summary>
            SizeType PathOffset = 0;
            /// <summary>路径长度。</summary>
            SizeType PathLength = 0;
            /// <summary>查询串偏移（不含 '?'）。</summary>
            SizeType QueryOffset = 0;
            /// <summary>查询串长度。</summary>
            SizeType QueryLength = 0;
            /// <summary>是否带 "://" 分隔。</summary>
            bool HasAuthority = false;
        };
        /// <summary>静态类，禁止实例化。</summary>
        UrlSchemeScan() = delete;
        /// <summary>解析 URL 部件位置。</summary>
        /// <param name="url">URL 文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>部件位置；缺少方案分隔时 HasAuthority 为 false。</returns>
        [[nodiscard]] static Parts Scan(const char* url, SizeType length) noexcept
        {
            Parts parts;
            if (url == nullptr || length == 0) { return parts; }
            SizeType separator = length;
            for (SizeType i = 0; i + 2 < length; ++i)
            {
                if (url[i] == ':' && url[i + 1] == '/' && url[i + 2] == '/')
                {
                    separator = i;
                    break;
                }
            }
            if (separator >= length)
            {
                parts.PathLength = length;
                return parts;
            }
            parts.HasAuthority = true;
            parts.SchemeOffset = 0;
            parts.SchemeLength = separator;
            const SizeType authorityBegin = separator + 3;
            SizeType authorityEnd = authorityBegin;
            while (authorityEnd < length && url[authorityEnd] != '/' && url[authorityEnd] != '?'
                   && url[authorityEnd] != '#')
            {
                ++authorityEnd;
            }
            parts.AuthorityOffset = authorityBegin;
            parts.AuthorityLength = authorityEnd - authorityBegin;
            SizeType pathEnd = authorityEnd;
            while (pathEnd < length && url[pathEnd] != '?' && url[pathEnd] != '#') { ++pathEnd; }
            parts.PathOffset = authorityEnd;
            parts.PathLength = pathEnd - authorityEnd;
            if (pathEnd < length && url[pathEnd] == '?')
            {
                SizeType queryEnd = pathEnd + 1;
                while (queryEnd < length && url[queryEnd] != '#') { ++queryEnd; }
                parts.QueryOffset = pathEnd + 1;
                parts.QueryLength = queryEnd - pathEnd - 1;
            }
            return parts;
        }
        /// <summary>判断方案是否为给定值（大小写不敏感）。</summary>
        /// <param name="url">URL 文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="scheme">待比较的方案。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool SchemeIs(const char* url, SizeType length, const char* scheme) noexcept
        {
            const Parts parts = Scan(url, length);
            if (!parts.HasAuthority || scheme == nullptr) { return false; }
            SizeType index = 0;
            for (; scheme[index] != '\0'; ++index)
            {
                if (index >= parts.SchemeLength) { return false; }
                char ch = url[parts.SchemeOffset + index];
                char expected = scheme[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch + 32); }
                if (expected >= 'A' && expected <= 'Z')
                {
                    expected = static_cast<char>(expected - 'A' + 'a');
                }
                if (ch != expected) { return false; }
            }
            return index == parts.SchemeLength;
        }
    };
}
#endif  // ASL_NET_URLSCHEMESCAN_H
