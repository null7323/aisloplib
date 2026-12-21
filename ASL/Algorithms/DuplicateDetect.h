// ASL/Algorithms/DuplicateDetect.h
// 数组重复元素检测（原地两两比较，零分配）
#ifndef ASL_ALGORITHMS_DUPLICATEDETECT_H
#define ASL_ALGORITHMS_DUPLICATEDETECT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>重复值检测工具。</summary>
    class DuplicateDetect final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DuplicateDetect() = delete;
        /// <summary>判断数组中是否存在重复元素。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>存在重复返回 true。</returns>
        [[nodiscard]] static bool HasDuplicate(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return false; }
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (data[i] == data[j]) { return true; }
                }
            }
            return false;
        }
    };
}
#endif  // ASL_ALGORITHMS_DUPLICATEDETECT_H
