// ASL/Algorithms/MedianSuite.h
// 双有序数组中位数与第 k 小工具
#ifndef ASL_ALGORITHMS_MEDIANSUITE_H
#define ASL_ALGORITHMS_MEDIANSUITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>双有序数组中位数与第 k 小工具。</summary>
    class MedianSuite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MedianSuite() = delete;
        /// <summary>求两个升序数组并集的第 k 小元素（k 为 0 基）。</summary>
        /// <param name="a">第一升序数组。</param>
        /// <param name="na">第一长度。</param>
        /// <param name="b">第二升序数组。</param>
        /// <param name="nb">第二长度。</param>
        /// <param name="k">零基序号。</param>
        /// <param name="result">输出值。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool KthOfTwo(const Int32* a, SizeType na, const Int32* b, SizeType nb, SizeType k, Int32& result) noexcept
        {
            if (k >= na + nb) { return false; }
            if (na == 0) { if (b == nullptr) { return false; } result = b[k]; return true; }
            if (nb == 0) { if (a == nullptr) { return false; } result = a[k]; return true; }
            if (a == nullptr || b == nullptr) { return false; }
            SizeType lo = 0, hi = na;
            const SizeType want = k + 1;
            while (lo <= hi)
            {
                const SizeType i = lo + (hi - lo) / 2;
                const SizeType j = want - i;
                if (j > nb) { lo = i + 1; continue; }
                if (j < 0) { hi = i - 1; continue; }
                if (i > 0 && j < nb && a[i - 1] > b[j]) { hi = i - 1; continue; }
                if (j > 0 && i < na && b[j - 1] > a[i]) { lo = i + 1; continue; }
                if (i == 0) { result = b[j - 1]; }
                else if (j == 0) { result = a[i - 1]; }
                else { result = a[i - 1] > b[j - 1] ? a[i - 1] : b[j - 1]; }
                return true;
            }
            return false;
        }
        /// <summary>求两个升序数组中位数。</summary>
        /// <param name="a">第一数组。</param>
        /// <param name="na">第一长度。</param>
        /// <param name="b">第二数组。</param>
        /// <param name="nb">第二长度。</param>
        /// <param name="median">输出中位数。</param>
        /// <returns>总长度非零返回 true。</returns>
        [[nodiscard]] static bool MedianOfTwo(const Int32* a, SizeType na, const Int32* b, SizeType nb, double& median) noexcept
        {
            const SizeType total = na + nb;
            if (total == 0) { return false; }
            Int32 low = 0, high = 0;
            if (!KthOfTwo(a, na, b, nb, (total - 1) / 2, low)) { return false; }
            if ((total & 1u) != 0u) { median = static_cast<double>(low); return true; }
            if (!KthOfTwo(a, na, b, nb, total / 2, high)) { return false; }
            median = (static_cast<double>(low) + static_cast<double>(high)) * 0.5;
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_MEDIANSUITE_H
