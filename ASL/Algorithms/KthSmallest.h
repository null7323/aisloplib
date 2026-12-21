// ASL/Algorithms/KthSmallest.h
// 第 K 小元素
#ifndef ASL_ALGORITHMS_KTHSMALLEST_H
#define ASL_ALGORITHMS_KTHSMALLEST_H
#include "../Core/Types.h"
#include "../String.h"
#include <algorithm>
namespace ASL::Algorithms
{
    /// <summary>第 K 小元素工具。</summary>
    class KthSmallest final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KthSmallest() = delete;
        /// <summary>返回数组升序排列后第 k 小的元素（1 起算），使用快速选择平均线性时间。</summary>
        /// <param name="data">输入数组，允许被重排。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">序号（从 1 开始）。</param>
        /// <param name="value">输出第 k 小的值。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool Find(Int32* data, SizeType count, SizeType k, Int32& value)
        {
            if (count == 0 || k == 0 || k > count) { return false; }
            std::nth_element(data, data + (k - 1), data + count);
            value = data[k - 1];
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_KTHSMALLEST_H
