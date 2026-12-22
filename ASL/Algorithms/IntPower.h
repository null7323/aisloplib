// ASL/Algorithms/IntPower.h
// 整数幂与溢出检测
#ifndef ASL_ALGORITHMS_INTPOWER_H
#define ASL_ALGORITHMS_INTPOWER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>整数幂与溢出检测工具。</summary>
    class IntPower final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IntPower() = delete;
        /// <summary>计算整数幂并检测 Int64 正值上限溢出。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">非负指数。</param>
        /// <param name="result">输出幂结果。</param>
        /// <returns>未溢出返回 true；溢出返回 false 且不修改 result。</returns>
        [[nodiscard]] static bool Pow(Int64 base, UInt32 exponent, Int64& result)
        {
            const UInt64 limit = static_cast<UInt64>(0x7FFFFFFFFFFFFFFFll);
            UInt64 factor = Magnitude(base);
            UInt64 acc = 1;
            UInt32 e = exponent;
            while (e > 0)
            {
                if ((e & 1u) != 0)
                {
                    if (factor != 0 && acc > limit / factor) { return false; }
                    acc *= factor;
                }
                e >>= 1;
                if (e > 0)
                {
                    if (factor > 1 && factor > limit / factor) { return false; }
                    factor = factor * factor;
                }
            }
            const bool negative = base < 0 && (exponent & 1u) != 0;
            result = negative ? -static_cast<Int64>(acc) : static_cast<Int64>(acc);
            return true;
        }
    private:
        /// <summary>把有符号整数转成幅度，正确处理最小值。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>无符号幅度。</returns>
        [[nodiscard]] static UInt64 Magnitude(Int64 value) noexcept
        {
            return value < 0 ? static_cast<UInt64>(-(value + 1)) + 1u
                             : static_cast<UInt64>(value);
        }
    };
}
#endif  // ASL_ALGORITHMS_INTPOWER_H
