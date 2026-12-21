// ASL/Algorithms/PeakElement.h
// 局部峰值查找：二分定位任一端点不小于邻居的峰
#ifndef ASL_ALGORITHMS_PEAKELEMENT_H
#define ASL_ALGORITHMS_PEAKELEMENT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>局部峰值定位工具。</summary>
    class PeakElement final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PeakElement() = delete;
        /// <summary>查找数组任一局部峰值下标。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">输出峰值下标。</param>
        /// <returns>数组非空返回 true。</returns>
        [[nodiscard]] static bool Find(const Int64* data, SizeType count, SizeType& index) noexcept
        {
            index = 0;
            if (data == nullptr || count == 0) { return false; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] < data[mid + 1]) { low = mid + 1; }
                else { high = mid; }
            }
            index = low;
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_PEAKELEMENT_H
