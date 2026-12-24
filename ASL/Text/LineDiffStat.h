// ASL/Text/LineDiffStat.h
// 行级差异统计
#ifndef ASL_TEXT_LINEDIFFSTAT_H
#define ASL_TEXT_LINEDIFFSTAT_H
#include "../Core/Types.h"
#include "../String.h"
#include <algorithm>
#include <vector>
namespace ASL::Text
{
    /// <summary>行级差异统计工具。</summary>
    class LineDiffStat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineDiffStat() = delete;
        /// <summary>行级差异统计结果。</summary>
        struct Stats
        {
            /// <summary>新增行数。</summary>
            SizeType Added = 0;
            /// <summary>删除行数。</summary>
            SizeType Removed = 0;
            /// <summary>未变行数。</summary>
            SizeType Unchanged = 0;
        };
        /// <summary>统计文本行数（末尾换行不产生额外空行）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 1;
            for (SizeType i = 0; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '\n') { ++lines; }
            }
            return lines;
        }
        /// <summary>判断两段文本是否逐字节相同。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool IsIdentical(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                if (left[i] != right[i]) { return false; }
            }
            return true;
        }
        /// <summary>计算两段文本的最长公共行子序列长度。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>公共行数。</returns>
        [[nodiscard]] static SizeType CommonLines(StringView left, StringView right)
        {
            std::vector<StringView> a, b;
            SplitLines(left, a);
            SplitLines(right, b);
            if (a.empty() || b.empty()) { return 0; }
            std::vector<SizeType> previous(b.size() + 1, 0), current(b.size() + 1, 0);
            for (SizeType i = 0; i < a.size(); ++i)
            {
                for (SizeType j = 0; j < b.size(); ++j)
                {
                    if (EqualLine(a[i], b[j])) { current[j + 1] = previous[j] + 1; }
                    else { current[j + 1] = current[j] > previous[j + 1] ? current[j] : previous[j + 1]; }
                }
                previous.swap(current);
                std::fill(current.begin(), current.end(), 0);
            }
            return previous[b.size()];
        }
        /// <summary>计算完整的行级差异统计。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <param name="stats">输出统计。</param>
        /// <returns>计算成功返回 true。</returns>
        [[nodiscard]] static bool Compute(StringView left, StringView right, Stats& stats)
        {
            stats = Stats();
            const SizeType leftCount = CountLines(left);
            const SizeType rightCount = CountLines(right);
            const SizeType common = CommonLines(left, right);
            stats.Unchanged = common;
            stats.Removed = leftCount - common;
            stats.Added = rightCount - common;
            return true;
        }
    private:
        /// <summary>把文本拆为行视图（去除行尾 CR）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="lines">输出行数组。</param>
        static void SplitLines(StringView text, std::vector<StringView>& lines)
        {
            lines.clear();
            SizeType start = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == '\n')
                {
                    SizeType end = i;
                    if (end > start && text[end - 1] == '\r') { --end; }
                    if (start < text.Length() || end > start)
                    {
                        lines.push_back(text.SubView(start, end - start));
                    }
                    start = i + 1;
                }
            }
        }
        /// <summary>比较两行是否相同。</summary>
        /// <param name="left">左行。</param>
        /// <param name="right">右行。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool EqualLine(StringView left, StringView right) noexcept
        {
            return IsIdentical(left, right);
        }
    };
}
#endif  // ASL_TEXT_LINEDIFFSTAT_H
