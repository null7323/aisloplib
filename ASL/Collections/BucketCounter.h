// ASL/Collections/BucketCounter.h
// 固定范围整数桶计数
#ifndef ASL_COLLECTIONS_BUCKETCOUNTER_H
#define ASL_COLLECTIONS_BUCKETCOUNTER_H
#include "../Core/Types.h"
#include "List.h"
namespace ASL::Collections
{
    /// <summary>整数范围桶计数工具。</summary>
    class BucketCounter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BucketCounter() = delete;
        /// <summary>统计落在 [minValue, minValue+bucketCount) 的值。</summary>
        /// <param name="values">整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minValue">最小桶值。</param>
        /// <param name="bucketCount">桶数量。</param>
        /// <param name="counts">输出计数列表（先清空并归零）。</param>
        /// <returns>落入范围的元素数量。</returns>
        static SizeType Count(const Int32* values, SizeType count, Int32 minValue,
                              SizeType bucketCount, Collections::List<SizeType>& counts)
        {
            counts.Clear();
            if (bucketCount == 0) { return 0; }
            counts.Resize(bucketCount, 0);
            if (values == nullptr || count == 0) { return 0; }
            SizeType placed = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 offset = static_cast<Int64>(values[i]) -
                                     static_cast<Int64>(minValue);
                if (offset < 0 || static_cast<SizeType>(offset) >= bucketCount) { continue; }
                ++counts[static_cast<SizeType>(offset)];
                ++placed;
            }
            return placed;
        }
    };
}
#endif  // ASL_COLLECTIONS_BUCKETCOUNTER_H
