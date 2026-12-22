// ASL/Algorithms/CountLessThanFast.h
// 无分支比较计数
#ifndef ASL_ALGORITHMS_COUNTLESSTHANFAST_H
#define ASL_ALGORITHMS_COUNTLESSTHANFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>无分支的条件计数。</summary>
    /// <remarks>
    /// 把比较结果直接转成 0/1 累加，编译后是 setcc + add，
    /// 没有可预测失败的分支；输入随机分布时比 if 计数稳定得多。
    /// </remarks>
    class CountLessThanFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountLessThanFast() = delete;
        /// <summary>统计严格小于阈值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>满足条件的元素个数。</returns>
        [[nodiscard]] static SizeType CountLessThan(const Int32* values, SizeType count,
                                                    Int32 threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] < threshold ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计落在闭区间 [low, high] 内的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界（含）。</param>
        /// <param name="high">上界（含）。</param>
        /// <returns>满足条件的元素个数。</returns>
        [[nodiscard]] static SizeType CountInRange(const Int32* values, SizeType count, Int32 low,
                                                  Int32 high) noexcept
        {
            if (values == nullptr || low > high) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const bool inside = values[index] >= low && values[index] <= high;
                total += inside ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计等于指定值的字节个数。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>相等字节个数。</returns>
        [[nodiscard]] static SizeType CountEqualBytes(const Byte* data, SizeType count,
                                                     Byte value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += data[index] == value ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计大于阈值的 64 位无符号元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>满足条件的元素个数。</returns>
        [[nodiscard]] static SizeType CountGreater(const UInt64* values, SizeType count,
                                                   UInt64 threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] > threshold ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_COUNTLESSTHANFAST_H
