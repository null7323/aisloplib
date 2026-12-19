// ============================================================================
//  ASL/Net/CookieParseFast.h
//  Cookie 请求头零拷贝解析：分号切分 + OWS 修剪 + 首个 '=' 拆分
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 请求的 Cookie 头是一串 "name=value; name2=value2"，热路径解析若先
//  构造整段副本再拆分会产生多次分配。本文件直接返回指向头文本的
//  StringView 视图，按分号分段并仅修剪空格/制表 OWS，在每段第一个 '='
//  处拆分名称与值，支持按名称查首值；非法段失败时输出列表保持不变。
// ============================================================================
#ifndef ASL_NET_COOKIEPARSEFAST_H
#define ASL_NET_COOKIEPARSEFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>Cookie 请求头零拷贝解析器。</summary>
    class CookieParseFast final
    {
    public:
        /// <summary>解析出的名称/值视图对。</summary>
        struct Pair
        {
            /// <summary>去除两端 OWS 的 Cookie 名称。</summary>
            StringView Name;
            /// <summary>去除两端 OWS 的 Cookie 值（保留引号原样）。</summary>
            StringView Value;
        };

        /// <summary>静态类，禁止实例化。</summary>
        CookieParseFast() = delete;

        /// <summary>解析 Cookie 头为键值视图列表。</summary>
        /// <param name="header">Cookie 头字段值（不含 "Cookie:"）。</param>
        /// <param name="pairs">输出列表（成功时覆盖，失败保持不变）。</param>
        /// <returns>每段均含非空名称与 '=' 返回 true；空段忽略。</returns>
        static bool Parse(StringView header, Collections::List<Pair>& pairs)
        {
            Collections::List<Pair> collected;
            SizeType start = 0;
            while (start <= header.Length())
            {
                SizeType end = start;
                while (end < header.Length() && header[end] != ';') { ++end; }
                StringView segment = TrimOws(header.SubView(start, end - start));
                if (!segment.IsEmpty())
                {
                    const SizeType equals = segment.IndexOf('=');
                    if (equals == InvalidIndex) { return false; }
                    Pair pair;
                    pair.Name = TrimOws(StringView(segment.Data(), equals));
                    pair.Value = TrimOws(StringView(segment.Data() + equals + 1,
                                                    segment.Length() - equals - 1));
                    if (pair.Name.IsEmpty()) { return false; }
                    collected.PushBack(pair);
                }
                if (end >= header.Length()) { break; }
                start = end + 1;
            }
            pairs = std::move(collected);
            return true;
        }

        /// <summary>按名称查找第一个匹配的 Cookie 值。</summary>
        /// <param name="header">Cookie 头值。</param>
        /// <param name="name">目标名称（区分大小写、精确匹配）。</param>
        /// <param name="value">命中时写入值视图。</param>
        /// <returns>找到返回 true；未找到或格式错误返回 false 且不修改 value。</returns>
        [[nodiscard]] static bool TryGet(StringView header, StringView name,
                                          StringView& value)
        {
            SizeType start = 0;
            while (start <= header.Length())
            {
                SizeType end = start;
                while (end < header.Length() && header[end] != ';') { ++end; }
                StringView segment = TrimOws(header.SubView(start, end - start));
                if (!segment.IsEmpty())
                {
                    const SizeType equals = segment.IndexOf('=');
                    if (equals == InvalidIndex) { return false; }
                    const StringView key = TrimOws(StringView(segment.Data(), equals));
                    if (key.IsEmpty()) { return false; }
                    if (key == name)
                    {
                        value = TrimOws(StringView(segment.Data() + equals + 1,
                                                   segment.Length() - equals - 1));
                        return true;
                    }
                }
                if (end >= header.Length()) { break; }
                start = end + 1;
            }
            return false;
        }

    private:
        static StringView TrimOws(StringView text) noexcept
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return StringView(text.Data() + begin, end - begin);
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_COOKIEPARSEFAST_H
