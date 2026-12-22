// ASL/Net/UrlQueryHasKey.h
// 查询串键存在检测
#ifndef ASL_NET_URLQUERYHASKEY_H
#define ASL_NET_URLQUERYHASKEY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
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
}
#endif  // ASL_NET_URLQUERYHASKEY_H
