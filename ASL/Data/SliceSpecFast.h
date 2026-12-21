// ============================================================================
//  ASL/Data/SliceSpecFast.h
//  Python 风格切片说明（start:stop:step）解析与正步长区间归一化
// ============================================================================
#ifndef ASL_DATA_SLICESPECFAST_H
#define ASL_DATA_SLICESPECFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>切片说明（step 仅支持正数）。</summary>
    struct SliceSpec
    {
        /// <summary>是否显式给出起点。</summary>
        bool HasStart = false;
        /// <summary>是否显式给出终点。</summary>
        bool HasStop = false;
        /// <summary>是否显式给出步长。</summary>
        bool HasStep = false;
        /// <summary>起点原始值（负数从末尾计）。</summary>
        Int64 Start = 0;
        /// <summary>终点原始值（负数从末尾计）。</summary>
        Int64 Stop = 0;
        /// <summary>步长（正数，默认 1）。</summary>
        Int64 Step = 1;
    };

    /// <summary>切片表达式解析与区间计算。</summary>
    class SliceSpecFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SliceSpecFast() = delete;

        /// <summary>解析 start:stop[:step] 形式的切片说明。</summary>
        /// <param name="text">切片文本，如 "1:5"、":3"、"::2"、"-3:"。</param>
        /// <param name="spec">输出切片说明（失败时重置为默认）。</param>
        /// <returns>格式合法且步长为正返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SliceSpec& spec)
        {
            spec = SliceSpec();
            if (text.IsEmpty()) { return false; }
            SizeType colon1 = InvalidIndex;
            SizeType colon2 = InvalidIndex;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                if (text[index] != ':') { continue; }
                if (colon1 == InvalidIndex)
                {
                    colon1 = index;
                }
                else if (colon2 == InvalidIndex)
                {
                    colon2 = index;
                }
                else
                {
                    return false;
                }
            }
            if (colon1 == InvalidIndex) { return false; }
            const StringView part0 = text.SubString(0, colon1);
            const SizeType part1End = colon2 == InvalidIndex ? text.Length() : colon2;
            const StringView part1 =
                text.SubString(colon1 + 1, part1End - colon1 - 1);
            const StringView part2 = colon2 == InvalidIndex
                                         ? StringView()
                                         : text.SubString(colon2 + 1);
            if (!part0.IsEmpty())
            {
                if (!ParseInteger(part0, spec.Start)) { return false; }
                spec.HasStart = true;
            }
            if (!part1.IsEmpty())
            {
                if (!ParseInteger(part1, spec.Stop)) { return false; }
                spec.HasStop = true;
            }
            if (!part2.IsEmpty())
            {
                if (!ParseInteger(part2, spec.Step)) { return false; }
                if (spec.Step <= 0) { return false; }
                spec.HasStep = true;
            }
            return true;
        }

        /// <summary>把切片说明归一化为 [begin, end) 区间、步长与元素个数。</summary>
        /// <param name="spec">切片说明。</param>
        /// <param name="length">序列长度。</param>
        /// <param name="begin">输出起始下标（0..length）。</param>
        /// <param name="end">输出结束下标（0..length）。</param>
        /// <param name="step">输出步长。</param>
        /// <param name="count">输出选中元素个数。</param>
        static void Resolve(const SliceSpec& spec, SizeType length,
                            SizeType& begin, SizeType& end,
                            SizeType& step, SizeType& count) noexcept
        {
            const Int64 len = static_cast<Int64>(length);
            auto normalize = [len](Int64 value) -> Int64
            {
                if (value < 0) { value += len; }
                if (value < 0) { return 0; }
                if (value > len) { return len; }
                return value;
            };
            const Int64 start = spec.HasStart ? normalize(spec.Start) : 0;
            const Int64 stop = spec.HasStop ? normalize(spec.Stop) : len;
            step = spec.Step > 0 ? static_cast<SizeType>(spec.Step) : 1u;
            begin = static_cast<SizeType>(start);
            end = static_cast<SizeType>(stop);
            if (end <= begin)
            {
                count = 0;
            }
            else
            {
                count = (end - begin + step - 1) / step;
            }
        }

    private:
        /// <summary>解析十进制有符号整数（不允许空格与加号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法且不溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInteger(StringView text,
                                                 Int64& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType position = 0;
            bool negative = false;
            if (text[0] == '-')
            {
                negative = true;
                position = 1;
                if (position >= text.Length()) { return false; }
            }
            UInt64 magnitude = 0;
            for (; position < text.Length(); ++position)
            {
                const char ch = text[position];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (magnitude > (9223372036854775807ull - digit) / 10ull)
                {
                    return false;
                }
                magnitude = magnitude * 10ull + digit;
            }
            if (negative)
            {
                value = -static_cast<Int64>(magnitude);
            }
            else
            {
                value = static_cast<Int64>(magnitude);
            }
            return true;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_SLICESPECFAST_H
