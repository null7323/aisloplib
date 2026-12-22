// ASL/Algorithms/MovingAverageFixed.h
// 定长滑动平均与指数平滑
#ifndef ASL_ALGORITHMS_MOVINGAVERAGEFIXED_H
#define ASL_ALGORITHMS_MOVINGAVERAGEFIXED_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>整数滑动平均与整数指数平滑。</summary>
    /// <remarks>
    /// 滑动平均用增量累加避免重复求和；四舍五入版本在相除前补上半个窗口，
    /// 使结果没有系统性偏小。指数平滑用移位代替乘法，
    /// 权重为 1/2^shift，适合在没有浮点的嵌入式路径上过滤抖动。
    /// </remarks>
    class MovingAverageFixed final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MovingAverageFixed() = delete;
        /// <summary>求滑动平均（向下取整）。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Average(Int32* output, const Int32* values, SizeType count,
                                SizeType window) noexcept
        {
            return AverageCore(output, values, count, window, 0);
        }
        /// <summary>求滑动平均（四舍五入）。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType AverageRounded(Int32* output, const Int32* values, SizeType count,
                                       SizeType window) noexcept
        {
            return AverageCore(output, values, count, window, window / 2);
        }
        /// <summary>整数指数平滑。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">平滑系数对应的移位位数，1..30。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Exponential(Int32* output, const Int32* values, SizeType count,
                                    Int32 shift) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (shift < 1) { shift = 1; }
            if (shift > 30) { shift = 30; }
            Int64 current = values[0];
            for (SizeType index = 0; index < count; ++index)
            {
                current += (static_cast<Int64>(values[index]) - current) >> shift;
                output[index] = static_cast<Int32>(current);
            }
            return count;
        }
        /// <summary>求滑动平均的稳态值（跳过前 window-1 个未填满的窗口）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <returns>平均值的平均值；参数非法返回 0。</returns>
        [[nodiscard]] static Int32 SteadyMean(const Int32* values, SizeType count,
                                              SizeType window) noexcept
        {
            if (values == nullptr || count == 0 || window == 0 || window > count) { return 0; }
            Int64 sum = 0;
            for (SizeType index = 0; index < window; ++index) { sum += values[index]; }
            Int64 total = sum;
            SizeType samples = 1;
            for (SizeType index = window; index < count; ++index)
            {
                sum += values[index];
                sum -= values[index - window];
                total += sum;
                ++samples;
            }
            return static_cast<Int32>(total / static_cast<Int64>(samples * window));
        }
    private:
        /// <summary>滑动平均的共用实现。</summary>
        /// <param name="output">输出数组。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="rounding">相除前补上的偏移量。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType AverageCore(Int32* output, const Int32* values, SizeType count,
                                    SizeType window, SizeType rounding) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            Int64 sum = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                const SizeType width = index + 1 < window ? index + 1 : window;
                const Int64 offset = static_cast<Int64>(rounding) * width / (window == 0 ? 1 : window);
                output[index] = static_cast<Int32>((sum + offset) / static_cast<Int64>(width));
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_MOVINGAVERAGEFIXED_H
