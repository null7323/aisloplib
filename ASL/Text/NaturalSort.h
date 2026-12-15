#pragma once

// ============================================================================
//  ASL/Text/NaturalSort.h
//  NaturalSort —— 自然序（"file2" < "file10"）比较、排序与可比较键生成
//
//  规则
//  --------------------------------------------------------------------------
//  1. 连续数字段按数值比较：先比有效位数（去前导零后的长度），再逐位比字符；
//     数值相同时前导零多者更小，所以 "a01" < "a1"。
//  2. 数字段与非数字段相遇时按字节排序；每个数字段位于 ASCII '0'..'9' 的位置。
//  3. 数字段永不转换成整数，任意长度都按有效位数与有效数字比较。
//  4. CaseInsensitive 只折叠 ASCII 'A'-'Z'；其余字节按无符号值比较。
//  5. 空串小于任何非空串；两个空串相等。
//  Key 生成与 Compare 同序的二进制键，不依赖语言区域、整数解析或正则。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <vector>

namespace ASL::Text
{
    /// <summary>自然序比较的可选开关。</summary>
    struct NaturalSortOptions final
    {
        /// <summary>是否忽略 ASCII 大小写（只折叠 'A'-'Z'，不影响其他字节）。</summary>
        bool CaseInsensitive = true;
        /// <summary>
        /// 是否识别数字段：true 时只有十进制数字段（'0'-'9'）参与数值比较；
        /// false 时关闭数字段识别，整体退化为「按字节序（可选大小写折叠）」比较。
        /// </summary>
        bool DigitsOnly = true;
    };

    /// <summary>自然序比较与排序工具。</summary>
    class NaturalSort final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        NaturalSort() = delete;

        /// <summary>
        /// 自然序比较：把连续数字段按数值比较，其余按字节比较。
        /// </summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <param name="options">比较选项。</param>
        /// <returns>小于 0、等于 0、大于 0 三种结果之一；只有两串完全等价时才返回 0。</returns>
        /// <remarks>
        /// 「完全等价」在 <see cref="NaturalSortOptions::CaseInsensitive"/> 为真时
        /// 指忽略 ASCII 大小写后相同（例如 "Alpha" 与 "alpha"），否则指逐字节相同。
        /// </remarks>
        [[nodiscard]] static Int32 Compare(StringView left, StringView right,
                                           const NaturalSortOptions& options = {})
        {
            SizeType leftIndex = 0;
            SizeType rightIndex = 0;
            const SizeType leftLength = left.Length();
            const SizeType rightLength = right.Length();

            while (leftIndex < leftLength && rightIndex < rightLength)
            {
                const char leftUnit = left[leftIndex];
                const char rightUnit = right[rightIndex];
                const bool leftIsDigit = options.DigitsOnly && IsAsciiDigit(leftUnit);
                const bool rightIsDigit = options.DigitsOnly && IsAsciiDigit(rightUnit);

                if (leftIsDigit && rightIsDigit)
                {
                    const Int32 order = CompareDigitRuns(left, leftIndex, right, rightIndex);
                    if (order != 0)
                    {
                        return order;
                    }
                    // 数值与前导零都相同：游标已推进到两个数字段之后，继续比后续内容。
                    continue;
                }

                // 至少一侧不是数字段：按原始字节比较，保证全序。
                const Int32 order = CompareUnit(leftUnit, rightUnit, options.CaseInsensitive);
                if (order != 0)
                {
                    return order;
                }
                ++leftIndex;
                ++rightIndex;
            }

            // 一侧已耗尽：短的（前缀）更小，两个都耗尽则完全相等。
            if (leftIndex < leftLength)
            {
                return 1;
            }
            if (rightIndex < rightLength)
            {
                return -1;
            }
            return 0;
        }

        /// <summary>是否位于前面（用于排序谓词，严格弱序）。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <param name="options">比较选项。</param>
        /// <returns><paramref name="left"/> 应排在 <paramref name="right"/> 之前时为 true。</returns>
        [[nodiscard]] static bool Less(StringView left, StringView right,
                                       const NaturalSortOptions& options = {})
        {
            return Compare(left, right, options) < 0;
        }

        /// <summary>就地排序（按 <see cref="Less"/> 的自然序）。</summary>
        /// <param name="values">待排序的字符串列表。</param>
        /// <param name="options">比较选项。</param>
        /// <remarks>
        /// 比较器版本：额外内存近似 O(1)，每次比较都重新扫描字符串。
        /// 小列表或内存紧张时优先用它。
        /// </remarks>
        static void Sort(Collections::List<String>& values, const NaturalSortOptions& options = {})
        {
            std::sort(values.Begin(), values.End(),
                      [&options](const String& left, const String& right)
                      {
                          return Compare(left, right, options) < 0;
                      });
        }

        /// <summary>按键排序：先为每个元素生成一次键，再按键排序。</summary>
        /// <param name="values">待排序的字符串列表。</param>
        /// <param name="options">比较选项。</param>
        /// <remarks>
        /// decorate-sort-undecorate 版本：键只生成一次，比较变成纯字节比较，
        /// 大列表通常显著快于比较器版本；代价是额外 O(总字节数) 的键内存。
        /// 稳定并列：键相同的元素按原下标升序，结果确定。
        /// </remarks>
        static void SortByKey(Collections::List<String>& values,
                              const NaturalSortOptions& options = {})
        {
            struct Entry final
            {
                String Key;
                SizeType Index = 0;
            };
            std::vector<Entry> entries;
            entries.reserve(values.Count());
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                Entry entry;
                entry.Key = Key(StringView(values[i].Data(), values[i].Length()), 20, options);
                entry.Index = i;
                entries.push_back(std::move(entry));
            }
            std::sort(entries.begin(), entries.end(),
                      [](const Entry& left, const Entry& right)
                      {
                          const SizeType common = (left.Key.Length() < right.Key.Length())
                              ? left.Key.Length()
                              : right.Key.Length();
                          const int order = (common == 0)
                              ? 0
                              : std::memcmp(left.Key.Data(), right.Key.Data(), common);
                          if (order != 0) { return order < 0; }
                          if (left.Key.Length() != right.Key.Length())
                          {
                              return left.Key.Length() < right.Key.Length();
                          }
                          return left.Index < right.Index;
                      });
            Collections::List<String> ordered;
            ordered.Reserve(values.Count());
            for (Entry& entry : entries)
            {
                ordered.PushBack(std::move(values[entry.Index]));
            }
            values = std::move(ordered);
        }

        /// <summary>生成与 <see cref="Compare"/> 同序的二进制键，用于索引和反复比较。</summary>
        /// <param name="value">源字符串，可以包含 NUL。</param>
        /// <param name="digitWidth">保留旧调用的参数；变长编码不再使用固定宽度。</param>
        /// <param name="options">与比较时一致的大小写及数字识别选项。</param>
        /// <returns>按无符号字节比较的键；可能含 NUL 和非 UTF-8 字节。</returns>
        /// <remarks>
        /// 数字段使用 '0' 作标签，后跟有效位数、有效数字、反序编码的前导零数。
        /// 长度字段是自定界的，支持 SizeType 的完整范围。不要与旧版本生成的键混排；
        /// 若持久化，应重新生成并使用二进制排序规则。
        /// </remarks>
        [[nodiscard]] static String Key(StringView value, [[maybe_unused]] UInt32 digitWidth = 20,
                                        const NaturalSortOptions& options = {})
        {
            if (!options.DigitsOnly && !options.CaseInsensitive)
            {
                return String(value);
            }

            String result;
            result.Reserve(value.Length());
            const char* data = value.Data();
            const SizeType length = value.Length();
            for (SizeType index = 0; index < length;)
            {
                const char current = data[index];
                if (!options.DigitsOnly || !IsAsciiDigit(current))
                {
                    result.PushBack(FoldAscii(current, options.CaseInsensitive));
                    ++index;
                    continue;
                }

                const DigitRun run = ScanDigitRun(data, index, length);
                result.PushBack('0');
                AppendLength<false>(result, run.End - run.Significant);
                result.Append(data + run.Significant, run.End - run.Significant);
                AppendLength<true>(result, run.Significant - index);
                index = run.End;
            }
            return result;
        }

    private:
        /// <summary>类型 <c>DigitRun</c>：职责与用法见下列公开成员。</summary>
        struct DigitRun
        {
            /// <summary>字段 <c>Significant</c>：保存所属类型的状态。</summary>
            SizeType Significant;
            /// <summary>字段 <c>End</c>：保存所属类型的状态。</summary>
            SizeType End;
        };

        static DigitRun ScanDigitRun(const char* data, SizeType start, SizeType length) noexcept
        {
            SizeType significant = start;
            while (significant < length && data[significant] == '0')
            {
                ++significant;
            }
            SizeType end = significant;
            while (end < length && IsAsciiDigit(data[end]))
            {
                ++end;
            }
            return {significant, end};
        }

        // [0, 127] 用一个字节；其余用字节数标签和大端数值。前缀不重叠，
        // 逐字节按位取反便严格反转编码顺序（用于前导零多者优先）。
        template <bool Descending>
        static void AppendLength(String& result, SizeType value)
        {
            constexpr unsigned mask = Descending ? 0xFFu : 0u;
            if (value < 0x80u)
            {
                result.PushBack(static_cast<char>(static_cast<unsigned>(value) ^ mask));
                return;
            }

            const auto bytes = static_cast<unsigned>((std::bit_width(value) + 7) / 8);
            char buffer[sizeof(SizeType) + 1];
            buffer[0] = static_cast<char>((0x7Fu + bytes) ^ mask);
            for (unsigned index = bytes; index != 0; --index)
            {
                buffer[index] = static_cast<char>((static_cast<unsigned>(value) & 0xFFu) ^ mask);
                value >>= 8;
            }
            result.Append(buffer, bytes + 1u);
        }

        /// <summary>是否为 ASCII 十进制数字。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是 '0'-'9' 时为 true。</returns>
        [[nodiscard]] static bool IsAsciiDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        /// <summary>按需折叠 ASCII 大写字母为小写（其他字节不变）。</summary>
        /// <param name="value">字符。</param>
        /// <param name="caseInsensitive">是否折叠。</param>
        /// <returns>折叠后的字符。</returns>
        [[nodiscard]] static char FoldAscii(char value, bool caseInsensitive) noexcept
        {
            if (caseInsensitive && value >= 'A' && value <= 'Z')
            {
                return static_cast<char>(value + ('a' - 'A'));
            }
            return value;
        }

        /// <summary>比较两个单字节（可选大小写折叠），按无符号值排序。</summary>
        /// <param name="left">左字符。</param>
        /// <param name="right">右字符。</param>
        /// <param name="caseInsensitive">是否折叠 ASCII 大小写。</param>
        /// <returns>小于 0、等于 0、大于 0。</returns>
        [[nodiscard]] static Int32 CompareUnit(char left, char right, bool caseInsensitive) noexcept
        {
            const int leftValue = static_cast<unsigned char>(FoldAscii(left, caseInsensitive));
            const int rightValue = static_cast<unsigned char>(FoldAscii(right, caseInsensitive));
            if (leftValue == rightValue)
            {
                return 0;
            }
            return leftValue < rightValue ? -1 : 1;
        }

        /// <summary>
        /// 比较两个数字段，并把游标推进到各自段尾。
        /// </summary>
        /// <param name="left">左串。</param>
        /// <param name="leftIndex">左串当前数字段起点（比较后被改写为段尾）。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightIndex">右串当前数字段起点（比较后被改写为段尾）。</param>
        /// <returns>小于 0、等于 0、大于 0。</returns>
        /// <remarks>
        /// 判定顺序：有效位数 → 逐位字符 → 前导零个数（多者更小）。
        /// 全程只做索引与字符比较，绝不把数字段转成整数，因此任意长度都不会溢出。
        /// </remarks>
        [[nodiscard]] static Int32 CompareDigitRuns(StringView left, SizeType& leftIndex,
                                                    StringView right, SizeType& rightIndex) noexcept
        {
            const DigitRun leftRun = ScanDigitRun(left.Data(), leftIndex, left.Length());
            const DigitRun rightRun = ScanDigitRun(right.Data(), rightIndex, right.Length());
            const SizeType leftDigits = leftRun.End - leftRun.Significant;
            const SizeType rightDigits = rightRun.End - rightRun.Significant;
            const SizeType leftZeros = leftRun.Significant - leftIndex;
            const SizeType rightZeros = rightRun.Significant - rightIndex;
            leftIndex = leftRun.End;
            rightIndex = rightRun.End;

            if (leftDigits != rightDigits)
            {
                return leftDigits < rightDigits ? -1 : 1;
            }
            const int order = std::memcmp(left.Data() + leftRun.Significant,
                                          right.Data() + rightRun.Significant, leftDigits);
            if (order != 0)
            {
                return order < 0 ? -1 : 1;
            }
            return static_cast<Int32>(leftZeros < rightZeros)
                - static_cast<Int32>(rightZeros < leftZeros);
        }
    };
}  // namespace ASL::Text
