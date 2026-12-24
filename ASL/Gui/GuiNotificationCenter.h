// ============================================================================
//  ASL/Gui/GuiNotificationCenter.h
//  NotificationCenter —— 通知中心：堆叠的 Toast 卡片（信息/成功/警告/错误）。
//
//    * 按 Id 去重：同 Id 再次推送会更新内容并重置计时；
//    * `Update(nowMs)` 按 DurationMs 自动过期，0 表示常驻；
//    * 四角摆放（右上/左上/右下/左下），最多显示 MaxVisible 条；
//    * 点击卡片右侧 "x" 关闭，点击其他区域触发 Activated；
//    * 键盘：上下/Home/End 选择，Enter 激活，Delete/Escape 关闭选中。
// ============================================================================
#ifndef ASL_GUI_NOTIFICATIONCENTER_H
#define ASL_GUI_NOTIFICATIONCENTER_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>通知严重级别。</summary>
    enum class NotificationSeverity : UInt8
    {
        /// <summary>普通信息。</summary>
        Info = 0,
        /// <summary>成功。</summary>
        Success = 1,
        /// <summary>警告。</summary>
        Warning = 2,
        /// <summary>错误。</summary>
        Error = 3
    };

    /// <summary>通知堆叠位置。</summary>
    enum class NotificationPlacement : UInt8
    {
        /// <summary>右上角。</summary>
        TopRight = 0,
        /// <summary>左上角。</summary>
        TopLeft = 1,
        /// <summary>右下角。</summary>
        BottomRight = 2,
        /// <summary>左下角。</summary>
        BottomLeft = 3
    };

    /// <summary>一条通知。</summary>
    struct NotificationItem
    {
        /// <summary>标识（用于去重与关闭；可为空）。</summary>
        String Id;
        /// <summary>标题。</summary>
        String Title;
        /// <summary>正文（可为空）。</summary>
        String Message;
        /// <summary>严重级别。</summary>
        NotificationSeverity Severity = NotificationSeverity::Info;
        /// <summary>存活毫秒数；0 表示常驻不自动关闭。</summary>
        Int32 DurationMs = 4000;
        /// <summary>创建时刻（毫秒，由调用方时钟提供）。</summary>
        Int64 CreatedMs = 0;
    };

    /// <summary>通知中心控件。</summary>
    class NotificationCenter final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "NotificationCenter"; }

        /// <summary>全部通知（新通知在末尾）。</summary>
        Collections::List<NotificationItem> Items;
        /// <summary>堆叠位置。</summary>
        NotificationPlacement Placement = NotificationPlacement::TopRight;
        /// <summary>最多同时显示/保留的条数。</summary>
        Int32 MaxVisible = 3;
        /// <summary>单条宽度。</summary>
        Int32 ItemWidth = 320;
        /// <summary>单条高度。</summary>
        Int32 ItemHeight = 72;
        /// <summary>卡片间距。</summary>
        Int32 Spacing = 8;
        /// <summary>与控件边缘的留白。</summary>
        Int32 EdgeMargin = 16;
        /// <summary>关闭按钮边长。</summary>
        Int32 CloseSize = 16;
        /// <summary>选中项（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>卡片底色。</summary>
        Drawing::Color CardBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>卡片边框颜色。</summary>
        Drawing::Color CardBorder = Drawing::Color::FromArgb(0xFFE0E0E0u);
        /// <summary>标题文字颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202124u);
        /// <summary>正文文字颜色。</summary>
        Drawing::Color MessageColor = Drawing::Color::FromArgb(0xFF5F6368u);
        /// <summary>关闭按钮颜色。</summary>
        Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFF808080u);
        /// <summary>选中/悬停时的边框颜色。</summary>
        Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF1A73E8u);
        /// <summary>新通知出现通知（下标）。</summary>
        DelegateList<void(NotificationCenter&, Int32)> NotificationShown;
        /// <summary>通知关闭通知（Id 可能为空）。</summary>
        DelegateList<void(NotificationCenter&, StringView)> NotificationDismissed;
        /// <summary>点击卡片正文（非关闭按钮）通知。</summary>
        DelegateList<void(NotificationCenter&, Int32)> Activated;

        /// <summary>按级别取强调色。</summary>
        /// <param name="severity">级别。</param>
        /// <returns>颜色。</returns>
        [[nodiscard]] static Drawing::Color AccentFor(NotificationSeverity severity) noexcept
        {
            switch (severity)
            {
                case NotificationSeverity::Success:
                    return Drawing::Color::FromArgb(0xFF1E8E3Eu);
                case NotificationSeverity::Warning:
                    return Drawing::Color::FromArgb(0xFFF9AB00u);
                case NotificationSeverity::Error:
                    return Drawing::Color::FromArgb(0xFFD93025u);
                default:
                    return Drawing::Color::FromArgb(0xFF1A73E8u);
            }
        }

        /// <summary>推送一条通知；同 Id 存在时更新并重置计时。</summary>
        /// <param name="title">标题。</param>
        /// <param name="message">正文。</param>
        /// <param name="severity">级别。</param>
        /// <param name="durationMs">存活毫秒；0 表示常驻。</param>
        /// <param name="id">标识，可为空。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>该通知在 Items 中的下标。</returns>
        Int32 Notify(StringView title, StringView message,
                     NotificationSeverity severity = NotificationSeverity::Info,
                     Int32 durationMs = 4000, StringView id = StringView(),
                     Int64 nowMs = 0)
        {
            if (!id.IsEmpty())
            {
                const Int32 existing = IndexOfId(id);
                if (existing >= 0)
                {
                    NotificationItem& item = Items[existing];
                    item.Title = String(title);
                    item.Message = String(message);
                    item.Severity = severity;
                    item.DurationMs = durationMs;
                    item.CreatedMs = nowMs;
                    NormalizeSelection();
                    InvalidateVisual();
                    (void)NotificationShown.Invoke(*this, existing);
                    return existing;
                }
            }
            NotificationItem item;
            item.Id = String(id);
            item.Title = String(title);
            item.Message = String(message);
            item.Severity = severity;
            item.DurationMs = durationMs;
            item.CreatedMs = nowMs;
            Items.PushBack(item);
            TrimToLimit();
            SelectedIndex = static_cast<Int32>(Items.Count()) - 1;
            NormalizeSelection();
            InvalidateMeasure();
            const Int32 index = static_cast<Int32>(Items.Count()) - 1;
            (void)NotificationShown.Invoke(*this, index);
            return index;
        }

        /// <summary>按 Id 查找下标。</summary>
        /// <param name="id">标识。</param>
        /// <returns>下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 IndexOfId(StringView id) const
        {
            const SizeType ItemsCount = Items.Count();
            for (SizeType index = 0; index < ItemsCount; ++index)
            {
                if (StringView(Items[index].Id) == id) { return static_cast<Int32>(index); }
            }
            return -1;
        }

        /// <summary>关闭指定下标。</summary>
        /// <param name="index">下标。</param>
        /// <returns>关闭成功返回 true。</returns>
        bool Dismiss(Int32 index)
        {
            if (index < 0 || index >= static_cast<Int32>(Items.Count())) { return false; }
            const String id = Items[index].Id;
            Items.RemoveAt(index);
            NormalizeSelection();
            InvalidateMeasure();
            (void)NotificationDismissed.Invoke(*this, StringView(id));
            return true;
        }

        /// <summary>按 Id 关闭。</summary>
        /// <param name="id">标识。</param>
        /// <returns>关闭成功返回 true。</returns>
        bool DismissById(StringView id)
        {
            const Int32 index = IndexOfId(id);
            if (index < 0) { return false; }
            return Dismiss(index);
        }

        /// <summary>关闭全部通知。</summary>
        void DismissAll()
        {
            while (Items.Count() > 0)
            {
                (void)Dismiss(static_cast<Int32>(Items.Count()) - 1);
            }
            SelectedIndex = -1;
        }

        /// <summary>按时刻清理过期通知。</summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>关闭的条数。</returns>
        Int32 Update(Int64 nowMs)
        {
            Int32 removed = 0;
            for (Int32 index = static_cast<Int32>(Items.Count()) - 1; index >= 0; --index)
            {
                const NotificationItem& item = Items[index];
                if (item.DurationMs <= 0) { continue; }
                if (nowMs - item.CreatedMs < static_cast<Int64>(item.DurationMs)) { continue; }
                (void)Dismiss(index);
                ++removed;
            }
            return removed;
        }

        /// <summary>通知总条数。</summary>
        /// <returns>条数。</returns>
        [[nodiscard]] Int32 Count() const noexcept { return static_cast<Int32>(Items.Count()); }

        /// <summary>取通知。</summary>
        /// <param name="index">下标。</param>
        /// <returns>指针；越界返回 nullptr。</returns>
        [[nodiscard]] const NotificationItem* ItemAt(Int32 index) const
        {
            if (index < 0 || index >= static_cast<Int32>(Items.Count())) { return nullptr; }
            return &Items[index];
        }

        /// <summary>当前可见条数（受 MaxVisible 限制）。</summary>
        /// <returns>条数。</returns>
        [[nodiscard]] Int32 VisibleCount() const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (MaxVisible <= 0) { return 0; }
            return count < MaxVisible ? count : MaxVisible;
        }

        /// <summary>第 position 条（从最新开始计数）的矩形。</summary>
        /// <param name="position">0 = 最新一条。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 position) const noexcept
        {
            if (position < 0 || position >= VisibleCount()) { return UiRect(); }
            const Int32 count = VisibleCount();
            Int32 x = finalRect.X + EdgeMargin;
            Int32 y = finalRect.Y + EdgeMargin + position * (ItemHeight + Spacing);
            if (Placement == NotificationPlacement::TopRight ||
                Placement == NotificationPlacement::BottomRight)
            {
                x = finalRect.X + finalRect.Width - EdgeMargin - ItemWidth;
            }
            if (Placement == NotificationPlacement::BottomRight ||
                Placement == NotificationPlacement::BottomLeft)
            {
                y = finalRect.Y + finalRect.Height - EdgeMargin - (position + 1) * ItemHeight -
                    position * Spacing;
            }
            if (count == 0) { return UiRect(); }
            return UiRect(x, y, ItemWidth, ItemHeight);
        }

        /// <summary>第 position 条的关闭按钮矩形。</summary>
        /// <param name="position">0 = 最新一条。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect CloseRect(Int32 position) const noexcept
        {
            const UiRect item = ItemRect(position);
            if (item.Width <= 0) { return UiRect(); }
            return UiRect(item.X + item.Width - CloseSize - 8, item.Y + 8, CloseSize, CloseSize);
        }

        /// <summary>测量：所有通知堆叠后的尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 visible = VisibleCount();
            const Int32 width = ItemWidth + EdgeMargin * 2;
            const Int32 height = visible == 0
                                     ? 0
                                     : EdgeMargin * 2 + visible * ItemHeight +
                                           (visible - 1) * Spacing;
            return UiSize(width, height);
        }

        /// <summary>排列：记录矩形并钳制选中。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeSelection();
        }

        /// <summary>命中测试：通知区域内命中自身。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            for (Int32 position = 0; position < VisibleCount(); ++position)
            {
                if (ItemRect(position).Contains(point)) { return this; }
            }
            return nullptr;
        }

        /// <summary>渲染：堆叠卡片、级别色条、标题、正文与关闭按钮。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const Int32 visible = VisibleCount();
            for (Int32 position = 0; position < visible; ++position)
            {
                const Int32 index = static_cast<Int32>(Items.Count()) - 1 - position;
                const NotificationItem& item = Items[index];
                const UiRect rect = ItemRect(position);
                context.FillRoundedRectangle(rect, CardBackground, 6);
                context.FillRectangle(UiRect(rect.X, rect.Y + 6, 4, rect.Height - 12),
                                      AccentFor(item.Severity));
                context.DrawRectangleOutline(
                    rect, index == SelectedIndex ? SelectionColor : CardBorder);
                context.DrawText(item.Title.View(), rect.X + 16, rect.Y + 10, TitleColor, 1);
                if (!item.Message.IsEmpty())
                {
                    context.DrawText(item.Message.View(), rect.X + 16,
                                     rect.Y + 10 + textHeight + 4, MessageColor, 1);
                }
                const UiRect close = CloseRect(position);
                context.DrawRectangleOutline(close, CloseColor);
                context.DrawText("x", close.X + (close.Width - 6) / 2,
                                 close.Y + (close.Height - textHeight) / 2, CloseColor, 1);
            }
        }

        /// <summary>鼠标点击：关闭按钮关闭，其余区域激活。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left) { return false; }
            for (Int32 position = 0; position < VisibleCount(); ++position)
            {
                if (!ItemRect(position).Contains(args.Position)) { continue; }
                const Int32 index = static_cast<Int32>(Items.Count()) - 1 - position;
                if (CloseRect(position).Contains(args.Position))
                {
                    (void)Dismiss(index);
                    return true;
                }
                SelectedIndex = index;
                InvalidateVisual();
                (void)Activated.Invoke(*this, index);
                return true;
            }
            return false;
        }

        /// <summary>键盘：上下/Home/End 选择，Enter 激活，Delete/Escape 关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Items.Count() == 0) { return false; }
            switch (args.Key)
            {
                case UiKey::Up:
                    return Select(SelectedIndex < 0
                                      ? static_cast<Int32>(Items.Count()) - 1
                                      : SelectedIndex - 1);
                case UiKey::Down:
                    return Select(SelectedIndex + 1);
                case UiKey::Home: return Select(0);
                case UiKey::End: return Select(static_cast<Int32>(Items.Count()) - 1);
                case UiKey::Enter:
                {
                    if (SelectedIndex < 0) { return false; }
                    (void)Activated.Invoke(*this, SelectedIndex);
                    return true;
                }
                case UiKey::Delete:
                case UiKey::Escape:
                {
                    if (SelectedIndex < 0) { return false; }
                    return Dismiss(SelectedIndex);
                }
                default: return false;
            }
        }

    private:
        /// <summary>钳制选中到合法范围（不触发通知）。</summary>
        void NormalizeSelection()
        {
            if (Items.Count() == 0)
            {
                SelectedIndex = -1;
                return;
            }
            if (SelectedIndex < 0) { SelectedIndex = 0; }
            if (SelectedIndex >= static_cast<Int32>(Items.Count()))
            {
                SelectedIndex = static_cast<Int32>(Items.Count()) - 1;
            }
        }

        /// <summary>设置选中下标（钳制），变化时重绘。</summary>
        /// <param name="index">目标下标。</param>
        /// <returns>发生变化返回 true。</returns>
        bool Select(Int32 index)
        {
            if (Items.Count() == 0) { return false; }
            if (index < 0) { index = 0; }
            if (index >= static_cast<Int32>(Items.Count()))
            {
                index = static_cast<Int32>(Items.Count()) - 1;
            }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            InvalidateVisual();
            return true;
        }

        /// <summary>超出 MaxVisible 时丢弃最旧的几条。</summary>
        void TrimToLimit()
        {
            if (MaxVisible <= 0) { return; }
            while (static_cast<Int32>(Items.Count()) > MaxVisible)
            {
                Items.RemoveAt(0);
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_NOTIFICATIONCENTER_H
