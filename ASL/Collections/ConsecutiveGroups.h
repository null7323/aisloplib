// ASL/Collections/ConsecutiveGroups.h
// 连续递增分组计数
#ifndef ASL_COLLECTIONS_CONSECUTIVEGROUPS_H
#define ASL_COLLECTIONS_CONSECUTIVEGROUPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>连续递增分组计数工具。</summary>
    class ConsecutiveGroups final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ConsecutiveGroups() = delete;
        /// <summary>统计数组中差值为 1 的极大连续段数量。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>连续段数量；空数组返回 0。</returns>
        [[nodiscard]] static SizeType Count(const Int32* data, SizeType count)
        {
            if (count == 0) { return 0; }
            SizeType groups = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[i - 1] + 1) { ++groups; }
            }
            return groups;
        }
    };
}
#endif  // ASL_COLLECTIONS_CONSECUTIVEGROUPS_H
