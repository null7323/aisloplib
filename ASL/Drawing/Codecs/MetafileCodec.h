#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/MetafileCodec.h
//  矢量图元文件 —— 对应 System.Drawing.Imaging.Metafile（WMF / EMF）
//
//  WMF（Windows Metafile）
//  --------------------------------------------------------------------------
//  * 可选 placeable 头（0x9AC6CDD7，含 bbox 与 inch）
//  * 18 字节标准头 + 记录流（size 以 WORD 计，DWORD 参数 4 字节对齐）
//  * 支持记录：SETWINDOWORG/EXT、SETVIEWPORTORG/EXT、SAVEDC/RESTOREDC、
//    CREATEPENINDIRECT / CREATEBRUSHINDIRECT / SELECTOBJECT / DELETEOBJECT、
//    RECTANGLE / ELLIPSE / ROUNDRECT / LINETO / MOVETO / POLYGON / POLYLINE /
//    POLYPOLYGON / SETPIXEL / TEXTOUT / EXTTEXTOUT / SETTEXTCOLOR
//
//  EMF（Enhanced Metafile）
//  --------------------------------------------------------------------------
//  * 88/108 字节 EMR_HEADER（" EMF" 签名、rclBounds / rclFrame）
//  * 记录：iType + nSize（4 字节对齐）+ 数据
//  * 支持记录：POLYGON / POLYLINE / POLYBEZIER / POLYGON16 / POLYLINE16 /
//    RECTANGLE / ELLIPSE / ROUNDRECT / LINETO / MOVETOEX / SETPIXELV /
//    SELECTOBJECT / DELETEOBJECT / CREATEBRUSHINDIRECT / CREATEPEN /
//    EXTCREATEPEN / SETTEXTCOLOR / SETBKCOLOR / SETWORLDTRANSFORM /
//    MODIFYWORLDTRANSFORM / SAVEDC / RESTOREDC / EXTTEXTOUTW / STRETCHDIBITS
//
//  编码
//  --------------------------------------------------------------------------
//  解码是主要用途；编码用于"把位图另存为元文件"：
//    * WMF：按行游程写 RECTANGLE 记录（同一行相同颜色的连续像素合并）
//    * EMF：写一条 STRETCHDIBITS（24 位 DIB）记录
//
//  实现说明
//  --------------------------------------------------------------------------
//  这里没有复用 Drawing::Graphics —— 那会造成 Bitmap.h ↔ Graphics.h 的循环
//  包含（本文件是被 Bitmap 直接包含的编解码器）。因此内置一个只支持
//  矩形/椭圆/线/多边形/点阵文本的极简光栅器 Raster，足以回放元文件。
//
//  边界
//  --------------------------------------------------------------------------
//  * 不解 GDI 路径/区域记录（BeginPath / EndPath / FillPath / SelectClipRgn），
//    遇到就跳过；
//  * 不解 EMF+（GDI+ 扩展）记录，只回放其中的 EMF 部分；
//  * 文本按内置 5×7 点阵绘制，字体记录被忽略。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "../Color.h"
#include "../Font.h"
#include "../Primitives.h"
#include "../ImageFormat.h"

#include <cmath>
#include <cstring>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    namespace MetafileImplementation
    {
        /// <summary>执行 <c>ReadU16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt16 ReadU16(const Byte* data) noexcept { return static_cast<UInt16>(static_cast<UInt16>(data[0]) | (static_cast<UInt16>(data[1]) << 8)); }
        /// <summary>执行 <c>ReadI16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int16 ReadI16(const Byte* data) noexcept { return static_cast<Int16>(ReadU16(data)); }
        /// <summary>执行 <c>ReadU32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadU32(const Byte* data) noexcept { return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) | (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24); }
        /// <summary>执行 <c>ReadI32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int32 ReadI32(const Byte* data) noexcept { return static_cast<Int32>(ReadU32(data)); }

        /// <summary>从输入构造或解析出 <c>FromColorRef</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="colorRef">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Color FromColorRef(UInt32 colorRef) noexcept
        {
            return Color(255, static_cast<UInt8>(colorRef & 0xFF),
                         static_cast<UInt8>((colorRef >> 8) & 0xFF),
                         static_cast<UInt8>((colorRef >> 16) & 0xFF));
        }

        /// <summary>执行 <c>ToColorRef</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="color">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline UInt32 ToColorRef(Color color) noexcept
        {
            return static_cast<UInt32>(color.R) | (static_cast<UInt32>(color.G) << 8) |
                   (static_cast<UInt32>(color.B) << 16);
        }

        /// <summary>执行 <c>Pack</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="color">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 Pack(Color color) noexcept
        {
            return (static_cast<UInt32>(color.R) << 16) | (static_cast<UInt32>(color.G) << 8) |
                   static_cast<UInt32>(color.B);
        }

        /// <summary>执行 <c>WriteU16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteU16(Collections::List<Byte>& output, UInt16 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
        }

        /// <summary>执行 <c>WriteU32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteU32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
        }

        /// <summary>执行 <c>WriteI16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteI16(Collections::List<Byte>& output, Int32 value) { WriteU16(output, static_cast<UInt16>(static_cast<Int16>(value))); }
        /// <summary>执行 <c>WriteI32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteI32(Collections::List<Byte>& output, Int32 value) { WriteU32(output, static_cast<UInt32>(value)); }

        // ---- 极简光栅器：元文件回放只需要这些图元 ----
        /// <summary>类型 <c>Raster</c>：职责与用法见下列公开成员。</summary>
        class Raster
        {
        public:
            /// <summary>提供 <c>Raster</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="rasterWidth">其类型与用途由方法签名决定。</param>
            /// <param name="rasterHeight">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Raster(Int32 rasterWidth, Int32 rasterHeight)
                : width(rasterWidth)
                , height(rasterHeight)
                , pixels(nullptr)
                , pixelCount(0)
            {
                if (width <= 0) { width = 1; }
                if (height <= 0) { height = 1; }
                pixelCount = static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height);
                pixels = new UInt32[pixelCount];
                for (ASL::SizeType i = 0; i < pixelCount; ++i)
                {
                    pixels[i] = 0x00FFFFFFu;
                }
            }

            /// <summary>释放像素缓冲。</summary>
            ~Raster()
            {
                delete[] pixels;
            }

            /// <summary>像素缓冲独占，禁止拷贝（本类只在回放栈上局部使用）。</summary>
            Raster(const Raster&) = delete;
            /// <summary>像素缓冲独占，禁止拷贝。</summary>
            Raster& operator=(const Raster&) = delete;

            /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Clear(Color color) noexcept
            {
                const UInt32 value = Pack(color);
                for (ASL::SizeType i = 0; i < pixelCount; ++i)
                {
                    pixels[i] = value;
                }
            }

            /// <summary>设置 <c>SetPixel</c> 对应的值；校验与副作用见实现。</summary>
            /// <param name="x">横坐标（列）。</param>
            /// <param name="y">纵坐标（行）。</param>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void SetPixel(Int32 x, Int32 y, Color color) noexcept
            {
                if (x < 0 || y < 0 || x >= width || y >= height)
                {
                    return;
                }
                pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                       static_cast<ASL::SizeType>(x)] = Pack(color);
            }

            /// <summary>提供 <c>FillRect</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="left">其类型与用途由方法签名决定。</param>
            /// <param name="top">其类型与用途由方法签名决定。</param>
            /// <param name="right">其类型与用途由方法签名决定。</param>
            /// <param name="bottom">其类型与用途由方法签名决定。</param>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void FillRect(Int32 left, Int32 top, Int32 right, Int32 bottom, Color color) noexcept
            {
                if (left < 0) { left = 0; }
                if (top < 0) { top = 0; }
                if (right > width) { right = width; }
                if (bottom > height) { bottom = height; }
                const UInt32 value = Pack(color);
                for (Int32 y = top; y < bottom; ++y)
                {
                    for (Int32 x = left; x < right; ++x)
                    {
                        pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                               static_cast<ASL::SizeType>(x)] = value;
                    }
                }
            }

            /// <summary>提供 <c>Line</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="x0">其类型与用途由方法签名决定。</param>
            /// <param name="y0">其类型与用途由方法签名决定。</param>
            /// <param name="x1">其类型与用途由方法签名决定。</param>
            /// <param name="y1">其类型与用途由方法签名决定。</param>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Line(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Color color) noexcept
            {
                Int32 dx = x1 - x0;
                Int32 dy = y1 - y0;
                const Int32 stepX = dx >= 0 ? 1 : -1;
                const Int32 stepY = dy >= 0 ? 1 : -1;
                dx = dx >= 0 ? dx : -dx;
                dy = dy >= 0 ? dy : -dy;
                Int32 x = x0;
                Int32 y = y0;
                SetPixel(x, y, color);
                if (dx >= dy)
                {
                    Int32 error = dx / 2;
                    while (x != x1)
                    {
                        error -= dy;
                        x += stepX;
                        if (error < 0)
                        {
                            y += stepY;
                            error += dx;
                        }
                        SetPixel(x, y, color);
                    }
                }
                else
                {
                    Int32 error = dy / 2;
                    while (y != y1)
                    {
                        error -= dx;
                        y += stepY;
                        if (error < 0)
                        {
                            x += stepX;
                            error += dy;
                        }
                        SetPixel(x, y, color);
                    }
                }
            }

            /// <summary>提供 <c>FillEllipse</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="left">其类型与用途由方法签名决定。</param>
            /// <param name="top">其类型与用途由方法签名决定。</param>
            /// <param name="right">其类型与用途由方法签名决定。</param>
            /// <param name="bottom">其类型与用途由方法签名决定。</param>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void FillEllipse(Int32 left, Int32 top, Int32 right, Int32 bottom, Color color) noexcept
            {
                if (right <= left || bottom <= top)
                {
                    return;
                }
                const Float32 radiusX = static_cast<Float32>(right - left) / 2.0f;
                const Float32 radiusY = static_cast<Float32>(bottom - top) / 2.0f;
                const Float32 centerX = static_cast<Float32>(left) + radiusX;
                const Float32 centerY = static_cast<Float32>(top) + radiusY;
                for (Int32 y = top; y < bottom; ++y)
                {
                    const Float32 ny = (static_cast<Float32>(y) + 0.5f - centerY) / radiusY;
                    const Float32 remaining = 1.0f - ny * ny;
                    if (remaining < 0.0f)
                    {
                        continue;
                    }
                    const Float32 span = radiusX * std::sqrt(remaining);
                    const Int32 from = static_cast<Int32>(centerX - span);
                    const Int32 to = static_cast<Int32>(centerX + span);
                    for (Int32 x = from; x <= to; ++x)
                    {
                        SetPixel(x, y, color);
                    }
                }
            }

            /// <summary>函数 <c>EllipseOutline</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="top">输入参数 <c>top</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <param name="bottom">输入参数 <c>bottom</c>。</param>
            /// <param name="color">输入参数 <c>color</c>。</param>
            /// <returns>操作结果。</returns>
            void EllipseOutline(Int32 left, Int32 top, Int32 right, Int32 bottom,
                                Color color) noexcept
            {
                if (right <= left || bottom <= top)
                {
                    return;
                }
                const Float32 radiusX = static_cast<Float32>(right - left) / 2.0f;
                const Float32 radiusY = static_cast<Float32>(bottom - top) / 2.0f;
                const Float32 centerX = static_cast<Float32>(left) + radiusX;
                const Float32 centerY = static_cast<Float32>(top) + radiusY;
                const Int32 segments = 96;
                Int32 previousX = left;
                Int32 previousY = static_cast<Int32>(centerY);
                for (Int32 i = 1; i <= segments; ++i)
                {
                    const Float32 angle = static_cast<Float32>(i) * 6.28318530718f /
                                          static_cast<Float32>(segments);
                    const Int32 x = static_cast<Int32>(centerX + radiusX * std::cos(angle));
                    const Int32 y = static_cast<Int32>(centerY + radiusY * std::sin(angle));
                    Line(previousX, previousY, x, y, color);
                    previousX = x;
                    previousY = y;
                }
            }

            /// <summary>提供 <c>FillPolygon</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="points">其类型与用途由方法签名决定。</param>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void FillPolygon(const Collections::List<Point>& points, Color color) noexcept
            {
                if (points.Count() < 3)
                {
                    return;
                }
                Int32 minY = points[0].Y;
                Int32 maxY = points[0].Y;
                for (ASL::SizeType i = 1; i < points.Count(); ++i)
                {
                    if (points[i].Y < minY) { minY = points[i].Y; }
                    if (points[i].Y > maxY) { maxY = points[i].Y; }
                }
                for (Int32 y = minY; y <= maxY; ++y)
                {
                    const Float32 scanY = static_cast<Float32>(y) + 0.5f;
                    Collections::List<Float32> crossings;
                    for (ASL::SizeType i = 0; i < points.Count(); ++i)
                    {
                        const Point& a = points[i];
                        const Point& b = points[(i + 1) % points.Count()];
                        if ((static_cast<Float32>(a.Y) > scanY) !=
                            (static_cast<Float32>(b.Y) > scanY))
                        {
                            const Float32 t = (scanY - static_cast<Float32>(a.Y)) /
                                              (static_cast<Float32>(b.Y) - static_cast<Float32>(a.Y));
                            crossings.PushBack(static_cast<Float32>(a.X) +
                                               t * static_cast<Float32>(b.X - a.X));
                        }
                    }
                    crossings.Sort();
                    for (ASL::SizeType i = 0; i + 1 < crossings.Count(); i += 2)
                    {
                        const Int32 from = static_cast<Int32>(std::ceil(crossings[i] - 0.5f));
                        const Int32 to = static_cast<Int32>(std::floor(crossings[i + 1] - 0.5f));
                        for (Int32 x = from; x <= to; ++x)
                        {
                            SetPixel(x, y, color);
                        }
                    }
                }
            }

            /// <summary>函数 <c>DrawPolyline</c>：按参数完成对应操作。</summary>
            /// <param name="points">输入参数 <c>points</c>。</param>
            /// <param name="color">输入参数 <c>color</c>。</param>
            /// <param name="closed">输入参数 <c>closed</c>。</param>
            /// <returns>操作结果。</returns>
            void DrawPolyline(const Collections::List<Point>& points, Color color,
                              bool closed) noexcept
            {
                for (ASL::SizeType i = 0; i < points.Count(); ++i)
                {
                    if (!closed && i + 1 >= points.Count())
                    {
                        break;
                    }
                    const Point& a = points[i];
                    const Point& b = points[(i + 1) % points.Count()];
                    Line(a.X, a.Y, b.X, b.Y, color);
                }
            }

            /// <summary>用内置 5×7 点阵画一行文本（scale 为整数放大倍数）</summary>
            /// <param name="x">横坐标（列）。</param>
            /// <param name="y">纵坐标（行）。</param>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <param name="color">其类型与用途由方法签名决定。</param>
            /// <param name="scale">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void DrawText(Int32 x, Int32 y, const String& text, Color color, Int32 scale) noexcept
            {
                if (scale < 1)
                {
                    scale = 1;
                }
                Int32 penX = x;
                for (ASL::SizeType i = 0; i < text.Length(); ++i)
                {
                    const char ch = text[i];
                    for (Int32 row = 0; row < BuiltinFont::GlyphHeight; ++row)
                    {
                        const UInt8 bits = BuiltinFont::Row(ch, row);
                        for (Int32 column = 0; column < BuiltinFont::GlyphWidth; ++column)
                        {
                            if ((bits & (0x80u >> column)) == 0)
                            {
                                continue;
                            }
                            for (Int32 sy = 0; sy < scale; ++sy)
                            {
                                for (Int32 sx = 0; sx < scale; ++sx)
                                {
                                    SetPixel(penX + column * scale + sx,
                                             y + row * scale + sy, color);
                                }
                            }
                        }
                    }
                    penX += BuiltinFont::CellWidth * scale;
                }
            }

            /// <summary>提供 <c>Width</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 Width() const noexcept { return width; }
            /// <summary>提供 <c>Height</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 Height() const noexcept { return height; }

            /// <summary>提供 <c>CopyTo</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void CopyTo(Collections::List<UInt32>& output) const
            {
                output.Clear();
                output.Reserve(pixelCount);
                for (ASL::SizeType i = 0; i < pixelCount; ++i)
                {
                    output.PushBack(0xFF000000u | pixels[i]);
                }
            }

        private:
            /// <summary>保存 <c>width</c> 的状态；类型与取值范围见声明。</summary>
            Int32 width = 0;
            /// <summary>保存 <c>height</c> 的状态；类型与取值范围见声明。</summary>
            Int32 height = 0;
            /// <summary>像素缓冲（0x00RRGGBB）；与 width*height 等长。</summary>
            UInt32* pixels;
            /// <summary>像素元素个数。</summary>
            ASL::SizeType pixelCount;
        };

        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>windowOrgX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 windowOrgX = 0;
            /// <summary>保存 <c>windowOrgY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 windowOrgY = 0;
            /// <summary>保存 <c>windowExtX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 windowExtX = 0;
            /// <summary>保存 <c>windowExtY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 windowExtY = 0;
            /// <summary>保存 <c>viewportOrgX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 viewportOrgX = 0;
            /// <summary>保存 <c>viewportOrgY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 viewportOrgY = 0;
            /// <summary>保存 <c>viewportExtX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 viewportExtX = 0;
            /// <summary>保存 <c>viewportExtY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 viewportExtY = 0;
            /// <summary>保存 <c>offsetX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 offsetX = 0;
            /// <summary>保存 <c>offsetY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 offsetY = 0;

            /// <summary>提供 <c>MapX</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="x">横坐标（列）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Float32 MapX(Float32 x) const noexcept
            {
                if (windowExtX == 0 || viewportExtX == 0)
                {
                    return x + static_cast<Float32>(viewportOrgX - windowOrgX - offsetX);
                }
                return (x - static_cast<Float32>(windowOrgX)) *
                           static_cast<Float32>(viewportExtX) / static_cast<Float32>(windowExtX) +
                       static_cast<Float32>(viewportOrgX - offsetX);
            }

            /// <summary>提供 <c>MapY</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="y">纵坐标（行）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Float32 MapY(Float32 y) const noexcept
            {
                if (windowExtY == 0 || viewportExtY == 0)
                {
                    return y + static_cast<Float32>(viewportOrgY - windowOrgY - offsetY);
                }
                return (y - static_cast<Float32>(windowOrgY)) *
                           static_cast<Float32>(viewportExtY) / static_cast<Float32>(windowExtY) +
                       static_cast<Float32>(viewportOrgY - offsetY);
            }
        };

        /// <summary>类型 <c>GdiObject</c>：职责与用法见下列公开成员。</summary>
        struct GdiObject
        {
            /// <summary>类型 <c>Kind</c>：职责与用法见下列公开成员。</summary>
            enum class Kind : UInt8
            {
                /// <summary>枚举值 <c>None</c>。</summary>
                None = 0,
                /// <summary>枚举值 <c>Pen</c>。</summary>
                Pen = 1,
                /// <summary>枚举值 <c>Brush</c>。</summary>
                Brush = 2
            };

            /// <summary>保存 <c>kind</c> 的状态；类型与取值范围见声明。</summary>
            Kind kind = Kind::None;
            /// <summary>保存 <c>color</c> 的状态；类型与取值范围见声明。</summary>
            Color color = Color(255, 0, 0, 0);
            /// <summary>保存 <c>width</c> 的状态；类型与取值范围见声明。</summary>
            Float32 width = 1.0f;
            /// <summary>保存 <c>style</c> 的状态；类型与取值范围见声明。</summary>
            UInt16 style = 0;
        };

        /// <summary>把新对象放进第一个空槽位（GDI 的对象表就是这么复用索引的）</summary>
        /// <param name="objects">其类型与用途由方法签名决定。</param>
        /// <param name="object">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AddObject(Collections::List<GdiObject>& objects, const GdiObject& object)
        {
            for (ASL::SizeType i = 0; i < objects.Count(); ++i)
            {
                if (objects[i].kind == GdiObject::Kind::None)
                {
                    objects[i] = object;
                    return;
                }
            }
            objects.PushBack(object);
        }

        /// <summary>类型 <c>Bounds</c>：职责与用法见下列公开成员。</summary>
        struct Bounds
        {
            /// <summary>保存 <c>minX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 minX = 0x7FFFFFFF;
            /// <summary>保存 <c>minY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 minY = 0x7FFFFFFF;
            /// <summary>保存 <c>maxX</c> 的状态；类型与取值范围见声明。</summary>
            Int32 maxX = -0x7FFFFFFF;
            /// <summary>保存 <c>maxY</c> 的状态；类型与取值范围见声明。</summary>
            Int32 maxY = -0x7FFFFFFF;

            /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
            /// <param name="x">横坐标（列）。</param>
            /// <param name="y">纵坐标（行）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Add(Int32 x, Int32 y) noexcept
            {
                if (x < minX) { minX = x; }
                if (y < minY) { minY = y; }
                if (x > maxX) { maxX = x; }
                if (y > maxY) { maxY = y; }
            }

            /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
            /// <param name="left">其类型与用途由方法签名决定。</param>
            /// <param name="top">其类型与用途由方法签名决定。</param>
            /// <param name="right">其类型与用途由方法签名决定。</param>
            /// <param name="bottom">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void AddRect(Int32 left, Int32 top, Int32 right, Int32 bottom) noexcept
            {
                Add(left < right ? left : right, top < bottom ? top : bottom);
                Add(left < right ? right : left, top < bottom ? bottom : top);
            }

            /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsValid() const noexcept { return maxX >= minX && maxY >= minY; }
        };
    }  // namespace MetafileImplementation

    // ========================================================================
    //  WmfCodec
    // ========================================================================
    /// <summary>类型 <c>WmfCodec</c>：职责与用法见下列公开成员。</summary>
    class WmfCodec
    {
    public:
        /// <summary>函数 <c>Decode</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length, Int32& width,
                                         Int32& height, Collections::List<UInt32>& pixels)
        {
            using namespace MetafileImplementation;
            if (data == nullptr || length < 18)
            {
                return false;
            }

            ASL::SizeType position = 0;
            Int32 placeableLeft = 0;
            Int32 placeableTop = 0;
            Int32 placeableRight = 0;
            Int32 placeableBottom = 0;
            bool hasPlaceable = false;

            if (ReadU32(data) == 0x9AC6CDD7u)
            {
                if (length < 22)
                {
                    return false;
                }
                placeableLeft = ReadI16(data + 6);
                placeableTop = ReadI16(data + 8);
                placeableRight = ReadI16(data + 10);
                placeableBottom = ReadI16(data + 12);
                hasPlaceable = true;
                position = 22;
            }

            if (position + 18 > length)
            {
                return false;
            }
            const UInt16 type = ReadU16(data + position);
            const UInt16 headerWords = ReadU16(data + position + 2);
            if ((type != 1 && type != 2) || headerWords < 9)
            {
                return false;
            }
            position += static_cast<ASL::SizeType>(headerWords) * 2;

            Bounds bounds;
            if (hasPlaceable && placeableRight > placeableLeft && placeableBottom > placeableTop)
            {
                // placeable 的 right/bottom 是排他边界（等于宽/高）
                bounds.AddRect(placeableLeft, placeableTop, placeableRight - 1,
                               placeableBottom - 1);
            }
            ScanRecords(data, length, position, bounds);
            if (!bounds.IsValid())
            {
                bounds.AddRect(0, 0, 100, 100);
            }

            width = bounds.maxX - bounds.minX + 1;
            height = bounds.maxY - bounds.minY + 1;
            if (width <= 0)
            {
                width = 1;
            }
            if (height <= 0)
            {
                height = 1;
            }

            Raster raster(width, height);
            raster.Clear(Color(255, 255, 255, 255));

            State state;
            state.offsetX = bounds.minX;
            state.offsetY = bounds.minY;
            if (!PlayRecords(data, length, position, raster, state))
            {
                return false;
            }
            raster.CopyTo(pixels);
            return true;
        }

        /// <summary>把位图编码为 WMF（逐行游程 → RECTANGLE 记录）</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            using namespace MetafileImplementation;
            output.Clear();
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }

            // ---- placeable 头 ----
            WriteU32(output, 0x9AC6CDD7u);
            WriteU16(output, 0);          // hmf
            WriteI16(output, 0);          // left
            WriteI16(output, 0);          // top
            WriteI16(output, width);      // right
            WriteI16(output, height);     // bottom
            WriteU16(output, 1440);       // twips per inch
            WriteU32(output, 0);          // reserved
            WriteU16(output, 0);          // checksum

            // ---- 标准头 ----
            const ASL::SizeType headerStart = output.Count();
            WriteU16(output, 1);          // type = memory
            WriteU16(output, 9);          // header size in words
            WriteU16(output, 0x0300);     // version
            WriteU32(output, 0);          // size in words（回填）
            WriteU16(output, 0);          // number of objects
            WriteU32(output, 0);          // max record size
            WriteU16(output, 0);          // number of parameters

            Collections::List<Byte> records;

            // 画笔：PS_NULL（不描边）
            WriteU32(records, 7);
            WriteU16(records, 0x02FA);    // META_CREATEPENINDIRECT
            WriteU16(records, 5);         // PS_NULL
            WriteU16(records, 1);         // width
            WriteU32(records, 0);         // color

            auto emitBrush = [&records](Color color)
            {
                // GDI 的对象表只有有限槽位：先释放 1 号，再创建（会复用同一槽位）
                WriteU32(records, 4);
                WriteU16(records, 0x01F0);   // META_DELETEOBJECT
                WriteU16(records, 1);
                WriteU32(records, 7);
                WriteU16(records, 0x02FC);   // META_CREATEBRUSHINDIRECT
                WriteU16(records, 0);        // BS_SOLID
                WriteU32(records, ToColorRef(color));
                WriteU16(records, 0);        // hatch
            };
            auto emitSelect = [&records](UInt16 index)
            {
                WriteU32(records, 4);
                WriteU16(records, 0x012D);   // META_SELECTOBJECT
                WriteU16(records, index);
            };
            auto emitRect = [&records](Int32 left, Int32 top, Int32 right, Int32 bottom)
            {
                // 6 字节记录头 + 8 字节参数 = 14 字节 = 7 WORD
                WriteU32(records, 7);
                WriteU16(records, 0x041B);   // META_RECTANGLE
                WriteI16(records, bottom);
                WriteI16(records, right);
                WriteI16(records, top);
                WriteI16(records, left);
            };

            emitBrush(Color(255, 255, 255, 255));
            emitSelect(1);
            emitSelect(0);
            emitRect(0, 0, width, height);

            for (Int32 y = 0; y < height; ++y)
            {
                Int32 x = 0;
                while (x < width)
                {
                    const UInt32 first = pixels[static_cast<ASL::SizeType>(y) *
                                                    static_cast<ASL::SizeType>(width) +
                                                static_cast<ASL::SizeType>(x)] & 0x00FFFFFFu;
                    Int32 runEnd = x + 1;
                    while (runEnd < width)
                    {
                        const UInt32 next = pixels[static_cast<ASL::SizeType>(y) *
                                                       static_cast<ASL::SizeType>(width) +
                                                   static_cast<ASL::SizeType>(runEnd)] & 0x00FFFFFFu;
                        if (next != first)
                        {
                            break;
                        }
                        ++runEnd;
                    }
                    emitBrush(Color(255, static_cast<UInt8>((first >> 16) & 0xFF),
                                    static_cast<UInt8>((first >> 8) & 0xFF),
                                    static_cast<UInt8>(first & 0xFF)));
                    emitSelect(1);
                    emitRect(x, y, runEnd, y + 1);
                    x = runEnd;
                }
            }

            WriteU32(records, 3);
            WriteU16(records, 0x0000);   // EOF

            for (ASL::SizeType i = 0; i < records.Count(); ++i)
            {
                output.PushBack(records[i]);
            }

            const UInt32 totalWords = static_cast<UInt32>(output.Count() / 2);
            output[headerStart + 6] = static_cast<Byte>(totalWords & 0xFF);
            output[headerStart + 7] = static_cast<Byte>((totalWords >> 8) & 0xFF);
            output[headerStart + 8] = static_cast<Byte>((totalWords >> 16) & 0xFF);
            output[headerStart + 9] = static_cast<Byte>((totalWords >> 24) & 0xFF);
        }

        /// <summary>把位图编码为 WMF（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }

    private:
        static void ScanRecords(const Byte* data, ASL::SizeType length, ASL::SizeType start,
                                MetafileImplementation::Bounds& bounds)
        {
            using namespace MetafileImplementation;
            ASL::SizeType position = start;
            while (position + 6 <= length)
            {
                const UInt32 sizeWords = ReadU32(data + position);
                if (sizeWords < 3)
                {
                    break;
                }
                const ASL::SizeType recordSize = static_cast<ASL::SizeType>(sizeWords) * 2;
                if (position + recordSize > length)
                {
                    break;
                }
                const UInt16 function = ReadU16(data + position + 4);
                const Byte* parameters = data + position + 6;
                const ASL::SizeType parameterBytes = recordSize - 6;

                switch (function)
                {
                case 0x041B:
                case 0x0418:
                case 0x0416:
                case 0x061C:
                    if (parameterBytes >= 8)
                    {
                        // GDI 矩形/椭圆的 right/bottom 是排他边界
                        bounds.AddRect(ReadI16(parameters + 6), ReadI16(parameters + 4),
                                       ReadI16(parameters + 2) - 1, ReadI16(parameters) - 1);
                    }
                    break;
                case 0x0213:
                case 0x0214:
                    if (parameterBytes >= 4)
                    {
                        bounds.Add(ReadI16(parameters + 2), ReadI16(parameters));
                    }
                    break;
                case 0x041F:
                    if (parameterBytes >= 8)
                    {
                        bounds.Add(ReadI16(parameters + 6), ReadI16(parameters + 4));
                    }
                    break;
                case 0x0324:
                case 0x0325:
                case 0x0538:
                    if (parameterBytes >= 2)
                    {
                        const Int32 count = ReadI16(parameters);
                        for (Int32 i = 0; i < count && 2 + (i + 1) * 4 <= static_cast<Int32>(parameterBytes); ++i)
                        {
                            bounds.Add(ReadI16(parameters + 2 + i * 4),
                                       ReadI16(parameters + 4 + i * 4));
                        }
                    }
                    break;
                case 0x0521:
                    if (parameterBytes >= 2)
                    {
                        const Int32 count = ReadI16(parameters);
                        const ASL::SizeType stringBytes = static_cast<ASL::SizeType>(count + (count & 1));
                        const ASL::SizeType offset = 2 + stringBytes;
                        if (offset + 4 <= parameterBytes)
                        {
                            const Int32 textY = ReadI16(parameters + offset);
                            const Int32 textX = ReadI16(parameters + offset + 2);
                            bounds.Add(textX, textY);
                            bounds.Add(textX + count * 12, textY + 16);
                        }
                    }
                    break;
                default:
                    break;
                }

                if (function == 0x0000)
                {
                    break;
                }
                position += recordSize;
            }
        }

        static bool PlayRecords(const Byte* data, ASL::SizeType length, ASL::SizeType start,
                                MetafileImplementation::Raster& raster,
                                MetafileImplementation::State& state)
        {
            using namespace MetafileImplementation;

            Collections::List<GdiObject> objects;
            UInt16 selectedPen = 0;
            UInt16 selectedBrush = 0;
            Color textColor(255, 0, 0, 0);
            Float32 currentX = 0.0f;
            Float32 currentY = 0.0f;

            struct SavedDc
            {
                /// <summary>保存 <c>pen</c> 的状态；类型与取值范围见声明。</summary>
                UInt16 pen;
                /// <summary>保存 <c>brush</c> 的状态；类型与取值范围见声明。</summary>
                UInt16 brush;
                /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
                Color text;
                /// <summary>保存 <c>x</c> 的状态；类型与取值范围见声明。</summary>
                Float32 x;
                /// <summary>保存 <c>y</c> 的状态；类型与取值范围见声明。</summary>
                Float32 y;
                /// <summary>保存 <c>transform</c> 的状态；类型与取值范围见声明。</summary>
                State transform;
            };
            Collections::List<SavedDc> stack;

            ASL::SizeType position = start;
            while (position + 6 <= length)
            {
                const UInt32 sizeWords = ReadU32(data + position);
                if (sizeWords < 3)
                {
                    break;
                }
                const ASL::SizeType recordSize = static_cast<ASL::SizeType>(sizeWords) * 2;
                if (position + recordSize > length)
                {
                    break;
                }
                const UInt16 function = ReadU16(data + position + 4);
                const Byte* parameters = data + position + 6;
                const ASL::SizeType parameterBytes = recordSize - 6;

                switch (function)
                {
                case 0x0000:
                    return true;
                case 0x020B:
                    if (parameterBytes >= 4)
                    {
                        state.windowOrgY = ReadI16(parameters);
                        state.windowOrgX = ReadI16(parameters + 2);
                    }
                    break;
                case 0x020C:
                    if (parameterBytes >= 4)
                    {
                        state.windowExtY = ReadI16(parameters);
                        state.windowExtX = ReadI16(parameters + 2);
                    }
                    break;
                case 0x020D:
                    if (parameterBytes >= 4)
                    {
                        state.viewportOrgY = ReadI16(parameters);
                        state.viewportOrgX = ReadI16(parameters + 2);
                    }
                    break;
                case 0x020E:
                    if (parameterBytes >= 4)
                    {
                        state.viewportExtY = ReadI16(parameters);
                        state.viewportExtX = ReadI16(parameters + 2);
                    }
                    break;
                case 0x001E:
                    stack.PushBack(SavedDc{ selectedPen, selectedBrush, textColor, currentX,
                                            currentY, state });
                    break;
                case 0x0127:
                    if (!stack.IsEmpty())
                    {
                        const SavedDc saved = stack[stack.Count() - 1];
                        stack.PopBack();
                        selectedPen = saved.pen;
                        selectedBrush = saved.brush;
                        textColor = saved.text;
                        currentX = saved.x;
                        currentY = saved.y;
                        state = saved.transform;
                    }
                    break;
                case 0x02FA:
                    if (parameterBytes >= 8)
                    {
                        GdiObject object;
                        object.kind = GdiObject::Kind::Pen;
                        object.style = ReadU16(parameters);
                        object.width = static_cast<Float32>(ReadI16(parameters + 2));
                        object.color = FromColorRef(ReadU32(parameters + 4));
                        if (object.width < 1.0f)
                        {
                            object.width = 1.0f;
                        }
                        AddObject(objects, object);
                    }
                    break;
                case 0x02FC:
                    if (parameterBytes >= 8)
                    {
                        GdiObject object;
                        object.kind = GdiObject::Kind::Brush;
                        object.style = ReadU16(parameters);
                        object.color = FromColorRef(ReadU32(parameters + 2));
                        AddObject(objects, object);
                    }
                    break;
                case 0x012D:
                    if (parameterBytes >= 2)
                    {
                        const UInt16 index = ReadU16(parameters);
                        if (index < objects.Count())
                        {
                            if (objects[index].kind == MetafileImplementation::GdiObject::Kind::Pen)
                            {
                                selectedPen = index;
                            }
                            else
                            {
                                selectedBrush = index;
                            }
                        }
                    }
                    break;
                case 0x01F0:
                    if (parameterBytes >= 2)
                    {
                        const UInt16 index = ReadU16(parameters);
                        if (index < objects.Count())
                        {
                            objects[index].kind = GdiObject::Kind::None;
                        }
                    }
                    break;
                case 0x0209:
                    if (parameterBytes >= 4)
                    {
                        textColor = FromColorRef(ReadU32(parameters));
                    }
                    break;
                case 0x041B:
                case 0x061C:
                case 0x0418:
                {
                    if (parameterBytes < 8)
                    {
                        break;
                    }
                    const Int32 bottom = ReadI16(parameters);
                    const Int32 right = ReadI16(parameters + 2);
                    const Int32 top = ReadI16(parameters + 4);
                    const Int32 left = ReadI16(parameters + 6);
                    const Int32 x0 = static_cast<Int32>(std::floor(
                        state.MapX(static_cast<Float32>(left < right ? left : right)) + 0.5f));
                    const Int32 y0 = static_cast<Int32>(std::floor(
                        state.MapY(static_cast<Float32>(top < bottom ? top : bottom)) + 0.5f));
                    const Int32 x1 = static_cast<Int32>(std::floor(
                        state.MapX(static_cast<Float32>(left < right ? right : left)) + 0.5f));
                    const Int32 y1 = static_cast<Int32>(std::floor(
                        state.MapY(static_cast<Float32>(top < bottom ? bottom : top)) + 0.5f));
                    if (x1 <= x0 || y1 <= y0)
                    {
                        break;
                    }
                    const Color fill = CurrentBrush(objects, selectedBrush);
                    if (function == 0x0418)
                    {
                        raster.FillEllipse(x0, y0, x1, y1, fill);
                        if (HasStroke(objects, selectedPen))
                        {
                            raster.EllipseOutline(x0, y0, x1, y1,
                                                  CurrentPenColor(objects, selectedPen));
                        }
                    }
                    else
                    {
                        raster.FillRect(x0, y0, x1, y1, fill);
                        if (HasStroke(objects, selectedPen))
                        {
                            const Color stroke = CurrentPenColor(objects, selectedPen);
                            raster.Line(x0, y0, x1 - 1, y0, stroke);
                            raster.Line(x0, y1 - 1, x1 - 1, y1 - 1, stroke);
                            raster.Line(x0, y0, x0, y1 - 1, stroke);
                            raster.Line(x1 - 1, y0, x1 - 1, y1 - 1, stroke);
                        }
                    }
                    break;
                }
                case 0x0214:
                    if (parameterBytes >= 4)
                    {
                        currentX = state.MapX(static_cast<Float32>(ReadI16(parameters + 2)));
                        currentY = state.MapY(static_cast<Float32>(ReadI16(parameters)));
                    }
                    break;
                case 0x0213:
                    if (parameterBytes >= 4)
                    {
                        const Float32 x = state.MapX(static_cast<Float32>(ReadI16(parameters + 2)));
                        const Float32 y = state.MapY(static_cast<Float32>(ReadI16(parameters)));
                        if (HasStroke(objects, selectedPen))
                        {
                            raster.Line(static_cast<Int32>(std::floor(currentX + 0.5f)),
                                        static_cast<Int32>(std::floor(currentY + 0.5f)),
                                        static_cast<Int32>(std::floor(x + 0.5f)),
                                        static_cast<Int32>(std::floor(y + 0.5f)),
                                        CurrentPenColor(objects, selectedPen));
                        }
                        currentX = x;
                        currentY = y;
                    }
                    break;
                case 0x0324:
                case 0x0325:
                {
                    if (parameterBytes < 2)
                    {
                        break;
                    }
                    const Int32 count = ReadI16(parameters);
                    Collections::List<Point> points;
                    for (Int32 i = 0; i < count &&
                                    2 + (i + 1) * 4 <= static_cast<Int32>(parameterBytes); ++i)
                    {
                        const Float32 x = state.MapX(static_cast<Float32>(ReadI16(parameters + 2 + i * 4)));
                        const Float32 y = state.MapY(static_cast<Float32>(ReadI16(parameters + 4 + i * 4)));
                        points.PushBack(Point(static_cast<Int32>(std::floor(x + 0.5f)),
                                              static_cast<Int32>(std::floor(y + 0.5f))));
                    }
                    if (points.Count() < 2)
                    {
                        break;
                    }
                    if (function == 0x0324)
                    {
                        raster.FillPolygon(points, CurrentBrush(objects, selectedBrush));
                    }
                    if (HasStroke(objects, selectedPen))
                    {
                        raster.DrawPolyline(points, CurrentPenColor(objects, selectedPen),
                                            function == 0x0324);
                    }
                    break;
                }
                case 0x041F:
                    if (parameterBytes >= 8)
                    {
                        const Color color = FromColorRef(ReadU32(parameters));
                        raster.SetPixel(
                            static_cast<Int32>(std::floor(
                                state.MapX(static_cast<Float32>(ReadI16(parameters + 6))) + 0.5f)),
                            static_cast<Int32>(std::floor(
                                state.MapY(static_cast<Float32>(ReadI16(parameters + 4))) + 0.5f)),
                            color);
                    }
                    break;
                case 0x0521:
                {
                    if (parameterBytes < 2)
                    {
                        break;
                    }
                    const Int32 count = ReadI16(parameters);
                    if (count <= 0)
                    {
                        break;
                    }
                    StringBuilder builder;
                    for (Int32 i = 0; i < count && 2 + static_cast<ASL::SizeType>(i) < parameterBytes; ++i)
                    {
                        builder.Append(static_cast<char>(parameters[2 + i]));
                    }
                    const ASL::SizeType stringBytes = static_cast<ASL::SizeType>(count + (count & 1));
                    const ASL::SizeType offset = 2 + stringBytes;
                    if (offset + 4 <= parameterBytes)
                    {
                        const Int32 textY = ReadI16(parameters + offset);
                        const Int32 textX = ReadI16(parameters + offset + 2);
                        raster.DrawText(
                            static_cast<Int32>(std::floor(
                                state.MapX(static_cast<Float32>(textX)) + 0.5f)),
                            static_cast<Int32>(std::floor(
                                state.MapY(static_cast<Float32>(textY)) + 0.5f)),
                            builder.ToString(), textColor, 2);
                    }
                    break;
                }
                case 0x0A32:
                {
                    if (parameterBytes < 8)
                    {
                        break;
                    }
                    const Int32 textY = ReadI16(parameters);
                    const Int32 textX = ReadI16(parameters + 2);
                    const Int32 count = ReadI16(parameters + 4);
                    StringBuilder builder;
                    for (Int32 i = 0; i < count && 8 + static_cast<ASL::SizeType>(i) < parameterBytes; ++i)
                    {
                        builder.Append(static_cast<char>(parameters[8 + i]));
                    }
                    raster.DrawText(
                        static_cast<Int32>(std::floor(
                            state.MapX(static_cast<Float32>(textX)) + 0.5f)),
                        static_cast<Int32>(std::floor(
                            state.MapY(static_cast<Float32>(textY)) + 0.5f)),
                        builder.ToString(), textColor, 2);
                    break;
                }
                default:
                    break;
                }

                position += recordSize;
            }
            return true;
        }

        [[nodiscard]] static Color CurrentBrush(
            const Collections::List<MetafileImplementation::GdiObject>& objects, UInt16 index)
        {
            if (index < objects.Count() && objects[index].kind == MetafileImplementation::GdiObject::Kind::Brush)
            {
                return objects[index].color;
            }
            return Color(255, 255, 255, 255);
        }

        [[nodiscard]] static bool HasStroke(
            const Collections::List<MetafileImplementation::GdiObject>& objects, UInt16 index)
        {
            if (index >= objects.Count() || objects[index].kind != MetafileImplementation::GdiObject::Kind::Pen)
            {
                return false;
            }
            return objects[index].style != 5;   // PS_NULL
        }

        [[nodiscard]] static Color CurrentPenColor(
            const Collections::List<MetafileImplementation::GdiObject>& objects, UInt16 index)
        {
            if (index < objects.Count() && objects[index].kind == MetafileImplementation::GdiObject::Kind::Pen)
            {
                return objects[index].color;
            }
            return Color(255, 0, 0, 0);
        }
    };

    // ========================================================================
    //  EmfCodec
    // ========================================================================
    /// <summary>类型 <c>EmfCodec</c>：职责与用法见下列公开成员。</summary>
    class EmfCodec
    {
    public:
        /// <summary>函数 <c>Decode</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length, Int32& width,
                                         Int32& height, Collections::List<UInt32>& pixels)
        {
            using namespace MetafileImplementation;
            if (data == nullptr || length < 88)
            {
                return false;
            }
            if (ReadU32(data) != 1)
            {
                return false;   // EMR_HEADER
            }
            const UInt32 headerSize = ReadU32(data + 4);
            if (headerSize < 88 || headerSize > length)
            {
                return false;
            }
            const Int32 boundsLeft = ReadI32(data + 8);
            const Int32 boundsTop = ReadI32(data + 12);
            const Int32 boundsRight = ReadI32(data + 16);
            const Int32 boundsBottom = ReadI32(data + 20);

            width = boundsRight - boundsLeft + 1;
            height = boundsBottom - boundsTop + 1;
            if (width <= 0)
            {
                width = 1;
            }
            if (height <= 0)
            {
                height = 1;
            }

            Raster raster(width, height);
            raster.Clear(Color(255, 255, 255, 255));
            if (!PlayRecords(data, length, headerSize, raster, boundsLeft, boundsTop))
            {
                return false;
            }
            raster.CopyTo(pixels);
            return true;
        }

        /// <summary>把位图写成 EMF（HEADER + STRETCHDIBITS + EOF）</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            using namespace MetafileImplementation;
            output.Clear();
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }

            const Int32 rowStride = ((width * 3) + 3) & ~3;
            Collections::List<Byte> bitmapInfo;
            WriteU32(bitmapInfo, 40);
            WriteI32(bitmapInfo, width);
            WriteI32(bitmapInfo, height);
            WriteU16(bitmapInfo, 1);
            WriteU16(bitmapInfo, 24);
            WriteU32(bitmapInfo, 0);
            WriteU32(bitmapInfo, static_cast<UInt32>(rowStride) * static_cast<UInt32>(height));
            WriteI32(bitmapInfo, 2835);
            WriteI32(bitmapInfo, 2835);
            WriteU32(bitmapInfo, 0);
            WriteU32(bitmapInfo, 0);

            Collections::List<Byte> bits;
            bits.Reserve(static_cast<ASL::SizeType>(rowStride) * static_cast<ASL::SizeType>(height));
            for (Int32 y = height - 1; y >= 0; --y)
            {
                const ASL::SizeType rowStart = bits.Count();
                for (Int32 x = 0; x < width; ++x)
                {
                    const UInt32 color = pixels[static_cast<ASL::SizeType>(y) *
                                                    static_cast<ASL::SizeType>(width) +
                                                static_cast<ASL::SizeType>(x)];
                    bits.PushBack(static_cast<Byte>(color & 0xFF));
                    bits.PushBack(static_cast<Byte>((color >> 8) & 0xFF));
                    bits.PushBack(static_cast<Byte>((color >> 16) & 0xFF));
                }
                while (bits.Count() - rowStart < static_cast<ASL::SizeType>(rowStride))
                {
                    bits.PushBack(0);
                }
            }

            Collections::List<Byte> record;
            const UInt32 recordSize = static_cast<UInt32>(80 + bitmapInfo.Count() + bits.Count());
            WriteU32(record, 81);                                  // EMR_STRETCHDIBITS
            WriteU32(record, recordSize);
            WriteI32(record, 0);
            WriteI32(record, 0);
            WriteI32(record, width - 1);
            WriteI32(record, height - 1);
            WriteI32(record, 0);                                   // xDest
            WriteI32(record, 0);                                   // yDest
            WriteI32(record, 0);                                   // xSrc
            WriteI32(record, 0);                                   // ySrc
            WriteI32(record, width);                               // cxSrc
            WriteI32(record, height);                              // cySrc
            WriteU32(record, 80);                                  // offBmiSrc
            WriteU32(record, static_cast<UInt32>(bitmapInfo.Count()));
            WriteU32(record, static_cast<UInt32>(80 + bitmapInfo.Count()));
            WriteU32(record, static_cast<UInt32>(bits.Count()));
            WriteU32(record, 0);                                   // iUsageSrc
            WriteU32(record, 0x00CC0020u);                         // SRCCOPY
            WriteI32(record, width);                               // cxDest
            WriteI32(record, height);                              // cyDest
            for (ASL::SizeType i = 0; i < bitmapInfo.Count(); ++i)
            {
                record.PushBack(bitmapInfo[i]);
            }
            for (ASL::SizeType i = 0; i < bits.Count(); ++i)
            {
                record.PushBack(bits[i]);
            }

            Collections::List<Byte> eof;
            WriteU32(eof, 14);
            WriteU32(eof, 20);
            WriteU32(eof, 0);
            WriteU32(eof, 0);
            WriteU32(eof, 20);

            const UInt32 totalSize = static_cast<UInt32>(88 + recordSize + eof.Count());

            WriteU32(output, 1);                                   // EMR_HEADER
            WriteU32(output, 88);
            WriteI32(output, 0);
            WriteI32(output, 0);
            WriteI32(output, width - 1);
            WriteI32(output, height - 1);
            WriteI32(output, 0);
            WriteI32(output, 0);
            WriteI32(output, width * 2540 / 96);
            WriteI32(output, height * 2540 / 96);
            WriteU32(output, 0x464D4520u);                         // " EMF"
            WriteU32(output, 0x10000);                             // version
            WriteU32(output, totalSize);                           // nBytes
            WriteU32(output, 2);                                   // nRecords
            WriteU16(output, 1);                                   // nHandles
            WriteU16(output, 0);                                   // sReserved
            WriteU32(output, 0);                                   // nDescription
            WriteU32(output, 0);                                   // offDescription
            WriteU32(output, 0);                                   // nPalEntries
            WriteI32(output, width);                               // szlDevice.cx
            WriteI32(output, height);                              // szlDevice.cy
            WriteI32(output, width * 2540 / 96);
            WriteI32(output, height * 2540 / 96);

            for (ASL::SizeType i = 0; i < record.Count(); ++i)
            {
                output.PushBack(record[i]);
            }
            for (ASL::SizeType i = 0; i < eof.Count(); ++i)
            {
                output.PushBack(eof[i]);
            }
        }

        /// <summary>把位图写成 EMF（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }

    private:
        /// <summary>类型 <c>Transform</c>：职责与用法见下列公开成员。</summary>
        struct Transform
        {
            /// <summary>保存 <c>m11</c> 的状态；类型与取值范围见声明。</summary>
            Float32 m11 = 1.0f;
            /// <summary>保存 <c>m12</c> 的状态；类型与取值范围见声明。</summary>
            Float32 m12 = 0.0f;
            /// <summary>保存 <c>m21</c> 的状态；类型与取值范围见声明。</summary>
            Float32 m21 = 0.0f;
            /// <summary>保存 <c>m22</c> 的状态；类型与取值范围见声明。</summary>
            Float32 m22 = 1.0f;
            /// <summary>保存 <c>dx</c> 的状态；类型与取值范围见声明。</summary>
            Float32 dx = 0.0f;
            /// <summary>保存 <c>dy</c> 的状态；类型与取值范围见声明。</summary>
            Float32 dy = 0.0f;
        };

        [[nodiscard]] static bool PlayRecords(const Byte* data, ASL::SizeType length, ASL::SizeType start,
                                              MetafileImplementation::Raster& raster, Int32 offsetX,
                                              Int32 offsetY)
        {
            using namespace MetafileImplementation;

            Collections::List<GdiObject> objects;
            UInt32 selectedPen = 0;
            UInt32 selectedBrush = 0;
            Color textColor(255, 0, 0, 0);
            Float32 currentX = 0.0f;
            Float32 currentY = 0.0f;
            Transform transform;

            struct SavedDc
            {
                /// <summary>保存 <c>pen</c> 的状态；类型与取值范围见声明。</summary>
                UInt32 pen;
                /// <summary>保存 <c>brush</c> 的状态；类型与取值范围见声明。</summary>
                UInt32 brush;
                /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
                Color text;
                /// <summary>保存 <c>x</c> 的状态；类型与取值范围见声明。</summary>
                Float32 x;
                /// <summary>保存 <c>y</c> 的状态；类型与取值范围见声明。</summary>
                Float32 y;
                /// <summary>保存 <c>transform</c> 的状态；类型与取值范围见声明。</summary>
                Transform transform;
            };
            Collections::List<SavedDc> stack;

            auto mapX = [&](Float32 x, Float32 y) -> Int32
            {
                const Float32 mapped = x * transform.m11 + y * transform.m21 + transform.dx;
                return static_cast<Int32>(std::floor(mapped - static_cast<Float32>(offsetX) + 0.5f));
            };
            auto mapY = [&](Float32 x, Float32 y) -> Int32
            {
                const Float32 mapped = x * transform.m12 + y * transform.m22 + transform.dy;
                return static_cast<Int32>(std::floor(mapped - static_cast<Float32>(offsetY) + 0.5f));
            };

            ASL::SizeType position = start;
            while (position + 8 <= length)
            {
                const UInt32 recordType = ReadU32(data + position);
                const UInt32 recordSize = ReadU32(data + position + 4);
                if (recordSize < 8 || position + recordSize > length)
                {
                    break;
                }
                const Byte* parameters = data + position + 8;
                const ASL::SizeType parameterBytes = recordSize - 8;

                switch (recordType)
                {
                case 14:   // EMR_EOF
                    return true;

                case 9: case 10: case 11: case 12: case 16: case 17: case 18: case 19:
                case 20: case 22: case 58:
                    break;   // 映射模式 / 窗口原点等，保持 1:1

                case 24:   // SETTEXTCOLOR
                    if (parameterBytes >= 4)
                    {
                        textColor = FromColorRef(ReadU32(parameters));
                    }
                    break;

                case 35:   // SETWORLDTRANSFORM
                    if (parameterBytes >= 24)
                    {
                        transform.m11 = ReadI32(parameters) / 65536.0f;
                        transform.m12 = ReadI32(parameters + 4) / 65536.0f;
                        transform.m21 = ReadI32(parameters + 8) / 65536.0f;
                        transform.m22 = ReadI32(parameters + 12) / 65536.0f;
                        transform.dx = ReadI32(parameters + 16) / 65536.0f;
                        transform.dy = ReadI32(parameters + 20) / 65536.0f;
                    }
                    break;
                case 36:   // MODIFYWORLDTRANSFORM
                    if (parameterBytes >= 28)
                    {
                        Transform next;
                        next.m11 = ReadI32(parameters) / 65536.0f;
                        next.m12 = ReadI32(parameters + 4) / 65536.0f;
                        next.m21 = ReadI32(parameters + 8) / 65536.0f;
                        next.m22 = ReadI32(parameters + 12) / 65536.0f;
                        next.dx = ReadI32(parameters + 16) / 65536.0f;
                        next.dy = ReadI32(parameters + 20) / 65536.0f;
                        const UInt32 mode = ReadU32(parameters + 24);
                        transform = mode == 1 ? Transform() : next;   // MWT_IDENTITY
                    }
                    break;

                case 33:   // SAVEDC
                    stack.PushBack(SavedDc{ selectedPen, selectedBrush, textColor, currentX,
                                            currentY, transform });
                    break;
                case 34:   // RESTOREDC
                    if (!stack.IsEmpty())
                    {
                        const SavedDc saved = stack[stack.Count() - 1];
                        stack.PopBack();
                        selectedPen = saved.pen;
                        selectedBrush = saved.brush;
                        textColor = saved.text;
                        currentX = saved.x;
                        currentY = saved.y;
                        transform = saved.transform;
                    }
                    break;

                case 38:   // CREATEPEN: ihPen, LOGPEN{style, POINTL width, color}
                    if (parameterBytes >= 20)
                    {
                        GdiObject object;
                        object.kind = GdiObject::Kind::Pen;
                        object.style = static_cast<UInt16>(ReadU32(parameters + 4));
                        object.width = static_cast<Float32>(ReadI32(parameters + 8));
                        object.color = FromColorRef(ReadU32(parameters + 16));
                        if (object.width < 1.0f)
                        {
                            object.width = 1.0f;
                        }
                        AddObject(objects, object);
                    }
                    break;
                case 39:   // CREATEBRUSHINDIRECT: ihBrush, LOGBRUSH{style, color, hatch}
                    if (parameterBytes >= 16)
                    {
                        GdiObject object;
                        object.kind = GdiObject::Kind::Brush;
                        object.style = static_cast<UInt16>(ReadU32(parameters + 4));
                        object.color = FromColorRef(ReadU32(parameters + 8));
                        AddObject(objects, object);
                    }
                    break;
                case 95:   // EXTCREATEPEN
                    if (parameterBytes >= 44)
                    {
                        GdiObject object;
                        object.kind = GdiObject::Kind::Pen;
                        // ihPen(4) offBmi(4) cbBmi(4) offBits(4) cbBits(4) → EXTLOGPEN 从 +20 开始
                        object.style = static_cast<UInt16>(ReadU32(parameters + 20));
                        object.width = static_cast<Float32>(ReadI32(parameters + 24));
                        object.color = FromColorRef(ReadU32(parameters + 32));
                        if (object.width < 1.0f)
                        {
                            object.width = 1.0f;
                        }
                        AddObject(objects, object);
                    }
                    break;
                case 37:   // SELECTOBJECT
                    if (parameterBytes >= 4)
                    {
                        const UInt32 index = ReadU32(parameters);
                        if (index < objects.Count())
                        {
                            if (objects[index].kind == MetafileImplementation::GdiObject::Kind::Pen)
                            {
                                selectedPen = index;
                            }
                            else
                            {
                                selectedBrush = index;
                            }
                        }
                    }
                    break;
                case 40:   // DELETEOBJECT
                    if (parameterBytes >= 4)
                    {
                        const UInt32 index = ReadU32(parameters);
                        if (index < objects.Count())
                        {
                            objects[index].kind = GdiObject::Kind::None;
                        }
                    }
                    break;

                case 42:   // ELLIPSE
                case 43:   // RECTANGLE
                case 44:   // ROUNDRECT
                {
                    if (parameterBytes < 16)
                    {
                        break;
                    }
                    const Int32 left = ReadI32(parameters);
                    const Int32 top = ReadI32(parameters + 4);
                    const Int32 right = ReadI32(parameters + 8);
                    const Int32 bottom = ReadI32(parameters + 12);
                    const Int32 x0 = mapX(static_cast<Float32>(left), static_cast<Float32>(top));
                    const Int32 y0 = mapY(static_cast<Float32>(left), static_cast<Float32>(top));
                    const Int32 x1 = mapX(static_cast<Float32>(right), static_cast<Float32>(bottom));
                    const Int32 y1 = mapY(static_cast<Float32>(right), static_cast<Float32>(bottom));
                    if (x1 <= x0 || y1 <= y0)
                    {
                        break;
                    }
                    const Color fill = CurrentBrush(objects, selectedBrush);
                    if (recordType == 42)
                    {
                        raster.FillEllipse(x0, y0, x1, y1, fill);
                        if (HasStroke(objects, selectedPen))
                        {
                            raster.EllipseOutline(x0, y0, x1, y1,
                                                  CurrentPenColor(objects, selectedPen));
                        }
                    }
                    else
                    {
                        raster.FillRect(x0, y0, x1, y1, fill);
                        if (HasStroke(objects, selectedPen))
                        {
                            const Color stroke = CurrentPenColor(objects, selectedPen);
                            raster.Line(x0, y0, x1 - 1, y0, stroke);
                            raster.Line(x0, y1 - 1, x1 - 1, y1 - 1, stroke);
                            raster.Line(x0, y0, x0, y1 - 1, stroke);
                            raster.Line(x1 - 1, y0, x1 - 1, y1 - 1, stroke);
                        }
                    }
                    break;
                }

                case 27:   // MOVETOEX
                    if (parameterBytes >= 8)
                    {
                        currentX = static_cast<Float32>(ReadI32(parameters));
                        currentY = static_cast<Float32>(ReadI32(parameters + 4));
                    }
                    break;
                case 54:   // LINETO
                    if (parameterBytes >= 8)
                    {
                        const Float32 x = static_cast<Float32>(ReadI32(parameters));
                        const Float32 y = static_cast<Float32>(ReadI32(parameters + 4));
                        if (HasStroke(objects, selectedPen))
                        {
                            raster.Line(mapX(currentX, currentY), mapY(currentX, currentY),
                                        mapX(x, y), mapY(x, y),
                                        CurrentPenColor(objects, selectedPen));
                        }
                        currentX = x;
                        currentY = y;
                    }
                    break;

                case 15:   // SETPIXELV
                    if (parameterBytes >= 12)
                    {
                        const Float32 x = static_cast<Float32>(ReadI32(parameters));
                        const Float32 y = static_cast<Float32>(ReadI32(parameters + 4));
                        raster.SetPixel(mapX(x, y), mapY(x, y),
                                        FromColorRef(ReadU32(parameters + 8)));
                    }
                    break;

                case 2:    // POLYBEZIER（按折线近似）
                case 3:    // POLYGON
                case 4:    // POLYLINE
                case 86:   // POLYGON16
                case 87:   // POLYLINE16
                {
                    if (parameterBytes < 20)
                    {
                        break;
                    }
                    const UInt32 count = ReadU32(parameters + 16);
                    const bool wide = recordType < 86;
                    Collections::List<Point> points;
                    for (UInt32 i = 0; i < count; ++i)
                    {
                        const ASL::SizeType offset = 20 + static_cast<ASL::SizeType>(i) * (wide ? 8 : 4);
                        if (offset + (wide ? 8 : 4) > parameterBytes)
                        {
                            break;
                        }
                        const Float32 x = wide
                                              ? static_cast<Float32>(ReadI32(parameters + offset))
                                              : static_cast<Float32>(ReadI16(parameters + offset));
                        const Float32 y = wide
                                              ? static_cast<Float32>(ReadI32(parameters + offset + 4))
                                              : static_cast<Float32>(ReadI16(parameters + offset + 2));
                        points.PushBack(Point(mapX(x, y), mapY(x, y)));
                    }
                    if (points.Count() < 2)
                    {
                        break;
                    }
                    const bool filled = recordType == 3 || recordType == 86;
                    if (filled)
                    {
                        raster.FillPolygon(points, CurrentBrush(objects, selectedBrush));
                    }
                    if (HasStroke(objects, selectedPen))
                    {
                        raster.DrawPolyline(points, CurrentPenColor(objects, selectedPen), filled);
                    }
                    break;
                }

                case 84:   // EXTTEXTOUTW
                case 83:   // EXTTEXTOUTA
                {
                    if (parameterBytes < 40)
                    {
                        break;
                    }
                    const Int32 refX = ReadI32(parameters + 16);
                    const Int32 refY = ReadI32(parameters + 20);
                    const UInt32 charCount = ReadU32(parameters + 24);
                    const UInt32 offString = ReadU32(parameters + 28);
                    StringBuilder builder;
                    for (UInt32 i = 0; i < charCount; ++i)
                    {
                        if (recordType == 84)
                        {
                            const ASL::SizeType offset = static_cast<ASL::SizeType>(offString) + i * 2;
                            if (offset + 2 > recordSize)
                            {
                                break;
                            }
                            const UInt16 codeUnit = ReadU16(data + position + offset);
                            builder.Append(codeUnit < 0x80 ? static_cast<char>(codeUnit) : '?');
                        }
                        else
                        {
                            const ASL::SizeType offset = static_cast<ASL::SizeType>(offString) + i;
                            if (offset + 1 > recordSize)
                            {
                                break;
                            }
                            builder.Append(static_cast<char>(data[position + offset]));
                        }
                    }
                    raster.DrawText(mapX(static_cast<Float32>(refX), static_cast<Float32>(refY)),
                                    mapY(static_cast<Float32>(refX), static_cast<Float32>(refY)),
                                    builder.ToString(), textColor, 2);
                    break;
                }

                case 81:   // STRETCHDIBITS
                {
                    if (parameterBytes < 72)
                    {
                        break;
                    }
                    const Int32 xDest = ReadI32(parameters + 16);
                    const Int32 yDest = ReadI32(parameters + 20);
                    const UInt32 offBmi = ReadU32(parameters + 40);
                    const UInt32 cbBmi = ReadU32(parameters + 44);
                    const UInt32 offBits = ReadU32(parameters + 48);
                    const UInt32 cbBits = ReadU32(parameters + 52);
                    if (cbBmi < 40 || offBmi + cbBmi > recordSize ||
                        offBits + cbBits > recordSize)
                    {
                        break;
                    }
                    const Byte* bmi = data + position + static_cast<ASL::SizeType>(offBmi);
                    const Int32 dibWidth = ReadI32(bmi + 4);
                    const Int32 dibHeight = ReadI32(bmi + 8);
                    const UInt16 bitCount = ReadU16(bmi + 14);
                    const UInt32 compression = ReadU32(bmi + 16);
                    if (dibWidth <= 0 || dibHeight == 0 || compression != 0)
                    {
                        break;
                    }
                    if (bitCount != 24 && bitCount != 32)
                    {
                        break;
                    }
                    const Byte* pixels = data + position + static_cast<ASL::SizeType>(offBits);
                    const bool topDown = dibHeight < 0;
                    const Int32 rows = topDown ? -dibHeight : dibHeight;
                    const Int32 stride = ((dibWidth * bitCount + 31) / 32) * 4;
                    for (Int32 row = 0; row < rows; ++row)
                    {
                        const Int32 sourceRow = topDown ? row : (rows - 1 - row);
                        const Byte* line = pixels + static_cast<ASL::SizeType>(sourceRow) *
                                                       static_cast<ASL::SizeType>(stride);
                        for (Int32 column = 0; column < dibWidth; ++column)
                        {
                            const Byte* pixel = line + column * (bitCount / 8);
                            raster.SetPixel(xDest + column, yDest + row,
                                            Color(255, pixel[2], pixel[1], pixel[0]));
                        }
                    }
                    break;
                }

                default:
                    break;
                }

                position += recordSize;
            }
            return true;
        }

        [[nodiscard]] static Color CurrentBrush(
            const Collections::List<MetafileImplementation::GdiObject>& objects, UInt32 index)
        {
            if (index < objects.Count() && objects[index].kind == MetafileImplementation::GdiObject::Kind::Brush)
            {
                return objects[index].color;
            }
            return Color(255, 255, 255, 255);
        }

        [[nodiscard]] static bool HasStroke(
            const Collections::List<MetafileImplementation::GdiObject>& objects, UInt32 index)
        {
            if (index >= objects.Count() || objects[index].kind != MetafileImplementation::GdiObject::Kind::Pen)
            {
                return false;
            }
            return objects[index].style != 5;   // PS_NULL
        }

        [[nodiscard]] static Color CurrentPenColor(
            const Collections::List<MetafileImplementation::GdiObject>& objects, UInt32 index)
        {
            if (index < objects.Count() && objects[index].kind == MetafileImplementation::GdiObject::Kind::Pen)
            {
                return objects[index].color;
            }
            return Color(255, 0, 0, 0);
        }
    };

}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
