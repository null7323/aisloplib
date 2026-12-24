// ASL/Diagnostics/RollingMetricKernels.h
// 滑动窗口指标环形缓冲内核
#ifndef ASL_DIAGNOSTICS_ROLLINGMETRICKERNELS_H
#define ASL_DIAGNOSTICS_ROLLINGMETRICKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>滑动窗口指标环形缓冲内核内核。</summary>
    class RollingMetricKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RollingMetricKernels() = delete;
        /// <summary>向滑动窗口写入样本。</summary>
        /// <param name="ring">环形缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前数量。</param>
        /// <param name="value">新样本。</param>
        /// <returns>容量非零返回 true。</returns>
        static bool Push(UInt64* ring, SizeType capacity, SizeType& head, SizeType& count, UInt64 value)
        {
            if (capacity == 0) { return false; }
            ring[head] = value;
            head = (head + 1) % capacity;
            if (count < capacity) { ++count; }
            return true;
        }
        /// <summary>计算窗口样本均值。</summary>
        /// <param name="ring">环形缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前数量。</param>
        /// <returns>均值，空窗口返回 0。</returns>
        [[nodiscard]] static double Mean(const UInt64* ring, SizeType capacity, SizeType head, SizeType count) noexcept
        {
            if (count == 0) { return 0.0; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < count; ++i) { sum += ring[(head + capacity - count + i) % capacity]; }
            return static_cast<double>(sum) / static_cast<double>(count);
        }
        /// <summary>求窗口最小与最大值。</summary>
        /// <param name="ring">环形缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="head">队头下标。</param>
        /// <param name="count">当前数量。</param>
        /// <param name="minValue">输出最小值。</param>
        /// <param name="maxValue">输出最大值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MinMax(const UInt64* ring, SizeType capacity, SizeType head, SizeType count, UInt64& minValue, UInt64& maxValue) noexcept
        {
            if (count == 0) { return false; }
            minValue = maxValue = ring[(head + capacity - count) % capacity];
            for (SizeType i = 1; i < count; ++i)
            {
                const UInt64 v = ring[(head + capacity - count + i) % capacity];
                if (v < minValue) { minValue = v; }
                if (v > maxValue) { maxValue = v; }
            }
            return true;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_ROLLINGMETRICKERNELS_H
