#pragma once

// ============================================================================
//  ASL/Gui/GuiDatePicker.h
//  日期选择器与时间选择器（WPF 手感的可聚焦控件）
//
//  * DatePicker —— 文本显示 + 下拉按钮 + 复用 GuiInputControls.h 的 Calendar 浮层；
//    支持 ISO 日期格式化、闰年钳制、点击/键盘选日与 DateChanged 回调；
//  * TimePicker —— 时分显示 + 上下按钮，左右键切字段、上下键步进（自动回绕），
//    TimeChanged 回调。
//
//  两个控件都只依赖 Gui.h / GuiInputControls.h 已暴露的布局、输入与渲染骨架，
//  不引入 XAML 或系统对话框；浮层用 GUI 自己的图元绘制，因此软硬件后端一致。
// ============================================================================

#ifndef ASL_GUI_GUIDATEPICKER_H
#define ASL_GUI_GUIDATEPICKER_H

#if defined(ASL_GUI_GUI_H) && !defined(ASL_GUI_GUIINPUTCONTROLS_H)
    #include "GuiInputControls.h"
#endif

#include "Gui.h"
#include "GuiInputControls.h"

namespace ASL::Gui
{
    /// <summary>把整数补零成固定宽度字符串（日期/时间显示用）。</summary>
    /// <param name="value">非负整数。</param>
    /// <param name="width">最小宽度。</param>
    /// <returns>补零后的字符串。</returns>
    [[nodiscard]] inline String GuiPadNumber(Int32 value, Int32 width)
    {
        char buffer[12];
        Int32 length = 0;
        Int32 divisor = 1;
        for (Int32 i = 1; i < width; ++i) { divisor *= 10; }
        if (value < 0) { value = 0; }
        if (value > 99999) { value = 99999; }
        while (divisor > 0)
        {
            buffer[length++] = static_cast<char>('0' + (value / divisor) % 10);
            divisor /= 10;
        }
        return String(buffer, static_cast<SizeType>(length));
    }

    // ========================================================================
    //  DatePicker —— 日期文本 + 日历浮层
    // ========================================================================

    /// <summary>日期选择器：显示 ISO 日期，点击箭头弹出月历选日。</summary>
    /// <remarks>
    /// 日历浮层是控件自己绘制的（不在可视树里），点击时把坐标直接交给 Calendar；
    /// 选中结果由 AdoptCalendarSelection 同步回来并触发回调。
    /// </remarks>
    class DatePicker final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DatePicker"; }

        /// <summary>当前年份（1..9999）。</summary>
        Int32 Year = 2026;
        /// <summary>当前月份（1..12）。</summary>
        Int32 Month = 1;
        /// <summary>当前日（按月份天数钳制）。</summary>
        Int32 Day = 1;
        /// <summary>浮层是否展开。</summary>
        bool IsDropDownOpen = false;
        /// <summary>浮层中的月历（可配置单元格大小、主题色等）。</summary>
        /// <remarks>mutable 是因为 const 的 GetDropDownRect() 也要向它查询期望尺寸。</remarks>
        mutable Calendar PopupCalendar;
        /// <summary>浮层底色。</summary>
        Drawing::Color PopupBackground = Drawing::Color::White;
        /// <summary>焦点边框色。</summary>
        Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>日期变化回调（只在值真的改变时触发）。</summary>
        Delegate<void(DatePicker&)> DateChanged;

        /// <summary>构造：白底、灰边框、4/2 内边距，浮层日历同步当前日期。</summary>
        DatePicker()
        {
            Padding = UiThickness(4, 2, 4, 2);
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
            PopupCalendar.Background = PopupBackground;
            PopupCalendar.SetSelectedDate(Year, Month, Day);
        }

        /// <summary>日期的 ISO 文本（yyyy-MM-dd）。</summary>
        /// <returns>格式化后的文本。</returns>
        [[nodiscard]] String DisplayText() const
        {
            String text = GuiPadNumber(Year, 4);
            text.PushBack('-');
            text.Append(GuiPadNumber(Month, 2));
            text.PushBack('-');
            text.Append(GuiPadNumber(Day, 2));
            return text;
        }

        /// <summary>设置日期（自动钳制到合法范围）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>值发生变化返回 true。</returns>
        bool SetDate(Int32 year, Int32 month, Int32 day)
        {
            if (year < 1) { year = 1; }
            if (year > 9999) { year = 9999; }
            if (month < 1) { month = 1; }
            if (month > 12) { month = 12; }
            const Int32 maximum = GuiDateDetail::DaysInMonth(year, month);
            if (day < 1) { day = 1; }
            if (day > maximum) { day = maximum; }
            if (year == Year && month == Month && day == Day) { return false; }
            Year = year;
            Month = month;
            Day = day;
            PopupCalendar.SetSelectedDate(Year, Month, Day);
            InvalidateMeasure();
            if (DateChanged != nullptr) { DateChanged(*this); }
            return true;
        }

        /// <summary>下拉按钮矩形（表面坐标）。</summary>
        /// <returns>按钮矩形。</returns>
        [[nodiscard]] UiRect GetToggleRect() const noexcept
        {
            const UiRect rect = GetFinalRect();
            const Int32 size = rect.Height > 0 ? rect.Height : GuiFontMetrics::LineHeight();
            return UiRect(rect.X + rect.Width - size, rect.Y, size, size);
        }

        /// <summary>浮层矩形（表面坐标）；收起时宽高为 0。</summary>
        /// <returns>浮层矩形。</returns>
        [[nodiscard]] UiRect GetDropDownRect() const noexcept
        {
            if (!IsDropDownOpen) { return UiRect(0, 0, 0, 0); }
            const UiRect rect = GetFinalRect();
            const UiSize size = PopupCalendar.MeasureOverride(UiSize(rect.Width, 0));
            return UiRect(rect.X, rect.Y + rect.Height, rect.Width, size.Height);
        }

        /// <summary>展开浮层（同步显示月份）。</summary>
        /// <returns>状态发生变化返回 true。</returns>
        bool OpenDropDown()
        {
            if (IsDropDownOpen) { return false; }
            IsDropDownOpen = true;
            PopupCalendar.SetSelectedDate(Year, Month, Day);
            return true;
        }

        /// <summary>收起浮层。</summary>
        /// <returns>状态发生变化返回 true。</returns>
        bool CloseDropDown()
        {
            if (!IsDropDownOpen) { return false; }
            IsDropDownOpen = false;
            return true;
        }

        /// <summary>可否获得键盘焦点。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>焦点变化：同步边框色。</summary>
        /// <param name="focused">是否获得焦点。</param>
        void OnFocusChanged(bool focused) override
        {
            BorderBrush = focused ? FocusBorder : Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>把浮层日历里的选中日期同步回本控件，并关闭浮层。</summary>
        /// <returns>日期发生变化返回 true。</returns>
        bool AdoptCalendarSelection()
        {
            const bool changed = SetDate(PopupCalendar.SelectedYear,
                                         PopupCalendar.SelectedMonth,
                                         PopupCalendar.SelectedDay);
            IsDropDownOpen = false;
            return changed;
        }

        /// <summary>测量：日期文本 + 下拉按钮 + 内边距。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(DisplayText().View(), 1);
            return UiSize(textWidth + GuiFontMetrics::LineHeight() + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(1) + Padding.Vertical());
        }

        /// <summary>绘制日期文本、下拉箭头与日历浮层。</summary>
        /// <param name="context">绘制上下文。</param>
        /// <summary>主题表面色（输入框底色、弹出面板底色）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            BorderBrush = border;
            PopupBackground = surface;
            (void)hover;
        }

        /// <summary>主题强调色（聚焦描边）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            FocusBorder = color;
        }

        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect rect = GetFinalRect();
            if (rect.Width <= 0 || rect.Height <= 0) { return; }
            const Int32 textY = rect.Y + Padding.Top;
            context.DrawText(DisplayText().View(), rect.X + Padding.Left, textY,
                             Foreground, 1);
            const UiRect toggle = GetToggleRect();
            context.DrawRectangleOutline(toggle, BorderBrush);
            context.DrawText(StringView("v"), toggle.X + (toggle.Width - 6) / 2,
                             toggle.Y + (toggle.Height - GuiFontMetrics::GlyphHeight()) / 2,
                             Foreground, 1);
            if (!IsDropDownOpen) { return; }
            const UiRect drop = GetDropDownRect();
            if (drop.Width <= 0 || drop.Height <= 0) { return; }
            context.FillRectangle(drop, PopupBackground);
            context.DrawRectangleOutline(drop, BorderBrush);
            PopupCalendar.Arrange(drop);
            PopupCalendar.RenderSelfAndChildren(context);
        }

        /// <summary>鼠标：箭头切换浮层，浮层内交给日历处理。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            const UiRect drop = GetDropDownRect();
            if (IsDropDownOpen && drop.Contains(args.Position))
            {
                PopupCalendar.OnMousePressed(args);
                return AdoptCalendarSelection();
            }
            if (GetToggleRect().Contains(args.Position))
            {
                if (IsDropDownOpen) { CloseDropDown(); }
                else { OpenDropDown(); }
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>命中测试：浮层展开时其区域也归本控件。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中元素。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (IsDropDownOpen && GetDropDownRect().Contains(point))
            {
                return this;
            }
            return UiElement::HitTest(point);
        }

        /// <summary>键盘：Esc 收起、Enter 采用、Down 展开，导航键交给日历但保持浮层。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return UiElement::OnKeyPressed(args); }
            if (args.Key == UiKey::Escape && IsDropDownOpen)
            {
                return CloseDropDown();
            }
            if ((args.Key == UiKey::Enter || args.Key == UiKey::Space) && IsDropDownOpen)
            {
                AdoptCalendarSelection();
                return true;
            }
            if (!IsDropDownOpen && args.Key == UiKey::Down)
            {
                return OpenDropDown();
            }
            if (IsDropDownOpen)
            {
                // 方向键/翻月键只更新日历里的高亮日期；真正提交由 Enter 或鼠标点击完成
                PopupCalendar.OnKeyPressed(args);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }
    };

    // ========================================================================
    //  TimePicker —— 时分选择与步进
    // ========================================================================

    /// <summary>时间选择器：显示 HH:mm，左右键切字段、上下键步进。</summary>
    class TimePicker final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TimePicker"; }

        /// <summary>小时（0..23）。</summary>
        Int32 Hour = 9;
        /// <summary>分钟（0..59）。</summary>
        Int32 Minute = 30;
        /// <summary>当前编辑字段（0 = 小时，1 = 分钟）。</summary>
        Int32 ActiveField = 0;
        /// <summary>是否绘制上下步进按钮。</summary>
        bool ShowButtons = true;
        /// <summary>焦点边框色。</summary>
        Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>活动字段底色。</summary>
        Drawing::Color ActiveFieldBackground = Drawing::Color::FromArgb(0xFFD0EBFFu);
        /// <summary>时间变化回调。</summary>
        Delegate<void(TimePicker&)> TimeChanged;

        /// <summary>构造：白底、灰边框、4/2 内边距。</summary>
        TimePicker()
        {
            Padding = UiThickness(4, 2, 4, 2);
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>时间文本（HH:mm）。</summary>
        /// <returns>格式化后的文本。</returns>
        [[nodiscard]] String DisplayText() const
        {
            String text = GuiPadNumber(Hour, 2);
            text.PushBack(':');
            text.Append(GuiPadNumber(Minute, 2));
            return text;
        }

        /// <summary>设置时间（自动取模回绕）。</summary>
        /// <param name="hour">小时。</param>
        /// <param name="minute">分钟。</param>
        /// <returns>值发生变化返回 true。</returns>
        bool SetTime(Int32 hour, Int32 minute)
        {
            hour %= 24;
            if (hour < 0) { hour += 24; }
            minute %= 60;
            if (minute < 0) { minute += 60; }
            if (hour == Hour && minute == Minute) { return false; }
            Hour = hour;
            Minute = minute;
            InvalidateMeasure();
            if (TimeChanged != nullptr) { TimeChanged(*this); }
            return true;
        }

        /// <summary>按当前字段增减，字段自动回绕。</summary>
        /// <param name="delta">增量（负数表示减小）。</param>
        /// <returns>值发生变化返回 true。</returns>
        bool Step(Int32 delta)
        {
            if (ActiveField == 0) { return SetTime(Hour + delta, Minute); }
            return SetTime(Hour, Minute + delta);
        }

        /// <summary>切换编辑字段。</summary>
        /// <param name="field">0 = 小时，1 = 分钟。</param>
        void SetActiveField(Int32 field) noexcept
        {
            ActiveField = field != 0 ? 1 : 0;
        }

        /// <summary>可否获得键盘焦点。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>焦点变化：同步边框色。</summary>
        /// <param name="focused">是否获得焦点。</param>
        void OnFocusChanged(bool focused) override
        {
            BorderBrush = focused ? FocusBorder : Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>上/下按钮矩形。</summary>
        /// <param name="up">true 取上按钮。</param>
        /// <returns>按钮矩形；隐藏按钮时为空。</returns>
        [[nodiscard]] UiRect GetButtonRect(bool up) const noexcept
        {
            if (!ShowButtons) { return UiRect(0, 0, 0, 0); }
            const UiRect rect = GetFinalRect();
            const Int32 width = ShowButtons ? 16 : 0;
            const Int32 height = rect.Height / 2;
            return UiRect(rect.X + rect.Width - width,
                          up ? rect.Y : rect.Y + height, width, height);
        }

        /// <summary>测量：时间文本 + 按钮 + 内边距。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(DisplayText().View(), 1);
            return UiSize(textWidth + (ShowButtons ? 16 : 0) + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(1) + Padding.Vertical());
        }

        /// <summary>绘制时间文本、活动字段底色与步进按钮。</summary>
        /// <param name="context">绘制上下文。</param>
        /// <summary>主题表面色（输入框底色、活动字段底色）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            BorderBrush = border;
            ActiveFieldBackground = hover;
        }

        /// <summary>主题强调色（聚焦描边）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            FocusBorder = color;
        }

        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect rect = GetFinalRect();
            if (rect.Width <= 0 || rect.Height <= 0) { return; }
            const Int32 textY = rect.Y + Padding.Top;
            const Int32 charWidth = GuiFontMetrics::MeasureWidth(StringView("0"), 1);
            const Int32 fieldWidth = charWidth > 0 ? charWidth * 2 : 12;
            if (ActiveField == 0)
            {
                context.FillRectangle(UiRect(rect.X + Padding.Left, textY,
                                             fieldWidth, GuiFontMetrics::GlyphHeight()),
                                      ActiveFieldBackground);
            }
            else
            {
                context.FillRectangle(UiRect(rect.X + Padding.Left + fieldWidth + charWidth,
                                             textY, fieldWidth, GuiFontMetrics::GlyphHeight()),
                                      ActiveFieldBackground);
            }
            context.DrawText(DisplayText().View(), rect.X + Padding.Left, textY,
                             Foreground, 1);
            if (!ShowButtons) { return; }
            const UiRect up = GetButtonRect(true);
            const UiRect down = GetButtonRect(false);
            context.DrawRectangleOutline(up, BorderBrush);
            context.DrawRectangleOutline(down, BorderBrush);
            context.DrawText(StringView("+"), up.X + (up.Width - 6) / 2, up.Y, Foreground, 1);
            context.DrawText(StringView("-"), down.X + (down.Width - 6) / 2, down.Y,
                             Foreground, 1);
        }

        /// <summary>鼠标：按钮步进，点击文本切换字段。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (GetButtonRect(true).Contains(args.Position)) { return Step(1); }
            if (GetButtonRect(false).Contains(args.Position)) { return Step(-1); }
            const UiRect rect = GetFinalRect();
            if (rect.Contains(args.Position))
            {
                const Int32 center = rect.X + rect.Width / 2;
                SetActiveField(args.Position.X < center ? 0 : 1);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：左右切字段、上下步进、Home/End 归零。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return UiElement::OnKeyPressed(args); }
            switch (args.Key)
            {
            case UiKey::Left:
                SetActiveField(0);
                return true;
            case UiKey::Right:
                SetActiveField(1);
                return true;
            case UiKey::Up:
                return Step(1);
            case UiKey::Down:
                return Step(-1);
            case UiKey::Home:
                return SetTime(0, 0);
            case UiKey::End:
                return SetTime(23, 59);
            default:
                break;
            }
            return UiElement::OnKeyPressed(args);
        }
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_GUIDATEPICKER_H
