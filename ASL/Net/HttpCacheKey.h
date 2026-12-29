// ASL/Net/HttpCacheKey.h
// HTTP 缓存键构造与归一化工具
#ifndef ASL_NET_HTTPCACHEKEY_H
#define ASL_NET_HTTPCACHEKEY_H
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
    /// <summary>HTTP 缓存键构造与归一化工具。</summary>
    class HttpCacheKey final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpCacheKey() = delete;

        /// <summary>由方法、URI 与 Vary 头构造规范缓存键。</summary>
        /// <param name="method">请求方法。</param>
        /// <param name="uri">规范请求 URI。</param>
        /// <param name="varyHeader">Vary 头值（可空）。</param>
        /// <returns>缓存键文本。</returns>
        [[nodiscard]] static String Build(StringView method, StringView uri, StringView varyHeader) noexcept
        {
            StringBuilder out;
            out.Append(method); out.Append('|'); out.Append(uri);
            if (!varyHeader.IsEmpty()) { out.Append('|'); out.Append(varyHeader); }
            return out.ToStringMove();
        }

        /// <summary>将 Vary 头字段名去重并转为小写逗号分隔。</summary>
        /// <param name="vary">Vary 头值。</param>
        /// <returns>规范化后的 Vary 文本。</returns>
        [[nodiscard]] static String NormalizeVary(StringView vary) noexcept
        {
            Collections::List<String> seen;
            SizeType start = 0;
            for (SizeType i = 0; i <= vary.Length(); ++i)
            {
                if (i != vary.Length() && vary[i] != ',') { continue; }
                const StringView token = vary.SubView(start, i - start).Trim();
                if (!token.IsEmpty())
                {
                    String lower;
                    for (SizeType k = 0; k < token.Length(); ++k)
                    {
                        char c = token[k];
                        if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c + 32); }
                        lower.PushBack(c);
                    }
                    bool found = false;
                    for (SizeType k = 0; k < seen.Count(); ++k) { if (seen[k] == lower) { found = true; break; } }
                    if (!found) { seen.Add(lower); }
                }
                start = i + 1;
            }
            StringBuilder out;
            for (SizeType i = 0; i < seen.Count(); ++i)
            {
                if (i > 0) { out.Append(StringView(", ")); }
                out.Append(seen[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>对缓存键计算稳定 64 位哈希。</summary>
        /// <param name="key">缓存键文本。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 Hash(StringView key) noexcept
        {
            UInt64 h = 0xCBF29CE484222325ull;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                h ^= static_cast<UInt64>(static_cast<unsigned char>(key[i]));
                h *= 0x100000001B3ull;
            }
            return h;
        }

        /// <summary>判断 Vary 头是否包含通配符星号。</summary>
        /// <param name="vary">Vary 头值。</param>
        /// <returns>含星号返回 true。</returns>
        [[nodiscard]] static bool IsVaryStar(StringView vary) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= vary.Length(); ++i)
            {
                if (i != vary.Length() && vary[i] != ',') { continue; }
                if (vary.SubView(start, i - start).Trim() == StringView("*")) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断请求方法是否允许响应缓存。</summary>
        /// <param name="method">请求方法。</param>
        /// <returns>GET 或 HEAD 返回 true。</returns>
        [[nodiscard]] static bool IsCacheableMethod(StringView method) noexcept
        {
            return method == StringView("GET") || method == StringView("HEAD");
        }

    };
}
#endif  // ASL_NET_HTTPCACHEKEY_H
