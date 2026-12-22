// ASL/Algorithms/BilinearSampleFast.h
// 双线性采样
#ifndef ASL_ALGORITHMS_BILINEARSAMPLEFAST_H
#define ASL_ALGORITHMS_BILINEARSAMPLEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在二维浮点图上做双线性插值取样。</summary>
    /// <remarks>
    /// 坐标先钳位到 [0, width - 1] / [0, height - 1]，所以越界取样等价于取边缘像素，
    /// 不会读越界内存。定点版本把坐标理解为 16.16 格式，便于整型内核复用同一套逻辑。
    /// </remarks>
    class BilinearSampleFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BilinearSampleFast() = delete;
        /// <summary>浮点坐标双线性取样。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="x">列坐标，可为小数，越界时钳位。</param>
        /// <param name="y">行坐标，可为小数，越界时钳位。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] static Float32 Sample(const Float32* values, SizeType width,
                                            SizeType height, Float32 x, Float32 y) noexcept
        {
            if (values == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Float64 limitX = static_cast<Float64>(width) - 1.0;
            const Float64 limitY = static_cast<Float64>(height) - 1.0;
            const Float64 px = x < 0.0f ? 0.0 : (static_cast<Float64>(x) > limitX ? limitX
                                                                                 : x);
            const Float64 py = y < 0.0f ? 0.0 : (static_cast<Float64>(y) > limitY ? limitY
                                                                                 : y);
            const SizeType lowX = static_cast<SizeType>(px);
            const SizeType lowY = static_cast<SizeType>(py);
            const SizeType highX = lowX + 1 < width ? lowX + 1 : lowX;
            const SizeType highY = lowY + 1 < height ? lowY + 1 : lowY;
            const Float64 fracX = px - static_cast<Float64>(lowX);
            const Float64 fracY = py - static_cast<Float64>(lowY);
            const Float64 topLeft = values[lowY * width + lowX];
            const Float64 topRight = values[lowY * width + highX];
            const Float64 bottomLeft = values[highY * width + lowX];
            const Float64 bottomRight = values[highY * width + highX];
            const Float64 top = topLeft + (topRight - topLeft) * fracX;
            const Float64 bottom = bottomLeft + (bottomRight - bottomLeft) * fracX;
            return static_cast<Float32>(top + (bottom - top) * fracY);
        }
        /// <summary>16.16 定点坐标双线性取样。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="xFixed">列坐标，16.16 定点。</param>
        /// <param name="yFixed">行坐标，16.16 定点。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] static Float32 SampleFp(const Float32* values, SizeType width,
                                              SizeType height, Int32 xFixed,
                                              Int32 yFixed) noexcept
        {
            const Float32 x = static_cast<Float32>(static_cast<Float64>(xFixed) / 65536.0);
            const Float32 y = static_cast<Float32>(static_cast<Float64>(yFixed) / 65536.0);
            return Sample(values, width, height, x, y);
        }
        /// <summary>把小数部分拆成两个插值权重。</summary>
        /// <param name="fraction">小数部分，先钳位到 0..1。</param>
        /// <param name="weightLow">输出低端权重。</param>
        /// <param name="weightHigh">输出高端权重。</param>
        static void Weights(Float32 fraction, Float32& weightLow, Float32& weightHigh) noexcept
        {
            const Float64 clamped = fraction < 0.0f ? 0.0 : (fraction > 1.0f ? 1.0 : fraction);
            weightLow = static_cast<Float32>(1.0 - clamped);
            weightHigh = static_cast<Float32>(clamped);
        }
    };
}
#endif  // ASL_ALGORITHMS_BILINEARSAMPLEFAST_H
