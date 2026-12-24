// ASL/Net/HttpRangeHeader.h
// HTTP Range 请求头解析
#ifndef ASL_NET_HTTPRANGEHEADER_H
#define ASL_NET_HTTPRANGEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP Range 请求头解析工具。</summary>
    class HttpRangeHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpRangeHeader() = delete;
        /// <summary>Range 范围信息。</summary>
        struct Range
        {
            /// <summary>起始字节。</summary>
            UInt64 Start = 0;
            /// <summary>结束字节或后缀长度。</summary>
            UInt64 End = 0;
            /// <summary>是否给出起点。</summary>
            bool HasStart = false;
            /// <summary>是否给出终点。</summary>
            bool HasEnd = false;
            /// <summary>是否为后缀范围。</summary>
            bool Suffix = false;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>解析单段 Range 头。</summary>
        /// <param name="header">Range 头值。</param>
        /// <param name="range">输出范围。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, Range& range) noexcept
        {
            range = Range();
            header = Trim(header);
            if (header.Length() < 8) { return false; }
            const StringView prefix = header.SubView(0, 6);
            if (!EqualsIgnoreCase(prefix, StringView("bytes="))) { return false; }
            const StringView spec = header.SubView(6);
            SizeType dash = InvalidIndex;
            for (SizeType i = 0; i < spec.Length(); ++i)
            {
                if (spec[i] == '-') { dash = i; break; }
            }
            if (dash == InvalidIndex) { return false; }
            const StringView left = spec.SubView(0, dash);
            const StringView right = spec.SubView(dash + 1);
            if (left.IsEmpty() && right.IsEmpty()) { return false; }
            UInt64 start = 0, end = 0;
            if (!left.IsEmpty())
            {
                if (!ParseUInt(left, start)) { return false; }
                range.HasStart = true;
            }
            if (!right.IsEmpty())
            {
                if (!ParseUInt(right, end)) { return false; }
                range.HasEnd = true;
            }
            if (range.HasStart && range.HasEnd && end < start) { return false; }
            if (!range.HasStart && !range.HasEnd) { return false; }
            range.Start = start;
            range.End = end;
            range.Suffix = !range.HasStart;
            range.Valid = true;
            return true;
        }
        /// <summary>判断范围对给定长度是否可满足。</summary>
        /// <param name="range">已解析范围。</param>
        /// <param name="size">资源总字节数。</param>
        /// <returns>可满足返回 true。</returns>
        [[nodiscard]] static bool IsSatisfiable(const Range& range, UInt64 size) noexcept
        {
            if (!range.Valid || size == 0) { return false; }
            if (range.Suffix) { return range.HasEnd && range.End > 0; }
            return range.Start < size;
        }
        /// <summary>把范围解析为闭区间起止字节。</summary>
        /// <param name="range">已解析范围。</param>
        /// <param name="size">资源总字节数。</param>
        /// <param name="first">输出起始字节。</param>
        /// <param name="last">输出结束字节（含）。</param>
        /// <returns>可满足返回 true。</returns>
        [[nodiscard]] static bool Resolve(const Range& range, UInt64 size,
                                            UInt64& first, UInt64& last) noexcept
        {
            if (!IsSatisfiable(range, size)) { return false; }
            if (range.Suffix)
            {
                first = range.End >= size ? 0 : size - range.End;
                last = size - 1;
                return true;
            }
            first = range.Start;
            last = (range.HasEnd && range.End < size) ? range.End : size - 1;
            return true;
        }
        /// <summary>格式化范围为 Range 头文本。</summary>
        /// <param name="range">范围信息。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const Range& range, String& output)
        {
            output.Clear();
            output.Append(StringView("bytes="));
            if (range.HasStart) { AppendUInt(range.Start, output); }
            output.PushBack('-');
            if (range.HasEnd) { AppendUInt(range.End, output); }
            return output.Length();
        }
    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubView(begin, end - begin);
        }
        /// <summary>忽略大小写比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>解析无符号十进制整数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ParseUInt(StringView text, UInt64& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            UInt64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(text[i] - '0');
                if (result > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { return false; }
                result = result * 10ull + digit;
            }
            value = result;
            return true;
        }
        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUInt(UInt64 value, String& output)
        {
            char digits[24] = {};
            SizeType count = 0;
            do { digits[count++] = static_cast<char>('0' + (value % 10ull)); value /= 10ull; }
            while (value > 0);
            while (count > 0) { output.PushBack(digits[--count]); }
        }
    };
}
#endif  // ASL_NET_HTTPRANGEHEADER_H
