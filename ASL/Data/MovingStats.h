// ASL/Data/MovingStats.h
// 滑动窗口均值与极值工具
#ifndef ASL_DATA_MOVINGSTATS_H
#define ASL_DATA_MOVINGSTATS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>滑动窗口均值与极值工具内核。</summary>
    class MovingStats final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MovingStats() = delete;
        /// <summary>写入样本并维护窗口总和。</summary>
        /// <param name="ring">环形缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前数量。</param>
        /// <param name="sum">窗口总和（输入输出）。</param>
        /// <param name="value">新样本。</param>
        /// <returns>容量非零返回 true。</returns>
        static bool Push(Int64* ring, SizeType capacity, SizeType& head, SizeType& count, Int64& sum, Int64 value)
        {
            if (capacity == 0) { return false; }
            if (count == capacity) { sum -= ring[head]; }
            else { ++count; }
            ring[head] = value;
            sum += value;
            head = (head + 1) % capacity;
            return true;
        }
        /// <summary>由窗口总和与数量计算均值。</summary>
        /// <param name="sum">窗口总和。</param>
        /// <param name="count">样本数。</param>
        /// <returns>均值。</returns>
        [[nodiscard]] static double Mean(Int64 sum, SizeType count) noexcept
        {
            return (count == 0) ? 0.0 : static_cast<double>(sum) / static_cast<double>(count);
        }
        /// <summary>求窗口内最小与最大值。</summary>
        /// <param name="ring">环形缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">样本数。</param>
        /// <param name="minValue">输出最小值。</param>
        /// <param name="maxValue">输出最大值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MinMax(const Int64* ring, SizeType capacity, SizeType head, SizeType count, Int64& minValue, Int64& maxValue) noexcept
        {
            if (count == 0) { return false; }
            const SizeType start = (head + capacity - count) % capacity;
            minValue = maxValue = ring[start];
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 v = ring[(start + i) % capacity];
                if (v < minValue) { minValue = v; }
                if (v > maxValue) { maxValue = v; }
            }
            return true;
        }
    };
}
#endif  // ASL_DATA_MOVINGSTATS_H
