// ASL/Algorithms/Median5Fast.h
// 五个数的中值
#ifndef ASL_ALGORITHMS_MEDIAN5FAST_H
#define ASL_ALGORITHMS_MEDIAN5FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求五个数（或数组前五个元素）的中值。</summary>
    /// <remarks>
    /// 中值滤波去椒盐噪声的核心就是这样一次五数取中：先对前四个做两个
    /// 有序对，再把两个较小的与新的数比较出候选，最后两者取大即可。
    /// 这里为了可读性走"局部插入排序取中位"的写法，只有五个元素，
    /// 常数极小，且在重复数据上的行为与完整排序完全一致。
    /// </remarks>
    class Median5Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Median5Fast() = delete;
        /// <summary>求五个数的中值。</summary>
        /// <param name="first">第一个数。</param>
        /// <param name="second">第二个数。</param>
        /// <param name="third">第三个数。</param>
        /// <param name="fourth">第四个数。</param>
        /// <param name="fifth">第五个数。</param>
        /// <returns>排序后位于正中间的那个。</returns>
        [[nodiscard]] static Int32 Of(Int32 first, Int32 second, Int32 third, Int32 fourth,
                                       Int32 fifth) noexcept
        {
            Int32 buffer[5] = {first, second, third, fourth, fifth};
            SortRange(buffer, 5);
            return buffer[2];
        }
        /// <summary>求数组前五个元素的中值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数，超过 5 只取前 5 个。</param>
        /// <returns>可用元素的中值；无元素时返回 0。</returns>
        [[nodiscard]] static Int32 OfArray(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const SizeType length = count < 5 ? count : 5;
            Int32 buffer[5] = {0, 0, 0, 0, 0};
            for (SizeType index = 0; index < length; ++index) { buffer[index] = values[index]; }
            SortRange(buffer, length);
            return buffer[length / 2];
        }
        /// <summary>就地排好数组前五个元素。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数，超过 5 只排前 5 个。</param>
        /// <returns>被排序的元素个数；参数为空时返回 0。</returns>
        static SizeType Sort5(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const SizeType length = count < 5 ? count : 5;
            SortRange(values, length);
            return length;
        }
    private:
        /// <summary>对前 length 个元素做插入排序。</summary>
        /// <param name="values">数组。</param>
        /// <param name="length">参与排序的元素个数，不超过 5。</param>
        static void SortRange(Int32* values, SizeType length) noexcept
        {
            for (SizeType index = 1; index < length; ++index)
            {
                const Int32 value = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > value)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = value;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_MEDIAN5FAST_H
