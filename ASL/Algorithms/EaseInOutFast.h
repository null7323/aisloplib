// ASL/Algorithms/EaseInOutFast.h
// 缓动函数
#ifndef ASL_ALGORITHMS_EASEINOUTFAST_H
#define ASL_ALGORITHMS_EASEINOUTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>两端平滑的缓动曲线。</summary>
    /// <remarks>
    /// 输入参数统一夹到 [0, 1]，因此越界的动画进度也不会产生跳变；
    /// EaseOutBack 在结尾故意冲过 1 再回弹，过冲量由固定系数 1.70158 控制。
    /// </remarks>
    class EaseInOutFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EaseInOutFast() = delete;
        /// <summary>二次缓入缓出。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>缓动后的进度，输入越界时按边界处理。</returns>
        [[nodiscard]] static Float32 EaseInOutQuad(Float32 t) noexcept
        {
            const Float32 value = Clamp(t);
            if (value < 0.5f) { return 2.0f * value * value; }
            const Float32 inverse = 1.0f - value;
            return 1.0f - 2.0f * inverse * inverse;
        }
        /// <summary>三次缓入缓出。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>缓动后的进度，输入越界时按边界处理。</returns>
        [[nodiscard]] static Float32 EaseInOutCubic(Float32 t) noexcept
        {
            const Float32 value = Clamp(t);
            if (value < 0.5f) { return 4.0f * value * value * value; }
            const Float32 shifted = 2.0f * value - 2.0f;
            return 1.0f + 0.5f * shifted * shifted * shifted;
        }
        /// <summary>回弹式缓出。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>缓动后的进度，结尾处会短暂超过 1。</returns>
        [[nodiscard]] static Float32 EaseOutBack(Float32 t) noexcept
        {
            const Float32 value = Clamp(t);
            const Float32 shifted = value - 1.0f;
            const Float32 shiftedSquared = shifted * shifted;
            return 1.0f + Overshoot * shiftedSquared * shifted +
                   Back * shiftedSquared;
        }
    private:
        /// <summary>回弹系数。</summary>
        static constexpr Float32 Back = 1.70158f;
        /// <summary>回弹系数的三次项系数。</summary>
        static constexpr Float32 Overshoot = 2.70158f;
        /// <summary>把进度夹到 [0, 1]。</summary>
        /// <param name="t">归一化进度。</param>
        /// <returns>夹取后的进度。</returns>
        [[nodiscard]] static Float32 Clamp(Float32 t) noexcept
        {
            if (!(t > 0.0f)) { return 0.0f; }
            if (t > 1.0f) { return 1.0f; }
            return t;
        }
    };
}
#endif  // ASL_ALGORITHMS_EASEINOUTFAST_H
