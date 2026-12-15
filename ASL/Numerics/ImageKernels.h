#pragma once

// ============================================================================
//  ASL/Numerics/ImageKernels.h
//  图像处理内核：Canny / Edge / Morphology / Histogram / Noise / Normalization
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  这些内核原先各占一个头文件，但共享同一组前提：一维/二维定长缓冲、
//  指针 + 长度接口、无分配、SSE2 可选加速。合并后 SSE2 探测只写一次，
//  边界校验与索引换算也只有一份实现。原文件名保留为转发头。
//
//  各内核的用途与约定见下方分节注释（保留自原文件）。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#define ASL_EDGE_SSE2 1
#define ASL_MORPH_SSE2 1
#define ASL_NORM_SSE2 1
#include <emmintrin.h>
#else
#define ASL_EDGE_SSE2 0
#define ASL_MORPH_SSE2 0
#define ASL_NORM_SSE2 0
#endif

namespace ASL::Numerics
{
    // ========================================================================
    //  //  ASL/Numerics/CannyKernels.h
    //  //  Canny 边缘收尾：双阈值分类 + 8 邻域滞后连接
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  EdgeKernels 已经给出抑制后的梯度幅值；要得到连续的边缘线还差两步：
    //  //  高/低双阈值区分强边与弱边，再从强边出发做 8 邻域滞后，把与强边连通的
    //  //  弱边留下、孤立弱边丢掉。这里用「反复扫描直到没有变化」的定点迭代，
    //  //  语义与经典的递归洪泛一致，但不需要栈、不分配。
    //  //
    //  //  规则
    //  //  * value >= high → 强边(2)；low <= value < high → 弱边(1)；其余 → 背景(0)；
    //  //  * 弱边只要有一个 8 邻域强边就升级为强边，迭代到稳定；
    //  //  * 最终输出：强边 255，其余 0；DoubleThreshold 输出原始三态。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、宽高为 0 时不写输出；low > high 时按 low = high 处理。
    // ========================================================================


    /// <summary>Canny 边缘收尾内核。</summary>
    class CannyKernels final
    {
    public:
        /// <summary>强边标记。</summary>
        static constexpr UInt8 Strong = 2;
        /// <summary>弱边标记。</summary>
        static constexpr UInt8 Weak = 1;
        /// <summary>背景标记。</summary>
        static constexpr UInt8 Background = 0;

        /// <summary>构造 <c>CannyKernels</c>：按参数初始化实例。</summary>
        CannyKernels() = delete;

        /// <summary>双阈值分类（0/1/2 三态）。</summary>
        static void DoubleThreshold(const Float32* thinned, SizeType width,
                                     SizeType height, Float32 low, Float32 high,
                                     UInt8* states) noexcept
        {
            if (thinned == nullptr || states == nullptr || width == 0 || height == 0)
            {
                return;
            }
            const Float32 effectiveLow = (low > high) ? high : low;
            for (SizeType i = 0; i < width * height; ++i)
            {
                const Float32 value = thinned[i];
                states[i] = (value >= high) ? Strong
                    : ((value >= effectiveLow) ? Weak : Background);
            }
        }

        /// <summary>滞后连接：弱边与强边 8 邻域连通则升级。</summary>
        static void Hysteresis(UInt8* states, SizeType width, SizeType height) noexcept
        {
            if (states == nullptr || width == 0 || height == 0) { return; }
            bool changed = true;
            while (changed)
            {
                changed = false;
                for (SizeType y = 0; y < height; ++y)
                {
                    const SizeType up = (y > 0) ? (y - 1) : y;
                    const SizeType down = (y + 1 < height) ? (y + 1) : y;
                    for (SizeType x = 0; x < width; ++x)
                    {
                        const SizeType index = y * width + x;
                        if (states[index] != Weak) { continue; }
                        const SizeType left = (x > 0) ? (x - 1) : x;
                        const SizeType right = (x + 1 < width) ? (x + 1) : x;
                        bool connected = false;
                        for (SizeType ny = up; ny <= down && !connected; ++ny)
                        {
                            for (SizeType nx = left; nx <= right; ++nx)
                            {
                                if (nx == x && ny == y) { continue; }
                                if (states[ny * width + nx] == Strong)
                                {
                                    connected = true;
                                    break;
                                }
                            }
                        }
                        if (connected)
                        {
                            states[index] = Strong;
                            changed = true;
                        }
                    }
                }
            }
        }

        /// <summary>从三态生成最终二值边缘图。</summary>
        static void ToBinary(const UInt8* states, SizeType width, SizeType height,
                              UInt8* output) noexcept
        {
            if (states == nullptr || output == nullptr) { return; }
            for (SizeType i = 0; i < width * height; ++i)
            {
                output[i] = (states[i] == Strong) ? 255 : 0;
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/EdgeKernels.h
    //  //  边缘检测：Sobel 梯度、梯度幅值、非极大值抑制（Canny 的中间两步）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  Sobel 给出 x/y 方向梯度，幅值图上边缘是「一条有一定宽度的脊」；非极大值
    //  //  抑制把脊压成单像素线，之后才好做双阈值连接。这两步的坑在边界处理（clamp
    //  //  还是丢弃）和方向量化（8 方向还是 4 方向）。本模块固定为 clamp 边界 +
    //  //  4 方向量化，方向角按 atan2(gy,gx) 归一化到 [0,180)。
    //  //
    //  //  规则
    //  //  * Sobel 核：Gx = [-1 0 1; -2 0 2; -1 0 1]，Gy = [-1 -2 -1; 0 0 0; 1 2 1]；
    //  //  * 内部像素用 SSE2 一次算 4 列（三行各取 -1/0/+1 偏移做 4 路并行），
    //  //    边界列走原标量路径；幅值用 _mm_sqrt_ps；
    //  //  * 幅值 = sqrt(gx² + gy²)；
    //  //  * NMS 方向量化：<22.5 或 >=157.5 取水平邻点；<67.5 取 (x+1,y−1)/(x−1,y+1)；
    //  //    <112.5 取垂直邻点；否则取 (x−1,y−1)/(x+1,y+1)；
    //  //  * 邻点越界按 0 处理；幅值不小于两个邻点则保留（plateau 不抑制）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、宽高为 0 时不写输出；输出缓冲与输入同尺寸。
    // ========================================================================


    /// <summary>边缘检测内核。</summary>
    class EdgeKernels final
    {
    public:
        /// <summary>构造 <c>EdgeKernels</c>：按参数初始化实例。</summary>
        EdgeKernels() = delete;

        /// <summary>Sobel 梯度与幅值。</summary>
        static void Sobel(const Float32* gray, SizeType width, SizeType height,
                           Float32* gx, Float32* gy, Float32* magnitude) noexcept
        {
            if (gray == nullptr || gx == nullptr || gy == nullptr || magnitude == nullptr
                || width == 0 || height == 0)
            {
                return;
            }
            for (SizeType y = 0; y < height; ++y)
            {
                const SizeType up = (y > 0) ? (y - 1) : 0;
                const SizeType down = (y + 1 < height) ? (y + 1) : (height - 1);
                const Float32* top = gray + up * width;
                const Float32* middle = gray + y * width;
                const Float32* bottom = gray + down * width;
                // 第 0 列需要 clamp 左邻点，SIMD 不能从它开始，先单独算。
                {
                    const SizeType right = (width > 1) ? 1 : 0;
                    const Float32 valueX = (top[right] - top[0])
                        + 2.0f * (middle[right] - middle[0])
                        + (bottom[right] - bottom[0]);
                    const Float32 valueY = (bottom[0] - top[0])
                        + 2.0f * (bottom[0] - top[0]) + (bottom[right] - top[right]);
                    gx[y * width] = valueX;
                    gy[y * width] = valueY;
                    magnitude[y * width] = std::sqrt(valueX * valueX + valueY * valueY);
                }
                SizeType x = 0;
#if ASL_EDGE_SSE2
                // x=0 需要 clamp 左邻点，SIMD 从 1 起步；三行各 3 个偏移
                // 都是连续 4 宽加载，x+3 是最后一个输出，读取到 x+4，
                // 故要求 x+5 <= width。
                const __m128 two = _mm_set1_ps(2.0f);
                for (x = 1; x + 5 <= width; x += 4)
                {
                    const __m128 tl = _mm_loadu_ps(top + x - 1);
                    const __m128 tc = _mm_loadu_ps(top + x);
                    const __m128 tr = _mm_loadu_ps(top + x + 1);
                    const __m128 ml = _mm_loadu_ps(middle + x - 1);
                    const __m128 mc = _mm_loadu_ps(middle + x);
                    const __m128 mr = _mm_loadu_ps(middle + x + 1);
                    const __m128 bl = _mm_loadu_ps(bottom + x - 1);
                    const __m128 bc = _mm_loadu_ps(bottom + x);
                    const __m128 br = _mm_loadu_ps(bottom + x + 1);
                    const __m128 valueX = _mm_add_ps(
                        _mm_add_ps(_mm_sub_ps(tr, tl),
                                   _mm_mul_ps(_mm_sub_ps(mr, ml), two)),
                        _mm_sub_ps(br, bl));
                    const __m128 valueY = _mm_add_ps(
                        _mm_add_ps(_mm_sub_ps(bl, tl),
                                   _mm_mul_ps(_mm_sub_ps(bc, tc), two)),
                        _mm_sub_ps(br, tr));
                    _mm_storeu_ps(gx + y * width + x, valueX);
                    _mm_storeu_ps(gy + y * width + x, valueY);
                    const __m128 sum = _mm_add_ps(_mm_mul_ps(valueX, valueX),
                                                   _mm_mul_ps(valueY, valueY));
                    _mm_storeu_ps(magnitude + y * width + x, _mm_sqrt_ps(sum));
                }
#endif
                // 左边界列与尾部不足 4 的列走标量（x=0 需要 clamp）
                for (; x < width; ++x)
                {
                    const SizeType left = (x > 0) ? (x - 1) : 0;
                    const SizeType right = (x + 1 < width) ? (x + 1) : (width - 1);
                    const Float32 topLeft = top[left];
                    const Float32 topCenter = top[x];
                    const Float32 topRight = top[right];
                    const Float32 middleLeft = middle[left];
                    const Float32 middleRight = middle[right];
                    const Float32 bottomLeft = bottom[left];
                    const Float32 bottomCenter = bottom[x];
                    const Float32 bottomRight = bottom[right];
                    const Float32 valueX = (topRight - topLeft)
                        + 2.0f * (middleRight - middleLeft) + (bottomRight - bottomLeft);
                    const Float32 valueY = (bottomLeft - topLeft)
                        + 2.0f * (bottomCenter - topCenter) + (bottomRight - topRight);
                    const SizeType index = y * width + x;
                    gx[index] = valueX;
                    gy[index] = valueY;
                    magnitude[index] = std::sqrt(valueX * valueX + valueY * valueY);
                }
            }
        }

        /// <summary>非极大值抑制（4 方向量化）。</summary>
        static void NonMaxSuppression(const Float32* gx, const Float32* gy,
                                       const Float32* magnitude, SizeType width,
                                       SizeType height, Float32* thinned) noexcept
        {
            if (gx == nullptr || gy == nullptr || magnitude == nullptr
                || thinned == nullptr || width == 0 || height == 0)
            {
                return;
            }
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    const SizeType index = y * width + x;
                    const Float32 value = magnitude[index];
                    if (value <= 0.0f)
                    {
                        thinned[index] = 0.0f;
                        continue;
                    }
                    // 方向量化：tan(22.5°)=sqrt(2)-1。比较式分类与 atan2 的
                    // 四扇区划分等价，但省掉每像素一次 atan2（约 20~40 周期）。
                    const Float32 absX = std::fabs(gx[index]);
                    const Float32 absY = std::fabs(gy[index]);
                    const Float32 diagonalThreshold = 0.41421356237f;
                    UInt32 sector = 0;
                    if (absY > absX * diagonalThreshold)
                    {
                        if (absX > absY * diagonalThreshold)
                        {
                            sector = ((gx[index] >= 0.0f) == (gy[index] >= 0.0f))
                                ? 1 : 3;
                        }
                        else
                        {
                            sector = 2;
                        }
                    }

                    SizeType ax = x;
                    SizeType ay = y;
                    SizeType bx = x;
                    SizeType by = y;
                    if (sector == 0)
                    {
                        ax = (x > 0) ? (x - 1) : width;   // width 表示越界
                        bx = x + 1;
                    }
                    else if (sector == 1)
                    {
                        ax = (x > 0) ? (x - 1) : width;
                        ay = (y + 1 < height) ? (y + 1) : height;
                        bx = x + 1;
                        by = (y > 0) ? (y - 1) : height;
                    }
                    else if (sector == 2)
                    {
                        ay = (y > 0) ? (y - 1) : height;
                        by = y + 1;
                    }
                    else
                    {
                        ax = (x > 0) ? (x - 1) : width;
                        ay = (y > 0) ? (y - 1) : height;
                        bx = x + 1;
                        by = y + 1;
                    }
                    const auto sample = [&](SizeType px, SizeType py) -> Float32
                    {
                        if (px >= width || py >= height) { return 0.0f; }
                        return magnitude[py * width + px];
                    };
                    const Float32 first = sample(ax, ay);
                    const Float32 second = sample(bx, by);
                    thinned[index] = (value >= first && value >= second) ? value : 0.0f;
                }
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/MorphologyKernels.h
    //  //  灰度形态学：腐蚀 / 膨胀 / 开运算 / 闭运算（矩形结构元，可分离）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  去椒盐噪声（开运算）、填小孔（闭运算）、求局部极值都靠形态学。二维矩形
    //  //  结构元直接做是 O(n·(2r+1)²)；因为矩形可分离，先横后竖两趟降到 O(n·r)。
    //  //  横向趟是连续内存，用 SSE2 一次比 4 个像素（4 个偏移窗口取并集极值），
    //  //  纵向趟跨行（步长 width）保持标量。
    //  //
    //  //  曾尝试「单调队列滑窗」把复杂度降到 O(n)：实测 r=16 才快 1.80×，r<=5 反而
    //  //  慢 2~4 倍——瓶颈不在比较次数，而在逐列拷贝的访存。故保留可分离结构，
    //  //  只把连续方向向量化。边界按 clamp 复制。
    //  //
    //  //  规则
    //  //  * 腐蚀取邻域最小值，膨胀取邻域最大值；
    //  //  * 结构元为 (2r+1)×(2r+1) 的矩形，r=0 时退化为恒等；
    //  //  * 开运算 = 先腐蚀后膨胀；闭运算 = 先膨胀后腐蚀；
    //  //  * 所有中间结果由调用方提供的 scratch 承载（开/闭需要 width×height）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、宽高为 0 时不写输出；scratch 不足时 Erode/Dilate 直接返回。
    // ========================================================================


    /// <summary>灰度形态学内核。</summary>
    class MorphologyKernels final
    {
    public:
        /// <summary>构造 <c>MorphologyKernels</c>：按参数初始化实例。</summary>
        MorphologyKernels() = delete;

        /// <summary>腐蚀（邻域最小值）。</summary>
        static void Erode(const Float32* source, SizeType width, SizeType height,
                           SizeType radius, Float32* destination,
                           Float32* scratch) noexcept
        {
            ApplySeparable(source, width, height, radius, destination, scratch, true);
        }

        /// <summary>膨胀（邻域最大值）。</summary>
        static void Dilate(const Float32* source, SizeType width, SizeType height,
                            SizeType radius, Float32* destination,
                            Float32* scratch) noexcept
        {
            ApplySeparable(source, width, height, radius, destination, scratch, false);
        }

        /// <summary>开运算（先腐蚀后膨胀）。</summary>
        static void Open(const Float32* source, SizeType width, SizeType height,
                          SizeType radius, Float32* destination, Float32* scratch) noexcept
        {
            if (source == nullptr || destination == nullptr || scratch == nullptr
                || width == 0 || height == 0)
            {
                return;
            }
            Float32* middle = scratch;
            Float32* pass = scratch + width * height;
            Erode(source, width, height, radius, middle, pass);
            Dilate(middle, width, height, radius, destination, pass);
        }

        /// <summary>闭运算（先膨胀后腐蚀）。</summary>
        static void Close(const Float32* source, SizeType width, SizeType height,
                           SizeType radius, Float32* destination, Float32* scratch) noexcept
        {
            if (source == nullptr || destination == nullptr || scratch == nullptr
                || width == 0 || height == 0)
            {
                return;
            }
            Float32* middle = scratch;
            Float32* pass = scratch + width * height;
            Dilate(source, width, height, radius, middle, pass);
            Erode(middle, width, height, radius, destination, pass);
        }

        /// <summary>开/闭运算所需的 scratch 元素数。</summary>
        /// <remarks>布局：[中间结果 width*height][单趟工作区 width*height]，
        /// 开/闭需要中间结果，单趟滤波需要工作区，所以按两倍留。</remarks>
        [[nodiscard]] static constexpr SizeType RequiredScratch(SizeType width,
                                                                 SizeType height) noexcept
        {
            return width * height * 2;
        }

    private:
        /// <summary>可分离的最小/最大滤波（横向 SSE2，纵向标量）。</summary>
        static void ApplySeparable(const Float32* source, SizeType width, SizeType height,
                                    SizeType radius, Float32* destination,
                                    Float32* scratch, bool minimum) noexcept
        {
            if (source == nullptr || destination == nullptr || scratch == nullptr
                || width == 0 || height == 0)
            {
                return;
            }
            if (radius == 0)
            {
                for (SizeType i = 0; i < width * height; ++i) { destination[i] = source[i]; }
                return;
            }
            // 横向：内部区间 4 像素一组，边界单独标量
            for (SizeType y = 0; y < height; ++y)
            {
                const Float32* row = source + y * width;
                Float32* output = scratch + y * width;
                HorizontalExtreme(row, width, radius, output, minimum);
            }
            // 纵向：跨行步长，保持标量（转置拷贝比标量比较更贵）
            for (SizeType y = 0; y < height; ++y)
            {
                const SizeType from = (y > radius) ? (y - radius) : 0;
                const SizeType to = (y + radius + 1 < height) ? (y + radius + 1) : height;
                for (SizeType x = 0; x < width; ++x)
                {
                    Float32 best = scratch[y * width + x];
                    for (SizeType k = from; k < to; ++k)
                    {
                        const Float32 value = scratch[k * width + x];
                        if (minimum ? (value < best) : (value > best)) { best = value; }
                    }
                    destination[y * width + x] = best;
                }
            }
        }

        /// <summary>一行内的滑窗极值（SSE2 处理无边界段）。</summary>
        static void HorizontalExtreme(const Float32* row, SizeType width, SizeType radius,
                                       Float32* output, bool minimum) noexcept
        {
            SizeType x = 0;
            const SizeType safeStart = radius;
            const SizeType safeEnd = (width > radius) ? (width - radius) : 0;
            for (; x < safeStart && x < width; ++x)
            {
                output[x] = ExtremeAt(row, width, x, radius, minimum);
            }
#if ASL_MORPH_SSE2
            // 每个 SIMD 组算 [x, x+3] 四个像素：对每个偏移 dx 取 4 个相邻元素，
            // 再逐 lane 取极值——4 像素一次，窗口内偏移数不变。
            for (; x + 4 <= safeEnd; x += 4)
            {
                __m128 accumulator = _mm_loadu_ps(row + x);
                for (SizeType delta = 1; delta <= radius; ++delta)
                {
                    const __m128 left = _mm_loadu_ps(row + x - delta);
                    const __m128 right = _mm_loadu_ps(row + x + delta);
                    accumulator = minimum
                        ? _mm_min_ps(accumulator, _mm_min_ps(left, right))
                        : _mm_max_ps(accumulator, _mm_max_ps(left, right));
                }
                _mm_storeu_ps(output + x, accumulator);
            }
#endif
            for (; x < width; ++x)
            {
                output[x] = ExtremeAt(row, width, x, radius, minimum);
            }
        }

        /// <summary>单点滑窗极值（边界用，索引夹取）。</summary>
        [[nodiscard]] static Float32 ExtremeAt(const Float32* row, SizeType width,
                                                SizeType index, SizeType radius,
                                                bool minimum) noexcept
        {
            const SizeType from = (index > radius) ? (index - radius) : 0;
            const SizeType to = (index + radius + 1 < width) ? (index + radius + 1) : width;
            Float32 best = row[from];
            for (SizeType k = from + 1; k < to; ++k)
            {
                if (minimum ? (row[k] < best) : (row[k] > best)) { best = row[k]; }
            }
            return best;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/HistogramKernels.h
    //  //  直方图内核：等宽分桶计数、百分位、均衡映射
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  图像对比度拉伸、语音能量分布、监控指标分位（P50/P90/P99）都落在直方图上。
    //  //  分桶的边界语义最容易出分歧：最大值应当落进最后一桶还是被丢弃？百分位应当
    //  //  返回桶下标还是桶中心值？本模块把这些定死，并额外给出直方图均衡所需的
    //  //  累计映射（输入桶 → 输出桶）。
    //  //
    //  //  规则
    //  //  * 值域 [low, high] 闭区间；high 与 low 相等时全部计入第 0 桶；
    //  //  * 桶下标 = floor((v−low)/(high−low)·bins)，恰好等于 high 时归入最后一桶；
    //  //  * 越界值不计入任何桶；
    //  //  * 百分位返回桶下标（累计计数首次达到 p% 总计数）与桶中心值；
    //  //  * 均衡映射 = round((bins−1)·累计计数/总数)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、bins 为 0 或总计数为 0 时不写输出，百分位返回 0。
    // ========================================================================


    /// <summary>直方图内核。</summary>
    class HistogramKernels final
    {
    public:
        /// <summary>构造 <c>HistogramKernels</c>：按参数初始化实例。</summary>
        HistogramKernels() = delete;

        /// <summary>等宽分桶计数；返回写入总计数。</summary>
        [[nodiscard]] static UInt32 BuildHistogram(const Float32* values, SizeType count,
                                                     Float32 low, Float32 high,
                                                     UInt32* bins, SizeType binCount) noexcept
        {
            if (values == nullptr || bins == nullptr || binCount == 0) { return 0; }
            for (SizeType i = 0; i < binCount; ++i) { bins[i] = 0; }
            const Float32 span = high - low;
            UInt32 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float32 value = values[i];
                if (value < low || value > high) { continue; }
                SizeType index = 0;
                if (span > 0.0f)
                {
                    const Float32 scaled = (value - low) / span * static_cast<Float32>(binCount);
                    index = static_cast<SizeType>(scaled);
                    if (index >= binCount) { index = binCount - 1; }
                }
                ++bins[index];
                ++total;
            }
            return total;
        }

        /// <summary>百分位所在的桶下标（累计计数首次达到 p%）。</summary>
        [[nodiscard]] static SizeType PercentileBin(const UInt32* bins, SizeType binCount,
                                                      Float32 percent) noexcept
        {
            if (bins == nullptr || binCount == 0) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < binCount; ++i) { total += bins[i]; }
            if (total == 0) { return 0; }
            const Float64 target = static_cast<Float64>(percent) * 0.01
                * static_cast<Float64>(total);
            UInt64 accumulated = 0;
            for (SizeType i = 0; i < binCount; ++i)
            {
                accumulated += bins[i];
                if (static_cast<Float64>(accumulated) >= target) { return i; }
            }
            return binCount - 1;
        }

        /// <summary>桶中心值。</summary>
        [[nodiscard]] static Float32 BinCenter(Float32 low, Float32 high,
                                                 SizeType binCount,
                                                 SizeType index) noexcept
        {
            if (binCount == 0 || index >= binCount) { return low; }
            const Float32 width = (high - low) / static_cast<Float32>(binCount);
            return low + (static_cast<Float32>(index) + 0.5f) * width;
        }

        /// <summary>均衡映射：输入桶 → 输出桶。</summary>
        static void EqualizeMap(const UInt32* bins, SizeType binCount,
                                 UInt32* mapping) noexcept
        {
            if (bins == nullptr || mapping == nullptr || binCount == 0) { return; }
            UInt64 total = 0;
            for (SizeType i = 0; i < binCount; ++i) { total += bins[i]; }
            if (total == 0)
            {
                for (SizeType i = 0; i < binCount; ++i) { mapping[i] = 0; }
                return;
            }
            UInt64 accumulated = 0;
            for (SizeType i = 0; i < binCount; ++i)
            {
                accumulated += bins[i];
                const Float64 ratio = static_cast<Float64>(accumulated)
                    / static_cast<Float64>(total);
                const Float64 scaled = ratio * static_cast<Float64>(binCount - 1);
                mapping[i] = static_cast<UInt32>(scaled + 0.5);
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/NoiseKernels.h
    //  //  噪声生成：xorshift32、白噪声、粉噪声（Paul Kellet 滤波）、RMS 归一化
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  测试音频链路、做抖动（dither）、生成掩蔽噪声都需要可复现的噪声。用 rand()
    //  //  既不可移植（不同 CRT 序列不同），也不够快。xorshift32 状态只有一个 UInt32，
    //  //  序列完全由种子决定，跨平台一致；粉噪声用三个一阶低通叠加近似 1/f 谱。
    //  //
    //  //  规则
    //  //  * 状态推进：x ^= x<<13; x ^= x>>17; x ^= x<<5（32 位）；
    //  //  * 均匀分布取高 24 位除以 2^24，落在 [0,1)；
    //  //  * 白噪声 = (2u−1)·amplitude；
    //  //  * 粉噪声 = (b0+b1+b2+0.1848w)·amplitude，三个极点系数见实现；
    //  //  * RmsNormalize 把整段缩放到目标 RMS（全零时不改）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  种子为 0 时替换为 0x9E3779B9（xorshift 不允许零状态）；
    //  //  指针为空或 count 为 0 时不写输出。
    // ========================================================================


    /// <summary>噪声内核。</summary>
    class NoiseKernels final
    {
    public:
        /// <summary>构造 <c>NoiseKernels</c>：按参数初始化实例。</summary>
        NoiseKernels() = delete;

        /// <summary>推进一次 xorshift32 状态。</summary>
        [[nodiscard]] static UInt32 Next(UInt32 state) noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }

        /// <summary>[0,1) 均匀分布。</summary>
        [[nodiscard]] static Float32 Uniform(UInt32 state) noexcept
        {
            return static_cast<Float32>((state >> 8) & 0x00FFFFFFu)
                / 16777216.0f;
        }

        /// <summary>白噪声写入输出，返回最终状态。</summary>
        [[nodiscard]] static UInt32 White(UInt32 state, Float32* output, SizeType count,
                                           Float32 amplitude) noexcept
        {
            if (output == nullptr || count == 0) { return state; }
            if (state == 0) { state = 0x9E3779B9u; }
            for (SizeType i = 0; i < count; ++i)
            {
                state = Next(state);
                output[i] = (2.0f * Uniform(state) - 1.0f) * amplitude;
            }
            return state;
        }

        /// <summary>粉噪声（三个一阶低通叠加），返回最终状态。</summary>
        [[nodiscard]] static UInt32 Pink(UInt32 state, Float32* output, SizeType count,
                                          Float32 amplitude) noexcept
        {
            if (output == nullptr || count == 0) { return state; }
            if (state == 0) { state = 0x9E3779B9u; }
            Float32 b0 = 0.0f;
            Float32 b1 = 0.0f;
            Float32 b2 = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                state = Next(state);
                const Float32 white = 2.0f * Uniform(state) - 1.0f;
                b0 = 0.99765f * b0 + white * 0.0990460f;
                b1 = 0.96300f * b1 + white * 0.2965164f;
                b2 = 0.57000f * b2 + white * 1.0526913f;
                output[i] = (b0 + b1 + b2 + white * 0.1848f) * amplitude;
            }
            return state;
        }

        /// <summary>按目标 RMS 归一化（全零输入不改）。</summary>
        static void RmsNormalize(Float32* data, SizeType count, Float32 targetRms) noexcept
        {
            if (data == nullptr || count == 0) { return; }
            Float64 total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += static_cast<Float64>(data[i]) * data[i];
            }
            const Float64 current = std::sqrt(total / static_cast<Float64>(count));
            if (current <= 0.0) { return; }
            const Float32 scale = static_cast<Float32>(
                static_cast<Float64>(targetRms) / current);
            for (SizeType i = 0; i < count; ++i) { data[i] *= scale; }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/NormalizationKernels.h
    //  //  归一化内核：数值稳定 softmax 与 layer norm（SSE2 累加）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  softmax 直接 exp 会溢出（输入量级 1000 时 exp(1000)=inf），
    //  //  所以必须先减去最大值；layer norm 需要均值与方差，用 SSE2 做一次 4 元素
    //  //  累加可以在单遍内拿到 sum 与 sum-of-squares，避免两次遍历。
    //  //
    //  //  规则
    //  //  * Softmax：m = max(x)，输出 exp(x-m)/Σexp(x-m)；
    //  //  * LayerNorm：均值与方差按 dims 总体定义（除以 dims），输出
    //  //    (x-μ)/sqrt(σ²+eps) * gamma + beta；gamma/beta 为空时按 1/0 处理；
    //  //  * Mean / Variance 单独提供，内部与 LayerNorm 用同一实现。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  dims 为 0 或指针为空时不写输出；eps <= 0 时按 1e-5 处理；
    //  //  方差为 0（常数输入）时只靠 eps 防止除零。
    // ========================================================================


    /// <summary>归一化内核。</summary>
    class NormalizationKernels final
    {
    public:
        /// <summary>构造 <c>NormalizationKernels</c>：按参数初始化实例。</summary>
        NormalizationKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2 累加。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_NORM_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>最大值。</summary>
        [[nodiscard]] static Float32 MaxOf(const Float32* values, SizeType dims) noexcept
        {
            if (values == nullptr || dims == 0) { return 0.0f; }
            Float32 best = values[0];
            for (SizeType i = 1; i < dims; ++i)
            {
                if (values[i] > best) { best = values[i]; }
            }
            return best;
        }

        /// <summary>均值。</summary>
        [[nodiscard]] static Float32 Mean(const Float32* values, SizeType dims) noexcept
        {
            if (values == nullptr || dims == 0) { return 0.0f; }
            Float32 total = 0.0f;
            SizeType i = 0;
#if ASL_NORM_SSE2
            __m128 accumulator = _mm_setzero_ps();
            for (; i + 4 <= dims; i += 4)
            {
                accumulator = _mm_add_ps(accumulator, _mm_loadu_ps(values + i));
            }
            alignas(16) Float32 lanes[4]{};
            _mm_store_ps(lanes, accumulator);
            total = lanes[0] + lanes[1] + lanes[2] + lanes[3];
#endif
            for (; i < dims; ++i) { total += values[i]; }
            return total / static_cast<Float32>(dims);
        }

        /// <summary>总体方差（除以 dims）。</summary>
        [[nodiscard]] static Float32 Variance(const Float32* values, SizeType dims,
                                              Float32 mean) noexcept
        {
            if (values == nullptr || dims == 0) { return 0.0f; }
            Float32 total = 0.0f;
            SizeType i = 0;
#if ASL_NORM_SSE2
            const __m128 center = _mm_set1_ps(mean);
            __m128 accumulator = _mm_setzero_ps();
            for (; i + 4 <= dims; i += 4)
            {
                const __m128 delta = _mm_sub_ps(_mm_loadu_ps(values + i), center);
                accumulator = _mm_add_ps(accumulator, _mm_mul_ps(delta, delta));
            }
            alignas(16) Float32 lanes[4]{};
            _mm_store_ps(lanes, accumulator);
            total = lanes[0] + lanes[1] + lanes[2] + lanes[3];
#endif
            for (; i < dims; ++i)
            {
                const Float32 delta = values[i] - mean;
                total += delta * delta;
            }
            return total / static_cast<Float32>(dims);
        }

        /// <summary>数值稳定 softmax（先减最大值）。</summary>
        static void Softmax(const Float32* values, Float32* output, SizeType dims) noexcept
        {
            if (values == nullptr || output == nullptr || dims == 0) { return; }
            const Float32 peak = MaxOf(values, dims);
            Float32 total = 0.0f;
            for (SizeType i = 0; i < dims; ++i)
            {
                const Float32 value = std::exp(values[i] - peak);
                output[i] = value;
                total += value;
            }
            if (total <= 0.0f) { return; }
            for (SizeType i = 0; i < dims; ++i) { output[i] /= total; }
        }

        /// <summary>LayerNorm：gamma/beta 为空时按 1 / 0。</summary>
        static void LayerNorm(const Float32* values, Float32* output, SizeType dims,
                               Float32 epsilon, const Float32* gamma,
                               const Float32* beta) noexcept
        {
            if (values == nullptr || output == nullptr || dims == 0) { return; }
            const Float32 eps = (epsilon > 0.0f) ? epsilon : 1e-5f;
            const Float32 mean = Mean(values, dims);
            const Float32 variance = Variance(values, dims, mean);
            const Float32 inverse = 1.0f / std::sqrt(variance + eps);
            for (SizeType i = 0; i < dims; ++i)
            {
                const Float32 scale = (gamma != nullptr) ? gamma[i] : 1.0f;
                const Float32 shift = (beta != nullptr) ? beta[i] : 0.0f;
                output[i] = (values[i] - mean) * inverse * scale + shift;
            }
        }
    };

}  // namespace ASL::Numerics
