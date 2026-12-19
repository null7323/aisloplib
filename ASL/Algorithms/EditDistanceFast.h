// ============================================================================
//  ASL/Algorithms/EditDistanceFast.h
//  编辑距离快速路径：双行滚动缓冲 + 带宽剪枝（Uk konen 带）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  拼写纠错、模糊匹配与 DNA 近似比对常只关心编辑距离是否不超过阈值 k。
//  完整 DP 需要 O(m*n) 时间与两行滚动空间；本文件在带约束时只计算
//  对角带 |i-j|<=k 内的单元（O(k*min(m,n))），带外按 k+1 饱和，提前
//  判定超限，避免长串上无谓的全矩阵计算。完整距离接口使用两行滚动数组。
// ============================================================================
#ifndef ASL_ALGORITHMS_EDITDISTANCEFAST_H
#define ASL_ALGORITHMS_EDITDISTANCEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>Levenshtein 编辑距离与阈值带查询。</summary>
    class EditDistanceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EditDistanceFast() = delete;

        /// <summary>计算完整 Levenshtein 编辑距离（插入/删除/替换各计 1）。</summary>
        /// <param name="left">字符串 A。</param>
        /// <param name="right">字符串 B。</param>
        /// <returns>最小编辑次数。</returns>
        [[nodiscard]] static SizeType Levenshtein(StringView left, StringView right)
        {
            if (left.Length() < right.Length())
            {
                const StringView swap = left;
                left = right;
                right = swap;
            }
            const SizeType m = left.Length();
            const SizeType n = right.Length();
            if (n == 0) { return m; }
            Collections::List<SizeType> previous;
            Collections::List<SizeType> current;
            previous.Resize(n + 1);
            current.Resize(n + 1);
            for (SizeType j = 0; j <= n; ++j) { previous[j] = j; }
            for (SizeType i = 1; i <= m; ++i)
            {
                current[0] = i;
                const char ca = left[i - 1];
                for (SizeType j = 1; j <= n; ++j)
                {
                    const SizeType cost = (ca == right[j - 1]) ? 0 : 1;
                    const SizeType del = previous[j] + 1;
                    const SizeType ins = current[j - 1] + 1;
                    const SizeType sub = previous[j - 1] + cost;
                    SizeType best = del < ins ? del : ins;
                    if (sub < best) { best = sub; }
                    current[j] = best;
                }
                for (SizeType j = 0; j <= n; ++j) { previous[j] = current[j]; }
            }
            return previous[n];
        }

        /// <summary>判断编辑距离是否不超过阈值，并可选返回精确距离。</summary>
        /// <param name="left">字符串 A。</param>
        /// <param name="right">字符串 B。</param>
        /// <param name="maxDistance">允许的最大编辑距离。</param>
        /// <param name="distance">可选：在距离 ≤ maxDistance 时写入精确值，否则保持不变。</param>
        /// <returns>距离 ≤ maxDistance 返回 true，否则 false。</returns>
        [[nodiscard]] static bool WithinDistance(StringView left, StringView right,
                                                  SizeType maxDistance,
                                                  SizeType* distance = nullptr)
        {
            const SizeType m = left.Length();
            const SizeType n = right.Length();
            if (m > n ? m - n > maxDistance : n - m > maxDistance) { return false; }
            if (maxDistance >= n && maxDistance >= m)
            {
                const SizeType exact = Levenshtein(left, right);
                if (exact <= maxDistance)
                {
                    if (distance != nullptr) { *distance = exact; }
                    return true;
                }
                return false;
            }
            const SizeType infinity = maxDistance + 1;
            Collections::List<SizeType> previous;
            Collections::List<SizeType> current;
            previous.Resize(n + 1);
            current.Resize(n + 1);
            for (SizeType j = 0; j <= n; ++j)
            {
                previous[j] = j <= maxDistance ? j : infinity;
            }
            for (SizeType i = 1; i <= m; ++i)
            {
                const SizeType low = i > maxDistance ? i - maxDistance : 0;
                const SizeType high = i + maxDistance < n ? i + maxDistance : n;
                for (SizeType j = 0; j <= n; ++j) { current[j] = infinity; }
                if (low == 0) { current[0] = i; }
                const char ca = left[i - 1];
                for (SizeType j = (low == 0 ? 1 : low); j <= high; ++j)
                {
                    const SizeType cost = (ca == right[j - 1]) ? 0 : 1;
                    SizeType best = previous[j] + 1;
                    if (current[j - 1] + 1 < best) { best = current[j - 1] + 1; }
                    if (previous[j - 1] + cost < best) { best = previous[j - 1] + cost; }
                    current[j] = best > infinity ? infinity : best;
                }
                const bool anyInBand = low <= high;
                if (!anyInBand) { return false; }
                for (SizeType j = 0; j <= n; ++j) { previous[j] = current[j]; }
                SizeType rowMin = previous[0];
                for (SizeType j = 1; j <= n; ++j)
                {
                    if (previous[j] < rowMin) { rowMin = previous[j]; }
                }
                if (rowMin > maxDistance) { return false; }
            }
            const SizeType result = previous[n];
            if (result <= maxDistance)
            {
                if (distance != nullptr) { *distance = result; }
                return true;
            }
            return false;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_EDITDISTANCEFAST_H
