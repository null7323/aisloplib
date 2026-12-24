// ASL/Runtime/RangeListParse.h
// 整数区间列表解析
#ifndef ASL_RUNTIME_RANGELISTPARSE_H
#define ASL_RUNTIME_RANGELISTPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>整数区间列表解析工具。</summary>
    class RangeListParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeListParse() = delete;
        /// <summary>闭区间片段。</summary>
        struct Range
        {
            /// <summary>区间起点。</summary>
            Int32 Start = 0;
            /// <summary>区间终点。</summary>
            Int32 End = 0;
        };
        /// <summary>解析逗号分隔的整数或区间列表。</summary>
        /// <param name="text">输入文本，如 1-5,8,10-12。</param>
        /// <param name="ranges">输出数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="count">输出元素个数。</param>
        /// <returns>全部合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Range* ranges, SizeType capacity,
                                         SizeType& count) noexcept
        {
            count = 0;
            if (ranges == nullptr || capacity == 0 || text.IsEmpty()) { return false; }
            SizeType index = 0;
            bool any = false;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text[end] != ',') { ++end; }
                const StringView token = Trim(text.SubView(index, end - index));
                if (token.IsEmpty()) { count = 0; return false; }
                SizeType dash = InvalidIndex;
                for (SizeType i = 0; i < token.Length(); ++i)
                {
                    if (token[i] == '-') { dash = i; break; }
                }
                UInt32 start = 0, finish = 0;
                if (dash == InvalidIndex)
                {
                    if (!ParseNumber(token, start)) { count = 0; return false; }
                    finish = start;
                }
                else
                {
                    if (!ParseNumber(token.SubView(0, dash), start) ||
                        !ParseNumber(token.SubView(dash + 1), finish)) { count = 0; return false; }
                    if (finish < start) { count = 0; return false; }
                }
                if (count >= capacity || start > 2147483647u || finish > 2147483647u)
                {
                    count = 0;
                    return false;
                }
                ranges[count].Start = static_cast<Int32>(start);
                ranges[count].End = static_cast<Int32>(finish);
                ++count;
                any = true;
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            return any;
        }
        /// <summary>把区间列表格式化为文本。</summary>
        /// <param name="ranges">区间数组。</param>
        /// <param name="count">区间数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const Range* ranges, SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (ranges == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0) { output.PushBack(','); }
                AppendInt(ranges[i].Start, output);
                if (ranges[i].End != ranges[i].Start)
                {
                    output.PushBack('-');
                    AppendInt(ranges[i].End, output);
                }
            }
            return output.Length();
        }
        /// <summary>判断值是否落在任一区间内。</summary>
        /// <param name="ranges">区间数组。</param>
        /// <param name="count">区间数量。</param>
        /// <param name="value">目标值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Contains(const Range* ranges, SizeType count, Int32 value) noexcept
        {
            if (ranges == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (value >= ranges[i].Start && value <= ranges[i].End) { return true; }
            }
            return false;
        }
        /// <summary>统计区间覆盖的整数总数。</summary>
        /// <param name="ranges">区间数组。</param>
        /// <param name="count">区间数量。</param>
        /// <returns>元素总数。</returns>
        [[nodiscard]] static UInt64 TotalCount(const Range* ranges, SizeType count) noexcept
        {
            UInt64 total = 0;
            if (ranges == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (ranges[i].End >= ranges[i].Start)
                {
                    total += static_cast<UInt64>(ranges[i].End) - static_cast<UInt64>(ranges[i].Start) + 1u;
                }
            }
            return total;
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
        /// <summary>解析非负十进制整数。</summary>
        /// <param name="text">数字文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseNumber(StringView text, UInt32& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                const UInt64 next = static_cast<UInt64>(value) * 10u +
                                    static_cast<UInt64>(text[i] - '0');
                if (next > 2147483647ull) { return false; }
                value = static_cast<UInt32>(next);
            }
            return true;
        }
        /// <summary>追加十进制整数。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendInt(Int32 value, String& output)
        {
            char digits[16] = {};
            SizeType count = 0;
            UInt32 current = value < 0 ? static_cast<UInt32>(-(value + 1)) + 1u
                                       : static_cast<UInt32>(value);
            if (value < 0) { output.PushBack('-'); }
            do { digits[count++] = static_cast<char>('0' + current % 10u); current /= 10u; }
            while (current > 0);
            while (count > 0) { output.PushBack(digits[--count]); }
        }
    };
}
#endif  // ASL_RUNTIME_RANGELISTPARSE_H
