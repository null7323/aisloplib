// ASL/Algorithms/RangeMinQueryLite.h
// 稀疏表区间最值
#ifndef ASL_ALGORITHMS_RANGEMINQUERYLITE_H
#define ASL_ALGORITHMS_RANGEMINQUERYLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>稀疏表区间最小值（调用方提供缓冲）。</summary>
    /// <remarks>
    /// 预计算 O(n log n)，查询 O(1)；表按层平铺存放，
    /// 层偏移由 level*n 得到，读取时只有一次乘法与两次比较。
    /// </remarks>
    class RangeMinQueryLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeMinQueryLite() = delete;
        /// <summary>所需表长度。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>层数 * count 个元素。</returns>
        [[nodiscard]] static SizeType TableSize(SizeType count) noexcept
        {
            SizeType levels = 1;
            while ((static_cast<SizeType>(1) << levels) <= count) { ++levels; }
            return levels * count + 1;
        }
        /// <summary>构建稀疏表。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="table">输出表，长度不小于 TableSize(count)。</param>
        /// <returns>层数。</returns>
        static SizeType Build(const Int32* values, SizeType count, Int32* table)
        {
            if (values == nullptr || table == nullptr || count == 0) { return 0; }
            for (SizeType i = 0; i < count; ++i) { table[i] = values[i]; }
            SizeType levels = 1;
            for (SizeType width = 2; width <= count; width <<= 1)
            {
                const SizeType half = width / 2;
                const SizeType previous = (levels - 1) * count;
                const SizeType current = levels * count;
                for (SizeType i = 0; i + width <= count; ++i)
                {
                    const Int32 left = table[previous + i];
                    const Int32 right = table[previous + i + half];
                    table[current + i] = left < right ? left : right;
                }
                ++levels;
            }
            return levels;
        }
        /// <summary>查询区间最小值。</summary>
        /// <param name="table">表。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">起点（含）。</param>
        /// <param name="end">终点（不含）。</param>
        /// <returns>区间最小值；区间非法返回 0。</returns>
        [[nodiscard]] static Int32 Query(const Int32* table, SizeType count, SizeType begin,
                                         SizeType end) noexcept
        {
            if (table == nullptr || count == 0 || begin >= end || end > count) { return 0; }
            SizeType width = end - begin;
            SizeType level = 0;
            while (width > 1)
            {
                width >>= 1;
                ++level;
            }
            const SizeType span = static_cast<SizeType>(1) << level;
            const Int32 left = table[level * count + begin];
            const Int32 right = table[level * count + (end - span)];
            return left < right ? left : right;
        }
    };
}
#endif  // ASL_ALGORITHMS_RANGEMINQUERYLITE_H
