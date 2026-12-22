// ASL/Algorithms/NthElementLite.h
// 三路划分快速选择
#ifndef ASL_ALGORITHMS_NTHELEMENTLITE_H
#define ASL_ALGORITHMS_NTHELEMENTLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>第 k 小元素（三路划分快速选择）。</summary>
    /// <remarks>
    /// 三路划分（小于 / 等于 / 大于）在含大量重复键时不会退化，
    /// 期望线性时间，且只递归处理包含 k 的那一侧。
    /// </remarks>
    class NthElementLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NthElementLite() = delete;
        /// <summary>就地选择第 k 小元素。</summary>
        /// <param name="data">数组（会被重排）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">0 基序号。</param>
        /// <returns>第 k 小元素；越界返回 0。</returns>
        static Int32 Select(Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count == 0 || k >= count) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (high - low > 1)
            {
                const Int32 pivot = MedianOfThree(data[low], data[low + (high - low) / 2],
                                                  data[high - 1]);
                SizeType less = low;
                SizeType equal = low;
                SizeType greater = high;
                while (equal < greater)
                {
                    const Int32 value = data[equal];
                    if (value < pivot)
                    {
                        Swap(data[less], data[equal]);
                        ++less;
                        ++equal;
                    }
                    else if (value > pivot)
                    {
                        --greater;
                        Swap(data[equal], data[greater]);
                    }
                    else
                    {
                        ++equal;
                    }
                }
                if (k < less) { high = less; }
                else if (k >= greater) { low = greater; }
                else { return pivot; }
            }
            return data[low];
        }
        /// <summary>求中位数（会重排数组）。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>中位数；空数组返回 0。</returns>
        static Int32 Median(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            return Select(data, count, count / 2);
        }
    private:
        /// <summary>三数取中。</summary>
        /// <param name="a">第一个数。</param>
        /// <param name="b">第二个数。</param>
        /// <param name="c">第三个数。</param>
        /// <returns>中间值。</returns>
        [[nodiscard]] static Int32 MedianOfThree(Int32 a, Int32 b, Int32 c) noexcept
        {
            if (a < b)
            {
                if (b < c) { return b; }
                return a < c ? c : a;
            }
            if (a < c) { return a; }
            return b < c ? c : b;
        }
        /// <summary>交换。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        static void Swap(Int32& left, Int32& right) noexcept
        {
            const Int32 temporary = left;
            left = right;
            right = temporary;
        }
    };
}
#endif  // ASL_ALGORITHMS_NTHELEMENTLITE_H
