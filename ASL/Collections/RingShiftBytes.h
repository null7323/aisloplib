// ASL/Collections/RingShiftBytes.h
// 字节数组循环移位
#ifndef ASL_COLLECTIONS_RINGSHIFTBYTES_H
#define ASL_COLLECTIONS_RINGSHIFTBYTES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>字节数组循环移位工具。</summary>
    class RingShiftBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RingShiftBytes() = delete;
        /// <summary>将字节数组按指定方向循环移位，原地完成。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="shift">移位数量，按 length 取模。</param>
        /// <param name="left">为 true 时左移，否则右移。</param>
        /// <returns>规范化后的实际移位量。</returns>
        static SizeType Apply(UInt8* data, SizeType length, SizeType shift, bool left = true)
        {
            if (length == 0) { return 0; }
            SizeType k = shift % length;
            if (k == 0) { return 0; }
            if (!left) { k = length - k; }
            Reverse(data, 0, length);
            Reverse(data, 0, length - k);
            Reverse(data, length - k, length);
            return k;
        }
    private:
        /// <summary>原地反转字节区间。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <returns>无返回值。</returns>
        static void Reverse(UInt8* data, SizeType begin, SizeType end)
        {
            while (begin + 1 < end)
            {
                --end;
                const UInt8 tmp = data[begin];
                data[begin] = data[end];
                data[end] = tmp;
                ++begin;
            }
        }
    };
}
#endif  // ASL_COLLECTIONS_RINGSHIFTBYTES_H
