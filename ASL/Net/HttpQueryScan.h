// ============================================================================
//  ASL/Net/HttpQueryScan.h
//  URL 查询串零拷贝解析与组件编解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Net/Http/PercentEncoding 覆盖了百分号编解码，但"把 ?a=1&b=2 切成参数表"
//  仍要调用方自己找 '&'、切 '='、处理前导 '?'、跳过空段。路由与日志里这段
//  代码重复率极高，边界（`a=b=c`、`flag` 无等号、`a=` 空值）也常被写错。
//  本文件把切分做成**零拷贝**：返回的 name/value 都是指向原查询串的视图，
//  只有显式调用 DecodeComponent 才分配内存。
//
//  约定
//  --------------------------------------------------------------------------
//  * Split 接受带或不带前导 '?' 的查询串；
//  * 空段（连续 '&'、末尾 '&'）被忽略；无 '=' 的段其值视为空视图；
//  * 值里再出现的 '=' 属于值的一部分（只在第一个 '=' 处切分）；
//  * EncodeComponent 空格编成 '+'，其余非 unreserved 字符编成大写 %XX；
//  * DecodeComponent 把 '+' 还原为空格，非法 % 序列原样保留（宽容解析）。
// ============================================================================
#ifndef ASL_NET_HTTPQUERYSCAN_H
#define ASL_NET_HTTPQUERYSCAN_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>一个查询参数（指向原查询串的视图）。</summary>
    struct HttpQueryParam
    {
        /// <summary>参数名（未解码）。</summary>
        StringView Name;
        /// <summary>参数值（未解码；无等号时为空视图）。</summary>
        StringView Value;
    };

    /// <summary>查询串解析与组件编解码。</summary>
    class HttpQueryScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpQueryScan() = delete;

        /// <summary>切分查询串。</summary>
        /// <param name="query">查询串（可带前导 '?'）。</param>
        /// <param name="parameters">输出列表（会先清空）。</param>
        /// <param name="limit">最多输出个数；InvalidIndex 表示不限。</param>
        static void Split(StringView query, Collections::List<HttpQueryParam>& parameters,
                          SizeType limit = InvalidIndex)
        {
            parameters.Clear();
            parameters.Reserve(query.Length());
            StringView body = query;
            if (!body.IsEmpty() && body[0] == '?') { body = body.SubString(1); }
            SizeType start = 0;
            while (start <= body.Length())
            {
                if (limit != InvalidIndex && parameters.Count() >= limit) { return; }
                SizeType end = start;
                while (end < body.Length() && body[end] != '&') { ++end; }
                const StringView piece = body.SubString(start, end - start);
                if (!piece.IsEmpty())
                {
                    const SizeType equal = piece.IndexOf('=');
                    HttpQueryParam parameter;
                    if (equal == InvalidIndex)
                    {
                        parameter.Name = piece;
                        parameter.Value = StringView();
                    }
                    else
                    {
                        parameter.Name = piece.SubString(0, equal);
                        parameter.Value = piece.SubString(equal + 1);
                    }
                    parameters.PushBack(parameter);
                }
                if (end >= body.Length()) { break; }
                start = end + 1;
            }
        }

        /// <summary>取指定参数的值（名字区分大小写，返回第一次出现）。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="name">参数名（未解码）。</param>
        /// <param name="value">输出值视图。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool TryGet(StringView query, StringView name,
                                         StringView& value)
        {
            Collections::List<HttpQueryParam> parameters;
            Split(query, parameters);
            for (SizeType index = 0; index < parameters.Count(); ++index)
            {
                if (parameters[index].Name == name)
                {
                    value = parameters[index].Value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>统计参数个数（空段不计）。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>参数个数。</returns>
        [[nodiscard]] static SizeType Count(StringView query)
        {
            Collections::List<HttpQueryParam> parameters;
            Split(query, parameters);
            return parameters.Count();
        }

        /// <summary>编码一个查询组件（空格 → '+'）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String EncodeComponent(StringView text)
        {
            static constexpr char digits[] = "0123456789ABCDEF";
            String encoded;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const unsigned char c = static_cast<unsigned char>(text[index]);
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
                {
                    encoded.PushBack(static_cast<char>(c));
                    continue;
                }
                if (c == ' ')
                {
                    encoded.PushBack('+');
                    continue;
                }
                encoded.PushBack('%');
                encoded.PushBack(digits[c >> 4]);
                encoded.PushBack(digits[c & 0x0F]);
            }
            return encoded;
        }

        /// <summary>解码一个查询组件（'+' → 空格，非法 % 原样保留）。</summary>
        /// <param name="text">编码文本。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static String DecodeComponent(StringView text)
        {
            String decoded;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char c = text[index];
                if (c == '+')
                {
                    decoded.PushBack(' ');
                    ++index;
                    continue;
                }
                if (c == '%' && index + 2 < text.Length())
                {
                    const int high = HexValue(text[index + 1]);
                    const int low = HexValue(text[index + 2]);
                    if (high >= 0 && low >= 0)
                    {
                        decoded.PushBack(static_cast<char>((high << 4) | low));
                        index += 3;
                        continue;
                    }
                }
                decoded.PushBack(c);
                ++index;
            }
            return decoded;
        }

        /// <summary>十六进制字符转数值。</summary>
        /// <param name="c">字符。</param>
        /// <returns>0–15；非法返回 -1。</returns>
        [[nodiscard]] static int HexValue(char c) noexcept
        {
            if (c >= '0' && c <= '9') { return c - '0'; }
            if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
            if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPQUERYSCAN_H
