#pragma once

// 双向包含守卫：GuiControls.h 会反向包含本文件，详见该头的说明。
#define ASL_GUI_BASE_H 1

// ============================================================================
//  ASL/Gui/Gui.h
//  GUI 引擎主层（WPF 概念的软件渲染对应物）
//
//    * UiElement   —— 元素基类：布局属性（宽高/边距/对齐/可见性）、
//                     Measure/Arrange 两趟布局、命中测试、输入虚函数与回调
//    * Panel       —— 多子元素容器（拥有子树所有权）
//    * StackPanel  —— 横/纵堆叠面板（带间距）
//    * Grid        —— 行列表格（像素 / 星号(*) / 自动 三种列宽行高）
//    * Border      —— 单子元素包裹（内边距 + 背景边框）
//    * TextBlock   —— 文本块（内嵌字体，整数倍缩放）
//    * Button      —— 按钮（按下/悬停视觉 + Click 事件）
//    * CheckBox    —— 复选框（IsChecked + Checked/Unchecked 事件）
//    * TextBox     —— 单行文本框（焦点编辑：光标移动/退格/删除/Home/End）
//    * UiSurface   —— 根元素 + 像素帧缓冲；Render() 出帧，
//                     HandleMouseXxx/HandleKey 提供输入路由（含捕获与焦点）
//
//  与 WPF 的对应关系：UiElement≈UIElement、Measure/Arrange 两趟 ≈ 同名
//  概念、StackPanel/Grid/Border/TextBlock/Button/CheckBox 同名对应、
//  命中测试 + 父链冒泡 ≈ 路由事件。差异：整数像素布局（见
//  GuiPrimitives.h 说明）、事件用虚函数 + Delegate 而非隧道/冒泡
//  双路由、无数据绑定 / 样式 / 模板。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Collections/Dictionary.h"
#include "../Drawing/Font.h"
#include "../Time/TimeProvider.h"
#include "../Core/Types.h"
#include "../Memory/Memory.h"
#include "../String.h"
#include "GuiPrimitives.h"

#include "../Core/Types.h"
#include "../Memory/Memory.h"
#include "../String.h"

#include <functional>
#include <algorithm>
#include <type_traits>
#include <utility>

namespace ASL::Gui
{
    class UiSurface;

    // ========================================================================
    //  UiElement —— 元素基类
    // ========================================================================

    /// <summary>鼠标事件参数。</summary>
    struct MouseButtonEventArgs
    {
        /// <summary>表面坐标。</summary>
        UiPoint Position;
        /// <summary>按键。</summary>
        UiMouseButton Button = UiMouseButton::None;
        /// <summary>按下时的修饰键。</summary>
        GuiModifierKeys Modifiers = GuiModifierKeys::None;
    };

    /// <summary>鼠标移动事件参数。</summary>
    struct MouseMoveEventArgs
    {
        /// <summary>表面坐标。</summary>
        UiPoint Position;
        /// <summary>移动时的修饰键。</summary>
        GuiModifierKeys Modifiers = GuiModifierKeys::None;
    };

    /// <summary>鼠标滚轮事件参数。</summary>
    struct MouseWheelEventArgs
    {
        /// <summary>表面坐标。</summary>
        UiPoint Position;
        /// <summary>滚轮增量（正 = 向上/远离用户；通常为 120 的倍数）。</summary>
        Int32 Delta = 0;
        /// <summary>滚轮时的修饰键。</summary>
        GuiModifierKeys Modifiers = GuiModifierKeys::None;
    };

    /// <summary>键盘事件参数。</summary>
    struct KeyEventArgs
    {
        /// <summary>语义键位。</summary>
        UiKey Key = UiKey::None;
        /// <summary>可打印字符（非字符输入时为 '\0'）。</summary>
        char Character = '\0';
        /// <summary>按键时的修饰键（Ctrl/Shift/Alt）。</summary>
        GuiModifierKeys Modifiers = GuiModifierKeys::None;
    };

    /// <summary>UI 元素基类（WPF UIElement/FrameworkElement 的简化对应）。</summary>
    class UiElement
    {
    public:
        /// <summary>析构（同时析构全部子元素）。</summary>
        /// <summary>析构通知：订阅者据此避免在元素销毁后回调/退订。</summary>
        virtual ~UiElement() { (void)Destroying.Invoke(); }

        /// <summary>析构通知（先于成员销毁触发）。</summary>
        DelegateList<void()> Destroying;

        // ---- 布局输入属性 ---------------------------------------------------

        /// <summary>期望宽度（-1 = 自动）。</summary>
        Int32 DesiredWidth = -1;
        /// <summary>期望高度（-1 = 自动）。</summary>
        Int32 DesiredHeight = -1;
        /// <summary>最小宽度。</summary>
        Int32 MinWidth = 0;
        /// <summary>最小高度。</summary>
        Int32 MinHeight = 0;
        /// <summary>最大宽度（0 = 不限制；对应 WPF FrameworkElement.MaxWidth）。</summary>
        Int32 MaxWidth = 0;
        /// <summary>最大高度（0 = 不限制）。</summary>
        Int32 MaxHeight = 0;
        /// <summary>外边距。</summary>
        UiThickness Margin;
        /// <summary>内边距。</summary>
        UiThickness Padding;
        /// <summary>水平对齐。</summary>
        UiHorizontalAlignment HorizontalAlignment = UiHorizontalAlignment::Stretch;
        /// <summary>垂直对齐。</summary>
        UiVerticalAlignment VerticalAlignment = UiVerticalAlignment::Stretch;
        /// <summary>内容水平对齐（对应 WPF HorizontalContentAlignment）。</summary>
        UiHorizontalAlignment HorizontalContentAlignment = UiHorizontalAlignment::Center;
        /// <summary>内容垂直对齐（对应 WPF VerticalContentAlignment）。</summary>
        UiVerticalAlignment VerticalContentAlignment = UiVerticalAlignment::Center;
        /// <summary>字体家族（空 = 继承界面字体）。</summary>
        String FontFamily;
        /// <summary>字号（磅；0 = 继承界面字号）。</summary>
        Float32 FontSize = 0.0f;
        /// <summary>字重/斜体（对应 WPF FontWeight/FontStyle 的常用取值）。</summary>
        Drawing::FontStyle FontStyle = Drawing::FontStyle::Regular;
        /// <summary>已解析的控件字体（由 XAML 或代码设置；空 = 继承）。</summary>
        const IGuiFontFace* FontOverride = nullptr;
        /// <summary>可见性。</summary>
        UiVisibility Visibility = UiVisibility::Visible;
        /// <summary>是否启用；禁用时不参与命中测试。</summary>
        bool IsEnabled = true;
        /// <summary>元素名称；可通过树上的 FindName 查找。</summary>
        String Name;
        /// <summary>提示文本（对应 WPF FrameworkElement.ToolTip 的字符串形式）。</summary>
        String ToolTip;
        /// <summary>用户数据标签（对应 WPF FrameworkElement.Tag）。</summary>
        String Tag;
        /// <summary>键盘助记符（Alt+键触发；'\0' 表示无）。</summary>
        char AccessKey = '\0';

        /// <summary>设置键盘助记符（自动转小写，非 ASCII 可打印字符按 0 处理）。</summary>
        /// <param name="key">键。</param>
        void SetAccessKey(char key) noexcept
        {
            if (key >= 'A' && key <= 'Z') { key = static_cast<char>(key - 'A' + 'a'); }
            AccessKey = (key > ' ' && key < 0x7F) ? key : '\0';
        }

        /// <summary>响应 Alt 助记符；默认不处理，Button/CheckBox 等覆写。</summary>
        /// <returns>已处理返回 true。</returns>
        virtual bool OnAccessKey() { return false; }

        // ---- 可访问性（Automation） -----------------------------------------

        /// <summary>可访问性名称（对应 AutomationProperties.Name）。</summary>
        String AutomationName;
        /// <summary>可访问性帮助文本（对应 AutomationProperties.HelpText）。</summary>
        String AutomationHelpText;

        /// <summary>取可访问性名称；文本类控件在未设置时回退到自身文本。</summary>
        /// <returns>名称。</returns>
        [[nodiscard]] virtual String GetAutomationName() const
        {
            return AutomationName;
        }

        /// <summary>设置期望宽度（负值表示自动）并使布局失效。</summary>
        void SetWidth(Int32 value) { if (DesiredWidth != value) { DesiredWidth = value; InvalidateMeasure(); } }
        /// <summary>设置期望高度（负值表示自动）并使布局失效。</summary>
        void SetHeight(Int32 value) { if (DesiredHeight != value) { DesiredHeight = value; InvalidateMeasure(); } }
        /// <summary>设置外边距并使布局失效。</summary>
        void SetMargin(const UiThickness& value) { Margin = value; InvalidateMeasure(); }
        /// <summary>设置内边距并使布局失效。</summary>
        void SetPadding(const UiThickness& value) { Padding = value; InvalidateMeasure(); }
        /// <summary>设置可见性并使布局失效。</summary>
        void SetVisibility(UiVisibility value) { if (Visibility != value) { Visibility = value; InvalidateMeasure(); } }
        /// <summary>设置水平对齐并使布局失效。</summary>
        void SetHorizontalAlignment(UiHorizontalAlignment value) { if (HorizontalAlignment != value) { HorizontalAlignment = value; InvalidateMeasure(); } }
        /// <summary>设置垂直对齐并使布局失效。</summary>
        void SetVerticalAlignment(UiVerticalAlignment value) { if (VerticalAlignment != value) { VerticalAlignment = value; InvalidateMeasure(); } }
        /// <summary>设置启用状态；禁用元素不会处理命中输入。</summary>
        void SetIsEnabled(bool value) noexcept { IsEnabled = value; }

        // ---- 视觉属性 -------------------------------------------------------

        /// <summary>背景色（Transparent = 不绘制）。</summary>
        Drawing::Color Background = Drawing::Color::Transparent;
        /// <summary>边框色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::Transparent;
        /// <summary>边框厚度（像素）。</summary>
        Int32 BorderThickness = 1;
        /// <summary>圆角半径（0 = 直角；按短边一半钳制）。</summary>
        Int32 CornerRadius = 0;
        /// <summary>渐变顶部颜色（Empty = 使用 Background）。</summary>
        Drawing::Color GradientTop = Drawing::Color::Empty;
        /// <summary>渐变底部颜色（Empty = 使用 Background）。</summary>
        Drawing::Color GradientBottom = Drawing::Color::Empty;
        /// <summary>柔和阴影颜色（Empty/Transparent = 不绘制）。</summary>
        Drawing::Color ShadowColor = Drawing::Color::Empty;
        /// <summary>阴影水平偏移。</summary>
        Int32 ShadowOffsetX = 2;
        /// <summary>阴影垂直偏移。</summary>
        Int32 ShadowOffsetY = 4;
        /// <summary>阴影圆角半径。</summary>
        Int32 ShadowRadius = 6;
        /// <summary>样式键（供 StyleSheet 选择器匹配）。</summary>
        String StyleKey;
        /// <summary>样式类名集合（供 StyleSheet 的 Class 选择器匹配）。</summary>
        Collections::List<String> Classes;
        /// <summary>同一父元素内的绘制顺序（大者在上；相同值按添加顺序）。</summary>
        /// <remarks>对应 WPF 的 Panel.ZIndex。只影响绘制与命中顺序，不影响布局。</remarks>
        Int32 ZIndex = 0;
        /// <summary>元素及子树的整体不透明度（0..1；对应 WPF UIElement.Opacity）。</summary>
        Float32 Opacity = 1.0f;
        /// <summary>是否把自身内容与子元素裁剪到布局矩形（默认 true，保持既有行为）。</summary>
        bool ClipToBounds = true;
        /// <summary>当前是否持有键盘焦点（由 UiSurface 维护，调用方按只读语义使用）。</summary>
        bool IsKeyboardFocused = false;
        /// <summary>是否绘制键盘焦点框（对应 WPF 的 FocusVisualStyle 开关）。</summary>
        bool ShowFocusVisual = true;
        /// <summary>键盘焦点框颜色。</summary>
        Drawing::Color FocusVisualColor = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>键盘焦点框相对元素边缘的内缩像素。</summary>
        Int32 FocusVisualInset = 2;

        /// <summary>设置不透明度（钳制到 0..1）。</summary>
        /// <param name="value">不透明度。</param>
        void SetOpacity(Float32 value) noexcept
        {
            Opacity = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
        }

        /// <summary>添加样式类（重复添加会被忽略）。</summary>
        /// <param name="name">类名。</param>
        void AddClass(String name)
        {
            if (name.IsEmpty() || HasClass(name.View())) { return; }
            Classes.PushBack(std::move(name));
        }

        /// <summary>移除样式类。</summary>
        /// <param name="name">类名。</param>
        void RemoveClass(StringView name)
        {
            for (SizeType index = 0; index < Classes.Count(); ++index)
            {
                if (Classes[index].View() == name)
                {
                    Classes.RemoveAt(static_cast<Int32>(index));
                    return;
                }
            }
        }

        /// <summary>是否带有指定样式类。</summary>
        /// <param name="name">类名。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] bool HasClass(StringView name) const
        {
            const SizeType ClassesCount = Classes.Count();
            for (SizeType index = 0; index < ClassesCount; ++index)
            {
                if (Classes[index].View() == name) { return true; }
            }
            return false;
        }

        /// <summary>清空样式类。</summary>
        void ClearClasses() noexcept { Classes.Clear(); }

        /// <summary>设置圆角半径并使布局失效（布局尺寸不受影响，仅为重绘）。</summary>
        /// <param name="value">半径（负值按 0）。</param>
        void SetCornerRadius(Int32 value) noexcept
        {
            CornerRadius = value < 0 ? 0 : value;
        }

        /// <summary>设置样式键。</summary>
        /// <param name="key">键。</param>
        void SetStyleKey(String key) { StyleKey = std::move(key); }

        /// <summary>设置垂直渐变；两者都为空时恢复纯色背景。</summary>
        /// <param name="top">顶部颜色。</param>
        /// <param name="bottom">底部颜色。</param>
        void SetGradient(const Drawing::Color& top, const Drawing::Color& bottom)
        {
            GradientTop = top;
            GradientBottom = bottom;
        }

        /// <summary>设置柔和阴影。</summary>
        /// <param name="color">颜色。</param>
        /// <param name="offsetX">水平偏移。</param>
        /// <param name="offsetY">垂直偏移。</param>
        /// <param name="radius">阴影圆角。</param>
        void SetShadow(const Drawing::Color& color, Int32 offsetX = 2,
                       Int32 offsetY = 4, Int32 radius = 6)
        {
            ShadowColor = color;
            ShadowOffsetX = offsetX;
            ShadowOffsetY = offsetY;
            ShadowRadius = radius < 0 ? 0 : radius;
        }

        // ---- 树 -------------------------------------------------------------

        /// <summary>父元素（根为 nullptr）。</summary>
        [[nodiscard]] UiElement* GetParent() const noexcept { return parent; }

        /// <summary>子元素数量。</summary>
        [[nodiscard]] SizeType ChildCount() const noexcept { return children.Count(); }

        /// <summary>按下标取子元素。</summary>
        /// <param name="index">下标。</param>
        /// <returns>子元素指针。</returns>
        [[nodiscard]] UiElement* GetChildAt(SizeType index) const
        {
            return children[index].Get();
        }

        /// <summary>按 Name 查找当前元素或后代；深度优先、先序匹配。</summary>
        [[nodiscard]] UiElement* FindName(StringView name) noexcept
        {
            if (name.IsEmpty()) { return nullptr; }
            if (Name.View() == name) { return this; }
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* found = children[index]->FindName(name);
                if (found != nullptr) { return found; }
            }
            return nullptr;
        }

        /// <summary>接管子元素所有权并加入树（触发布局失效）。</summary>
        /// <param name="child">子元素（所有权转移）。</param>
        void AddChild(UiElement* child)
        {
            if (child == nullptr) { return; }
            child->parent = this;
            children.PushBack(Memory::UniquePointer<UiElement>(child));
            InvalidateMeasure();
        }

        /// <summary>创建、接管并返回子控件引用，便于直接组合界面树。</summary>
        template <typename Child, typename... Arguments>
        Child& Add(Arguments&&... arguments)
        {
            static_assert(std::is_base_of_v<UiElement, Child>, "Child must derive from UiElement");
            auto child = std::make_unique<Child>(std::forward<Arguments>(arguments)...);
            Child& result = *child;
            AddChild(child.release());
            return result;
        }
        /// <summary>移除并返回指定子元素（所有权交还调用方）。</summary>
        /// <param name="index">子元素下标。</param>
        /// <returns>子元素指针；下标越界返回 nullptr。</returns>
        /// <remarks>
        /// 虚函数的理由：部分容器（TabControl / TreeView）除了 children 还维护
        /// 一份裸指针索引表，必须在移除时同步，否则索引表会指向已释放内存。
        /// </remarks>
        virtual UiElement* RemoveChildAt(SizeType index)
        {
            if (index >= children.Count())
            {
                return nullptr;
            }
            children[index]->parent = nullptr;
            UiElement* released = children[index].Release();
            children.RemoveAt(static_cast<Int32>(index));
            InvalidateMeasure();
            return released;
        }

        // ---- 布局 -----------------------------------------------------------

        /// <summary>测量后的期望尺寸。</summary>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] const UiSize& GetDesiredSize() const noexcept { return desiredSize; }

        /// <summary>排列后的最终矩形（表面绝对坐标）。</summary>
        /// <returns>最终矩形。</returns>
        [[nodiscard]] const UiRect& GetFinalRect() const noexcept { return finalRect; }

        /// <summary>标记布局失效（沿父链上传）。</summary>
        void InvalidateMeasure() noexcept
        {
            layoutDirty = true;
            if (parent != nullptr)
            {
                parent->InvalidateMeasure();
            }
        }

        /// <summary>是否等待布局。</summary>
        /// <returns>布局脏时 true。</returns>
        [[nodiscard]] bool IsLayoutDirty() const noexcept { return layoutDirty; }

        /// <summary>测量趟：约束可用空间，产出期望尺寸。</summary>
        /// <param name="available">可用空间。</param>
        void Measure(const UiSize& available)
        {
            if (Visibility == UiVisibility::Collapsed)
            {
                desiredSize = UiSize(0, 0);
                layoutDirty = false;
                return;
            }
            // 控件字体只影响本控件的测量，测完恢复全局界面字体
            const IGuiFontFace* savedMeasureFont = GuiFontMetrics::Face();
            if (FontOverride != nullptr) { GuiFontMetrics::SetFace(FontOverride); }
            const UiSize content = MeasureOverride(available);
            if (FontOverride != nullptr) { GuiFontMetrics::SetFace(savedMeasureFont); }
            Int32 width = (DesiredWidth >= 0) ? DesiredWidth : content.Width;
            Int32 height = (DesiredHeight >= 0) ? DesiredHeight : content.Height;
            width = (width < MinWidth) ? MinWidth : width;
            height = (height < MinHeight) ? MinHeight : height;
            if (MaxWidth > 0 && width > MaxWidth) { width = MaxWidth; }
            if (MaxHeight > 0 && height > MaxHeight) { height = MaxHeight; }
            if (width < MinWidth) { width = MinWidth; }
            if (height < MinHeight) { height = MinHeight; }
            desiredSize = UiSize(width + Margin.Horizontal(), height + Margin.Vertical());
            layoutDirty = false;
        }

        /// <summary>排列趟：确定最终矩形并递归子元素。</summary>
        /// <param name="finalRect">最终矩形（绝对坐标，含边距）。</param>
        void Arrange(const UiRect& finalRect)
        {
            if (Visibility == UiVisibility::Collapsed)
            {
                this->finalRect = UiRect(finalRect.X, finalRect.Y, 0, 0);
                return;
            }
            this->finalRect = finalRect;
            ArrangeOverride(finalRect);
        }

        // ---- 命中测试 -------------------------------------------------------

        /// <summary>命中测试：返回该点最顶层的可见元素（含自身）。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中元素；未命中返回 nullptr。</returns>
        [[nodiscard]] virtual UiElement* HitTest(const UiPoint& point)
        {
            if (Visibility != UiVisibility::Visible || !IsEnabled ||
                !finalRect.Contains(point) || !isHitTestVisible)
            {
                return nullptr;
            }
            // 从最后绘制（最顶层）往前找
            const Collections::List<SizeType> order = ChildRenderOrder();
            for (SizeType index = order.Count(); index > 0; --index)
            {
                UiElement* hit = children[order[index - 1]]->HitTest(point);
                if (hit != nullptr)
                {
                    return hit;
                }
            }
            return this;
        }

        // ---- 输入虚函数（返回 true 表示事件已处理、停止冒泡） -----------------

        /// <summary>按下。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>是否已处理。</returns>
        /// <summary>
        /// 鼠标是否悬停在本元素（或其子元素）上。
        /// </summary>
        /// <remarks>
        /// 由 UiSurface 在移动事件里维护：命中链上的每个祖先都会被置为 true，
        /// 离开时整条链复位。触发器（GuiTemplates.h）直接读这个值做悬停样式。
        /// </remarks>
        bool IsMouseOver = false;

        /// <summary>是否可以获得键盘焦点（ListView/ItemsControl 之类需要）。</summary>
        /// <returns>默认 false；子类按需覆写。</returns>
        [[nodiscard]] virtual bool IsFocusable() const noexcept { return false; }

        /// <summary>焦点变化通知。</summary>
        /// <param name="focused">是否获得焦点。</param>
        virtual void OnFocusChanged(bool focused) { (void)focused; }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        virtual bool OnMousePressed(const MouseButtonEventArgs& args) { return InvokePressed(args); }

        /// <summary>释放。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>是否已处理。</returns>
        virtual bool OnMouseReleased(const MouseButtonEventArgs& args) { return InvokeReleased(args); }

        /// <summary>移动。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>是否已处理。</returns>
        virtual bool OnMouseMove(const MouseMoveEventArgs& args) { return InvokeMoved(args); }

        /// <summary>滚轮虚函数（默认：不处理；ScrollViewer 等覆写）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>是否已处理。</returns>
        virtual bool OnMouseWheel(const MouseWheelEventArgs& args)
        {
            (void)args;
            return false;
        }

        /// <summary>键盘。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>是否已处理。</returns>
        virtual bool OnKeyPressed(const KeyEventArgs& args) { return InvokeKey(args); }

        // ---- 事件回调注册（Delegate 路由） ------------------------------

        /// <summary>订阅按下事件。</summary>
        /// <param name="handler">回调。</param>
        void AddMousePressedHandler(const Delegate<void(UiElement&, const MouseButtonEventArgs&)>& handler)
        {
            pressedHandlers.PushBack(handler);
        }

        /// <summary>订阅释放事件。</summary>
        /// <param name="handler">回调。</param>
        void AddMouseReleasedHandler(const Delegate<void(UiElement&, const MouseButtonEventArgs&)>& handler)
        {
            releasedHandlers.PushBack(handler);
        }

        /// <summary>订阅移动事件。</summary>
        /// <param name="handler">回调。</param>
        void AddMouseMoveHandler(const Delegate<void(UiElement&, const MouseMoveEventArgs&)>& handler)
        {
            movedHandlers.PushBack(handler);
        }

        /// <summary>订阅键盘事件。</summary>
        /// <param name="handler">回调。</param>
        void AddKeyHandler(const Delegate<void(UiElement&, const KeyEventArgs&)>& handler)
        {
            keyHandlers.PushBack(handler);
        }

        // ---- 拖放（对应 WPF AllowDrop + DragEnter/Over/Leave/Drop） -------------

        /// <summary>是否接受作为放置目标。</summary>
        bool AllowDrop = false;

        /// <summary>拖拽进入；返回 true 表示接受（否则不会被当作目标）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>接受返回 true。</returns>
        virtual bool OnDragEnter(const GuiDragEventArgs& args)
        {
            (void)args;
            return false;
        }

        /// <summary>拖拽在目标上方移动（不改变接受状态）。</summary>
        /// <param name="args">事件参数。</param>
        virtual void OnDragOver(const GuiDragEventArgs& args) { (void)args; }

        /// <summary>拖拽离开目标。</summary>
        virtual void OnDragLeave() {}

        /// <summary>放下；返回接受的效果（None 表示不接受）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>效果。</returns>
        virtual DragDropEffects OnDrop(const GuiDragEventArgs& args)
        {
            (void)args;
            return DragDropEffects::None;
        }

        /// <summary>共享尺寸预扫描（Grid 会覆写；默认递归子树）。</summary>
        virtual void CollectSharedSizesTree()
        {
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                children[index]->CollectSharedSizesTree();
            }
        }

        /// <summary>标记本元素视觉脏（配合 UiSurface 局部重绘；定义见文件末尾）。</summary>
        void InvalidateVisual();

        /// <summary>动画时钟推进（由 UiSurface::Tick 驱动；默认什么都不做）。</summary>
        /// <param name="nowMs">当前单调毫秒。</param>
        virtual void OnAnimationTick(Int64 nowMs) { (void)nowMs; }

        /// <summary>递归推进动画时钟。</summary>
        /// <param name="nowMs">当前单调毫秒。</param>
        void TickTree(Int64 nowMs)
        {
            OnAnimationTick(nowMs);
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                children[index]->TickTree(nowMs);
            }
        }

        /// <summary>绘制自身并递归子树（裁剪 = 自身矩形）。</summary>
        /// <param name="context">渲染上下文。</param>
        virtual void RenderSelfAndChildren(RenderContext& context)
        {
            // Hidden 与 Collapsed 都不绘制子树（Hidden 仍保留布局空间）。
            if (Visibility != UiVisibility::Visible)
            {
                return;
            }
            // 局部重绘：完全落在脏区外的子树直接整棵跳过
            if (context.IsClippedOut(finalRect)) { return; }
            const Float32 previousOpacity = context.RenderOpacity();
            const Float32 localOpacity = Opacity < 0.0f ? 0.0f : (Opacity > 1.0f ? 1.0f : Opacity);
            context.SetRenderOpacity(previousOpacity * localOpacity);
            const IGuiFontFace* savedFont = context.FontFace();
            if (FontOverride != nullptr)
            {
                // 控件字体按 96 DPI 解析；在 2x 帧缓冲上换成同尺寸的设备变体，
                // 否则自定义字号在 High DPI 下会只有一半大小且发虚。
                const Float32 deviceScale = context.DeviceScale();
                context.SetFontFace(deviceScale > 1.0f
                                        ? FontOverride->AtDpi(96.0f * deviceScale)
                                        : FontOverride);
            }
            const bool hasShadow = !ShadowColor.IsEmpty()
                                   && !ShadowColor.IsTransparent();
            if (hasShadow)
            {
                Int32 pad = 8 + (ShadowRadius > 0 ? ShadowRadius : 0);
                const Int32 offsetX = ShadowOffsetX < 0 ? -ShadowOffsetX
                                                        : ShadowOffsetX;
                const Int32 offsetY = ShadowOffsetY < 0 ? -ShadowOffsetY
                                                        : ShadowOffsetY;
                pad += offsetX > offsetY ? offsetX : offsetY;
                const UiRect shadowClip(finalRect.X - pad,
                                        finalRect.Y - pad,
                                        finalRect.Width + pad * 2,
                                        finalRect.Height + pad * 2);
                context.PushClip(shadowClip);
                OnRender(context);
                context.PopClip();
            }
            else if (ClipToBounds)
            {
                context.PushClip(finalRect);
                OnRender(context);
                context.PopClip();
            }
            else
            {
                OnRender(context);
            }
            if (ClipToBounds)
            {
                context.PushClip(finalRect);
            }
            const Collections::List<SizeType> order = ChildRenderOrder();
            for (SizeType index = 0; index < order.Count(); ++index)
            {
                children[order[index]]->RenderSelfAndChildren(context);
            }
            if (ClipToBounds)
            {
                context.PopClip();
            }
            if (IsKeyboardFocused && ShowFocusVisual)
            {
                context.PushClip(finalRect);
                DrawFocusVisual(context);
                context.PopClip();
            }
            context.SetRenderOpacity(previousOpacity);
            if (FontOverride != nullptr) { context.SetFontFace(savedFont); }
        }

        // ---- 命中测试开关 -----------------------------------------------------

        /// <summary>是否参与命中测试。</summary>
        bool IsHitTestVisible = true;
        /// <summary>是否参与 Tab 焦点遍历（对应 WPF 的 IsTabStop；只对可聚焦元素有效）。</summary>
        bool IsTabStop = true;

        /// <summary>类型查询（库禁 RTTI，供 Surface 做焦点转移）。</summary>
        /// <returns>TextBox 视角指针；非 TextBox 返回 nullptr。</returns>
        [[nodiscard]] virtual UiElement* AsTextBox() noexcept { return nullptr; }
        /// <summary>类型查询。</summary>
        /// <returns>TextBlock 视角指针。</returns>
        [[nodiscard]] virtual UiElement* AsTextBlock() noexcept { return nullptr; }
        /// <summary>类型查询。</summary>
        /// <returns>Button 视角指针。</returns>
        [[nodiscard]] virtual UiElement* AsButton() noexcept { return nullptr; }
        /// <summary>类型查询。</summary>
        /// <returns>CheckBox 视角指针。</returns>
        [[nodiscard]] virtual UiElement* AsCheckBox() noexcept { return nullptr; }
        /// <summary>类型查询。</summary>
        /// <returns>RadioButton 视角指针。</returns>
        [[nodiscard]] virtual UiElement* AsRadioButton() noexcept { return nullptr; }
        /// <summary>类型查询。</summary>
        /// <returns>TabControl 视角指针；非 TabControl 返回 nullptr。</returns>
        [[nodiscard]] virtual UiElement* AsTabControl() noexcept { return nullptr; }

        /// <summary>类型名（供样式选择器匹配；不依赖 RTTI）。</summary>
        /// <returns>静态类型名。</returns>
        [[nodiscard]] virtual const char* GetTypeName() const noexcept
        {
            return "UiElement";
        }

        /// <summary>主题强调色钩子（默认忽略；图表/图标/徽章覆写）。</summary>
        /// <param name="color">强调色。</param>
        virtual void ApplyThemeAccent(const Drawing::Color& color) { (void)color; }

        /// <summary>主题前景色钩子（默认忽略；轻量部件覆写）。</summary>
        /// <param name="color">前景色。</param>
        virtual void ApplyThemeForeground(const Drawing::Color& color) { (void)color; }

        /// <summary>主题表面/边框/悬停色钩子（默认忽略）。</summary>
        /// <param name="surface">次级表面色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="hover">悬停表面色。</param>
        virtual void ApplyThemeSurface(const Drawing::Color& surface,
                                       const Drawing::Color& border,
                                       const Drawing::Color& hover)
        {
            (void)surface;
            (void)border;
            (void)hover;
        }

        /// <summary>主题字体缩放钩子（默认忽略）。</summary>
        /// <param name="scale">缩放。</param>
        virtual void ApplyThemeFontScale(Int32 scale) { (void)scale; }

    protected:
        /// <summary>提供 <c>UiElement</c> 相关的功能；具体语义见实现。</summary>
        UiElement() = default;

        /// <summary>测量重载（默认：无边框/内容的空元素 = 0）。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸（不含 margin）。</returns>
        [[nodiscard]] virtual UiSize MeasureOverride(const UiSize& available)
        {
            (void)available;
            return UiSize(0, 0);
        }

        /// <summary>排列重载（默认：无子元素动作）。</summary>
        /// <param name="finalRect">最终矩形。</param>
        virtual void ArrangeOverride(const UiRect& finalRect) { (void)finalRect; }

        /// <summary>渲染重载（默认：背景 + 边框；子类先调基类再画内容）。</summary>
        /// <param name="context">渲染上下文。</param>
        virtual void OnRender(RenderContext& context)
        {
            if (!ShadowColor.IsEmpty() && !ShadowColor.IsTransparent())
            {
                context.FillSoftShadow(finalRect, ShadowColor, CornerRadius,
                                       ShadowOffsetX, ShadowOffsetY);
            }
            if (!GradientTop.IsEmpty() || !GradientBottom.IsEmpty())
            {
                const Drawing::Color top = GradientTop.IsEmpty()
                                               ? Background
                                               : GradientTop;
                const Drawing::Color bottom = GradientBottom.IsEmpty()
                                                  ? Background
                                                  : GradientBottom;
                if (CornerRadius > 0)
                {
                    context.FillRoundedVerticalGradient(finalRect, top, bottom,
                                                        CornerRadius);
                }
                else
                {
                    context.FillVerticalGradient(finalRect, top, bottom);
                }
            }
            else if (CornerRadius > 0)
            {
                context.FillRoundedRectangle(finalRect, Background,
                                             CornerRadius);
            }
            else
            {
                context.FillRectangle(finalRect, Background);
            }
            if (BorderThickness > 0 && !BorderBrush.IsTransparent() && finalRect.Width > 0 &&
                finalRect.Height > 0)
            {
                if (CornerRadius > 0)
                {
                    context.DrawRoundedRectangleOutline(
                        finalRect, BorderBrush, CornerRadius, BorderThickness);
                }
                else
                {
                    for (Int32 i = 0; i < BorderThickness; ++i)
                    {
                        const UiRect outline(finalRect.X + i, finalRect.Y + i,
                                             finalRect.Width - 2 * i, finalRect.Height - 2 * i);
                        if (outline.Width <= 0 || outline.Height <= 0)
                        {
                            break;
                        }
                        context.DrawRectangleOutline(outline, BorderBrush);
                    }
                }
            }
        }


        /// <summary>保存 <c>children</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::UniquePointer<UiElement>> children;
        /// <summary>保存 <c>parent</c> 的状态；类型与取值范围见声明。</summary>
        UiElement* parent = nullptr;
        /// <summary>保存 <c>desiredSize</c> 的状态；类型与取值范围见声明。</summary>
        UiSize desiredSize;
        /// <summary>保存 <c>finalRect</c> 的状态；类型与取值范围见声明。</summary>
        UiRect finalRect;
        /// <summary>保存 <c>layoutDirty</c> 的状态；类型与取值范围见声明。</summary>
        bool layoutDirty = true;

    private:
        /// <summary>绘制虚线焦点框（4 像素实线 + 2 像素间隔，沿矩形周长）。</summary>
        /// <param name="context">渲染上下文。</param>
        void DrawFocusVisual(RenderContext& context) const
        {
            if (!IsEnabled || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            Int32 inset = FocusVisualInset;
            const Int32 maxInsetX = (finalRect.Width - 1) / 2;
            const Int32 maxInsetY = (finalRect.Height - 1) / 2;
            if (inset > maxInsetX) { inset = maxInsetX; }
            if (inset > maxInsetY) { inset = maxInsetY; }
            if (inset < 0) { inset = 0; }
            const Int32 left = finalRect.X + inset;
            const Int32 top = finalRect.Y + inset;
            const Int32 right = finalRect.X + finalRect.Width - 1 - inset;
            const Int32 bottom = finalRect.Y + finalRect.Height - 1 - inset;
            if (right <= left || bottom <= top) { return; }
            constexpr Int32 period = 6;
            constexpr Int32 dash = 4;
            for (Int32 x = left; x <= right; ++x)
            {
                if (((x - left) % period) < dash)
                {
                    context.FillRectangle(UiRect(x, top, 1, 1), FocusVisualColor);
                    context.FillRectangle(UiRect(x, bottom, 1, 1), FocusVisualColor);
                }
            }
            for (Int32 y = top; y <= bottom; ++y)
            {
                if (((y - top) % period) < dash)
                {
                    context.FillRectangle(UiRect(left, y, 1, 1), FocusVisualColor);
                    context.FillRectangle(UiRect(right, y, 1, 1), FocusVisualColor);
                }
            }
        }

        /// <summary>按 ZIndex 稳定升序生成子元素绘制顺序。</summary>
        /// <returns>children 的下标序列。</returns>
        [[nodiscard]] Collections::List<SizeType> ChildRenderOrder() const
        {
            Collections::List<SizeType> order;
            order.Resize(children.Count(), 0);
            const SizeType childrenCount = children.Count();
            for (SizeType index = 0; index < childrenCount; ++index)
            {
                order[index] = index;
            }
            // 插入排序：子元素通常很少，稳定且无额外分配。
            for (SizeType index = 1; index < order.Count(); ++index)
            {
                const SizeType current = order[index];
                SizeType position = index;
                while (position > 0 &&
                       children[order[position - 1]]->ZIndex >
                           children[current]->ZIndex)
                {
                    order[position] = order[position - 1];
                    --position;
                }
                order[position] = current;
            }
            return order;
        }

        /// <summary>触发按下回调。</summary>
        /// <param name="args">参数。</param>
        /// <returns>有回调时 true。</returns>
        bool InvokePressed(const MouseButtonEventArgs& args)
        {
            for (SizeType index = 0; index < pressedHandlers.Count(); ++index)
            {
                pressedHandlers[index](*this, args);
            }
            return !pressedHandlers.IsEmpty();
        }

        /// <summary>触发释放回调。</summary>
        /// <param name="args">参数。</param>
        /// <returns>有回调时 true。</returns>
        bool InvokeReleased(const MouseButtonEventArgs& args)
        {
            for (SizeType index = 0; index < releasedHandlers.Count(); ++index)
            {
                releasedHandlers[index](*this, args);
            }
            return !releasedHandlers.IsEmpty();
        }

        /// <summary>触发移动回调。</summary>
        /// <param name="args">参数。</param>
        /// <returns>有回调时 true。</returns>
        bool InvokeMoved(const MouseMoveEventArgs& args)
        {
            for (SizeType index = 0; index < movedHandlers.Count(); ++index)
            {
                movedHandlers[index](*this, args);
            }
            return !movedHandlers.IsEmpty();
        }

        /// <summary>触发键盘回调。</summary>
        /// <param name="args">参数。</param>
        /// <returns>有回调时 true。</returns>
        bool InvokeKey(const KeyEventArgs& args)
        {
            for (SizeType index = 0; index < keyHandlers.Count(); ++index)
            {
                keyHandlers[index](*this, args);
            }
            return !keyHandlers.IsEmpty();
        }

        /// <summary>字段 <c>desiredSize</c> 已缓存标志（见 layoutDirty）。</summary>
        /// <summary>保存 <c>pressedHandlers</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Delegate<void(UiElement&, const MouseButtonEventArgs&)>> pressedHandlers;
        /// <summary>保存 <c>releasedHandlers</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Delegate<void(UiElement&, const MouseButtonEventArgs&)>> releasedHandlers;
        /// <summary>保存 <c>movedHandlers</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Delegate<void(UiElement&, const MouseMoveEventArgs&)>> movedHandlers;
        /// <summary>保存 <c>keyHandlers</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Delegate<void(UiElement&, const KeyEventArgs&)>> keyHandlers;
        /// <summary>保存 <c>isHitTestVisible</c> 的状态；类型与取值范围见声明。</summary>
        bool isHitTestVisible = true;
    };

    // ========================================================================
    //  Panel —— 多子元素容器
    // ========================================================================

    /// <summary>面板基类（子元素集合）。</summary>
    class Panel : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Panel"; }

        /// <summary>提供 <c>Panel</c> 相关的功能；具体语义见实现。</summary>
        Panel() = default;

        /// <summary>子元素数量（便捷转发）。</summary>
        /// <returns>子元素数。</returns>
        [[nodiscard]] SizeType ChildrenCount() const noexcept { return ChildCount(); }
    };

    // ========================================================================
    //  StackPanel —— 横/纵堆叠
    // ========================================================================

    /// <summary>堆叠面板。</summary>
    class StackPanel final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "StackPanel"; }

        /// <summary>排列方向。</summary>
        UiOrientation Orientation = UiOrientation::Vertical;
        /// <summary>子元素间距（像素）。</summary>
        Int32 Spacing = 0;

        /// <summary>测量：求和子元素期望尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 total = 0;
            Int32 cross = 0;
            bool first = true;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const UiSize childAvailable =
                    (Orientation == UiOrientation::Vertical)
                        ? UiSize(available.Width, Int32Max)
                        : UiSize(Int32Max, available.Height);
                child->Measure(childAvailable);
                const UiSize& desired = child->GetDesiredSize();
                if (Orientation == UiOrientation::Vertical)
                {
                    total += desired.Height + (first ? 0 : Spacing);
                    cross = (desired.Width > cross) ? desired.Width : cross;
                }
                else
                {
                    total += desired.Width + (first ? 0 : Spacing);
                    cross = (desired.Height > cross) ? desired.Height : cross;
                }
                first = false;
            }
            return (Orientation == UiOrientation::Vertical) ? UiSize(cross, total)
                                                            : UiSize(total, cross);
        }

        /// <summary>排列：按方向依次分配。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            const Int32 contentX = finalRect.X + Padding.Left;
            const Int32 contentY = finalRect.Y + Padding.Top;
            const Int32 contentWidth = finalRect.Width - Padding.Horizontal();
            const Int32 contentHeight = finalRect.Height - Padding.Vertical();
            Int32 cursor = (Orientation == UiOrientation::Vertical) ? contentY : contentX;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const UiSize& desired = child->GetDesiredSize();
                Int32 childWidth;
                Int32 childHeight;
                Int32 childX;
                Int32 childY;
                if (Orientation == UiOrientation::Vertical)
                {
                    childHeight = desired.Height;
                    childWidth = (child->HorizontalAlignment == UiHorizontalAlignment::Stretch)
                                     ? contentWidth
                                     : ((desired.Width < contentWidth || contentWidth <= 0)
                                            ? desired.Width
                                            : contentWidth);
                    childX = contentX;
                    childY = cursor;
                    cursor += childHeight + Spacing;
                }
                else
                {
                    childWidth = desired.Width;
                    childHeight = (child->VerticalAlignment == UiVerticalAlignment::Stretch)
                                      ? contentHeight
                                      : ((desired.Height < contentHeight || contentHeight <= 0)
                                             ? desired.Height
                                             : contentHeight);
                    childX = cursor;
                    childY = contentY;
                    cursor += childWidth + Spacing;
                }
                // 对齐修正（非 Stretch 时按父内容区对齐）
                if (Orientation == UiOrientation::Vertical &&
                    child->HorizontalAlignment != UiHorizontalAlignment::Stretch &&
                    childWidth < contentWidth)
                {
                    if (child->HorizontalAlignment == UiHorizontalAlignment::Center)
                    {
                        childX = contentX + (contentWidth - childWidth) / 2;
                    }
                    else if (child->HorizontalAlignment == UiHorizontalAlignment::Right)
                    {
                        childX = contentX + contentWidth - childWidth;
                    }
                }
                if (Orientation == UiOrientation::Horizontal &&
                    child->VerticalAlignment != UiVerticalAlignment::Stretch &&
                    childHeight < contentHeight)
                {
                    if (child->VerticalAlignment == UiVerticalAlignment::Center)
                    {
                        childY = contentY + (contentHeight - childHeight) / 2;
                    }
                    else if (child->VerticalAlignment == UiVerticalAlignment::Bottom)
                    {
                        childY = contentY + contentHeight - childHeight;
                    }
                }
                // Margin 是槽位内的留白：先按含边距的槽位对齐，再把内容区缩进。
                // finalRect 因此不含外边距，命中/绘制/背景都不会盖住留白。
                UiRect slot(childX, childY, childWidth, childHeight);
                const UiThickness& margin = child->Margin;
                Int32 innerWidth = slot.Width - margin.Horizontal();
                Int32 innerHeight = slot.Height - margin.Vertical();
                if (innerWidth < 0) { innerWidth = 0; }
                if (innerHeight < 0) { innerHeight = 0; }
                child->Arrange(UiRect(slot.X + margin.Left, slot.Y + margin.Top,
                                      innerWidth, innerHeight));
            }
        }

    private:
        /// <summary>Int32 最大值。</summary>
        static constexpr Int32 Int32Max = 2147483647;
    };

    // ========================================================================
    //  Grid —— 行列表格
    // ========================================================================

    /// <summary>行列长度定义。</summary>
    struct GridLength
    {
        /// <summary>长度种类。</summary>
        enum class Kind : UInt8
        {
            /// <summary>固定像素。</summary>
            Pixel,
            /// <summary>按比例分剩余空间（值 = 权重）。</summary>
            Star,
            /// <summary>按内容自适应。</summary>
            Auto
        };

        /// <summary>种类。</summary>
        Kind KindValue = Kind::Pixel;
        /// <summary>像素值或星号权重。</summary>
        Int32 Value = 0;
        /// <summary>共享尺寸组名（非空 = 跨 Grid 取该组最大宽度）。</summary>
        String SharedGroup;

        /// <summary>按共享尺寸组自适应。</summary>
        /// <param name="group">组名。</param>
        /// <returns>GridLength。</returns>
        [[nodiscard]] static GridLength Shared(String group)
        {
            GridLength length;
            length.KindValue = Kind::Auto;
            length.SharedGroup = std::move(group);
            return length;
        }

        /// <summary>像素长度。</summary>
        /// <param name="pixels">像素数。</param>
        /// <returns>GridLength。</returns>
        [[nodiscard]] static GridLength Pixels(Int32 pixels)
        {
            GridLength length;
            length.KindValue = Kind::Pixel;
            length.Value = pixels;
            return length;
        }

        /// <summary>星号长度。</summary>
        /// <param name="weight">权重（默认 1）。</param>
        /// <returns>GridLength。</returns>
        [[nodiscard]] static GridLength Star(Int32 weight = 1)
        {
            GridLength length;
            length.KindValue = Kind::Star;
            length.Value = weight;
            return length;
        }

        /// <summary>自适应长度。</summary>
        /// <returns>GridLength。</returns>
        [[nodiscard]] static GridLength Auto()
        {
            GridLength length;
            length.KindValue = Kind::Auto;
            return length;
        }
    };

    /// <summary>表格面板（WPF Grid 的像素级对应：像素/星号/自动三种行高列宽）。</summary>
    class Grid final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Grid"; }
        /// <summary>添加列定义。</summary>
        /// <param name="length">列宽。</param>
        void AddColumn(const GridLength& length) { columns.PushBack(length); }

        /// <summary>添加行定义。</summary>
        /// <param name="length">行高。</param>
        void AddRow(const GridLength& length) { rowDefs.PushBack(length); }

        /// <summary>列间距（像素；0 = 紧贴）。</summary>
        Int32 ColumnSpacing = 0;
        /// <summary>行间距（像素）。</summary>
        Int32 RowSpacing = 0;

        /// <summary>共享尺寸采集时使用的探测尺寸（默认 4096）。</summary>
        static inline Int32 SharedSizeProbeWidth = 4096;
        /// <summary>共享尺寸采集时使用的探测高度（默认 4096）。</summary>
        static inline Int32 SharedSizeProbeHeight = 4096;

        /// <summary>开始一次跨 Grid 共享尺寸预扫描（UiSurface::Render 自动调用）。</summary>
        static void BeginSharedSizePass()
        {
            SharedSizeTable(false).Clear();
            SharedSizeTable(true).Clear();
        }

        /// <summary>查询共享尺寸组的当前最大宽度。</summary>
        /// <param name="group">组名。</param>
        /// <returns>像素值；不存在返回 0。</returns>
        [[nodiscard]] static Int32 SharedSizeValue(const String& group)
        {
            return SharedSizeValue(group, false);
        }

        /// <summary>查询共享尺寸组的当前最大尺寸。</summary>
        /// <param name="group">组名。</param>
        /// <param name="rows">true = 行高，false = 列宽。</param>
        /// <returns>像素值；不存在返回 0。</returns>
        [[nodiscard]] static Int32 SharedSizeValue(const String& group, bool rows)
        {
            const Int32* found = SharedSizeTable(rows).TryGetValue(group);
            return found != nullptr ? *found : 0;
        }

        /// <summary>采集本 Grid 中共享组的期望尺寸。</summary>
        void CollectSharedSizes() const
        {
            bool hasColumnGroup = false;
            bool hasRowGroup = false;
            const SizeType columnsCount = columns.Count();
            for (SizeType index = 0; index < columnsCount; ++index)
            {
                if (!columns[index].SharedGroup.IsEmpty()) { hasColumnGroup = true; }
            }
            const SizeType rowDefsCount = rowDefs.Count();
            for (SizeType index = 0; index < rowDefsCount; ++index)
            {
                if (!rowDefs[index].SharedGroup.IsEmpty()) { hasRowGroup = true; }
            }
            if (!hasColumnGroup && !hasRowGroup) { return; }   // 没有共享定义就零开销

            const UiSize probe(SharedSizeProbeWidth > 0 ? SharedSizeProbeWidth : 4096,
                               SharedSizeProbeHeight > 0 ? SharedSizeProbeHeight : 4096);
            const SizeType childrenCount = children.Count();
            for (SizeType index = 0; index < childrenCount; ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed) { continue; }
                child->Measure(probe);
                const CellAssignment* cell = FindCell(child);
                if (cell == nullptr) { continue; }
                const UiSize desired = child->GetDesiredSize();
                if (hasColumnGroup && cell->ColumnSpan == 1 &&
                    cell->Column < columns.Count() &&
                    !columns[cell->Column].SharedGroup.IsEmpty())
                {
                    RecordSharedSize(columns[cell->Column].SharedGroup, desired.Width, false);
                }
                if (hasRowGroup && cell->RowSpan == 1 &&
                    cell->Row < rowDefs.Count() &&
                    !rowDefs[cell->Row].SharedGroup.IsEmpty())
                {
                    RecordSharedSize(rowDefs[cell->Row].SharedGroup, desired.Height, true);
                }
            }
        }

        /// <summary>递归采集共享尺寸。</summary>
        void CollectSharedSizesTree() override
        {
            CollectSharedSizes();
            UiElement::CollectSharedSizesTree();
        }

        /// <summary>清空列定义。</summary>
        void ClearColumns() { columns.Clear(); }

        /// <summary>清空行定义。</summary>
        void ClearRows() { rowDefs.Clear(); }

        /// <summary>设置子元素所在的行列与跨度（附加属性，按子元素指针索引）。</summary>
        /// <param name="child">子元素（必须已 AddChild）。</param>
        /// <param name="column">列下标。</param>
        /// <param name="row">行下标。</param>
        /// <param name="columnSpan">跨列数（≥1）。</param>
        /// <param name="rowSpan">跨行数（≥1）。</param>
        /// <remarks>Auto 列/行只为不跨度的子元素计尺寸；跨度越大越适合配合 Pixel/Star。</remarks>
        void SetCell(UiElement* child, SizeType column, SizeType row,
                     SizeType columnSpan = 1, SizeType rowSpan = 1)
        {
            const SizeType safeColumnSpan = columnSpan < 1 ? 1 : columnSpan;
            const SizeType safeRowSpan = rowSpan < 1 ? 1 : rowSpan;
            for (SizeType index = 0; index < cells.Count(); ++index)
            {
                if (cells[index].Element == child)
                {
                    cells[index].Column = column;
                    cells[index].Row = row;
                    cells[index].ColumnSpan = safeColumnSpan;
                    cells[index].RowSpan = safeRowSpan;
                    InvalidateMeasure();
                    return;
                }
            }
            cells.PushBack(CellAssignment(child, column, row, safeColumnSpan,
                                          safeRowSpan));
            InvalidateMeasure();
        }

        /// <summary>测量：先算行列尺寸，再逐子测量其单元格。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const SizeType columnCount = (columns.Count() > 0) ? columns.Count() : 1;
            const SizeType rowCount = (rowDefs.Count() > 0) ? rowDefs.Count() : 1;
            columnSizes = Collections::List<Int32>();
            columnSizes.Resize(columnCount, 0);
            rowSizes = Collections::List<Int32>();
            rowSizes.Resize(rowCount, 0);

            // Auto 列/行：取该列（行）内子元素的期望值最大值
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Measure(UiSize(0, 0));
                    continue;
                }
                child->Measure(UiSize(available.Width, available.Height));
            }
            ResolveAutoSizes(true);
            ResolveAutoSizes(false);

            // 共享尺寸组：用预扫描得到的组内最大值覆盖 Auto 结果
            for (SizeType index = 0; index < columnCount; ++index)
            {
                const String& group = ColumnAt(index).SharedGroup;
                if (group.IsEmpty()) { continue; }
                const Int32 shared = SharedSizeValue(group);
                if (shared > columnSizes[index]) { columnSizes[index] = shared; }
            }
            for (SizeType index = 0; index < rowCount; ++index)
            {
                const String& group = RowAt(index).SharedGroup;
                if (group.IsEmpty()) { continue; }
                const Int32 shared = SharedSizeValue(group, true);
                if (shared > rowSizes[index]) { rowSizes[index] = shared; }
            }

            // 像素列/行直接定；星号列/行按剩余空间加权
            Int32 fixedTotal = 0;
            Int32 starWeightTotal = 0;
            for (SizeType index = 0; index < columnCount; ++index)
            {
                const GridLength& length = ColumnAt(index);
                if (length.KindValue == GridLength::Kind::Pixel)
                {
                    columnSizes[index] = length.Value;
                    fixedTotal += length.Value;
                }
                else if (length.KindValue == GridLength::Kind::Star)
                {
                    starWeightTotal += length.Value;
                }
                else if (!length.SharedGroup.IsEmpty())
                {
                    fixedTotal += columnSizes[index];
                }
            }
            const Int32 columnGaps = (columnCount > 1)
                                         ? ColumnSpacing * static_cast<Int32>(columnCount - 1)
                                         : 0;
            Int32 starSpace = available.Width - Padding.Horizontal() - fixedTotal - columnGaps;
            if (starSpace < 0)
            {
                starSpace = 0;
            }
            if (starWeightTotal > 0)
            {
                for (SizeType index = 0; index < columnCount; ++index)
                {
                    const GridLength& length = ColumnAt(index);
                    if (length.KindValue == GridLength::Kind::Star)
                    {
                        columnSizes[index] = starSpace * length.Value / starWeightTotal;
                    }
                }
            }
            // 行同理
            fixedTotal = 0;
            starWeightTotal = 0;
            for (SizeType index = 0; index < rowCount; ++index)
            {
                const GridLength& length = RowAt(index);
                if (length.KindValue == GridLength::Kind::Pixel)
                {
                    rowSizes[index] = length.Value;
                    fixedTotal += length.Value;
                }
                else if (length.KindValue == GridLength::Kind::Star)
                {
                    starWeightTotal += length.Value;
                }
                else if (!length.SharedGroup.IsEmpty())
                {
                    fixedTotal += rowSizes[index];
                }
            }
            const Int32 rowGaps = (rowCount > 1)
                                      ? RowSpacing * static_cast<Int32>(rowCount - 1)
                                      : 0;
            starSpace = available.Height - Padding.Vertical() - fixedTotal - rowGaps;
            if (starSpace < 0)
            {
                starSpace = 0;
            }
            if (starWeightTotal > 0)
            {
                for (SizeType index = 0; index < rowCount; ++index)
                {
                    const GridLength& length = RowAt(index);
                    if (length.KindValue == GridLength::Kind::Star)
                    {
                        rowSizes[index] = starSpace * length.Value / starWeightTotal;
                    }
                }
            }

            // 总期望 = 全列宽和 / 全行高和
            Int32 totalWidth = Padding.Horizontal();
            Int32 totalHeight = Padding.Vertical();
            for (SizeType index = 0; index < columnCount; ++index)
            {
                totalWidth += columnSizes[index];
            }
            for (SizeType index = 0; index < rowCount; ++index)
            {
                totalHeight += rowSizes[index];
            }
            if (columnCount > 1) { totalWidth += ColumnSpacing * static_cast<Int32>(columnCount - 1); }
            if (rowCount > 1) { totalHeight += RowSpacing * static_cast<Int32>(rowCount - 1); }
            return UiSize(totalWidth, totalHeight);
        }

        /// <summary>排列：按行列累计偏移给每个子元素分配单元格矩形。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            Int32 x = finalRect.X + Padding.Left;
            Collections::List<Int32> columnOffsets;
            columnOffsets.Resize(columnSizes.Count() + 1, 0);
            for (SizeType index = 0; index < columnSizes.Count(); ++index)
            {
                columnOffsets[index + 1] = columnOffsets[index] + columnSizes[index] +
                                           (index + 1 < columnSizes.Count() ? ColumnSpacing : 0);
            }
            Collections::List<Int32> rowOffsets;
            rowOffsets.Resize(rowSizes.Count() + 1, 0);
            for (SizeType index = 0; index < rowSizes.Count(); ++index)
            {
                rowOffsets[index + 1] = rowOffsets[index] + rowSizes[index] +
                                        (index + 1 < rowSizes.Count() ? RowSpacing : 0);
            }
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(x, finalRect.Y, 0, 0));
                    continue;
                }
                const CellAssignment* cell = FindCell(child);
                const SizeType column = (cell != nullptr) ? cell->Column : 0;
                const SizeType row = (cell != nullptr) ? cell->Row : 0;
                const SizeType columnSpan = (cell != nullptr && cell->ColumnSpan > 0)
                                                ? cell->ColumnSpan
                                                : 1;
                const SizeType rowSpan = (cell != nullptr && cell->RowSpan > 0)
                                             ? cell->RowSpan
                                             : 1;
                const Int32 columnStart =
                    (column < columnOffsets.Count()) ? columnOffsets[column] : 0;
                SizeType columnLast = column + columnSpan;
                if (columnLast >= columnOffsets.Count())
                {
                    columnLast = columnOffsets.Count() - 1;
                }
                const Int32 columnEnd = columnOffsets[columnLast];
                const Int32 rowStart = (row < rowOffsets.Count()) ? rowOffsets[row] : 0;
                SizeType rowLast = row + rowSpan;
                if (rowLast >= rowOffsets.Count())
                {
                    rowLast = rowOffsets.Count() - 1;
                }
                const Int32 rowEnd = rowOffsets[rowLast];
                child->Arrange(UiRect(finalRect.X + Padding.Left + columnStart,
                                      finalRect.Y + Padding.Top + rowStart,
                                      columnEnd - columnStart, rowEnd - rowStart));
            }
        }

    private:
        /// <summary>共享尺寸组表（列/行分开，每次 Render 前重建）。</summary>
        [[nodiscard]] static Collections::Dictionary<String, Int32>& SharedSizeTable(bool rows)
        {
            static Collections::Dictionary<String, Int32> columnsTable;
            static Collections::Dictionary<String, Int32> rowsTable;
            return rows ? rowsTable : columnsTable;
        }

        /// <summary>写入共享尺寸组（取最大值）。</summary>
        static void RecordSharedSize(const String& group, Int32 value, bool rows)
        {
            Int32* current = SharedSizeTable(rows).TryGetValue(group);
            if (current == nullptr) { SharedSizeTable(rows).Insert(group, value); }
            else if (value > *current) { *current = value; }
        }

        /// <summary>单元格分配记录。</summary>
        struct CellAssignment
        {
            /// <summary>子元素。</summary>
            UiElement* Element;
            /// <summary>列下标。</summary>
            SizeType Column;
            /// <summary>行下标。</summary>
            SizeType Row;
            /// <summary>跨列数。</summary>
            SizeType ColumnSpan = 1;
            /// <summary>跨行数。</summary>
            SizeType RowSpan = 1;
        };

        /// <summary>列定义访问（空定义按单个星号）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>列定义。</returns>
        [[nodiscard]] const GridLength& ColumnAt(SizeType index) const
        {
            static const GridLength star = GridLength::Star();
            return (index < columns.Count()) ? columns[index] : star;
        }

        /// <summary>行定义访问（空定义按单个星号）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>行定义。</returns>
        [[nodiscard]] const GridLength& RowAt(SizeType index) const
        {
            static const GridLength star = GridLength::Star();
            return (index < rowDefs.Count()) ? rowDefs[index] : star;
        }

        /// <summary>把 Auto 列/行设为对应子元素期望值的最大值。</summary>
        /// <param name="isColumn">true 处理列，false 处理行。</param>
        void ResolveAutoSizes(bool isColumn)
        {
            if (isColumn)
            {
                for (SizeType index = 0; index < columns.Count(); ++index)
                {
                    if (columns[index].KindValue != GridLength::Kind::Auto)
                    {
                        continue;
                    }
                    Int32 maximum = 0;
                    for (SizeType childIndex = 0; childIndex < children.Count(); ++childIndex)
                    {
                        const CellAssignment* cell = FindCell(children[childIndex].Get());
                        if (cell != nullptr && cell->Column == index && cell->ColumnSpan <= 1 &&
                            children[childIndex]->Visibility != UiVisibility::Collapsed &&
                            children[childIndex]->GetDesiredSize().Width > maximum)
                        {
                            maximum = children[childIndex]->GetDesiredSize().Width;
                        }
                    }
                    columnSizes[index] = maximum;
                }
            }
            else
            {
                for (SizeType index = 0; index < rowDefs.Count(); ++index)
                {
                    if (rowDefs[index].KindValue != GridLength::Kind::Auto)
                    {
                        continue;
                    }
                    Int32 maximum = 0;
                    for (SizeType childIndex = 0; childIndex < children.Count(); ++childIndex)
                    {
                        const CellAssignment* cell = FindCell(children[childIndex].Get());
                        if (cell != nullptr && cell->Row == index && cell->RowSpan <= 1 &&
                            children[childIndex]->Visibility != UiVisibility::Collapsed &&
                            children[childIndex]->GetDesiredSize().Height > maximum)
                        {
                            maximum = children[childIndex]->GetDesiredSize().Height;
                        }
                    }
                    rowSizes[index] = maximum;
                }
            }
        }

        /// <summary>查子元素的单元格分配。</summary>
        /// <param name="child">子元素。</param>
        /// <returns>分配记录；未设置返回 nullptr。</returns>
        [[nodiscard]] const CellAssignment* FindCell(const UiElement* child) const
        {
            for (SizeType index = 0; index < cells.Count(); ++index)
            {
                if (cells[index].Element == child)
                {
                    return &cells[index];
                }
            }
            return nullptr;
        }

        /// <summary>保存 <c>columns</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<GridLength> columns;
        /// <summary>保存 <c>rowDefs</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<GridLength> rowDefs;
        /// <summary>保存 <c>cells</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<CellAssignment> cells;
        /// <summary>字段 <c>columnSizes</c>（测量产物）。</summary>
        Collections::List<Int32> columnSizes;
        /// <summary>字段 <c>rowSizes</c>（测量产物）。</summary>
        Collections::List<Int32> rowSizes;
    };

    // ========================================================================
    //  Border / TextBlock / Button / CheckBox / TextBox
    // ========================================================================

    /// <summary>单子元素包裹（边框 + 内边距）。</summary>
    class Border final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Border"; }
        /// <summary>测量：子元素 + 内边距 + 边框。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 outer = Padding.Horizontal() + BorderThickness * 2;
            Int32 width = outer;
            Int32 height = outer;
            if (ChildCount() > 0)
            {
                UiElement* child = GetChildAt(0);
                child->Measure(UiSize((available.Width - outer > 0) ? available.Width - outer : 0,
                                      (available.Height - outer > 0) ? available.Height - outer : 0));
                width += child->GetDesiredSize().Width;
                height += child->GetDesiredSize().Height;
            }
            return UiSize(width, height);
        }

        /// <summary>排列：把子元素放进内边距内矩形。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            if (ChildCount() == 0)
            {
                return;
            }
            const Int32 inset = Padding.Left;
            const Int32 innerX = finalRect.X + Padding.Left + BorderThickness;
            const Int32 innerY = finalRect.Y + Padding.Top + BorderThickness;
            const Int32 innerWidth = finalRect.Width - Padding.Horizontal() - BorderThickness * 2;
            const Int32 innerHeight = finalRect.Height - Padding.Vertical() - BorderThickness * 2;
            UiElement* child = GetChildAt(0);
            const UiSize& desired = child->GetDesiredSize();
            Int32 childWidth = innerWidth;
            Int32 childHeight = innerHeight;
            if (child->HorizontalAlignment != UiHorizontalAlignment::Stretch &&
                desired.Width < innerWidth)
            {
                childWidth = desired.Width;
            }
            if (child->VerticalAlignment != UiVerticalAlignment::Stretch &&
                desired.Height < innerHeight)
            {
                childHeight = desired.Height;
            }
            Int32 childX = innerX;
            Int32 childY = innerY;
            if (childWidth < innerWidth)
            {
                if (child->HorizontalAlignment == UiHorizontalAlignment::Center)
                {
                    childX += (innerWidth - childWidth) / 2;
                }
                else if (child->HorizontalAlignment == UiHorizontalAlignment::Right)
                {
                    childX += innerWidth - childWidth;
                }
            }
            if (childHeight < innerHeight)
            {
                if (child->VerticalAlignment == UiVerticalAlignment::Center)
                {
                    childY += (innerHeight - childHeight) / 2;
                }
                else if (child->VerticalAlignment == UiVerticalAlignment::Bottom)
                {
                    childY += innerHeight - childHeight;
                }
            }
            (void)inset;
            child->Arrange(UiRect(childX, childY, childWidth, childHeight));
        }
    };

    /// <summary>文本块。</summary>
    class TextBlock final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TextBlock"; }

        /// <summary>可访问性名称：优先显式名称，其次文本内容。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Text : AutomationName;
        }

        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>字体缩放（整数倍）。</summary>
        Int32 FontScale = 1;
        /// <summary>设置文本并在尺寸变化时使布局失效。</summary>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>测量：文本宽高 + 内边距。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(GuiFontMetrics::MeasureWidth(Text.View(), FontScale) + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(FontScale) + Padding.Vertical());
        }

        /// <summary>类型查询覆写。</summary>
        /// <returns>this。</returns>
        [[nodiscard]] UiElement* AsTextBlock() noexcept override { return this; }

        /// <summary>渲染：绘制文本。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            Int32 textX = finalRect.X + Padding.Left;
            if (HorizontalContentAlignment == UiHorizontalAlignment::Center ||
                HorizontalContentAlignment == UiHorizontalAlignment::Stretch)
            { textX = finalRect.X + (finalRect.Width - textWidth) / 2; }
            else if (HorizontalContentAlignment == UiHorizontalAlignment::Right)
            { textX = finalRect.X + finalRect.Width - Padding.Right - textWidth; }
            Int32 textY = finalRect.Y + Padding.Top;
            if (VerticalContentAlignment == UiVerticalAlignment::Center ||
                VerticalContentAlignment == UiVerticalAlignment::Stretch)
            { textY = finalRect.Y + (finalRect.Height - textHeight) / 2; }
            else if (VerticalContentAlignment == UiVerticalAlignment::Bottom)
            { textY = finalRect.Y + finalRect.Height - Padding.Bottom - textHeight; }
            context.DrawText(Text.View(), textX, textY, Foreground, FontScale);
        }
    };

    /// <summary>按钮（可派生以改变内容绘制，如 IconButton）。</summary>
    class Button : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Button"; }

        /// <summary>可访问性名称：优先显式名称，其次按钮文本。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Text : AutomationName;
        }

        /// <summary>按钮文本。</summary>
        String Text;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>常态背景。</summary>
        Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFE1E1E1u);
        /// <summary>悬停背景。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFD0EBFFu);
        /// <summary>按下背景。</summary>
        Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFFB9D6F0u);
        /// <summary>边框色。</summary>
        Drawing::Color ButtonBorder = Drawing::Color::FromArgb(0xFF707070u);
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>点击水波纹（Fluent 按下反馈）。</summary>
        bool RippleEnabled = true;
        /// <summary>水波纹颜色。</summary>
        Drawing::Color RippleColor = Drawing::Color::FromArgb(0x80FFFFFFu);
        /// <summary>水波纹时长（毫秒）。</summary>
        Int32 RippleDurationMs = 320;
        /// <summary>可绑定的命令（XAML Command 属性或 {Binding}）。</summary>
        GuiCommand Command;

        /// <summary>当前单调时钟（毫秒）。</summary>
        [[nodiscard]] static Int64 RippleNowMs()
        {
            Time::TimeProvider& provider = Time::TimeProvider::System();
            const Int64 frequency = provider.TimestampFrequency();
            return frequency > 0 ? provider.GetTimestamp() * 1000 / frequency : 0;
        }

        /// <summary>在指定位置启动水波纹。</summary>
        /// <param name="origin">按下位置。</param>
        void StartRipple(const UiPoint& origin) { StartRipple(origin, RippleNowMs()); }

        /// <summary>用给定时刻启动水波纹（可用假时钟做确定性测试）。</summary>
        /// <param name="origin">按下位置。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        void StartRipple(const UiPoint& origin, Int64 nowMs)
        {
            if (!RippleEnabled || !IsEnabled) { return; }
            rippleOrigin = origin;
            rippleStartMs = nowMs;
            rippleActive = true;
        }

        /// <summary>水波纹是否仍在播放。</summary>
        /// <param name="nowMs">当前时刻。</param>
        [[nodiscard]] bool IsRippleActive(Int64 nowMs) const
        {
            if (!rippleActive) { return false; }
            const Int32 duration = RippleDurationMs < 1 ? 1 : RippleDurationMs;
            return nowMs - rippleStartMs < duration;
        }

        /// <summary>构造 <c>Button</c>：按参数初始化实例。</summary>
        Button()
        {
            BorderBrush = ButtonBorder;
            Background = NormalBackground;
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>设置文本并使布局失效；相同值不触发布局工作。</summary>
        /// <param name="text">新文本。</param>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>别名 <c>ClickToken</c>：等价于声明中的目标类型。</summary>
        using ClickToken = DelegateList<void(Button&)>::Token;

        /// <summary>订阅点击事件；返回令牌可在解除绑定时移除。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>用于 RemoveClickHandler 的令牌。</returns>
        ClickToken AddClickHandler(const Delegate<void(Button&)>& handler)
        {
            return clickHandlers.Add(handler);
        }

        /// <summary>取消指定点击订阅。</summary>
        /// <param name="token">AddClickHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveClickHandler(ClickToken token) { return clickHandlers.Remove(token); }

        /// <summary>测量：文本 + 内边距。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(GuiFontMetrics::MeasureWidth(Text.View(), FontScale) + Padding.Horizontal() + 16,
                          GuiFontMetrics::MeasureHeight(FontScale) + Padding.Vertical() + 8);
        }

        /// <summary>可聚焦：参与 Tab 导航，可用空格/回车激活。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘激活：空格与回车等价于点击。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Key == UiKey::Space || args.Key == UiKey::Enter)
            {
                PerformClick();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>按下：进入按下态。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Button == UiMouseButton::Left)
            {
                isPressed = true;
                Background = PressedBackground;
                StartRipple(args.Position);
                UiElement::OnMousePressed(args);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>释放：若仍在按钮内则触发 Click。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled)
            {
                isPressed = false;
                return false;
            }
            const bool wasPressed = isPressed;
            isPressed = false;
            Background = isMouseOver ? HoverBackground : NormalBackground;
            UiElement::OnMouseReleased(args);
            if (wasPressed && args.Button == UiMouseButton::Left && finalRect.Contains(args.Position))
            {
                (void)clickHandlers.Invoke(*this);
                return true;
            }
            return wasPressed;
        }

        /// <summary>移动：更新悬停态与背景。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool inside = IsEnabled && finalRect.Contains(args.Position);
            if (inside != isMouseOver)
            {
                isMouseOver = inside;
                Background = isPressed ? PressedBackground
                                       : (isMouseOver ? HoverBackground : NormalBackground);
            }
            return UiElement::OnMouseMove(args);
        }

        /// <summary>类型查询覆写。</summary>
        [[nodiscard]] UiElement* AsButton() noexcept override { return this; }

        /// <summary>主题前景色（派生类可覆写以同步自己的绘制颜色）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>渲染：背景 + 边框 + 居中文本。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            // 水波纹：从按下点向外扩张并淡出，裁剪在按钮矩形内
            if (rippleActive)
            {
                const Int64 now = RippleNowMs();
                if (!IsRippleActive(now))
                {
                    rippleActive = false;
                }
                else
                {
                    const Int32 duration = RippleDurationMs < 1 ? 1 : RippleDurationMs;
                    const Float32 progress = static_cast<Float32>(now - rippleStartMs) /
                                             static_cast<Float32>(duration);
                    const Int32 radius = static_cast<Int32>(
                        static_cast<Float32>(finalRect.Width > finalRect.Height
                                                 ? finalRect.Width : finalRect.Height) * progress) + 1;
                    const Byte alpha = static_cast<Byte>(
                        static_cast<UInt32>(RippleColor.A) * (1.0f - progress));
                    const Drawing::Color ripple = Drawing::Color::FromArgb(
                        alpha, RippleColor.R, RippleColor.G, RippleColor.B);
                    context.PushClip(finalRect);
                    context.FillEllipseAA(
                        UiRect(rippleOrigin.X - radius, rippleOrigin.Y - radius,
                               radius * 2, radius * 2), ripple);
                    context.PopClip();
                }
            }
            const Drawing::Color foreground = IsEnabled
                ? Foreground : Drawing::Color::FromArgb(0xFF8A8A8Au);
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            Int32 textX = finalRect.X + Padding.Left;
            if (HorizontalContentAlignment == UiHorizontalAlignment::Center ||
                HorizontalContentAlignment == UiHorizontalAlignment::Stretch)
            { textX = finalRect.X + (finalRect.Width - textWidth) / 2; }
            else if (HorizontalContentAlignment == UiHorizontalAlignment::Right)
            { textX = finalRect.X + finalRect.Width - Padding.Right - textWidth; }
            Int32 textY = finalRect.Y + Padding.Top;
            if (VerticalContentAlignment == UiVerticalAlignment::Center ||
                VerticalContentAlignment == UiVerticalAlignment::Stretch)
            { textY = finalRect.Y + (finalRect.Height - textHeight) / 2; }
            else if (VerticalContentAlignment == UiVerticalAlignment::Bottom)
            { textY = finalRect.Y + finalRect.Height - Padding.Bottom - textHeight; }
            context.DrawText(Text.View(), textX, textY, foreground, FontScale);
        }

        /// <summary>动画时钟：水波纹到期后落旗，避免继续绘制。</summary>
        void OnAnimationTick(Int64 nowMs) override
        {
            if (!rippleActive) { return; }
            if (!IsRippleActive(nowMs)) { rippleActive = false; }
            InvalidateVisual();   // 动画帧只需重画按钮区域
        }

        /// <summary>以编程方式触发 Click（AccessKey、命令与测试用）。</summary>
        /// <returns>已触发返回 true；禁用时返回 false。</returns>
        bool PerformClick()
        {
            if (!IsEnabled) { return false; }
            (void)clickHandlers.Invoke(*this);
            (void)Command.Execute();
            return true;
        }

        /// <summary>Alt 助记符：等价于点击。</summary>
        bool OnAccessKey() override { return PerformClick(); }

    private:
        bool isPressed = false;
        bool isMouseOver = false;
        bool rippleActive = false;
        Int64 rippleStartMs = 0;
        UiPoint rippleOrigin;
        DelegateList<void(Button&)> clickHandlers;
    };

    /// <summary>复选框。</summary>
    class CheckBox final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "CheckBox"; }

        /// <summary>可访问性名称：优先显式名称，其次标签文本。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Text : AutomationName;
        }

        /// <summary>标签文本。</summary>
        String Text;
        /// <summary>是否选中。</summary>
        bool IsChecked = false;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>选框边色。</summary>
        Drawing::Color BoxBorder = Drawing::Color::Black;
        /// <summary>选中填充色。</summary>
        Drawing::Color CheckFill = Drawing::Color::FromArgb(0xFF0078D7u);


        /// <summary>别名 <c>CheckedToken</c>：等价于声明中的目标类型。</summary>
        using CheckedToken = DelegateList<void(CheckBox&, bool)>::Token;

        /// <summary>订阅选中变化；返回令牌可移除。</summary>
        CheckedToken AddCheckedHandler(const Delegate<void(CheckBox&, bool)>& handler)
        {
            return checkedHandlers.Add(handler);
        }

        /// <summary>函数 <c>RemoveCheckedHandler</c>：按参数完成对应操作。</summary>
        /// <param name="token">输入参数 <c>token</c>。</param>
        /// <returns>操作结果。</returns>
        bool RemoveCheckedHandler(CheckedToken token) { return checkedHandlers.Remove(token); }

        /// <summary>设置标签文本并使布局失效。</summary>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>设置选中态并通知全部订阅者。</summary>
        void SetIsChecked(bool checkedValue) { SetChecked(checkedValue); }
        /// <summary>测量：选框 + 文本。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), 1);
            return UiSize(BoxSize + 4 + textWidth + Padding.Horizontal(),
                          (BoxSize > GuiFontMetrics::MeasureHeight() ? BoxSize : GuiFontMetrics::MeasureHeight()) +
                              Padding.Vertical());
        }

        /// <summary>可聚焦：参与 Tab 导航，可用空格切换。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘切换：空格等价于点击。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Key == UiKey::Space)
            {
                Toggle();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>点击切换状态。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Button == UiMouseButton::Left)
            {
                SetChecked(!IsChecked);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>类型查询覆写。</summary>
        /// <returns>this。</returns>
        [[nodiscard]] UiElement* AsCheckBox() noexcept override { return this; }

        /// <summary>渲染：选框 + 对勾 + 标签。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 boxY = finalRect.Y + Padding.Top +
                               (finalRect.Height - Padding.Vertical() - BoxSize) / 2;
            const UiRect box(finalRect.X + Padding.Left, boxY, BoxSize, BoxSize);
            context.FillRectangle(box, Drawing::Color::White);
            context.DrawRectangleOutline(box, BoxBorder);
            if (IsChecked)
            {
                const UiRect inner(box.X + 3, box.Y + 3, BoxSize - 6, BoxSize - 6);
                context.FillRectangle(inner, CheckFill);
            }
            if (!Text.IsEmpty())
            {
                context.DrawText(Text.View(), box.X + BoxSize + 4,
                                 box.Y + (BoxSize - GuiFontMetrics::GlyphHeight()) / 2, Foreground);
            }
        }

        /// <summary>切换选中状态并触发 Checked/Unchecked 回调。</summary>
        void Toggle() { SetChecked(!IsChecked); }

        /// <summary>Alt 助记符：等价于切换。</summary>
        bool OnAccessKey() override
        {
            if (!IsEnabled) { return false; }
            Toggle();
            return true;
        }

    private:
        /// <summary>更新选中状态并触发回调。</summary>
        /// <param name="checkedValue">新状态。</param>
        void SetChecked(bool checkedValue)
        {
            if (IsChecked != checkedValue)
            {
                IsChecked = checkedValue;
                (void)checkedHandlers.Invoke(*this, IsChecked);
            }
        }

        /// <summary>选框边长。</summary>
        static constexpr Int32 BoxSize = 14;
        /// <summary>保存 <c>checkedHandlers</c> 的状态；类型与取值范围见声明。</summary>
        DelegateList<void(CheckBox&, bool)> checkedHandlers;
    };

    /// <summary>文本撤销历史：保存修改前的文本与插入点，支持有限深度与重做。</summary>
    class TextEditHistory final
    {
    public:
        /// <summary>历史深度上限（0 = 不记录）。</summary>
        SizeType Capacity = 100;

        /// <summary>清空撤销与重做栈。</summary>
        void Clear() noexcept
        {
            undoEntries.Clear();
            redoEntries.Clear();
        }

        /// <summary>记录一次修改前的状态，并清空重做栈。</summary>
        /// <param name="text">修改前文本。</param>
        /// <param name="caret">修改前插入点。</param>
        void Record(const String& text, SizeType caret)
        {
            if (Capacity == 0) { return; }
            redoEntries.Clear();
            Entry entry;
            entry.Text = text;
            entry.Caret = caret;
            undoEntries.PushBack(std::move(entry));
            while (undoEntries.Count() > Capacity)
            {
                undoEntries.RemoveAt(0);
            }
        }

        /// <summary>是否有可撤销的历史。</summary>
        [[nodiscard]] bool CanUndo() const noexcept { return undoEntries.Count() > 0; }

        /// <summary>是否有可重做的历史。</summary>
        [[nodiscard]] bool CanRedo() const noexcept { return redoEntries.Count() > 0; }

        /// <summary>撤销一步：当前状态压入重做栈，恢复上一状态。</summary>
        /// <param name="text">输入当前文本、输出恢复文本。</param>
        /// <param name="caret">输入当前插入点、输出恢复插入点。</param>
        /// <returns>发生恢复返回 true。</returns>
        bool Undo(String& text, SizeType& caret)
        {
            if (undoEntries.Count() == 0) { return false; }
            Entry redoEntry;
            redoEntry.Text = text;
            redoEntry.Caret = caret;
            redoEntries.PushBack(std::move(redoEntry));
            Entry entry = std::move(undoEntries.Back());
            undoEntries.PopBack();
            text = std::move(entry.Text);
            caret = entry.Caret > text.Length() ? text.Length() : entry.Caret;
            return true;
        }

        /// <summary>重做一步：当前状态压入撤销栈，恢复下一状态。</summary>
        /// <param name="text">输入当前文本、输出重做文本。</param>
        /// <param name="caret">输入当前插入点、输出重做插入点。</param>
        /// <returns>发生恢复返回 true。</returns>
        bool Redo(String& text, SizeType& caret)
        {
            if (redoEntries.Count() == 0) { return false; }
            Entry undoEntry;
            undoEntry.Text = text;
            undoEntry.Caret = caret;
            undoEntries.PushBack(std::move(undoEntry));
            Entry entry = std::move(redoEntries.Back());
            redoEntries.PopBack();
            text = std::move(entry.Text);
            caret = entry.Caret > text.Length() ? text.Length() : entry.Caret;
            return true;
        }

        /// <summary>可撤销步数。</summary>
        [[nodiscard]] SizeType UndoCount() const noexcept { return undoEntries.Count(); }

        /// <summary>可重做步数。</summary>
        [[nodiscard]] SizeType RedoCount() const noexcept { return redoEntries.Count(); }

    private:
        /// <summary>历史快照。</summary>
        struct Entry
        {
            /// <summary>字段 <c>Text</c>：保存所属类型的状态。</summary>
            String Text;
            /// <summary>字段 <c>Caret</c>：保存所属类型的状态。</summary>
            SizeType Caret = 0;
        };

        Collections::List<Entry> undoEntries;
        Collections::List<Entry> redoEntries;
    };

    /// <summary>单行文本框。</summary>
    class TextBox final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TextBox"; }

        /// <summary>可访问性名称：优先显式名称，其次元素 Name。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Name : AutomationName;
        }

        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>是否有焦点。</summary>
        bool HasFocus = false;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>焦点边框色。</summary>
        Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>最大字符数（0 = 不限）。</summary>
        SizeType MaxLength = 0;
        /// <summary>空文本时显示的占位提示（Watermark）。</summary>
        String Placeholder;
        /// <summary>文本对齐（对应 WPF TextBox.TextAlignment）。</summary>
        UiTextAlignment TextAlignment = UiTextAlignment::Left;
        /// <summary>占位提示颜色。</summary>
        Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF9A9A9Au);
        /// <summary>选区底色（默认半透明蓝）。</summary>
        Drawing::Color SelectionColor = Drawing::Color::FromArgb(0x80339AF0u);
        /// <summary>水平滚动偏移（像素）；文本不超出视口时恒为 0。</summary>
        Int32 ScrollOffsetX = 0;
        /// <summary>只读：可移动光标与选择，但不可改写文本。</summary>
        bool IsReadOnly = false;
        /// <summary>是否记录撤销历史（对应 WPF IsUndoEnabled）。</summary>
        bool IsUndoEnabled = true;
        /// <summary>是否处于校验失败状态（由绑定层或宿主写入）。</summary>
        bool HasValidationError = false;
        /// <summary>校验失败消息（供宿主展示）。</summary>
        String ValidationMessage;
        /// <summary>校验失败边框色。</summary>
        Drawing::Color ErrorBorder = Drawing::Color::FromArgb(0xFFD13438u);
        /// <summary>文本变化回调。</summary>
        Delegate<void(TextBox&)> TextChanged;
        /// <summary>进程内剪贴板（Ctrl+C/X/V；不访问系统剪贴板，与 TextEditor 一致）。</summary>
        static inline String ClipboardText;

        /// <summary>提供 <c>TextBox</c> 相关的功能；具体语义见实现。</summary>
        TextBox()
        {
            Padding = UiThickness(4, 2, 4, 2);
        }

        /// <summary>别名 <c>TextChangedToken</c>：等价于声明中的目标类型。</summary>
        using TextChangedToken = DelegateList<void(TextBox&)>::Token;

        /// <summary>订阅文本变化；返回令牌可在解除绑定时移除。</summary>
        TextChangedToken AddTextChangedHandler(const Delegate<void(TextBox&)>& handler)
        {
            return changedHandlers.Add(handler);
        }

        /// <summary>函数 <c>RemoveTextChangedHandler</c>：按参数完成对应操作。</summary>
        /// <param name="token">输入参数 <c>token</c>。</param>
        /// <returns>操作结果。</returns>
        bool RemoveTextChangedHandler(TextChangedToken token)
        {
            return changedHandlers.Remove(token);
        }

        // ---- 插入点与选区（对应 WPF TextBox.SelectionStart/SelectionLength/SelectAll） ----

        /// <summary>当前插入点（0..Text.Length()）。</summary>
        [[nodiscard]] SizeType CaretIndex() const noexcept { return caret; }

        /// <summary>设置插入点（越界钳制），并清除选区。</summary>
        /// <param name="index">新插入点。</param>
        void SetCaretIndex(SizeType index) noexcept
        {
            caret = index > Text.Length() ? Text.Length() : index;
            anchor = caret;
            ScrollToCaret();
        }

        /// <summary>文本区可视宽度（扣除左右内边距）。</summary>
        /// <returns>视口宽度；布局前为 0。</returns>
        [[nodiscard]] Int32 ViewportWidth() const noexcept
        {
            const Int32 width = finalRect.Width - Padding.Horizontal();
            return width > 0 ? width : 0;
        }

        /// <summary>文本起始 X（含对齐留白；滚动偏移由调用方减）。</summary>
        [[nodiscard]] Int32 TextStartX() const noexcept
        {
            const Int32 viewport = ViewportWidth();
            Int32 offset = 0;
            if (TextAlignment == UiTextAlignment::Center)
            {
                offset = (viewport - GuiFontMetrics::MeasureWidth(Text.View(), 1)) / 2;
            }
            else if (TextAlignment == UiTextAlignment::Right)
            {
                offset = viewport - GuiFontMetrics::MeasureWidth(Text.View(), 1);
            }
            return finalRect.X + Padding.Left + (offset > 0 ? offset : 0);
        }

        /// <summary>水平滚动最大值（文本宽 + 光标位超出视口的像素数）。</summary>
        /// <returns>最大偏移；不溢出时为 0。</returns>
        [[nodiscard]] Int32 MaxScrollOffsetX() const
        {
            const Int32 viewport = ViewportWidth();
            if (viewport <= 0) { return 0; }
            const Int32 content = GuiFontMetrics::MeasureWidth(Text.View(), 1) + 1;
            return content > viewport ? content - viewport : 0;
        }

        /// <summary>把水平偏移钳制到 0..MaxScrollOffsetX()。</summary>
        void ClampScrollOffset()
        {
            const Int32 maximum = MaxScrollOffsetX();
            if (ScrollOffsetX < 0) { ScrollOffsetX = 0; }
            if (ScrollOffsetX > maximum) { ScrollOffsetX = maximum; }
        }

        /// <summary>滚动视口使插入点与 1 像素光标完整可见。</summary>
        void ScrollToCaret()
        {
            const Int32 viewport = ViewportWidth();
            if (viewport <= 0)
            {
                ScrollOffsetX = 0;
                return;
            }
            const Int32 caretX = GuiFontMetrics::MeasureWidth(
                Text.View().SubView(0, caret > Text.Length() ? Text.Length() : caret), 1);
            if (caretX < ScrollOffsetX)
            {
                ScrollOffsetX = caretX;
            }
            else if (caretX + 1 > ScrollOffsetX + viewport)
            {
                ScrollOffsetX = caretX + 1 - viewport;
            }
            ClampScrollOffset();
        }

        /// <summary>选区起点（无选区时等于插入点）。</summary>
        [[nodiscard]] SizeType SelectionStart() const noexcept
        {
            return anchor < caret ? anchor : caret;
        }

        /// <summary>选区终点（不含）。</summary>
        [[nodiscard]] SizeType SelectionEnd() const noexcept
        {
            return anchor < caret ? caret : anchor;
        }

        /// <summary>选区长度（字符数）。</summary>
        [[nodiscard]] SizeType SelectionLength() const noexcept { return SelectionEnd() - SelectionStart(); }

        /// <summary>是否存在非空选区。</summary>
        [[nodiscard]] bool HasSelection() const noexcept { return anchor != caret; }

        /// <summary>取选中文本（无选区返回空串）。</summary>
        [[nodiscard]] String SelectedText() const
        {
            if (!HasSelection()) { return String(); }
            const SizeType start = SelectionStart();
            const SizeType end = SelectionEnd();
            String value;
            value.Append(Text.View().SubView(start, end - start));
            return value;
        }

        /// <summary>选择 [start, start+length)，范围自动钳制。</summary>
        /// <param name="start">起点。</param>
        /// <param name="length">长度。</param>
        void Select(SizeType start, SizeType length) noexcept
        {
            const SizeType size = Text.Length();
            if (start > size) { start = size; }
            SizeType end = start + length;
            if (end > size || end < start) { end = size; }
            anchor = start;
            caret = end;
        }

        /// <summary>全选。</summary>
        void SelectAll() noexcept { anchor = 0; caret = Text.Length(); }

        /// <summary>清除选区（插入点保持不动）。</summary>
        void ClearSelection() noexcept { anchor = caret; }

        // ---- 撤销 / 重做（对应 WPF TextBox.Undo/Redo/CanUndo/CanRedo） ----

        /// <summary>是否有可撤销的编辑。</summary>
        [[nodiscard]] bool CanUndo() const noexcept { return IsUndoEnabled && history.CanUndo(); }

        /// <summary>是否有可重做的编辑。</summary>
        [[nodiscard]] bool CanRedo() const noexcept { return IsUndoEnabled && history.CanRedo(); }

        /// <summary>撤销一步（恢复文本与插入点并通知文本变化）。</summary>
        /// <returns>发生恢复返回 true。</returns>
        bool Undo()
        {
            if (!IsUndoEnabled || !history.Undo(Text, caret)) { return false; }
            anchor = caret;
            ScrollToCaret();
            InvalidateMeasure();
            NotifyTextChanged();
            return true;
        }

        /// <summary>重做一步（恢复文本与插入点并通知文本变化）。</summary>
        /// <returns>发生恢复返回 true。</returns>
        bool Redo()
        {
            if (!IsUndoEnabled || !history.Redo(Text, caret)) { return false; }
            anchor = caret;
            ScrollToCaret();
            InvalidateMeasure();
            NotifyTextChanged();
            return true;
        }

        /// <summary>清空撤销与重做历史。</summary>
        void ClearUndoHistory() noexcept { history.Clear(); }

        /// <summary>当前可撤销步数。</summary>
        [[nodiscard]] SizeType UndoCount() const noexcept { return history.UndoCount(); }

        /// <summary>当前可重做步数。</summary>
        [[nodiscard]] SizeType RedoCount() const noexcept { return history.RedoCount(); }

        /// <summary>设置文本、同步光标并触发文本变化通知（清空撤销历史）。</summary>
        void SetText(String text)
        {
            if (Text == text) { return; }
            history.Clear();
            Text = std::move(text);
            if (caret > Text.Length()) { caret = Text.Length(); }
            if (anchor > Text.Length()) { anchor = caret; }
            InvalidateMeasure();
            NotifyTextChanged();
        }

        /// <summary>测量：文本（或占位提示）+ 内边距 + 最小宽度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const StringView sample = Text.IsEmpty() ? Placeholder.View() : Text.View();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(sample, 1);
            return UiSize((textWidth > 60 ? textWidth : 60) + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight() + Padding.Vertical());
        }

        /// <summary>获得/失去焦点时刷新边框。</summary>
        /// <param name="focused">是否聚焦。</param>
        void SetFocus(bool focused)
        {
            HasFocus = focused;
            RefreshBorder();
        }

        /// <summary>设置校验错误态：错误时边框变红并保存消息（对应 WPF Validation.ErrorTemplate 的简化）。</summary>
        /// <param name="hasError">是否失败。</param>
        /// <param name="message">失败消息。</param>
        void SetValidationError(bool hasError, String message = String())
        {
            HasValidationError = hasError;
            ValidationMessage = std::move(message);
            RefreshBorder();
        }

        /// <summary>键盘编辑：字符插入 / 退格 / 删除 / 光标与选区移动 / 剪贴板。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!HasFocus)
            {
                return false;
            }
            const bool shift = HasModifier(args.Modifiers, GuiModifierKeys::Shift);
            const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);

            // Ctrl+A/C/X/V：全选与进程内剪贴板（约定与 GuiTextEditor 相同）
            if (control)
            {
                const char lower = (args.Character >= 'A' && args.Character <= 'Z')
                                       ? static_cast<char>(args.Character - 'A' + 'a')
                                       : args.Character;
                if (lower == 'a')
                {
                    SelectAll();
                    return true;
                }
                if (lower == 'c')
                {
                    if (HasSelection()) { ClipboardText = SelectedText(); }
                    return true;
                }
                if (lower == 'x')
                {
                    if (!IsReadOnly && HasSelection())
                    {
                        ClipboardText = SelectedText();
                        PushUndo();
                        DeleteSelection();
                        AfterEdit();
                    }
                    return true;
                }
                if (lower == 'v')
                {
                    PasteFromClipboard();
                    return true;
                }
                if (lower == 'z')
                {
                    if (!IsReadOnly)
                    {
                        if (shift) { Redo(); } else { Undo(); }
                    }
                    return true;
                }
                if (lower == 'y')
                {
                    if (!IsReadOnly) { Redo(); }
                    return true;
                }
            }

            if (args.Key == UiKey::Left)
            {
                caret = control ? PreviousWord(caret) : (caret > 0 ? caret - 1 : caret);
                if (!shift) { anchor = caret; }
                ScrollToCaret();
                return true;
            }
            if (args.Key == UiKey::Right)
            {
                caret = control ? NextWord(caret)
                                : (caret < Text.Length() ? caret + 1 : caret);
                if (!shift) { anchor = caret; }
                ScrollToCaret();
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                caret = 0;
                if (!shift) { anchor = caret; }
                ScrollToCaret();
                return true;
            }
            if (args.Key == UiKey::End)
            {
                caret = Text.Length();
                if (!shift) { anchor = caret; }
                ScrollToCaret();
                return true;
            }

            bool changed = false;
            if (args.Key == UiKey::Backspace)
            {
                if (!IsReadOnly)
                {
                    if (HasSelection())
                    {
                        PushUndo();
                        DeleteSelection();
                        changed = true;
                    }
                    else if (control && caret > 0)
                    {
                        PushUndo();
                        const SizeType start = PreviousWord(caret);
                        String next;
                        next.Append(Text.View().SubView(0, start));
                        next.Append(Text.View().SubView(caret, Text.Length() - caret));
                        Text = std::move(next);
                        caret = start;
                        anchor = caret;
                        changed = true;
                    }
                    else if (caret > 0)
                    {
                        PushUndo();
                        String next;
                        next.Append(Text.View().SubView(0, caret - 1));
                        next.Append(Text.View().SubView(caret, Text.Length() - caret));
                        Text = std::move(next);
                        --caret;
                        anchor = caret;
                        changed = true;
                    }
                }
            }
            else if (args.Key == UiKey::Delete)
            {
                if (!IsReadOnly)
                {
                    if (HasSelection())
                    {
                        PushUndo();
                        DeleteSelection();
                        changed = true;
                    }
                    else if (control && caret < Text.Length())
                    {
                        PushUndo();
                        const SizeType end = NextWord(caret);
                        String next;
                        next.Append(Text.View().SubView(0, caret));
                        next.Append(Text.View().SubView(end, Text.Length() - end));
                        Text = std::move(next);
                        anchor = caret;
                        changed = true;
                    }
                    else if (caret < Text.Length())
                    {
                        PushUndo();
                        String next;
                        next.Append(Text.View().SubView(0, caret));
                        next.Append(Text.View().SubView(caret + 1, Text.Length() - caret - 1));
                        Text = std::move(next);
                        anchor = caret;
                        changed = true;
                    }
                }
            }
            else if (!IsReadOnly && args.Character >= 0x20 && args.Character <= 0x7E)
            {
                const SizeType selectionLength = SelectionLength();
                const SizeType baseLength = Text.Length() - selectionLength;
                if (MaxLength == 0 || baseLength < MaxLength)
                {
                    PushUndo();
                    const SizeType start = SelectionStart();
                    const SizeType end = SelectionEnd();
                    String next;
                    next.Append(Text.View().SubView(0, start));
                    next.Append(args.Character);
                    next.Append(Text.View().SubView(end, Text.Length() - end));
                    Text = std::move(next);
                    caret = start + 1;
                    anchor = caret;
                    changed = true;
                }
            }
            if (changed)
            {
                AfterEdit();
            }
            return true;
        }

        /// <summary>把进程内剪贴板内容插入到插入点（替换选区；遵守 MaxLength/IsReadOnly）。</summary>
        /// <returns>文本发生变化返回 true。</returns>
        bool PasteFromClipboard()
        {
            if (IsReadOnly || ClipboardText.IsEmpty()) { return false; }
            const SizeType selectionLength = SelectionLength();
            const SizeType baseLength = Text.Length() - selectionLength;
            SizeType available = ClipboardText.Length();
            if (MaxLength != 0)
            {
                if (baseLength >= MaxLength) { return false; }
                const SizeType room = MaxLength - baseLength;
                if (available > room) { available = room; }
            }
            const SizeType start = SelectionStart();
            const SizeType end = SelectionEnd();
            PushUndo();
            String next;
            next.Append(Text.View().SubView(0, start));
            next.Append(ClipboardText.View().SubView(0, available));
            next.Append(Text.View().SubView(end, Text.Length() - end));
            Text = std::move(next);
            caret = start + available;
            anchor = caret;
            AfterEdit();
            return true;
        }

        /// <summary>类型查询覆写。</summary>
        /// <returns>this。</returns>
        [[nodiscard]] TextBox* AsTextBox() noexcept override { return this; }

        /// <summary>渲染：占位提示 / 选区 / 文本 / 光标（焦点边框由基类绘制）。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 viewportWidth = ViewportWidth();
            const Int32 viewportHeight = finalRect.Height - Padding.Vertical();
            if (viewportWidth <= 0 || viewportHeight <= 0) { return; }
            ClampScrollOffset();
            const UiRect inner(finalRect.X + Padding.Left, finalRect.Y + Padding.Top,
                               viewportWidth, viewportHeight);
            context.PushClip(inner);
            const Int32 textX = TextStartX() - ScrollOffsetX;
            const Int32 textY = inner.Y;
            if (Text.IsEmpty())
            {
                if (!Placeholder.IsEmpty())
                {
                    Int32 placeholderX = textX;
                    if (TextAlignment != UiTextAlignment::Left)
                    {
                        const Int32 placeholderWidth =
                            GuiFontMetrics::MeasureWidth(Placeholder.View(), 1);
                        Int32 offset = (ViewportWidth() - placeholderWidth) / 2;
                        if (TextAlignment == UiTextAlignment::Right)
                        {
                            offset = ViewportWidth() - placeholderWidth;
                        }
                        placeholderX = inner.X + (offset > 0 ? offset : 0);
                    }
                    context.DrawText(Placeholder.View(), placeholderX, textY,
                                     PlaceholderColor);
                }
            }
            else
            {
                if (HasFocus && HasSelection())
                {
                    const Int32 selectionX = textX + GuiFontMetrics::MeasureWidth(
                                                          Text.View().SubView(0, SelectionStart()), 1);
                    const Int32 selectionWidth = GuiFontMetrics::MeasureWidth(
                                                     Text.View().SubView(SelectionStart(), SelectionLength()), 1);
                    context.FillRectangle(UiRect(selectionX, textY,
                                                 selectionWidth > 0 ? selectionWidth : 1,
                                                 GuiFontMetrics::GlyphHeight()),
                                          SelectionColor);
                }
                context.DrawText(Text.View(), textX, textY, Foreground);
            }
            if (HasFocus)
            {
                // 光标：caret 前文本宽度处一条 1 像素竖线（闪烁由上层驱动）
                const SizeType caretIndex = caret > Text.Length() ? Text.Length() : caret;
                const Int32 caretX = textX + GuiFontMetrics::MeasureWidth(
                                                  Text.View().SubView(0, caretIndex), 1);
                context.FillRectangle(UiRect(caretX, textY, 1, GuiFontMetrics::GlyphHeight()), Foreground);
            }
            context.PopClip();
        }

        /// <summary>按下左键：插入点定位到最近的字符边界（Shift 扩展选区）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>左键返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMousePressed(args);
            if (args.Button != UiMouseButton::Left) { return handled; }
            if (!IsEnabled) { return handled; }
            caret = IndexFromX(args.Position.X);
            if (!HasModifier(args.Modifiers, GuiModifierKeys::Shift)) { anchor = caret; }
            ScrollToCaret();
            mouseSelecting = true;
            return true;
        }

        /// <summary>拖拽选择：锚点固定，插入点跟随鼠标 X。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>正在拖拽返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            if (!mouseSelecting) { return handled; }
            caret = IndexFromX(args.Position.X);
            ScrollToCaret();
            return true;
        }

        /// <summary>释放左键结束拖拽选择。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>结束了一次拖拽返回 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseReleased(args);
            if (args.Button != UiMouseButton::Left || !mouseSelecting) { return handled; }
            mouseSelecting = false;
            return true;
        }

        /// <summary>当前插入符字符下标（便于测试与导航）。</summary>
        [[nodiscard]] SizeType GetCaretIndex() const noexcept { return caret; }

    private:
        void NotifyTextChanged()
        {
            if (TextChanged != nullptr) { TextChanged(*this); }
            (void)changedHandlers.Invoke(*this);
        }

        /// <summary>编辑后的公共收尾：钳制光标/锚点、失效测量并通知。</summary>
        void AfterEdit()
        {
            if (caret > Text.Length()) { caret = Text.Length(); }
            if (anchor > Text.Length()) { anchor = caret; }
            ScrollToCaret();
            InvalidateMeasure();
            NotifyTextChanged();
        }

        /// <summary>记录修改前的状态（IsUndoEnabled 关闭时跳过）。</summary>
        void PushUndo()
        {
            if (IsUndoEnabled) { history.Record(Text, caret); }
        }

        /// <summary>按优先级刷新边框：校验错误 &gt; 焦点 &gt; 常态灰。</summary>
        void RefreshBorder()
        {
            BorderBrush = HasValidationError ? ErrorBorder
                                            : (HasFocus ? FocusBorder
                                                        : Drawing::Color::FromArgb(0xFF707070u));
        }

        /// <summary>删除当前选区；无选区返回 false。</summary>
        bool DeleteSelection()
        {
            if (!HasSelection()) { return false; }
            const SizeType start = SelectionStart();
            const SizeType end = SelectionEnd();
            String next;
            next.Append(Text.View().SubView(0, start));
            next.Append(Text.View().SubView(end, Text.Length() - end));
            Text = std::move(next);
            caret = start;
            anchor = start;
            return true;
        }

        /// <summary>是否词字符（字母/数字/下划线；ASCII 语义）。</summary>
        [[nodiscard]] static bool IsWordChar(char value) noexcept
        {
            return (value >= '0' && value <= '9') || (value >= 'A' && value <= 'Z') ||
                   (value >= 'a' && value <= 'z') || value == '_';
        }

        /// <summary>插入点左侧的词边界（先跳过非词字符，再跳过词字符）。</summary>
        [[nodiscard]] SizeType PreviousWord(SizeType index) const noexcept
        {
            SizeType position = index > Text.Length() ? Text.Length() : index;
            while (position > 0 && !IsWordChar(Text[position - 1])) { --position; }
            while (position > 0 && IsWordChar(Text[position - 1])) { --position; }
            return position;
        }

        /// <summary>插入点右侧的词边界（先跳过词字符，再跳过非词字符）。</summary>
        [[nodiscard]] SizeType NextWord(SizeType index) const noexcept
        {
            SizeType position = index > Text.Length() ? Text.Length() : index;
            while (position < Text.Length() && IsWordChar(Text[position])) { ++position; }
            while (position < Text.Length() && !IsWordChar(Text[position])) { ++position; }
            return position;
        }

        /// <summary>把表面 X 坐标映射到最近的字符边界下标。</summary>
        [[nodiscard]] SizeType IndexFromX(Int32 x) const
        {
            const Int32 textX = TextStartX() - ScrollOffsetX;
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

        SizeType caret = 0;
        SizeType anchor = 0;
        bool mouseSelecting = false;
        TextEditHistory history;
        DelegateList<void(TextBox&)> changedHandlers;
    };

    // ========================================================================
    //  UiSurface —— 根 + 帧缓冲 + 输入路由
    // ========================================================================

    /// <summary>UI 表面：根元素 + 帧缓冲；负责布局驱动、渲染与输入路由。</summary>
    class UiSurface final
    {
    public:
        /// <summary>提供 <c>UiSurface</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="width">逻辑宽。</param>
        /// <param name="height">逻辑高。</param>
        /// <param name="dpiScale">设备像素缩放（1 = 96 DPI，2 = 200%）。</param>
        UiSurface(Int32 width, Int32 height, Float32 dpiScale = 1.0f)
            : frame(PhysicalSize(width, dpiScale), PhysicalSize(height, dpiScale),
                    0xFF202020u)
            , logicalWidth(width > 0 ? width : 1)
            , logicalHeight(height > 0 ? height : 1)
            , deviceScale(dpiScale > 0.0f ? dpiScale : 1.0f)
        {
        }

        /// <summary>析构：把自己的字体从全局度量里摘掉，避免留下悬垂指针。</summary>
        ~UiSurface()
        {
            if (GuiFontMetrics::Face() == fontFace)
            {
                GuiFontMetrics::SetFace(nullptr);
            }
        }

        // ---- 拖放宿主（对应 WPF DragDrop.DoDragDrop 的宿主侧） -----------------

        /// <summary>开始一次拖拽（按下后调用；移动超过阈值才真正进入拖拽态）。</summary>
        /// <param name="data">数据，文本为空时拒绝。</param>
        /// <param name="allowed">源允许的效果。</param>
        /// <param name="source">源元素（可为空）。</param>
        /// <returns>接受返回 true。</returns>
        bool StartDrag(const GuiDragData& data, DragDropEffects allowed,
                       UiElement* source = nullptr)
        {
            if (!data.IsValid() || allowed == DragDropEffects::None) { return false; }
            dragState.Data = data;
            dragState.Allowed = allowed;
            dragState.Source = source;
            dragState.Target = nullptr;
            dragState.Origin = lastPointer;
            dragState.Position = lastPointer;
            dragState.Pending = true;
            dragState.Active = false;
            return true;
        }

        /// <summary>是否正在拖拽（已越过阈值）。</summary>
        [[nodiscard]] bool IsDragging() const noexcept { return dragState.Active; }

        /// <summary>是否有未完成的拖拽（含尚未越过阈值的待定状态）。</summary>
        [[nodiscard]] bool IsDragPending() const noexcept
        {
            return dragState.Pending || dragState.Active;
        }

        /// <summary>当前拖拽数据。</summary>
        [[nodiscard]] const GuiDragData& DragData() const noexcept { return dragState.Data; }

        /// <summary>取消拖拽（不触发 Drop）。</summary>
        void CancelDrag() { CompleteDrag(dragState.Position, true); }

        /// <summary>拖拽越过阈值开始时的回调。</summary>
        std::function<void(const GuiDragEventArgs&)> DragStarted;
        /// <summary>拖拽结束（放下或取消）时的回调；Effect 为 None 表示未接受。</summary>
        std::function<void(const GuiDragEventArgs&)> DragCompleted;
        /// <summary>是否绘制跟随鼠标的拖拽提示。</summary>
        bool DragAdornerEnabled = true;
        /// <summary>进入拖拽态所需的移动距离（像素）。</summary>
        Int32 DragThreshold = 4;

        /// <summary>设置根元素（接管所有权）；同时清理指向旧树的焦点/捕获/悬停状态。</summary>
        /// <param name="rootElement">根元素。</param>
        void SetRoot(UiElement* rootElement)
        {
            if (focusedElement != nullptr)
            {
                focusedElement->IsKeyboardFocused = false;
                focusedElement->OnFocusChanged(false);
            }
            focusedElement = nullptr;
            capturedElement = nullptr;
            mouseOverElement = nullptr;
            root.Reset(rootElement);
            layoutDirty = true;
        }

        /// <summary>根元素。</summary>
        /// <returns>根元素指针。</returns>
        [[nodiscard]] UiElement* GetRoot() const noexcept { return root.Get(); }

        /// <summary>调整表面尺寸（触发重排）。</summary>
        /// <param name="width">逻辑宽。</param>
        /// <param name="height">逻辑高。</param>
        void Resize(Int32 width, Int32 height)
        {
            logicalWidth = width > 0 ? width : 1;
            logicalHeight = height > 0 ? height : 1;
            frame.Create(PhysicalSize(logicalWidth, deviceScale),
                         PhysicalSize(logicalHeight, deviceScale),
                         0xFF202020u);
            layoutDirty = true;
        }

        /// <summary>设置设备像素缩放（High DPI）；逻辑尺寸不变，帧缓冲重建。</summary>
        /// <param name="scale">缩放倍数；≤0 按 1 处理。</param>
        void SetDpiScale(Float32 scale)
        {
            const Float32 next = scale > 0.0f ? scale : 1.0f;
            if (next == deviceScale) { return; }
            deviceScale = next;
            frame.Create(PhysicalSize(logicalWidth, deviceScale),
                         PhysicalSize(logicalHeight, deviceScale),
                         0xFF202020u);
            layoutDirty = true;
        }

        /// <summary>当前设备像素缩放。</summary>
        [[nodiscard]] Float32 DpiScale() const noexcept { return deviceScale; }
        /// <summary>逻辑宽度（布局单位）。</summary>
        [[nodiscard]] Int32 LogicalWidth() const noexcept { return logicalWidth; }
        /// <summary>逻辑高度（布局单位）。</summary>
        [[nodiscard]] Int32 LogicalHeight() const noexcept { return logicalHeight; }
        /// <summary>推进动画时钟（由宿主按帧率调用；推进后通常紧接 Render）。</summary>
        /// <param name="nowMs">单调毫秒。</param>
        void Tick(Int64 nowMs)
        {
            UiSurface* previousActive = activeSurface;
            activeSurface = this;
            if (root != nullptr) { root->TickTree(nowMs); }
            activeSurface = previousActive;
        }

        /// <summary>渲染出帧（布局脏时先跑 Measure/Arrange）。</summary>
        void Render()
        {
            // 局部重绘且没有脏区：整帧直接复用上一帧
            if (partialRendering && !needsFullRedraw && dirtyRegions.IsEmpty()) { return; }
            // 布局里的文本测量必须和这里的绘制用同一套度量
            GuiFontMetrics::SetFace(fontFace);
            // 跨 Grid 共享列宽：正式布局前采一次各组的期望尺寸
            Grid::BeginSharedSizePass();
            if (root != nullptr) { root->CollectSharedSizesTree(); }
            // 子元素 InvalidateMeasure 会把脏标记冒泡到根，但 Surface 不是父链节点，
            // 所以这里同时检查根的脏标记，否则首次 Render 后再改布局不会重排。
            if (root != nullptr && (layoutDirty || root->IsLayoutDirty()))
            {
                const UiSize available(logicalWidth, logicalHeight);
                root->Measure(available);
                root->Arrange(UiRect(0, 0, available.Width, available.Height));
                layoutDirty = false;
                needsFullRedraw = true;   // 布局变了，整帧重画
            }
            // 背景：硬件后端走同一条原语通道，软件后端保持原来的直写像素
            RenderContext context(frame, deviceFontFace != nullptr ? deviceFontFace : fontFace,
                                  renderBackend);
            context.SetDeviceScale(deviceScale);
            context.SetLogicalFontFace(fontFace);
            const bool fullFrame = !partialRendering || needsFullRedraw ||
                                   dirtyRegions.IsEmpty();
            if (!fullFrame && dirtyRegions.IsEmpty())
            {
                needsFullRedraw = false;
                return;
            }
            UiSurface* previousActive = activeSurface;
            activeSurface = this;

            // 清屏：整帧或逐个脏区（软件直写；后端走同一条 FillRectangle）
            const auto clearRegion = [&](const UiRect& region)
            {
                if (renderBackend != nullptr)
                {
                    context.FillRectangle(region, Drawing::Color::FromArgb(0xFF202020u));
                    return;
                }
                const Int32 x0 = static_cast<Int32>(std::round(region.X * deviceScale));
                const Int32 x1 = static_cast<Int32>(std::round(
                    (region.X + region.Width) * deviceScale));
                const Int32 y0 = static_cast<Int32>(std::round(region.Y * deviceScale));
                const Int32 y1 = static_cast<Int32>(std::round(
                    (region.Y + region.Height) * deviceScale));
                for (Int32 y = y0; y < y1 && y < static_cast<Int32>(frame.Height()); ++y)
                {
                    UInt32* row = frame.Row(static_cast<SizeType>(y));
                    std::fill(row + (x0 < 0 ? 0 : x0),
                              row + (x1 > 0 ? x1 : 0), 0xFF202020u);
                }
            };

            if (fullFrame)
            {
                const UiRect whole(0, 0, logicalWidth, logicalHeight);
                clearRegion(whole);
                context.PushClip(whole);
                if (root != nullptr) { root->RenderSelfAndChildren(context); }
                if (dragState.Active && DragAdornerEnabled) { DrawDragAdorner(context); }
                context.PopClip();
            }
            else
            {
                for (SizeType i = 0; i < dirtyRegions.Count(); ++i)
                {
                    const UiRect region = dirtyRegions[i].Intersect(
                        UiRect(0, 0, logicalWidth, logicalHeight));
                    if (region.IsEmpty()) { continue; }
                    clearRegion(region);
                    context.PushClip(region);
                    if (root != nullptr) { root->RenderSelfAndChildren(context); }
                    if (dragState.Active && DragAdornerEnabled) { DrawDragAdorner(context); }
                    context.PopClip();
                }
            }
            lastTextDraws = context.TextDrawCount();
            activeSurface = previousActive;
            dirtyRegions.Clear();
            needsFullRedraw = false;
        }

        /// <summary>设置外部字体源；nullptr 回到内嵌 5x7 点阵。</summary>
        /// <param name="face">逻辑字体（布局度量用）。</param>
        /// <param name="deviceFace">设备字体（High DPI 绘制用）；为空时沿用 face。</param>
        /// <remarks>
        /// 同时同步给 GuiTextMetrics：控件的 Measure 与绘制必须用同一套度量，
        /// 否则系统字体会量出点阵字体的宽度（文字溢出、居中偏、插入点错位）。
        /// 高 DPI 下应传入按 96×DpiScale 加载的 deviceFace，让字形以设备分辨率栅格化。
        /// </remarks>
        void SetFontFace(const IGuiFontFace* face,
                         const IGuiFontFace* deviceFace = nullptr) noexcept
        {
            fontFace = face;
            // 没显式给设备字体时自动派生：96×DpiScale 的同一字体。
            // 否则 2x 帧缓冲上会用 96 DPI 的字形（等于半尺寸、低分辨率），
            // 这正是 High DPI 截图里「文字发糊」的根因。
            if (deviceFace != nullptr)
            {
                deviceFontFace = deviceFace;
            }
            else if (face != nullptr && deviceScale > 1.0f)
            {
                deviceFontFace = face->AtDpi(96.0f * deviceScale);
            }
            else
            {
                deviceFontFace = nullptr;
            }
            GuiFontMetrics::SetFace(face);
        }

        /// <summary>设置设备像素缩放并重建设备字体。</summary>
        /// <param name="scale">设备像素缩放（1 = 96 DPI）。</param>
        void SetDeviceScale(Float32 scale) noexcept
        {
            const Float32 safe = scale > 0.0f ? scale : 1.0f;
            if (safe == deviceScale) { return; }
            deviceScale = safe;
            SetFontFace(fontFace, nullptr);
            layoutDirty = true;
        }

        /// <summary>当前设备像素缩放。</summary>
        [[nodiscard]] Float32 DeviceScale() const noexcept { return deviceScale; }

        /// <summary>设置绘制后端；nullptr 回到软件像素缓冲。</summary>
        /// <param name="value">后端（生命周期必须长于本次 Render）。</param>
        void SetBackend(IGuiRenderBackend* value) noexcept { renderBackend = value; }

        /// <summary>当前绘制后端。</summary>
        [[nodiscard]] IGuiRenderBackend* Backend() const noexcept { return renderBackend; }

        /// <summary>取帧缓冲。</summary>
        /// <returns>帧缓冲引用。</returns>
        [[nodiscard]] Imaging::Image<UInt32>& Frame() noexcept { return frame; }

        /// <summary>上一帧的文本绘制次数（性能观测/回归用）。</summary>
        [[nodiscard]] UInt64 LastTextDraws() const noexcept { return lastTextDraws; }

        /// <summary>开启/关闭局部重绘（默认关闭，行为与旧版全量重绘一致）。</summary>
        /// <param name="enabled">true 时只重画脏矩形。</param>
        void SetPartialRendering(bool enabled)
        {
            partialRendering = enabled;
            needsFullRedraw = true;
            dirtyRegions.Clear();
        }

        /// <summary>局部重绘是否启用。</summary>
        [[nodiscard]] bool PartialRendering() const noexcept { return partialRendering; }

        /// <summary>脏矩形最大个数（超过后合并；默认 8）。</summary>
        Int32 MaxDirtyRegions = 8;

        /// <summary>当前脏矩形个数（测试/观测用）。</summary>
        [[nodiscard]] SizeType DirtyRegionCount() const noexcept
        {
            return dirtyRegions.Count();
        }

        /// <summary>标记一块逻辑区域为脏；与相交/相邻区域合并，超限时收敛。</summary>
        /// <param name="rect">脏矩形。</param>
        void Invalidate(const UiRect& rect)
        {
            UiRect clipped = rect.Intersect(UiRect(0, 0, logicalWidth, logicalHeight));
            if (clipped.Width <= 0 || clipped.Height <= 0) { return; }
            // 与已有脏区相交或间距 ≤ 4 像素时直接合并
            bool merged = true;
            while (merged)
            {
                merged = false;
                for (SizeType i = 0; i < dirtyRegions.Count(); ++i)
                {
                    const UiRect& region = dirtyRegions[i];
                    const UiRect grown(region.X - 4, region.Y - 4,
                                       region.Width + 8, region.Height + 8);
                    if (!grown.Intersect(clipped).IsEmpty())
                    {
                        clipped = region.Union(clipped);
                        dirtyRegions.RemoveAt(static_cast<Int32>(i));
                        merged = true;
                        break;
                    }
                }
            }
            dirtyRegions.PushBack(clipped);
            const Int32 limit = MaxDirtyRegions < 1 ? 1 : MaxDirtyRegions;
            if (dirtyRegions.Count() <= static_cast<SizeType>(limit)) { return; }
            // 超限：合并为所有脏区的包围盒；覆盖过半屏幕不如整帧重画
            UiRect bounds = dirtyRegions[0];
            for (SizeType i = 1; i < dirtyRegions.Count(); ++i)
            {
                bounds = bounds.Union(dirtyRegions[i]);
            }
            dirtyRegions.Clear();
            dirtyRegions.PushBack(bounds);
            const Int64 screen = static_cast<Int64>(logicalWidth) * logicalHeight;
            const Int64 covered = static_cast<Int64>(bounds.Width) * bounds.Height;
            if (screen > 0 && covered * 2 >= screen) { needsFullRedraw = true; }
        }

        /// <summary>整帧失效（下一帧全量重画）。</summary>
        void InvalidateAll()
        {
            needsFullRedraw = true;
            dirtyRegions.Clear();
        }

        /// <summary>当前正在 Tick/Render 的表面（元素 InvalidateVisual 用）。</summary>
        static UiSurface* Active() noexcept { return activeSurface; }

        /// <summary>鼠标移动。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <returns>是否被 UI 处理。</returns>
        bool HandleMouseMove(Int32 x, Int32 y)
        {
            MouseMoveEventArgs args{UiPoint(x, y)};
            args.Modifiers = inputModifiers;
            lastPointer = args.Position;
            if (dragState.Pending || dragState.Active)
            {
                UpdateDrag(args.Position);
                return true;
            }
            UiElement* target = ResolveMoveTarget(args.Position);
            UpdateMouseOver(target);
            if (target == nullptr)
            {
                return false;
            }
            return BubbleMove(target, args);
        }

        /// <summary>鼠标滚轮：路由到命中最深元素并沿父链冒泡。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <param name="delta">滚轮增量（正 = 向上）。</param>
        /// <returns>是否被 UI 处理。</returns>
        bool HandleMouseWheel(Int32 x, Int32 y, Int32 delta)
        {
            if (delta == 0) { return false; }
            MouseWheelEventArgs args{UiPoint(x, y), delta};
            args.Modifiers = inputModifiers;
            lastPointer = args.Position;
            UiElement* target = ResolveMoveTarget(args.Position);
            if (target == nullptr) { return false; }
            return BubbleWheel(target, args);
        }

        /// <summary>鼠标按下（并设置捕获）。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <param name="button">按键。</param>
        /// <returns>是否被 UI 处理。</returns>
        bool HandleMousePressed(Int32 x, Int32 y, UiMouseButton button)
        {
            MouseButtonEventArgs args{UiPoint(x, y), button};
            args.Modifiers = inputModifiers;
            lastPointer = args.Position;
            if (dragState.Active || dragState.Pending)
            {
                CompleteDrag(args.Position, true);
            }
            UiElement* target = (root != nullptr) ? root->HitTest(args.Position) : nullptr;
            if (target == nullptr)
            {
                return false;
            }
            capturedElement = target;
            // 点击可聚焦控件时转移焦点（库禁用 RTTI，用虚查询代替 dynamic_cast）
            if (target->AsTextBox() != nullptr || target->IsFocusable())
            {
                FocusElement(target);
            }
            return BubblePressed(target, args);
        }

        /// <summary>鼠标释放（发给捕获元素并冒泡）。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <param name="button">按键。</param>
        /// <returns>是否被 UI 处理。</returns>
        bool HandleMouseReleased(Int32 x, Int32 y, UiMouseButton button)
        {
            MouseButtonEventArgs args{UiPoint(x, y), button};
            args.Modifiers = inputModifiers;
            lastPointer = args.Position;
            if (dragState.Active || dragState.Pending)
            {
                CompleteDrag(args.Position, false);
                return true;
            }
            UiElement* target = capturedElement;
            if (target == nullptr)
            {
                target = (root != nullptr) ? root->HitTest(args.Position) : nullptr;
            }
            capturedElement = nullptr;
            if (target == nullptr)
            {
                return false;
            }
            return BubbleReleased(target, args);
        }

        /// <summary>键盘（发给焦点元素并冒泡）。</summary>
        /// <param name="key">键位。</param>
        /// <param name="character">字符。</param>
        /// <returns>是否被 UI 处理。</returns>
        bool HandleKey(UiKey key, char character)
        {
            if (key == UiKey::Escape && (dragState.Active || dragState.Pending))
            {
                CancelDrag();
                return true;
            }
            // 命令快捷键优先于控件按键：Ctrl+S 不该先被 TextBox 吃掉
            if (inputBindings.TryInvoke(key, inputModifiers))
            {
                return true;
            }
            // Tab / Shift+Tab：在可聚焦元素间循环移动焦点（WPF 的键盘导航）。
            // Ctrl+Tab 留给控件（如 TabControl 的翻页），不参与焦点遍历。
            if (key == UiKey::Tab && !HasModifier(inputModifiers, GuiModifierKeys::Control))
            {
                const bool reverse = HasModifier(inputModifiers, GuiModifierKeys::Shift);
                if (MoveFocus(reverse))
                {
                    return true;
                }
            }
            // Alt+字符：键盘助记符（AccessKey），优先级低于命令快捷键。
            if (HasModifier(inputModifiers, GuiModifierKeys::Alt) && character > ' ')
            {
                char accessKey = character;
                if (accessKey >= 'A' && accessKey <= 'Z')
                {
                    accessKey = static_cast<char>(accessKey - 'A' + 'a');
                }
                UiElement* target = (root != nullptr)
                                        ? FindAccessKey(root.Get(), accessKey, true)
                                        : nullptr;
                if (target != nullptr && target->OnAccessKey())
                {
                    return true;
                }
            }
            KeyEventArgs args{key, character};
            args.Modifiers = inputModifiers;
            if (focusedElement == nullptr)
            {
                return false;
            }
            return BubbleKey(focusedElement, args);
        }

        /// <summary>设置当前修饰键状态（Win32 宿主在按键前调用）。</summary>
        /// <param name="modifiers">Ctrl/Shift/Alt 组合。</param>
        void SetInputModifiers(GuiModifierKeys modifiers) noexcept { inputModifiers = modifiers; }

        /// <summary>当前修饰键状态。</summary>
        [[nodiscard]] GuiModifierKeys InputModifiers() const noexcept { return inputModifiers; }

        /// <summary>输入绑定集合（对应 UIElement.InputBindings）。</summary>
        [[nodiscard]] GuiInputBindingCollection& InputBindings() noexcept { return inputBindings; }

        /// <summary>追加一条快捷键绑定。</summary>
        /// <param name="gesture">手势。</param>
        /// <param name="command">命令。</param>
        void AddInputBinding(const KeyGesture& gesture, GuiCommand* command)
        {
            inputBindings.Add(gesture, command);
        }

        /// <summary>当前焦点元素。</summary>
        /// <returns>焦点元素；无焦点返回 nullptr。</returns>
        [[nodiscard]] UiElement* GetFocusedElement() const noexcept { return focusedElement; }

        /// <summary>把键盘焦点移到指定元素（对应 WPF 的 Keyboard.Focus；nullptr 清除焦点）。</summary>
        /// <param name="element">目标元素；必须已在树中。</param>
        void SetFocusedElement(UiElement* element) { FocusElement(element); }

    private:
        /// <summary>切换焦点：旧元素失焦、新元素获焦（TextBox 同步插入点边框）。</summary>
        /// <param name="target">新焦点元素（可为空）。</param>
        void FocusElement(UiElement* target)
        {
            if (focusedElement == target) { return; }
            if (focusedElement != nullptr)
            {
                focusedElement->IsKeyboardFocused = false;
                TextBox* previousBox = static_cast<TextBox*>(focusedElement->AsTextBox());
                if (previousBox != nullptr) { previousBox->SetFocus(false); }
                focusedElement->OnFocusChanged(false);
            }
            focusedElement = target;
            if (target != nullptr)
            {
                target->IsKeyboardFocused = true;
                TextBox* box = static_cast<TextBox*>(target->AsTextBox());
                if (box != nullptr) { box->SetFocus(true); }
                target->OnFocusChanged(true);
            }
        }

        /// <summary>收集 Tab 焦点顺序（深度优先、先序；跳过不可见/禁用/IsTabStop=false）。</summary>
        /// <param name="element">当前元素。</param>
        /// <param name="ancestorVisible">祖先是否全部可见。</param>
        /// <param name="stops">输出列表。</param>
        static void CollectTabStops(UiElement* element, bool ancestorVisible,
                                    Collections::List<UiElement*>& stops)
        {
            if (element == nullptr || element->Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            const bool visible =
                ancestorVisible && element->Visibility == UiVisibility::Visible;
            if (visible && element->IsEnabled && element->IsTabStop &&
                (element->IsFocusable() || element->AsTextBox() != nullptr))
            {
                stops.PushBack(element);
            }
            for (SizeType index = 0; index < element->ChildCount(); ++index)
            {
                CollectTabStops(element->GetChildAt(index), visible, stops);
            }
        }

        /// <summary>按深度优先查找持有指定助记符的可见且启用元素。</summary>
        /// <param name="element">当前元素。</param>
        /// <param name="key">小写助记符。</param>
        /// <param name="ancestorsUsable">祖先是否都可见且启用。</param>
        /// <returns>命中元素；未找到返回 nullptr。</returns>
        static UiElement* FindAccessKey(UiElement* element, char key,
                                        bool ancestorsUsable)
        {
            if (element == nullptr || element->Visibility == UiVisibility::Collapsed)
            {
                return nullptr;
            }
            const bool usable = ancestorsUsable &&
                                element->Visibility == UiVisibility::Visible &&
                                element->IsEnabled;
            if (usable && element->AccessKey == key)
            {
                return element;
            }
            for (SizeType index = 0; index < element->ChildCount(); ++index)
            {
                UiElement* found = FindAccessKey(element->GetChildAt(index), key, usable);
                if (found != nullptr) { return found; }
            }
            return nullptr;
        }

        /// <summary>按 Tab 顺序移动焦点（循环）。</summary>
        /// <param name="reverse">true = Shift+Tab 反向。</param>
        /// <returns>找到可聚焦元素并移动时 true。</returns>
        bool MoveFocus(bool reverse)
        {
            if (root == nullptr) { return false; }
            Collections::List<UiElement*> stops;
            CollectTabStops(root.Get(), true, stops);
            if (stops.IsEmpty()) { return false; }
            SizeType target = reverse ? stops.Count() - 1 : 0;
            for (SizeType index = 0; index < stops.Count(); ++index)
            {
                if (stops[index] != focusedElement) { continue; }
                if (reverse)
                {
                    target = (index == 0) ? stops.Count() - 1 : index - 1;
                }
                else
                {
                    target = (index + 1) % stops.Count();
                }
                break;
            }
            FocusElement(stops[target]);
            return true;
        }

        /// <summary>维护 IsMouseOver 链：旧链复位、新链（含祖先）置位。</summary>
        /// <param name="target">新的命中元素（可为空）。</param>
        void UpdateMouseOver(UiElement* target) noexcept
        {
            if (mouseOverElement == target) { return; }
            for (UiElement* element = mouseOverElement; element != nullptr;
                 element = element->GetParent())
            {
                element->IsMouseOver = false;
            }
            mouseOverElement = target;
            for (UiElement* element = target; element != nullptr; element = element->GetParent())
            {
                element->IsMouseOver = true;
            }
        }

        // ---- 拖放内部状态机 ---------------------------------------------------

        /// <summary>一次拖拽的状态。</summary>
        struct DragState
        {
            /// <summary>字段 <c>Data</c>：保存所属类型的状态。</summary>
            GuiDragData Data;
            /// <summary>字段 <c>Allowed</c>：保存所属类型的状态。</summary>
            DragDropEffects Allowed = DragDropEffects::None;
            /// <summary>字段 <c>Source</c>：保存所属类型的状态。</summary>
            UiElement* Source = nullptr;
            /// <summary>字段 <c>Target</c>：保存所属类型的状态。</summary>
            UiElement* Target = nullptr;
            /// <summary>字段 <c>Origin</c>：保存所属类型的状态。</summary>
            UiPoint Origin;
            /// <summary>字段 <c>Position</c>：保存所属类型的状态。</summary>
            UiPoint Position;
            /// <summary>字段 <c>Pending</c>：保存所属类型的状态。</summary>
            bool Pending = false;
            /// <summary>字段 <c>Active</c>：保存所属类型的状态。</summary>
            bool Active = false;
        };

        /// <summary>按坐标找最近的、允许放置的祖先。</summary>
        /// <param name="position">表面坐标。</param>
        /// <returns>目标元素；没有则 nullptr。</returns>
        UiElement* FindDropTarget(const UiPoint& position)
        {
            UiElement* hit = root != nullptr ? root->HitTest(position) : nullptr;
            for (UiElement* element = hit; element != nullptr; element = element->GetParent())
            {
                if (element->AllowDrop) { return element; }
            }
            return nullptr;
        }

        /// <summary>更新拖拽位置：过阈值、切换目标、派发 Over。</summary>
        /// <param name="position">当前坐标。</param>
        void UpdateDrag(const UiPoint& position)
        {
            if (dragState.Pending)
            {
                const Int32 dx = position.X - dragState.Origin.X;
                const Int32 dy = position.Y - dragState.Origin.Y;
                if (dx * dx + dy * dy < DragThreshold * DragThreshold) { return; }
                dragState.Pending = false;
                dragState.Active = true;
                if (DragStarted)
                {
                    GuiDragEventArgs started{position, &dragState.Data, dragState.Allowed,
                                             dragState.Allowed};
                    DragStarted(started);
                }
            }

            dragState.Position = position;
            UiElement* target = FindDropTarget(position);
            if (target != dragState.Target)
            {
                if (dragState.Target != nullptr) { dragState.Target->OnDragLeave(); }
                dragState.Target = nullptr;
                if (target != nullptr)
                {
                    GuiDragEventArgs args{position, &dragState.Data, dragState.Allowed,
                                          dragState.Allowed};
                    if (target->OnDragEnter(args)) { dragState.Target = target; }
                }
            }
            if (dragState.Target != nullptr)
            {
                GuiDragEventArgs args{position, &dragState.Data, dragState.Allowed,
                                      dragState.Allowed};
                dragState.Target->OnDragOver(args);
            }
        }

        /// <summary>结束拖拽：放下或取消。</summary>
        /// <param name="position">结束坐标。</param>
        /// <param name="cancelled">是否取消。</param>
        void CompleteDrag(const UiPoint& position, bool cancelled)
        {
            const bool wasActive = dragState.Active;
            UiElement* target = dragState.Target;
            GuiDragEventArgs args{position, &dragState.Data, dragState.Allowed,
                                  DragDropEffects::None};
            if (target != nullptr) { target->OnDragLeave(); }
            if (!cancelled && wasActive && target != nullptr)
            {
                args.Effect = target->OnDrop(args);
            }
            dragState.Pending = false;
            dragState.Active = false;
            dragState.Target = nullptr;
            dragState.Source = nullptr;
            dragState.Data = GuiDragData();
            dragState.Allowed = DragDropEffects::None;
            if (wasActive && DragCompleted) { DragCompleted(args); }
        }

        /// <summary>在光标旁绘制拖拽提示（文本令牌）。</summary>
        /// <param name="context">绘制上下文。</param>
        void DrawDragAdorner(RenderContext& context)
        {
            const String& text = dragState.Data.Text;
            if (text.IsEmpty()) { return; }
            Int32 width = GuiFontMetrics::MeasureWidth(text.View()) + 16;
            if (width > 200) { width = 200; }
            if (width < 40) { width = 40; }
            const Int32 height = 22;
            const UiRect rect(dragState.Position.X + 12, dragState.Position.Y + 12, width, height);
            context.FillRoundedRectangle(rect, Drawing::Color::FromArgb(0xE6202020u), 4);
            context.DrawRoundedRectangleOutline(rect, Drawing::Color::FromArgb(0xFF4F8CFFu), 4, 1);
            String visible = text;
            while (!visible.IsEmpty() && GuiFontMetrics::MeasureWidth(visible.View()) > width - 12)
            {
                visible.Resize(visible.Length() - 1);
            }
            context.DrawText(visible.View(), rect.X + 6, rect.Y + (height - GuiFontMetrics::GlyphHeight()) / 2,
                             Drawing::Color::FromArgb(0xFFF0F0F0u));
        }

        /// <summary>移动事件目标：优先捕获，其次命中。</summary>
        /// <param name="position">位置。</param>
        /// <returns>目标元素。</returns>
        [[nodiscard]] UiElement* ResolveMoveTarget(const UiPoint& position)
        {
            if (capturedElement != nullptr)
            {
                return capturedElement;
            }
            return (root != nullptr) ? root->HitTest(position) : nullptr;
        }

        /// <summary>沿父链冒泡移动事件。</summary>
        /// <param name="target">起始元素。</param>
        /// <param name="args">参数。</param>
        /// <returns>是否处理。</returns>
        bool BubbleMove(UiElement* target, const MouseMoveEventArgs& args)
        {
            UiElement* current = target;
            while (current != nullptr)
            {
                if (current->OnMouseMove(args))
                {
                    return true;
                }
                current = current->GetParent();
            }
            return false;
        }

        /// <summary>沿父链冒泡滚轮事件。</summary>
        /// <param name="target">起始元素。</param>
        /// <param name="args">参数。</param>
        /// <returns>是否处理。</returns>
        bool BubbleWheel(UiElement* target, const MouseWheelEventArgs& args)
        {
            UiElement* current = target;
            while (current != nullptr)
            {
                if (current->OnMouseWheel(args))
                {
                    return true;
                }
                current = current->GetParent();
            }
            return false;
        }

        /// <summary>沿父链冒泡按下事件。</summary>
        /// <param name="target">起始元素。</param>
        /// <param name="args">参数。</param>
        /// <returns>是否处理。</returns>
        bool BubblePressed(UiElement* target, const MouseButtonEventArgs& args)
        {
            UiElement* current = target;
            while (current != nullptr)
            {
                if (current->OnMousePressed(args))
                {
                    return true;
                }
                current = current->GetParent();
            }
            return false;
        }

        /// <summary>沿父链冒泡释放事件。</summary>
        /// <param name="target">起始元素。</param>
        /// <param name="args">参数。</param>
        /// <returns>是否处理。</returns>
        bool BubbleReleased(UiElement* target, const MouseButtonEventArgs& args)
        {
            UiElement* current = target;
            while (current != nullptr)
            {
                if (current->OnMouseReleased(args))
                {
                    return true;
                }
                current = current->GetParent();
            }
            return false;
        }

        /// <summary>沿父链冒泡键盘事件。</summary>
        /// <param name="target">起始元素。</param>
        /// <param name="args">参数。</param>
        /// <returns>是否处理。</returns>
        bool BubbleKey(UiElement* target, const KeyEventArgs& args)
        {
            UiElement* current = target;
            while (current != nullptr)
            {
                if (current->OnKeyPressed(args))
                {
                    return true;
                }
                current = current->GetParent();
            }
            return false;
        }

        /// <summary>保存 <c>root</c> 的状态；类型与取值范围见声明。</summary>
        Memory::UniquePointer<UiElement> root;
        /// <summary>逻辑尺寸 × DPI 缩放 → 设备像素尺寸。</summary>
        [[nodiscard]] static SizeType PhysicalSize(Int32 logical, Float32 scale) noexcept
        {
            const Float32 value = static_cast<Float32>(logical > 0 ? logical : 1)
                                  * (scale > 0.0f ? scale : 1.0f);
            const Int32 rounded = static_cast<Int32>(value + 0.5f);
            return static_cast<SizeType>(rounded > 0 ? rounded : 1);
        }

        /// <summary>保存 <c>frame</c> 的状态；类型与取值范围见声明。</summary>
        Imaging::Image<UInt32> frame;
        /// <summary>上一帧文本绘制次数（性能观测）。</summary>
        UInt64 lastTextDraws = 0;
        /// <summary>是否启用局部重绘。</summary>
        bool partialRendering = false;
        /// <summary>下一帧必须全量重画。</summary>
        bool needsFullRedraw = true;
        /// <summary>待重画的逻辑脏区集合（已按相交/相邻合并）。</summary>
        Collections::List<UiRect> dirtyRegions;
        /// <summary>当前活动的表面（元素 InvalidateVisual 用）。</summary>
        static inline UiSurface* activeSurface = nullptr;
        /// <summary>逻辑字体（布局度量）。</summary>
        const IGuiFontFace* fontFace = nullptr;
        /// <summary>设备字体（High DPI 绘制；为空时沿用逻辑字体）。</summary>
        const IGuiFontFace* deviceFontFace = nullptr;
        /// <summary>逻辑宽度。</summary>
        Int32 logicalWidth = 1;
        /// <summary>逻辑高度。</summary>
        Int32 logicalHeight = 1;
        /// <summary>设备像素缩放。</summary>
        Float32 deviceScale = 1.0f;
        IGuiRenderBackend* renderBackend = nullptr;
        GuiModifierKeys inputModifiers = GuiModifierKeys::None;
        GuiInputBindingCollection inputBindings;
        UiElement* mouseOverElement = nullptr;
        DragState dragState;
        UiPoint lastPointer;
        /// <summary>保存 <c>capturedElement</c> 的状态；类型与取值范围见声明。</summary>
        UiElement* capturedElement = nullptr;
        /// <summary>保存 <c>focusedElement</c> 的状态；类型与取值范围见声明。</summary>
        UiElement* focusedElement = nullptr;
        /// <summary>保存 <c>layoutDirty</c> 的状态；类型与取值范围见声明。</summary>
        bool layoutDirty = true;
    };

    /// <summary>标记元素视觉脏（局部重绘开启时只重画该元素矩形）。</summary>
    inline void UiElement::InvalidateVisual()
    {
        if (UiSurface* surface = UiSurface::Active())
        {
            surface->Invalidate(finalRect);
        }
    }
}  // namespace ASL::Gui

// 控件扩充依赖本文件的 UiElement/Panel/…，必须在其后、**命名空间外**包含。
// 反面教材：曾经写在 namespace ASL::Gui 内部，导致 GuiControls.h 间接引入的
// 公共头（Serialization/Json、Collections、Memory）全部展开到 ASL::Gui 里，
// 形成 ASL::Gui::ASL::Memory 这种错误嵌套——只要用户先包含 Gui.h（而不是
// 先包含 ASL.h）就会编译失败，属于包含顺序型隐患。
#include "GuiControls.h"

// 后续几轮扩充的控件（输入 / 容器 / 交互 / 导航）。它们与 GuiControls.h 一样
// 采用"双向包含守卫"：既可被本头统一带出，也可被用户单独包含。
#include "GuiInputControls.h"
#include "GuiContainers.h"
#include "GuiInteraction.h"
#include "GuiNavigation.h"
#include "GuiBinding.h"

// 轻量部件、图表与动画工具；依赖上面的控件基类。
#include "GuiWidgets.h"
#include "GuiCharts.h"
#include "GuiAnimation.h"

// 进阶布局、进阶图表与关键帧故事板；同样依赖上面的控件基类。
#include "GuiLayoutMore.h"
#include "GuiChartsMore.h"
#include "GuiChartsAdvanced.h"
#include "GuiChartsExtra.h"
#include "GuiTransitions.h"
#include "GuiDataDisplay.h"
#include "GuiWpfEssentials.h"
#include "GuiTextMore.h"
#include "GuiInteractiveMore.h"
#include "GuiProgressMore.h"
#include "GuiTables.h"
#include "GuiShell.h"
#include "GuiMenusMore.h"

// WPF 风格主题与样式表；依赖上面所有控件类型，必须最后包含。
// 主题派生/过渡动画（GuiThemingMore.h）由 GuiThemes.h 末尾带出。
#include "GuiThemes.h"
#include "GuiWinUIExtra.h"
#include "GuiWinUIFlip.h"
#include "GuiWinUIColor.h"
#include "GuiWinUILayout.h"
#include "GuiWinUISwipe.h"
#include "GuiWinUIToggleSplit.h"
#include "GuiWinUIParallax.h"
#include "GuiWinUIRefresh.h"
#include "GuiWinUIPivot.h"
#include "GuiWinUICarousel.h"
#include "GuiWinUIAccordion.h"
#include "GuiWinUICommandPalette.h"
#include "GuiKanbanBoard.h"
#include "GuiNotificationCenter.h"
#include "GuiWizard.h"
#include "GuiDocking.h"
#include "LayoutPerfKernels.h"
