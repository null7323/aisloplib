// ASL/Algorithms/NearestSampleFast.h
// 最近邻采样与最近下标
#ifndef ASL_ALGORITHMS_NEARESTSAMPLEFAST_H
#define ASL_ALGORITHMS_NEARESTSAMPLEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>最近邻取样。</summary>
    /// <remarks>
    /// 坐标四舍五入到最近像素后才钳位，因此 0.5 会向上进位到下一个像素；
    /// 负坐标一律落到 0，超过末端的坐标落到末端，不做环绕。
    /// </remarks>
    class NearestSampleFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NearestSampleFast() = delete;
        /// <summary>把浮点坐标换算成最近的下标。</summary>
        /// <param name="coordinate">坐标，可为负数或超出范围。</param>
        /// <param name="extent">该维度的元素个数。</param>
        /// <returns>钳位后的最近下标；extent 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType IndexFor(Float32 coordinate, SizeType extent) noexcept
        {
            if (extent == 0) { return 0; }
            if (!(coordinate > 0.0f)) { return 0; }
            const Float64 limit = static_cast<Float64>(extent) - 1.0;
            const Float64 rounded = static_cast<Float64>(coordinate) + 0.5;
            if (rounded >= limit) { return extent - 1; }
            return static_cast<SizeType>(rounded);
        }
        /// <summary>浮点坐标最近邻取样。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="x">列坐标。</param>
        /// <param name="y">行坐标。</param>
        /// <returns>取到的像素值。</returns>
        [[nodiscard]] static Float32 Sample(const Float32* values, SizeType width,
                                            SizeType height, Float32 x, Float32 y) noexcept
        {
            if (values == nullptr || width == 0 || height == 0) { return 0.0f; }
            const SizeType column = IndexFor(x, width);
            const SizeType row = IndexFor(y, height);
            return values[row * width + column];
        }
        /// <summary>整数坐标最近邻取样（直接钳位）。</summary>
        /// <param name="values">二维数据，按行优先存放。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="x">列下标。</param>
        /// <param name="y">行下标。</param>
        /// <returns>取到的像素值。</returns>
        [[nodiscard]] static Float32 SampleClamped(const Float32* values, SizeType width,
                                                   SizeType height, Int32 x,
                                                   Int32 y) noexcept
        {
            if (values == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Int64 lastX = static_cast<Int64>(width) - 1;
            const Int64 lastY = static_cast<Int64>(height) - 1;
            const Int64 column = x < 0 ? 0 : (static_cast<Int64>(x) > lastX ? lastX : x);
            const Int64 row = y < 0 ? 0 : (static_cast<Int64>(y) > lastY ? lastY : y);
            return values[row * static_cast<Int64>(width) + column];
        }
    };
}
#endif  // ASL_ALGORITHMS_NEARESTSAMPLEFAST_H
