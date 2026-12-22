// ASL/Algorithms/BezierEvalFast.h
// 贝塞尔曲线求值
#ifndef ASL_ALGORITHMS_BEZIEREVALFAST_H
#define ASL_ALGORITHMS_BEZIEREVALFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>一维二次 / 三次贝塞尔曲线求值与切线。</summary>
    /// <remarks>
    /// 直接按伯恩斯坦多项式展开而不是走 de Casteljau 递归，常数项只有几个乘加；
    /// t 落在 [0, 1] 之外同样可用，因此也可以做曲线外推。
    /// </remarks>
    class BezierEvalFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BezierEvalFast() = delete;
        /// <summary>二次贝塞尔求值。</summary>
        /// <param name="p0">起点控制值。</param>
        /// <param name="p1">中间控制值。</param>
        /// <param name="p2">终点控制值。</param>
        /// <param name="t">参数。</param>
        /// <returns>曲线在 t 处的取值。</returns>
        [[nodiscard]] static Float32 Quadratic(Float32 p0, Float32 p1, Float32 p2,
                                               Float32 t) noexcept
        {
            const Float32 inverse = 1.0f - t;
            return inverse * inverse * p0 + 2.0f * inverse * t * p1 + t * t * p2;
        }
        /// <summary>三次贝塞尔求值。</summary>
        /// <param name="p0">起点控制值。</param>
        /// <param name="p1">第一控制值。</param>
        /// <param name="p2">第二控制值。</param>
        /// <param name="p3">终点控制值。</param>
        /// <param name="t">参数。</param>
        /// <returns>曲线在 t 处的取值。</returns>
        [[nodiscard]] static Float32 Cubic(Float32 p0, Float32 p1, Float32 p2, Float32 p3,
                                           Float32 t) noexcept
        {
            const Float32 inverse = 1.0f - t;
            const Float32 inverseSquared = inverse * inverse;
            return inverseSquared * inverse * p0 + 3.0f * inverseSquared * t * p1 +
                   3.0f * inverse * t * t * p2 + t * t * t * p3;
        }
        /// <summary>三次贝塞尔的导数（切线斜率）。</summary>
        /// <param name="p0">起点控制值。</param>
        /// <param name="p1">第一控制值。</param>
        /// <param name="p2">第二控制值。</param>
        /// <param name="p3">终点控制值。</param>
        /// <param name="t">参数。</param>
        /// <returns>曲线在 t 处的导数。</returns>
        [[nodiscard]] static Float32 TangentCubic(Float32 p0, Float32 p1, Float32 p2, Float32 p3,
                                                  Float32 t) noexcept
        {
            const Float32 inverse = 1.0f - t;
            return 3.0f * inverse * inverse * (p1 - p0) + 6.0f * inverse * t * (p2 - p1) +
                   3.0f * t * t * (p3 - p2);
        }
    };
}
#endif  // ASL_ALGORITHMS_BEZIEREVALFAST_H
