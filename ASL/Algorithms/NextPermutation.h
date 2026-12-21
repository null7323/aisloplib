// ASL/Algorithms/NextPermutation.h
// 下一个字典序排列
#ifndef ASL_ALGORITHMS_NEXTPERMUTATION_H
#define ASL_ALGORITHMS_NEXTPERMUTATION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>下一个字典序排列工具。</summary>
    class NextPermutation final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextPermutation() = delete;
        /// <summary>将数组原地变换为下一个字典序更大的排列。</summary>
        /// <param name="data">排列数组，允许被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>存在下一个排列返回 true；已是最大排列时恢复升序并返回 false。</returns>
        [[nodiscard]] static bool Apply(Int32* data, SizeType count)
        {
            if (count < 2) { return false; }
            SizeType pivot = count - 1;
            while (pivot > 0 && data[pivot - 1] >= data[pivot]) { --pivot; }
            if (pivot == 0)
            {
                Reverse(data, 0, count);
                return false;
            }
            SizeType successor = count - 1;
            while (data[successor] <= data[pivot - 1]) { --successor; }
            Swap(data[pivot - 1], data[successor]);
            Reverse(data, pivot, count);
            return true;
        }
    private:
        /// <summary>交换两个整数。</summary>
        /// <param name="a">第一个值。</param>
        /// <param name="b">第二个值。</param>
        /// <returns>无返回值。</returns>
        static void Swap(Int32& a, Int32& b) noexcept
        {
            const Int32 tmp = a;
            a = b;
            b = tmp;
        }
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
                Swap(data[begin], data[end]);
                ++begin;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_NEXTPERMUTATION_H
