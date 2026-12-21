// ASL/Collections/BitsetCount.h
// 位图置位计数
#ifndef ASL_COLLECTIONS_BITSETCOUNT_H
#define ASL_COLLECTIONS_BITSETCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>位图置位计数工具。</summary>
    class BitsetCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitsetCount() = delete;
        /// <summary>统计位图中置位为 1 的位数。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数，超出部分忽略。</param>
        /// <returns>置位数量。</returns>
        [[nodiscard]] static SizeType Count(const UInt8* bits, SizeType bitCount)
        {
            SizeType total = 0;
            for (SizeType i = 0; i < bitCount; ++i)
            {
                if ((bits[i >> 3] & static_cast<UInt8>(1u << (i & 7u))) != 0) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_COLLECTIONS_BITSETCOUNT_H
