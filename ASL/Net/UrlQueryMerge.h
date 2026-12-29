// ASL/Net/UrlQueryMerge.h
// URL 查询串增删改查工具
#ifndef ASL_NET_URLQUERYMERGE_H
#define ASL_NET_URLQUERYMERGE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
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
}
#endif  // ASL_NET_URLQUERYMERGE_H
