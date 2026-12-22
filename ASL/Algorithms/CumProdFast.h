// ASL/Algorithms/CumProdFast.h
// 累积乘积
#ifndef ASL_ALGORITHMS_CUMPRODFAST_H
#define ASL_ALGORITHMS_CUMPRODFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>逐元素累乘，整数版本带溢出饱和。</summary>
    /// <remarks>
    /// 整数连乘极易越界，有符号溢出在 C++ 里是未定义行为，
    /// 所以每一步都先检查再乘，超出范围就停在极限值上而不是回绕。
    /// 浮点版本不做饱和，Inf 与 0 按 IEEE 规则自然传播，统计上更好解释。
    /// </remarks>
    class CumProdFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CumProdFast() = delete;
        /// <summary>计算整数累积乘积（饱和到 Int64 范围）。</summary>
        /// <param name="destination">目标数组，与源等长。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Int64* destination, const Int64* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            Int64 running = 1;
            for (SizeType index = 0; index < count; ++index)
            {
                running = Saturating(running, source[index]);
                destination[index] = running;
            }
            return count;
        }
        /// <summary>计算浮点累积乘积。</summary>
        /// <param name="destination">目标数组，与源等长。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType ApplyFloat(Float64* destination, const Float32* source,
                                   SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            Float64 running = 1.0;
            for (SizeType index = 0; index < count; ++index)
            {
                running = running * static_cast<Float64>(source[index]);
                destination[index] = running;
            }
            return count;
        }
        /// <summary>带饱和的 64 位乘法。</summary>
        /// <param name="value">被乘数。</param>
        /// <param name="factor">乘数。</param>
        /// <returns>乘积；越界时返回 Int64 的最大或最小值。</returns>
        [[nodiscard]] static Int64 Saturating(Int64 value, Int64 factor) noexcept
        {
            constexpr Int64 upper = NumericLimits::MaxValue<Int64>();
            constexpr Int64 lower = NumericLimits::MinValue<Int64>();
            if (value == 0 || factor == 0) { return 0; }
            if (value > 0)
            {
                if (factor > 0) { return value > upper / factor ? upper : value * factor; }
                return factor < lower / value ? lower : value * factor;
            }
            if (factor > 0) { return value < lower / factor ? lower : value * factor; }
            return value < upper / factor ? upper : value * factor;
        }
    };
}
#endif  // ASL_ALGORITHMS_CUMPRODFAST_H
