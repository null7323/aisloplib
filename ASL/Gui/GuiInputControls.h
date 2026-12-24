#pragma once

// ============================================================================
//  ASL/Gui/GuiInputControls.h
//  GUI 输入类控件（第三轮）：密码框、数值调节器、三态开关、连发按钮、
//  月历与自动补全输入框
//
//    * PasswordBox        —— 单行密码框（掩码渲染 + 末字符明文 + 焦点光标）
//    * NumericUpDown      —— 整数数值框（右端上下按钮 + 键盘步进 + 区间钳制）
//    * ToggleButton       —— 可三态的开关按钮（勾选/横杠视觉 + 三条独立回调）
//    * RepeatButton       —— 连发按钮（按下立即一次 + 延时后按间隔重复）
//    * Calendar           —— 月历（公历网格 + 点击/键盘选日）
//    * AutoCompleteTextBox —— 前缀补全的单行输入框（浮层建议列表）
//
//  全部控件只依赖 Gui.h 已暴露的 UiElement 布局/输入/渲染骨架：
//  Measure/Arrange 走两趟整数像素布局，OnRender 先调基类画背景与边框，
//  输入虚函数返回 true 表示事件已被消费（上层据此停止冒泡）。
//  控件自身不持有计时器或输入路由，重复触发与焦点转移都由调用方驱动。
// ============================================================================

// Gui.h 已把公共依赖（Json / Collections / Memory）放在全局作用域展开，
// 这里只需包含它即可。
#ifndef ASL_GUI_BASE_H
    #include "Gui.h"
#endif

#include <utility>
#include <vector>


// 正文守卫：本头可能在 Gui.h 的末尾被包含一次，也可能被用户直接包含
// （此时上面的反向包含会先把 Gui.h 展开）。宏保证正文只展开一次。
#ifndef ASL_GUI_INPUT_CONTROLS_BODY
#define ASL_GUI_INPUT_CONTROLS_BODY 1

namespace ASL::Gui
{
    // ========================================================================
    //  PasswordBox —— 密码输入框
    // ========================================================================

    /// <summary>
    /// 单行密码框。内部只保存真实字符，渲染时按 <c>PasswordChar</c> 逐个掩码；
    /// 编辑语义与 <c>TextBox</c> 一致（插入/退格/删除/Home/End/左右移动），
    /// 但插入受 <c>MaxLength</c> 限制，且任何内容变化都会触发
    /// <c>PasswordChanged</c>，光标移动不算变化。
    /// </summary>
    /// <remarks>
    /// 控件不主动索取焦点：由上层在命中/制表切换时调用 <see cref="SetFocus"/>。
    /// 失焦后不再接收按键（<c>OnKeyPressed</c> 返回 false，事件继续冒泡）。
    /// </remarks>
    class PasswordBox final : public UiElement
    {
    public:
        /// <summary>真实明文内容（渲染时被掩码，不会被显示）。</summary>
        String Text;
        /// <summary>掩码字符，默认 '*'；可改成 '•' 之外的任意 ASCII 单字节。</summary>
        char PasswordChar = '*';
        /// <summary>允许的最大字符数；0 表示不限制。仅在插入新字符时检查。</summary>
        SizeType MaxLength = 0;
        /// <summary>空内容时显示的占位提示（Watermark）。</summary>
        String Placeholder;
        /// <summary>占位提示颜色。</summary>
        Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF9A9A9Au);
        /// <summary>是否持有键盘焦点；为 true 时才绘制光标并响应编辑键。</summary>
        bool HasFocus = false;
        /// <summary>
        /// 是否把最后一个字符显示为明文。仅在 <c>HasFocus</c> 为 true 时生效，
        /// 便于用户确认刚输入的末位而不暴露整串内容。
        /// </summary>
        bool RevealLast = true;
        /// <summary>明文与掩码字符的颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>获得焦点时使用的边框色；失焦后恢复为中性灰。</summary>
        Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>
        /// 内容变化通知。只在插入/退格/删除真正改动 <c>Text</c> 后调用一次，
        /// 纯光标移动不触发；回调参数为该密码框自身。
        /// </summary>
        Delegate<void(PasswordBox&)> PasswordChanged;

        /// <summary>
        /// 构造：给定 4/2 像素内边距，并预置白底与中性灰边框，
        /// 使空内容在没有父容器背景时也可见。
        /// </summary>
        PasswordBox()
        {
            Padding = UiThickness(4, 2, 4, 2);
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>当前光标在明文中的插入位置（0 到 <c>Text.Length()</c> 之间）。</summary>
        /// <returns>以字符个数计的光标下标，可直接用于切片。</returns>
        [[nodiscard]] SizeType CaretIndex() const noexcept { return caret; }

        /// <summary>设置插入位置（越界钳制）。</summary>
        /// <param name="index">新光标下标。</param>
        void SetCaretIndex(SizeType index) noexcept
        {
            caret = index > Text.Length() ? Text.Length() : index;
        }

        /// <summary>可聚焦：参与 Tab 导航，并在点击时由 UiSurface 转移焦点。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>焦点变化时同步 <c>HasFocus</c> 与边框色（由 UiSurface 调用）。</summary>
        /// <param name="focused">是否获得焦点。</param>
        void OnFocusChanged(bool focused) override { SetFocus(focused); }

        /// <summary>
        /// 切换焦点态并同步边框颜色：聚焦用 <c>FocusBorder</c>，
        /// 失焦用 0xFF707070 中性灰。不清空内容，也不移动光标。
        /// </summary>
        /// <param name="focused">true 表示获得焦点，false 表示失去焦点。</param>
        void SetFocus(bool focused)
        {
            HasFocus = focused;
            BorderBrush = focused ? FocusBorder : Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>
        /// 测量：宽度取明文长度对应字宽与 60 像素的较大值再加内边距，
        /// 高度为单行字形高加内边距。可用空间不参与裁剪，交由父面板决定。
        /// </summary>
        /// <param name="available">父元素给出的可用空间，本控件不据此收缩。</param>
        /// <returns>不含外边距的内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const StringView sample = Text.IsEmpty() ? Placeholder.View() : Text.View();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(sample, 1);
            return UiSize((textWidth > 60 ? textWidth : 60) + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight() + Padding.Vertical());
        }

        /// <summary>
        /// 键盘编辑。映射规则与 <c>TextBox</c> 完全一致：
        /// 左右移动一格、Home/End 跳到两端；退格删除光标前一字符并左移，
        /// 删除移除光标处字符（光标不动）；0x20..0x7E 的可打印字符插入到光标处。
        /// 达到 <c>MaxLength</c> 后插入被静默忽略，但按键仍算已消费。
        /// </summary>
        /// <param name="args">键位与可打印字符；箭头键时字符字段应为 '\0'。</param>
        /// <returns>有焦点时恒为 true（本控件消费全部编辑键），无焦点时为 false。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!HasFocus)
            {
                return false;
            }
            bool changed = false;
            if (args.Key == UiKey::Left && caret > 0)
            {
                --caret;
                return true;
            }
            if (args.Key == UiKey::Right && caret < Text.Length())
            {
                ++caret;
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                caret = 0;
                return true;
            }
            if (args.Key == UiKey::End)
            {
                caret = Text.Length();
                return true;
            }
            if (args.Key == UiKey::Backspace && caret > 0)
            {
                String next;
                next.Append(Text.View().SubView(0, caret - 1));
                next.Append(Text.View().SubView(caret, Text.Length() - caret));
                Text = std::move(next);
                --caret;
                changed = true;
            }
            else if (args.Key == UiKey::Delete && caret < Text.Length())
            {
                String next;
                next.Append(Text.View().SubView(0, caret));
                next.Append(Text.View().SubView(caret + 1, Text.Length() - caret - 1));
                Text = std::move(next);
                changed = true;
            }
            else if (args.Character >= 0x20 && args.Character <= 0x7E)
            {
                if (MaxLength == 0 || Text.Length() < MaxLength)
                {
                    String next;
                    next.Append(Text.View().SubView(0, caret));
                    next.Append(args.Character);
                    next.Append(Text.View().SubView(caret, Text.Length() - caret));
                    Text = std::move(next);
                    ++caret;
                    changed = true;
                }
            }
            if (changed && PasswordChanged != nullptr)
            {
                PasswordChanged(*this);
            }
            return true;
        }

        /// <summary>
        /// 渲染：先由基类铺背景与边框，再把明文逐字符替换成掩码后绘制。
        /// 当 <c>RevealLast</c> 且持焦点时末字符保留原文；持焦点时在光标下标处
        /// 画一条 1 像素宽、字形高的竖线（闪烁节奏由上层驱动）。
        /// </summary>
        /// <param name="context">渲染上下文，裁剪区域已由 RenderSelfAndChildren 压好。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const SizeType length = Text.Length();
            const Int32 textX = finalRect.X + Padding.Left;
            const Int32 textY = finalRect.Y + Padding.Top;
            if (length == 0)
            {
                if (!Placeholder.IsEmpty())
                {
                    context.DrawText(Placeholder.View(), textX, textY, PlaceholderColor);
                }
            }
            else
            {
                const bool revealLast = RevealLast && HasFocus;
                String masked(PasswordChar, length);
                if (revealLast)
                {
                    masked[length - 1] = Text[length - 1];
                }
                context.DrawText(masked.View(), textX, textY, Foreground);
            }
            if (HasFocus)
            {
                // 光标前缀全为掩码字符（末位明文宽度由字体的等宽假设吸收）
                const SizeType caretIndex = (caret > length) ? length : caret;
                String prefix(PasswordChar, caretIndex);
                const Int32 caretX = textX + GuiFontMetrics::MeasureWidth(prefix.View(), 1);
                context.FillRectangle(UiRect(caretX, textY, 1, GuiFontMetrics::GlyphHeight()), Foreground);
            }
        }

    private:
        /// <summary>插入点下标：0 = 串首，Text.Length() = 串尾，恒被钳制在有效范围内。</summary>
        SizeType caret = 0;
    };

    // ========================================================================
    //  NumericUpDown —— 整数数值调节框
    // ========================================================================

    /// <summary>
    /// 整数数值框。右端带有上下两个步进按钮（各占高度一半），
    /// 支持鼠标点击与键盘 Up/Down（±<c>Step</c>）、PageUp/PageDown（±10 倍步长）、
    /// Home/End（直达下/上界）。所有写入都经 <see cref="Clamp"/> 限制在
    /// [<c>Minimum</c>, <c>Maximum</c>] 内，值真正变化时才回调 <c>ValueChanged</c>。
    /// </summary>
    /// <remarks>
    /// 本控件不做焦点仲裁：键盘处理不检查 <c>HasFocus</c>，由上层（如
    /// <c>UiSurface</c>）只把按键投递给焦点元素；<c>HasFocus</c> 仅用于视觉。
    /// </remarks>
    class NumericUpDown final : public UiElement
    {
    public:
        /// <summary>当前值，恒位于 [Minimum, Maximum] 区间内。</summary>
        Int32 Value = 0;
        /// <summary>允许的下界（含）；区间反序时以本轮 Minimum 为准。</summary>
        Int32 Minimum = 0;
        /// <summary>允许的上界（含）。</summary>
        Int32 Maximum = 100;
        /// <summary>单次步进量，可为负值（此时 Up 实际递减）。</summary>
        Int32 Step = 1;
        /// <summary>右端步进按钮列宽（像素）；&lt;= 0 时不显示按钮，也不响应点击。</summary>
        Int32 ButtonWidth = 14;
        /// <summary>是否持焦点；仅影响是否重绘焦点边框，不影响按键处理。</summary>
        bool HasFocus = false;
        /// <summary>显示在数值前的前缀（不参与编辑与解析）。</summary>
        String Prefix;
        /// <summary>显示在数值后的后缀（不参与编辑与解析）。</summary>
        String Suffix;
        /// <summary>到达端点后是否回绕到另一端（默认关闭，保持旧版钳制语义）。</summary>
        bool IsWrapEnabled = false;
        /// <summary>
        /// 值变化通知。只有钳制后的结果与旧值不同才调用一次，
        /// 递增递减撞到边界后重复操作不会重复通知。
        /// </summary>
        Delegate<void(NumericUpDown&)> ValueChanged;

        /// <summary>前景色（数值文本与步进三角共用）。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>获得焦点时的边框色。</summary>
        Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u);

        /// <summary>
        /// 构造：预置 4/2 内边距、白底与中性灰边框，
        /// 并把初始 <c>Value</c>（默认 0）按当前区间钳制一次。
        /// </summary>
        NumericUpDown()
        {
            Padding = UiThickness(4, 2, 4, 2);
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
            Value = Clamp(Value);
        }

        /// <summary>
        /// 把任意整数收进当前合法区间。区间反序（Minimum 大于 Maximum）时
        /// 直接返回 Minimum，保证结果确定而不是随机落在端点。
        /// </summary>
        /// <param name="value">待钳制的原始值，可远超出区间。</param>
        /// <returns>位于 [Minimum, Maximum] 内的结果。</returns>
        [[nodiscard]] Int32 Clamp(Int32 value) const noexcept
        {
            if (Minimum > Maximum)
            {
                return Minimum;
            }
            if (value < Minimum)
            {
                return Minimum;
            }
            if (value > Maximum)
            {
                return Maximum;
            }
            return value;
        }

        /// <summary>
        /// 写入新值：先钳制，再与旧值比较；相同则静默返回，不同才赋值并触发
        /// <c>ValueChanged</c>。用于程序化赋值与全部交互路径。
        /// </summary>
        /// <param name="value">目标值，超出区间会被钳制而非拒绝。</param>
        void SetValue(Int32 value)
        {
            const Int32 clamped = Clamp(value);
            if (clamped == Value)
            {
                return;
            }
            Value = clamped;
            if (ValueChanged != nullptr)
            {
                ValueChanged(*this);
            }
        }

        /// <summary>按步数前进（正数递增、负数递减），等价于连续按键。</summary>
        /// <param name="steps">步数，内部按 64 位计算避免溢出。</param>
        void StepBy(Int32 steps)
        {
            ApplyDelta(static_cast<Int64>(steps) * static_cast<Int64>(Step));
        }

        /// <summary>显示文本（前缀 + 数值 + 后缀），编辑中返回编辑缓冲。</summary>
        /// <returns>用于绘制/测量的文本。</returns>
        [[nodiscard]] String DisplayText() const
        {
            return isEditing ? editBuffer : StringOfValue();
        }

        /// <summary>切换焦点态并同步边框颜色（聚焦用 FocusBorder，失焦用中性灰）。</summary>
        /// <param name="focused">true 表示获得焦点，false 表示失去焦点。</param>
        void SetFocus(bool focused)
        {
            HasFocus = focused;
            if (!focused && isEditing)
            {
                CommitEdit();
            }
            BorderBrush = focused ? FocusBorder : Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>可聚焦：参与 Tab 导航与键盘编辑。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>焦点变化时同步焦点态（由 UiSurface 调用）。</summary>
        /// <param name="focused">是否获得焦点。</param>
        void OnFocusChanged(bool focused) override { SetFocus(focused); }

        /// <summary>是否正在编辑文本缓冲。</summary>
        /// <returns>编辑中返回 true。</returns>
        [[nodiscard]] bool IsEditing() const noexcept { return isEditing; }

        /// <summary>当前编辑缓冲（未编辑时为空串）。</summary>
        /// <returns>编辑文本。</returns>
        [[nodiscard]] const String& EditingText() const noexcept { return editBuffer; }

        /// <summary>提交编辑缓冲：解析整数、钳制后写入 Value 并触发通知。</summary>
        /// <returns>提交了有效文本返回 true。</returns>
        bool CommitEdit()
        {
            if (!isEditing)
            {
                return false;
            }
            isEditing = false;
            const StringView text = editBuffer.View();
            if (text.IsEmpty() || (text.Length() == 1 && text[0] == '-'))
            {
                editBuffer.Clear();
                return false;
            }
            bool negative = false;
            SizeType index = 0;
            if (text[0] == '-')
            {
                negative = true;
                index = 1;
            }
            Int64 result = 0;
            for (; index < text.Length(); ++index)
            {
                const char digit = text[index];
                if (digit < '0' || digit > '9') { break; }
                result = result * 10 + static_cast<Int64>(digit - '0');
                if (result > 2147483648LL) { result = 2147483648LL; }
            }
            const Int64 signedValue = negative ? -result : result;
            Int64 bounded = signedValue;
            if (bounded < -2147483648LL) { bounded = -2147483648LL; }
            if (bounded > 2147483647LL) { bounded = 2147483647LL; }
            SetValue(static_cast<Int32>(bounded));
            editBuffer.Clear();
            return true;
        }

        /// <summary>放弃编辑缓冲，不改变 Value。</summary>
        void CancelEdit() noexcept
        {
            isEditing = false;
            editBuffer.Clear();
        }

        /// <summary>
        /// 测量：以 60 像素为文本区最小宽，加上右端按钮列与内边距；
        /// 高度为字形高加内边距，不足以容纳步进按钮时仍由 Arrange 阶段拉伸。
        /// </summary>
        /// <param name="available">父元素给出的可用空间，本控件不据此收缩。</param>
        /// <returns>不含外边距的内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const String shown = DisplayText();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(shown.View(), 1);
            const Int32 contentWidth = (textWidth > 60 ? textWidth : 60);
            const Int32 columnWidth = (ButtonWidth > 0) ? ButtonWidth : 0;
            return UiSize(contentWidth + columnWidth + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight() + Padding.Vertical());
        }

        /// <summary>
        /// 鼠标按下：仅接受落在自身矩形内的左键。命中上半按钮加 <c>Step</c>，
        /// 命中下半按钮减 <c>Step</c>，点中文本区只吞掉事件不改值；
        /// 越界坐标不处理，交还基类回调。
        /// </summary>
        /// <param name="args">表面坐标与按键；坐标按 finalRect 判定，不做越界钳制。</param>
        /// <returns>坐标命中且为左键时 true，否则转发基类结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            HasFocus = true;
            BorderBrush = FocusBorder;
            UiElement::OnMousePressed(args);
            const UiRect up = UpButtonRect();
            if (!up.IsEmpty() && up.Contains(args.Position))
            {
                ApplyDelta(static_cast<Int64>(Step));
                return true;
            }
            const UiRect down = DownButtonRect();
            if (!down.IsEmpty() && down.Contains(args.Position))
            {
                ApplyDelta(-static_cast<Int64>(Step));
                return true;
            }
            return true;
        }

        /// <summary>
        /// 键盘步进：Up/Down 各走一个 Step，PageUp/PageDown 走 10 个 Step，
        /// Home/End 直接落到 Minimum/Maximum。delta 用 64 位计算后钳制，
        /// 因此大 Step 也不会溢出回绕。
        /// </summary>
        /// <param name="args">键位；其它键不消费并返回 false 以便冒泡。</param>
        /// <returns>处理了上述六种键之一时 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (isEditing)
            {
                if (args.Key == UiKey::Enter)
                {
                    CommitEdit();
                    return true;
                }
                if (args.Key == UiKey::Escape)
                {
                    CancelEdit();
                    return true;
                }
                if (args.Key == UiKey::Backspace)
                {
                    if (editBuffer.Length() > 0)
                    {
                        String next;
                        next.Append(editBuffer.View().SubView(0, editBuffer.Length() - 1));
                        editBuffer = std::move(next);
                    }
                    return true;
                }
                if (args.Character >= '0' && args.Character <= '9' && editBuffer.Length() < 11)
                {
                    editBuffer.Append(args.Character);
                    return true;
                }
                if (args.Character == '-' && editBuffer.IsEmpty())
                {
                    editBuffer.Append('-');
                    return true;
                }
                return true;
            }
            if ((args.Character >= '0' && args.Character <= '9') || args.Character == '-')
            {
                isEditing = true;
                editBuffer.Clear();
                editBuffer.Append(args.Character);
                return true;
            }
            switch (args.Key)
            {
                case UiKey::Up:
                    ApplyDelta(static_cast<Int64>(Step));
                    return true;
                case UiKey::Down:
                    ApplyDelta(-static_cast<Int64>(Step));
                    return true;
                case UiKey::PageUp:
                    ApplyDelta(static_cast<Int64>(Step) * 10);
                    return true;
                case UiKey::PageDown:
                    ApplyDelta(-static_cast<Int64>(Step) * 10);
                    return true;
                case UiKey::Home:
                    ApplyDelta(static_cast<Int64>(Minimum) - static_cast<Int64>(Value));
                    return true;
                case UiKey::End:
                    ApplyDelta(static_cast<Int64>(Maximum) - static_cast<Int64>(Value));
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>滚轮：按 Step 递增/递减（编辑中先提交）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled || args.Delta == 0) { return false; }
            if (isEditing) { CommitEdit(); }
            ApplyDelta(args.Delta > 0 ? static_cast<Int64>(Step) : -static_cast<Int64>(Step));
            return true;
        }

        /// <summary>
        /// 渲染：基类背景与边框之后，画左对齐的数值文本（裁剪在文本区内，
        /// 不会压到按钮列），再画右端分隔线与上下两个三级阶梯三角。
        /// 按钮列过窄或矩形过小时跳过对应装饰，不越出 finalRect。
        /// </summary>
        /// <param name="context">渲染上下文，坐标全部基于 finalRect 计算。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 columnWidth = EffectiveButtonWidth();
            const Int32 contentWidth = finalRect.Width - Padding.Horizontal() - columnWidth;
            if (contentWidth > 0)
            {
                const UiRect textArea(finalRect.X + Padding.Left, finalRect.Y + Padding.Top,
                                      contentWidth, finalRect.Height - Padding.Vertical());
                context.PushClip(textArea);
                const String text = DisplayText();
                const Int32 textY =
                    finalRect.Y + (finalRect.Height - GuiFontMetrics::MeasureHeight()) / 2;
                context.DrawText(text.View(), textArea.X, textY, Foreground);
                if (isEditing)
                {
                    const Int32 caretX =
                        textArea.X + GuiFontMetrics::MeasureWidth(text.View(), 1);
                    context.FillRectangle(
                        UiRect(caretX, textY, 1, GuiFontMetrics::GlyphHeight()), Foreground);
                }
                context.PopClip();
            }
            if (columnWidth <= 0)
            {
                return;
            }
            const UiRect up = UpButtonRect();
            const UiRect down = DownButtonRect();
            if (!up.IsEmpty())
            {
                context.FillRectangle(UiRect(up.X, up.Y, 1, up.Height),
                                      Drawing::Color::FromArgb(0xFFB0B0B0u));
                DrawStepTriangle(context, up, true);
            }
            if (!down.IsEmpty())
            {
                context.FillRectangle(UiRect(down.X, down.Y, 1, down.Height),
                                      Drawing::Color::FromArgb(0xFFB0B0B0u));
                DrawStepTriangle(context, down, false);
            }
        }

    private:
        /// <summary>可用的按钮列宽：ButtonWidth 被自身宽度夹住，负数或零视为不显示。</summary>
        /// <returns>0 到 finalRect.Width 之间的像素宽度。</returns>
        [[nodiscard]] Int32 EffectiveButtonWidth() const noexcept
        {
            if (ButtonWidth <= 0 || finalRect.Width <= 0)
            {
                return 0;
            }
            return (ButtonWidth < finalRect.Width) ? ButtonWidth : finalRect.Width;
        }

        /// <summary>上半（加值）按钮的矩形；宽度不足或高度为 0 时返回空矩形。</summary>
        /// <returns>finalRect 右上角、宽度为按钮列宽、高度为一半的矩形。</returns>
        [[nodiscard]] UiRect UpButtonRect() const noexcept
        {
            const Int32 width = EffectiveButtonWidth();
            if (width <= 0 || finalRect.Height < 2)
            {
                return UiRect();
            }
            const Int32 half = finalRect.Height / 2;
            return UiRect(finalRect.X + finalRect.Width - width, finalRect.Y, width, half);
        }

        /// <summary>下半（减值）按钮的矩形；与上半互补，余数行归入下半。</summary>
        /// <returns>finalRect 右下角、宽度为按钮列宽、高度为剩余一半的矩形。</returns>
        [[nodiscard]] UiRect DownButtonRect() const noexcept
        {
            const Int32 width = EffectiveButtonWidth();
            if (width <= 0 || finalRect.Height < 2)
            {
                return UiRect();
            }
            const Int32 half = finalRect.Height / 2;
            return UiRect(finalRect.X + finalRect.Width - width, finalRect.Y + half, width,
                          finalRect.Height - half);
        }

        /// <summary>
        /// 在按钮矩形中心画 5/3/1 像素宽的三行阶梯三角；
        /// up 为 true 时尖朝上，否则朝下。高度不足 5 像素时退化为单点。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="button">按钮矩形（决定三角中点）。</param>
        /// <param name="up">true 画加值箭头，false 画减值箭头。</param>
        void DrawStepTriangle(RenderContext& context, const UiRect& button, bool up) const
        {
            if (button.IsEmpty())
            {
                return;
            }
            const Int32 centerX = button.X + button.Width / 2;
            const Int32 centerY = button.Y + button.Height / 2;
            if (button.Height < 5 || button.Width < 5)
            {
                context.FillRectangle(UiRect(centerX, centerY, 1, 1), Foreground);
                return;
            }
            for (Int32 row = 0; row < 3; ++row)
            {
                const Int32 width = 5 - 2 * row;
                const Int32 x = centerX - 2 + row;
                const Int32 y = up ? (centerY - 1 + row) : (centerY + 1 - row);
                context.FillRectangle(UiRect(x, y, width, 1), Foreground);
            }
        }

        /// <summary>
        /// 把 delta 加到当前值上并钳制。用 64 位中间量避免
        /// <c>Value + 10 * Step</c> 之类表达式溢出，再交回 SetValue 统一通知。
        /// </summary>
        /// <param name="delta">增量，可正可负，范围超出区间时被截断到端点。</param>
        void ApplyDelta(Int64 delta)
        {
            const Int64 next = static_cast<Int64>(Value) + delta;
            if (IsWrapEnabled && Minimum <= Maximum)
            {
                const Int64 span = static_cast<Int64>(Maximum) - Minimum + 1;
                if (next > static_cast<Int64>(Maximum))
                {
                    SetValue(static_cast<Int32>(
                        static_cast<Int64>(Minimum) + (next - Maximum - 1) % span));
                    return;
                }
                if (next < static_cast<Int64>(Minimum))
                {
                    SetValue(static_cast<Int32>(
                        static_cast<Int64>(Maximum) - (Minimum - next - 1) % span));
                    return;
                }
            }
            SetValue((next > static_cast<Int64>(Maximum))
                         ? Maximum
                         : ((next < static_cast<Int64>(Minimum))
                                ? Minimum
                                : static_cast<Int32>(next)));
        }

        /// <summary>
        /// 把当前值转成十进制文本（含负号），用于测量与绘制。
        /// 纯手工转换以避免引入本地化/格式化模块依赖。
        /// </summary>
        /// <returns>不含前导零的十进制字符串，负值带 '-' 前缀。</returns>
        [[nodiscard]] String StringOfValue() const
        {
            char digits[10];
            SizeType digitCount = 0;
            const bool negative = Value < 0;
            UInt32 magnitude = negative ? (0u - static_cast<UInt32>(Value))
                                        : static_cast<UInt32>(Value);
            do
            {
                digits[digitCount] = static_cast<char>('0' + (magnitude % 10u));
                ++digitCount;
                magnitude /= 10u;
            } while (magnitude != 0);
            char buffer[12];
            SizeType length = 0;
            if (negative)
            {
                buffer[length] = '-';
                ++length;
            }
            while (digitCount > 0)
            {
                --digitCount;
                buffer[length] = digits[digitCount];
                ++length;
            }
            String text(buffer, length);
            if (Prefix.IsEmpty() && Suffix.IsEmpty()) { return text; }
            String decorated = Prefix;
            decorated.Append(text);
            decorated.Append(Suffix);
            return decorated;
        }

        /// <summary>是否正在编辑文本缓冲。</summary>
        bool isEditing = false;
        /// <summary>编辑缓冲（十进制字符与可选负号）。</summary>
        String editBuffer;
    };

    // ========================================================================
    //  ToggleButton —— 三态开关按钮
    // ========================================================================

    /// <summary>开关按钮的三种选中态。</summary>
    enum class UiToggleState : UInt8
    {
        /// <summary>未选中（默认）。</summary>
        Unchecked,
        /// <summary>已选中。</summary>
        Checked,
        /// <summary>不确定态，仅在 IsThreeState 时可进入。</summary>
        Indeterminate
    };

    /// <summary>
    /// 开关按钮。两态时点击在 Unchecked/Checked 之间来回；
    /// 三态时按 Unchecked → Checked → Indeterminate → Unchecked 循环。
    /// 状态每次真正变化只触发与目标态对应的那一个回调。
    /// </summary>
    /// <remarks>
    /// 左侧固定 16 像素作为勾选区：Checked 画两笔对勾，Indeterminate 画一条横杠，
    /// Unchecked 留空。按下、悬停、选中各用不同底色，边框在选中时加深。
    /// </remarks>
    class ToggleButton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ToggleButton"; }

        /// <summary>按钮标签文本；为空时只显示左侧勾选区。</summary>
        String Text;
        /// <summary>当前状态；通过 <see cref="SetState"/> 写入以保证回调成对。</summary>
        UiToggleState State = UiToggleState::Unchecked;
        /// <summary>是否允许 Indeterminate 态参与点击循环；默认两态。</summary>
        bool IsThreeState = false;
        /// <summary>文本缩放倍数（大于等于 1 的整数）。</summary>
        Int32 FontScale = 1;

        /// <summary>进入 Checked 时调用，参数为按钮自身；重复置同一状态不触发。</summary>
        Delegate<void(ToggleButton&)> Checked;
        /// <summary>回到 Unchecked 时调用；初始构造不触发。</summary>
        Delegate<void(ToggleButton&)> Unchecked;
        /// <summary>进入 Indeterminate 时调用；两态模式下永远不会触发。</summary>
        Delegate<void(ToggleButton&)> Indeterminate;

        /// <summary>前景色（标签与勾选标记共用）。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>普通未选中态底色。</summary>
        Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFE1E1E1u);
        /// <summary>悬停底色（未选中时）。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFD0EBFFu);
        /// <summary>按下瞬间的底色，优先于选中/悬停色。</summary>
        Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFFB9D6F0u);
        /// <summary>Checked 态底色。</summary>
        Drawing::Color CheckedBackground = Drawing::Color::FromArgb(0xFFCCE4F7u);
        /// <summary>Indeterminate 态底色。</summary>
        Drawing::Color IndeterminateBackground = Drawing::Color::FromArgb(0xFFEDEDEDu);
        /// <summary>普通边框色。</summary>
        Drawing::Color NormalBorder = Drawing::Color::FromArgb(0xFF707070u);
        /// <summary>Checked 态的加深边框色。</summary>
        Drawing::Color CheckedBorder = Drawing::Color::FromArgb(0xFF0078D7u);

        /// <summary>构造：4/2 内边距 + 常态底色与边框，尺寸随内容自适应。</summary>
        ToggleButton()
        {
            Padding = UiThickness(4, 2, 4, 2);
            Background = NormalBackground;
            BorderBrush = NormalBorder;
        }

        /// <summary>当前是否处于 Checked 态（Indeterminate 不算选中）。</summary>
        /// <returns>State 为 Checked 时 true。</returns>
        [[nodiscard]] bool IsChecked() const noexcept { return State == UiToggleState::Checked; }

        /// <summary>
        /// 设置状态：与当前相同则直接返回；变化后只调用目标态对应的那一个回调，
        /// 不额外补发“离开旧态”的通知。
        /// </summary>
        /// <param name="state">目标状态；即使 IsThreeState 为 false 也允许程序化置为 Indeterminate。</param>
        void SetState(UiToggleState state)
        {
            if (State == state)
            {
                return;
            }
            State = state;
            if (state == UiToggleState::Checked)
            {
                if (Checked != nullptr)
                {
                    Checked(*this);
                }
            }
            else if (state == UiToggleState::Unchecked)
            {
                if (Unchecked != nullptr)
                {
                    Unchecked(*this);
                }
            }
            else if (Indeterminate != nullptr)
            {
                Indeterminate(*this);
            }
        }

        /// <summary>
        /// 按当前模式推进一档：两态在 Unchecked/Checked 间翻转
        /// （程序化置入的 Indeterminate 也视作未选中而进入 Checked）；
        /// 三态按 Unchecked → Checked → Indeterminate → Unchecked 循环。
        /// </summary>
        void Toggle()
        {
            if (!IsThreeState)
            {
                SetState(State == UiToggleState::Checked ? UiToggleState::Unchecked
                                                         : UiToggleState::Checked);
                return;
            }
            if (State == UiToggleState::Unchecked)
            {
                SetState(UiToggleState::Checked);
            }
            else if (State == UiToggleState::Checked)
            {
                SetState(UiToggleState::Indeterminate);
            }
            else
            {
                SetState(UiToggleState::Unchecked);
            }
        }

        /// <summary>
        /// 测量：16 像素勾选区 + 文本宽（按 FontScale 缩放）+ 内边距；
        /// 高度取勾选区与字形高的较大者再加内边距。
        /// </summary>
        /// <param name="available">父元素给出的可用空间，本控件不据此收缩。</param>
        /// <returns>不含外边距的内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            return UiSize(MarkAreaWidth + textWidth + Padding.Horizontal(),
                          ((textHeight > MarkAreaWidth) ? textHeight : MarkAreaWidth) +
                              Padding.Vertical());
        }

        /// <summary>左键按下：记录按下态用于配色，立即调用 <see cref="Toggle"/> 切换一档。</summary>
        /// <param name="args">事件参数；非左键转发基类（不改变状态）。</param>
        /// <returns>左键时 true，表示事件已消费。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            isPressed = true;
            UiElement::OnMousePressed(args);
            Toggle();
            return true;
        }

        /// <summary>左键释放：清除按下态（切换发生在按下时，释放不再改变状态）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>按下过时 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = isPressed;
            isPressed = false;
            UiElement::OnMouseReleased(args);
            return wasPressed;
        }

        /// <summary>移动：按是否位于矩形内更新悬停态，用于切换底色。</summary>
        /// <param name="args">事件参数，坐标为表面绝对坐标。</param>
        /// <returns>转发基类结果（保证外部订阅的移动回调仍被调用）。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            isMouseOver = finalRect.Contains(args.Position);
            return UiElement::OnMouseMove(args);
        }

        /// <summary>
        /// 渲染：基类背景/边框后，按 按下 &gt; 选中 &gt; 悬停 &gt; 常态 的优先级
        /// 铺内层底色，选中时加深边框，最后在左侧勾选区画对勾或横杠。
        /// </summary>
        /// <param name="context">渲染上下文，坐标基于 finalRect。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 inset = (BorderThickness > 0) ? BorderThickness : 0;
            const UiRect inner(finalRect.X + inset, finalRect.Y + inset,
                               finalRect.Width - inset * 2, finalRect.Height - inset * 2);
            Drawing::Color fill = NormalBackground;
            if (State == UiToggleState::Checked)
            {
                fill = CheckedBackground;
            }
            else if (State == UiToggleState::Indeterminate)
            {
                fill = IndeterminateBackground;
            }
            if (isPressed)
            {
                fill = PressedBackground;
            }
            else if (isMouseOver && State != UiToggleState::Checked)
            {
                fill = HoverBackground;
            }
            if (!inner.IsEmpty())
            {
                context.FillRectangle(inner, fill);
            }
            if (State == UiToggleState::Checked)
            {
                context.DrawRectangleOutline(finalRect, CheckedBorder);
            }
            DrawMark(context);
        }

    private:
        /// <summary>左侧勾选区宽度（像素），同时是测量的固定占位。</summary>
        static constexpr Int32 MarkAreaWidth = 16;

        /// <summary>
        /// 在左侧 12 像素见方的框内画状态标记：Checked 两笔对勾（描两遍加粗），
        /// Indeterminate 一条 8 像素横杠，Unchecked 不画。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void DrawMark(RenderContext& context) const
        {
            if (State == UiToggleState::Unchecked)
            {
                return;
            }
            const Int32 boxX = finalRect.X + Padding.Left;
            const Int32 boxY = finalRect.Y + (finalRect.Height - MarkBoxSize) / 2;
            if (State == UiToggleState::Indeterminate)
            {
                context.FillRectangle(
                    UiRect(boxX + 2, boxY + MarkBoxSize / 2 - 1, MarkBoxSize - 4, 2), Foreground);
                return;
            }
            for (Int32 thickness = 0; thickness < 2; ++thickness)
            {
                context.DrawLine(boxX + 2, boxY + 6 + thickness, boxX + 5, boxY + 9 + thickness,
                                 Foreground);
                context.DrawLine(boxX + 5, boxY + 9 + thickness, boxX + 10, boxY + 3 + thickness,
                                 Foreground);
            }
        }

        /// <summary>勾选标记的外框边长（像素）。</summary>
        static constexpr Int32 MarkBoxSize = 12;
        /// <summary>本次按下尚未释放时为 true，仅影响底色。</summary>
        bool isPressed = false;
        /// <summary>鼠标是否停留在矩形内，用于悬停底色。</summary>
        bool isMouseOver = false;
    };

    // ========================================================================
    //  RepeatButton —— 连发按钮
    // ========================================================================

    /// <summary>
    /// 连发按钮：按下瞬间触发一次 <c>Click</c>，此后由调用方每帧调用
    /// <see cref="Advance"/> 推进虚拟时间；累计时间越过 <c>InitialDelayMs</c> 后，
    /// 每 <c>RepeatIntervalMs</c> 再触发一次，直到释放或 <see cref="Reset"/>。
    /// </summary>
    /// <remarks>
    /// 控件内不设时钟、不占线程，时间完全由 <c>Advance</c> 的入参驱动，
    /// 因此行为在测试中完全确定。计数口径：按下时的首次触发发生在
    /// <c>OnMousePressed</c> 内，并通过紧随其后的第一次 <c>Advance</c> 返回值补报，
    /// 所以“各次 Advance 返回值之和”等于 <c>GetClickCount()</c>（释放后不再增长）。
    /// </remarks>
    class RepeatButton final : public UiElement
    {
    public:
        /// <summary>按钮文本。</summary>
        String Text;
        /// <summary>按下到第一次重复之间的等待毫秒数；&lt;= 0 视为无等待。</summary>
        Int32 InitialDelayMs = 400;
        /// <summary>首次重复之后每次触发的间隔毫秒数；&lt;= 0 按 1 毫秒处理以避免死循环。</summary>
        Int32 RepeatIntervalMs = 80;
        /// <summary>前景色（居中文本）。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>常态背景。</summary>
        Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFE1E1E1u);
        /// <summary>悬停背景。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFD0EBFFu);
        /// <summary>按下背景。</summary>
        Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFFB9D6F0u);
        /// <summary>边框色。</summary>
        Drawing::Color ButtonBorder = Drawing::Color::FromArgb(0xFF707070u);
        /// <summary>字体缩放倍数（大于等于 1 的整数）。</summary>
        Int32 FontScale = 1;
        /// <summary>每次触发（含按下那一次）都会调用的通知，参数为按钮自身。</summary>
        Delegate<void(RepeatButton&)> Click;

        /// <summary>构造：16 像素左右留白、常态底色与边框，文本居中绘制。</summary>
        RepeatButton()
        {
            Padding = UiThickness(8, 4, 8, 4);
            Background = NormalBackground;
            BorderBrush = ButtonBorder;
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>累计触发次数（含按下那一次），只增不减，由 <see cref="Reset"/> 清零。</summary>
        /// <returns>从构造或上次 Reset 起的触发总次数。</returns>
        [[nodiscard]] UInt32 GetClickCount() const noexcept { return clickCount; }

        /// <summary>当前是否处于按下（连发进行中）状态。</summary>
        /// <returns>按下且尚未释放/Reset 时 true。</returns>
        [[nodiscard]] bool IsPressing() const noexcept { return isPressed; }

        /// <summary>
        /// 左键按下：进入按下态、清零计时、<c>ClickCount</c> 加一并立即回调一次。
        /// 首次触发同时记为“待上报”，由下一次 <see cref="Advance"/> 纳入返回值。
        /// </summary>
        /// <param name="args">事件参数；仅左键触发，其它键转发基类。</param>
        /// <returns>左键时 true（即使没有订阅回调也消费事件）。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            isPressed = true;
            elapsedMilliseconds = 0;
            hasRepeated = false;
            pendingReport = 1;
            ++clickCount;
            Background = PressedBackground;
            UiElement::OnMousePressed(args);
            if (Click != nullptr)
            {
                Click(*this);
            }
            return true;
        }

        /// <summary>
        /// 左键释放：停止连发、丢弃残余计时与未上报计数。
        /// 释放本身不再触发点击（点击只在按下与重复时发生）。
        /// </summary>
        /// <param name="args">事件参数。</param>
        /// <returns>此前处于按下态时 true，否则转发基类结果。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = isPressed;
            isPressed = false;
            elapsedMilliseconds = 0;
            hasRepeated = false;
            pendingReport = 0;
            Background = isMouseOver ? HoverBackground : NormalBackground;
            UiElement::OnMouseReleased(args);
            return wasPressed;
        }

        /// <summary>移动：更新悬停底色；按下期间保持按下色不变。</summary>
        /// <param name="args">事件参数，坐标为表面绝对坐标。</param>
        /// <returns>转发基类结果，外部订阅的移动回调照常执行。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool inside = finalRect.Contains(args.Position);
            if (inside != isMouseOver)
            {
                isMouseOver = inside;
                Background = isPressed ? PressedBackground
                                       : (isMouseOver ? HoverBackground : NormalBackground);
            }
            return UiElement::OnMouseMove(args);
        }

        /// <summary>
        /// 推进虚拟时间并返回本次新增的触发次数（含按下首次触发的补报）。
        /// 未按下时立即返回 0 且不累计时间；入参不为正时只做补报不做重复触发。
        /// 第一次重复发生在累计时间达到 <c>InitialDelayMs</c> 时，之后按
        /// <c>RepeatIntervalMs</c> 等间隔推进，跨越多个间隔会一次返回多次。
        /// </summary>
        /// <param name="elapsedMs">距上一帧的毫秒数；负数与 0 都不会产生重复触发。</param>
        /// <returns>本次新增触发次数，同时已累加到 <c>GetClickCount()</c>。</returns>
        Int32 Advance(Int32 elapsedMs)
        {
            if (!isPressed)
            {
                return 0;
            }
            Int32 triggered = pendingReport;
            pendingReport = 0;
            if (elapsedMs <= 0)
            {
                return triggered;
            }
            const Int32 interval = (RepeatIntervalMs > 0) ? RepeatIntervalMs : 1;
            const Int32 firstDelay = (InitialDelayMs > 0) ? InitialDelayMs : 0;
            const Int32 threshold = hasRepeated ? interval : firstDelay;
            // 全 64 位计算：elapsedMs == INT_MAX 且 interval == 1 时，
            // 1 + (elapsed - threshold) / interval 会在 32 位里回绕成负数。
            // 连发次数封顶 10000：一帧补发上百万次回调没有实际意义，
            // 而且会让调用方在极端 dt 下卡死。
            const Int32 maxRepeatsPerAdvance = 10000;
            const Int64 accumulated = static_cast<Int64>(elapsedMilliseconds) +
                                      static_cast<Int64>(elapsedMs);
            elapsedMilliseconds = (accumulated > static_cast<Int64>(2147483647))
                                      ? 2147483647
                                      : static_cast<Int32>(accumulated);
            if (elapsedMilliseconds >= threshold)
            {
                Int64 repeats = 1 + (static_cast<Int64>(elapsedMilliseconds) - threshold) /
                                        static_cast<Int64>(interval);
                if (repeats > maxRepeatsPerAdvance)
                {
                    repeats = maxRepeatsPerAdvance;
                }
                const Int64 consumed = static_cast<Int64>(threshold) +
                                       (repeats - 1) * static_cast<Int64>(interval);
                const Int64 remainder = static_cast<Int64>(elapsedMilliseconds) - consumed;
                elapsedMilliseconds = (remainder <= 0) ? 0 : static_cast<Int32>(remainder);
                hasRepeated = true;
                const Int64 totalTriggered = static_cast<Int64>(triggered) + repeats;
                triggered = (totalTriggered > static_cast<Int64>(2147483647))
                                ? 2147483647
                                : static_cast<Int32>(totalTriggered);
                const UInt64 totalClicks = static_cast<UInt64>(clickCount) +
                                           static_cast<UInt64>(repeats);
                clickCount = (totalClicks > static_cast<UInt64>(4294967295u))
                                 ? 4294967295u
                                 : static_cast<UInt32>(totalClicks);
                for (Int32 index = 0; index < static_cast<Int32>(repeats); ++index)
                {
                    if (Click != nullptr)
                    {
                        Click(*this);
                    }
                }
            }
            return triggered;
        }

        /// <summary>
        /// 强制结束连发：清空按下态、计时与未上报计数，并把底色复位为常态。
        /// 用于指针离开窗口等无法收到释放事件的场景。
        /// </summary>
        void Reset()
        {
            isPressed = false;
            isMouseOver = false;
            elapsedMilliseconds = 0;
            hasRepeated = false;
            pendingReport = 0;
            Background = NormalBackground;
        }

        /// <summary>
        /// 测量：文本宽（按 FontScale）加内边距与 16 像素横向留白，
        /// 高度为字形高加内边距与 8 像素纵向留白，与普通按钮的松紧一致。
        /// </summary>
        /// <param name="available">父元素给出的可用空间，本控件不据此收缩。</param>
        /// <returns>不含外边距的内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(GuiFontMetrics::MeasureWidth(Text.View(), FontScale) + Padding.Horizontal() + 16,
                          GuiFontMetrics::MeasureHeight(FontScale) + Padding.Vertical() + 8);
        }

        /// <summary>
        /// 渲染：基类背景与边框之后画居中文本，文本过长时被 finalRect 裁剪，
        /// 不会溢出到相邻控件。
        /// </summary>
        /// <param name="context">渲染上下文，坐标基于 finalRect。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 textX = finalRect.X + (finalRect.Width - textWidth) / 2;
            const Int32 textY = finalRect.Y + (finalRect.Height - textHeight) / 2;
            context.DrawText(Text.View(), textX, textY, Foreground, FontScale);
        }

    private:
        /// <summary>自构造或上次 Reset 起的触发总次数，含按下首次触发。</summary>
        UInt32 clickCount = 0;
        /// <summary>已累计但尚未折算成触发的毫秒数，始终小于当前阈值。</summary>
        Int32 elapsedMilliseconds = 0;
        /// <summary>是否已经完成过首次重复（决定下一阈值用间隔而非初始延时）。</summary>
        bool hasRepeated = false;
        /// <summary>已发生但尚未经 Advance 返回值上报的触发次数。</summary>
        Int32 pendingReport = 0;
        /// <summary>本次按下尚未释放时为 true，仅此时 Advance 才会推进时间。</summary>
        bool isPressed = false;
        /// <summary>鼠标是否停留在矩形内，用于悬停底色。</summary>
        bool isMouseOver = false;
    };

    // ========================================================================
    //  Calendar —— 月历
    // ========================================================================

    /// <summary>公历日期计算（纯整数算法，不依赖系统时间与时区）。</summary>
    namespace GuiDateDetail
    {
        /// <summary>是否闰年。</summary>
        /// <param name="year">年份。</param>
        /// <returns>闰年返回 true。</returns>
        [[nodiscard]] inline bool IsLeapYear(Int32 year) noexcept
        {
            return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        }

        /// <summary>某年某月的天数（月份越界时按 31）。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份 1..12。</param>
        /// <returns>天数。</returns>
        [[nodiscard]] inline Int32 DaysInMonth(Int32 year, Int32 month) noexcept
        {
            static const Int32 days[12] = {31, 28, 31, 30, 31, 30,
                                           31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12) { return 31; }
            if (month == 2 && IsLeapYear(year)) { return 29; }
            return days[month - 1];
        }

        /// <summary>星期几（0 = 周日，6 = 周六）。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份 1..12。</param>
        /// <param name="day">日 1..31。</param>
        /// <returns>0..6。</returns>
        [[nodiscard]] inline Int32 WeekdayOf(Int32 year, Int32 month, Int32 day) noexcept
        {
            static const Int32 offsets[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
            Int32 y = year;
            if (month < 3) { --y; }
            Int32 index = month - 1;
            if (index < 0) { index = 0; }
            if (index > 11) { index = 11; }
            const Int32 result =
                (y + y / 4 - y / 100 + y / 400 + offsets[index] + day) % 7;
            return result < 0 ? result + 7 : result;
        }

        /// <summary>公历日期 → 自 1970-01-01 起的天数（Howard Hinnant 算法）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>天数（可为负）。</returns>
        [[nodiscard]] inline Int64 DaysFromCivil(Int32 year, UInt32 month,
                                                 UInt32 day) noexcept
        {
            Int32 y = year;
            if (month <= 2) { --y; }
            const Int32 era = (y >= 0 ? y : y - 399) / 400;
            const UInt32 yearOfEra = static_cast<UInt32>(y - era * 400);
            const UInt32 dayOfYear =
                (153u * (month > 2 ? month - 3 : month + 9) + 2u) / 5u + day - 1u;
            const UInt32 dayOfEra = yearOfEra * 365u + yearOfEra / 4u -
                                    yearOfEra / 100u + dayOfYear;
            return static_cast<Int64>(era) * 146097ll +
                   static_cast<Int64>(dayOfEra) - 719468ll;
        }

        /// <summary>两位补零的整数文本。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="digits">位数（≤9）。</param>
        /// <returns>固定宽度的数字字符串。</returns>
        [[nodiscard]] inline String FormatNumber(Int32 value, Int32 digits)
        {
            char buffer[12];
            if (digits < 1) { digits = 1; }
            if (digits > 9) { digits = 9; }
            buffer[digits] = '\0';
            for (Int32 index = digits - 1; index >= 0; --index)
            {
                buffer[index] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            return String(buffer);
        }
    }  // namespace GuiDateDetail

    /// <summary>月历：月份标题、前后月按钮与 6×7 日期网格。</summary>
    /// <remarks>
    /// 日期算法是纯整数的公历换算，不读取系统时间；选中日期可以超出当前
    /// 显示月份，`SetSelectedDate` 会同步翻页。鼠标点击日期或导航按钮，
    /// 键盘方向键逐日、PageUp/PageDown 翻月、Home/End 到当月首尾。
    /// </remarks>
    class Calendar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Calendar"; }

        /// <summary>当前显示年份（1..9999）。</summary>
        Int32 Year = 2024;
        /// <summary>当前显示月份（1..12）。</summary>
        Int32 Month = 1;
        /// <summary>选中日期的年份。</summary>
        Int32 SelectedYear = 2024;
        /// <summary>选中日期的月份。</summary>
        Int32 SelectedMonth = 1;
        /// <summary>选中日期的日。</summary>
        Int32 SelectedDay = 1;
        /// <summary>是否有选中日期。</summary>
        bool HasSelection = true;
        /// <summary>是否允许 Shift+点击选择连续日期区间。</summary>
        bool AllowRangeSelection = false;
        /// <summary>是否存在选中区间。</summary>
        bool HasRange = false;
        /// <summary>区间起始年份。</summary>
        Int32 RangeStartYear = 0;
        /// <summary>区间起始月份。</summary>
        Int32 RangeStartMonth = 0;
        /// <summary>区间起始日。</summary>
        Int32 RangeStartDay = 0;
        /// <summary>区间结束年份。</summary>
        Int32 RangeEndYear = 0;
        /// <summary>区间结束月份。</summary>
        Int32 RangeEndMonth = 0;
        /// <summary>区间结束日。</summary>
        Int32 RangeEndDay = 0;
        /// <summary>区间内日期的底色。</summary>
        Drawing::Color RangeBackground = Drawing::Color::FromArgb(0xFFD6E4F7u);
        /// <summary>单元格宽度。</summary>
        Int32 CellWidth = 24;
        /// <summary>单元格高度。</summary>
        Int32 CellHeight = 20;
        /// <summary>标题栏高度。</summary>
        Int32 HeaderHeight = 22;
        /// <summary>星期行高度。</summary>
        Int32 WeekdayHeight = 14;
        /// <summary>日期与标题文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>选中日期底色。</summary>
        Drawing::Color Accent = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>选中日期文字色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::White;
        /// <summary>星期与月份标题文字色。</summary>
        Drawing::Color SecondaryForeground = Drawing::Color::FromArgb(0xFF5A5A5Au);
        /// <summary>悬停日期底色。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFE8F0FEu);
        /// <summary>标题栏底色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF3F3F3u);

        /// <summary>选中日期变化通知。</summary>
        Delegate<void(Calendar&)> SelectedDateChanged;

        /// <summary>构造：白底、灰边框与鼠标悬停状态复位。</summary>
        Calendar()
        {
            Background = Drawing::Color::FromArgb(0xFFFFFFFFu);
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>可聚焦：参与 Tab 导航与方向键选日。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>主题强调色（选中日期底色）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override { Accent = color; }

        /// <summary>主题表面色（日历底色）。</summary>
        /// <param name="surface">表面色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="hover">悬停色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            BorderBrush = border;
            HoverBackground = hover;
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>切换显示月份（不改变选中日期）。</summary>
        /// <param name="year">年份，钳制到 1..9999。</param>
        /// <param name="month">月份，钳制到 1..12。</param>
        void SetDisplayedMonth(Int32 year, Int32 month)
        {
            if (year < 1) { year = 1; }
            if (year > 9999) { year = 9999; }
            if (month < 1) { month = 1; }
            if (month > 12) { month = 12; }
            if (year == Year && month == Month) { return; }
            Year = year;
            Month = month;
            InvalidateMeasure();
        }

        /// <summary>设置选中日期（日越界按当月天数钳制），并同步显示月份。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份。</param>
        /// <param name="day">日。</param>
        void SetSelectedDate(Int32 year, Int32 month, Int32 day)
        {
            if (year < 1) { year = 1; }
            if (year > 9999) { year = 9999; }
            if (month < 1) { month = 1; }
            if (month > 12) { month = 12; }
            const Int32 maximum = GuiDateDetail::DaysInMonth(year, month);
            if (day < 1) { day = 1; }
            if (day > maximum) { day = maximum; }
            const bool changed = !HasSelection || SelectedYear != year ||
                                 SelectedMonth != month || SelectedDay != day;
            SelectedYear = year;
            SelectedMonth = month;
            SelectedDay = day;
            HasSelection = true;
            HasRange = false;
            Year = year;
            Month = month;
            InvalidateMeasure();
            if (changed && SelectedDateChanged != nullptr)
            {
                SelectedDateChanged(*this);
            }
        }

        /// <summary>设置连续日期区间（自动排序，选中较晚的一天并显示其月份）。</summary>
        /// <param name="startYear">起点年。</param>
        /// <param name="startMonth">起点月。</param>
        /// <param name="startDay">起点日。</param>
        /// <param name="endYear">终点年。</param>
        /// <param name="endMonth">终点月。</param>
        /// <param name="endDay">终点日。</param>
        void SetSelectedRange(Int32 startYear, Int32 startMonth, Int32 startDay,
                              Int32 endYear, Int32 endMonth, Int32 endDay)
        {
            const Int64 first = GuiDateDetail::DaysFromCivil(
                startYear, static_cast<UInt32>(startMonth),
                static_cast<UInt32>(startDay));
            const Int64 second = GuiDateDetail::DaysFromCivil(
                endYear, static_cast<UInt32>(endMonth),
                static_cast<UInt32>(endDay));
            if (second < first)
            {
                const Int32 tempYear = startYear;
                const Int32 tempMonth = startMonth;
                const Int32 tempDay = startDay;
                startYear = endYear;
                startMonth = endMonth;
                startDay = endDay;
                endYear = tempYear;
                endMonth = tempMonth;
                endDay = tempDay;
            }
            SetSelectedDate(endYear, endMonth, endDay);
            RangeStartYear = startYear;
            RangeStartMonth = startMonth;
            RangeStartDay = startDay;
            RangeEndYear = endYear;
            RangeEndMonth = endMonth;
            RangeEndDay = endDay;
            HasRange = true;
            InvalidateMeasure();
        }

        /// <summary>清除区间（保留单日选中）。</summary>
        void ClearRange()
        {
            HasRange = false;
            InvalidateMeasure();
        }

        /// <summary>当前显示月份中的某天是否落在选中区间内。</summary>
        /// <param name="day">日 1..当月天数。</param>
        /// <returns>在区间内返回 true。</returns>
        [[nodiscard]] bool IsDayInRange(Int32 day) const noexcept
        {
            if (!HasRange || day < 1 || day > DaysInDisplayedMonth())
            {
                return false;
            }
            const Int64 current = GuiDateDetail::DaysFromCivil(
                Year, static_cast<UInt32>(Month), static_cast<UInt32>(day));
            const Int64 begin = GuiDateDetail::DaysFromCivil(
                RangeStartYear, static_cast<UInt32>(RangeStartMonth),
                static_cast<UInt32>(RangeStartDay));
            const Int64 end = GuiDateDetail::DaysFromCivil(
                RangeEndYear, static_cast<UInt32>(RangeEndMonth),
                static_cast<UInt32>(RangeEndDay));
            return current >= begin && current <= end;
        }

        /// <summary>清除选中日期（不改变显示月份）。</summary>
        void ClearSelection() noexcept
        {
            HasSelection = false;
            HasRange = false;
        }

        /// <summary>选中日期文本（YYYY-MM-DD）；无选中时为空串。</summary>
        /// <returns>格式化日期。</returns>
        [[nodiscard]] String SelectedDateText() const
        {
            if (!HasSelection) { return String(); }
            String text;
            text.Append(GuiDateDetail::FormatNumber(SelectedYear, 4).View());
            text.Append('-');
            text.Append(GuiDateDetail::FormatNumber(SelectedMonth, 2).View());
            text.Append('-');
            text.Append(GuiDateDetail::FormatNumber(SelectedDay, 2).View());
            return text;
        }

        /// <summary>显示月份标题（YYYY-MM）。</summary>
        /// <returns>标题文本。</returns>
        [[nodiscard]] String MonthTitle() const
        {
            String text;
            text.Append(GuiDateDetail::FormatNumber(Year, 4).View());
            text.Append('-');
            text.Append(GuiDateDetail::FormatNumber(Month, 2).View());
            return text;
        }

        /// <summary>显示月份的天数。</summary>
        /// <returns>28..31。</returns>
        [[nodiscard]] Int32 DaysInDisplayedMonth() const noexcept
        {
            return GuiDateDetail::DaysInMonth(Year, Month);
        }

        /// <summary>某一天的单元格矩形（表面坐标）；越界返回空矩形。</summary>
        /// <param name="day">日 1..当月天数。</param>
        /// <returns>单元格矩形。</returns>
        [[nodiscard]] UiRect GetDayRect(Int32 day) const noexcept
        {
            if (day < 1 || day > DaysInDisplayedMonth()) { return UiRect(0, 0, 0, 0); }
            const Int32 first = GuiDateDetail::WeekdayOf(Year, Month, 1);
            const Int32 cell = first + day - 1;
            const Int32 column = cell % 7;
            const Int32 row = cell / 7;
            return UiRect(finalRect.X + column * CellWidth,
                          finalRect.Y + HeaderHeight + WeekdayHeight + row * CellHeight,
                          CellWidth, CellHeight);
        }

        /// <summary>前一月 / 后一月导航按钮矩形。</summary>
        /// <param name="next">true 取后一月按钮。</param>
        /// <returns>按钮矩形。</returns>
        [[nodiscard]] UiRect GetNavigationRect(bool next) const noexcept
        {
            const Int32 width = 16;
            const Int32 x = next ? finalRect.X + finalRect.Width - width - 2
                                 : finalRect.X + 2;
            return UiRect(x, finalRect.Y + 3, width,
                          HeaderHeight > 6 ? HeaderHeight - 6 : HeaderHeight);
        }

        /// <summary>翻到前/后 N 个月。</summary>
        /// <param name="delta">月份增量。</param>
        void AddMonths(Int32 delta)
        {
            Int64 total = static_cast<Int64>(Year) * 12 + (Month - 1) + delta;
            Int64 year = total / 12;
            Int64 month = total % 12;
            if (month < 0)
            {
                month += 12;
                --year;
            }
            SetDisplayedMonth(static_cast<Int32>(year), static_cast<Int32>(month) + 1);
        }

        /// <summary>相对当前选中日移动若干天（跨月/跨年自动进位）。</summary>
        /// <param name="delta">天数增量。</param>
        /// <param name="extendRange">true 时把移动终点并入现有区间（Shift 导航）。</param>
        void MoveSelectionDays(Int32 delta, bool extendRange = false)
        {
            Int32 year = HasSelection ? SelectedYear : Year;
            Int32 month = HasSelection ? SelectedMonth : Month;
            Int32 day = HasSelection ? SelectedDay : 1;
            while (delta > 0)
            {
                ++day;
                if (day > GuiDateDetail::DaysInMonth(year, month))
                {
                    day = 1;
                    ++month;
                    if (month > 12)
                    {
                        month = 1;
                        ++year;
                    }
                }
                --delta;
            }
            while (delta < 0)
            {
                --day;
                if (day < 1)
                {
                    --month;
                    if (month < 1)
                    {
                        month = 12;
                        --year;
                    }
                    day = GuiDateDetail::DaysInMonth(year, month);
                }
                ++delta;
            }
            if (!extendRange)
            {
                SetSelectedDate(year, month, day);
                return;
            }
            // 已有区间时以区间起点为锚，否则以当前选中日为锚
            const Int32 anchorYear = HasRange ? RangeStartYear
                                              : (HasSelection ? SelectedYear : year);
            const Int32 anchorMonth = HasRange ? RangeStartMonth
                                               : (HasSelection ? SelectedMonth : month);
            const Int32 anchorDay = HasRange ? RangeStartDay
                                             : (HasSelection ? SelectedDay : day);
            SetSelectedRange(anchorYear, anchorMonth, anchorDay, year, month, day);
        }

        /// <summary>相对选中日期移动整数个月（日按目标月天数钳制）。</summary>
        /// <param name="delta">月份增量。</param>
        void MoveSelectionMonths(Int32 delta)
        {
            Int32 year = HasSelection ? SelectedYear : Year;
            Int32 month = HasSelection ? SelectedMonth : Month;
            Int32 day = HasSelection ? SelectedDay : 1;
            Int64 total = static_cast<Int64>(year) * 12 + (month - 1) + delta;
            Int64 targetYear = total / 12;
            Int64 targetMonth = total % 12;
            if (targetMonth < 0)
            {
                targetMonth += 12;
                --targetYear;
            }
            SetSelectedDate(static_cast<Int32>(targetYear),
                            static_cast<Int32>(targetMonth) + 1, day);
        }

        /// <summary>键盘：方向键逐日、PageUp/PageDown 翻月、Home/End 当月首尾。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return UiElement::OnKeyPressed(args); }
            const bool extend = AllowRangeSelection &&
                                HasModifier(args.Modifiers, GuiModifierKeys::Shift);
            if (args.Key == UiKey::Left) { MoveSelectionDays(-1, extend); return true; }
            if (args.Key == UiKey::Right) { MoveSelectionDays(1, extend); return true; }
            if (args.Key == UiKey::Up) { MoveSelectionDays(-7, extend); return true; }
            if (args.Key == UiKey::Down) { MoveSelectionDays(7, extend); return true; }
            if (args.Key == UiKey::PageUp)
            {
                if (extend)
                {
                    MoveSelectionDays(-DaysInDisplayedMonth(), true);
                }
                else
                {
                    MoveSelectionMonths(-1);
                }
                return true;
            }
            if (args.Key == UiKey::PageDown)
            {
                if (extend)
                {
                    MoveSelectionDays(DaysInDisplayedMonth(), true);
                }
                else
                {
                    MoveSelectionMonths(1);
                }
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                SetSelectedDate(Year, Month, 1);
                return true;
            }
            if (args.Key == UiKey::End)
            {
                SetSelectedDate(Year, Month, DaysInDisplayedMonth());
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>鼠标移动：记录悬停日期。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>基类结果。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            hoverDay = finalRect.Contains(args.Position) ? DayAt(args.Position) : 0;
            return UiElement::OnMouseMove(args);
        }

        /// <summary>鼠标按下：导航按钮翻月，日期格选中日期。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMousePressed(args);
            if (!IsEnabled || args.Button != UiMouseButton::Left) { return handled; }
            if (GetNavigationRect(false).Contains(args.Position))
            {
                AddMonths(-1);
                return true;
            }
            if (GetNavigationRect(true).Contains(args.Position))
            {
                AddMonths(1);
                return true;
            }
            const Int32 day = DayAt(args.Position);
            if (day > 0)
            {
                if (AllowRangeSelection && HasSelection &&
                    HasModifier(args.Modifiers, GuiModifierKeys::Shift))
                {
                    SetSelectedRange(SelectedYear, SelectedMonth, SelectedDay,
                                     Year, Month, day);
                }
                else
                {
                    SetSelectedDate(Year, Month, day);
                }
                return true;
            }
            return handled;
        }

        /// <summary>测量：固定 7 列 × 6 行。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>日历期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(CellWidth * 7, HeaderHeight + WeekdayHeight + CellHeight * 6);
        }

        /// <summary>渲染标题栏、星期行与日期网格。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const UiRect header(finalRect.X, finalRect.Y, finalRect.Width, HeaderHeight);
            context.FillRectangle(header, HeaderBackground);

            const String title = MonthTitle();
            const Int32 titleWidth = GuiFontMetrics::MeasureWidth(title.View(), 1);
            context.DrawText(title.View(), header.X + (header.Width - titleWidth) / 2,
                             header.Y + (header.Height - textHeight) / 2, Foreground, 1);

            const StringView leftGlyph("<", 1);
            const UiRect leftRect = GetNavigationRect(false);
            context.DrawText(leftGlyph, leftRect.X + (leftRect.Width - 5) / 2,
                             leftRect.Y + (leftRect.Height - textHeight) / 2,
                             Foreground, 1);
            const StringView rightGlyph(">", 1);
            const UiRect rightRect = GetNavigationRect(true);
            context.DrawText(rightGlyph, rightRect.X + (rightRect.Width - 5) / 2,
                             rightRect.Y + (rightRect.Height - textHeight) / 2,
                             Foreground, 1);

            // 星期行：S M T W T F S
            const char* weekdays[7] = {"S", "M", "T", "W", "T", "F", "S"};
            const Int32 weekdayTop = finalRect.Y + HeaderHeight;
            for (Int32 column = 0; column < 7; ++column)
            {
                const StringView label(weekdays[column], 1);
                const Int32 labelWidth = GuiFontMetrics::MeasureWidth(label, 1);
                context.DrawText(label,
                                 finalRect.X + column * CellWidth +
                                     (CellWidth - labelWidth) / 2,
                                 weekdayTop + (WeekdayHeight - textHeight) / 2,
                                 SecondaryForeground, 1);
            }

            // 日期
            const Int32 days = DaysInDisplayedMonth();
            for (Int32 day = 1; day <= days; ++day)
            {
                const UiRect cell = GetDayRect(day);
                const bool selected = HasSelection && SelectedYear == Year &&
                                      SelectedMonth == Month && SelectedDay == day;
                if (selected)
                {
                    context.FillRoundedRectangle(
                        UiRect(cell.X + 2, cell.Y + 2, cell.Width - 4, cell.Height - 4),
                        Accent, 3);
                }
                else if (HasRange && IsDayInRange(day))
                {
                    context.FillRoundedRectangle(
                        UiRect(cell.X + 2, cell.Y + 2, cell.Width - 4, cell.Height - 4),
                        RangeBackground, 3);
                }
                else if (day == hoverDay)
                {
                    context.FillRoundedRectangle(
                        UiRect(cell.X + 2, cell.Y + 2, cell.Width - 4, cell.Height - 4),
                        HoverBackground, 3);
                }
                const String label = GuiDateDetail::FormatNumber(day, day < 10 ? 1 : 2);
                const Int32 labelWidth = GuiFontMetrics::MeasureWidth(label.View(), 1);
                const Drawing::Color color = selected ? SelectedForeground : Foreground;
                context.DrawText(label.View(),
                                 cell.X + (cell.Width - labelWidth) / 2,
                                 cell.Y + (cell.Height - textHeight) / 2, color, 1);
            }
        }

    private:
        /// <summary>悬停日期（0 = 无）。</summary>
        Int32 hoverDay = 0;

        /// <summary>把表面坐标映射到当前显示月份的日；空白格返回 0。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>日 1..当月天数，或 0。</returns>
        [[nodiscard]] Int32 DayAt(const UiPoint& point) const noexcept
        {
            if (point.X < finalRect.X || point.X >= finalRect.X + CellWidth * 7) { return 0; }
            const Int32 gridTop = finalRect.Y + HeaderHeight + WeekdayHeight;
            if (point.Y < gridTop || point.Y >= gridTop + CellHeight * 6) { return 0; }
            const Int32 column = (point.X - finalRect.X) / CellWidth;
            const Int32 row = (point.Y - gridTop) / CellHeight;
            const Int32 first = GuiDateDetail::WeekdayOf(Year, Month, 1);
            const Int32 day = row * 7 + column - first + 1;
            return (day >= 1 && day <= DaysInDisplayedMonth()) ? day : 0;
        }
    };

    // ========================================================================
    //  AutoCompleteTextBox —— 自动补全输入框
    // ========================================================================

    /// <summary>前缀补全的单行输入框：编辑区 + 浮层建议列表。</summary>
    /// <remarks>
    /// 输入时按前缀过滤 `Suggestions`（默认不区分 ASCII 大小写），最多显示
    /// `MaxSuggestions` 行；上下键移动高亮，Enter 采用建议，Esc 关闭浮层。
    /// 点击输入区打开列表，点击建议行直接采用。浮层绘制在控件矩形之外，
    /// 因此构造时关闭 `ClipToBounds`，并覆写 `HitTest` 让浮层可点击。
    /// </remarks>
    class AutoCompleteTextBox final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override
        {
            return "AutoCompleteTextBox";
        }

        /// <summary>当前文本。</summary>
        String Text;
        /// <summary>空文本占位提示。</summary>
        String Placeholder;
        /// <summary>候选列表。</summary>
        std::vector<String> Suggestions;
        /// <summary>浮层是否展开。</summary>
        bool IsDropDownOpen = false;
        /// <summary>高亮建议下标（0 基）。</summary>
        Int32 SelectedSuggestion = 0;
        /// <summary>浮层最多显示行数（≤0 按 1）。</summary>
        Int32 MaxSuggestions = 6;
        /// <summary>前缀匹配是否区分大小写。</summary>
        bool CaseSensitive = false;
        /// <summary>是否只读。</summary>
        bool IsReadOnly = false;
        /// <summary>当前是否持有键盘焦点。</summary>
        bool HasFocus = false;
        /// <summary>文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>占位提示色。</summary>
        Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF9A9A9Au);
        /// <summary>焦点边框色。</summary>
        Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>浮层底色。</summary>
        Drawing::Color SuggestionBackground = Drawing::Color::White;
        /// <summary>高亮建议底色。</summary>
        Drawing::Color SuggestionHover = Drawing::Color::FromArgb(0xFFEDEDEDu);

        /// <summary>文本变化回调。</summary>
        Delegate<void(AutoCompleteTextBox&)> TextChanged;
        /// <summary>采用建议回调（第二个参数为被采用的文本）。</summary>
        Delegate<void(AutoCompleteTextBox&, const String&)> SuggestionChosen;

        /// <summary>构造：白底、灰边框与 4/2 内边距。</summary>
        AutoCompleteTextBox()
        {
            ClipToBounds = false;
            Padding = UiThickness(4, 2, 4, 2);
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>焦点变化：同步 `HasFocus` 与边框色。</summary>
        /// <param name="focused">是否获得焦点。</param>
        void OnFocusChanged(bool focused) override { SetFocus(focused); }

        /// <summary>切换焦点态并刷新边框。</summary>
        /// <param name="focused">是否聚焦。</param>
        void SetFocus(bool focused)
        {
            HasFocus = focused;
            BorderBrush = focused ? FocusBorder : Drawing::Color::FromArgb(0xFF707070u);
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">表面色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="hover">悬停色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            SuggestionBackground = surface;
            SuggestionHover = hover;
            if (!HasFocus) { BorderBrush = border; }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>主题强调色（焦点边框）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            FocusBorder = color;
            if (HasFocus) { BorderBrush = color; }
        }

        /// <summary>设置文本、重建过滤并通知（光标移到末尾）。</summary>
        /// <param name="text">新文本。</param>
        void SetText(const String& text)
        {
            Text = text;
            caret = Text.Length();
            UpdateFilter();
            IsDropDownOpen = !filtered.empty();
            SelectedSuggestion = 0;
            InvalidateMeasure();
            if (TextChanged != nullptr) { TextChanged(*this); }
        }

        /// <summary>当前可见建议数（受 `MaxSuggestions` 限制）。</summary>
        /// <returns>可见行数。</returns>
        [[nodiscard]] Int32 VisibleCount() const noexcept
        {
            const Int32 maximum = MaxSuggestions > 0 ? MaxSuggestions : 1;
            const Int32 count = static_cast<Int32>(filtered.size());
            return count < maximum ? count : maximum;
        }

        /// <summary>可见建议文本；越界返回空串。</summary>
        /// <param name="index">可见行下标。</param>
        /// <returns>建议文本。</returns>
        [[nodiscard]] String VisibleSuggestion(Int32 index) const
        {
            if (index < 0 || index >= VisibleCount()) { return String(); }
            return filtered[static_cast<SizeType>(index)];
        }

        /// <summary>浮层矩形（表面坐标）；收起时高度为 0。</summary>
        /// <returns>建议列表矩形。</returns>
        [[nodiscard]] UiRect GetDropDownRect() const noexcept
        {
            if (!IsDropDownOpen) { return UiRect(0, 0, 0, 0); }
            const Int32 rows = VisibleCount();
            const Int32 lineHeight = GuiFont::LineHeight;
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height,
                          finalRect.Width, rows * lineHeight);
        }

        /// <summary>某行建议矩形；越界返回空矩形。</summary>
        /// <param name="index">行下标。</param>
        /// <returns>行矩形。</returns>
        [[nodiscard]] UiRect GetRowRect(Int32 index) const noexcept
        {
            if (index < 0 || index >= VisibleCount()) { return UiRect(0, 0, 0, 0); }
            const UiRect drop = GetDropDownRect();
            return UiRect(drop.X, drop.Y + index * GuiFont::LineHeight,
                          drop.Width, GuiFont::LineHeight);
        }

        /// <summary>采用当前高亮建议并关闭浮层。</summary>
        /// <returns>采用了建议返回 true。</returns>
        bool CommitSuggestion()
        {
            if (filtered.empty()) { return false; }
            Int32 index = SelectedSuggestion;
            if (index < 0) { index = 0; }
            if (index >= static_cast<Int32>(filtered.size()))
            {
                index = static_cast<Int32>(filtered.size()) - 1;
            }
            const String chosen = filtered[static_cast<SizeType>(index)];
            Text = chosen;
            caret = Text.Length();
            UpdateFilter();
            IsDropDownOpen = false;
            InvalidateMeasure();
            if (TextChanged != nullptr) { TextChanged(*this); }
            if (SuggestionChosen != nullptr) { SuggestionChosen(*this, chosen); }
            return true;
        }

        /// <summary>命中测试：浮层展开时其区域归本控件。</summary>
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

        /// <summary>键盘编辑与建议导航。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!HasFocus || !IsEnabled) { return UiElement::OnKeyPressed(args); }
            if (args.Key == UiKey::Down)
            {
                if (filtered.empty()) { return false; }
                if (!IsDropDownOpen) { IsDropDownOpen = true; return true; }
                const Int32 last = VisibleCount() - 1;
                if (SelectedSuggestion < last) { ++SelectedSuggestion; }
                return true;
            }
            if (args.Key == UiKey::Up)
            {
                if (!IsDropDownOpen) { return false; }
                if (SelectedSuggestion > 0) { --SelectedSuggestion; }
                return true;
            }
            if (args.Key == UiKey::Enter)
            {
                if (IsDropDownOpen && CommitSuggestion()) { return true; }
                return false;
            }
            if (args.Key == UiKey::Escape)
            {
                if (IsDropDownOpen)
                {
                    IsDropDownOpen = false;
                    return true;
                }
                return false;
            }
            if (args.Key == UiKey::Left)
            {
                if (caret > 0) { --caret; }
                return true;
            }
            if (args.Key == UiKey::Right)
            {
                if (caret < Text.Length()) { ++caret; }
                return true;
            }
            if (args.Key == UiKey::Home) { caret = 0; return true; }
            if (args.Key == UiKey::End) { caret = Text.Length(); return true; }
            if (!IsReadOnly && args.Key == UiKey::Backspace)
            {
                if (caret > 0)
                {
                    String next;
                    next.Append(Text.View().SubView(0, caret - 1));
                    next.Append(Text.View().SubView(caret, Text.Length() - caret));
                    Text = std::move(next);
                    --caret;
                    AfterEdit();
                }
                return true;
            }
            if (!IsReadOnly && args.Key == UiKey::Delete)
            {
                if (caret < Text.Length())
                {
                    String next;
                    next.Append(Text.View().SubView(0, caret));
                    next.Append(Text.View().SubView(caret + 1, Text.Length() - caret - 1));
                    Text = std::move(next);
                    AfterEdit();
                }
                return true;
            }
            if (!IsReadOnly && args.Character >= 0x20 && args.Character <= 0x7E)
            {
                String next;
                next.Append(Text.View().SubView(0, caret));
                next.Append(args.Character);
                next.Append(Text.View().SubView(caret, Text.Length() - caret));
                Text = std::move(next);
                ++caret;
                AfterEdit();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>鼠标按下：输入区定位光标并展开，建议行直接采用。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMousePressed(args);
            if (!IsEnabled || args.Button != UiMouseButton::Left) { return handled; }
            const UiRect drop = GetDropDownRect();
            if (IsDropDownOpen && drop.Contains(args.Position))
            {
                const Int32 row = (args.Position.Y - drop.Y) / GuiFont::LineHeight;
                if (row >= 0 && row < VisibleCount())
                {
                    SelectedSuggestion = row;
                    (void)CommitSuggestion();
                    return true;
                }
                return handled;
            }
            if (finalRect.Contains(args.Position))
            {
                caret = IndexFromX(args.Position.X);
                IsDropDownOpen = !filtered.empty();
                return true;
            }
            return handled;
        }

        /// <summary>测量：文本/占位提示 + 内边距，最小宽度 160。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const StringView sample = Text.IsEmpty() ? Placeholder.View() : Text.View();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(sample, 1);
            return UiSize((textWidth > 160 ? textWidth : 160) + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(1) + Padding.Vertical());
        }

        /// <summary>渲染输入区与展开的建议列表。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textX = finalRect.X + Padding.Left;
            const Int32 textY = finalRect.Y + Padding.Top;
            if (Text.IsEmpty())
            {
                if (!Placeholder.IsEmpty())
                {
                    context.DrawText(Placeholder.View(), textX, textY,
                                     PlaceholderColor, 1);
                }
            }
            else
            {
                context.DrawText(Text.View(), textX, textY, Foreground, 1);
            }
            if (HasFocus)
            {
                const SizeType clamped = caret > Text.Length() ? Text.Length() : caret;
                const Int32 caretX = textX + GuiFontMetrics::MeasureWidth(
                                                  Text.View().SubView(0, clamped), 1);
                context.FillRectangle(
                    UiRect(caretX, textY, 1, GuiFontMetrics::GlyphHeight()), Foreground);
            }
            if (!IsDropDownOpen) { return; }
            const UiRect drop = GetDropDownRect();
            if (drop.Width <= 0 || drop.Height <= 0) { return; }
            context.FillRectangle(drop, SuggestionBackground);
            context.DrawRectangleOutline(drop, BorderBrush);
            const Int32 lineHeight = GuiFont::LineHeight;
            for (Int32 index = 0; index < VisibleCount(); ++index)
            {
                const UiRect row = GetRowRect(index);
                if (index == SelectedSuggestion)
                {
                    context.FillRectangle(
                        UiRect(row.X + 1, row.Y, row.Width - 2, row.Height),
                        SuggestionHover);
                }
                context.DrawText(filtered[static_cast<SizeType>(index)].View(),
                                 row.X + 4,
                                 row.Y + (lineHeight - GuiFontMetrics::GlyphHeight()) / 2,
                                 Foreground, 1);
            }
        }

    private:
        /// <summary>过滤后的建议。</summary>
        std::vector<String> filtered;
        /// <summary>插入点。</summary>
        SizeType caret = 0;

        /// <summary>编辑后的公共收尾。</summary>
        void AfterEdit()
        {
            if (caret > Text.Length()) { caret = Text.Length(); }
            UpdateFilter();
            IsDropDownOpen = !filtered.empty();
            SelectedSuggestion = 0;
            InvalidateMeasure();
            if (TextChanged != nullptr) { TextChanged(*this); }
        }

        /// <summary>按当前文本前缀重建过滤结果。</summary>
        void UpdateFilter()
        {
            filtered.clear();
            for (const String& item : Suggestions)
            {
                if (Text.IsEmpty() || StartsWithPrefix(item, Text))
                {
                    filtered.push_back(item);
                }
            }
        }

        /// <summary>大小写可选的前缀比较（ASCII 语义）。</summary>
        /// <param name="text">候选文本。</param>
        /// <param name="prefix">输入前缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] bool StartsWithPrefix(const String& text, const String& prefix) const
            noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType index = 0; index < prefixLength; ++index)
            {
                char left = text[index];
                char right = prefix[index];
                if (!CaseSensitive)
                {
                    if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left + 32); }
                    if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right + 32); }
                }
                if (left != right) { return false; }
            }
            return true;
        }

        /// <summary>把表面 X 坐标映射到字符边界。</summary>
        /// <param name="x">表面 X。</param>
        /// <returns>插入点下标。</returns>
        [[nodiscard]] SizeType IndexFromX(Int32 x) const
        {
            const Int32 textX = finalRect.X + Padding.Left;
            if (x <= textX) { return 0; }
            SizeType best = 0;
            Int32 bestDistance = x - textX;
            for (SizeType index = 1; index <= Text.Length(); ++index)
            {
                const Int32 boundary = textX + GuiFontMetrics::MeasureWidth(
                                                    Text.View().SubView(0, index), 1);
                const Int32 distance = boundary > x ? boundary - x : x - boundary;
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = index;
                }
            }
            return best;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_INPUT_CONTROLS_BODY
