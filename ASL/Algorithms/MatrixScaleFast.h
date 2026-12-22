// ASL/Algorithms/MatrixScaleFast.h
// 矩阵数乘与夹取
#ifndef ASL_ALGORITHMS_MATRIXSCALEFAST_H
#define ASL_ALGORITHMS_MATRIXSCALEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>矩阵逐元素数乘、累加与区间夹取。</summary>
    /// <remarks>
    /// 所有操作都是逐元素的，二维形状对结果没有影响，因此接口只收元素个数；
    /// 就地夹取会统计真正被改写的元素数，便于调用方判断是否需要重传纹理。
    /// </remarks>
    class MatrixScaleFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixScaleFast() = delete;
        /// <summary>数乘：destination = source * factor。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="factor">比例系数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Scale(Float32* destination, const Float32* source, Float32 factor,
                              SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = source[index] * factor;
            }
            return count;
        }
        /// <summary>累加数乘：destination += source * factor。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组，可与目标重叠。</param>
        /// <param name="factor">比例系数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被累加的元素个数。</returns>
        static SizeType ScaleAccumulate(Float32* destination, const Float32* source,
                                        Float32 factor, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += source[index] * factor;
            }
            return count;
        }
        /// <summary>就地夹取到 [low, high]。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType ClampInPlace(Float32* values, SizeType count, Float32 low,
                                     Float32 high) noexcept
        {
            if (values == nullptr || !(low <= high)) { return 0; }
            SizeType changed = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 value = values[index];
                if (value < low)
                {
                    values[index] = low;
                    ++changed;
                }
                else if (value > high)
                {
                    values[index] = high;
                    ++changed;
                }
            }
            return changed;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXSCALEFAST_H
