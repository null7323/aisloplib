#pragma once

// ============================================================================
//  ASL/Gui/GuiPrimitives.h
//  GUI 引擎基础层：几何类型、内嵌 5x7 位图字体、软件光栅器
//
//    * UiSize / UiPoint / UiRect / UiThickness —— 布局几何（整数像素）
//    * GuiFont       —— 内嵌 96 个可打印 ASCII 字形（5x7，1 像素步进），
//                       支持 1x/2x/… 整数倍缩放
//    * RenderContext —— 往 Imaging::Image<UInt32>（0xAARRGGBB）上做
//                       矩形填充 / 边框 / 线条 / 文本绘制，带矩形裁剪栈
//
//  设计说明：布局采用整数像素而非 WPF 的 double——软件光栅器没有
//  抗锯齿需求，整数坐标让 Measure/Arrange 结果完全确定、可精确测试。
//  渲染产物是 Image<UInt32> 像素缓冲，可直接交给 ImageBuffer 生态
//  （保存 PNG 等）或由平台层上传到 GPU 纹理。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Imaging/ImageBuffer.h"
#include "../String.h"

#include <cmath>
#include <cstring>
#include <vector>

#if ASL_ENABLE_DRAWING
#include "../Drawing/Color.h"
#endif

namespace ASL::Gui
{
    // ========================================================================
    //  几何类型
    // ========================================================================

    /// <summary>整数尺寸。</summary>
    struct UiSize
    {
        /// <summary>宽。</summary>
        Int32 Width = 0;
        /// <summary>高。</summary>
        Int32 Height = 0;

        /// <summary>提供 <c>UiSize</c> 相关的功能；具体语义见实现。</summary>
        constexpr UiSize() noexcept = default;

        /// <summary>提供 <c>UiSize</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        constexpr UiSize(Int32 width, Int32 height) noexcept
            : Width(width)
            , Height(height)
        {}

        /// <summary>相等比较。</summary>
        [[nodiscard]] constexpr bool operator==(const UiSize& other) const noexcept
        {
            return Width == other.Width && Height == other.Height;
        }
    };

    /// <summary>整数坐标点。</summary>
    struct UiPoint
    {
        /// <summary>X。</summary>
        Int32 X = 0;
        /// <summary>Y。</summary>
        Int32 Y = 0;

        /// <summary>提供 <c>UiPoint</c> 相关的功能；具体语义见实现。</summary>
        constexpr UiPoint() noexcept = default;

        /// <summary>提供 <c>UiPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        constexpr UiPoint(Int32 x, Int32 y) noexcept
            : X(x)
            , Y(y)
        {}

        /// <summary>相等比较。</summary>
        [[nodiscard]] constexpr bool operator==(const UiPoint& other) const noexcept
        {
            return X == other.X && Y == other.Y;
        }
    };

    /// <summary>整数矩形（X/Y 为左上角）。</summary>
    struct UiRect
    {
        /// <summary>X。</summary>
        Int32 X = 0;
        /// <summary>Y。</summary>
        Int32 Y = 0;
        /// <summary>宽。</summary>
        Int32 Width = 0;
        /// <summary>高。</summary>
        Int32 Height = 0;

        /// <summary>提供 <c>UiRect</c> 相关的功能；具体语义见实现。</summary>
        constexpr UiRect() noexcept = default;

        /// <summary>提供 <c>UiRect</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        constexpr UiRect(Int32 x, Int32 y, Int32 width, Int32 height) noexcept
            : X(x)
            , Y(y)
            , Width(width)
            , Height(height)
        {}

        /// <summary>相等比较（四个分量全等）。</summary>
        /// <param name="other">另一个矩形。</param>
        /// <returns>完全相同时返回 true。</returns>
        [[nodiscard]] constexpr bool operator==(const UiRect& other) const noexcept
        {
            return X == other.X && Y == other.Y && Width == other.Width && Height == other.Height;
        }

        /// <summary>不等比较。</summary>
        /// <param name="other">另一个矩形。</param>
        /// <returns>任一分量不同时返回 true。</returns>
        [[nodiscard]] constexpr bool operator!=(const UiRect& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>是否包含点（含右/下边界内）。</summary>
        /// <param name="point">点。</param>
        /// <returns>包含时 true。</returns>
        [[nodiscard]] constexpr bool Contains(const UiPoint& point) const noexcept
        {
            return point.X >= X && point.X < X + Width &&
                   point.Y >= Y && point.Y < Y + Height;
        }

        /// <summary>两矩形交集；不相交时结果为空（宽或高 ≤ 0）。</summary>
        /// <param name="other">另一矩形。</param>
        /// <returns>交集。</returns>
        [[nodiscard]] constexpr UiRect Intersect(const UiRect& other) const noexcept
        {
            const Int32 left = (X > other.X) ? X : other.X;
            const Int32 top = (Y > other.Y) ? Y : other.Y;
            const Int32 right = ((X + Width) < (other.X + other.Width))
                                    ? (X + Width)
                                    : (other.X + other.Width);
            const Int32 bottom = ((Y + Height) < (other.Y + other.Height))
                                     ? (Y + Height)
                                     : (other.Y + other.Height);
            return UiRect(left, top,
                          right > left ? right - left : 0,
                          bottom > top ? bottom - top : 0);
        }

        /// <summary>两矩形并集（空矩形被忽略）。</summary>
        /// <param name="other">另一矩形。</param>
        /// <returns>并集。</returns>
        [[nodiscard]] constexpr UiRect Union(const UiRect& other) const noexcept
        {
            if (IsEmpty()) { return other; }
            if (other.IsEmpty()) { return *this; }
            const Int32 left = (X < other.X) ? X : other.X;
            const Int32 top = (Y < other.Y) ? Y : other.Y;
            const Int32 right = ((X + Width) > (other.X + other.Width))
                                    ? (X + Width)
                                    : (other.X + other.Width);
            const Int32 bottom = ((Y + Height) > (other.Y + other.Height))
                                     ? (Y + Height)
                                     : (other.Y + other.Height);
            return UiRect(left, top, right - left, bottom - top);
        }

        /// <summary>是否为空矩形。</summary>
        /// <returns>宽或高 ≤ 0 时 true。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept
        {
            return Width <= 0 || Height <= 0;
        }
    };

    /// <summary>四边厚度（margin / padding / border 宽度）。</summary>
    struct UiThickness
    {
        /// <summary>左。</summary>
        Int32 Left = 0;
        /// <summary>上。</summary>
        Int32 Top = 0;
        /// <summary>右。</summary>
        Int32 Right = 0;
        /// <summary>下。</summary>
        Int32 Bottom = 0;

        /// <summary>成员 <c>UiThickness</c>（四边同值）。</summary>
        /// <param name="all">统一值。</param>
        constexpr explicit UiThickness(Int32 all = 0) noexcept
            : Left(all)
            , Top(all)
            , Right(all)
            , Bottom(all)
        {}

        /// <summary>提供 <c>UiThickness</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">左。</param>
        /// <param name="top">上。</param>
        /// <param name="right">右。</param>
        /// <param name="bottom">下。</param>
        constexpr UiThickness(Int32 left, Int32 top, Int32 right, Int32 bottom) noexcept
            : Left(left)
            , Top(top)
            , Right(right)
            , Bottom(bottom)
        {}

        /// <summary>水平总厚度。</summary>
        /// <returns>左 + 右。</returns>
        [[nodiscard]] constexpr Int32 Horizontal() const noexcept { return Left + Right; }

        /// <summary>垂直总厚度。</summary>
        /// <returns>上 + 下。</returns>
        [[nodiscard]] constexpr Int32 Vertical() const noexcept { return Top + Bottom; }
    };

    /// <summary>面板方向。</summary>
    enum class UiOrientation : UInt8
    {
        /// <summary>水平。</summary>
        Horizontal,
        /// <summary>垂直。</summary>
        Vertical
    };

    /// <summary>文本框内文字的水平对齐。</summary>
    enum class UiTextAlignment : UInt8
    {
        /// <summary>左对齐。</summary>
        Left,
        /// <summary>居中。</summary>
        Center,
        /// <summary>右对齐。</summary>
        Right
    };

    /// <summary>水平对齐。</summary>
    enum class UiHorizontalAlignment : UInt8
    {
        /// <summary>靠左。</summary>
        Left,
        /// <summary>居中。</summary>
        Center,
        /// <summary>靠右。</summary>
        Right,
        /// <summary>拉伸填满。</summary>
        Stretch
    };

    /// <summary>垂直对齐。</summary>
    enum class UiVerticalAlignment : UInt8
    {
        /// <summary>靠上。</summary>
        Top,
        /// <summary>居中。</summary>
        Center,
        /// <summary>靠下。</summary>
        Bottom,
        /// <summary>拉伸填满。</summary>
        Stretch
    };

    /// <summary>可见性（WPF 语义）。</summary>
    enum class UiVisibility : UInt8
    {
        /// <summary>可见。</summary>
        Visible,
        /// <summary>隐藏（占位不绘制）。</summary>
        Hidden,
        /// <summary>折叠（不占位不绘制）。</summary>
        Collapsed
    };

    /// <summary>键盘键位（UI 语义子集；字符输入经 Char 传递）。</summary>
    enum class UiKey : UInt8
    {
        /// <summary>无。</summary>
        None,
        /// <summary>退格。</summary>
        Backspace,
        /// <summary>删除。</summary>
        Delete,
        /// <summary>左。</summary>
        Left,
        /// <summary>右。</summary>
        Right,
        /// <summary>上。</summary>
        Up,
        /// <summary>下。</summary>
        Down,
        /// <summary>Home。</summary>
        Home,
        /// <summary>End。</summary>
        End,
        /// <summary>回车。</summary>
        Enter,
        /// <summary>Esc。</summary>
        Escape,
        /// <summary>Tab。</summary>
        Tab,
        /// <summary>空格（容器类控件用来切换选中）。</summary>
        Space,
        /// <summary>PageUp（长列表翻页）。</summary>
        PageUp,
        /// <summary>PageDown。</summary>
        PageDown,
        /// <summary>Insert。</summary>
        Insert
    };

    /// <summary>鼠标按键。</summary>
    enum class UiMouseButton : UInt8
    {
        /// <summary>无。</summary>
        None,
        /// <summary>左键。</summary>
        Left,
        /// <summary>右键。</summary>
        Right,
        /// <summary>中键。</summary>
        Middle
    };

    /// <summary>修饰键位标志（对应 WPF ModifierKeys）。</summary>
    enum class GuiModifierKeys : UInt8
    {
        /// <summary>无修饰。</summary>
        None = 0,
        /// <summary>Alt。</summary>
        Alt = 1,
        /// <summary>Ctrl。</summary>
        Control = 2,
        /// <summary>Shift。</summary>
        Shift = 4,
        /// <summary>Windows 键。</summary>
        Windows = 8
    };

    /// <summary>组合修饰键。</summary>
    [[nodiscard]] constexpr GuiModifierKeys operator|(GuiModifierKeys left,
                                                      GuiModifierKeys right) noexcept
    {
        return static_cast<GuiModifierKeys>(static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>是否包含某个修饰键。</summary>
    [[nodiscard]] constexpr bool HasModifier(GuiModifierKeys value, GuiModifierKeys flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }

    /// <summary>按键手势。</summary>
    struct KeyGesture
    {
        /// <summary>按键。</summary>
        UiKey Key = UiKey::None;
        /// <summary>修饰键。</summary>
        GuiModifierKeys Modifiers = GuiModifierKeys::None;

        /// <summary>构造。</summary>
        constexpr KeyGesture() noexcept = default;

        /// <summary>按按键与修饰键构造。</summary>
        /// <param name="key">按键。</param>
        /// <param name="modifiers">修饰键。</param>
        constexpr KeyGesture(UiKey key, GuiModifierKeys modifiers = GuiModifierKeys::None) noexcept
            : Key(key)
            , Modifiers(modifiers)
        {}

        /// <summary>是否匹配一次按键（修饰键必须完全相等，与 WPF 一致）。</summary>
        /// <param name="key">实际按键。</param>
        /// <param name="modifiers">实际修饰键。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] bool Matches(UiKey key, GuiModifierKeys modifiers) const noexcept
        {
            return Key == key && Modifiers == modifiers;
        }

        /// <summary>手势是否有效。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return Key != UiKey::None; }
    };

    /// <summary>鼠标手势（按键 + 修饰键）。</summary>
    struct MouseGesture
    {
        /// <summary>鼠标键。</summary>
        UiMouseButton Button = UiMouseButton::None;
        /// <summary>修饰键。</summary>
        GuiModifierKeys Modifiers = GuiModifierKeys::None;

        /// <summary>是否匹配。</summary>
        [[nodiscard]] bool Matches(UiMouseButton button, GuiModifierKeys modifiers) const noexcept
        {
            return Button == button && Modifiers == modifiers;
        }
    };

    /// <summary>命令（对应 ICommand）。</summary>
    class GuiCommand
    {
    public:
        /// <summary>构造命令。</summary>
        /// <param name="name">命令名（便于调试与菜单显示）。</param>
        /// <param name="execute">执行回调。</param>
        /// <param name="canExecute">可执行判定；为空时恒为 true。</param>
        explicit GuiCommand(String name = String(), Delegate<void()> execute = nullptr,
                            Delegate<bool()> canExecute = nullptr)
            : commandName(std::move(name))
            , executeHandler(execute)
            , canExecuteHandler(canExecute)
        {}

        /// <summary>命令名。</summary>
        [[nodiscard]] const String& Name() const noexcept { return commandName; }

        /// <summary>是否挂了执行体（可绑定到控件）。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return executeHandler != nullptr; }

        /// <summary>是否可执行。</summary>
        /// <returns>未设置判定时恒为 true。</returns>
        [[nodiscard]] bool CanExecute() const
        {
            return canExecuteHandler == nullptr ? true : canExecuteHandler();
        }

        /// <summary>执行；不可执行时什么都不做。</summary>
        /// <returns>真正执行返回 true。</returns>
        bool Execute()
        {
            if (!CanExecute()) { return false; }
            if (executeHandler != nullptr) { executeHandler(); }
            return true;
        }

        /// <summary>可执行状态变化的通知令牌。</summary>
        using ChangedToken = DelegateList<void(GuiCommand&)>::Token;

        /// <summary>订阅状态变化。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>解除订阅用的令牌。</returns>
        ChangedToken AddCanExecuteChangedHandler(const Delegate<void(GuiCommand&)>& handler)
        {
            return changedHandlers.Add(handler);
        }

        /// <summary>移除订阅。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>成功移除返回 true。</returns>
        bool RemoveCanExecuteChangedHandler(ChangedToken token)
        {
            return changedHandlers.Remove(token);
        }

        /// <summary>广播可执行状态变化（对应 CommandManager.InvalidateRequerySuggested）。</summary>
        void RaiseCanExecuteChanged()
        {
            (void)changedHandlers.Invoke(*this);
        }

    private:
        String commandName;
        Delegate<void()> executeHandler;
        Delegate<bool()> canExecuteHandler;
        DelegateList<void(GuiCommand&)> changedHandlers;
    };

    /// <summary>输入绑定：手势 → 命令。</summary>
    struct GuiInputBinding
    {
        /// <summary>按键手势。</summary>
        KeyGesture Gesture;
        /// <summary>目标命令（不持有引用）。</summary>
        GuiCommand* Command = nullptr;

        /// <summary>构造。</summary>
        GuiInputBinding() = default;

        /// <summary>按手势与命令构造。</summary>
        /// <param name="gesture">手势。</param>
        /// <param name="command">命令。</param>
        GuiInputBinding(const KeyGesture& gesture, GuiCommand* command) noexcept
            : Gesture(gesture)
            , Command(command)
        {}
    };

    /// <summary>输入绑定集合。</summary>
    class GuiInputBindingCollection
    {
    public:
        /// <summary>添加绑定。</summary>
        /// <param name="gesture">手势。</param>
        /// <param name="command">命令。</param>
        void Add(const KeyGesture& gesture, GuiCommand* command)
        {
            if (command == nullptr || !gesture.IsValid()) { return; }
            for (SizeType i = 0; i < bindings.Count(); ++i)
            {
                if (bindings[i].Gesture.Key == gesture.Key &&
                    bindings[i].Gesture.Modifiers == gesture.Modifiers)
                {
                    bindings[i].Command = command;
                    return;
                }
            }
            bindings.PushBack(GuiInputBinding(gesture, command));
        }

        /// <summary>移除某个手势的绑定。</summary>
        /// <param name="gesture">手势。</param>
        /// <returns>移除成功返回 true。</returns>
        bool Remove(const KeyGesture& gesture)
        {
            for (SizeType i = 0; i < bindings.Count(); ++i)
            {
                if (bindings[i].Gesture.Key == gesture.Key &&
                    bindings[i].Gesture.Modifiers == gesture.Modifiers)
                {
                    bindings.RemoveAt(static_cast<Int32>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空。</summary>
        void Clear() noexcept { bindings.Clear(); }

        /// <summary>绑定数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return bindings.Count(); }

        /// <summary>按手势查找命令。</summary>
        /// <param name="gesture">手势。</param>
        /// <returns>命令指针；未绑定返回 nullptr。</returns>
        [[nodiscard]] GuiCommand* Find(const KeyGesture& gesture) const noexcept
        {
            const SizeType bindingsCount = bindings.Count();
            for (SizeType i = 0; i < bindingsCount; ++i)
            {
                if (bindings[i].Gesture.Matches(gesture.Key, gesture.Modifiers))
                {
                    return bindings[i].Command;
                }
            }
            return nullptr;
        }

        /// <summary>尝试按一次按键触发命令。</summary>
        /// <param name="key">按键。</param>
        /// <param name="modifiers">修饰键。</param>
        /// <returns>命中的命令执行成功返回 true。</returns>
        bool TryInvoke(UiKey key, GuiModifierKeys modifiers)
        {
            GuiCommand* command = Find(KeyGesture(key, modifiers));
            return command != nullptr && command->Execute();
        }

    private:
        Collections::List<GuiInputBinding> bindings;
    };
    // ========================================================================
    //  拖放：效果位标志、数据与事件参数（对应 WPF DragDrop 的最小集）
    // ========================================================================

    /// <summary>拖放效果（位标志，可组合）。</summary>
    enum class DragDropEffects : UInt8
    {
        /// <summary>不接受。</summary>
        None = 0,
        /// <summary>复制。</summary>
        Copy = 1,
        /// <summary>移动。</summary>
        Move = 2,
        /// <summary>建立链接。</summary>
        Link = 4
    };

    /// <summary>组合拖放效果。</summary>
    [[nodiscard]] constexpr DragDropEffects operator|(DragDropEffects left,
                                                      DragDropEffects right) noexcept
    {
        return static_cast<DragDropEffects>(static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>是否包含某个效果。</summary>
    [[nodiscard]] constexpr bool HasDragEffect(DragDropEffects value, DragDropEffects flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }

    /// <summary>拖拽携带的数据。</summary>
    struct GuiDragData
    {
        /// <summary>文本载荷（列表项文本、文件路径等）。</summary>
        String Text;
        /// <summary>格式名（默认 "text"）。</summary>
        String Format = String("text");
        /// <summary>自定义标签（不参与所有权，调用方保证生命周期）。</summary>
        void* Tag = nullptr;

        /// <summary>数据是否有效（文本非空）。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return !Text.IsEmpty(); }
    };

    /// <summary>拖放事件参数。</summary>
    struct GuiDragEventArgs
    {
        /// <summary>表面坐标。</summary>
        UiPoint Position;
        /// <summary>拖拽数据。</summary>
        const GuiDragData* Data = nullptr;
        /// <summary>源允许的效果。</summary>
        DragDropEffects AllowedEffects = DragDropEffects::None;
        /// <summary>目标接受的效果（Drop 时由目标决定）。</summary>
        DragDropEffects Effect = DragDropEffects::None;
    };

    // ========================================================================
    //  内嵌 5x7 位图字体（96 个可打印 ASCII 字形，每字形 7 行、每行 5 位）
    // ========================================================================

    /// <summary>内嵌位图字体。</summary>
    class GuiFont final
    {
    public:
        /// <summary>字形宽度（像素，不含字间距）。</summary>
        static constexpr Int32 GlyphWidth = 5;
        /// <summary>字形高度（像素）。</summary>
        static constexpr Int32 GlyphHeight = 7;
        /// <summary>字符步进（含 1 像素间距）。</summary>
        static constexpr Int32 Advance = 6;
        /// <summary>行高（缩放 1 倍）。</summary>
        static constexpr Int32 LineHeight = 10;

        /// <summary>可打印 ASCII 区间起点（空格）。</summary>
        static constexpr char FirstChar = 0x20;
        /// <summary>可打印 ASCII 区间终点（~）。</summary>
        static constexpr char LastChar = 0x7E;

        /// <summary>禁用实例化，字体度量都是静态函数。</summary>
        GuiFont() = delete;

        /// <summary>取字形行位图（7 行，每行低 5 位有效，从高位到低位是左到右）。</summary>
        /// <param name="character">字符（超出可打印范围按 '?' 处理）。</param>
        /// <returns>7 行位图指针（常量静态数据）。</returns>
        [[nodiscard]] static const UInt8* Glyph(char character) noexcept
        {
            if (character < FirstChar || character > LastChar)
            {
                character = '?';
            }
            // FontTable 是 [96][8]：下标即字形序号（每行 8 字节已由类型承载）
            const SizeType glyphIndex = static_cast<SizeType>(static_cast<UInt8>(character) - FirstChar);
            return FontTable[glyphIndex];
        }

        /// <summary>测量文本宽度（scale 为整数倍缩放）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>宽度像素。</returns>
        [[nodiscard]] static Int32 MeasureWidth(const StringView& text, Int32 scale = 1) noexcept
        {
            const Int32 safeScale = (scale < 1) ? 1 : scale;
            if (text.IsEmpty())
            {
                return 0;
            }
            return static_cast<Int32>(text.Length()) * Advance * safeScale - safeScale;
        }

        /// <summary>测量文本高度。</summary>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>高度像素。</returns>
        [[nodiscard]] static Int32 MeasureHeight(Int32 scale = 1) noexcept
        {
            const Int32 safeScale = (scale < 1) ? 1 : scale;
            return GlyphHeight * safeScale;
        }

    private:
        /// <summary>96 个可打印 ASCII 字形（每字形 8 字节：7 行位图 + 1 占位）。</summary>
        static const UInt8 FontTable[96][8];
    };

    // 字形数据定义（由 build/gen_font.py 从可读位图字符串生成）
    #include "FontTable.inc"

    // ========================================================================
    //  外部字体源 & 渲染后端（可选）
    //
    //  GuiFont 是内嵌 5x7 点阵，所有控件默认走它。本轮加入两条可替换通道：
    //    * IGuiFontFace  —— 让控件直接画系统字体（TrueType 栅格化的覆盖度），
    //                       包括中文等 Unicode 码点；默认不设置，行为完全不变；
    //    * IGuiRenderBackend —— 让同一套控件把绘制原语录给 GPU 后端，
    //                        软件像素缓冲与硬件渲染共用同一份控件代码。
    //  两者都是**可选接口**，放在 Gui 层而不是 Drawing/Graphics 层，
    //  从而不让基础模块反向依赖 TrueType 加载器或 DirectX 封装。
    // ========================================================================

    /// <summary>外部字体源（如系统 TrueType 字体）提供给软件光栅器的字形信息。</summary>
    class IGuiFontFace
    {
    public:
        /// <summary>单个字形的覆盖度位图与步进。</summary>
        struct Glyph
        {
            /// <summary>字段 <c>Advance</c>：保存所属类型的状态。</summary>
            Int32 Advance = 0;                  ///< 笔位置前进量（像素）
            /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
            Int32 Width = 0;                    ///< 覆盖度宽度
            /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
            Int32 Height = 0;                   ///< 覆盖度高度
            /// <summary>字段 <c>OffsetX</c>：保存所属类型的状态。</summary>
            Int32 OffsetX = 0;                  ///< 相对笔位置的水平偏移
            /// <summary>字段 <c>OffsetY</c>：保存所属类型的状态。</summary>
            Int32 OffsetY = 0;                  ///< 相对笔位置的垂直偏移（向下为正）
            /// <summary>字段 <c>Coverage</c>：保存所属类型的状态。</summary>
            const Byte* Coverage = nullptr;     ///< Width*Height，行跨度 Stride
            /// <summary>字段 <c>Stride</c>：保存所属类型的状态。</summary>
            Int32 Stride = 0;                   ///< 覆盖度行跨度（字节）
        };

        /// <summary>函数 <c>~IGuiFontFace</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        virtual ~IGuiFontFace() = default;

        /// <summary>基线以上的像素数。</summary>
        [[nodiscard]] virtual Int32 Ascent() const noexcept = 0;
        /// <summary>行高（像素）。</summary>
        [[nodiscard]] virtual Int32 LineHeight() const noexcept = 0;
        /// <summary>取字形覆盖度；找不到字形时返回 false，调用方回退到 '?'。</summary>
        [[nodiscard]] virtual bool GetGlyph(UInt32 codePoint, Glyph& output) const = 0;

        /// <summary>取同一字体在指定 DPI 下的设备分辨率变体。</summary>
        /// <param name="dpi">目标 DPI（96 = 100%）。</param>
        /// <returns>变体指针；无法重建时返回自身。</returns>
        /// <remarks>
        /// High DPI 绘制用：控件里的自定义字体（等宽编辑器等）通常按 96 DPI 加载，
        /// 直接画到 2x 帧缓冲上会缩小一半。RenderContext 在绘制前调用本函数换成
        /// 按设备 DPI 栅格化的同一字体。内嵌点阵/自定义实现返回自身即可。
        /// </remarks>
        [[nodiscard]] virtual const IGuiFontFace* AtDpi(Float32 dpi) const
        {
            (void)dpi;
            return this;
        }

        /// <summary>取适合整数倍放大的字体变体。</summary>
        /// <param name="scale">整数缩放倍数（≥1）。</param>
        /// <returns>按目标像素尺寸栅格化的变体；无法重采样时返回自身。</returns>
        /// <remarks>
        /// 大字号文本必须换用按目标像素尺寸栅格化的字体：把 12 像素字形按整数块
        /// 放大只是最近邻拉伸，边缘会出现方块与锯齿，看起来就是「糊」。
        /// 内嵌点阵字体返回自身（它本来就只有一种尺寸）。
        /// </remarks>
        [[nodiscard]] virtual const IGuiFontFace* ForScale(Int32 scale) const
        {
            (void)scale;
            return this;
        }
    };

    /// <summary>从 UTF-8 视图读一个码点；非法序列消费 1 字节并返回 U+FFFD。</summary>
    /// <param name="text">UTF-8 文本。</param>
    /// <param name="consumed">返回实际消费的字节数。</param>
    /// <returns>Unicode 码点。</returns>
    [[nodiscard]] inline UInt32 DecodeUtf8CodePoint(StringView text, SizeType& consumed) noexcept
    {
        consumed = 1;
        if (text.IsEmpty()) { return 0; }
        const auto byteAt = [&](SizeType index) -> UInt32 {
            return static_cast<unsigned char>(text[index]);
        };
        const UInt32 lead = byteAt(0);
        if (lead < 0x80) { return lead; }
        if (lead >= 0xC2 && lead <= 0xDF && text.Length() >= 2)
        {
            const UInt32 second = byteAt(1);
            if ((second & 0xC0) == 0x80)
            {
                consumed = 2;
                return ((lead & 0x1F) << 6) | (second & 0x3F);
            }
        }
        else if (lead >= 0xE0 && lead <= 0xEF && text.Length() >= 3)
        {
            const UInt32 second = byteAt(1);
            const UInt32 third = byteAt(2);
            if ((second & 0xC0) == 0x80 && (third & 0xC0) == 0x80)
            {
                consumed = 3;
                return ((lead & 0x0F) << 12) | ((second & 0x3F) << 6) | (third & 0x3F);
            }
        }
        else if (lead >= 0xF0 && lead <= 0xF4 && text.Length() >= 4)
        {
            const UInt32 second = byteAt(1);
            const UInt32 third = byteAt(2);
            const UInt32 fourth = byteAt(3);
            if ((second & 0xC0) == 0x80 && (third & 0xC0) == 0x80 && (fourth & 0xC0) == 0x80)
            {
                consumed = 4;
                return ((lead & 0x07) << 18) | ((second & 0x3F) << 12) |
                       ((third & 0x3F) << 6) | (fourth & 0x3F);
            }
        }
        return 0xFFFD;
    }

    /// <summary>可替换的绘制后端：软件 RenderContext 与 GPU 录制器共用同一组原语。</summary>
    /// <remarks>
    /// 方法签名与 RenderContext 一一对应；RenderContext 在有后端时把调用直接转发，
    /// 因此现有几十个控件无需任何改动即可走硬件渲染。
    /// </remarks>
    class IGuiRenderBackend
    {
    public:
        /// <summary>函数 <c>~IGuiRenderBackend</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        virtual ~IGuiRenderBackend() = default;
        /// <summary>函数 <c>PushClip</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void PushClip(const UiRect& rect) = 0;
        /// <summary>函数 <c>PopClip</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        virtual void PopClip() = 0;
        /// <summary>函数 <c>FillRectangle</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillRectangle(const UiRect& rect, const Drawing::Color& color) = 0;
        /// <summary>函数 <c>DrawRectangleOutline</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void DrawRectangleOutline(const UiRect& rect, const Drawing::Color& color) = 0;
        /// <summary>函数 <c>FillHorizontalLine</c>：按参数完成对应操作。</summary>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillHorizontalLine(Int32 x, Int32 y, Int32 width,
                                        const Drawing::Color& color) = 0;
        /// <summary>函数 <c>DrawText</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="scale">输入参数 <c>scale</c>。</param>
        /// <returns>操作结果。</returns>
        virtual Int32 DrawText(const StringView& text, Int32 x, Int32 y,
                               const Drawing::Color& color, Int32 scale) = 0;
        /// <summary>函数 <c>FillRoundedRectangle</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillRoundedRectangle(const UiRect& rect, const Drawing::Color& color,
                                          Int32 radius) = 0;
        /// <summary>函数 <c>FillRoundedVerticalGradient</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="top">输入参数 <c>top</c>。</param>
        /// <param name="bottom">输入参数 <c>bottom</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillRoundedVerticalGradient(const UiRect& rect, const Drawing::Color& top,
                                                 const Drawing::Color& bottom, Int32 radius) = 0;
        /// <summary>函数 <c>DrawRoundedRectangleOutline</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <param name="thickness">输入参数 <c>thickness</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void DrawRoundedRectangleOutline(const UiRect& rect, const Drawing::Color& color,
                                                 Int32 radius, Int32 thickness) = 0;
        /// <summary>函数 <c>FillSoftShadow</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <param name="offsetX">输入参数 <c>offsetX</c>。</param>
        /// <param name="offsetY">输入参数 <c>offsetY</c>。</param>
        /// <param name="layers">输入参数 <c>layers</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillSoftShadow(const UiRect& rect, const Drawing::Color& color, Int32 radius,
                                    Int32 offsetX, Int32 offsetY, Int32 layers) = 0;
        /// <summary>函数 <c>DrawLine</c>：按参数完成对应操作。</summary>
        /// <param name="x0">输入参数 <c>x0</c>。</param>
        /// <param name="y0">输入参数 <c>y0</c>。</param>
        /// <param name="x1">输入参数 <c>x1</c>。</param>
        /// <param name="y1">输入参数 <c>y1</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void DrawLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1,
                              const Drawing::Color& color) = 0;
        /// <summary>函数 <c>FillEllipse</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillEllipse(const UiRect& rect, const Drawing::Color& color) = 0;
        /// <summary>函数 <c>FillVerticalGradient</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="top">输入参数 <c>top</c>。</param>
        /// <param name="bottom">输入参数 <c>bottom</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillVerticalGradient(const UiRect& rect, const Drawing::Color& top,
                                          const Drawing::Color& bottom) = 0;
        /// <summary>函数 <c>FillPolygon</c>：按参数完成对应操作。</summary>
        /// <param name="points">输入参数 <c>points</c>。</param>
        /// <param name="count">输入参数 <c>count</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void FillPolygon(const UiPoint* points, SizeType count,
                                 const Drawing::Color& color) = 0;
        /// <summary>函数 <c>DrawImage</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="tint">输入参数 <c>tint</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void DrawImage(const UiRect& rect, const UInt32* pixels, Int32 width,
                               Int32 height, const Drawing::Color& tint) = 0;
    };

    // ========================================================================
    //  软件光栅器
    // ========================================================================

    /// <summary>
    /// 文本度量：控件布局与绘制必须用同一套字体，否则量出来的宽度和画出来的不一致。
    /// </summary>
    /// <remarks>
    /// 控件里的「测量」发生在 MeasureOverride 里，签名里没有 RenderContext，
    /// 因此这里用一个进程级的当前字体：UiSurface::SetFontFace 时同步进来，
    /// 未设置系统字体时逐字节回落到内嵌 5×7 点阵（既有行为完全不变）。
    /// 一个进程只应有一个界面字体（WPF 也是这样：Application 级默认字体）。
    /// </remarks>
    class GuiFontMetrics
    {
    public:
        /// <summary>设置当前界面字体（nullptr 表示用内嵌点阵）。</summary>
        /// <param name="face">字体指针，不持有引用。</param>
        static void SetFace(const IGuiFontFace* face) noexcept { currentFace = face; }

        /// <summary>当前界面字体（可能为空）。</summary>
        [[nodiscard]] static const IGuiFontFace* Face() noexcept { return currentFace; }

        /// <summary>测量文本宽度（像素）。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>宽度像素。</returns>
        [[nodiscard]] static Int32 MeasureWidth(const StringView& text, Int32 scale = 1)
        {
            if (text.IsEmpty() || currentFace == nullptr)
            {
                return GuiFont::MeasureWidth(text, scale);
            }
            const Int32 safeScale = (scale < 1) ? 1 : scale;
            // 与绘制同口径：大字号用按目标像素尺寸栅格化的变体，步进不再乘倍数
            const IGuiFontFace* face = currentFace->ForScale(safeScale);
            const Int32 metricScale = face != currentFace ? 1 : safeScale;
            Int32 total = 0;
            SizeType index = 0;
            while (index < text.Length())
            {
                SizeType consumed = 0;
                const UInt32 codePoint =
                    DecodeUtf8CodePoint(StringView(text.Data() + index, text.Length() - index), consumed);
                index += (consumed == 0 ? 1 : consumed);

                IGuiFontFace::Glyph glyph;
                if (face->GetGlyph(codePoint, glyph) ||
                    face->GetGlyph(0x3Fu, glyph))
                {
                    total += glyph.Advance > 0 ? glyph.Advance : (glyph.Width + 1);
                }
                else
                {
                    total += 6;   // 完全没有字形时按点阵字体的步进兜底
                }
            }
            return total * metricScale;
        }

        /// <summary>单行行高（像素）。</summary>
        /// <returns>行高。</returns>
        [[nodiscard]] static Int32 LineHeight()
        {
            return currentFace != nullptr ? currentFace->LineHeight() : GuiFont::LineHeight;
        }

        /// <summary>指定缩放下的行高（用缩放变体，避免行高不成比例）。</summary>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>行高像素。</returns>
        [[nodiscard]] static Int32 LineHeight(Int32 scale)
        {
            const Int32 safeScale = (scale < 1) ? 1 : scale;
            if (currentFace == nullptr) { return GuiFont::LineHeight * safeScale; }
            const IGuiFontFace* face = currentFace->ForScale(safeScale);
            return face != currentFace ? face->LineHeight()
                                       : currentFace->LineHeight() * safeScale;
        }

        /// <summary>文本高度（行高 × 缩放）。</summary>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>高度像素。</returns>
        [[nodiscard]] static Int32 MeasureHeight(Int32 scale = 1)
        {
            const Int32 safeScale = (scale < 1) ? 1 : scale;
            // 点阵字体沿用 GuiFont::MeasureHeight（字身 7 像素，不是行高 10），
            // 否则所有既有控件的高度都会凭空多出 3 像素。
            if (currentFace == nullptr) { return GuiFont::MeasureHeight(safeScale); }
            const IGuiFontFace* face = currentFace->ForScale(safeScale);
            return face != currentFace ? face->LineHeight()
                                       : currentFace->LineHeight() * safeScale;
        }

        /// <summary>字身高度（像素），用于垂直居中与插入点高度。</summary>
        /// <returns>字身高度。</returns>
        [[nodiscard]] static Int32 GlyphHeight()
        {
            return currentFace != nullptr ? currentFace->Ascent() : GuiFont::GlyphHeight;
        }

        /// <summary>字身顶部到基线的距离，等于 Ascent。</summary>
        /// <returns>基线偏移。</returns>
        [[nodiscard]] static Int32 Baseline()
        {
            return currentFace != nullptr ? currentFace->Ascent() : GuiFont::GlyphHeight;
        }

    private:
        static inline const IGuiFontFace* currentFace = nullptr;
    };

    /// <summary>渲染上下文：往 0xAARRGGBB 像素缓冲绘制，带裁剪栈。</summary>
    class RenderContext final
    {
    public:
        /// <summary>提供 <c>RenderContext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="frame">目标像素缓冲（0xAARRGGBB）。</param>
        /// <param name="font">外部字体源；nullptr 表示使用内嵌 5x7 点阵。</param>
        /// <param name="backend">绘制后端；nullptr 表示软件光栅化。</param>
        RenderContext(Imaging::Image<UInt32>& frame,
                      const IGuiFontFace* font = nullptr,
                      IGuiRenderBackend* backend = nullptr) noexcept
            : frame(frame)
            , clip(0, 0, static_cast<Int32>(frame.Width()), static_cast<Int32>(frame.Height()))
            , fontFace(font)
            , backend(backend)
        {}

        /// <summary>切换外部字体源；nullptr 回到内嵌点阵。</summary>
        void SetFontFace(const IGuiFontFace* font) noexcept { fontFace = font; }
        /// <summary>切换绘制后端；nullptr 回到软件光栅化。</summary>
        void SetBackend(IGuiRenderBackend* value) noexcept { backend = value; }
        /// <summary>设置逻辑像素到设备像素的缩放（High DPI；1 = 96 DPI）。</summary>
        /// <param name="scale">缩放倍数；≤0 时按 1 处理。</param>
        void SetDeviceScale(Float32 scale) noexcept
        {
            deviceScale = scale > 0.0f ? scale : 1.0f;
        }
        /// <summary>当前设备像素缩放。</summary>
        [[nodiscard]] Float32 DeviceScale() const noexcept { return deviceScale; }

        /// <summary>本帧文本绘制次数（性能观测）。</summary>
        [[nodiscard]] UInt64 TextDrawCount() const noexcept { return textDrawCount; }

        /// <summary>压入子坐标变换（Viewbox 缩放）：x' = offset + x × zoom（叠加在当前变换上）。</summary>
        /// <param name="zoom">缩放倍数（整数更利于文字清晰）。</param>
        /// <param name="offsetX">平移 X（父逻辑坐标）。</param>
        /// <param name="offsetY">平移 Y。</param>
        void PushViewScale(Float32 zoom, Int32 offsetX, Int32 offsetY)
        {
            if (viewDepth >= 8) { return; }
            viewScaleStack[viewDepth] = viewScale;
            viewOffsetXStack[viewDepth] = viewOffsetX;
            viewOffsetYStack[viewDepth] = viewOffsetY;
            ++viewDepth;
            const Float32 safeZoom = zoom > 0.0f ? zoom : 1.0f;
            viewOffsetX = viewOffsetX + static_cast<Int32>(std::lround(offsetX * viewScale));
            viewOffsetY = viewOffsetY + static_cast<Int32>(std::lround(offsetY * viewScale));
            viewScale = viewScale * safeZoom;
        }

        /// <summary>弹出子坐标变换。</summary>
        void PopViewScale()
        {
            if (viewDepth <= 0) { return; }
            --viewDepth;
            viewScale = viewScaleStack[viewDepth];
            viewOffsetX = viewOffsetXStack[viewDepth];
            viewOffsetY = viewOffsetYStack[viewDepth];
        }

        /// <summary>当前视图缩放（默认 1）。</summary>
        [[nodiscard]] Float32 ViewScale() const noexcept { return viewScale; }

        /// <summary>当前累计不透明度（0..1；由元素树在渲染时写入）。</summary>
        [[nodiscard]] Float32 RenderOpacity() const noexcept { return opacity; }
        /// <summary>设置累计不透明度（0..1；软件混合与后端转发都会应用）。</summary>
        /// <param name="value">不透明度；≤0 全透明，≥1 不透明。</param>
        void SetRenderOpacity(Float32 value) noexcept
        {
            opacity = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
        }
        /// <summary>当前绘制后端。</summary>
        [[nodiscard]] IGuiRenderBackend* Backend() const noexcept { return backend; }
        /// <summary>当前字体源（为空表示内嵌 5x7 点阵）。</summary>
        [[nodiscard]] const IGuiFontFace* FontFace() const noexcept { return fontFace; }

        /// <summary>设置逻辑字体（布局度量用；High DPI 下与绘制字体分离）。</summary>
        /// <param name="face">96 DPI 逻辑字体；为空时回落到绘制字体。</param>
        void SetLogicalFontFace(const IGuiFontFace* face) noexcept { logicalFace = face; }
        /// <summary>逻辑字体（控件在绘制阶段做度量/换行时使用）。</summary>
        /// <returns>逻辑字体；未设置时返回 FontFace()。</returns>
        /// <remarks>
        /// 2x 帧缓冲下 FontFace() 是按 192 DPI 栅格化的设备字体，直接拿它算
        /// 逻辑坐标会得到双倍宽度。换行、省略号、选区等“先量后画”的控件必须用本函数。
        /// </remarks>
        [[nodiscard]] const IGuiFontFace* LogicalFontFace() const noexcept
        {
            return logicalFace != nullptr ? logicalFace : fontFace;
        }

        /// <summary>当前裁剪矩形。</summary>
        /// <returns>裁剪矩形。</returns>
        [[nodiscard]] const UiRect& Clip() const noexcept { return clip; }

        /// <summary>矩形是否完全在当前裁剪外（局部重绘时整棵子树可跳过）。</summary>
        /// <param name="rect">逻辑矩形。</param>
        /// <returns>完全不可见返回 true。</returns>
        [[nodiscard]] bool IsClippedOut(const UiRect& rect) const
        {
            if (backend != nullptr) { return false; }   // GPU 后端由裁剪状态判定
            return ToDeviceRect(rect).Intersect(clip).IsEmpty();
        }

        /// <summary>压入裁剪矩形（与当前裁剪取交集）。</summary>
        /// <param name="rect">新裁剪矩形。</param>
        void PushClip(const UiRect& rect)
        {
            const UiRect device = ToDeviceRect(rect);
            if (backend != nullptr) { backend->PushClip(device); return; }
            clipStack.PushBack(clip);
            clip = clip.Intersect(device);
        }

        /// <summary>弹出裁剪矩形。</summary>
        void PopClip()
        {
            if (backend != nullptr) { backend->PopClip(); return; }
            if (!clipStack.IsEmpty())
            {
                clip = clipStack[clipStack.Count() - 1];
                clipStack.RemoveAt(static_cast<Int32>(clipStack.Count() - 1));
            }
        }

        /// <summary>填充矩形（带裁剪；颜色 Alpha &lt; 255 时做 alpha 混合）。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="color">填充色。</param>
        void FillRectangle(const UiRect& rect, const Drawing::Color& color)
        {
            const UiRect device = ToDeviceRect(rect);
            if (backend != nullptr) { backend->FillRectangle(device, Painted(color)); return; }
            if (color.IsTransparent() || opacity <= 0.0f)
            {
                return;
            }
            const UiRect target = device.Intersect(clip);
            if (target.IsEmpty())
            {
                return;
            }
            const UInt32 dstArgb = color.ToArgb();
            const UInt8 alpha = color.A;
            for (Int32 y = target.Y; y < target.Y + target.Height; ++y)
            {
                UInt32* row = frame.Row(static_cast<SizeType>(y)) +
                              static_cast<SizeType>(target.X);
                if (alpha == 0xFFu && opacity >= 1.0f)
                {
                    for (Int32 x = 0; x < target.Width; ++x)
                    {
                        row[x] = dstArgb;
                    }
                }
                else
                {
                    for (Int32 x = 0; x < target.Width; ++x)
                    {
                        row[x] = BlendPixel(row[x], dstArgb, alpha);
                    }
                }
            }
        }

        /// <summary>绘制矩形边框（1 像素宽）。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="color">边框色。</param>
        void DrawRectangleOutline(const UiRect& rect, const Drawing::Color& color)
        {
            const UiRect device = ToDeviceRect(rect);
            // 线宽必须在进入设备空间前换算：DeviceSpaceGuard 会把缩放临时置 1。
            const Int32 thickness = ToDevice(1) > 0 ? ToDevice(1) : 1;
            const UiRect edges[4] = {
                UiRect(device.X, device.Y, device.Width, thickness),
                UiRect(device.X, device.Y + device.Height - thickness,
                       device.Width, thickness),
                UiRect(device.X, device.Y, thickness, device.Height),
                UiRect(device.X + device.Width - thickness, device.Y,
                       thickness, device.Height)};
            if (backend != nullptr)
            {
                for (const UiRect& edge : edges)
                {
                    backend->FillRectangle(edge, Painted(color));
                }
                return;
            }
            DeviceSpaceGuard guard(*this);
            for (const UiRect& edge : edges)
            {
                FillRectangle(edge, color);
            }
        }

        /// <summary>填充一条水平线。</summary>
        /// <param name="x">起点。</param>
        /// <param name="y">所在行。</param>
        /// <param name="width">长度。</param>
        /// <param name="color">颜色。</param>
        void FillHorizontalLine(Int32 x, Int32 y, Int32 width, const Drawing::Color& color)
        {
            const Int32 deviceX = ToDevice(x);
            const Int32 deviceY = ToDevice(y);
            const Int32 deviceWidth = ToDevice(x + width) - deviceX;
            // 线宽必须在进入设备空间前换算：DeviceSpaceGuard 会把缩放临时置 1。
            const Int32 thickness = ToDevice(1) > 0 ? ToDevice(1) : 1;
            if (backend != nullptr)
            {
                backend->FillRectangle(UiRect(deviceX, deviceY, deviceWidth,
                                              thickness), Painted(color));
                return;
            }
            DeviceSpaceGuard guard(*this);
            FillRectangle(UiRect(deviceX, deviceY, deviceWidth, thickness), color);
        }

        /// <summary>文本 alpha 曲线表（按前景极性选择指数）。</summary>
        /// <param name="lightOnDark">前景是否比背景亮。</param>
        /// <returns>256 项映射表。</returns>
        [[nodiscard]] static const Byte* TextAlphaTable(bool lightOnDark) noexcept
        {
            static Byte lightTable[256] = {};
            static Byte darkTable[256] = {};
            static bool built = false;
            if (!built)
            {
                built = true;
                for (Int32 i = 0; i < 256; ++i)
                {
                    const Float32 value = static_cast<Float32>(i) / 255.0f;
                    lightTable[i] = static_cast<Byte>(std::pow(value, 0.72f) * 255.0f + 0.5f);
                    darkTable[i] = static_cast<Byte>(std::pow(value, 1.25f) * 255.0f + 0.5f);
                }
            }
            return lightOnDark ? lightTable : darkTable;
        }

        /// <summary>用指定字体绘制文本（临时替换当前字体，返回后恢复）。</summary>
        /// <param name="face">字体；为空时等同于 DrawText。</param>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="x">起始笔位置 X。</param>
        /// <param name="y">字形顶 Y。</param>
        /// <param name="color">文本色。</param>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>终点 X。</returns>
        /// <remarks>
        /// 控件自带字体（例如编辑器用等宽字体）时必须走这里：只改测量不改绘制，
        /// 插入点和选区会与字形错位。硬件后端只有一张图集，GPU 路径仍以图集字体为准。
        /// </remarks>
        Int32 DrawTextWith(const IGuiFontFace* face, const StringView& text, Int32 x, Int32 y,
                           const Drawing::Color& color, Int32 scale = 1)
        {
            if (face != nullptr && deviceScale != 1.0f)
            {
                // 自定义字体多为 96 DPI 加载：换成设备分辨率变体，避免在 2x 帧上缩半。
                face = face->AtDpi(96.0f * deviceScale);
            }
            const IGuiFontFace* previous = fontFace;
            if (face != nullptr && face != previous) { fontFace = face; }
            const Int32 result = DrawText(text, x, y, color, scale);
            fontFace = previous;
            return result;
        }

        /// <summary>绘制文本（不裁剪行、受裁剪矩形约束；逐像素 alpha 混合）。</summary>
        /// <param name="text">文本（ASCII；其它字节按 '?' 绘制）。</param>
        /// <param name="x">起点 X。</param>
        /// <param name="y">起点 Y（字形顶）。</param>
        /// <param name="color">文本色。</param>
        /// <param name="scale">整数倍缩放（≥1）。</param>
        /// <returns>绘制后的终点 X（下一个字符将绘制的位置）。</returns>
        Int32 DrawText(const StringView& text, Int32 x, Int32 y,
                       const Drawing::Color& color, Int32 scale = 1)
        {
            ++textDrawCount;
            const Int32 deviceX = ToDeviceX(x);
            const Int32 deviceY = ToDeviceY(y);
            const Int32 zoomFactor = static_cast<Int32>(std::lround(viewScale));
            const Int32 glyphScale = (scale < 1 ? 1 : scale) * (zoomFactor < 1 ? 1 : zoomFactor);
            if (backend != nullptr)
            {
                return backend->DrawText(text, deviceX, deviceY, Painted(color), glyphScale);
            }
            const Int32 safeScale = glyphScale;
            if (fontFace != nullptr)
            {
                // 外部字体由调用方按设备 DPI 提供，坐标已缩放，字号不再乘 DPI。
                return DrawTextWithFace(text, deviceX, deviceY, color, safeScale);
            }
            const Int32 dpiFactor = static_cast<Int32>(std::lround(deviceScale));
            const Int32 pixelScale =
                safeScale * (dpiFactor > 0 ? dpiFactor : 1);
            DeviceSpaceGuard guard(*this);
            Int32 cursor = deviceX;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const UInt8* glyph = GuiFont::Glyph(text[index]);
                for (Int32 row = 0; row < GuiFont::GlyphHeight; ++row)
                {
                    const UInt8 bits = glyph[row];
                    if (bits == 0u)
                    {
                        continue;
                    }
                    for (Int32 column = 0; column < GuiFont::GlyphWidth; ++column)
                    {
                        // 字形位图高位在左（bit4 = 最左像素）
                        if (((bits >> (4 - column)) & 1u) == 0u)
                        {
                            continue;
                        }
                        // 整数倍缩放：每像素扩成 pixelScale × pixelScale 块
                        FillRectangle(UiRect(cursor + column * pixelScale,
                                             deviceY + row * pixelScale,
                                             pixelScale, pixelScale),
                                      color);
                    }
                }
                cursor += GuiFont::Advance * pixelScale;
            }
            return cursor;
        }

        /// <summary>填充圆角矩形。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="color">填充色（Alpha &lt; 255 时混合）。</param>
        /// <param name="radius">圆角半径（按短边的一半钳制；&lt;= 0 等于普通矩形）。</param>
        /// <remarks>
        /// 圆角按整像素近似：每行用圆方程算出左右内缩量，只填中间跨度。
        /// 圆角区域外的像素完全不动（保留已有内容），所以可以叠加在背景上。
        /// 半径与坐标运算走 64 位——rect 可以远大于帧缓冲（由裁剪决定真正落笔范围），
        /// 用 32 位平方会在半径 &gt; 46340 时溢出，导致整块圆角矩形被跳过。
        /// </remarks>
        void FillRoundedRectangle(const UiRect& rect, const Drawing::Color& color, Int32 radius)
        {
            if (backend != nullptr)
            {
                backend->FillRoundedRectangle(ToDeviceRect(rect), Painted(color),
                                              ToDevice(radius));
                return;
            }
            const UiRect deviceRect = ToDeviceRect(rect);
            const Int32 deviceRadius = ToDevice(radius);
            if (color.IsTransparent() || deviceRect.Width <= 0 || deviceRect.Height <= 0)
            {
                return;
            }
            DeviceSpaceGuard guard(*this);
            Int64 clamped = deviceRadius;
            const Int64 half = static_cast<Int64>(
                ((deviceRect.Width < deviceRect.Height) ? deviceRect.Width
                                                        : deviceRect.Height) / 2);
            if (clamped > half)
            {
                clamped = half;
            }
            if (clamped <= 0)
            {
                FillRectangle(deviceRect, color);
                return;
            }
            const Int64 squared = clamped * clamped;
            for (Int32 row = 0; row < deviceRect.Height; ++row)
            {
                Int64 inset = 0;
                if (static_cast<Int64>(row) < clamped)
                {
                    const Int64 dy = clamped - row - 1;
                    inset = clamped - IntegerSqrt(squared - dy * dy);
                }
                else if (static_cast<Int64>(row) >= static_cast<Int64>(deviceRect.Height) - clamped)
                {
                    const Int64 dy = row - (static_cast<Int64>(deviceRect.Height) - clamped);
                    inset = clamped - IntegerSqrt(squared - dy * dy);
                }
                const Int64 width = static_cast<Int64>(deviceRect.Width) - 2 * inset;
                if (width <= 0)
                {
                    continue;
                }
                FillRectangle(UiRect(deviceRect.X + static_cast<Int32>(inset),
                                     deviceRect.Y + row,
                                     static_cast<Int32>(width), 1), color);
            }
        }

        /// <summary>填充圆角垂直渐变（逐行插值 + 圆角内缩）。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="top">顶部颜色。</param>
        /// <param name="bottom">底部颜色。</param>
        /// <param name="radius">圆角半径（按短边一半钳制）。</param>
        void FillRoundedVerticalGradient(const UiRect& rect,
                                         const Drawing::Color& top,
                                         const Drawing::Color& bottom,
                                         Int32 radius)
        {
            if (backend != nullptr)
            {
                backend->FillRoundedVerticalGradient(ToDeviceRect(rect), Painted(top),
                                                     bottom, ToDevice(radius));
                return;
            }
            const UiRect deviceRect = ToDeviceRect(rect);
            const Int32 deviceRadius = ToDevice(radius);
            if (deviceRect.Width <= 0 || deviceRect.Height <= 0)
            {
                return;
            }
            DeviceSpaceGuard guard(*this);
            Int32 clamped = deviceRadius;
            const Int32 half = ((deviceRect.Width < deviceRect.Height) ? deviceRect.Width
                                                                       : deviceRect.Height) / 2;
            if (clamped > half)
            {
                clamped = half;
            }
            if (clamped <= 0)
            {
                FillVerticalGradient(deviceRect, top, bottom);
                return;
            }
            const Int32 lastRow = (deviceRect.Height > 1) ? (deviceRect.Height - 1) : 1;
            for (Int32 row = 0; row < deviceRect.Height; ++row)
            {
                const Int32 inset = RoundedInset(row, deviceRect.Height, clamped);
                const Int32 width = deviceRect.Width - 2 * inset;
                if (width <= 0)
                {
                    continue;
                }
                const UInt32 weight = static_cast<UInt32>(
                    (static_cast<Int64>(row) * 255) / lastRow);
                FillRectangle(UiRect(deviceRect.X + inset, deviceRect.Y + row, width, 1),
                              LerpColor(top, bottom, weight));
            }
        }

        /// <summary>绘制圆角矩形描边（按整像素近似，厚度 ≥1）。</summary>
        /// <param name="rect">外框矩形。</param>
        /// <param name="color">描边色。</param>
        /// <param name="radius">外圆角半径。</param>
        /// <param name="thickness">描边厚度（像素）。</param>
        void DrawRoundedRectangleOutline(const UiRect& rect,
                                         const Drawing::Color& color,
                                         Int32 radius, Int32 thickness = 1)
        {
            if (backend != nullptr)
            {
                backend->DrawRoundedRectangleOutline(ToDeviceRect(rect), Painted(color),
                                                     ToDevice(radius), ToDevice(thickness));
                return;
            }
            const UiRect deviceRect = ToDeviceRect(rect);
            const Int32 deviceRadius = ToDevice(radius);
            const Int32 deviceThickness = ToDevice(thickness);
            if (color.IsTransparent() || deviceRect.Width <= 0 || deviceRect.Height <= 0 ||
                deviceThickness <= 0)
            {
                return;
            }
            DeviceSpaceGuard guard(*this);
            Int32 outerRadius = deviceRadius;
            const Int32 half = ((deviceRect.Width < deviceRect.Height) ? deviceRect.Width
                                                                       : deviceRect.Height) / 2;
            if (outerRadius > half)
            {
                outerRadius = half;
            }
            const Int32 t = (deviceThickness > half) ? half : deviceThickness;
            if (t <= 0)
            {
                return;
            }
            if (outerRadius <= 0)
            {
                for (Int32 i = 0; i < t; ++i)
                {
                    const UiRect outline(deviceRect.X + i, deviceRect.Y + i,
                                         deviceRect.Width - 2 * i,
                                         deviceRect.Height - 2 * i);
                    if (outline.Width <= 0 || outline.Height <= 0)
                    {
                        break;
                    }
                    DrawRectangleOutline(outline, color);
                }
                return;
            }
            const Int32 innerWidth = deviceRect.Width - 2 * t;
            const Int32 innerHeight = deviceRect.Height - 2 * t;
            Int32 innerRadius = outerRadius - t;
            if (innerRadius < 0)
            {
                innerRadius = 0;
            }
            const Int32 innerHalf =
                ((innerWidth < innerHeight) ? innerWidth : innerHeight) / 2;
            if (innerRadius > innerHalf)
            {
                innerRadius = innerHalf;
            }
            for (Int32 row = 0; row < deviceRect.Height; ++row)
            {
                const Int32 outerInset =
                    RoundedInset(row, deviceRect.Height, outerRadius);
                const Int32 outerLeft = deviceRect.X + outerInset;
                const Int32 outerRight = deviceRect.X + deviceRect.Width - outerInset;
                if (row < t || row >= deviceRect.Height - t)
                {
                    FillRectangle(UiRect(outerLeft, deviceRect.Y + row,
                                         outerRight - outerLeft, 1),
                                  color);
                    continue;
                }
                const Int32 innerRow = row - t;
                if (innerRow < 0 || innerRow >= innerHeight || innerWidth <= 0)
                {
                    continue;
                }
                const Int32 innerInset =
                    RoundedInset(innerRow, innerHeight, innerRadius);
                const Int32 innerLeft = deviceRect.X + t + innerInset;
                const Int32 innerRight = deviceRect.X + deviceRect.Width - t - innerInset;
                if (innerLeft > outerLeft)
                {
                    FillRectangle(UiRect(outerLeft, deviceRect.Y + row,
                                         innerLeft - outerLeft, 1),
                                  color);
                }
                if (outerRight > innerRight)
                {
                    FillRectangle(UiRect(innerRight, deviceRect.Y + row,
                                         outerRight - innerRight, 1),
                                  color);
                }
            }
        }

        /// <summary>绘制多层柔和阴影（圆角 + 逐层扩张 + 递减 Alpha）。</summary>
        /// <param name="rect">内容矩形。</param>
        /// <param name="color">阴影色（使用其 RGB 与 Alpha 上限）。</param>
        /// <param name="radius">内容圆角半径。</param>
        /// <param name="offsetX">水平偏移。</param>
        /// <param name="offsetY">垂直偏移。</param>
        /// <param name="layers">层数（1..16）。</param>
        void FillSoftShadow(const UiRect& rect, const Drawing::Color& color,
                            Int32 radius, Int32 offsetX, Int32 offsetY,
                            Int32 layers = 6)
        {
            if (backend != nullptr)
            {
                backend->FillSoftShadow(ToDeviceRect(rect), Painted(color),
                                        ToDevice(radius), ToDevice(offsetX),
                                        ToDevice(offsetY), layers);
                return;
            }
            const UiRect deviceRect = ToDeviceRect(rect);
            const Int32 deviceRadius = ToDevice(radius);
            const Int32 deviceOffsetX = ToDevice(offsetX);
            const Int32 deviceOffsetY = ToDevice(offsetY);
            if (color.IsTransparent() || color.IsEmpty() || layers <= 0 ||
                deviceRect.Width <= 0 || deviceRect.Height <= 0)
            {
                return;
            }
            DeviceSpaceGuard guard(*this);
            if (layers > 16)
            {
                layers = 16;
            }
            const Int32 baseAlpha = color.A;
            for (Int32 layer = layers; layer >= 1; --layer)
            {
                const Int32 grow = layer;
                const Int32 alpha =
                    (baseAlpha * (layers - layer + 1)) / (layers * 3);
                if (alpha <= 0)
                {
                    continue;
                }
                const UiRect shadow(deviceRect.X - grow + deviceOffsetX,
                                    deviceRect.Y - grow + deviceOffsetY,
                                    deviceRect.Width + grow * 2,
                                    deviceRect.Height + grow * 2);
                FillRoundedRectangle(
                    shadow,
                    Drawing::Color::FromArgb(alpha, color.R, color.G, color.B),
                    deviceRadius + grow);
            }
        }

        /// <summary>填充任意简单多边形（4× 垂直子采样抗锯齿，奇偶环绕规则）。</summary>
        /// <param name="points">顶点（屏幕坐标）。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="color">填充色。</param>
        void FillPolygon(const UiPoint* points, SizeType count, const Drawing::Color& color)
        {
            std::vector<UiPoint> scaledPoints;
            const UiPoint* source = points;
            if (points != nullptr && count > 0 && deviceScale != 1.0f)
            {
                scaledPoints.resize(count);
                for (SizeType i = 0; i < count; ++i)
                {
                    scaledPoints[i] = UiPoint(ToDevice(points[i].X),
                                              ToDevice(points[i].Y));
                }
                source = scaledPoints.data();
            }
            if (backend != nullptr)
            {
                backend->FillPolygon(source, count, Painted(color));
                return;
            }
            if (source == nullptr || count < 3 || color.IsTransparent() || clip.IsEmpty())
            {
                return;
            }

            Int32 minX = source[0].X;
            Int32 maxX = source[0].X;
            Int32 minY = source[0].Y;
            Int32 maxY = source[0].Y;
            for (SizeType i = 1; i < count; ++i)
            {
                minX = source[i].X < minX ? source[i].X : minX;
                maxX = source[i].X > maxX ? source[i].X : maxX;
                minY = source[i].Y < minY ? source[i].Y : minY;
                maxY = source[i].Y > maxY ? source[i].Y : maxY;
            }
            const UiRect bounds = UiRect(minX, minY, maxX - minX + 1, maxY - minY + 1).Intersect(clip);
            if (bounds.IsEmpty()) { return; }

            const Int32 subSamples = 4;
            const UInt32 argb = color.ToArgb();
            Collections::List<Float32> crossings;
            Collections::List<Byte> coverage;
            coverage.Resize(static_cast<SizeType>(bounds.Width), static_cast<Byte>(0));

            for (Int32 y = bounds.Y; y < bounds.Y + bounds.Height; ++y)
            {
                for (SizeType i = 0; i < coverage.Count(); ++i) { coverage[i] = 0; }
                for (Int32 sub = 0; sub < subSamples; ++sub)
                {
                    const Float32 sampleY = static_cast<Float32>(y) +
                                            (static_cast<Float32>(sub) + 0.5f) /
                                                static_cast<Float32>(subSamples);
                    crossings.Clear();
                    for (SizeType i = 0; i < count; ++i)
                    {
                        const UiPoint& from = source[i];
                        const UiPoint& to = source[(i + 1) % count];
                        if (from.Y == to.Y) { continue; }
                        const Float32 low = from.Y < to.Y ? static_cast<Float32>(from.Y)
                                                          : static_cast<Float32>(to.Y);
                        const Float32 high = from.Y < to.Y ? static_cast<Float32>(to.Y)
                                                           : static_cast<Float32>(from.Y);
                        if (sampleY < low || sampleY >= high) { continue; }
                        const Float32 t = (sampleY - static_cast<Float32>(from.Y)) /
                                          static_cast<Float32>(to.Y - from.Y);
                        crossings.PushBack(static_cast<Float32>(from.X) +
                                           t * static_cast<Float32>(to.X - from.X));
                    }
                    if (crossings.Count() < 2) { continue; }
                    for (SizeType i = 1; i < crossings.Count(); ++i)
                    {
                        const Float32 value = crossings[i];
                        SizeType j = i;
                        while (j > 0 && crossings[j - 1] > value)
                        {
                            crossings[j] = crossings[j - 1];
                            --j;
                        }
                        crossings[j] = value;
                    }
                    for (SizeType i = 0; i + 1 < crossings.Count(); i += 2)
                    {
                        Int32 spanStart = static_cast<Int32>(std::ceil(crossings[i]));
                        Int32 spanEnd = static_cast<Int32>(std::ceil(crossings[i + 1]));
                        if (spanStart < bounds.X) { spanStart = bounds.X; }
                        if (spanEnd > bounds.X + bounds.Width) { spanEnd = bounds.X + bounds.Width; }
                        for (Int32 x = spanStart; x < spanEnd; ++x)
                        {
                            const SizeType index = static_cast<SizeType>(x - bounds.X);
                            const Int32 next = coverage[index] + 256 / subSamples;
                            coverage[index] = static_cast<Byte>(next > 255 ? 255 : next);
                        }
                    }
                }

                UInt32* row = frame.Row(static_cast<SizeType>(y));
                for (Int32 x = bounds.X; x < bounds.X + bounds.Width; ++x)
                {
                    const Byte mask = coverage[static_cast<SizeType>(x - bounds.X)];
                    if (mask == 0) { continue; }
                    const UInt32 alpha = (static_cast<UInt32>(mask) * color.A) / 255u;
                    if (alpha == 0) { continue; }
                    row[static_cast<SizeType>(x)] =
                        BlendPixel(row[static_cast<SizeType>(x)], argb, static_cast<Byte>(alpha));
                }
            }
        }

        /// <summary>绘制图像（最近邻缩放 + 染色 + alpha 混合）。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="pixels">源像素（0xAARRGGBB，行优先）。</param>
        /// <param name="width">源宽。</param>
        /// <param name="height">源高。</param>
        /// <param name="tint">染色（与源色相乘；白色表示原样）。</param>
        void DrawImage(const UiRect& rect, const UInt32* pixels, Int32 width, Int32 height,
                       const Drawing::Color& tint)
        {
            const UiRect deviceRect = ToDeviceRect(rect);
            if (backend != nullptr)
            {
                backend->DrawImage(deviceRect, pixels, width, height, Painted(tint));
                return;
            }
            if (pixels == nullptr || width <= 0 || height <= 0 || deviceRect.Width <= 0 ||
                deviceRect.Height <= 0 || tint.A == 0)
            {
                return;
            }
            const UiRect target = deviceRect.Intersect(clip);
            if (target.IsEmpty()) { return; }
            const UInt32 tintR = tint.R;
            const UInt32 tintG = tint.G;
            const UInt32 tintB = tint.B;
            const UInt32 tintA = tint.A;
            for (Int32 y = target.Y; y < target.Y + target.Height; ++y)
            {
                const Int32 sourceY = ((y - deviceRect.Y) * height) / deviceRect.Height;
                UInt32* row = frame.Row(static_cast<SizeType>(y));
                for (Int32 x = target.X; x < target.X + target.Width; ++x)
                {
                    const Int32 sourceX = ((x - deviceRect.X) * width) / deviceRect.Width;
                    const UInt32 source =
                        pixels[static_cast<SizeType>(sourceY) * static_cast<SizeType>(width) +
                               static_cast<SizeType>(sourceX)];
                    const UInt32 sourceAlpha = (source >> 24) & 0xFFu;
                    if (sourceAlpha == 0) { continue; }
                    const UInt32 r = (((source >> 16) & 0xFFu) * tintR) / 255u;
                    const UInt32 g = (((source >> 8) & 0xFFu) * tintG) / 255u;
                    const UInt32 b = ((source & 0xFFu) * tintB) / 255u;
                    const UInt32 alpha = (sourceAlpha * tintA) / 255u;
                    const UInt32 argb = 0xFF000000u | (r << 16) | (g << 8) | b;
                    row[static_cast<SizeType>(x)] =
                        BlendPixel(row[static_cast<SizeType>(x)], argb, static_cast<Byte>(alpha));
                }
            }
        }

        /// <summary>绘制一条 1 像素宽线段（Bresenham，含两端点）。</summary>
        /// <param name="x0">起点 X。</param>
        /// <param name="y0">起点 Y。</param>
        /// <param name="x1">终点 X。</param>
        /// <param name="y1">终点 Y。</param>
        /// <param name="color">颜色。</param>
        /// <remarks>
        /// 先用 Liang–Barsky 把线段裁到当前裁剪矩形，再走 Bresenham。两件事由此保证：
        /// 一是 INT_MIN→INT_MAX 这类极端坐标不会让差值在 Int32 里溢出；二是循环步数
        /// 被裁剪框尺寸限制，不会因为一条几乎水平的超长线在可见区域外空转。
        /// </remarks>
        void DrawLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1, const Drawing::Color& color)
        {
            x0 = ToDevice(x0);
            y0 = ToDevice(y0);
            x1 = ToDevice(x1);
            y1 = ToDevice(y1);
            if (backend != nullptr) { backend->DrawLine(x0, y0, x1, y1, Painted(color)); return; }
            if (color.IsTransparent() || clip.IsEmpty())
            {
                return;
            }
            const double left = static_cast<double>(clip.X);
            const double top = static_cast<double>(clip.Y);
            const double right = static_cast<double>(clip.X) + clip.Width - 1.0;
            const double bottom = static_cast<double>(clip.Y) + clip.Height - 1.0;
            const double ax = static_cast<double>(x0);
            const double ay = static_cast<double>(y0);
            const double dx = static_cast<double>(x1) - ax;
            const double dy = static_cast<double>(y1) - ay;
            double enter = 0.0;
            double exit = 1.0;
            const auto clipEdge = [&enter, &exit](double p, double q) noexcept -> bool
            {
                if (p == 0.0)
                {
                    return q >= 0.0;
                }
                const double ratio = q / p;
                if (p < 0.0)
                {
                    if (ratio > exit) { return false; }
                    if (ratio > enter) { enter = ratio; }
                }
                else
                {
                    if (ratio < enter) { return false; }
                    if (ratio < exit) { exit = ratio; }
                }
                return true;
            };
            if (!clipEdge(-dx, ax - left) || !clipEdge(dx, right - ax) ||
                !clipEdge(-dy, ay - top) || !clipEdge(dy, bottom - ay))
            {
                return;
            }
            Int64 px = static_cast<Int64>(std::llround(ax + enter * dx));
            Int64 py = static_cast<Int64>(std::llround(ay + enter * dy));
            const Int64 ex = static_cast<Int64>(std::llround(ax + exit * dx));
            const Int64 ey = static_cast<Int64>(std::llround(ay + exit * dy));
            const Int64 spanX = (ex > px) ? (ex - px) : (px - ex);
            const Int64 spanY = -((ey > py) ? (ey - py) : (py - ey));
            const Int64 sx = (px < ex) ? 1 : -1;
            const Int64 sy = (py < ey) ? 1 : -1;
            Int64 error = spanX + spanY;
            for (;;)
            {
                FillRectangle(UiRect(static_cast<Int32>(px), static_cast<Int32>(py), 1, 1), color);
                if (px == ex && py == ey)
                {
                    break;
                }
                const Int64 doubled = 2 * error;
                if (doubled >= spanY)
                {
                    error += spanY;
                    px += sx;
                }
                if (doubled <= spanX)
                {
                    error += spanX;
                    py += sy;
                }
            }
        }

        /// <summary>填充椭圆（内切于给定矩形）。</summary>
        /// <param name="rect">外接矩形。</param>
        /// <param name="color">填充色。</param>
        /// <remarks>逐行按椭圆方程计算跨度，边缘不做抗锯齿（与本模块整数像素风格一致）。</remarks>
        void FillEllipse(const UiRect& rect, const Drawing::Color& color)
        {
            const UiRect deviceRect = ToDeviceRect(rect);
            if (backend != nullptr) { backend->FillEllipse(deviceRect, Painted(color)); return; }
            if (color.IsTransparent() || deviceRect.Width <= 0 || deviceRect.Height <= 0)
            {
                return;
            }
            DeviceSpaceGuard guard(*this);
            const double radiusX = static_cast<double>(deviceRect.Width) / 2.0;
            const double radiusY = static_cast<double>(deviceRect.Height) / 2.0;
            const double centerY = static_cast<double>(deviceRect.Y) + radiusY;
            const double radiusSquared = radiusY * radiusY;
            for (Int32 row = 0; row < deviceRect.Height; ++row)
            {
                const double dy = (static_cast<double>(deviceRect.Y + row) + 0.5) - centerY;
                const double ratio = 1.0 - (dy * dy) / radiusSquared;
                if (ratio <= 0.0)
                {
                    continue;
                }
                const Int32 halfSpan = static_cast<Int32>(radiusX * std::sqrt(ratio));
                const Int32 width = halfSpan * 2;
                if (width <= 0)
                {
                    continue;
                }
                FillRectangle(UiRect(deviceRect.X + (deviceRect.Width - width) / 2,
                                     deviceRect.Y + row, width, 1), color);
            }
        }

        /// <summary>抗锯齿椭圆（4x4 子采样覆盖率；High DPI 下按设备像素采样）。</summary>
        /// <param name="rect">外接矩形（逻辑坐标）。</param>
        /// <param name="color">填充色。</param>
        /// <remarks>
        /// 与 <c>FillEllipse</c> 的整数跨度不同，边缘像素按实际覆盖率与背景混合，
        /// 因此曲线不会出现阶梯。内部像素覆盖率为 100%，颜色保持纯色。
        /// 硬件后端没有覆盖率采样，退化为普通椭圆。
        /// </remarks>
        void FillEllipseAA(const UiRect& rect, const Drawing::Color& color)
        {
            const UiRect device = ToDeviceRect(rect);
            if (backend != nullptr) { backend->FillEllipse(device, Painted(color)); return; }
            if (color.IsTransparent() || device.Width <= 0 || device.Height <= 0) { return; }
            DeviceSpaceGuard guard(*this);
            const Float64 centerX = static_cast<Float64>(device.X) + device.Width * 0.5;
            const Float64 centerY = static_cast<Float64>(device.Y) + device.Height * 0.5;
            const Float64 radiusX = device.Width * 0.5;
            const Float64 radiusY = device.Height * 0.5;
            FillCoverageRect(device, color, [=](Float64 px, Float64 py)
            {
                const Float64 dx = (px - centerX) / radiusX;
                const Float64 dy = (py - centerY) / radiusY;
                return dx * dx + dy * dy <= 1.0;
            });
        }

        /// <summary>抗锯齿圆角矩形（角落按四分之一圆覆盖率混合）。</summary>
        /// <param name="rect">目标矩形（逻辑坐标）。</param>
        /// <param name="color">填充色。</param>
        /// <param name="radius">圆角半径（逻辑像素）。</param>
        void FillRoundedRectangleAA(const UiRect& rect, const Drawing::Color& color,
                                    Int32 radius)
        {
            const UiRect device = ToDeviceRect(rect);
            const Int32 deviceRadius = ToDevice(radius);
            if (backend != nullptr)
            {
                backend->FillRoundedRectangle(device, Painted(color), deviceRadius);
                return;
            }
            if (color.IsTransparent() || device.Width <= 0 || device.Height <= 0) { return; }
            DeviceSpaceGuard guard(*this);
            if (deviceRadius <= 0)
            {
                FillRectangle(device, color);
                return;
            }
            const Int32 half = (device.Width < device.Height ? device.Width : device.Height) / 2;
            const Float64 r = deviceRadius > half ? static_cast<Float64>(half)
                                                  : static_cast<Float64>(deviceRadius);
            const Float64 left = static_cast<Float64>(device.X);
            const Float64 top = static_cast<Float64>(device.Y);
            const Float64 right = static_cast<Float64>(device.X + device.Width);
            const Float64 bottom = static_cast<Float64>(device.Y + device.Height);
            FillCoverageRect(device, color, [=](Float64 px, Float64 py)
            {
                if (px < left || px > right || py < top || py > bottom) { return false; }
                const Float64 nearLeft = left + r - px;
                const Float64 nearRight = px - (right - r);
                const Float64 nearTop = top + r - py;
                const Float64 nearBottom = py - (bottom - r);
                const Float64 dx = nearLeft > nearRight ? nearLeft : nearRight;
                const Float64 dy = nearTop > nearBottom ? nearTop : nearBottom;
                if (dx <= 0.0 || dy <= 0.0) { return true; }
                return dx * dx + dy * dy <= r * r;
            });
        }

        /// <summary>抗锯齿直线（1 设备像素宽，按到线段的距离采样覆盖率）。</summary>
        /// <param name="x0">起点 X（逻辑）。</param>
        /// <param name="y0">起点 Y。</param>
        /// <param name="x1">终点 X。</param>
        /// <param name="y1">终点 Y。</param>
        /// <param name="color">颜色。</param>
        void DrawLineAA(Int32 x0, Int32 y0, Int32 x1, Int32 y1,
                        const Drawing::Color& color)
        {
            const Int32 dx0 = ToDevice(x0);
            const Int32 dy0 = ToDevice(y0);
            const Int32 dx1 = ToDevice(x1);
            const Int32 dy1 = ToDevice(y1);
            if (backend != nullptr) { backend->DrawLine(dx0, dy0, dx1, dy1, Painted(color)); return; }
            if (color.IsTransparent()) { return; }
            DeviceSpaceGuard guard(*this);
            const Int32 minX = (dx0 < dx1 ? dx0 : dx1) - 1;
            const Int32 minY = (dy0 < dy1 ? dy0 : dy1) - 1;
            const Int32 maxX = (dx0 > dx1 ? dx0 : dx1) + 1;
            const Int32 maxY = (dy0 > dy1 ? dy0 : dy1) + 1;
            const Float64 ax = static_cast<Float64>(dx0);
            const Float64 ay = static_cast<Float64>(dy0);
            const Float64 bx = static_cast<Float64>(dx1);
            const Float64 by = static_cast<Float64>(dy1);
            const Float64 spanX = bx - ax;
            const Float64 spanY = by - ay;
            const Float64 lengthSquared = spanX * spanX + spanY * spanY;
            FillCoverageRect(UiRect(minX, minY, maxX - minX + 1, maxY - minY + 1), color,
                             [=](Float64 px, Float64 py)
            {
                Float64 t = 0.0;
                if (lengthSquared > 0.0)
                {
                    t = ((px - ax) * spanX + (py - ay) * spanY) / lengthSquared;
                    t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
                }
                const Float64 ex = px - (ax + spanX * t);
                const Float64 ey = py - (ay + spanY * t);
                return ex * ex + ey * ey <= 0.25;
            });
        }

        /// <summary>垂直线性渐变填充。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="top">顶边颜色。</param>
        /// <param name="bottom">底边颜色。</param>
        /// <remarks>逐行线性插值（含 Alpha），每行内部是纯色，因此长条渐变会出现轻微色带。</remarks>
        void FillVerticalGradient(const UiRect& rect, const Drawing::Color& top,
                                  const Drawing::Color& bottom)
        {
            const UiRect deviceRect = ToDeviceRect(rect);
            if (backend != nullptr)
            {
                backend->FillVerticalGradient(deviceRect, Painted(top),
                                              Painted(bottom));
                return;
            }
            if (deviceRect.Width <= 0 || deviceRect.Height <= 0)
            {
                return;
            }
            DeviceSpaceGuard guard(*this);
            const Int32 lastRow = (deviceRect.Height > 1) ? (deviceRect.Height - 1) : 1;
            for (Int32 row = 0; row < deviceRect.Height; ++row)
            {
                const UInt32 weight = static_cast<UInt32>(
                    (static_cast<Int64>(row) * 255) / lastRow);
                FillRectangle(UiRect(deviceRect.X, deviceRect.Y + row,
                                     deviceRect.Width, 1),
                              LerpColor(top, bottom, weight));
            }
        }

    private:
        /// <summary>4x4 子采样覆盖率填充（输入已是设备空间）。</summary>
        /// <param name="device">设备空间外接矩形。</param>
        /// <param name="color">颜色（Alpha 会与覆盖率相乘）。</param>
        /// <param name="inside">子采样点是否在形状内。</param>
        template <typename InsideTest>
        void FillCoverageRect(const UiRect& device, const Drawing::Color& color,
                              InsideTest inside)
        {
            const UiRect target = device.Intersect(clip);
            if (target.IsEmpty()) { return; }
            constexpr Int32 Samples = 4;
            constexpr Int32 Total = Samples * Samples;
            const UInt32 argb = color.ToArgb();
            const UInt32 colorAlpha = color.A;
            for (Int32 y = target.Y; y < target.Y + target.Height; ++y)
            {
                UInt32* row = frame.Row(static_cast<SizeType>(y));
                for (Int32 x = target.X; x < target.X + target.Width; ++x)
                {
                    Int32 hits = 0;
                    for (Int32 sy = 0; sy < Samples; ++sy)
                    {
                        const Float64 py = static_cast<Float64>(y) +
                                           (sy + 0.5) / Samples;
                        for (Int32 sx = 0; sx < Samples; ++sx)
                        {
                            const Float64 px = static_cast<Float64>(x) +
                                               (sx + 0.5) / Samples;
                            if (inside(px, py)) { ++hits; }
                        }
                    }
                    if (hits <= 0) { continue; }
                    const UInt32 coverage = static_cast<UInt32>(hits) * 255u / Total;
                    const UInt32 alpha = coverage * colorAlpha / 255u;
                    row[x] = BlendPixel(row[x], argb, static_cast<UInt8>(alpha));
                }
            }
        }

        /// <summary>在组合绘制期间临时关闭坐标缩放，避免内部调用二次缩放。</summary>
        class DeviceSpaceGuard final
        {
        public:
            /// <summary>进入设备空间。</summary>
            /// <param name="context">渲染上下文。</param>
            explicit DeviceSpaceGuard(RenderContext& context) noexcept
                : target(context), previous(context.deviceScale)
            {
                target.deviceScale = 1.0f;
            }
            /// <summary>恢复原缩放。</summary>
            ~DeviceSpaceGuard()
            {
                target.deviceScale = previous;
            }
            /// <summary>函数 <c>DeviceSpaceGuard</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const DeviceSpaceGuard&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            DeviceSpaceGuard(const DeviceSpaceGuard&) = delete;
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const DeviceSpaceGuard&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            DeviceSpaceGuard& operator=(const DeviceSpaceGuard&) = delete;

        private:
            RenderContext& target;
            Float32 previous;
        };

        /// <summary>逻辑 X → 设备 X（含 Viewbox 变换与 High DPI）。</summary>
        [[nodiscard]] Int32 ToDeviceX(Int32 value) const noexcept
        {
            return static_cast<Int32>(std::lround(
                (static_cast<double>(viewOffsetX) + static_cast<double>(value) * viewScale) *
                deviceScale));
        }

        /// <summary>逻辑 Y → 设备 Y。</summary>
        [[nodiscard]] Int32 ToDeviceY(Int32 value) const noexcept
        {
            return static_cast<Int32>(std::lround(
                (static_cast<double>(viewOffsetY) + static_cast<double>(value) * viewScale) *
                deviceScale));
        }

        /// <summary>逻辑长度 → 设备长度（缩放倍数；不含平移）。</summary>
        [[nodiscard]] Int32 ToDevice(Int32 value) const noexcept
        {
            if (deviceScale == 1.0f && viewScale == 1.0f)
            {
                return value;
            }
            return static_cast<Int32>(std::lround(
                static_cast<double>(value) * viewScale * deviceScale));
        }

        /// <summary>逻辑矩形 → 设备矩形（四边分别取整，避免相邻矩形缝隙）。</summary>
        [[nodiscard]] UiRect ToDeviceRect(const UiRect& rect) const noexcept
        {
            if (deviceScale == 1.0f && viewScale == 1.0f && viewOffsetX == 0 &&
                viewOffsetY == 0)
            {
                return rect;
            }
            const Int32 left = ToDeviceX(rect.X);
            const Int32 top = ToDeviceY(rect.Y);
            const Int32 right = ToDeviceX(rect.X + rect.Width);
            const Int32 bottom = ToDeviceY(rect.Y + rect.Height);
            return UiRect(left, top, right - left, bottom - top);
        }

        /// <summary>圆角矩形在某一行的左右内缩量。</summary>
        /// <param name="row">行号（0 起）。</param>
        /// <param name="height">矩形高度。</param>
        /// <param name="radius">圆角半径（已钳制）。</param>
        /// <returns>该行左右各需内缩的像素数。</returns>
        [[nodiscard]] static Int32 RoundedInset(Int32 row, Int32 height,
                                                Int32 radius) noexcept
        {
            if (radius <= 0 || height <= 0)
            {
                return 0;
            }
            const Int64 r = radius;
            const Int64 squared = r * r;
            if (row < radius)
            {
                const Int64 dy = r - row - 1;
                return static_cast<Int32>(r - IntegerSqrt(squared - dy * dy));
            }
            if (row >= height - radius)
            {
                const Int64 dy = row - (static_cast<Int64>(height) - r);
                return static_cast<Int32>(r - IntegerSqrt(squared - dy * dy));
            }
            return 0;
        }

        /// <summary>整数平方根（向下取整）；负数返回 0。</summary>
        /// <param name="value">被开方数。</param>
        /// <returns>整数平方根。</returns>
        [[nodiscard]] static Int64 IntegerSqrt(Int64 value) noexcept
        {
            if (value <= 0)
            {
                return 0;
            }
            Int64 result = 0;
            while ((result + 1) * (result + 1) <= value)
            {
                ++result;
            }
            return result;
        }

        /// <summary>按权重插值两个颜色（含 Alpha）。</summary>
        /// <param name="from">权重 0 时的颜色。</param>
        /// <param name="to">权重 255 时的颜色。</param>
        /// <param name="weight">权重（0..255）。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] static Drawing::Color LerpColor(const Drawing::Color& from,
                                                     const Drawing::Color& to,
                                                     UInt32 weight) noexcept
        {
            const UInt32 inverse = 255u - weight;
            const UInt32 alpha = (static_cast<UInt32>(from.A) * inverse +
                                  static_cast<UInt32>(to.A) * weight) / 255u;
            const UInt32 red = (static_cast<UInt32>(from.R) * inverse +
                                static_cast<UInt32>(to.R) * weight) / 255u;
            const UInt32 green = (static_cast<UInt32>(from.G) * inverse +
                                  static_cast<UInt32>(to.G) * weight) / 255u;
            const UInt32 blue = (static_cast<UInt32>(from.B) * inverse +
                                 static_cast<UInt32>(to.B) * weight) / 255u;
            return Drawing::Color::FromArgb(static_cast<Int32>(alpha), static_cast<Int32>(red),
                                           static_cast<Int32>(green), static_cast<Int32>(blue));
        }

        /// <summary>用外部字体源绘制 UTF-8 文本（覆盖度按 alpha 混合，支持整数倍缩放）。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="x">起始笔位置 X。</param>
        /// <param name="y">字形顶 Y。</param>
        /// <param name="color">文本色。</param>
        /// <param name="safeScale">已归一化的缩放倍数（≥1）。</param>
        /// <returns>终点 X。</returns>
        Int32 DrawTextWithFace(const StringView& text, Int32 x, Int32 y,
                               const Drawing::Color& color, Int32 safeScale)
        {
            Int32 penX = x;
            // 覆盖度行序是屏幕方向（第 0 行为字形顶），字形纵向位置由各自的 OffsetY 给出
            // （相对基线、向上为负）。用「基线 + OffsetY」而不是「基线 − 高度」，
            // 否则下伸部（g/q/p）会被抬到基线上、破折号与引号会整体下沉。
            // 基线随 FontScale 一起缩放；只缩字形不缩基线会让大字号文本整体上移、被裁掉顶部。
            // 优先换用按目标像素尺寸栅格化的字体；换不到才退回块缩放
            const IGuiFontFace* face = fontFace->ForScale(safeScale);
            const Int32 drawScale = face != fontFace ? 1 : safeScale;
            // 极性校正：浅字在深底要加粗才不显虚，深字在浅底要收细才不糊。
            // 统一 gamma 会把两种情形混为一谈，这里按前景亮度二选一。
            const Float32 luminance = 0.2126f * color.R + 0.7152f * color.G + 0.0722f * color.B;
            const Byte* alphaTable = TextAlphaTable(luminance > 127.5f);
            const Int32 baselineY = y + face->Ascent() * drawScale;
            SizeType index = 0;
            while (index < text.Length())
            {
                SizeType consumed = 0;
                const UInt32 codePoint =
                    DecodeUtf8CodePoint(StringView(text.Data() + index, text.Length() - index), consumed);
                index += (consumed == 0 ? 1 : consumed);

                IGuiFontFace::Glyph glyph;
                if (!face->GetGlyph(codePoint, glyph) && !face->GetGlyph(0x3Fu, glyph))
                {
                    penX += 6 * drawScale;
                    continue;
                }
                if (glyph.Coverage == nullptr)
                {
                    penX += glyph.Advance * drawScale;
                    continue;
                }

                for (Int32 row = 0; row < glyph.Height; ++row)
                {
                    const Byte* source = glyph.Coverage + row * glyph.Stride;
                    for (Int32 column = 0; column < glyph.Width; ++column)
                    {
                        if (source[column] == 0) { continue; }
                        const UInt32 alpha = alphaTable[static_cast<UInt32>(source[column]) *
                                                        static_cast<UInt32>(color.A) / 255u];
                        const UInt32 argb = color.ToArgb();
                        for (Int32 dy = 0; dy < drawScale; ++dy)
                        {
                            const Int32 targetY =
                                baselineY + glyph.OffsetY * drawScale + row * drawScale + dy;
                            if (targetY < clip.Y || targetY >= clip.Y + clip.Height) { continue; }
                            UInt32* rowPixels = frame.Row(static_cast<SizeType>(targetY));
                            for (Int32 dx = 0; dx < drawScale; ++dx)
                            {
                                const Int32 targetX =
                                    penX + (column + glyph.OffsetX) * drawScale + dx;
                                if (targetX < clip.X || targetX >= clip.X + clip.Width) { continue; }
                                rowPixels[static_cast<SizeType>(targetX)] =
                                    BlendPixel(rowPixels[static_cast<SizeType>(targetX)], argb,
                                               static_cast<Byte>(alpha));
                            }
                        }
                    }
                }
                penX += glyph.Advance * drawScale;
            }
            return penX;
        }

        /// <summary>alpha 混合单个像素（会先乘上当前累计不透明度）。</summary>
        /// <param name="dst">目标像素（0xAARRGGBB）。</param>
        /// <param name="src">源像素。</param>
        /// <param name="alpha">源 alpha（0..255）。</param>
        /// <returns>混合后像素。</returns>
        [[nodiscard]] UInt32 BlendPixel(UInt32 dst, UInt32 src, UInt8 alpha) const noexcept
        {
            UInt32 effectiveAlpha = alpha;
            if (opacity < 1.0f)
            {
                effectiveAlpha = static_cast<UInt32>(
                    static_cast<Float32>(alpha) * opacity + 0.5f);
            }
            const UInt32 dstR = (dst >> 16) & 0xFFu;
            const UInt32 dstG = (dst >> 8) & 0xFFu;
            const UInt32 dstB = dst & 0xFFu;
            const UInt32 srcR = (src >> 16) & 0xFFu;
            const UInt32 srcG = (src >> 8) & 0xFFu;
            const UInt32 srcB = src & 0xFFu;
            const UInt32 a = effectiveAlpha;
            const UInt32 r = (srcR * a + dstR * (255u - a)) / 255u;
            const UInt32 g = (srcG * a + dstG * (255u - a)) / 255u;
            const UInt32 b = (srcB * a + dstB * (255u - a)) / 255u;
            return 0xFF000000u | (r << 16) | (g << 8) | b;
        }

        /// <summary>把累计不透明度乘进颜色 Alpha（后端转发用）。</summary>
        /// <param name="color">原颜色。</param>
        /// <returns>应用不透明度后的颜色。</returns>
        [[nodiscard]] Drawing::Color Painted(const Drawing::Color& color) const
        {
            if (opacity >= 1.0f || color.A == 0) { return color; }
            const UInt32 alpha = static_cast<UInt32>(
                static_cast<Float32>(color.A) * opacity + 0.5f);
            return Drawing::Color::FromArgb((alpha << 24) | (color.ToArgb() & 0x00FFFFFFu));
        }

        /// <summary>保存 <c>frame</c> 的状态；类型与取值范围见声明。</summary>
        Imaging::Image<UInt32>& frame;
        /// <summary>保存 <c>clip</c> 的状态；类型与取值范围见声明。</summary>
        UiRect clip;
        /// <summary>保存 <c>clipStack</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<UiRect> clipStack;
        /// <summary>外部字体源；为空时使用内嵌 5x7 点阵。</summary>
        const IGuiFontFace* fontFace = nullptr;
        /// <summary>绘制后端；为空时直接写入像素缓冲。</summary>
        IGuiRenderBackend* backend = nullptr;
        /// <summary>逻辑像素到设备像素的缩放（High DPI）。</summary>
        Float32 deviceScale = 1.0f;
        /// <summary>累计不透明度（元素树渲染时写入；软件混合与后端转发统一应用）。</summary>
        Float32 opacity = 1.0f;
        /// <summary>逻辑字体（High DPI 下布局/度量使用，绘制仍用 fontFace）。</summary>
        const IGuiFontFace* logicalFace = nullptr;
        /// <summary>本帧文本绘制调用次数（性能观测用）。</summary>
        UInt64 textDrawCount = 0;
        /// <summary>当前子视图缩放与平移（Viewbox）。</summary>
        Float32 viewScale = 1.0f;
        Int32 viewOffsetX = 0;
        Int32 viewOffsetY = 0;
        /// <summary>嵌套变换栈。</summary>
        Float32 viewScaleStack[8] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
        Int32 viewOffsetXStack[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        Int32 viewOffsetYStack[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        Int32 viewDepth = 0;
    };
}  // namespace ASL::Gui
