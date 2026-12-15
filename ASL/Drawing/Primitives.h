#pragma once

// ============================================================================
//  ASL/Drawing/Primitives.h
//  Point / PointF / Size / SizeF / Rectangle / RectangleF
//  —— 对应 System.Drawing 的同名结构体
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 全部是值类型（POD 布局），可以自由拷贝、放进容器、按值传参。
//  2. Rectangle 的 Right / Bottom 是"左闭右开"的（Right = X + Width），
//     Contains 也按这个口径判断，与 .NET 一致。
//  3. 整型与浮点版成对出现，命名与字段名（X / Y / Width / Height）与 .NET 相同。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    // ========================================================================
    //  Point / PointF
    // ========================================================================
    /// <summary>类型 <c>Point</c>：职责与用法见下列公开成员。</summary>
    struct Point
    {
        /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
        Int32 X;
        /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Y;

        /// <summary>提供 <c>Point</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Point() noexcept : X(0), Y(0) {}
        /// <summary>提供 <c>Point</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Point(Int32 x, Int32 y) noexcept : X(x), Y(y) {}

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return X == 0 && Y == 0; }
        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Equals(const Point& other) const noexcept { return X == other.X && Y == other.Y; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Point& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Point& other) const noexcept { return !Equals(other); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Point operator+(const Point& other) const noexcept { return Point(X + other.X, Y + other.Y); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Point operator-(const Point& other) const noexcept { return Point(X - other.X, Y - other.Y); }

        /// <summary>对应 Point.Offset(int, int)</summary>
        /// <param name="dx">其类型与用途由方法签名决定。</param>
        /// <param name="dy">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        constexpr void Offset(Int32 dx, Int32 dy) noexcept
        {
            X += dx;
            Y += dy;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("{X=");
            builder.Append(static_cast<Int64>(X));
            builder.Append(",Y=");
            builder.Append(static_cast<Int64>(Y));
            builder.Append("}");
            return builder.ToStringMove();
        }
    };

    /// <summary>类型 <c>PointF</c>：职责与用法见下列公开成员。</summary>
    struct PointF
    {
        /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
        Float32 X;
        /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
        Float32 Y;

        /// <summary>提供 <c>PointF</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr PointF() noexcept : X(0.0f), Y(0.0f) {}
        /// <summary>提供 <c>PointF</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr PointF(Float32 x, Float32 y) noexcept : X(x), Y(y) {}

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return X == 0.0f && Y == 0.0f; }
        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Equals(const PointF& other) const noexcept
        {
            return X == other.X && Y == other.Y;
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const PointF& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const PointF& other) const noexcept { return !Equals(other); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr PointF operator+(const PointF& other) const noexcept { return PointF(X + other.X, Y + other.Y); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr PointF operator-(const PointF& other) const noexcept { return PointF(X - other.X, Y - other.Y); }
    };

    // ========================================================================
    //  Size / SizeF
    // ========================================================================
    /// <summary>类型 <c>Size</c>：职责与用法见下列公开成员。</summary>
    struct Size
    {
        /// <summary>保存 <c>Width</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Width;
        /// <summary>保存 <c>Height</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Height;

        /// <summary>返回 <c>Size</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        constexpr Size() noexcept : Width(0), Height(0) {}
        /// <summary>返回 <c>Size</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <param name="height">高度（元素或像素行数）。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        constexpr Size(Int32 width, Int32 height) noexcept : Width(width), Height(height) {}

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return Width == 0 && Height == 0; }
        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Equals(const Size& other) const noexcept
        {
            return Width == other.Width && Height == other.Height;
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Size& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Size& other) const noexcept { return !Equals(other); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Size operator+(const Size& other) const noexcept
        {
            return Size(Width + other.Width, Height + other.Height);
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Size operator-(const Size& other) const noexcept
        {
            return Size(Width - other.Width, Height - other.Height);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("{Width=");
            builder.Append(static_cast<Int64>(Width));
            builder.Append(",Height=");
            builder.Append(static_cast<Int64>(Height));
            builder.Append("}");
            return builder.ToStringMove();
        }
    };

    /// <summary>类型 <c>SizeF</c>：职责与用法见下列公开成员。</summary>
    struct SizeF
    {
        /// <summary>保存 <c>Width</c> 的状态；类型与取值范围见声明。</summary>
        Float32 Width;
        /// <summary>保存 <c>Height</c> 的状态；类型与取值范围见声明。</summary>
        Float32 Height;

        /// <summary>返回 <c>SizeF</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        constexpr SizeF() noexcept : Width(0.0f), Height(0.0f) {}
        /// <summary>返回 <c>SizeF</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <param name="height">高度（元素或像素行数）。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        constexpr SizeF(Float32 width, Float32 height) noexcept : Width(width), Height(height) {}

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return Width == 0.0f && Height == 0.0f; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const SizeF& other) const noexcept
        {
            return Width == other.Width && Height == other.Height;
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const SizeF& other) const noexcept { return !(*this == other); }
    };

    // ========================================================================
    //  Rectangle / RectangleF（左闭右开）
    // ========================================================================
    /// <summary>类型 <c>Rectangle</c>：职责与用法见下列公开成员。</summary>
    struct Rectangle
    {
        /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
        Int32 X;
        /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Y;
        /// <summary>保存 <c>Width</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Width;
        /// <summary>保存 <c>Height</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Height;

        /// <summary>提供 <c>Rectangle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Rectangle() noexcept : X(0), Y(0), Width(0), Height(0) {}
        /// <summary>提供 <c>Rectangle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <param name="height">高度（元素或像素行数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Rectangle(Int32 x, Int32 y, Int32 width, Int32 height) noexcept
            : X(x)
            , Y(y)
            , Width(width)
            , Height(height)
        {}

        /// <summary>提供 <c>Rectangle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Rectangle(Point location, Size size) noexcept
            : X(location.X)
            , Y(location.Y)
            , Width(size.Width)
            , Height(size.Height)
        {}

        /// <summary>从输入构造或解析出 <c>FromLTRB</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="top">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="bottom">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Rectangle FromLTRB(Int32 left, Int32 top, Int32 right, Int32 bottom) noexcept
        {
            return Rectangle(left, top, right - left, bottom - top);
        }

        /// <summary>提供 <c>Left</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Left() const noexcept { return X; }
        /// <summary>提供 <c>Top</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] constexpr Int32 Top() const noexcept { return Y; }
        /// <summary>提供 <c>Right</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Right() const noexcept { return X + Width; }
        /// <summary>提供 <c>Bottom</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Bottom() const noexcept { return Y + Height; }

        /// <summary>提供 <c>Location</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Point Location() const noexcept { return Point(X, Y); }
        /// <summary>获取 <c>GetSize</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] constexpr Size GetSize() const noexcept { return Size(Width, Height); }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept
        {
            return Width <= 0 || Height <= 0;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Equals(const Rectangle& other) const noexcept
        {
            return X == other.X && Y == other.Y && Width == other.Width && Height == other.Height;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Rectangle& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Rectangle& other) const noexcept { return !Equals(other); }

        /// <summary>对应 Rectangle.Contains(Point)</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Contains(Int32 x, Int32 y) const noexcept
        {
            return x >= X && x < Right() && y >= Y && y < Bottom();
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Contains(const Point& point) const noexcept
        {
            return Contains(point.X, point.Y);
        }

        /// <summary>对应 Rectangle.Contains(Rectangle)</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Contains(const Rectangle& other) const noexcept
        {
            return other.X >= X && other.Y >= Y && other.Right() <= Right() && other.Bottom() <= Bottom();
        }

        /// <summary>对应 Rectangle.IntersectsWith</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IntersectsWith(const Rectangle& other) const noexcept
        {
            return other.X < Right() && X < other.Right() && other.Y < Bottom() && Y < other.Bottom();
        }

        /// <summary>对应 Rectangle.Intersect：不相交时返回空矩形</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Rectangle Intersect(const Rectangle& other) const noexcept
        {
            if (!IntersectsWith(other))
            {
                return Rectangle();
            }
            Int32 left = X > other.X ? X : other.X;
            Int32 top = Y > other.Y ? Y : other.Y;
            Int32 right = Right() < other.Right() ? Right() : other.Right();
            Int32 bottom = Bottom() < other.Bottom() ? Bottom() : other.Bottom();
            return FromLTRB(left, top, right, bottom);
        }

        /// <summary>对应 Rectangle.Inflate(int, int)</summary>
        /// <param name="widthAmount">其类型与用途由方法签名决定。</param>
        /// <param name="heightAmount">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Inflate(Int32 widthAmount, Int32 heightAmount) noexcept
        {
            X -= widthAmount;
            Y -= heightAmount;
            Width += widthAmount * 2;
            Height += heightAmount * 2;
        }

        /// <summary>对应 Rectangle.Offset(int, int)</summary>
        /// <param name="dx">其类型与用途由方法签名决定。</param>
        /// <param name="dy">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Offset(Int32 dx, Int32 dy) noexcept
        {
            X += dx;
            Y += dy;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("{X=");
            builder.Append(static_cast<Int64>(X));
            builder.Append(",Y=");
            builder.Append(static_cast<Int64>(Y));
            builder.Append(",Width=");
            builder.Append(static_cast<Int64>(Width));
            builder.Append(",Height=");
            builder.Append(static_cast<Int64>(Height));
            builder.Append("}");
            return builder.ToStringMove();
        }
    };

    /// <summary>类型 <c>RectangleF</c>：职责与用法见下列公开成员。</summary>
    struct RectangleF
    {
        /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
        Float32 X;
        /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
        Float32 Y;
        /// <summary>保存 <c>Width</c> 的状态；类型与取值范围见声明。</summary>
        Float32 Width;
        /// <summary>保存 <c>Height</c> 的状态；类型与取值范围见声明。</summary>
        Float32 Height;

        /// <summary>提供 <c>RectangleF</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr RectangleF() noexcept : X(0.0f), Y(0.0f), Width(0.0f), Height(0.0f) {}
        /// <summary>提供 <c>RectangleF</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <param name="height">高度（元素或像素行数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr RectangleF(Float32 x, Float32 y, Float32 width, Float32 height) noexcept
            : X(x)
            , Y(y)
            , Width(width)
            , Height(height)
        {}

        /// <summary>从输入构造或解析出 <c>FromLTRB</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="top">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="bottom">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr RectangleF FromLTRB(Float32 left, Float32 top, Float32 right, Float32 bottom) noexcept
        {
            return RectangleF(left, top, right - left, bottom - top);
        }

        /// <summary>提供 <c>Left</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Float32 Left() const noexcept { return X; }
        /// <summary>提供 <c>Top</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] constexpr Float32 Top() const noexcept { return Y; }
        /// <summary>提供 <c>Right</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Float32 Right() const noexcept { return X + Width; }
        /// <summary>提供 <c>Bottom</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Float32 Bottom() const noexcept { return Y + Height; }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return Width <= 0.0f || Height <= 0.0f; }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Contains(Float32 x, Float32 y) const noexcept
        {
            return x >= X && x < Right() && y >= Y && y < Bottom();
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
