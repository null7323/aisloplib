#pragma once

// ============================================================================
//  ASL/Drawing/Bitmap.h
//  Bitmap —— 对应 System.Drawing.Bitmap / Image
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 内存位图：像素以 0xAARRGGBB 存在一块连续缓冲里，GetPixel/SetPixel 直接
//     读写，不依赖 GDI+ / X11 / Cairo，任何平台行为一致。
//  2. 编解码全在 Codecs/ 下：
//       * PNG —— 8 位 RGBA 写；读支持灰度 / RGB / RGBA / 调色板；
//       * BMP —— 1/4/8/16/24/32 位、BI_RGB / BI_BITFIELDS、正负高度；
//       * JPEG —— baseline（SOF0/SOF1）解码 + 4:4:4 编码，质量 1..100；
//       * GIF  —— 解码（调色板 / LZW / 隔行 / 透明色，取第一帧）。
//     Tiff / Icon 只做格式识别，Save 明确返回 false。
//  3. Save 的格式：显式传 ImageFormat 优先；传 Unknown 时按扩展名推断，
//     推断不出来则失败——不猜测、不静默改格式。
//  4. 与 .NET 的差异：没有 GDI 句柄/DC，因而不存在 Dispose 语义；
//     Graphics 是独立类，通过引用绑定 Bitmap。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Runtime/Exceptions.h"
#include "../IO/File.h"

#include <cstring>
#include <utility>

#include "Color.h"
#include "ImageFormat.h"
#include "Primitives.h"
#include "Codecs/BmpCodec.h"
#include "Codecs/GifCodec.h"
#include "Codecs/JpegCodec.h"
#include "Codecs/PngCodec.h"
#include "Codecs/TgaCodec.h"
#include "Codecs/TiffCodec.h"
#include "Codecs/IconCodec.h"
#include "Codecs/MetafileCodec.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>与 System.Drawing.RotateFlipType 对应的常用取值</summary>
    enum class RotateFlipType : UInt8
    {
        /// <summary>枚举值 <c>RotateNoneFlipNone</c>。</summary>
        RotateNoneFlipNone = 0,
        /// <summary>枚举值 <c>Rotate90FlipNone</c>。</summary>
        Rotate90FlipNone = 1,
        /// <summary>枚举值 <c>Rotate180FlipNone</c>。</summary>
        Rotate180FlipNone = 2,
        /// <summary>枚举值 <c>Rotate270FlipNone</c>。</summary>
        Rotate270FlipNone = 3,
        /// <summary>枚举值 <c>RotateNoneFlipX</c>。</summary>
        RotateNoneFlipX = 4,
        /// <summary>枚举值 <c>RotateNoneFlipY</c>。</summary>
        RotateNoneFlipY = 5,
    };

    /// <summary>类型 <c>Bitmap</c>：职责与用法见下列公开成员。</summary>
    class Bitmap
    {
    public:
        /// <summary>与 BitmapData 对应的只读视图（本实现像素恒为 32bpp ARGB）</summary>
        struct LockedArea
        {
            /// <summary>保存 <c>Width</c> 的状态；类型与取值范围见声明。</summary>
            Int32 Width;
            /// <summary>保存 <c>Height</c> 的状态；类型与取值范围见声明。</summary>
            Int32 Height;
            Int32 Stride;      // 字节/行
            /// <summary>保存 <c>Scan0</c> 的状态；类型与取值范围见声明。</summary>
            UInt32* Scan0;
        };

    private:
        /// <summary>保存 <c>width</c> 的状态；类型与取值范围见声明。</summary>
        Int32 width;
        /// <summary>保存 <c>height</c> 的状态；类型与取值范围见声明。</summary>
        Int32 height;
        /// <summary>像素缓冲（0xAARRGGBB），长度恒为 width*height；由本类独占。</summary>
        UInt32* pixels;
        /// <summary>像素元素个数（= width*height，避免每次乘法与符号转换）。</summary>
        ASL::SizeType pixelCount;

        /// <summary>释放像素缓冲。</summary>
        void ReleasePixels() noexcept
        {
            delete[] pixels;
            pixels = nullptr;
            pixelCount = 0;
        }

        /// <summary>分配像素缓冲并清零。</summary>
        /// <param name="count">元素个数。</param>
        void AllocateZeroedPixels(ASL::SizeType count)
        {
            // new UInt32[n]() 的值初始化本身就是清零，省掉构造后的一轮显式循环。
            UInt32* fresh = count == 0 ? nullptr : new UInt32[count]();
            delete[] pixels;
            pixels = fresh;
            pixelCount = count;
        }

        /// <summary>分配像素缓冲但不清零（调用方会立即覆盖全部元素）。</summary>
        /// <param name="count">元素个数。</param>
        void AllocateRawPixels(ASL::SizeType count)
        {
            UInt32* fresh = count == 0 ? nullptr : new UInt32[count];
            delete[] pixels;
            pixels = fresh;
            pixelCount = count;
        }

        /// <summary>从 List 接管像素缓冲（一次 memcpy）。</summary>
        /// <param name="source">解码器输出的像素。</param>
        /// <param name="expectedCount">宽高推算出的应有像素数。</param>
        /// <returns>像素数与期望值一致并完成接管时为 true。</returns>
        /// <remarks>
        /// 解码是冷路径（本身要做滤波/反量化），这里用一次连续拷贝换取运行时
        /// 零 List 开销；不做容量借用是为了不把 List 的分配器语义带进本类。
        /// 防御检查：畸形图片可能让解码器的像素数与宽高脱节，若二者不一致，
        /// 拒绝接管，避免后续 PixelData/GetPixel 的长度与宽高不符导致越界。
        /// </remarks>
        [[nodiscard]] bool AssignFromList(const Collections::List<UInt32>& source,
                                          ASL::SizeType expectedCount)
        {
            if (source.Count() != expectedCount)
            {
                return false;
            }
            AllocateRawPixels(source.Count());
            if (pixelCount != 0)
            {
                std::memcpy(pixels, source.Data(), pixelCount * sizeof(UInt32));
            }
            return true;
        }

    public:
        /// <summary>提供 <c>Bitmap</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Bitmap() noexcept
            : width(0)
            , height(0)
            , pixels(nullptr)
            , pixelCount(0)
        {}

        /// <summary>提供 <c>Bitmap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pixelWidth">其类型与用途由方法签名决定。</param>
        /// <param name="pixelHeight">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Bitmap(Int32 pixelWidth, Int32 pixelHeight)
            : width(pixelWidth)
            , height(pixelHeight)
            , pixels(nullptr)
            , pixelCount(0)
        {
            if (pixelWidth < 0 || pixelHeight < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("width");
            }
            AllocateZeroedPixels(static_cast<ASL::SizeType>(pixelWidth) *
                                 static_cast<ASL::SizeType>(pixelHeight));
        }

        /// <summary>深拷贝：像素缓冲独立分配。</summary>
        /// <param name="other">源位图。</param>
        Bitmap(const Bitmap& other)
            : width(other.width)
            , height(other.height)
            , pixels(nullptr)
            , pixelCount(0)
        {
            if (other.pixelCount != 0)
            {
                AllocateRawPixels(other.pixelCount);
                std::memcpy(pixels, other.pixels, pixelCount * sizeof(UInt32));
            }
        }

        /// <summary>移动构造：接管缓冲，源对象置空。</summary>
        /// <param name="other">源位图。</param>
        Bitmap(Bitmap&& other) noexcept
            : width(other.width)
            , height(other.height)
            , pixels(other.pixels)
            , pixelCount(other.pixelCount)
        {
            other.width = 0;
            other.height = 0;
            other.pixels = nullptr;
            other.pixelCount = 0;
        }

        /// <summary>深拷贝赋值（copy-and-swap，异常安全）。</summary>
        /// <param name="other">源位图。</param>
        /// <returns>自身引用。</returns>
        Bitmap& operator=(const Bitmap& other)
        {
            if (this != &other)
            {
                Bitmap copy(other);
                Swap(copy);
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源位图。</param>
        /// <returns>自身引用。</returns>
        Bitmap& operator=(Bitmap&& other) noexcept
        {
            if (this != &other)
            {
                ReleasePixels();
                width = other.width;
                height = other.height;
                pixels = other.pixels;
                pixelCount = other.pixelCount;
                other.width = 0;
                other.height = 0;
                other.pixels = nullptr;
                other.pixelCount = 0;
            }
            return *this;
        }

        /// <summary>析构：释放像素缓冲。</summary>
        ~Bitmap()
        {
            ReleasePixels();
        }

        /// <summary>交换两张位图的全部状态。</summary>
        /// <param name="other">另一张位图。</param>
        void Swap(Bitmap& other) noexcept
        {
            std::swap(width, other.width);
            std::swap(height, other.height);
            std::swap(pixels, other.pixels);
            std::swap(pixelCount, other.pixelCount);
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Width</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Width() const noexcept { return width; }
        /// <summary>提供 <c>Height</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Height() const noexcept { return height; }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return width <= 0 || height <= 0; }
        /// <summary>获取 <c>GetSize</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Drawing::Size GetSize() const noexcept { return Drawing::Size(width, height); }
        /// <summary>获取 <c>GetBounds</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Drawing::Rectangle GetBounds() const noexcept
        {
            return Drawing::Rectangle(0, 0, width, height);
        }

        /// <summary>像素元素的只读视图（长度恒为 width*height）。</summary>
        /// <returns>零拷贝视图。</returns>
        [[nodiscard]] Collections::Span<const UInt32> PixelData() const noexcept
        {
            return Collections::Span<const UInt32>(pixels, pixelCount);
        }
        /// <summary>像素元素的可写视图（长度恒为 width*height）。</summary>
        /// <returns>零拷贝视图。</returns>
        [[nodiscard]] Collections::Span<UInt32> PixelData() noexcept
        {
            return Collections::Span<UInt32>(pixels, pixelCount);
        }
        /// <summary>像素元素个数（= Width()*Height()）。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] ASL::SizeType PixelCount() const noexcept { return pixelCount; }

        /// <summary>原始像素指针（对应 BitmapData.Scan0；行跨距恒为 width*4）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32* Scan0() noexcept { return pixels; }
        /// <summary>提供 <c>Scan0</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const UInt32* Scan0() const noexcept { return pixels; }

        /// <summary>与 LockBits 对应的视图（像素始终 32bpp ARGB，无需 Unlock）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] LockedArea LockBits() noexcept
        {
            return LockedArea{ width, height, width * 4, pixels };
        }

        // --------------------------------------------------------------------
        // 像素
        // --------------------------------------------------------------------
        /// <summary>获取 <c>GetPixel</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Color GetPixel(Int32 x, Int32 y) const
        {
            if (x < 0 || x >= width)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("x");
            }
            if (y < 0 || y >= height)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("y");
            }
            return Color::FromArgb(pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                                           static_cast<ASL::SizeType>(x)]);        }

        /// <summary>设置 <c>SetPixel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="color">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPixel(Int32 x, Int32 y, Color color)
        {
            if (x < 0 || x >= width)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("x");
            }
            if (y < 0 || y >= height)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("y");
            }
            pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) + static_cast<ASL::SizeType>(x)] = color.ToArgb();
        }

        /// <summary>用指定颜色填满整张图</summary>
        /// <param name="color">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear(Color color = Color::Empty) noexcept
        {
            const UInt32 argb = color.ToArgb();
            for (ASL::SizeType i = 0; i < pixelCount; ++i)
            {
                pixels[i] = argb;
            }
        }

        /// <summary>对应 Bitmap.Clone：深拷贝像素</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Bitmap Clone() const
        {
            return Bitmap(*this);
        }

        /// <summary>对应 Bitmap.RotateFlip</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <remarks>帧性能要点：不再整幅 Clone（直接读自身像素写新位图，分配失败时 this 不变），
        /// 按类型特化循环消除逐像素 switch，平移/翻转走整行 memcpy 与反向拷贝。
        /// 未列出的组合类型保持既有行为（原样复制）。</remarks>
        void RotateFlip(RotateFlipType type)
        {
            if (IsEmpty() || type == RotateFlipType::RotateNoneFlipNone)
            {
                return;
            }
            const bool swapSides = (type == RotateFlipType::Rotate90FlipNone ||
                                    type == RotateFlipType::Rotate270FlipNone);
            const Int32 targetWidth = swapSides ? height : width;
            const Int32 targetHeight = swapSides ? width : height;
            // 先在临时位图上完成分配与写入（失败时 this 不变），最后整体 Swap
            Bitmap result(targetWidth, targetHeight);
            const SizeType srcWidth = static_cast<SizeType>(width);
            const SizeType dstWidth = static_cast<SizeType>(targetWidth);
            const UInt32* src = pixels;
            UInt32* dst = result.pixels;
            switch (type)
            {
            case RotateFlipType::Rotate90FlipNone:
                // targetX = height - 1 - y, targetY = x
                for (Int32 y = 0; y < height; ++y)
                {
                    const UInt32* rowSrc = src + static_cast<SizeType>(y) * srcWidth;
                    const SizeType targetX = static_cast<SizeType>(height - 1 - y);
                    for (Int32 x = 0; x < width; ++x)
                    {
                        dst[static_cast<SizeType>(x) * dstWidth + targetX] = rowSrc[x];
                    }
                }
                break;
            case RotateFlipType::Rotate180FlipNone:
                for (Int32 y = 0; y < height; ++y)
                {
                    const UInt32* rowSrc =
                        src + static_cast<SizeType>(y) * srcWidth;
                    UInt32* rowDst =
                        dst + static_cast<SizeType>(height - 1 - y) * dstWidth;
                    SizeType left = 0;
                    SizeType right = srcWidth;
                    while (left + 1 < right)
                    {
                        rowDst[right - 1] = rowSrc[left];
                        rowDst[left] = rowSrc[right - 1];
                        ++left;
                        --right;
                    }
                    if (left < right)
                    {
                        rowDst[left] = rowSrc[left];
                    }
                }
                break;
            case RotateFlipType::Rotate270FlipNone:
                // targetX = y, targetY = width - 1 - x
                for (Int32 y = 0; y < height; ++y)
                {
                    const UInt32* rowSrc = src + static_cast<SizeType>(y) * srcWidth;
                    for (Int32 x = 0; x < width; ++x)
                    {
                        dst[static_cast<SizeType>(width - 1 - x) * dstWidth +
                            static_cast<SizeType>(y)] = rowSrc[x];
                    }
                }
                break;
            case RotateFlipType::RotateNoneFlipX:
                for (Int32 y = 0; y < height; ++y)
                {
                    const UInt32* rowSrc = src + static_cast<SizeType>(y) * srcWidth;
                    UInt32* rowDst = dst + static_cast<SizeType>(y) * dstWidth;
                    SizeType left = 0;
                    SizeType right = srcWidth;
                    while (left + 1 < right)
                    {
                        rowDst[right - 1] = rowSrc[left];
                        rowDst[left] = rowSrc[right - 1];
                        ++left;
                        --right;
                    }
                    if (left < right)
                    {
                        rowDst[left] = rowSrc[left];
                    }
                }
                break;
            case RotateFlipType::RotateNoneFlipY:
                for (Int32 y = 0; y < height; ++y)
                {
                    std::memcpy(
                        static_cast<void*>(dst + static_cast<SizeType>(height - 1 - y) * dstWidth),
                        static_cast<const void*>(src + static_cast<SizeType>(y) * srcWidth),
                        srcWidth * sizeof(UInt32));
                }
                break;
            default:
                // 未列出的组合：原样复制（与旧实现 default 分支一致）
                std::memcpy(static_cast<void*>(dst), static_cast<const void*>(src),
                            srcWidth * static_cast<SizeType>(height) * sizeof(UInt32));
                break;
            }
            Swap(result);
        }

        // --------------------------------------------------------------------
        //  编码
        // --------------------------------------------------------------------
        /// <summary>编码到字节流；quality 只对 JPEG 生效（1..100）</summary>
        [[nodiscard]] bool Encode(Collections::List<Byte>& output, ImageFormat format,
                                  Int32 quality = 90) const
        {
            output.Clear();
            if (IsEmpty() || !ImageFormatInfo::CanEncode(format))
            {
                return false;
            }
            const Collections::Span<const UInt32> view = PixelData();
            switch (format)
            {
                case ImageFormat::Bmp:
                    Codecs::BmpCodec::Encode(width, height, view, output);
                    return true;
                case ImageFormat::Png:
                    Codecs::PngCodec::Encode(width, height, view, output);
                    return true;
                case ImageFormat::Jpeg:
                    Codecs::JpegCodec::Encode(width, height, view, quality, output);
                    return true;
                case ImageFormat::Gif:
                    Codecs::GifCodec::Encode(width, height, view, output);
                    return !output.IsEmpty();
                case ImageFormat::Tiff:
                    Codecs::TiffCodec::Encode(width, height, view, output);
                    return !output.IsEmpty();
                case ImageFormat::Icon:
                    Codecs::IconCodec::Encode(width, height, view, output);
                    return !output.IsEmpty();
                case ImageFormat::Wmf:
                    Codecs::WmfCodec::Encode(width, height, view, output);
                    return !output.IsEmpty();
                case ImageFormat::Emf:
                    Codecs::EmfCodec::Encode(width, height, view, output);
                    return !output.IsEmpty();
                case ImageFormat::Tga:
                    Codecs::TgaCodec::Encode(width, height, view, output);
                    return !output.IsEmpty();
                default:
                    return false;
            }
        }

        /// <summary>兼容旧接口：直接编码 PNG</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EncodePng(Collections::List<Byte>& output) const
        {
            (void)Encode(output, ImageFormat::Png);
        }

        /// <summary>写文件；format 为 Unknown 时按扩展名推断</summary>
        [[nodiscard]] bool Save(const String& path, ImageFormat format = ImageFormat::Unknown,
                                Int32 quality = 90) const
        {
            if (format == ImageFormat::Unknown)
            {
                format = ImageFormatInfo::FromExtension(path);
            }
            Collections::List<Byte> encoded;
            if (!Encode(encoded, format, quality))
            {
                return false;
            }
            return IO::File::WriteAllBytes(path, encoded);
        }

        // --------------------------------------------------------------------
        //  解码
        // --------------------------------------------------------------------
        /// <summary>由字节流解码（按魔数自动识别格式）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length, Bitmap& result)
        {
            const ImageFormat format = ImageFormatInfo::Detect(data, length);
            Int32 decodedWidth = 0;
            Int32 decodedHeight = 0;
            Collections::List<UInt32> decodedPixels;

            bool ok = false;
            switch (format)
            {
                case ImageFormat::Bmp:
                    ok = Codecs::BmpCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Png:
                    ok = Codecs::PngCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Jpeg:
                    ok = Codecs::JpegCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Gif:
                    ok = Codecs::GifCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Tiff:
                    ok = Codecs::TiffCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Icon:
                    ok = Codecs::IconCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Wmf:
                    ok = Codecs::WmfCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Emf:
                    ok = Codecs::EmfCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                case ImageFormat::Tga:
                    ok = Codecs::TgaCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels);
                    break;
                default:
                    ok = false;
                    break;
            }
            if (!ok)
            {
                return false;
            }

            Bitmap output;
            output.width = decodedWidth;
            output.height = decodedHeight;
            // 防御：像素数必须与宽高一致，且宽高为正；否则判为畸形图片，
            // 返回 false 且不改动 result（result 仍保持调用前的状态）。
            const ASL::SizeType expectedCount = decodedWidth > 0 && decodedHeight > 0
                ? static_cast<ASL::SizeType>(decodedWidth) * static_cast<ASL::SizeType>(decodedHeight)
                : 0;
            if (expectedCount == 0 ||
                !output.AssignFromList(decodedPixels, expectedCount))
            {
                return false;
            }
            result = std::move(output);
            return true;
        }

        /// <summary>兼容旧接口：只解 PNG</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool DecodePng(const Byte* data, ASL::SizeType length, Bitmap& result)
        {
            Int32 decodedWidth = 0;
            Int32 decodedHeight = 0;
            Collections::List<UInt32> decodedPixels;
            if (!Codecs::PngCodec::Decode(data, length, decodedWidth, decodedHeight, decodedPixels))
            {
                return false;
            }
            Bitmap output;
            output.width = decodedWidth;
            output.height = decodedHeight;
            // 与 Decode 相同的防御：校验解码像素数与宽高一致，失败则不动 result。
            const ASL::SizeType expectedCount = decodedWidth > 0 && decodedHeight > 0
                ? static_cast<ASL::SizeType>(decodedWidth) * static_cast<ASL::SizeType>(decodedHeight)
                : 0;
            if (expectedCount == 0 ||
                !output.AssignFromList(decodedPixels, expectedCount))
            {
                return false;
            }
            result = std::move(output);
            return true;
        }

        /// <summary>读文件（按魔数识别格式）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromFile(const String& path, Bitmap& result)
        {
            Collections::List<Byte> content = IO::File::ReadAllBytes(path);
            if (content.IsEmpty())
            {
                return false;
            }
            return Decode(content.Data(), content.Count(), result);
        }

        /// <summary>读文件（失败抛异常，与 .NET 的 Bitmap(string) 构造一致）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Bitmap Load(const String& path)
        {
            Bitmap result;
            if (!FromFile(path, result))
            {
                Runtime::ThrowHelpers::ThrowArgument("The image could not be loaded from the specified file.", "filename");
            }
            return result;
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
