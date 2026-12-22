// ASL/Algorithms/RunningMaxScan.h
// 流水式前缀最大扫描
#ifndef ASL_ALGORITHMS_RUNNINGMAXSCAN_H
#define ASL_ALGORITHMS_RUNNINGMAXSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把"到目前为止的最大值"扫描成新数组。</summary>
    /// <remarks>
    /// 与就地版本不同，这里保持源数组只读，最值序列写到目标数组，
    /// 适合需要同时保留原始信号与包络的场景。最大值相等时记录最左出现的
    /// 下标，因此索引序列只会单调后移从不会回退。
    /// Reset 用于把累积器刷回给定基线（例如负无穷的替代值），
    /// 让下一轮扫描从基线开始而不是从上一轮的残留值开始。
    /// </remarks>
    class RunningMaxScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunningMaxScan() = delete;
        /// <summary>扫描出前缀最大序列。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组，只读。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            Int32 running = source[0];
            destination[0] = running;
            for (SizeType index = 1; index < count; ++index)
            {
                if (source[index] > running) { running = source[index]; }
                destination[index] = running;
            }
            return count;
        }
        /// <summary>扫描出前缀最大序列，并给出取到最大值的位置。</summary>
        /// <param name="destination">最值目标数组，长度不小于 count。</param>
        /// <param name="indices">下标目标数组，长度不小于 count。</param>
        /// <param name="source">源数组，只读。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType WithIndex(Int32* destination, SizeType* indices, const Int32* source,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || indices == nullptr) { return 0; }
            if (source == nullptr || count == 0) { return 0; }
            Int32 running = source[0];
            SizeType best = 0;
            destination[0] = running;
            indices[0] = best;
            for (SizeType index = 1; index < count; ++index)
            {
                if (source[index] > running)
                {
                    running = source[index];
                    best = index;
                }
                destination[index] = running;
                indices[index] = best;
            }
            return count;
        }
        /// <summary>把累积数组刷成给定基线值。</summary>
        /// <param name="values">累积数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="baseline">基线值。</param>
        /// <returns>被填充的元素个数；参数为空时返回 0。</returns>
        static SizeType Reset(Int32* values, SizeType count, Int32 baseline) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { values[index] = baseline; }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_RUNNINGMAXSCAN_H
