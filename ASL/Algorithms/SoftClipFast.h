// ASL/Algorithms/SoftClipFast.h
// 软限幅
#ifndef ASL_ALGORITHMS_SOFTCLIPFAST_H
#define ASL_ALGORITHMS_SOFTCLIPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用平滑曲线把超量程样本压回 ±1。</summary>
    /// <remarks>
    /// 两个近似都满足奇对称、过原点、在 0 处斜率恒为 1，因此小信号不会被改变；
    /// TanhApprox 是有理近似，永远到不了 ±1；Cubic 在 ±1 处斜率为 0 后保持常数，
    /// 因此超过 1 的输入输出严格饱和在 2/3。
    /// </remarks>
    class SoftClipFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SoftClipFast() = delete;
        /// <summary>tanh 的有理近似 x / (1 + |x|)。</summary>
        /// <param name="value">输入样本。</param>
        /// <returns>限幅结果，取值范围 (-1, 1)。</returns>
        [[nodiscard]] static Float32 TanhApprox(Float32 value) noexcept
        {
            const Float64 magnitude = value < 0.0f ? -static_cast<Float64>(value) : value;
            return static_cast<Float32>(static_cast<Float64>(value) / (1.0 + magnitude));
        }
        /// <summary>三次软限幅 x - x^3 / 3。</summary>
        /// <param name="value">输入样本。</param>
        /// <returns>限幅结果，超过 ±1 时饱和在 ±2/3。</returns>
        [[nodiscard]] static Float32 Cubic(Float32 value) noexcept
        {
            const Float64 magnitude = value < 0.0f ? -static_cast<Float64>(value) : value;
            if (magnitude >= 1.0) { return value < 0.0f ? -0.6666666666666666f
                                                        : 0.6666666666666666f; }
            return static_cast<Float32>(static_cast<Float64>(value) -
                                        static_cast<Float64>(value) * magnitude * magnitude / 3.0);
        }
        /// <summary>对整段样本做增益加软限幅。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="drive">前置增益，1 表示不放大。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              Float32 drive) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = TanhApprox(source[index] * drive);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_SOFTCLIPFAST_H
