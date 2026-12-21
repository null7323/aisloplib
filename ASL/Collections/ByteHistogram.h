// ASL/Collections/ByteHistogram.h
// 字节频次直方图
#ifndef ASL_COLLECTIONS_BYTEHISTOGRAM_H
#define ASL_COLLECTIONS_BYTEHISTOGRAM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>字节频次直方图工具。</summary>
    class ByteHistogram final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteHistogram() = delete;
        /// <summary>统计字节流中每个字节值的出现次数。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="counts">长度 256 的计数数组（先清零）。</param>
        /// <returns>统计的字节总数。</returns>
        static SizeType Build(const UInt8* data, SizeType length, SizeType* counts)
        {
            for (SizeType i = 0; i < 256; ++i) { counts[i] = 0; }
            for (SizeType i = 0; i < length; ++i) { ++counts[data[i]]; }
            return length;
        }
    };
}
#endif  // ASL_COLLECTIONS_BYTEHISTOGRAM_H
