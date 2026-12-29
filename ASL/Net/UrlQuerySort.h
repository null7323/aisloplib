// ASL/Net/UrlQuerySort.h
// URL 查询串排序与去重工具
#ifndef ASL_NET_URLQUERYSORT_H
#define ASL_NET_URLQUERYSORT_H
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
}
#endif  // ASL_NET_URLQUERYSORT_H
