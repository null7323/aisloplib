#pragma once

// ============================================================================
//  Extension/Algorithms/SlidingWindowClassics.h
//  滑动窗口五件套：最长无重复 / 最小覆盖 / 异位词索引 / K 个不同字符 / 水果篮
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这些是"写工具/服务时常用的补充能力"（日志采样、流量分析、文本检索），
//  按项目约定物理分组到 Extension，命名空间仍为 ASL::*。
//
//  实现要点
//  * 全部用"右扩左缩"模板：右指针每步纳入一个元素，左指针按条件收缩；
//  * 字符频次用 256 数组（ASCII），避免哈希开销；
//  * 最小覆盖用 need/missing 计数，收缩到刚好满足时记录；
//  * 水果篮是"最多两种"的特例。
//
//  边界
//  --------------------------------------------------------------------------
//  空串返回 0 / -1；k=0 时最长子串为 0。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>滑动窗口算法集。</summary>
    class SlidingWindowClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        SlidingWindowClassics() = delete;

        /// <summary>最长无重复字符子串长度。</summary>
        [[nodiscard]] static SizeType LongestUniqueSubstring(StringView text) noexcept
        {
            Int64 last[256];
            for (SizeType i = 0; i < 256; ++i) { last[i] = -1; }
            SizeType left = 0;
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const SizeType code = static_cast<unsigned char>(text[i]);
                if (last[code] >= static_cast<Int64>(left))
                {
                    left = static_cast<SizeType>(last[code] + 1);
                }
                last[code] = static_cast<Int64>(i);
                const SizeType length = i - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }

        /// <summary>最小覆盖子串长度（无解 -1）。</summary>
        [[nodiscard]] static Int32 MinimumWindowSubstring(StringView text, StringView pattern) noexcept
        {
            if (pattern.Length() == 0) { return 0; }
            if (text.Length() < pattern.Length()) { return -1; }
            // need 必须可为负：超出需求的字符计数要降到 -1 以下。
            // SizeType 会下溢成 SIZE_MAX，导致窗口收缩条件失效（这个坑踩过两次）。
            Int32 need[256] = {0};
            for (SizeType i = 0; i < pattern.Length(); ++i)
            {
                ++need[static_cast<unsigned char>(pattern[i])];
            }
            Int32 missing = static_cast<Int32>(pattern.Length());
            SizeType left = 0;
            Int32 best = 0x7FFFFFFF;
            for (SizeType right = 0; right < text.Length(); ++right)
            {
                const SizeType rightCode = static_cast<unsigned char>(text[right]);
                if (need[rightCode] > 0) { --missing; }
                --need[rightCode];
                if (missing == 0)
                {
                    while (left < text.Length()
                           && need[static_cast<unsigned char>(text[left])] < 0)
                    {
                        ++need[static_cast<unsigned char>(text[left])];
                        ++left;
                    }
                    const Int32 length = static_cast<Int32>(right - left + 1);
                    if (length < best) { best = length; }
                    ++need[static_cast<unsigned char>(text[left])];
                    ++missing;
                    ++left;
                }
            }
            return best == 0x7FFFFFFF ? -1 : best;
        }

        /// <summary>字母异位词起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="output">输出（容量 >= 文本长度）。</param>
        /// <returns>匹配数。</returns>
        [[nodiscard]] static SizeType FindAnagramIndices(StringView text, StringView pattern,
                                                         SizeType* output) noexcept
        {
            if (output == nullptr || pattern.Length() == 0 || pattern.Length() > text.Length())
            {
                return 0;
            }
            SizeType need[256] = {0};
            SizeType window[256] = {0};
            for (SizeType i = 0; i < pattern.Length(); ++i)
            {
                const SizeType code = static_cast<unsigned char>(pattern[i]);
                ++need[code];
                ++window[static_cast<unsigned char>(text[i])];
            }
            SizeType produced = 0;
            auto matches = [&]() -> bool
            {
                for (SizeType i = 0; i < 256; ++i)
                {
                    if (need[i] != window[i]) { return false; }
                }
                return true;
            };
            if (matches()) { output[produced++] = 0; }
            for (SizeType start = 1; start + pattern.Length() <= text.Length(); ++start)
            {
                --window[static_cast<unsigned char>(text[start - 1])];
                ++window[static_cast<unsigned char>(text[start + pattern.Length() - 1])];
                if (matches()) { output[produced++] = start; }
            }
            return produced;
        }

        /// <summary>最多 k 个不同字符的最长子串长度。</summary>
        [[nodiscard]] static SizeType LongestWithKDistinct(StringView text, SizeType k) noexcept
        {
            if (k == 0 || text.Length() == 0) { return 0; }
            SizeType frequency[256] = {0};
            SizeType distinct = 0;
            SizeType left = 0;
            SizeType best = 0;
            for (SizeType right = 0; right < text.Length(); ++right)
            {
                const SizeType code = static_cast<unsigned char>(text[right]);
                if (frequency[code] == 0) { ++distinct; }
                ++frequency[code];
                while (distinct > k)
                {
                    const SizeType leftCode = static_cast<unsigned char>(text[left]);
                    --frequency[leftCode];
                    if (frequency[leftCode] == 0) { --distinct; }
                    ++left;
                }
                const SizeType length = right - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }

        /// <summary>水果篮：最多两种元素的最长连续子数组长度。</summary>
        [[nodiscard]] static SizeType FruitBaskets(const Int32* fruits, SizeType count) noexcept
        {
            if (fruits == nullptr || count == 0) { return 0; }
            SizeType left = 0;
            SizeType best = 0;
            // 用值域映射：题目里值较小，用数组；越界时退化为线性扫描
            std::vector<SizeType> frequency(256, 0);
            SizeType distinct = 0;
            for (SizeType right = 0; right < count; ++right)
            {
                const Int32 value = fruits[right];
                const SizeType code = (value >= 0 && value < 256) ? static_cast<SizeType>(value) : 255;
                if (frequency[code] == 0) { ++distinct; }
                ++frequency[code];
                while (distinct > 2)
                {
                    const Int32 leftValue = fruits[left];
                    const SizeType leftCode = (leftValue >= 0 && leftValue < 256)
                        ? static_cast<SizeType>(leftValue) : 255;
                    --frequency[leftCode];
                    if (frequency[leftCode] == 0) { --distinct; }
                    ++left;
                }
                const SizeType length = right - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
