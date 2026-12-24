// ASL/Net/HttpHeaderKernels.h
// HTTP 头文本扫描内核
#ifndef ASL_NET_HTTPHEADERKERNELS_H
#define ASL_NET_HTTPHEADERKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 头文本扫描内核工具。</summary>
    class HttpHeaderKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpHeaderKernels() = delete;
        /// <summary>裁剪首尾空格与制表符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimOws(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && IsOws(text[begin])) { ++begin; }
            while (end > begin && IsOws(text[end - 1])) { --end; }
            return text.SubView(begin, end - begin);
        }
        /// <summary>忽略 ASCII 大小写比较文本。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                if (Lower(left[i]) != Lower(right[i])) { return false; }
            }
            return true;
        }
        /// <summary>忽略大小写判断前缀。</summary>
        /// <param name="text">文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType i = 0; i < prefixLength; ++i)
            {
                if (Lower(text[i]) != Lower(prefix[i])) { return false; }
            }
            return true;
        }
        /// <summary>在多行头文本中查找指定字段值。</summary>
        /// <param name="headers">CRLF/LF 分隔的头文本。</param>
        /// <param name="name">字段名（大小写不敏感）。</param>
        /// <param name="value">输出字段值视图。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool FindHeaderValue(StringView headers, StringView name,
                                                   StringView& value) noexcept
        {
            SizeType position = 0;
            const SizeType headersLength = headers.Length();
            while (position < headersLength)
            {
                SizeType end = position;
                while (end < headers.Length() && headers[end] != '\n') { ++end; }
                SizeType lineEnd = end;
                if (lineEnd > position && headers[lineEnd - 1] == '\r') { --lineEnd; }
                const StringView line = headers.SubView(position, lineEnd - position);
                SizeType colon = InvalidIndex;
                for (SizeType i = 0; i < line.Length(); ++i)
                {
                    if (line[i] == ':') { colon = i; break; }
                }
                if (colon != InvalidIndex &&
                    EqualsIgnoreCase(TrimOws(line.SubView(0, colon)), name))
                {
                    value = TrimOws(line.SubView(colon + 1));
                    return true;
                }
                position = end < headers.Length() ? end + 1 : end;
            }
            return false;
        }
        /// <summary>统计头文本中包含冒号的行数。</summary>
        /// <param name="headers">头文本。</param>
        /// <returns>头字段行数。</returns>
        [[nodiscard]] static SizeType CountHeaderLines(StringView headers) noexcept
        {
            SizeType count = 0, position = 0;
            const SizeType headersLength = headers.Length();
            while (position < headersLength)
            {
                SizeType end = position;
                while (end < headers.Length() && headers[end] != '\n') { ++end; }
                const StringView line = headers.SubView(position, end - position);
                SizeType colon = InvalidIndex;
                for (SizeType i = 0; i < line.Length(); ++i)
                {
                    if (line[i] == ':') { colon = i; break; }
                }
                if (colon != InvalidIndex && !TrimOws(line.SubView(0, colon)).IsEmpty())
                {
                    ++count;
                }
                position = end < headers.Length() ? end + 1 : end;
            }
            return count;
        }
    private:
        /// <summary>是否为可选空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsOws(char ch) noexcept
        {
            return ch == ' ' || ch == '\t';
        }
        /// <summary>ASCII 大写转小写。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }
    };
}
#endif  // ASL_NET_HTTPHEADERKERNELS_H
