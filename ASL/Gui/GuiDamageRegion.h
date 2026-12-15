#pragma once

// ============================================================================
//  ASL/Gui/GuiDamageRegion.h
//  脏矩形集合：把一帧内的零散失效区域合并成少量矩形
//
//  为什么需要
//  --------------------------------------------------------------------------
//  窗口宿主每帧都重绘整棵控件树代价很高（布局 + 顶点重建 + 上传）。输入、
//  动画、局部状态变化往往只影响很小一块区域，把失效区合并后交回渲染器，
//  就能跳过没有变化的帧；即便仍然整帧提交，也能用合并结果判断「是否需要重绘」。
//
//  合并策略
//  --------------------------------------------------------------------------
//  * 每次 Add 先与已有矩形求并（相交或相邻就合并），直到不再变化；
//  * 矩形数量超过上限时合并成一个包围盒——上限存在的意义是避免成千上万个
//    小矩形把批处理切碎，得不偿失；
//  * 所有矩形都与表面边界求交，空矩形直接丢弃。
// ============================================================================

#include "GuiPrimitives.h"

#include "../Collections/List.h"
#include "../Core/Types.h"

namespace ASL::Gui
{
    /// <summary>脏矩形集合（不含裁剪栈语义，只是一个可合并的矩形列表）。</summary>
    class GuiDamageRegion
    {
    public:
        /// <summary>矩形数量上限；超过后合并成一个包围盒。</summary>
        static constexpr SizeType MaxRectangles = 16;

        /// <summary>用表面尺寸构造（默认裁剪边界为整个表面）。</summary>
        /// <param name="width">表面宽。</param>
        /// <param name="height">表面高。</param>
        GuiDamageRegion(Int32 width, Int32 height)
            : surface(0, 0, width > 0 ? width : 0, height > 0 ? height : 0)
        {}

        /// <summary>更新表面尺寸（同时清空现有区域）。</summary>
        /// <param name="width">新宽。</param>
        /// <param name="height">新高。</param>
        void SetSurface(Int32 width, Int32 height)
        {
            surface = UiRect(0, 0, width > 0 ? width : 0, height > 0 ? height : 0);
            rectangles.Clear();
        }

        /// <summary>清空。</summary>
        void Clear() noexcept { rectangles.Clear(); }

        /// <summary>是否没有待重绘区域。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return rectangles.IsEmpty(); }

        /// <summary>矩形数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return rectangles.Count(); }

        /// <summary>第 index 个矩形。</summary>
        [[nodiscard]] const UiRect& operator[](SizeType index) const noexcept
        {
            return rectangles[index];
        }

        /// <summary>加入一个矩形（与表面求交后合并）。</summary>
        /// <param name="rect">失效区域。</param>
        void Add(const UiRect& rect)
        {
            const UiRect clipped = rect.Intersect(surface);
            if (clipped.IsEmpty()) { return; }

            UiRect merged = clipped;
            bool changed = true;
            while (changed)
            {
                changed = false;
                for (SizeType i = 0; i < rectangles.Count();)
                {
                    if (!Touches(rectangles[i], merged))
                    {
                        ++i;
                        continue;
                    }
                    merged = Union(rectangles[i], merged);
                    rectangles.RemoveAt(static_cast<Int32>(i));
                    changed = true;
                }
            }
            rectangles.PushBack(merged);
            if (rectangles.Count() > MaxRectangles)
            {
                const UiRect bounds = Bounds();
                rectangles.Clear();
                rectangles.PushBack(bounds);
            }
        }

        /// <summary>加入另一个区域的全部矩形。</summary>
        /// <param name="other">另一个区域。</param>
        void Add(const GuiDamageRegion& other)
        {
            for (SizeType i = 0; i < other.Count(); ++i) { Add(other[i]); }
        }

        /// <summary>向四周扩张每个矩形（用于覆盖阴影/抗锯齿边缘）。</summary>
        /// <param name="amount">扩张像素数；负数按 0 处理。</param>
        void Inflate(Int32 amount)
        {
            if (amount <= 0) { return; }
            Collections::List<UiRect> expanded;
            for (SizeType i = 0; i < rectangles.Count(); ++i)
            {
                const UiRect& rect = rectangles[i];
                expanded.PushBack(UiRect(rect.X - amount, rect.Y - amount,
                                         rect.Width + amount * 2, rect.Height + amount * 2)
                                      .Intersect(surface));
            }
            rectangles.Clear();
            for (SizeType i = 0; i < expanded.Count(); ++i)
            {
                if (!expanded[i].IsEmpty()) { Add(expanded[i]); }
            }
        }

        /// <summary>所有矩形的包围盒；空集合返回空矩形。</summary>
        [[nodiscard]] UiRect Bounds() const
        {
            if (rectangles.IsEmpty()) { return UiRect(); }
            Int32 left = rectangles[0].X;
            Int32 top = rectangles[0].Y;
            Int32 right = left + rectangles[0].Width;
            Int32 bottom = top + rectangles[0].Height;
            for (SizeType i = 1; i < rectangles.Count(); ++i)
            {
                const UiRect& rect = rectangles[i];
                if (rect.X < left) { left = rect.X; }
                if (rect.Y < top) { top = rect.Y; }
                if (rect.X + rect.Width > right) { right = rect.X + rect.Width; }
                if (rect.Y + rect.Height > bottom) { bottom = rect.Y + rect.Height; }
            }
            return UiRect(left, top, right - left, bottom - top);
        }

    private:
        /// <summary>两个矩形是否相交或相邻（相邻也合并，避免缝隙）。</summary>
        [[nodiscard]] static bool Touches(const UiRect& left, const UiRect& right) noexcept
        {
            return left.X <= right.X + right.Width && right.X <= left.X + left.Width &&
                   left.Y <= right.Y + right.Height && right.Y <= left.Y + left.Height;
        }

        /// <summary>包围两个矩形的最小矩形。</summary>
        [[nodiscard]] static UiRect Union(const UiRect& left, const UiRect& right) noexcept
        {
            const Int32 x = left.X < right.X ? left.X : right.X;
            const Int32 y = left.Y < right.Y ? left.Y : right.Y;
            const Int32 rightEdge = (left.X + left.Width) > (right.X + right.Width)
                                        ? left.X + left.Width
                                        : right.X + right.Width;
            const Int32 bottomEdge = (left.Y + left.Height) > (right.Y + right.Height)
                                         ? left.Y + left.Height
                                         : right.Y + right.Height;
            return UiRect(x, y, rightEdge - x, bottomEdge - y);
        }

        UiRect surface;
        Collections::List<UiRect> rectangles;
    };
}  // namespace ASL::Gui
