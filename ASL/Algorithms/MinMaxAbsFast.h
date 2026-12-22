// ASL/Algorithms/MinMaxAbsFast.h
// 求数组元素绝对值的最大与最小
#ifndef ASL_ALGORITHMS_MINMAXABSFAST_H
#define ASL_ALGORITHMS_MINMAXABSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求数组元素绝对值的最大 / 最小值。</summary>
    /// <remarks>
    /// 输入是 32 位有符号数，幅度用 64 位承载，因此 Int32 最小值
    /// (-2147483648) 的绝对值可以正确表示，不会在取负时溢出回绕。
    /// 空数组或空指针按"没有元素"处理：Scan 返回 false，MaxAbs / MinAbs 返回 0。
    /// </remarks>
    class MinMaxAbsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MinMaxAbsFast() = delete;
        /// <summary>一趟同时求绝对值最小与最大的元素。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minAbs">输出最小绝对值，成功时被写入。</param>
        /// <param name="maxAbs">输出最大绝对值，成功时被写入。</param>
        /// <returns>至少有一个元素时返回 true。</returns>
        static bool Scan(const Int32* values, SizeType count, Int64& minAbs, Int64& maxAbs) noexcept
        {
            if (values == nullptr || count == 0) { return false; }
            Int64 smallest = Magnitude(values[0]);
            Int64 largest = smallest;
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 magnitude = Magnitude(values[index]);
                if (magnitude < smallest) { smallest = magnitude; }
                if (magnitude > largest) { largest = magnitude; }
            }
            minAbs = smallest;
            maxAbs = largest;
            return true;
        }
        /// <summary>求最大绝对值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值最大的元素的幅度；无元素时返回 0。</returns>
        [[nodiscard]] static Int64 MaxAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            Int64 largest = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 magnitude = Magnitude(values[index]);
                if (magnitude > largest) { largest = magnitude; }
            }
            return largest;
        }
        /// <summary>求最小绝对值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对值最小的元素的幅度；无元素时返回 0。</returns>
        [[nodiscard]] static Int64 MinAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            Int64 smallest = Magnitude(values[0]);
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 magnitude = Magnitude(values[index]);
                if (magnitude < smallest) { smallest = magnitude; }
            }
            return smallest;
        }
    private:
        /// <summary>把 Int32 的幅度提升到 64 位，最小值取绝对值也不溢出。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int64 Magnitude(Int32 value) noexcept
        {
            const Int64 wide = value;
            return wide < 0 ? -wide : wide;
        }
    };
}
#endif  // ASL_ALGORITHMS_MINMAXABSFAST_H
