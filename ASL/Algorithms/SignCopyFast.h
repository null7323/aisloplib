// ASL/Algorithms/SignCopyFast.h
// 按参考符号复制幅值
#ifndef ASL_ALGORITHMS_SIGNCOPYFAST_H
#define ASL_ALGORITHMS_SIGNCOPYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把幅值与符号分开处理：绝对值取自源，符号取自参考数组。</summary>
    /// <remarks>
    /// 相位重建、符号恢复这类场景常常只有幅值和另算的符号，
    /// 这里用一次条件取负就能拼回带符号的值。
    /// 幅值先提升到 64 位，Int32 的最小值取绝对值也不会溢出，
    /// 超过 Int32 最大值时饱和到最大值。参考值为 0 时视为正号。
    /// </remarks>
    class SignCopyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SignCopyFast() = delete;
        /// <summary>按参考符号把源的幅值写入目标。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">幅值来源数组。</param>
        /// <param name="reference">符号参考数组，负值表示取负。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* source,
                              const Int32* reference, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || reference == nullptr)
            {
                return 0;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = source[index];
                const Int64 magnitude = value < 0 ? -value : value;
                const Int64 signedValue = reference[index] < 0 ? -magnitude : magnitude;
                destination[index] = static_cast<Int32>(
                    signedValue > 2147483647LL ? 2147483647LL
                                               : (signedValue < -2147483648LL ? -2147483648LL
                                                                              : signedValue));
            }
            return count;
        }
        /// <summary>统计负值元素个数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>负值个数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType CountNegative(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0) { ++total; }
            }
            return total;
        }
        /// <summary>求最大绝对值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对值；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 AbsMax(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                const UInt64 magnitude = static_cast<UInt64>(value < 0 ? -value : value);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_SIGNCOPYFAST_H
