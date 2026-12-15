#pragma once

// ============================================================================
//  ASL/Imaging/ImageBuffer.h
//  Image<T> —— 图像处理用的二维像素容器（对标 OpenCV 的 Mat 最小子集）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 行优先连续存储（stride == width），因此 Data() 可以直接交给任何按
//     "连续内存 + 宽高"描述图像的外部接口；
//  2. 只做**容器**：不持有编解码、不做隐式格式转换，算法全部在
//     Processing.h / Analysis.h 里以自由函数形式提供 —— 这样每个算子都能
//     单独测试，也不会有虚函数开销；
//  3. 灰度默认 8 位（GrayImage = Image<UInt8>），中间结果用 FloatImage
//     （Image<Float32>），避免往返量化带来的级联误差；
//  4. 与 ASL::Drawing 互通：ARGB（0xAARRGGBB）数组 ↔ 灰度图，权重取
//     BT.601 的整数近似（77/150/29，和 OpenCV 的 COLOR_BGR2GRAY 一致到 ±1）；
//  5. 受 ASL_ENABLE_DRAWING 控制（与整个 Drawing 门类一致）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../Collections/List.h"

#include <algorithm>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>像素类型为 T 的二维图像，行优先连续存储。</summary>
    /// <typeparam name="T">像素类型，常见为 <c>UInt8</c> 或 <c>Float32</c>。</typeparam>
    template <typename T>
    class Image final
    {
    private:
        /// <summary>宽（列数）。</summary>
        SizeType width = 0;
        /// <summary>高（行数）。</summary>
        SizeType height = 0;
        /// <summary>像素数据，长度恒为 width * height。</summary>
        Collections::List<T> pixels;

    public:
        /// <summary>构造空图像（0×0）。</summary>
        Image() = default;

        /// <summary>构造指定尺寸并清零的图像。</summary>
        /// <param name="imageWidth">宽。</param>
        /// <param name="imageHeight">高。</param>
        Image(SizeType imageWidth, SizeType imageHeight)
        {
            Create(imageWidth, imageHeight);
        }

        /// <summary>构造指定尺寸并填充的图像。</summary>
        /// <param name="imageWidth">宽。</param>
        /// <param name="imageHeight">高。</param>
        /// <param name="fill">填充值。</param>
        Image(SizeType imageWidth, SizeType imageHeight, const T& fill)
        {
            Create(imageWidth, imageHeight, fill);
        }

        /// <summary>重新分配为指定尺寸并清零；原有内容丢弃。</summary>
        /// <param name="imageWidth">宽。</param>
        /// <param name="imageHeight">高。</param>
        void Create(SizeType imageWidth, SizeType imageHeight)
        {
            Create(imageWidth, imageHeight, T{});
        }

        /// <summary>重新分配为指定尺寸并填充；原有内容丢弃。</summary>
        /// <param name="imageWidth">宽。</param>
        /// <param name="imageHeight">高。</param>
        /// <param name="fill">填充值。</param>
        void Create(SizeType imageWidth, SizeType imageHeight, const T& fill)
        {
            width = imageWidth;
            height = imageHeight;
            pixels.Clear();
            const SizeType total = width * height;
            if (total > 0)
            {
                pixels.Resize(total, fill);
            }
        }

        /// <summary>清空为 0×0 并释放像素内存。</summary>
        void Clear() noexcept
        {
            width = 0;
            height = 0;
            pixels.Clear();
        }

        /// <summary>把全部像素设为同一个值（尺寸不变）。</summary>
        /// <param name="fill">填充值。</param>
        void Fill(const T& fill)
        {
            const SizeType total = pixels.Count();
            for (SizeType index = 0; index < total; ++index)
            {
                pixels[index] = fill;
            }
        }

        /// <summary>宽（列数）。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType Width() const noexcept { return width; }

        /// <summary>高（行数）。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType Height() const noexcept { return height; }

        /// <summary>像素总数（等于 <c>Width() * Height()</c>）。</summary>
        /// <returns>像素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return pixels.Count(); }

        /// <summary>是否没有像素。</summary>
        /// <returns>宽或高为 0 时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return width == 0 || height == 0; }

        /// <summary>两幅图尺寸是否一致。</summary>
        /// <param name="other">另一幅图。</param>
        /// <returns>宽高都相同时 true。</returns>
        [[nodiscard]] bool SameSize(const Image& other) const noexcept
        {
            return width == other.width && height == other.height;
        }

        /// <summary>像素数据起始地址（可写）。</summary>
        /// <returns>连续缓冲首地址；空图返回 nullptr。</returns>
        [[nodiscard]] T* Data() noexcept { return pixels.IsEmpty() ? nullptr : pixels.Data(); }

        /// <summary>像素数据起始地址（只读）。</summary>
        /// <returns>连续缓冲首地址；空图返回 nullptr。</returns>
        [[nodiscard]] const T* Data() const noexcept
        {
            return pixels.IsEmpty() ? nullptr : pixels.Data();
        }

        /// <summary>按 (x, y) 访问像素；不做边界检查。</summary>
        /// <param name="x">列下标。</param>
        /// <param name="y">行下标。</param>
        /// <returns>像素引用。</returns>
        [[nodiscard]] T& At(SizeType x, SizeType y) noexcept { return pixels[y * width + x]; }

        /// <summary>按 (x, y) 访问像素（只读）；不做边界检查。</summary>
        /// <param name="x">列下标。</param>
        /// <param name="y">行下标。</param>
        /// <returns>像素常量引用。</returns>
        [[nodiscard]] const T& At(SizeType x, SizeType y) const noexcept
        {
            return pixels[y * width + x];
        }

        /// <summary>取某一行首地址（可写）；不做边界检查。</summary>
        /// <param name="y">行下标。</param>
        /// <returns>该行首地址。</returns>
        [[nodiscard]] T* Row(SizeType y) noexcept
        {
            return pixels.IsEmpty() ? nullptr : pixels.Data() + y * width;
        }

        /// <summary>取某一行首地址（只读）；不做边界检查。</summary>
        /// <param name="y">行下标。</param>
        /// <returns>该行首地址。</returns>
        [[nodiscard]] const T* Row(SizeType y) const noexcept
        {
            return pixels.IsEmpty() ? nullptr : pixels.Data() + y * width;
        }
    };

    /// <summary>8 位灰度图（最常用的图像处理输入）。</summary>
    using GrayImage = Image<UInt8>;

    /// <summary>32 位浮点图（梯度、卷积等中间结果）。</summary>
    using FloatImage = Image<Float32>;

    /// <summary>ARGB 像素数组转灰度图（BT.601 亮度，整数权重）。</summary>
    /// <param name="argb">0xAARRGGBB 像素，按行优先排列。</param>
    /// <param name="width">宽。</param>
    /// <param name="height">高。</param>
    /// <returns>灰度图；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage ToGray(const UInt32* argb, SizeType width, SizeType height)
    {
        GrayImage result;
        if (argb == nullptr || width == 0 || height == 0)
        {
            return result;
        }
        result.Create(width, height);
        UInt8* destination = result.Data();
        const SizeType total = width * height;
        for (SizeType index = 0; index < total; ++index)
        {
            const UInt32 value = argb[index];
            const UInt32 red = (value >> 16) & 0xFFu;
            const UInt32 green = (value >> 8) & 0xFFu;
            const UInt32 blue = value & 0xFFu;
            // 77 + 150 + 29 = 256，除以 256 用右移 8 位完成，无舍入偏差
            destination[index] = static_cast<UInt8>((77u * red + 150u * green + 29u * blue) >> 8);
        }
        return result;
    }

    /// <summary>灰度图转 ARGB 数组（alpha 固定 255）。</summary>
    /// <param name="gray">灰度图。</param>
    /// <param name="argb">输出数组，容量至少为 <c>gray.Count()</c>。</param>
    inline void ToArgb(const GrayImage& gray, UInt32* argb)
    {
        if (argb == nullptr || gray.IsEmpty())
        {
            return;
        }
        const SizeType total = gray.Count();
        for (SizeType index = 0; index < total; ++index)
        {
            const UInt32 value = gray.Data()[index];
            argb[index] = 0xFF000000u | (value << 16) | (value << 8) | value;
        }
    }

    /// <summary>灰度图转 ARGB 列表（便于直接喂给 Bitmap）。</summary>
    /// <param name="gray">灰度图。</param>
    /// <returns>0xFFRRGGBB 列表。</returns>
    [[nodiscard]] inline Collections::List<UInt32> ToArgbList(const GrayImage& gray)
    {
        Collections::List<UInt32> result;
        const SizeType total = gray.Count();
        result.Reserve(total);
        for (SizeType index = 0; index < total; ++index)
        {
            const UInt32 value = gray.Data()[index];
            result.PushBack(0xFF000000u | (value << 16) | (value << 8) | value);
        }
        return result;
    }

    /// <summary>拆出 ARGB 的某一通道为灰度图。</summary>
    /// <param name="argb">0xAARRGGBB 像素。</param>
    /// <param name="width">宽。</param>
    /// <param name="height">高。</param>
    /// <param name="shift">通道右移位数：24=alpha、16=红、8=绿、0=蓝。</param>
    /// <returns>该通道的灰度图。</returns>
    [[nodiscard]] inline GrayImage ExtractChannel(const UInt32* argb, SizeType width,
                                                  SizeType height, UInt32 shift)
    {
        GrayImage result;
        if (argb == nullptr || width == 0 || height == 0 || shift > 24)
        {
            return result;
        }
        result.Create(width, height);
        UInt8* destination = result.Data();
        const SizeType total = width * height;
        for (SizeType index = 0; index < total; ++index)
        {
            destination[index] = static_cast<UInt8>((argb[index] >> shift) & 0xFFu);
        }
        return result;
    }

    /// <summary>把灰度图合成到 RGB 三通道（三通道同值），用于彩色输出。</summary>
    /// <param name="gray">灰度图。</param>
    /// <param name="red">红通道输出。</param>
    /// <param name="green">绿通道输出。</param>
    /// <param name="blue">蓝通道输出。</param>
    inline void Split(const GrayImage& gray, GrayImage& red, GrayImage& green, GrayImage& blue)
    {
        red = gray;
        green = gray;
        blue = gray;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
