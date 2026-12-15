#pragma once

// ============================================================================
//  ASL/Drawing/Drawing2D/Region.h
//  区域 —— 对应 System.Drawing.Region
//
//  表示方式
//  --------------------------------------------------------------------------
//  用一张 1 位/像素的掩码表示任意形状（宽高由内容范围决定，另有 origin
//  偏移支持负坐标）。布尔运算逐像素求值——这对图标、控件裁剪这类典型用途
//  足够快，也避免了扫描线算法的边界情况。
//
//  支持
//  --------------------------------------------------------------------------
//  * 构造：空区域 / 矩形 / 浮点矩形 / GraphicsPath
//  * 布尔：Union / Intersect / Except / Xor / Complement
//  * 查询：IsVisible(x,y) / GetBounds() / GetRegionScans() / IsEmpty()
//  * 变换：Translate / Clone / Equals
//
//  差异
//  --------------------------------------------------------------------------
//  * 不支持 MakeInfinite 的"无限大"语义：IsInfinite() 恒为 false，需要
//    "全屏"时请用目标位图的矩形构造；
//  * 没有 Transform(Matrix)（本库没有 Matrix 类型）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "GraphicsPath.h"

#include <cmath>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Drawing2D
{
    /// <summary>类型 <c>Region</c>：职责与用法见下列公开成员。</summary>
    class Region
    {
    public:
        /// <summary>提供 <c>Region</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Region() = default;

        /// <summary>提供 <c>Region</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Region(const Rectangle& rectangle)
        {
            FromRectangle(rectangle);
        }

        /// <summary>提供 <c>Region</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Region(const RectangleF& rectangle)
        {
            FromRectangleF(rectangle);
        }

        /// <summary>提供 <c>Region</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Region(const GraphicsPath& path)
        {
            const Collections::List<Collections::List<PointF>> figures = path.Flatten();
            if (figures.IsEmpty())
            {
                return;
            }
            RectangleF bounds = path.GetBounds();
            const Int32 clipOriginX = static_cast<Int32>(std::floor(bounds.X));
            const Int32 clipOriginY = static_cast<Int32>(std::floor(bounds.Y));
            const Int32 clipWidth = static_cast<Int32>(std::ceil(bounds.Width)) + 2;
            const Int32 clipHeight = static_cast<Int32>(std::ceil(bounds.Height)) + 2;
            if (clipWidth <= 0 || clipHeight <= 0)
            {
                return;
            }
            Allocate(clipOriginX, clipOriginY, clipWidth, clipHeight);

            // 逐像素判断是否在任一图元内（奇偶规则，与 Alternate 一致）
            for (Int32 y = 0; y < clipHeight; ++y)
            {
                for (Int32 x = 0; x < clipWidth; ++x)
                {
                    const Float32 px = static_cast<Float32>(clipOriginX + x) + 0.5f;
                    const Float32 py = static_cast<Float32>(clipOriginY + y) + 0.5f;
                    Int32 crossings = 0;
                    for (ASL::SizeType f = 0; f < figures.Count(); ++f)
                    {
                        const Collections::List<PointF>& figure = figures[f];
                        for (ASL::SizeType i = 0; i < figure.Count(); ++i)
                        {
                            const PointF& a = figure[i];
                            const PointF& b = figure[(i + 1) % figure.Count()];
                            if (((a.Y > py) != (b.Y > py)))
                            {
                                const Float32 t = (py - a.Y) / (b.Y - a.Y);
                                if (px < a.X + t * (b.X - a.X))
                                {
                                    ++crossings;
                                }
                            }
                        }
                    }
                    if ((crossings & 1) != 0)
                    {
                        Set(x, y, true);
                    }
                }
            }
            Trim();
        }

        // ---- 状态 ----------------------------------------------------------
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return bits.IsEmpty(); }
        /// <summary>判断 <c>IsInfinite</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsInfinite() const noexcept { return false; }

        /// <summary>获取 <c>GetBounds</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Rectangle GetBounds() const
        {
            if (bits.IsEmpty())
            {
                return Rectangle(0, 0, 0, 0);
            }
            return Rectangle(originX, originY, width, height);
        }

        /// <summary>判断 <c>IsVisible</c> 描述的条件是否成立。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsVisible(Int32 x, Int32 y) const
        {
            if (bits.IsEmpty())
            {
                return false;
            }
            const Int32 localX = x - originX;
            const Int32 localY = y - originY;
            if (localX < 0 || localY < 0 || localX >= width || localY >= height)
            {
                return false;
            }
            return Get(localX, localY);
        }

        /// <summary>判断 <c>IsVisible</c> 描述的条件是否成立。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsVisible(Float32 x, Float32 y) const
        {
            return IsVisible(static_cast<Int32>(std::floor(x)), static_cast<Int32>(std::floor(y)));
        }

        /// <summary>按行合并成矩形列表（对应 Region.GetRegionScans）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Collections::List<Rectangle> GetRegionScans() const
        {
            Collections::List<Rectangle> scans;
            if (bits.IsEmpty())
            {
                return scans;
            }
            for (Int32 y = 0; y < height; ++y)
            {
                Int32 runStart = -1;
                for (Int32 x = 0; x <= width; ++x)
                {
                    const bool inside = x < width && Get(x, y);
                    if (inside && runStart < 0)
                    {
                        runStart = x;
                    }
                    else if (!inside && runStart >= 0)
                    {
                        scans.PushBack(Rectangle(originX + runStart, originY + y, x - runStart, 1));
                        runStart = -1;
                    }
                }
            }
            return scans;
        }

        // ---- 布尔运算 ------------------------------------------------------
        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Union(const Region& other)
        {
            if (other.IsEmpty())
            {
                return;
            }
            if (IsEmpty())
            {
                *this = other;
                return;
            }
            Combine(other, [](bool left, bool right) { return left || right; });
        }

        /// <summary>提供 <c>Intersect</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Intersect(const Region& other)
        {
            if (IsEmpty() || other.IsEmpty())
            {
                Clear();
                return;
            }
            Combine(other, [](bool left, bool right) { return left && right; });
        }

        /// <summary>提供 <c>Except</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Except(const Region& other)
        {
            if (IsEmpty())
            {
                return;
            }
            if (other.IsEmpty())
            {
                return;
            }
            Combine(other, [](bool left, bool right) { return left && !right; });
        }

        /// <summary>提供 <c>Xor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Xor(const Region& other)
        {
            if (IsEmpty())
            {
                *this = other;
                return;
            }
            if (other.IsEmpty())
            {
                return;
            }
            Combine(other, [](bool left, bool right) { return left != right; });
        }

        /// <summary>提供 <c>Complement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complement(const Region& other)
        {
            if (other.IsEmpty())
            {
                return;
            }
            Combine(other, [](bool left, bool right) { return !left && right; });
        }

        // ---- 变换 ----------------------------------------------------------
        /// <summary>提供 <c>Translate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="dx">其类型与用途由方法签名决定。</param>
        /// <param name="dy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Translate(Int32 dx, Int32 dy) noexcept
        {
            originX += dx;
            originY += dy;
        }

        /// <summary>提供 <c>Translate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="dx">其类型与用途由方法签名决定。</param>
        /// <param name="dy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Translate(Float32 dx, Float32 dy) noexcept
        {
            Translate(static_cast<Int32>(std::floor(dx)), static_cast<Int32>(std::floor(dy)));
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            bits.Clear();
            width = 0;
            height = 0;
            originX = 0;
            originY = 0;
        }

        /// <summary>提供 <c>Clone</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Region Clone() const { return *this; }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const Region& other) const
        {
            if (IsEmpty() && other.IsEmpty())
            {
                return true;
            }
            if (width != other.width || height != other.height || originX != other.originX ||
                originY != other.originY)
            {
                return false;
            }
            for (ASL::SizeType i = 0; i < bits.Count(); ++i)
            {
                if (bits[i] != other.bits[i])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>与目标位图求交（裁剪用），原地修改</summary>
        /// <param name="clipWidth">其类型与用途由方法签名决定。</param>
        /// <param name="clipHeight">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void ClipTo(Int32 clipWidth, Int32 clipHeight)
        {
            if (bits.IsEmpty())
            {
                return;
            }
            Region clip(Rectangle(0, 0, clipWidth, clipHeight));
            Intersect(clip);
        }

    private:
        /// <summary>从输入构造或解析出 <c>FromRectangle</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FromRectangle(const Rectangle& rectangle)
        {
            if (rectangle.Width <= 0 || rectangle.Height <= 0)
            {
                return;
            }
            Allocate(rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height);
            for (ASL::SizeType i = 0; i < bits.Count(); ++i)
            {
                bits[i] = 1;
            }
        }

        /// <summary>从输入构造或解析出 <c>FromRectangleF</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FromRectangleF(const RectangleF& rectangle)
        {
            FromRectangle(Rectangle(static_cast<Int32>(std::floor(rectangle.X)),
                                    static_cast<Int32>(std::floor(rectangle.Y)),
                                    static_cast<Int32>(std::ceil(rectangle.Width)),
                                    static_cast<Int32>(std::ceil(rectangle.Height))));
        }

        /// <summary>提供 <c>Allocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newOriginX">其类型与用途由方法签名决定。</param>
        /// <param name="newOriginY">其类型与用途由方法签名决定。</param>
        /// <param name="newWidth">其类型与用途由方法签名决定。</param>
        /// <param name="newHeight">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Allocate(Int32 newOriginX, Int32 newOriginY, Int32 newWidth, Int32 newHeight)
        {
            originX = newOriginX;
            originY = newOriginY;
            width = newWidth;
            height = newHeight;
            bits.Clear();
            bits.Resize(static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height),
                        static_cast<Byte>(0));
        }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool Get(Int32 x, Int32 y) const noexcept
        {
            return bits[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                        static_cast<ASL::SizeType>(x)] != 0;
        }

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set(Int32 x, Int32 y, bool value) noexcept
        {
            bits[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                 static_cast<ASL::SizeType>(x)] = value ? static_cast<Byte>(1) : static_cast<Byte>(0);
        }

        /// <summary>丢掉全空的行/列，让 GetBounds 紧凑</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Trim()
        {
            if (bits.IsEmpty())
            {
                return;
            }
            Int32 minX = width;
            Int32 minY = height;
            Int32 maxX = -1;
            Int32 maxY = -1;
            for (Int32 y = 0; y < height; ++y)
            {
                for (Int32 x = 0; x < width; ++x)
                {
                    if (Get(x, y))
                    {
                        if (x < minX) { minX = x; }
                        if (y < minY) { minY = y; }
                        if (x > maxX) { maxX = x; }
                        if (y > maxY) { maxY = y; }
                    }
                }
            }
            if (maxX < 0)
            {
                Clear();
                return;
            }
            Region trimmed;
            trimmed.Allocate(originX + minX, originY + minY, maxX - minX + 1, maxY - minY + 1);
            for (Int32 y = 0; y <= maxY - minY; ++y)
            {
                for (Int32 x = 0; x <= maxX - minX; ++x)
                {
                    trimmed.Set(x, y, Get(minX + x, minY + y));
                }
            }
            *this = trimmed;
        }

        template <typename Operation>
        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <param name="operation">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Combine(const Region& other, Operation operation)
        {
            const Int32 left = originX < other.originX ? originX : other.originX;
            const Int32 top = originY < other.originY ? originY : other.originY;
            const Int32 right = (originX + width) > (other.originX + other.width)
                                    ? (originX + width)
                                    : (other.originX + other.width);
            const Int32 bottom = (originY + height) > (other.originY + other.height)
                                     ? (originY + height)
                                     : (other.originY + other.height);
            Region result;
            result.Allocate(left, top, right - left, bottom - top);
            for (Int32 y = top; y < bottom; ++y)
            {
                for (Int32 x = left; x < right; ++x)
                {
                    const bool hasLeft = IsVisible(x, y);
                    const bool hasRight = other.IsVisible(x, y);
                    if (operation(hasLeft, hasRight))
                    {
                        result.Set(x - left, y - top, true);
                    }
                }
            }
            result.Trim();
            *this = result;
        }

        /// <summary>保存 <c>bits</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> bits;
        /// <summary>保存 <c>originX</c> 的状态；类型与取值范围见声明。</summary>
        Int32 originX = 0;
        /// <summary>保存 <c>originY</c> 的状态；类型与取值范围见声明。</summary>
        Int32 originY = 0;
        /// <summary>保存 <c>width</c> 的状态；类型与取值范围见声明。</summary>
        Int32 width = 0;
        /// <summary>保存 <c>height</c> 的状态；类型与取值范围见声明。</summary>
        Int32 height = 0;
    };

}  // namespace ASL::Drawing::Drawing2D

#endif  // ASL_ENABLE_DRAWING
