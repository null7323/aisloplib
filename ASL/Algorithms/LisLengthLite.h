// ASL/Algorithms/LisLengthLite.h
// 最长递增子序列长度
#ifndef ASL_ALGORITHMS_LISLENGTHLITE_H
#define ASL_ALGORITHMS_LISLENGTHLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>最长递增子序列长度。</summary>
    class LisLengthLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LisLengthLite() = delete;
        /// <summary>严格递增子序列长度（O(n^2)，无额外分配，长度不超过 128）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>LIS 长度。</returns>
        [[nodiscard]] static SizeType Length(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                if (length > 128) { length = 128; }
                SizeType best = 1;
                SizeType dp[128] = {};
                for (SizeType i = 0; i < length; ++i)
                {
                    dp[i] = 1;
                    for (SizeType j = 0; j < i; ++j)
                    {
                        if (data[j] < data[i] && dp[j] + 1 > dp[i]) { dp[i] = dp[j] + 1; }
                    }
                    if (dp[i] > best) { best = dp[i]; }
                }
                return best;
        }
        /// <summary>非递减子序列长度（允许相等元素）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>长度。</returns>
        [[nodiscard]] static SizeType Nondecreasing(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                if (length > 128) { length = 128; }
                SizeType best = 1;
                SizeType dp[128] = {};
                for (SizeType i = 0; i < length; ++i)
                {
                    dp[i] = 1;
                    for (SizeType j = 0; j < i; ++j)
                    {
                        if (data[j] <= data[i] && dp[j] + 1 > dp[i]) { dp[i] = dp[j] + 1; }
                    }
                    if (dp[i] > best) { best = dp[i]; }
                }
                return best;
        }
        /// <summary>最长连续非递减段长度。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>长度。</returns>
        [[nodiscard]] static SizeType LongestRun(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                SizeType best = 1, current = 1;
                for (SizeType i = 1; i < length; ++i)
                {
                    current = data[i] >= data[i - 1] ? current + 1 : 1;
                    if (current > best) { best = current; }
                }
                return best;
        }
        /// <summary>判定数组是否严格递增。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>严格递增返回 true。</returns>
        [[nodiscard]] static bool IsIncreasing(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length < 2) { return true; }
                for (SizeType i = 1; i < length; ++i) { if (data[i] <= data[i - 1]) { return false; } }
                return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_LISLENGTHLITE_H
