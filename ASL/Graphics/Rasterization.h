#pragma once

// ============================================================================
//  ASL/Graphics/Rasterization.h
//  光栅化三件套：Floyd-Steinberg 抖动 / 调色板最近色 / Bresenham 直线 / 中点圆
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Graphics/ 有画布与位图，但缺"把连续信号落到像素格"的基础算法：
//  抖动（低色深下的视觉补偿）、调色板量化（GIF/索引色）、Bresenham 直线、
//  中点圆。这些算法的正确性全在"整数误差累积"的细节上，适合逐点对拍。
//
//  实现要点
//  * 抖动（1D 简化版）：把量化误差全部传给下一像素；
//  * 最近色：欧氏距离平方最小；
//  * Bresenham：整数误差项 err = dx + dy（dy 取负）；
//  * 中点圆：八分之一圆弧 + 八向对称。
//
//  边界
//  --------------------------------------------------------------------------
//  像素值 0..255；调色板为扁平的 RGB 三元组数组。
// ============================================================================

#include "../Core/Types.h"

#include "ColorScience.h"

#include <vector>

namespace ASL::Graphics
{
    /// <summary>光栅化算法集。</summary>
    class Rasterization final
    {
    public:
        /// <summary>构造 <c>Rasterization</c>：按参数初始化实例。</summary>
        Rasterization() = delete;

        /// <summary>1D Floyd-Steinberg 抖动（2 级量化）。</summary>
        /// <param name="input">输入灰度。</param>
        /// <param name="count">像素数。</param>
        /// <param name="output">输出数组（容量 >= count）。</param>
        static void Dither1D(const UInt8* input, SizeType count, UInt8* output) noexcept
        {
            double error = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double want = static_cast<double>(input[i]) + error;
                const double quantized = (want >= 127.5) ? 255.0 : 0.0;
                output[i] = static_cast<UInt8>(quantized);
                error = want - quantized;
            }
        }

        /// <summary>调色板最近色（欧氏距离平方）。</summary>
        /// <param name="color">目标色。</param>
        /// <param name="palette">扁平 RGB 三元组。</param>
        /// <param name="paletteSize">颜色数。</param>
        /// <returns>最近色下标；空调色板返回 0。</returns>
        [[nodiscard]] static SizeType NearestPaletteIndex(RgbColor color, const UInt8* palette,
                                                          SizeType paletteSize) noexcept
        {
            if (palette == nullptr || paletteSize == 0) { return 0; }
            SizeType best = 0;
            Int64 bestDistance = -1;
            for (SizeType i = 0; i < paletteSize; ++i)
            {
                const Int64 dr = static_cast<Int64>(color.R) - palette[i * 3];
                const Int64 dg = static_cast<Int64>(color.G) - palette[i * 3 + 1];
                const Int64 db = static_cast<Int64>(color.B) - palette[i * 3 + 2];
                const Int64 distance = dr * dr + dg * dg + db * db;
                if (bestDistance < 0 || distance < bestDistance)
                {
                    bestDistance = distance;
                    best = i;
                }
            }
            return best;
        }

        /// <summary>Bresenham 直线（含两端点）。</summary>
        /// <param name="x0">起点 x。</param>
        /// <param name="y0">起点 y。</param>
        /// <param name="x1">终点 x。</param>
        /// <param name="y1">终点 y。</param>
        /// <param name="output">输出点对（x,y 交替）。</param>
        /// <param name="capacity">输出容量（点数）。</param>
        /// <returns>写入点数。</returns>
        static SizeType BresenhamLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1,
                                      Int32* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            const Int32 dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
            const Int32 dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
            const Int32 stepX = (x0 < x1) ? 1 : -1;
            const Int32 stepY = (y0 < y1) ? 1 : -1;
            Int32 error = dx + dy;
            Int32 x = x0;
            Int32 y = y0;
            SizeType count = 0;
            while (count < capacity)
            {
                output[count * 2] = x;
                output[count * 2 + 1] = y;
                ++count;
                if (x == x1 && y == y1) { break; }
                const Int32 doubled = 2 * error;
                if (doubled >= dy)
                {
                    error += dy;
                    x += stepX;
                }
                if (doubled <= dx)
                {
                    error += dx;
                    y += stepY;
                }
            }
            return count;
        }

        /// <summary>中点圆（八向对称去重）。</summary>
        /// <param name="centerX">圆心 x。</param>
        /// <param name="centerY">圆心 y。</param>
        /// <param name="radius">半径。</param>
        /// <param name="output">输出点对。</param>
        /// <param name="capacity">输出容量（点数）。</param>
        /// <returns>写入点数（可能少于理论 8*半径）。</returns>
        static SizeType MidpointCircle(Int32 centerX, Int32 centerY, Int32 radius,
                                       Int32* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0 || radius < 0) { return 0; }
            SizeType count = 0;
            auto emitPoint = [&](Int32 x, Int32 y)
            {
                const Int32 px = centerX + x;
                const Int32 py = centerY + y;
                // 去重（同一坐标只写一次）
                for (SizeType i = 0; i < count; ++i)
                {
                    if (output[i * 2] == px && output[i * 2 + 1] == py) { return; }
                }
                if (count < capacity)
                {
                    output[count * 2] = px;
                    output[count * 2 + 1] = py;
                    ++count;
                }
            };
            Int32 x = radius;
            Int32 y = 0;
            Int32 error = 1 - radius;
            while (x >= y)
            {
                emitPoint(x, y);
                emitPoint(y, x);
                emitPoint(-x, y);
                emitPoint(-y, x);
                emitPoint(x, -y);
                emitPoint(y, -x);
                emitPoint(-x, -y);
                emitPoint(-y, -x);
                ++y;
                if (error < 0)
                {
                    error += 2 * y + 1;
                }
                else
                {
                    --x;
                    error += 2 * (y - x) + 1;
                }
            }
            return count;
        }
    };
}  // namespace ASL::Graphics
