// ASL/Net/CookieList.h
// Cookie 头全量键值解析
#ifndef ASL_NET_COOKIELIST_H
#define ASL_NET_COOKIELIST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Cookie 头全量键值解析工具。</summary>
    class CookieList final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CookieList() = delete;
        /// <summary>Cookie 键值对视图。</summary>
        struct Pair
        {
            /// <summary>名称视图。</summary>
            StringView Name;
            /// <summary>值视图。</summary>
            StringView Value;
        };
        /// <summary>解析 Cookie 头中所有 name=value 对。</summary>
        /// <param name="header">Cookie 头文本。</param>
        /// <param name="pairs">输出数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="count">输出键值对数量。</param>
        /// <returns>全部项合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, Pair* pairs, SizeType capacity,
                                          SizeType& count) noexcept
        {
            count = 0;
            if (pairs == nullptr || capacity == 0) { return false; }
            SizeType index = 0;
            bool any = false;
            while (index <= header.Length())
            {
                SizeType end = index;
                while (end < header.Length() && header[end] != ';') { ++end; }
                const StringView item = Trim(header.SubView(index, end - index));
                if (!item.IsEmpty())
                {
                    SizeType equals = InvalidIndex;
                    for (SizeType i = 0; i < item.Length(); ++i)
                    {
                        if (item[i] == '=') { equals = i; break; }
                    }
                    if (equals == InvalidIndex || equals == 0 || count >= capacity)
                    {
                        count = 0;
                        return false;
                    }
                    pairs[count].Name = Trim(item.SubView(0, equals));
                    pairs[count].Value = Trim(item.SubView(equals + 1));
                    if (pairs[count].Name.IsEmpty()) { count = 0; return false; }
                    ++count;
                    any = true;
                }
                if (end >= header.Length()) { break; }
                index = end + 1;
            }
            return any;
        }
        /// <summary>查找指定名称的 Cookie 值。</summary>
        /// <param name="header">Cookie 头文本。</param>
        /// <param name="name">名称（区分大小写）。</param>
        /// <param name="value">输出值视图。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Find(StringView header, StringView name, StringView& value) noexcept
        {
            Pair pairs[32];
            SizeType count = 0;
            SizeType index = 0;
            while (index <= header.Length())
            {
                SizeType end = index;
                while (end < header.Length() && header[end] != ';') { ++end; }
                const StringView item = Trim(header.SubView(index, end - index));
                if (!item.IsEmpty())
                {
                    SizeType equals = InvalidIndex;
                    for (SizeType i = 0; i < item.Length(); ++i)
                    {
                        if (item[i] == '=') { equals = i; break; }
                    }
                    if (equals != InvalidIndex && equals != 0 &&
                        Trim(item.SubView(0, equals)) == name)
                    {
                        value = Trim(item.SubView(equals + 1));
                        return true;
                    }
                }
                if (end >= header.Length()) { break; }
                index = end + 1;
            }
            (void)pairs;
            (void)count;
            return false;
        }
        /// <summary>统计 Cookie 键值对数量。</summary>
        /// <param name="header">Cookie 头文本。</param>
        /// <returns>合法键值对数量。</returns>
        [[nodiscard]] static SizeType Count(StringView header) noexcept
        {
            SizeType total = 0, index = 0;
            while (index <= header.Length())
            {
                SizeType end = index;
                while (end < header.Length() && header[end] != ';') { ++end; }
                const StringView item = Trim(header.SubView(index, end - index));
                if (!item.IsEmpty())
                {
                    SizeType equals = InvalidIndex;
                    for (SizeType i = 0; i < item.Length(); ++i)
                    {
                        if (item[i] == '=') { equals = i; break; }
                    }
                    if (equals != InvalidIndex && equals != 0 && !Trim(item.SubView(0, equals)).IsEmpty())
                    {
                        ++total;
                    }
                }
                if (end >= header.Length()) { break; }
                index = end + 1;
            }
            return total;
        }
        /// <summary>把键值对格式化为 Cookie 头文本。</summary>
        /// <param name="pairs">键值对数组。</param>
        /// <param name="count">数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const Pair* pairs, SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (pairs == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0) { output.Append(StringView("; ")); }
                for (SizeType k = 0; k < pairs[i].Name.Length(); ++k) { output.PushBack(pairs[i].Name[k]); }
                output.PushBack('=');
                for (SizeType k = 0; k < pairs[i].Value.Length(); ++k) { output.PushBack(pairs[i].Value[k]); }
            }
            return output.Length();
        }
    private:
        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubView(begin, end - begin);
        }
    };
}
#endif  // ASL_NET_COOKIELIST_H
