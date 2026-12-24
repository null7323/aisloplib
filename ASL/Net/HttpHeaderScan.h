// ============================================================================
//  ASL/Net/HttpHeaderScan.h
//  HTTP 头部扫描：行解析、字段查找、Content-Length 与逗号列表 token 匹配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Net/Http/Headers.h 提供了 token 字符判定、OWS 读取、大小写比较等**构建块**，
//  但"从一段原始头部文本里取某个字段"这件事仍要调用方自己写循环：找行尾、
//  切冒号、去 OWS、推进游标。这段代码在每个服务端/代理里都会重复一遍，而且
//  极易在 CRLF/LF 混用、空行结束、字段名大小写上出错。
//  本文件把它做成零拷贝的只读扫描：解析结果都是指向输入的 StringView。
//
//  约定
//  --------------------------------------------------------------------------
//  * 同时接受 CRLF 与单独 LF 的行尾；
//  * 字段名大小写不敏感，字段值去首尾 OWS；
//  * TryReadHeaderLine 遇到空行返回 false（表示头部结束），游标停在空行之后；
//  * FindHeaderEnd 返回头部结束后的第一个字节（即消息体起点）。
// ============================================================================
#ifndef ASL_NET_HTTPHEADERSCAN_H
#define ASL_NET_HTTPHEADERSCAN_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>一个头部字段的只读视图。</summary>
    struct HttpHeaderView
    {
        /// <summary>字段名（去首尾 OWS，指向输入文本）。</summary>
        StringView Name;
        /// <summary>字段值（去首尾 OWS，指向输入文本）。</summary>
        StringView Value;
    };

    /// <summary>HTTP 头部零拷贝扫描器。</summary>
    class HttpHeaderScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpHeaderScan() = delete;

        /// <summary>查找头部结束位置（含空行）。</summary>
        /// <param name="head">从第一行开始的头部文本。</param>
        /// <returns>消息体起点；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindHeaderEnd(StringView head)
        {
            const SizeType length = head.Length();
            SizeType index = 0;
            while (index < length)
            {
                if (head[index] == '\n')
                {
                    if (index + 1 < length && head[index + 1] == '\n') { return index + 2; }
                    if (index + 2 < length && head[index + 1] == '\r' &&
                        head[index + 2] == '\n')
                    {
                        return index + 3;
                    }
                }
                ++index;
            }
            return InvalidIndex;
        }

        /// <summary>读取一行头部。</summary>
        /// <param name="text">头部文本。</param>
        /// <param name="position">游标：成功时推进到下一行。</param>
        /// <param name="header">输出字段视图。</param>
        /// <returns>读到有效字段返回 true；遇到空行/结尾/非法行返回 false。</returns>
        [[nodiscard]] static bool TryReadHeaderLine(StringView text, SizeType& position,
                                                    HttpHeaderView& header)
        {
            const SizeType length = text.Length();
            while (true)
            {
                if (position >= length) { return false; }
                if (text[position] == '\r' || text[position] == '\n')
                {
                    position = SkipLineBreak(text, position);
                    return false;
                }
                SizeType end = position;
                while (end < length && text[end] != '\r' && text[end] != '\n') { ++end; }
                const StringView line = text.SubString(position, end - position);
                const SizeType colon = line.IndexOf(':');
                position = SkipLineBreak(text, end);
                if (colon == InvalidIndex) { continue; }   // 非法行：跳过继续
                const StringView name = line.SubString(0, colon).Trim();
                if (name.IsEmpty()) { continue; }
                header.Name = name;
                header.Value = line.SubString(colon + 1).Trim();
                return true;
            }
        }

        /// <summary>取指定字段的值（名字大小写不敏感，返回第一个匹配）。</summary>
        /// <param name="head">头部文本。</param>
        /// <param name="name">字段名。</param>
        /// <param name="value">输出值视图。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool TryGetHeader(StringView head, StringView name,
                                               StringView& value)
        {
            SizeType position = 0;
            HttpHeaderView header;
            while (TryReadHeaderLine(head, position, header))
            {
                if (AsciiCaseEqual(header.Name, name.Trim()))
                {
                    value = header.Value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>解析 Content-Length。</summary>
        /// <param name="head">头部文本。</param>
        /// <param name="length">输出长度。</param>
        /// <returns>存在且为合法无符号十进制数返回 true。</returns>
        [[nodiscard]] static bool TryParseContentLength(StringView head, SizeType& length)
        {
            StringView raw;
            if (!TryGetHeader(head, StringView("Content-Length"), raw)) { return false; }
            if (raw.IsEmpty()) { return false; }
            SizeType value = 0;
            for (SizeType index = 0; index < raw.Length(); ++index)
            {
                const char c = raw[index];
                if (c < '0' || c > '9') { return false; }
                const SizeType digit = static_cast<SizeType>(c - '0');
                if (value > (static_cast<SizeType>(-1) - digit) / 10) { return false; }
                value = value * 10 + digit;
            }
            length = value;
            return true;
        }

        /// <summary>统计头部字段个数（不含空行）。</summary>
        /// <param name="head">头部文本。</param>
        /// <returns>字段个数。</returns>
        [[nodiscard]] static SizeType CountHeaders(StringView head)
        {
            SizeType position = 0;
            SizeType total = 0;
            HttpHeaderView header;
            while (TryReadHeaderLine(head, position, header))
            {
                ++total;
            }
            return total;
        }

        /// <summary>逗号分隔列表中是否包含指定 token（大小写不敏感）。</summary>
        /// <param name="value">列表文本，如 "gzip, deflate"。</param>
        /// <param name="token">目标 token。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsToken(StringView value, StringView token)
        {
            const StringView wanted = token.Trim();
            if (wanted.IsEmpty()) { return false; }
            SizeType start = 0;
            while (start <= value.Length())
            {
                SizeType end = start;
                while (end < value.Length() && value[end] != ',') { ++end; }
                const StringView piece = value.SubString(start, end - start).Trim();
                if (AsciiCaseEqual(piece, wanted)) { return true; }
                if (end >= value.Length()) { break; }
                start = end + 1;
            }
            return false;
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool AsciiCaseEqual(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

    private:
        /// <summary>跳过位置处的 CR/LF/CRLF。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">起始位置。</param>
        /// <returns>跳过后的位置。</returns>
        [[nodiscard]] static SizeType SkipLineBreak(StringView text, SizeType position) noexcept
        {
            if (position < text.Length() && text[position] == '\r') { ++position; }
            if (position < text.Length() && text[position] == '\n') { ++position; }
            return position;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPHEADERSCAN_H
