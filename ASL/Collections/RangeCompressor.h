// ASL/Collections/RangeCompressor.h
// 升序整数序列压缩为连续范围段
#ifndef ASL_COLLECTIONS_RANGECOMPRESSOR_H
#define ASL_COLLECTIONS_RANGECOMPRESSOR_H
#include "../Core/Types.h"
#include "List.h"
namespace ASL::Collections
{
    /// <summary>连续整数段。</summary>
    struct IntRangeRun
    {
        /// <summary>起始值。</summary>
        Int64 Start = 0;
        /// <summary>连续元素个数（至少 1）。</summary>
        SizeType Count = 0;
    };

    /// <summary>整数范围压缩工具。</summary>
    class RangeCompressor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeCompressor() = delete;
        /// <summary>把升序（允许重复）序列压成连续段。</summary>
        /// <param name="sorted">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="runs">输出段列表（先清空）。</param>
        /// <returns>段数量。</returns>
        static SizeType Compress(const Int64* sorted, SizeType count,
                                 Collections::List<IntRangeRun>& runs)
        {
            runs.Clear();
            runs.Reserve(count);
            if (sorted == nullptr || count == 0) { return 0; }
            IntRangeRun current;
            current.Start = sorted[0];
            current.Count = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 previous = sorted[i - 1];
                const Int64 value = sorted[i];
                if (value == previous || (value > previous && value - previous == 1))
                {
                    if (value != previous) { ++current.Count; }
                }
                else
                {
                    runs.PushBack(current);
                    current.Start = sorted[i];
                    current.Count = 1;
                }
            }
            runs.PushBack(current);
            return runs.Count();
        }
    };
}
#endif  // ASL_COLLECTIONS_RANGECOMPRESSOR_H
