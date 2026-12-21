// ASL/Collections/PartitionIndex.h
// 偶奇稳定分区
#ifndef ASL_COLLECTIONS_PARTITIONINDEX_H
#define ASL_COLLECTIONS_PARTITIONINDEX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>偶奇稳定分区工具。</summary>
    class PartitionIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PartitionIndex() = delete;
        /// <summary>把数组中的偶数稳定移到前面、奇数移到后面，原地完成。</summary>
        /// <param name="data">待分区数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>偶数元素个数。</returns>
        static SizeType Apply(Int32* data, SizeType count)
        {
            if (count == 0) { return 0; }
            Int32* temp = new Int32[count];
            SizeType evens = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if ((data[i] & 1) == 0) { ++evens; }
            }
            SizeType evenPos = 0, oddPos = evens;
            for (SizeType i = 0; i < count; ++i)
            {
                if ((data[i] & 1) == 0) { temp[evenPos++] = data[i]; }
                else { temp[oddPos++] = data[i]; }
            }
            for (SizeType i = 0; i < count; ++i) { data[i] = temp[i]; }
            delete[] temp;
            return evens;
        }
    };
}
#endif  // ASL_COLLECTIONS_PARTITIONINDEX_H
