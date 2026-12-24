// ============================================================================
//  ASL/Net/QueryStringBuilder.h
//  查询串构造：表单百分号编码与键值追加
// ============================================================================
#ifndef ASL_NET_QUERYSTRINGBUILDER_H
#define ASL_NET_QUERYSTRINGBUILDER_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>application/x-www-form-urlencoded 查询串构造器。</summary>
    class QueryStringBuilder final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QueryStringBuilder() = delete;

        /// <summary>对组件执行表单编码（空格转 +，其他非 unreserved 转大写 %XX）。</summary>
        /// <param name="input">原始文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeComponent(StringView input, String& output)
        {
            output.Clear();
            output.Reserve(input.Length());
            static const char* digits = "0123456789ABCDEF";
            const SizeType inputLength = input.Length();
            for (SizeType i = 0; i < inputLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(input[i]);
                if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' ||
                    ch == '.' || ch == '~')
                {
                    output.PushBack(static_cast<char>(ch));
                }
                else if (ch == ' ')
                {
                    output.PushBack('+');
                }
                else
                {
                    output.PushBack('%');
                    output.PushBack(digits[(ch >> 4) & 0xFu]);
                    output.PushBack(digits[ch & 0xFu]);
                }
            }
            return output.Length();
        }

        /// <summary>向查询串追加一个键值对（自动补 &amp;）。</summary>
        /// <param name="query">目标查询串（不含前导 ?）。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>追加后的总长度。</returns>
        static SizeType Append(String& query, StringView key, StringView value)
        {
            if (!query.IsEmpty() && query[query.Length() - 1] != '?' &&
                query[query.Length() - 1] != '&')
            {
                query.PushBack('&');
            }
            String encoded;
            (void)EncodeComponent(key, encoded);
            query.Append(encoded);
            query.PushBack('=');
            (void)EncodeComponent(value, encoded);
            query.Append(encoded);
            return query.Length();
        }

        /// <summary>由键值数组构造带前导 ? 的查询串。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">对数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数；空输入返回 0。</returns>
        static SizeType Build(const StringView* keys, const StringView* values,
                              SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (keys == nullptr || values == nullptr || count == 0) { return 0; }
            output.PushBack('?');
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack('&'); }
                String encoded;
                (void)EncodeComponent(keys[i], encoded);
                output.Append(encoded);
                output.PushBack('=');
                (void)EncodeComponent(values[i], encoded);
                output.Append(encoded);
            }
            return output.Length();
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_QUERYSTRINGBUILDER_H
