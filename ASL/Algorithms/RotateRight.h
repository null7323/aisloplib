// ASL/Algorithms/RotateRight.h
// 区间右旋
#ifndef ASL_ALGORITHMS_ROTATERIGHT_H
#define ASL_ALGORITHMS_ROTATERIGHT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>区间右旋工具。</summary>
    class RotateRight final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateRight() = delete;
        /// <summary>将整数区间循环右移指定位数，原地反转三次完成。</summary>
        /// <param name="data">待旋转数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">右移位数，按 count 取模。</param>
        /// <returns>规范化的实际右移位数；空区间返回 0。</returns>
        static SizeType Apply(Int32* data, SizeType count, SizeType shift)
        {
            if (count == 0) { return 0; }
            const SizeType k = shift % count;
            if (k == 0) { return 0; }
            Reverse(data, 0, count);
            Reverse(data, 0, k);
            Reverse(data, k, count);
            return k;
        }
    private:
        /// <summary>原地反转半开区间。</summary>
        /// <param name="data">数组指针。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <returns>无返回值。</returns>
        static void Reverse(Int32* data, SizeType begin, SizeType end)
        {
            while (begin + 1 < end)
            {
                --end;
                const Int32 tmp = data[begin];
                data[begin] = data[end];
                data[end] = tmp;
                ++begin;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_ROTATERIGHT_H
