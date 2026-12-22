// ASL/Algorithms/SobelMagnitudeFast.h
// Sobel 梯度幅值
#ifndef ASL_ALGORITHMS_SOBELMAGNITUDEFAST_H
#define ASL_ALGORITHMS_SOBELMAGNITUDEFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>用 Sobel 核求灰度图的梯度幅值（采样坐标一律钳位，无需补边）。</summary>
    class SobelMagnitudeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SobelMagnitudeFast() = delete;
        /// <summary>单个像素的梯度幅值。</summary>
        /// <param name="image">灰度图，按行优先存放。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <param name="x">像素列下标，越界时钳位。</param>
        /// <param name="y">像素行下标，越界时钳位。</param>
        /// <returns>梯度幅值。</returns>
        static Float32 MagnitudeAt(const Float32* image, SizeType width, SizeType height,
                                   SizeType x, SizeType y) noexcept
        {
            if (image == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Int64 cx = static_cast<Int64>(x < width ? x : width - 1);
            const Int64 cy = static_cast<Int64>(y < height ? y : height - 1);
            const Float64 topLeft = Fetch(image, width, height, cx - 1, cy - 1);
            const Float64 topCenter = Fetch(image, width, height, cx, cy - 1);
            const Float64 topRight = Fetch(image, width, height, cx + 1, cy - 1);
            const Float64 midLeft = Fetch(image, width, height, cx - 1, cy);
            const Float64 midRight = Fetch(image, width, height, cx + 1, cy);
            const Float64 bottomLeft = Fetch(image, width, height, cx - 1, cy + 1);
            const Float64 bottomCenter = Fetch(image, width, height, cx, cy + 1);
            const Float64 bottomRight = Fetch(image, width, height, cx + 1, cy + 1);
            const Float64 gradientX = topRight + 2.0 * midRight + bottomRight -
                                      (topLeft + 2.0 * midLeft + bottomLeft);
            const Float64 gradientY = bottomLeft + 2.0 * bottomCenter + bottomRight -
                                      (topLeft + 2.0 * topCenter + topRight);
            return static_cast<Float32>(std::sqrt(gradientX * gradientX + gradientY * gradientY));
        }
        /// <summary>整行的梯度幅值。</summary>
        /// <param name="destination">目标数组，长度不小于 width。</param>
        /// <param name="image">灰度图，按行优先存放。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <param name="y">行下标，越界时钳位。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType MagnitudeRow(Float32* destination, const Float32* image, SizeType width,
                                     SizeType height, SizeType y) noexcept
        {
            if (destination == nullptr || image == nullptr || width == 0) { return 0; }
            for (SizeType column = 0; column < width; ++column)
            {
                destination[column] = MagnitudeAt(image, width, height, column, y);
            }
            return width;
        }
        /// <summary>全图最大梯度幅值。</summary>
        /// <param name="image">灰度图，按行优先存放。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <returns>最大幅值。</returns>
        [[nodiscard]] static Float32 MaxMagnitude(const Float32* image, SizeType width,
                                                  SizeType height) noexcept
        {
            if (image == nullptr || width == 0 || height == 0) { return 0.0f; }
            Float32 largest = 0.0f;
            for (SizeType row = 0; row < height; ++row)
            {
                for (SizeType column = 0; column < width; ++column)
                {
                    const Float32 magnitude = MagnitudeAt(image, width, height, column, row);
                    if (magnitude > largest) { largest = magnitude; }
                }
            }
            return largest;
        }
    private:
        /// <summary>取钳位坐标处的像素值。</summary>
        static Float64 Fetch(const Float32* image, SizeType width, SizeType height, Int64 x,
                             Int64 y) noexcept
        {
            const Int64 lastX = static_cast<Int64>(width) - 1;
            const Int64 lastY = static_cast<Int64>(height) - 1;
            const Int64 column = x < 0 ? 0 : (x > lastX ? lastX : x);
            const Int64 row = y < 0 ? 0 : (y > lastY ? lastY : y);
            return static_cast<Float64>(image[row * static_cast<Int64>(width) + column]);
        }
    };
}
#endif  // ASL_ALGORITHMS_SOBELMAGNITUDEFAST_H
