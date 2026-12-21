// ASL/Algorithms/MergeSorted.h
// 有序区间归并
#ifndef ASL_ALGORITHMS_MERGESORTED_H
#define ASL_ALGORITHMS_MERGESORTED_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>有序区间归并工具。</summary>
    class MergeSorted final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeSorted() = delete;
        /// <summary>将两个升序数组归并到输出缓冲区。</summary>
        /// <param name="a">第一个升序数组。</param>
        /// <param name="countA">第一个数组长度。</param>
        /// <param name="b">第二个升序数组。</param>
        /// <param name="countB">第二个数组长度。</param>
        /// <param name="output">输出缓冲区，容量至少为 countA + countB。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Apply(const Int32* a, SizeType countA,
                              const Int32* b, SizeType countB, Int32* output)
        {
            SizeType i = 0, j = 0, k = 0;
            while (i < countA && j < countB)
            {
                output[k++] = (a[i] <= b[j]) ? a[i++] : b[j++];
            }
            while (i < countA) { output[k++] = a[i++]; }
            while (j < countB) { output[k++] = b[j++]; }
            return k;
        }
    };
}
#endif  // ASL_ALGORITHMS_MERGESORTED_H
