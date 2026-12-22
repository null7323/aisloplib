// ASL/Algorithms/ModPow2Fast.h
// 2 的幂取模与判定
#ifndef ASL_ALGORITHMS_MODPOW2FAST_H
#define ASL_ALGORITHMS_MODPOW2FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>针对 2 的幂除数的取模与掩码运算。</summary>
    /// <remarks>
    /// 2 的幂取模可以用按位与替代除法，这是环形缓冲下标运算的标准做法；
    /// 除数不是 2 的幂时自动退回取模，保证语义始终是数学取模而不是清零。
    /// 掩码版本把 divisor - 1 提前算好，适合在循环外求一次、
    /// 循环内反复与下标相与；非 2 的幂返回 0 以便调用方识别不可优化的场景。
    /// 全部函数都是纯计算，不读写全局状态，因此在多线程里可以直接共享。
    /// 除数固定为 1 时结果恒为 0，这条边界由 Mask 返回 0 的规则自然覆盖；
    /// 调用方若已确定 divisor 是 2 的幂，可绕过 Mod 直接使用 Mask 的结果。
    /// </remarks>
    class ModPow2Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModPow2Fast() = delete;
        /// <summary>对 2 的幂除数取模。</summary>
        /// <param name="value">被除数。</param>
        /// <param name="divisor">除数，为 0 时返回 0。</param>
        /// <returns>余数，取值小于 divisor。</returns>
        [[nodiscard]] static SizeType Mod(SizeType value, SizeType divisor) noexcept
        {
            if (divisor == 0) { return 0; }
            if ((divisor & (divisor - 1)) == 0) { return value & (divisor - 1); }
            return value % divisor;
        }
        /// <summary>判断除数是否为 2 的幂。</summary>
        /// <param name="divisor">待判断的除数。</param>
        /// <returns>是 2 的幂返回 true；0 不算。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(SizeType divisor) noexcept
        {
            return divisor != 0 && (divisor & (divisor - 1)) == 0;
        }
        /// <summary>求 2 的幂除数的掩码。</summary>
        /// <param name="divisor">2 的幂除数。</param>
        /// <returns>divisor - 1；divisor 为 0 或非 2 的幂时返回 0。</returns>
        [[nodiscard]] static SizeType Mask(SizeType divisor) noexcept
        {
            if (!IsPowerOfTwo(divisor)) { return 0; }
            return divisor - 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_MODPOW2FAST_H
