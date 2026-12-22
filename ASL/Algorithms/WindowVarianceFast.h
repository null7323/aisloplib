// ASL/Algorithms/WindowVarianceFast.h
// 定宽滑窗方差
#ifndef ASL_ALGORITHMS_WINDOWVARIANCEFAST_H
#define ASL_ALGORITHMS_WINDOWVARIANCEFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>定宽滑动窗口的方差、标准差与均值。</summary>
    /// <remarks>
    /// 按总体方差定义，和与平方和用 64 位浮点滑动更新；"均方减均值平方"的负数钳到 0。
    /// </remarks>
    class WindowVarianceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowVarianceFast() = delete;
        /// <summary>求所有窗口的方差。</summary>
        /// <param name="destination">目标数组，长度不小于 count - window + 1。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0 且不大于 count。</param>
        /// <returns>写入的窗口个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              SizeType window) noexcept
        {
            if (destination == nullptr || source == nullptr || window == 0 || window > count) { return 0; }
            const Float64 inverse = 1.0 / static_cast<Float64>(window);
            Float64 total = 0.0;
            Float64 squares = 0.0;
            for (SizeType index = 0; index < window; ++index)
            {
                const Float64 value = source[index];
                total += value;
                squares += value * value;
            }
            destination[0] = Variance(total, squares, inverse);
            for (SizeType start = 1; start + window <= count; ++start)
            {
                const Float64 added = source[start + window - 1];
                const Float64 removed = source[start - 1];
                total += added - removed;
                squares += added * added - removed * removed;
                destination[start] = Variance(total, squares, inverse);
            }
            return count - window + 1;
        }
        /// <summary>求指定起点窗口的标准差。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0。</param>
        /// <param name="start">窗口起点。</param>
        /// <returns>总体标准差；越界时返回 0。</returns>
        [[nodiscard]] static Float32 StdDevAt(const Float32* source, SizeType count, SizeType window,
                                              SizeType start) noexcept
        {
            if (source == nullptr || window == 0 || count < window) { return 0.0f; }
            if (start > count - window) { return 0.0f; }
            Float64 total = 0.0;
            Float64 squares = 0.0;
            for (SizeType index = start; index < start + window; ++index)
            {
                const Float64 value = source[index];
                total += value;
                squares += value * value;
            }
            const Float32 spread = Variance(total, squares, 1.0 / static_cast<Float64>(window));
            return static_cast<Float32>(std::sqrt(static_cast<Float64>(spread)));
        }
        /// <summary>求指定起点窗口的均值。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0。</param>
        /// <param name="start">窗口起点。</param>
        /// <returns>窗口均值；越界时返回 0。</returns>
        [[nodiscard]] static Float32 MeanAt(const Float32* source, SizeType count, SizeType window,
                                            SizeType start) noexcept
        {
            if (source == nullptr || window == 0) { return 0.0f; }
            if (count < window || start > count - window) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = start; index < start + window; ++index) { total += source[index]; }
            return static_cast<Float32>(total / static_cast<Float64>(window));
        }
    private:
        /// <summary>由和与平方和求总体方差，负数钳到 0。</summary>
        [[nodiscard]] static Float32 Variance(Float64 total, Float64 squares, Float64 inverse) noexcept
        {
            const Float64 mean = total * inverse;
            const Float64 spread = squares * inverse - mean * mean;
            return static_cast<Float32>(spread > 0.0 ? spread : 0.0);
        }
    };
}
#endif  // ASL_ALGORITHMS_WINDOWVARIANCEFAST_H
