// ASL/Net/CookieParse.h
// Cookie 首对解析
#ifndef ASL_NET_COOKIEPARSE_H
#define ASL_NET_COOKIEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Cookie 首对解析工具。</summary>
    class CookieParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CookieParse() = delete;
        /// <summary>解析 Cookie 请求头中的首个 name=value 对，忽略首尾空白。</summary>
        /// <param name="header">Cookie 头文本。</param>
        /// <param name="name">输出名称。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在合法键值对返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, String& name, String& value)
        {
            name.Clear(); value.Clear();
            SizeType eq = InvalidIndex;
            const SizeType headerLength = header.Length();
            for (SizeType i = 0; i < headerLength; ++i)
            {
                if (header[i] == ';') { break; }
                if (header[i] == '=' && eq == InvalidIndex) { eq = i; }
            }
            if (eq == InvalidIndex || eq == 0) { return false; }
            SizeType b = 0, e = eq;
            while (b < e && (header[b] == ' ' || header[b] == '\t')) { ++b; }
            while (e > b && (header[e - 1] == ' ' || header[e - 1] == '\t')) { --e; }
            if (b == e) { return false; }
            for (SizeType i = b; i < e; ++i) { name.PushBack(header[i]); }
            SizeType vb = eq + 1, ve = header.Length();
            for (SizeType i = eq + 1; i < header.Length(); ++i)
            {
                if (header[i] == ';') { ve = i; break; }
            }
            while (vb < ve && (header[vb] == ' ' || header[vb] == '\t')) { ++vb; }
            while (ve > vb && (header[ve - 1] == ' ' || header[ve - 1] == '\t')) { --ve; }
            for (SizeType i = vb; i < ve; ++i) { value.PushBack(header[i]); }
            return true;
        }
        public:
        /// <summary>解析出的名称/值视图对。</summary>
        struct Pair
        {
            /// <summary>去除两端 OWS 的 Cookie 名称。</summary>
            StringView Name;
            /// <summary>去除两端 OWS 的 Cookie 值（保留引号原样）。</summary>
            StringView Value;
        };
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
        /// <summary>裁剪首尾可选空白（空格与制表符）。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        static StringView TrimOws(StringView text) noexcept
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return StringView(text.Data() + begin, end - begin);
        }
    };
}
#endif  // ASL_NET_COOKIEPARSE_H
