#pragma once

// ============================================================================
//  ASL/Gui/GuiXaml.h
//  XAML → ASL GUI 对象图（XAML 子集加载器）
//
//  支持的 XAML 子集
//  --------------------------------------------------------------------------
//  * 元素：StackPanel / Grid / Canvas / WrapPanel / DockPanel / UniformGrid /
//    Border / TextBlock / Button / TextBox / CheckBox / RadioButton / ComboBox /
//    ProgressBar / Slider / Image / EllipseShape / RectangleShape 等；
//  * 特性：Name / x:Name / Width / Height / Margin / Padding / Background /
//    Foreground / BorderBrush / BorderThickness / CornerRadius / Text / Content /
//    Orientation / HorizontalAlignment / VerticalAlignment / Opacity 等；
//  * 标记扩展：{StaticResource Key} / {DynamicResource Key}（颜色或字符串）；
//  * 样式资源与事件绑定由同目录的扩展头增量接入。
//
//  设计取舍：不实现完整 XAML 规范（无依赖属性/反射/XAML 编译器），
//  用**控件工厂 + 属性 setter 注册表**把 XAML 名字映射到既有 C++ 控件，
//  这样新增控件只需注册一次，不需要改解析器。
// ============================================================================

#ifndef ASL_GUI_GUIXAML_H
#define ASL_GUI_GUIXAML_H

#include "Gui.h"
#include "GuiTemplates.h"
#include "GuiTables.h"
#include "GuiDatePicker.h"
#include "GuiShapes.h"
#include "GuiWidgets.h"
#include "GuiDataDisplay.h"

#include "../Collections/Dictionary.h"
#include "../Xml/Linq/XDocument.h"
#include "../IO/File.h"
#include "GuiDataBinding.h"
#include "GuiFontService.h"

#include <functional>
#include <unordered_map>

namespace ASL::Gui
{
    /// <summary>XAML 加载上下文：资源、错误与扩展点。</summary>
    struct XamlContext;

    /// <summary>把一个 XAML 属性setter应用到元素（定义见 XamlPropertyBinder 之后）。</summary>
    bool ApplyXamlProperty(UiElement& element, const String& name,
                           const String& value, XamlContext& context);

    /// <summary>一条 XAML 数据绑定：源属性变化时重新写回控件属性。</summary>
    class XamlBinding final
    {
    public:
        /// <summary>构造 <c>XamlBinding</c>：按参数初始化实例。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <param name="target">输入参数 <c>target</c>。</param>
        /// <param name="property">输入参数 <c>property</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="path">输入参数 <c>path</c>。</param>
        /// <param name="twoWay">输入参数 <c>twoWay</c>。</param>
        XamlBinding(XamlContext& context, UiElement& target, String property,
                    ObservableObject& source, String path, bool twoWay = false)
            : context(context), target(&target), property(std::move(property)),
              source(&source), path(std::move(path))
        {
            token = this->source->AddPropertyChangedHandler(
                [this](const ObservableObject&, StringView changed)
                {
                    if (changed.IsEmpty() || changed == StringView(this->path)) { Refresh(); }
                });
            sourceDestroyToken = this->source->Destroying.Add(
                [this] { sourceAlive = false; });
            targetDestroyToken = this->target->Destroying.Add(
                [this] { targetAlive = false; });
            Refresh();
            if (twoWay)
            {
                // 目前双向只覆盖 TextBox.Text：控件编辑回写视图模型
                auto* box = dynamic_cast<TextBox*>(this->target);
                if (box != nullptr && this->property == String("Text"))
                {
                    textToken = box->AddTextChangedHandler(
                        [this](TextBox& changedBox)
                        {
                            if (updatingFromSource) { return; }
                            (void)this->source->TrySetProperty(
                                StringView(this->path),
                                StringView(changedBox.Text.View()));
                        });
                    twoWayActive = true;
                }
                else if (auto* split = dynamic_cast<SplitView*>(this->target))
                {
                    if (this->property == String("IsPaneOpen"))
                    {
                        splitToken = split->PaneOpenChanged.Add(
                            [this](SplitView& changed)
                            {
                                if (updatingFromSource) { return; }
                                const String value(changed.IsPaneOpen ? "True" : "False");
                                (void)this->source->TrySetProperty(
                                    StringView(this->path), StringView(value.View()));
                            });
                        splitTwoWayActive = true;
                    }
                }
                else if (auto* navigation = dynamic_cast<NavigationView*>(this->target))
                {
                    if (this->property == String("IsPaneOpen"))
                    {
                        navigationToken = navigation->PaneOpenChanged.Add(
                            [this](NavigationView& changed)
                            {
                                if (updatingFromSource) { return; }
                                const String value(changed.IsPaneOpen ? "True" : "False");
                                (void)this->source->TrySetProperty(
                                    StringView(this->path), StringView(value.View()));
                            });
                        navigationTwoWayActive = true;
                    }
                }
            }
        }

        /// <summary>函数 <c>~XamlBinding</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~XamlBinding()
        {
            if (sourceAlive && source != nullptr)
            {
                (void)source->RemovePropertyChangedHandler(token);
                (void)source->Destroying.Remove(sourceDestroyToken);
            }
            if (targetAlive)
            {
                (void)target->Destroying.Remove(targetDestroyToken);
            }
            if (!targetAlive) { return; }
            if (twoWayActive)
            {
                if (auto* box = dynamic_cast<TextBox*>(target))
                {
                    (void)box->RemoveTextChangedHandler(textToken);
                }
            }
            if (splitTwoWayActive)
            {
                if (auto* split = dynamic_cast<SplitView*>(target))
                {
                    (void)split->PaneOpenChanged.Remove(splitToken);
                }
            }
            if (navigationTwoWayActive)
            {
                if (auto* navigation = dynamic_cast<NavigationView*>(target))
                {
                    (void)navigation->PaneOpenChanged.Remove(navigationToken);
                }
            }
        }

        /// <summary>构造 <c>XamlBinding</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const XamlBinding&amp;</c>。</param>
        XamlBinding(const XamlBinding&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const XamlBinding&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        XamlBinding& operator=(const XamlBinding&) = delete;

        /// <summary>函数 <c>Property</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const String& Property() const noexcept { return property; }
        /// <summary>函数 <c>Path</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const String& Path() const noexcept { return path; }
        /// <summary>函数 <c>Target</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* Target() const noexcept { return target; }

        /// <summary>函数 <c>Refresh</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Refresh()
        {
            if (source == nullptr || target == nullptr) { return; }
            String value;
            if (property == String("Command"))
            {
                GuiCommand command;
                if (!source->TryGetCommand(StringView(path), command)) { return; }
                if (auto* button = dynamic_cast<Button*>(target))
                {
                    button->Command = command;
                }
                return;
            }
            if (!source->TryGetProperty(StringView(path), value))
            {
                return;   // 绑定路径不存在：保持控件当前值，不报错中断构建
            }
            updatingFromSource = true;
            (void)ApplyXamlProperty(*target, property, value, context);
            updatingFromSource = false;
        }

    private:
        XamlContext& context;
        UiElement* target = nullptr;
        String property;
        ObservableObject* source = nullptr;
        String path;
        ObservableObject::Token token{};
        TextBox::TextChangedToken textToken{};
        SplitView::PaneOpenChangedToken splitToken{};
        NavigationView::PaneOpenChangedToken navigationToken{};
        bool twoWayActive = false;
        bool splitTwoWayActive = false;
        bool navigationTwoWayActive = false;
        bool sourceAlive = true;
        bool targetAlive = true;
        ObservableObject::Token sourceDestroyToken{};
        DelegateList<void()>::Token targetDestroyToken{};
        bool updatingFromSource = false;
    };

    /// <summary>解析 {Binding Path} / {Binding Path=X, Mode=TwoWay}。</summary>
    /// <param name="text">属性值。</param>
    /// <param name="path">输出属性名。</param>
    /// <param name="twoWay">输出是否双向。</param>
    /// <returns>是绑定表达式返回 true。</returns>
    [[nodiscard]] inline bool TryParseBindingEx(const String& text, String& path, bool& twoWay)
    {
        const String prefix("{Binding");
        if (!text.StartsWith(prefix) || !text.EndsWith(String("}"))) { return false; }
        String body(text.Data() + prefix.Length(), text.Length() - prefix.Length() - 1);
        body = body.Trim();
        twoWay = false;
        // 形如 "Path=Title, Mode=TwoWay"：逐段解析
        SizeType start = 0;
        while (start <= body.Length())
        {
            SizeType comma = body.IndexOf(',', start);
            const SizeType end = (comma == InvalidIndex) ? body.Length() : comma;
            String part(body.Data() + start, end - start);
            part = part.Trim();
            const String modeKey("Mode=");
            const String pathKey("Path=");
            if (part.StartsWith(modeKey))
            {
                String mode(part.Data() + modeKey.Length(),
                            part.Length() - modeKey.Length());
                mode = mode.Trim();
                twoWay = (mode == String("TwoWay") || mode == String("twoWay"));
            }
            else if (!part.IsEmpty() && !part.StartsWith(pathKey))
            {
                path = part;   // 裸属性名
            }
            else if (part.StartsWith(pathKey))
            {
                String value(part.Data() + pathKey.Length(),
                             part.Length() - pathKey.Length());
                path = value.Trim();
            }
            if (comma == InvalidIndex) { break; }
            start = comma + 1;
        }
        return !path.IsEmpty();
    }

    /// <summary>解析 {Binding Path}（单向）。</summary>
    [[nodiscard]] inline bool TryParseBinding(const String& text, String& path)
    {
        bool twoWay = false;
        return TryParseBindingEx(text, path, twoWay);
    }

    /// <summary>类型 <c>XamlContext</c>：职责与用法见下列公开成员。</summary>
    struct XamlContext final
    {
        /// <summary>数据绑定源（{Binding X} 从这里读取）。</summary>
        ObservableObject* DataContext = nullptr;
        /// <summary>本上下文创建的绑定（生命周期与上下文一致）。</summary>
        std::vector<Memory::SharedPointer<XamlBinding>> Bindings;
        /// <summary>命令表：XAML 的 Command="名字" 从这里取函数。</summary>
        Collections::Dictionary<String, GuiCommand> Commands;

        /// <summary>注册可绑定函数。</summary>
        /// <param name="name">命令名。</param>
        /// <param name="command">命令。</param>
        /// <returns>成功返回 true。</returns>
        bool RegisterCommand(String name, GuiCommand command)
        {
            Commands.InsertOrAssign(std::move(name), std::move(command));
            return true;
        }
        /// <summary>解析期使用的资源字典（可为空）。</summary>
        ResourceDictionary* Resources = nullptr;
        /// <summary>解析期使用的样式表（可为空）。</summary>
        StyleSheet* Styles = nullptr;
        /// <summary>亮/暗双套样式（解析 &lt;Styles Theme="..."/&gt; 时使用）。</summary>
        ThemeStyleSet* ThemeStyles = nullptr;
        /// <summary>外链样式文件的相对基准目录。</summary>
        String BasePath;
        /// <summary>解析/应用过程中收集的错误信息。</summary>
        Collections::List<String> Errors;
        /// <summary>是否把未知属性当作错误（默认 true）。</summary>
        bool StrictProperties = true;
        /// <summary>解析期记录的事件绑定（控件 + 处理器名）。</summary>
        struct EventBinding
        {
            /// <summary>字段 <c>Element</c>：保存所属类型的状态。</summary>
            UiElement* Element = nullptr;
            /// <summary>字段 <c>Handler</c>：保存所属类型的状态。</summary>
            String Handler;
            /// <summary>字段 <c>Event</c>：保存所属类型的状态。</summary>
            String Event;
        };
        /// <summary>待绑定的事件列表。</summary>
        Collections::List<EventBinding> EventBindings;

        /// <summary>子元素附着到父容器后才生效的布局提示（Grid/Dock/Canvas）。</summary>
        struct LayoutHint
        {
            /// <summary>Grid 单元格。</summary>
            SizeType Column = 0;
            /// <summary>字段 <c>Row</c>：保存所属类型的状态。</summary>
            SizeType Row = 0;
            /// <summary>字段 <c>ColumnSpan</c>：保存所属类型的状态。</summary>
            SizeType ColumnSpan = 1;
            /// <summary>字段 <c>RowSpan</c>：保存所属类型的状态。</summary>
            SizeType RowSpan = 1;
            /// <summary>是否显式给了 Grid 单元格。</summary>
            bool HasCell = false;
            /// <summary>DockPanel 停靠方向。</summary>
            UiDock Dock = UiDock::Left;
            /// <summary>是否显式给了 Dock。</summary>
            bool HasDock = false;
            /// <summary>Canvas 坐标。</summary>
            Int32 Left = 0;
            /// <summary>字段 <c>Top</c>：保存所属类型的状态。</summary>
            Int32 Top = 0;
            /// <summary>字段 <c>HasLeft</c>：保存所属类型的状态。</summary>
            bool HasLeft = false;
            /// <summary>字段 <c>HasTop</c>：保存所属类型的状态。</summary>
            bool HasTop = false;
            /// <summary>RelativePanel 与面板边缘对齐。</summary>
            bool RpLeft = false;
            /// <summary>字段 <c>RpTop</c>：保存所属类型的状态。</summary>
            bool RpTop = false;
            /// <summary>字段 <c>RpRight</c>：保存所属类型的状态。</summary>
            bool RpRight = false;
            /// <summary>字段 <c>RpBottom</c>：保存所属类型的状态。</summary>
            bool RpBottom = false;
            /// <summary>RelativePanel 相对兄弟关系（按名字）。</summary>
            String RpRightOf;
            /// <summary>字段 <c>RpBelow</c>：保存所属类型的状态。</summary>
            String RpBelow;
            /// <summary>字段 <c>RpLeftOf</c>：保存所属类型的状态。</summary>
            String RpLeftOf;
            /// <summary>字段 <c>RpAbove</c>：保存所属类型的状态。</summary>
            String RpAbove;
            /// <summary>RelativePanel 与兄弟元素边对齐。</summary>
            String RpAlignLeftWith;
            /// <summary>字段 <c>RpAlignTopWith</c>：保存所属类型的状态。</summary>
            String RpAlignTopWith;
            /// <summary>字段 <c>RpAlignRightWith</c>：保存所属类型的状态。</summary>
            String RpAlignRightWith;
            /// <summary>字段 <c>RpAlignBottomWith</c>：保存所属类型的状态。</summary>
            String RpAlignBottomWith;
            /// <summary>字段 <c>RpAlignHorizontalCenterWith</c>：保存所属类型的状态。</summary>
            String RpAlignHorizontalCenterWith;
            /// <summary>字段 <c>RpAlignVerticalCenterWith</c>：保存所属类型的状态。</summary>
            String RpAlignVerticalCenterWith;
        };
        /// <summary>元素 → 布局提示。</summary>
        std::unordered_map<const UiElement*, LayoutHint> LayoutHints;
        /// <summary>元素 → 待应用的选中下标（属性先于子项解析）。</summary>
        std::unordered_map<const UiElement*, Int32> PendingSelection;

        /// <summary>取（必要时创建）元素的布局提示。</summary>
        /// <param name="element">子元素。</param>
        /// <returns>提示引用。</returns>
        LayoutHint& HintFor(const UiElement* element)
        {
            return LayoutHints[element];
        }

        /// <summary>建立一条数据绑定（需要 DataContext）。</summary>
        /// <param name="element">目标控件。</param>
        /// <param name="property">目标属性名。</param>
        /// <param name="path">源属性名。</param>
        /// <returns>成功返回 true。</returns>
        bool Bind(UiElement& element, const String& property, const String& path,
                  bool twoWay = false)
        {
            if (DataContext == nullptr)
            {
                Error(String("绑定需要 DataContext: ") + path);
                return false;
            }
            Bindings.push_back(Memory::MakeShared<XamlBinding>(
                *this, element, property, *DataContext, path, twoWay));
            return true;
        }

        /// <summary>追加一条错误。</summary>
        /// <param name="message">错误文本。</param>
        void Error(String message) { Errors.PushBack(std::move(message)); }

        /// <summary>是否有错误。</summary>
        [[nodiscard]] bool HasErrors() const noexcept { return !Errors.IsEmpty(); }
    };

    /// <summary>XAML 事件处理器注册表（Click / Checked 等）。</summary>
    class XamlEventRegistry
    {
    public:
        /// <summary>处理器签名。</summary>
        using Handler = std::function<void(UiElement&)>;

        /// <summary>注册处理器（同名覆盖）。</summary>
        /// <param name="name">XAML 中写的处理器名。</param>
        /// <param name="handler">回调。</param>
        /// <returns>成功返回 true。</returns>
        static bool Register(const String& name, Handler handler)
        {
            if (name.IsEmpty() || handler == nullptr) { return false; }
            // Insert 不覆盖已有键；同名注册必须用 InsertOrAssign
            table().InsertOrAssign(name, std::move(handler));
            return true;
        }

        /// <summary>触发处理器。</summary>
        /// <param name="name">处理器名。</param>
        /// <param name="element">事件源控件。</param>
        /// <returns>找到并返回 true。</returns>
        static bool Invoke(const String& name, UiElement& element)
        {
            Handler* handler = table().TryGetValue(name);
            if (handler == nullptr || *handler == nullptr) { return false; }
            (*handler)(element);
            return true;
        }

        /// <summary>是否已注册。</summary>
        [[nodiscard]] static bool IsRegistered(const String& name)
        {
            return table().TryGetValue(name) != nullptr;
        }

    private:
        [[nodiscard]] static Collections::Dictionary<String, Handler>& table()
        {
            static Collections::Dictionary<String, Handler> value;
            return value;
        }
    };

    /// <summary>控件工厂：XAML 元素名 → UiElement。</summary>
    class XamlElementFactory
    {
    public:
        /// <summary>工厂函数类型。</summary>
        using Factory = std::function<UiElement*()>;

        /// <summary>注册元素名（同名覆盖）。</summary>
        /// <param name="name">XAML 元素名（不带命名空间前缀）。</param>
        /// <param name="factory">工厂函数。</param>
        /// <returns>成功返回 true。</returns>
        static bool Register(const String& name, Factory factory)
        {
            if (name.IsEmpty() || factory == nullptr) { return false; }
            // Insert 不覆盖已有键；同名注册必须用 InsertOrAssign
            table().InsertOrAssign(name, std::move(factory));
            return true;
        }

        /// <summary>是否已注册。</summary>
        /// <param name="name">元素名。</param>
        [[nodiscard]] static bool IsRegistered(const String& name)
        {
            return table().TryGetValue(name) != nullptr;
        }

        /// <summary>构造控件；未知名字返回 nullptr。</summary>
        /// <param name="name">元素名。</param>
        /// <returns>新控件（所有权归调用方）。</returns>
        [[nodiscard]] static UiElement* Create(const String& name)
        {
            Factory* factory = table().TryGetValue(name);
            return factory != nullptr && *factory != nullptr ? (*factory)() : nullptr;
        }

        /// <summary>注册数量。</summary>
        [[nodiscard]] static SizeType Count() { return table().Count(); }

        /// <summary>注册内置控件工厂（首次使用时）。</summary>
        static void EnsureBuiltins()
        {
            static bool ready = false;
            if (ready) { return; }
            ready = true;
            Register(String("StackPanel"), [] { return static_cast<UiElement*>(new StackPanel()); });
            Register(String("Grid"), [] { return static_cast<UiElement*>(new Grid()); });
            Register(String("Canvas"), [] { return static_cast<UiElement*>(new Canvas()); });
            Register(String("WrapPanel"), [] { return static_cast<UiElement*>(new WrapPanel()); });
            Register(String("DockPanel"), [] { return static_cast<UiElement*>(new DockPanel()); });
            Register(String("UniformGrid"), [] { return static_cast<UiElement*>(new UniformGrid()); });
            Register(String("Border"), [] { return static_cast<UiElement*>(new Border()); });
            Register(String("TextBlock"), [] { return static_cast<UiElement*>(new TextBlock()); });
            Register(String("Button"), [] { return static_cast<UiElement*>(new Button()); });
            Register(String("TextBox"), [] { return static_cast<UiElement*>(new TextBox()); });
            Register(String("CheckBox"), [] { return static_cast<UiElement*>(new CheckBox()); });
            Register(String("RadioButton"), [] { return static_cast<UiElement*>(new RadioButton()); });
            Register(String("ComboBox"), [] { return static_cast<UiElement*>(new ComboBox()); });
            Register(String("ProgressBar"), [] { return static_cast<UiElement*>(new ProgressBar()); });
            Register(String("Slider"), [] { return static_cast<UiElement*>(new Slider()); });
            Register(String("ListBox"), [] { return static_cast<UiElement*>(new ListBox()); });
            Register(String("TabControl"), [] { return static_cast<UiElement*>(new TabControl()); });
            Register(String("TabItem"), [] { return static_cast<UiElement*>(new TabItem()); });
            Register(String("DataGrid"), [] { return static_cast<UiElement*>(new DataGrid()); });
            Register(String("TreeView"), [] { return static_cast<UiElement*>(new TreeView()); });
            Register(String("DatePicker"), [] { return static_cast<UiElement*>(new DatePicker()); });
            Register(String("TimePicker"), [] { return static_cast<UiElement*>(new TimePicker()); });
            Register(String("Label"), [] { return static_cast<UiElement*>(new Label()); });
            Register(String("StatusBar"), [] { return static_cast<UiElement*>(new StatusBar()); });
            Register(String("StatusBarItem"), [] { return static_cast<UiElement*>(new StatusBarItem()); });
            Register(String("Separator"), [] { return static_cast<UiElement*>(new Separator()); });
            Register(String("Hyperlink"), [] { return static_cast<UiElement*>(new Hyperlink()); });
            Register(String("Viewbox"), [] { return static_cast<UiElement*>(new Viewbox()); });
            Register(String("RelativePanel"),
                     [] { return static_cast<UiElement*>(new RelativePanel()); });
            Register(String("SplitView"), [] { return static_cast<UiElement*>(new SplitView()); });
            Register(String("NavigationView"),
                     [] { return static_cast<UiElement*>(new NavigationView()); });
            Register(String("PipsPager"),
                     [] { return static_cast<UiElement*>(new PipsPager()); });
            Register(String("TwoPaneView"),
                     [] { return static_cast<UiElement*>(new TwoPaneView()); });
            Register(String("DropDownButton"),
                     [] { return static_cast<UiElement*>(new DropDownButton()); });
            Register(String("ItemsRepeater"),
                     [] { return static_cast<UiElement*>(new ItemsRepeater()); });
            Register(String("TeachingTip"),
                     [] { return static_cast<UiElement*>(new TeachingTip()); });
            Register(String("Frame"), [] { return static_cast<UiElement*>(new Frame()); });
            Register(String("Ellipse"), [] { return static_cast<UiElement*>(new EllipseShape()); });
            Register(String("Rectangle"), [] { return static_cast<UiElement*>(new RectangleShape()); });
            Register(String("Icon"), [] { return static_cast<UiElement*>(new Icon()); });
            Register(String("IconButton"),
                     [] { return static_cast<UiElement*>(new IconButton()); });
            Register(String("InfoBadge"),
                     [] { return static_cast<UiElement*>(new InfoBadge()); });
            Register(String("NumberBox"),
                     [] { return static_cast<UiElement*>(new NumberBox()); });
            Register(String("TabView"),
                     [] { return static_cast<UiElement*>(new TabView()); });
            Register(String("CommandBar"),
                     [] { return static_cast<UiElement*>(new CommandBar()); });
            Register(String("SelectorBar"),
                     [] { return static_cast<UiElement*>(new SelectorBar()); });
            Register(String("RadioButtons"),
                     [] { return static_cast<UiElement*>(new RadioButtons()); });
            Register(String("AnnotatedScrollBar"),
                     [] { return static_cast<UiElement*>(new AnnotatedScrollBar()); });
            Register(String("FlipView"),
                     [] { return static_cast<UiElement*>(new FlipView()); });
            Register(String("ViewSwitcher"),
                     [] { return static_cast<UiElement*>(new ViewSwitcher()); });
            Register(String("ColorSpectrum"),
                     [] { return static_cast<UiElement*>(new ColorSpectrum()); });
            Register(String("MasonryPanel"),
                     [] { return static_cast<UiElement*>(new MasonryPanel()); });
            Register(String("VirtualizingStackPanel"),
                     [] { return static_cast<UiElement*>(new VirtualizingStackPanel()); });
            Register(String("ItemsView"),
                     [] { return static_cast<UiElement*>(new ItemsView()); });
            Register(String("SwipeControl"),
                     [] { return static_cast<UiElement*>(new SwipeControl()); });
            Register(String("ToggleSplitButton"),
                     [] { return static_cast<UiElement*>(new ToggleSplitButton()); });
            Register(String("ParallaxView"),
                     [] { return static_cast<UiElement*>(new ParallaxView()); });
            Register(String("RefreshContainer"),
                     [] { return static_cast<UiElement*>(new RefreshContainer()); });
            Register(String("Pivot"),
                     [] { return static_cast<UiElement*>(new Pivot()); });
            Register(String("Carousel"),
                     [] { return static_cast<UiElement*>(new Carousel()); });
            Register(String("Accordion"),
                     [] { return static_cast<UiElement*>(new Accordion()); });
            Register(String("CommandPalette"),
                     [] { return static_cast<UiElement*>(new CommandPalette()); });
            Register(String("KanbanBoard"),
                     [] { return static_cast<UiElement*>(new KanbanBoard()); });
            Register(String("NotificationCenter"),
                     [] { return static_cast<UiElement*>(new NotificationCenter()); });
            Register(String("Wizard"),
                     [] { return static_cast<UiElement*>(new Wizard()); });
            Register(String("DockPane"),
                     [] { return static_cast<UiElement*>(new DockPane()); });
            Register(String("DockingManager"),
                     [] { return static_cast<UiElement*>(new DockingManager()); });
            Register(String("SelectableTextBlock"),
                     [] { return static_cast<UiElement*>(new SelectableTextBlock()); });
            Register(String("ContentDialog"),
                     [] { return static_cast<UiElement*>(new ContentDialog()); });
            Register(String("Badge"), [] { return static_cast<UiElement*>(new Badge()); });
            Register(String("Avatar"), [] { return static_cast<UiElement*>(new Avatar()); });
            Register(String("Rating"), [] { return static_cast<UiElement*>(new Rating()); });
            Register(String("Chip"), [] { return static_cast<UiElement*>(new Chip()); });
            Register(String("SplitButton"),
                     [] { return static_cast<UiElement*>(new SplitButton()); });
            Register(String("DropdownButton"),
                     [] { return static_cast<UiElement*>(new DropdownButton()); });
            Register(String("TagEditor"),
                     [] { return static_cast<UiElement*>(new TagEditor()); });
            Register(String("DescriptionList"),
                     [] { return static_cast<UiElement*>(new DescriptionList()); });
        }

    private:
        [[nodiscard]] static Collections::Dictionary<String, Factory>& table()
        {
            static Collections::Dictionary<String, Factory> value;
            return value;
        }
    };

    /// <summary>XAML 属性 setter：属性名 + 字符串值 → 控件字段。</summary>
    class XamlPropertyBinder
    {
    public:
        /// <summary>setter 类型。</summary>
        using Setter = std::function<bool(UiElement&, const String&, XamlContext&)>;

        /// <summary>注册属性 setter（同名覆盖）。</summary>
        /// <param name="name">属性名（不带命名空间前缀）。</param>
        /// <param name="setter">setter。</param>
        /// <returns>成功返回 true。</returns>
        static bool Register(const String& name, Setter setter)
        {
            if (name.IsEmpty() || setter == nullptr) { return false; }
            // Insert 不覆盖已有键；同名注册必须用 InsertOrAssign
            table().InsertOrAssign(name, std::move(setter));
            return true;
        }

        /// <summary>是否已注册。</summary>
        [[nodiscard]] static bool IsRegistered(const String& name)
        {
            return table().TryGetValue(name) != nullptr;
        }

        /// <summary>应用一个属性。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="element">目标控件。</param>
        /// <param name="value">属性值。</param>
        /// <param name="context">加载上下文。</param>
        /// <returns>成功返回 true。</returns>
        static bool Apply(const String& name, UiElement& element, const String& value,
                          XamlContext& context)
        {
            Setter* setter = table().TryGetValue(name);
            return setter != nullptr && *setter != nullptr && (*setter)(element, value, context);
        }

        /// <summary>解析布尔文本（True/true/1）。</summary>
        static bool ParseBool(const String& text)
        {
            return text == String("True") || text == String("true") || text == String("1");
        }

        /// <summary>按控件 FontFamily/FontSize/FontStyle 解析字体实例。</summary>
        /// <param name="element">目标元素。</param>
        static void ResolveFont(UiElement& element)
        {
            if (element.FontFamily.IsEmpty() && element.FontSize <= 0.0f &&
                element.FontStyle == Drawing::FontStyle::Regular)
            {
                element.FontOverride = nullptr;
                return;
            }
            const String family = element.FontFamily.IsEmpty()
                                      ? String("Segoe UI") : element.FontFamily;
            const Float32 points = element.FontSize > 0.0f ? element.FontSize : 9.0f;
            // FontService 内部按 (家族, 磅值, DPI, 样式) 缓存，指针生命周期到进程结束
            element.FontOverride = FontService::Load(family, points, element.FontStyle).Get();
        }

        /// <summary>解析水平对齐文本。</summary>
        static bool ParseHorizontal(const String& text, UiHorizontalAlignment& output)
        {
            if (text == String("Left")) { output = UiHorizontalAlignment::Left; }
            else if (text == String("Right")) { output = UiHorizontalAlignment::Right; }
            else if (text == String("Stretch")) { output = UiHorizontalAlignment::Stretch; }
            else { output = UiHorizontalAlignment::Center; }
            return true;
        }

        /// <summary>解析垂直对齐文本。</summary>
        static bool ParseVertical(const String& text, UiVerticalAlignment& output)
        {
            if (text == String("Top")) { output = UiVerticalAlignment::Top; }
            else if (text == String("Bottom")) { output = UiVerticalAlignment::Bottom; }
            else if (text == String("Stretch")) { output = UiVerticalAlignment::Stretch; }
            else { output = UiVerticalAlignment::Center; }
            return true;
        }

        /// <summary>解析整数，失败返回 fallback。</summary>
        /// <param name="text">文本。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>整数。</returns>
        [[nodiscard]] static Int32 ParseInt(const String& text, Int32 fallback = 0)
        {
            if (text.IsEmpty()) { return fallback; }
            Int32 value = 0;
            Int32 sign = 1;
            SizeType start = 0;
            if (text[0] == '-') { sign = -1; start = 1; }
            if (start >= text.Length()) { return fallback; }
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return fallback; }
                value = value * 10 + (text[i] - '0');
            }
            return value * sign;
        }

        /// <summary>解析浮点数。</summary>
        [[nodiscard]] static Float32 ParseFloat(const String& text, Float32 fallback = 0.0f)
        {
            if (text.IsEmpty()) { return fallback; }
            Float32 whole = 0.0f;
            Float32 fraction = 0.0f;
            Float32 divisor = 1.0f;
            bool afterDot = false;
            SizeType start = text[0] == '-' ? 1 : 0;
            if (start >= text.Length()) { return fallback; }
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if (text[i] == '.') { afterDot = true; continue; }
                if (text[i] < '0' || text[i] > '9') { return fallback; }
                if (afterDot) { fraction = fraction + (text[i] - '0') / (divisor *= 10.0f); }
                else { whole = whole * 10.0f + (text[i] - '0'); }
            }
            const Float32 result = whole + fraction;
            return text[0] == '-' ? -result : result;
        }

        /// <summary>解析 DockPanel 停靠方向。</summary>
        /// <param name="text">文本。</param>
        /// <returns>停靠方向；无法识别时按 Left。</returns>
        [[nodiscard]] static UiDock ParseDock(const String& text)
        {
            if (text == String("Top")) { return UiDock::Top; }
            if (text == String("Right")) { return UiDock::Right; }
            if (text == String("Bottom")) { return UiDock::Bottom; }
            return UiDock::Left;
        }

        /// <summary>解析颜色（#RGB / #RRGGBB / #AARRGGBB 与常见命名）。</summary>
        /// <param name="text">颜色文本。</param>
        /// <param name="output">颜色。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseColor(const String& text, Drawing::Color& output)
        {
            if (text == String("Red")) { output = Drawing::Color::Red; return true; }
            if (text == String("Green")) { output = Drawing::Color::Green; return true; }
            if (text == String("Blue")) { output = Drawing::Color::Blue; return true; }
            if (text == String("White")) { output = Drawing::Color::White; return true; }
            if (text == String("Black")) { output = Drawing::Color::Black; return true; }
            if (text == String("Transparent"))
            {
                output = Drawing::Color::FromArgb(0x00000000u);
                return true;
            }
            if (text.Length() < 2 || text[0] != '#') { return false; }
            UInt32 value = 0;
            for (SizeType i = 1; i < text.Length(); ++i)
            {
                const char c = text[i];
                UInt32 digit = 0;
                if (c >= '0' && c <= '9') { digit = static_cast<UInt32>(c - '0'); }
                else if (c >= 'a' && c <= 'f') { digit = static_cast<UInt32>(c - 'a' + 10); }
                else if (c >= 'A' && c <= 'F') { digit = static_cast<UInt32>(c - 'A' + 10); }
                else { return false; }
                value = value * 16u + digit;
            }
            const SizeType digits = text.Length() - 1;
            if (digits == 3)
            {
                const UInt32 r = (value >> 8) & 0xFu;
                const UInt32 g = (value >> 4) & 0xFu;
                const UInt32 b = value & 0xFu;
                output = Drawing::Color::FromArgb(0xFF000000u |
                    (r * 17u << 16) | (g * 17u << 8) | (b * 17u));
            }
            else if (digits == 6)
            {
                output = Drawing::Color::FromArgb(0xFF000000u | value);
            }
            else if (digits == 8)
            {
                output = Drawing::Color::FromArgb(value);
            }
            else { return false; }
            return true;
        }

        /// <summary>解析四边厚度（"1" 或 "1,2,3,4"）。</summary>
        [[nodiscard]] static bool ParseThickness(const String& text, UiThickness& output)
        {
            int values[4] = {0, 0, 0, 0};
            SizeType index = 0;
            SizeType count = 0;
            while (index <= text.Length() && count < 4)
            {
                const SizeType comma = text.IndexOf(',', index);
                const SizeType end = comma == InvalidIndex ? text.Length() : comma;
                String part(text.Data() + index, end - index);
                part = part.Trim();
                if (!part.IsEmpty() && !IsInteger(part)) { return false; }
                values[count++] = ParseInt(part, 0);
                if (comma == InvalidIndex) { break; }
                index = comma + 1;
            }
            if (count == 1)
            {
                output = UiThickness(values[0], values[0], values[0], values[0]);
            }
            else if (count == 2)
            {
                output = UiThickness(values[1], values[0], values[1], values[0]);
            }
            else if (count == 4)
            {
                output = UiThickness(values[0], values[1], values[2], values[3]);
            }
            else { return false; }
            return true;
        }

        /// <summary>注册内置属性 setter（首次使用时）。</summary>
        static void EnsureBuiltins()
        {
            static bool ready = false;
            if (ready) { return; }
            ready = true;

            Register(String("Name"), [](UiElement& e, const String& v, XamlContext&)
            { e.Name = v; return true; });
            Register(String("StyleKey"), [](UiElement& e, const String& v, XamlContext&)
            { e.StyleKey = v; return true; });
            Register(String("Width"), [](UiElement& e, const String& v, XamlContext&)
            { e.DesiredWidth = ParseInt(v); return true; });
            Register(String("Height"), [](UiElement& e, const String& v, XamlContext&)
            { e.DesiredHeight = ParseInt(v); return true; });
            Register(String("MinWidth"), [](UiElement& e, const String& v, XamlContext&)
            { e.MinWidth = ParseInt(v); return true; });
            Register(String("MinHeight"), [](UiElement& e, const String& v, XamlContext&)
            { e.MinHeight = ParseInt(v); return true; });
            Register(String("Margin"), [](UiElement& e, const String& v, XamlContext& c)
            {
                UiThickness value;
                if (!ParseThickness(v, value)) { c.Error(String("invalid Margin: ") + v); return false; }
                e.Margin = value; return true;
            });
            Register(String("Padding"), [](UiElement& e, const String& v, XamlContext& c)
            {
                UiThickness value;
                if (!ParseThickness(v, value)) { c.Error(String("invalid Padding: ") + v); return false; }
                e.Padding = value; return true;
            });
            Register(String("Background"), [](UiElement& e, const String& v, XamlContext& c)
            {
                Drawing::Color value;
                if (!ParseColor(v, value)) { c.Error(String("invalid Background: ") + v); return false; }
                e.Background = value;
                // 先按对比度推断前景；XAML 里显式写的 Foreground 在第二遍覆盖
                (void)GuiColorApply::Foreground(e, GuiColorContrast::BestForeground(value));
                return true;
            });
            Register(String("Foreground"), [](UiElement& e, const String& v, XamlContext& c)
            {
                Drawing::Color value;
                if (!ParseColor(v, value)) { c.Error(String("invalid Foreground: ") + v); return false; }
                (void)GuiColorApply::Foreground(e, value);
                if (auto* numberBox = dynamic_cast<NumberBox*>(&e))
                {
                    numberBox->ApplyThemeForeground(value);
                }
                return true;
            });
            Register(String("BorderBrush"), [](UiElement& e, const String& v, XamlContext& c)
            {
                Drawing::Color value;
                if (!ParseColor(v, value)) { c.Error(String("invalid BorderBrush: ") + v); return false; }
                e.BorderBrush = value; return true;
            });
            Register(String("BorderThickness"), [](UiElement& e, const String& v, XamlContext&)
            { e.BorderThickness = ParseInt(v, 1); return true; });
            Register(String("CornerRadius"), [](UiElement& e, const String& v, XamlContext&)
            { e.CornerRadius = ParseInt(v); return true; });
            Register(String("Opacity"), [](UiElement& e, const String& v, XamlContext&)
            { e.SetOpacity(ParseFloat(v, 1.0f)); return true; });
            Register(String("ZIndex"), [](UiElement& e, const String& v, XamlContext&)
            { e.ZIndex = ParseInt(v); return true; });
            Register(String("Value"), [](UiElement& e, const String& v, XamlContext&)
            {
                const Float32 value = ParseFloat(v);
                if (auto* bar = dynamic_cast<ProgressBar*>(&e)) { bar->Value = value; return true; }
                if (auto* slider = dynamic_cast<Slider*>(&e)) { slider->Value = value; return true; }
                if (auto* rating = dynamic_cast<Rating*>(&e)) { rating->SetValue(ParseInt(v)); return true; }
                if (auto* numberBox = dynamic_cast<NumberBox*>(&e))
                {
                    (void)numberBox->SetValue(value);
                    return true;
                }
                if (auto* badge = dynamic_cast<InfoBadge*>(&e))
                {
                    badge->SetValue(ParseInt(v));
                    return true;
                }
                if (auto* scrollbar = dynamic_cast<AnnotatedScrollBar*>(&e))
                {
                    (void)scrollbar->SetValue(ParseInt(v));
                    return true;
                }
                if (auto* spectrum = dynamic_cast<ColorSpectrum*>(&e))
                {
                    spectrum->SetHsv(spectrum->Hue, spectrum->Saturation, value);
                    return true;
                }
                return false;
            });
            Register(String("Minimum"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr)
                {
                    auto* scrollbar = dynamic_cast<AnnotatedScrollBar*>(&e);
                    if (scrollbar == nullptr) { return false; }
                    scrollbar->Minimum = ParseInt(v);
                    (void)scrollbar->SetValue(scrollbar->Value);
                    return true;
                }
                numberBox->Minimum = ParseFloat(v);
                (void)numberBox->SetValue(numberBox->Value);
                return true;
            });
            Register(String("Maximum"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr)
                {
                    auto* scrollbar = dynamic_cast<AnnotatedScrollBar*>(&e);
                    if (scrollbar == nullptr) { return false; }
                    scrollbar->Maximum = ParseInt(v);
                    (void)scrollbar->SetValue(scrollbar->Value);
                    return true;
                }
                numberBox->Maximum = ParseFloat(v);
                (void)numberBox->SetValue(numberBox->Value);
                return true;
            });
            Register(String("Step"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr) { return false; }
                numberBox->Step = ParseFloat(v);
                return true;
            });
            Register(String("Hue"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* spectrum = dynamic_cast<ColorSpectrum*>(&e);
                if (spectrum == nullptr) { return false; }
                spectrum->SetHsv(ParseFloat(v), spectrum->Saturation, spectrum->Value);
                return true;
            });
            Register(String("Saturation"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* spectrum = dynamic_cast<ColorSpectrum*>(&e);
                if (spectrum == nullptr) { return false; }
                spectrum->SetHsv(spectrum->Hue, ParseFloat(v), spectrum->Value);
                return true;
            });
            Register(String("MinColumnWidth"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* masonry = dynamic_cast<MasonryPanel*>(&e);
                if (masonry == nullptr) { return false; }
                masonry->MinColumnWidth = ParseInt(v);
                masonry->InvalidateMeasure();
                return true;
            });
            Register(String("StartActions"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* swipe = dynamic_cast<SwipeControl*>(&e);
                if (swipe == nullptr) { return false; }
                const std::vector<String> parts = XamlLoaderDetail::SplitComma(v);
                swipe->StartActions.Clear();
                for (const String& part : parts) { swipe->StartActions.PushBack(part); }
                return true;
            });
            Register(String("EndActions"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* swipe = dynamic_cast<SwipeControl*>(&e);
                if (swipe == nullptr) { return false; }
                const std::vector<String> parts = XamlLoaderDetail::SplitComma(v);
                swipe->EndActions.Clear();
                for (const String& part : parts) { swipe->EndActions.PushBack(part); }
                return true;
            });
            Register(String("ScrollOffset"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* panel = dynamic_cast<VirtualizingStackPanel*>(&e))
                {
                    // 属性先于子项解析，此处只记录；布局时由 Arrange 钳制。
                    panel->ScrollOffset = ParseInt(v);
                    return true;
                }
                if (auto* parallax = dynamic_cast<ParallaxView*>(&e))
                {
                    parallax->SetScrollOffset(ParseInt(v));
                    return true;
                }
                return false;
            });
            Register(String("ParallaxFactor"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* parallax = dynamic_cast<ParallaxView*>(&e);
                if (parallax == nullptr) { return false; }
                (void)parallax->SetParallaxFactor(ParseFloat(v));
                return true;
            });
            Register(String("MaxOffset"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* parallax = dynamic_cast<ParallaxView*>(&e);
                if (parallax == nullptr) { return false; }
                parallax->MaxOffset = ParseInt(v);
                parallax->InvalidateMeasure();
                return true;
            });
            Register(String("IsHorizontal"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* parallax = dynamic_cast<ParallaxView*>(&e);
                if (parallax == nullptr) { return false; }
                parallax->IsHorizontal = ParseBool(v);
                parallax->InvalidateMeasure();
                return true;
            });
            Register(String("PullThreshold"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* refresh = dynamic_cast<RefreshContainer*>(&e);
                if (refresh == nullptr) { return false; }
                refresh->PullThreshold = ParseInt(v);
                refresh->InvalidateMeasure();
                return true;
            });
            Register(String("IndicatorHeight"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* refresh = dynamic_cast<RefreshContainer*>(&e);
                if (refresh == nullptr) { return false; }
                refresh->IndicatorHeight = ParseInt(v);
                refresh->InvalidateMeasure();
                return true;
            });
            Register(String("MaxPullDistance"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* refresh = dynamic_cast<RefreshContainer*>(&e);
                if (refresh == nullptr) { return false; }
                refresh->MaxPullDistance = ParseInt(v);
                refresh->InvalidateMeasure();
                return true;
            });
            Register(String("IsRefreshing"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* refresh = dynamic_cast<RefreshContainer*>(&e);
                if (refresh == nullptr) { return false; }
                if (ParseBool(v)) { (void)refresh->BeginRefresh(); }
                else { (void)refresh->EndRefresh(); }
                return true;
            });
            Register(String("HeaderHeight"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* pivot = dynamic_cast<Pivot*>(&e))
                {
                    pivot->HeaderHeight = ParseInt(v);
                    pivot->InvalidateMeasure();
                    return true;
                }
                if (auto* accordion = dynamic_cast<Accordion*>(&e))
                {
                    accordion->HeaderHeight = ParseInt(v);
                    accordion->InvalidateMeasure();
                    return true;
                }
                return false;
            });
            Register(String("ExpandedIndex"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* accordion = dynamic_cast<Accordion*>(&e);
                if (accordion == nullptr) { return false; }
                const Int32 index = ParseInt(v, -1);
                if (index >= 0) { (void)accordion->SetExpanded(index, true); }
                return true;
            });
            Register(String("IsSingleExpand"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* accordion = dynamic_cast<Accordion*>(&e);
                if (accordion == nullptr) { return false; }
                accordion->IsSingleExpand = ParseBool(v);
                return true;
            });
            Register(String("Query"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* palette = dynamic_cast<CommandPalette*>(&e);
                if (palette == nullptr) { return false; }
                (void)palette->SetQuery(StringView(v));
                return true;
            });
            Register(String("MaxVisible"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* palette = dynamic_cast<CommandPalette*>(&e))
                {
                    palette->MaxVisible = ParseInt(v);
                    palette->InvalidateMeasure();
                    return true;
                }
                if (auto* center = dynamic_cast<NotificationCenter*>(&e))
                {
                    center->MaxVisible = ParseInt(v);
                    center->InvalidateMeasure();
                    return true;
                }
                return false;
            });
            Register(String("PanelWidth"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* palette = dynamic_cast<CommandPalette*>(&e);
                if (palette == nullptr) { return false; }
                palette->PanelWidth = ParseInt(v);
                palette->InvalidateMeasure();
                return true;
            });
            Register(String("ColumnWidth"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* board = dynamic_cast<KanbanBoard*>(&e);
                if (board == nullptr) { return false; }
                board->ColumnWidth = ParseInt(v);
                board->InvalidateMeasure();
                return true;
            });
            Register(String("CardHeight"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* board = dynamic_cast<KanbanBoard*>(&e);
                if (board == nullptr) { return false; }
                board->CardHeight = ParseInt(v);
                board->InvalidateMeasure();
                return true;
            });
            Register(String("ShowCardCount"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* board = dynamic_cast<KanbanBoard*>(&e);
                if (board == nullptr) { return false; }
                board->ShowCardCount = ParseBool(v);
                board->InvalidateVisual();
                return true;
            });
            Register(String("CurrentIndex"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* wizard = dynamic_cast<Wizard*>(&e);
                if (wizard == nullptr) { return false; }
                const Int32 index = ParseInt(v);
                if (index >= 0) { (void)wizard->GoTo(index); }
                return true;
            });
            Register(String("StepHeaderHeight"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* wizard = dynamic_cast<Wizard*>(&e);
                if (wizard == nullptr) { return false; }
                wizard->StepHeaderHeight = ParseInt(v);
                wizard->InvalidateMeasure();
                return true;
            });
            Register(String("ItemPadding"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* pivot = dynamic_cast<Pivot*>(&e);
                if (pivot == nullptr) { return false; }
                pivot->ItemPadding = ParseInt(v);
                pivot->InvalidateMeasure();
                return true;
            });
            Register(String("IsLooping"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* pivot = dynamic_cast<Pivot*>(&e))
                {
                    pivot->IsLooping = ParseBool(v);
                    return true;
                }
                if (auto* carousel = dynamic_cast<Carousel*>(&e))
                {
                    carousel->IsLooping = ParseBool(v);
                    return true;
                }
                return false;
            });
            Register(String("SideScalePercent"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* carousel = dynamic_cast<Carousel*>(&e);
                if (carousel == nullptr) { return false; }
                carousel->SideScalePercent = ParseInt(v);
                carousel->InvalidateVisual();
                return true;
            });
            Register(String("ShowArrows"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* carousel = dynamic_cast<Carousel*>(&e);
                if (carousel == nullptr) { return false; }
                carousel->ShowArrows = ParseBool(v);
                carousel->InvalidateVisual();
                return true;
            });
            Register(String("DecimalPlaces"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr) { return false; }
                numberBox->DecimalPlaces = ParseInt(v);
                numberBox->InvalidateMeasure();
                return true;
            });
            Register(String("Suffix"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr) { return false; }
                numberBox->Suffix = v;
                numberBox->InvalidateMeasure();
                return true;
            });
            Register(String("IsWrap"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr) { return false; }
                numberBox->IsWrap = ParseBool(v);
                return true;
            });
            Register(String("ButtonsVisible"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* numberBox = dynamic_cast<NumberBox*>(&e);
                if (numberBox == nullptr) { return false; }
                numberBox->ButtonsVisible = ParseBool(v);
                numberBox->InvalidateMeasure();
                return true;
            });
            Register(String("MaxDisplayValue"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* badge = dynamic_cast<InfoBadge*>(&e);
                if (badge == nullptr) { return false; }
                badge->MaxDisplayValue = ParseInt(v);
                badge->InvalidateMeasure();
                return true;
            });
            Register(String("DotSize"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* badge = dynamic_cast<InfoBadge*>(&e);
                if (badge == nullptr) { return false; }
                badge->DotSize = ParseInt(v);
                badge->InvalidateMeasure();
                return true;
            });
            Register(String("MaxValue"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* rating = dynamic_cast<Rating*>(&e);
                if (rating == nullptr) { return false; }
                rating->SetMaxValue(ParseInt(v));
                return true;
            });
            Register(String("ShowValueText"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* rating = dynamic_cast<Rating*>(&e);
                if (rating == nullptr) { return false; }
                rating->ShowValueText = ParseBool(v);
                return true;
            });
            Register(String("IsSelected"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* chip = dynamic_cast<Chip*>(&e);
                if (chip == nullptr) { return false; }
                chip->IsSelected = ParseBool(v);
                return true;
            });
            Register(String("ShowCloseButton"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* chip = dynamic_cast<Chip*>(&e);
                if (chip == nullptr) { return false; }
                chip->ShowCloseButton = ParseBool(v);
                chip->InvalidateMeasure();
                return true;
            });
            Register(String("LabelWidth"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* list = dynamic_cast<DescriptionList*>(&e);
                if (list == nullptr) { return false; }
                list->LabelWidth = ParseInt(v);
                list->InvalidateMeasure();
                return true;
            });
            Register(String("IconKind"), [](UiElement& e, const String& v, XamlContext& c)
            {
                GuiIconKind kind = GuiIconKind::Check;
                if (!XamlLoaderDetail::ParseIconKind(v, kind))
                {
                    c.Error(String("invalid IconKind: ") + v);
                    return false;
                }
                if (auto* icon = dynamic_cast<Icon*>(&e))
                {
                    icon->Kind = kind;
                    icon->InvalidateVisual();
                    return true;
                }
                if (auto* button = dynamic_cast<IconButton*>(&e))
                {
                    button->Kind = kind;
                    button->InvalidateVisual();
                    return true;
                }
                return false;
            });
            Register(String("IconFilled"), [](UiElement& e, const String& v, XamlContext&)
            {
                const bool filled = ParseBool(v);
                if (auto* icon = dynamic_cast<Icon*>(&e))
                {
                    icon->Filled = filled;
                    icon->InvalidateVisual();
                    return true;
                }
                if (auto* button = dynamic_cast<IconButton*>(&e))
                {
                    button->IconFilled = filled;
                    button->InvalidateVisual();
                    return true;
                }
                return false;
            });
            Register(String("IconThickness"), [](UiElement& e, const String& v, XamlContext&)
            {
                const Int32 thickness = ParseInt(v, 2);
                if (auto* icon = dynamic_cast<Icon*>(&e))
                {
                    icon->Thickness = thickness;
                    icon->InvalidateVisual();
                    return true;
                }
                if (auto* button = dynamic_cast<IconButton*>(&e))
                {
                    button->IconThickness = thickness;
                    button->InvalidateVisual();
                    return true;
                }
                return false;
            });
            Register(String("BoxSize"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* button = dynamic_cast<IconButton*>(&e);
                if (button == nullptr) { return false; }
                button->BoxSize = ParseInt(v, 32);
                button->InvalidateMeasure();
                return true;
            });
            Register(String("Items"), [](UiElement& e, const String& v, XamlContext&)
            {
                const std::vector<String> parts = XamlLoaderDetail::SplitComma(v);
                if (auto* split = dynamic_cast<SplitButton*>(&e))
                {
                    split->Items.Clear();
                    for (const String& part : parts) { split->Items.PushBack(part); }
                    split->InvalidateMeasure();
                    return true;
                }
                if (auto* toggle = dynamic_cast<ToggleSplitButton*>(&e))
                {
                    toggle->Items.Clear();
                    for (const String& part : parts) { toggle->Items.PushBack(part); }
                    toggle->InvalidateMeasure();
                    return true;
                }
                if (auto* drop = dynamic_cast<DropdownButton*>(&e))
                {
                    drop->Items.Clear();
                    for (const String& part : parts) { drop->Items.PushBack(part); }
                    drop->InvalidateMeasure();
                    return true;
                }
                if (auto* list = dynamic_cast<ListBox*>(&e))
                {
                    list->Items.Clear();
                    for (const String& part : parts) { list->Items.PushBack(part); }
                    list->InvalidateMeasure();
                    return true;
                }
                if (auto* tabs = dynamic_cast<TabView*>(&e))
                {
                    tabs->Items.Clear();
                    for (const String& part : parts) { tabs->Items.PushBack(part); }
                    tabs->NormalizeSelection();
                    tabs->InvalidateMeasure();
                    return true;
                }
                if (auto* bar = dynamic_cast<CommandBar*>(&e))
                {
                    bar->PrimaryItems.Clear();
                    for (const String& part : parts)
                    {
                        CommandBarItem item;
                        item.Label = part;
                        bar->PrimaryItems.PushBack(item);
                    }
                    bar->InvalidateMeasure();
                    return true;
                }
                if (auto* selector = dynamic_cast<SelectorBar*>(&e))
                {
                    selector->Items.Clear();
                    for (const String& part : parts) { selector->Items.PushBack(part); }
                    selector->NormalizeSelection();
                    selector->InvalidateMeasure();
                    return true;
                }
                if (auto* radios = dynamic_cast<RadioButtons*>(&e))
                {
                    radios->Items.Clear();
                    for (const String& part : parts) { radios->Items.PushBack(part); }
                    radios->InvalidateMeasure();
                    return true;
                }
                if (auto* flip = dynamic_cast<FlipView*>(&e))
                {
                    flip->Items.Clear();
                    for (const String& part : parts) { flip->Items.PushBack(part); }
                    flip->NormalizeSelection();
                    flip->InvalidateMeasure();
                    return true;
                }
                if (auto* switcher = dynamic_cast<ViewSwitcher*>(&e))
                {
                    switcher->Items.Clear();
                    for (const String& part : parts) { switcher->Items.PushBack(part); }
                    switcher->NormalizeSelection();
                    switcher->InvalidateMeasure();
                    return true;
                }
                if (auto* pivot = dynamic_cast<Pivot*>(&e))
                {
                    pivot->Items.Clear();
                    for (const String& part : parts) { pivot->Items.PushBack(part); }
                    pivot->NormalizeSelection();
                    pivot->InvalidateMeasure();
                    return true;
                }
                if (auto* carousel = dynamic_cast<Carousel*>(&e))
                {
                    carousel->Items.Clear();
                    for (const String& part : parts) { carousel->Items.PushBack(part); }
                    carousel->NormalizeSelection();
                    carousel->InvalidateMeasure();
                    return true;
                }
                if (auto* accordion = dynamic_cast<Accordion*>(&e))
                {
                    accordion->Sections.Clear();
                    for (const String& part : parts)
                    {
                        AccordionSection section;
                        section.Header = part;
                        accordion->Sections.PushBack(section);
                    }
                    accordion->SyncChildVisibility();
                    accordion->InvalidateMeasure();
                    return true;
                }
                if (auto* palette = dynamic_cast<CommandPalette*>(&e))
                {
                    palette->Items.Clear();
                    for (const String& part : parts)
                    {
                        CommandPaletteItem item;
                        item.Title = part;
                        palette->Items.PushBack(item);
                    }
                    palette->NormalizeSelection();
                    palette->InvalidateMeasure();
                    return true;
                }
                if (auto* combo = dynamic_cast<ComboBox*>(&e))
                {
                    combo->Items.Clear();
                    for (const String& part : parts) { combo->Items.PushBack(part); }
                    combo->InvalidateMeasure();
                    return true;
                }
                if (auto* editor = dynamic_cast<TagEditor*>(&e))
                {
                    editor->ClearTags();
                    for (const String& part : parts) { editor->AddTag(part); }
                    return true;
                }
                return false;
            });
            Register(String("Steps"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* wizard = dynamic_cast<Wizard*>(&e);
                if (wizard == nullptr) { return false; }
                wizard->Steps.Clear();
                for (const String& part : XamlLoaderDetail::SplitComma(v))
                {
                    WizardStep step;
                    step.Title = part;
                    wizard->Steps.PushBack(step);
                }
                wizard->Reset();
                wizard->InvalidateMeasure();
                return true;
            });
            Register(String("RippleEnabled"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* button = dynamic_cast<Button*>(&e);
                if (button == nullptr) { return false; }
                button->RippleEnabled = (v == String("True") || v == String("true") ||
                                         v == String("1"));
                return true;
            });
            Register(String("FontFamily"), [](UiElement& e, const String& v, XamlContext&)
            {
                e.FontFamily = v;
                ResolveFont(e);
                return true;
            });
            Register(String("FontSize"), [](UiElement& e, const String& v, XamlContext&)
            {
                e.FontSize = ParseFloat(v, 9.0f);
                ResolveFont(e);
                return true;
            });
            Register(String("FontWeight"), [](UiElement& e, const String& v, XamlContext&)
            {
                e.FontStyle = (v == String("Bold")) ? Drawing::FontStyle::Bold
                                                    : Drawing::FontStyle::Regular;
                ResolveFont(e);
                return true;
            });
            Register(String("FontStyle"), [](UiElement& e, const String& v, XamlContext&)
            {
                e.FontStyle = (v == String("Italic")) ? Drawing::FontStyle::Italic
                                                      : Drawing::FontStyle::Regular;
                ResolveFont(e);
                return true;
            });
            Register(String("HorizontalContentAlignment"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                return ParseHorizontal(v, e.HorizontalContentAlignment);
            });
            Register(String("VerticalContentAlignment"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                return ParseVertical(v, e.VerticalContentAlignment);
            });
            Register(String("Command"), [](UiElement& e, const String& v, XamlContext& c)
            {
                GuiCommand command;
                GuiCommand* found = c.Commands.TryGetValue(v);
                if (found != nullptr) { command = *found; }
                else if (c.DataContext != nullptr &&
                         !c.DataContext->TryGetCommand(StringView(v), command))
                {
                    return false;
                }
                if (auto* button = dynamic_cast<Button*>(&e))
                {
                    button->Command = command;
                    return true;
                }
                return false;
            });
            Register(String("Spacing"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* stack = dynamic_cast<StackPanel*>(&e))
                {
                    stack->Spacing = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                if (auto* carousel = dynamic_cast<Carousel*>(&e))
                {
                    carousel->Spacing = XamlPropertyBinder::ParseInt(v);
                    carousel->InvalidateMeasure();
                    return true;
                }
                return false;
            });
            Register(String("RelativePanel.AlignLeftWithPanel"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpLeft = ParseBool(v); return true; });
            Register(String("RelativePanel.AlignTopWithPanel"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpTop = ParseBool(v); return true; });
            Register(String("RelativePanel.AlignRightWithPanel"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpRight = ParseBool(v); return true; });
            Register(String("RelativePanel.AlignBottomWithPanel"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpBottom = ParseBool(v); return true; });
            Register(String("SplitView.DisplayMode"),
                     [](UiElement& e, const String& v, XamlContext& c)
            {
                return XamlPropertyBinder::Apply(String("SplitViewDisplayMode"), e, v, c);
            });
            Register(String("RelativePanel.AlignLeftWith"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAlignLeftWith = v; return true; });
            Register(String("RelativePanel.AlignTopWith"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAlignTopWith = v; return true; });
            Register(String("RelativePanel.AlignHorizontalCenterWith"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAlignHorizontalCenterWith = v; return true; });
            Register(String("RelativePanel.AlignVerticalCenterWith"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAlignVerticalCenterWith = v; return true; });
            Register(String("RelativePanel.AlignRightWith"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAlignRightWith = v; return true; });
            Register(String("RelativePanel.AlignBottomWith"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAlignBottomWith = v; return true; });
            Register(String("RelativePanel.RightOf"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpRightOf = v; return true; });
            Register(String("RelativePanel.Below"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpBelow = v; return true; });
            Register(String("RelativePanel.LeftOf"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpLeftOf = v; return true; });
            Register(String("RelativePanel.Above"),
                     [](UiElement& e, const String& v, XamlContext& c)
            { c.HintFor(&e).RpAbove = v; return true; });
            Register(String("Gap"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* relative = dynamic_cast<RelativePanel*>(&e);
                if (relative == nullptr) { return false; }
                relative->Gap = XamlPropertyBinder::ParseInt(v, 4);
                return true;
            });
            Register(String("PaneLength"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* navigation = dynamic_cast<NavigationView*>(&e))
                {
                    navigation->PaneLength = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                return false;
            });
            Register(String("IsPaneOpen"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* split = dynamic_cast<SplitView*>(&e))
                {
                    split->SetIsPaneOpen(ParseBool(v));
                    return true;
                }
                if (auto* navigation = dynamic_cast<NavigationView*>(&e))
                {
                    navigation->SetIsPaneOpen(ParseBool(v));
                    return true;
                }
                return false;
            });
            Register(String("IsOpen"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* dropDown = dynamic_cast<DropDownButton*>(&e))
                {
                    dropDown->SetOpen(ParseBool(v));
                    return true;
                }
                if (auto* tip = dynamic_cast<TeachingTip*>(&e))
                {
                    tip->SetOpen(ParseBool(v));
                    return true;
                }
                if (auto* toggle = dynamic_cast<ToggleSplitButton*>(&e))
                {
                    toggle->IsOpen = ParseBool(v);
                    toggle->InvalidateVisual();
                    return true;
                }
                if (auto* dialog = dynamic_cast<ContentDialog*>(&e))
                {
                    if (ParseBool(v)) { dialog->Show(); }
                    else { dialog->Hide(ContentDialog::DialogResult::Close); }
                    return true;
                }
                if (auto* palette = dynamic_cast<CommandPalette*>(&e))
                {
                    if (ParseBool(v)) { (void)palette->Open(); }
                    else { (void)palette->Close(); }
                    return true;
                }
                return false;
            });
            Register(String("OpenPaneLength"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* split = dynamic_cast<SplitView*>(&e);
                if (split == nullptr) { return false; }
                split->OpenPaneLength = XamlPropertyBinder::ParseInt(v);
                return true;
            });
            Register(String("CompactPaneLength"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* split = dynamic_cast<SplitView*>(&e);
                if (split == nullptr) { return false; }
                split->CompactPaneLength = XamlPropertyBinder::ParseInt(v);
                return true;
            });
            Register(String("PanePlacement"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* split = dynamic_cast<SplitView*>(&e);
                if (split == nullptr) { return false; }
                split->PlacementSide = (v == String("Right"))
                    ? SplitView::PanePlacement::Right
                    : SplitView::PanePlacement::Left;
                return true;
            });
            Register(String("SplitViewDisplayMode"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* split = dynamic_cast<SplitView*>(&e);
                if (split == nullptr) { return false; }
                if (v == String("Overlay")) { split->Mode = SplitView::DisplayMode::Overlay; }
                else if (v == String("CompactOverlay"))
                { split->Mode = SplitView::DisplayMode::CompactOverlay; }
                else if (v == String("CompactInline"))
                { split->Mode = SplitView::DisplayMode::CompactInline; }
                else { split->Mode = SplitView::DisplayMode::Inline; }
                return true;
            });
            Register(String("LastChildFill"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* dock = dynamic_cast<DockPanel*>(&e);
                if (dock == nullptr) { return false; }
                dock->LastChildFill = ParseBool(v);
                return true;
            });
            Register(String("ItemWidth"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* wrap = dynamic_cast<WrapPanel*>(&e))
                {
                    wrap->ItemWidth = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                if (auto* center = dynamic_cast<NotificationCenter*>(&e))
                {
                    center->ItemWidth = XamlPropertyBinder::ParseInt(v);
                    center->InvalidateMeasure();
                    return true;
                }
                auto* view = dynamic_cast<ItemsView*>(&e);
                if (view == nullptr)
                {
                    auto* carousel = dynamic_cast<Carousel*>(&e);
                    if (carousel == nullptr) { return false; }
                    carousel->ItemWidth = XamlPropertyBinder::ParseInt(v);
                    carousel->InvalidateMeasure();
                    return true;
                }
                view->ItemWidth = XamlPropertyBinder::ParseInt(v);
                view->InvalidateMeasure();
                return true;
            });
            Register(String("ItemHeight"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* wrap = dynamic_cast<WrapPanel*>(&e))
                {
                    wrap->ItemHeight = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                auto* panel = dynamic_cast<VirtualizingStackPanel*>(&e);
                if (panel != nullptr)
                {
                    panel->ItemHeight = XamlPropertyBinder::ParseInt(v);
                    panel->InvalidateMeasure();
                    return true;
                }
                if (auto* center = dynamic_cast<NotificationCenter*>(&e))
                {
                    center->ItemHeight = XamlPropertyBinder::ParseInt(v);
                    center->InvalidateMeasure();
                    return true;
                }
                auto* view = dynamic_cast<ItemsView*>(&e);
                if (view == nullptr)
                {
                    auto* carousel = dynamic_cast<Carousel*>(&e);
                    if (carousel == nullptr)
                    {
                        auto* accordion = dynamic_cast<Accordion*>(&e);
                        if (accordion == nullptr) { return false; }
                        accordion->HeaderHeight = XamlPropertyBinder::ParseInt(v);
                        accordion->InvalidateMeasure();
                        return true;
                    }
                    carousel->ItemHeight = XamlPropertyBinder::ParseInt(v);
                    carousel->InvalidateMeasure();
                    return true;
                }
                view->ItemHeight = XamlPropertyBinder::ParseInt(v);
                view->InvalidateMeasure();
                return true;
            });
            Register(String("RowSpacing"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* grid = dynamic_cast<Grid*>(&e))
                {
                    grid->RowSpacing = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                auto* masonry = dynamic_cast<MasonryPanel*>(&e);
                if (masonry != nullptr)
                {
                    masonry->RowSpacing = XamlPropertyBinder::ParseInt(v);
                    masonry->InvalidateMeasure();
                    return true;
                }
                auto* view = dynamic_cast<ItemsView*>(&e);
                if (view == nullptr) { return false; }
                view->RowSpacing = XamlPropertyBinder::ParseInt(v);
                view->InvalidateMeasure();
                return true;
            });
            Register(String("ColumnSpacing"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* grid = dynamic_cast<Grid*>(&e))
                {
                    grid->ColumnSpacing = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                auto* masonry = dynamic_cast<MasonryPanel*>(&e);
                if (masonry != nullptr)
                {
                    masonry->ColumnSpacing = XamlPropertyBinder::ParseInt(v);
                    masonry->InvalidateMeasure();
                    return true;
                }
                auto* view = dynamic_cast<ItemsView*>(&e);
                if (view == nullptr) { return false; }
                view->ColumnSpacing = XamlPropertyBinder::ParseInt(v);
                view->InvalidateMeasure();
                return true;
            });
            Register(String("NumberOfPages"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* pager = dynamic_cast<PipsPager*>(&e);
                if (pager == nullptr) { return false; }
                pager->NumberOfPages = XamlPropertyBinder::ParseInt(v, 1);
                return true;
            });
            Register(String("SelectedPageIndex"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* pager = dynamic_cast<PipsPager*>(&e);
                if (pager == nullptr) { return false; }
                (void)pager->SetSelectedPage(XamlPropertyBinder::ParseInt(v));
                return true;
            });
            Register(String("ItemCount"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* repeater = dynamic_cast<ItemsRepeater*>(&e))
                {
                    repeater->ItemCount = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                auto* view = dynamic_cast<ItemsView*>(&e);
                if (view == nullptr) { return false; }
                view->ItemCount = XamlPropertyBinder::ParseInt(v);
                view->InvalidateMeasure();
                return true;
            });
            Register(String("Pane1Length"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* twoPane = dynamic_cast<TwoPaneView*>(&e);
                if (twoPane == nullptr) { return false; }
                twoPane->Pane1Length = XamlPropertyBinder::ParseInt(v);
                return true;
            });
            Register(String("MinWideModeWidth"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* twoPane = dynamic_cast<TwoPaneView*>(&e);
                if (twoPane == nullptr) { return false; }
                twoPane->MinWideModeWidth = XamlPropertyBinder::ParseInt(v);
                return true;
            });
            Register(String("DropDownButton.IsOpen"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* dropDown = dynamic_cast<DropDownButton*>(&e);
                if (dropDown == nullptr) { return false; }
                dropDown->SetOpen(ParseBool(v));
                return true;
            });
            Register(String("TeachingTip.IsOpen"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* tip = dynamic_cast<TeachingTip*>(&e);
                if (tip == nullptr) { return false; }
                tip->SetOpen(ParseBool(v));
                return true;
            });
            Register(String("PrimaryButtonText"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* dialog = dynamic_cast<ContentDialog*>(&e);
                if (dialog == nullptr) { return false; }
                dialog->PrimaryButtonText = v;
                return true;
            });
            Register(String("SecondaryButtonText"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* dialog = dynamic_cast<ContentDialog*>(&e);
                if (dialog == nullptr) { return false; }
                dialog->SecondaryButtonText = v;
                return true;
            });
            Register(String("CloseButtonText"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                auto* dialog = dynamic_cast<ContentDialog*>(&e);
                if (dialog == nullptr) { return false; }
                dialog->CloseButtonText = v;
                return true;
            });
            Register(String("Title"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* tip = dynamic_cast<TeachingTip*>(&e))
                {
                    tip->Title = v;
                    return true;
                }
                if (auto* pane = dynamic_cast<DockPane*>(&e))
                {
                    pane->Title = v;
                    return true;
                }
                if (auto* dialog = dynamic_cast<ContentDialog*>(&e))
                {
                    dialog->Title = v;
                    return true;
                }
                return false;
            });
            Register(String("Subtitle"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* tip = dynamic_cast<TeachingTip*>(&e);
                if (tip == nullptr) { return false; }
                tip->Subtitle = v;
                return true;
            });
            Register(String("Rows"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* grid = dynamic_cast<UniformGrid*>(&e);
                if (grid == nullptr) { return false; }
                grid->Rows = XamlPropertyBinder::ParseInt(v);
                return true;
            });
            Register(String("Columns"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* grid = dynamic_cast<UniformGrid*>(&e))
                {
                    grid->Columns = XamlPropertyBinder::ParseInt(v);
                    return true;
                }
                auto* masonry = dynamic_cast<MasonryPanel*>(&e);
                if (masonry == nullptr) { return false; }
                masonry->Columns = XamlPropertyBinder::ParseInt(v);
                masonry->InvalidateMeasure();
                return true;
            });
            Register(String("Tag"), [](UiElement& e, const String& v, XamlContext&)
            { e.Tag = v; return true; });
            Register(String("TextAlignment"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* box = dynamic_cast<TextBox*>(&e);
                if (box == nullptr) { return false; }
                if (v == String("Center")) { box->TextAlignment = UiTextAlignment::Center; }
                else if (v == String("Right")) { box->TextAlignment = UiTextAlignment::Right; }
                else { box->TextAlignment = UiTextAlignment::Left; }
                return true;
            });
            Register(String("Placeholder"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* box = dynamic_cast<TextBox*>(&e))
                {
                    box->Placeholder = v;
                    return true;
                }
                if (auto* editor = dynamic_cast<TagEditor*>(&e))
                {
                    editor->Placeholder = v;
                    return true;
                }
                if (auto* palette = dynamic_cast<CommandPalette*>(&e))
                {
                    palette->Placeholder = v;
                    palette->InvalidateVisual();
                    return true;
                }
                return false;
            });
            Register(String("IsReadOnly"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* box = dynamic_cast<TextBox*>(&e))
                {
                    box->IsReadOnly = ParseBool(v);
                    return true;
                }
                if (auto* rating = dynamic_cast<Rating*>(&e))
                {
                    rating->IsReadOnly = ParseBool(v);
                    return true;
                }
                if (auto* editor = dynamic_cast<TagEditor*>(&e))
                {
                    editor->IsReadOnly = ParseBool(v);
                    return true;
                }
                return false;
            });
            Register(String("MaxLength"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* box = dynamic_cast<TextBox*>(&e);
                if (box == nullptr) { return false; }
                const Int32 length = ParseInt(v);
                box->MaxLength = length < 0 ? 0 : static_cast<SizeType>(length);
                return true;
            });
            Register(String("IsChecked"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* check = dynamic_cast<CheckBox*>(&e))
                {
                    check->IsChecked = ParseBool(v);
                    return true;
                }
                if (auto* radio = dynamic_cast<RadioButton*>(&e))
                {
                    radio->IsChecked = ParseBool(v);
                    return true;
                }
                if (auto* toggle = dynamic_cast<ToggleSplitButton*>(&e))
                {
                    (void)toggle->SetChecked(ParseBool(v));
                    return true;
                }
                return false;
            });
            Register(String("Header"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (auto* tab = dynamic_cast<TabItem*>(&e)) { tab->Header = v; return true; }
                if (auto* group = dynamic_cast<GroupBox*>(&e)) { group->Header = v; return true; }
                if (auto* expander = dynamic_cast<Expander*>(&e)) { expander->Header = v; return true; }
                return false;
            });
            Register(String("MaxWidth"), [](UiElement& e, const String& v, XamlContext&)
            { e.MaxWidth = XamlPropertyBinder::ParseInt(v); return true; });
            Register(String("MaxHeight"), [](UiElement& e, const String& v, XamlContext&)
            { e.MaxHeight = XamlPropertyBinder::ParseInt(v); return true; });
            Register(String("IsHitTestVisible"), [](UiElement& e, const String& v, XamlContext&)
            { e.IsHitTestVisible = (v == String("True") || v == String("true") || v == String("1"));
              return true; });
            Register(String("ToolTip"), [](UiElement& e, const String& v, XamlContext&)
            { e.ToolTip = v; return true; });
            Register(String("Visibility"), [](UiElement& e, const String& v, XamlContext&)
            {
                if (v == String("Collapsed")) { e.SetVisibility(UiVisibility::Collapsed); }
                else if (v == String("Hidden")) { e.SetVisibility(UiVisibility::Hidden); }
                else { e.SetVisibility(UiVisibility::Visible); }
                return true;
            });
            Register(String("IsEnabled"), [](UiElement& e, const String& v, XamlContext&)
            { e.IsEnabled = v != String("False") && v != String("false"); return true; });
            Register(String("HorizontalAlignment"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                if (v == String("Left")) { e.HorizontalAlignment = UiHorizontalAlignment::Left; }
                else if (v == String("Center")) { e.HorizontalAlignment = UiHorizontalAlignment::Center; }
                else if (v == String("Right")) { e.HorizontalAlignment = UiHorizontalAlignment::Right; }
                else { e.HorizontalAlignment = UiHorizontalAlignment::Stretch; }
                return true;
            });
            Register(String("VerticalAlignment"),
                     [](UiElement& e, const String& v, XamlContext&)
            {
                if (v == String("Top")) { e.VerticalAlignment = UiVerticalAlignment::Top; }
                else if (v == String("Center")) { e.VerticalAlignment = UiVerticalAlignment::Center; }
                else if (v == String("Bottom")) { e.VerticalAlignment = UiVerticalAlignment::Bottom; }
                else { e.VerticalAlignment = UiVerticalAlignment::Stretch; }
                return true;
            });
            Register(String("Orientation"), [](UiElement& e, const String& v, XamlContext&)
            {
                auto* panel = dynamic_cast<StackPanel*>(&e);
                if (panel == nullptr) { return false; }
                panel->Orientation = v == String("Horizontal")
                                         ? UiOrientation::Horizontal : UiOrientation::Vertical;
                return true;
            });
            Register(String("Grid.Row"), [](UiElement& e, const String& v, XamlContext& c)
            {
                c.HintFor(&e).Row = static_cast<SizeType>(ParseInt(v));
                c.HintFor(&e).HasCell = true;
                return true;
            });
            Register(String("Grid.Column"), [](UiElement& e, const String& v, XamlContext& c)
            {
                c.HintFor(&e).Column = static_cast<SizeType>(ParseInt(v));
                c.HintFor(&e).HasCell = true;
                return true;
            });
            Register(String("Grid.RowSpan"), [](UiElement& e, const String& v, XamlContext& c)
            {
                const Int32 span = ParseInt(v, 1);
                c.HintFor(&e).RowSpan = static_cast<SizeType>(span < 1 ? 1 : span);
                c.HintFor(&e).HasCell = true;
                return true;
            });
            Register(String("Grid.ColumnSpan"), [](UiElement& e, const String& v,
                                                   XamlContext& c)
            {
                const Int32 span = ParseInt(v, 1);
                c.HintFor(&e).ColumnSpan = static_cast<SizeType>(span < 1 ? 1 : span);
                c.HintFor(&e).HasCell = true;
                return true;
            });
            Register(String("Dock"), [](UiElement& e, const String& v, XamlContext& c)
            {
                c.HintFor(&e).Dock = ParseDock(v);
                c.HintFor(&e).HasDock = true;
                return true;
            });
            Register(String("DockPanel.Dock"), [](UiElement& e, const String& v, XamlContext& c)
            {
                c.HintFor(&e).Dock = ParseDock(v);
                c.HintFor(&e).HasDock = true;
                return true;
            });
            Register(String("Canvas.Left"), [](UiElement& e, const String& v, XamlContext& c)
            {
                c.HintFor(&e).Left = ParseInt(v);
                c.HintFor(&e).HasLeft = true;
                return true;
            });
            Register(String("Canvas.Top"), [](UiElement& e, const String& v, XamlContext& c)
            {
                c.HintFor(&e).Top = ParseInt(v);
                c.HintFor(&e).HasTop = true;
                return true;
            });
            Register(String("SelectedIndex"), [](UiElement& e, const String& v, XamlContext& c)
            {
                const Int32 index = ParseInt(v, -1);
                if (auto* tabs = dynamic_cast<TabView*>(&e))
                {
                    tabs->SelectedIndex = index;
                    tabs->NormalizeSelection();
                    return true;
                }
                if (auto* selector = dynamic_cast<SelectorBar*>(&e))
                {
                    selector->SelectedIndex = index;
                    selector->NormalizeSelection();
                    return true;
                }
                if (auto* radios = dynamic_cast<RadioButtons*>(&e))
                {
                    (void)radios->Select(index);
                    return true;
                }
                if (auto* flip = dynamic_cast<FlipView*>(&e))
                {
                    flip->SelectedIndex = index;
                    flip->NormalizeSelection();
                    return true;
                }
                if (auto* switcher = dynamic_cast<ViewSwitcher*>(&e))
                {
                    switcher->SelectedIndex = index;
                    switcher->NormalizeSelection();
                    return true;
                }
                if (auto* view = dynamic_cast<ItemsView*>(&e))
                {
                    (void)view->SetSelectedIndex(index);
                    return true;
                }
                if (auto* pivot = dynamic_cast<Pivot*>(&e))
                {
                    (void)pivot->SetSelectedIndex(index);
                    return true;
                }
                if (auto* carousel = dynamic_cast<Carousel*>(&e))
                {
                    (void)carousel->SetSelectedIndex(index);
                    return true;
                }
                if (dynamic_cast<ComboBox*>(&e) != nullptr ||
                    dynamic_cast<ListBox*>(&e) != nullptr ||
                    dynamic_cast<TabControl*>(&e) != nullptr)
                {
                    // 属性在子项之前解析：先记下来，等 Items/标签页齐了再应用
                    c.PendingSelection[&e] = index;
                    return true;
                }
                return false;
            });
            Register(String("Text"), [](UiElement& e, const String& v, XamlContext&)
            { return XamlLoaderDetail::SetText(e, v); });
            Register(String("Content"), [](UiElement& e, const String& v, XamlContext&)
            { return XamlLoaderDetail::SetText(e, v); });
        }

    private:
        /// <summary>设置控件文本（各控件字段名不统一，集中在辅助函数里）。</summary>
        struct XamlLoaderDetail
        {
            /// <summary>函数 <c>SetText</c>：按参数完成对应操作。</summary>
            /// <param name="element">输入参数 <c>element</c>。</param>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static bool SetText(UiElement& element, const String& value)
            {
                if (auto* p = dynamic_cast<TextBlock*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<Button*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<TextBox*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<CheckBox*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<RadioButton*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<Label*>(&element)) { p->Content = value; return true; }
                if (auto* p = dynamic_cast<StatusBarItem*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<DropDownButton*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<SelectableTextBlock*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<Hyperlink*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<Badge*>(&element)) { p->SetText(value); return true; }
                if (auto* p = dynamic_cast<Avatar*>(&element)) { p->Initials = value; return true; }
                if (auto* p = dynamic_cast<Chip*>(&element)) { p->SetText(value); return true; }
                if (auto* p = dynamic_cast<SplitButton*>(&element)) { p->SetText(value); return true; }
                if (auto* toggle = dynamic_cast<ToggleSplitButton*>(&element))
                {
                    toggle->Text = value;
                    toggle->InvalidateMeasure();
                    return true;
                }
                if (auto* p = dynamic_cast<DropdownButton*>(&element)) { p->Text = value; return true; }
                if (auto* p = dynamic_cast<TagEditor*>(&element)) { p->Text = value; return true; }
                return false;
            }

            /// <summary>图标名 → 枚举（与 C++ 枚举名一致，大小写敏感）。</summary>
            /// <param name="text">图标名。</param>
            /// <param name="kind">输出枚举。</param>
            /// <returns>识别成功返回 true。</returns>
            [[nodiscard]] static bool ParseIconKind(const String& text, GuiIconKind& kind)
            {
                struct Entry final
                {
                    const char* Name;
                    GuiIconKind Kind;
                };
                static constexpr Entry entries[] = {
                    {"Check", GuiIconKind::Check},
                    {"ChevronRight", GuiIconKind::ChevronRight},
                    {"ChevronDown", GuiIconKind::ChevronDown},
                    {"ChevronUp", GuiIconKind::ChevronUp},
                    {"ChevronLeft", GuiIconKind::ChevronLeft},
                    {"Plus", GuiIconKind::Plus},
                    {"Minus", GuiIconKind::Minus},
                    {"Close", GuiIconKind::Close},
                    {"Star", GuiIconKind::Star},
                    {"Info", GuiIconKind::Info},
                    {"Warning", GuiIconKind::Warning},
                    {"Play", GuiIconKind::Play},
                    {"Pause", GuiIconKind::Pause},
                    {"Refresh", GuiIconKind::Refresh},
                    {"Download", GuiIconKind::Download},
                    {"Upload", GuiIconKind::Upload},
                    {"Home", GuiIconKind::Home},
                    {"Menu", GuiIconKind::Menu},
                    {"Search", GuiIconKind::Search},
                    {"Bell", GuiIconKind::Bell},
                    {"User", GuiIconKind::User},
                    {"Grid", GuiIconKind::Grid},
                    {"Settings", GuiIconKind::Settings},
                };
                const StringView view = text.View();
                for (const Entry& entry : entries)
                {
                    if (view == StringView(entry.Name))
                    {
                        kind = entry.Kind;
                        return true;
                    }
                }
                return false;
            }

            /// <summary>按逗号切分（去空白、忽略空段）。</summary>
            /// <param name="text">文本。</param>
            /// <returns>分段列表。</returns>
            [[nodiscard]] static std::vector<String> SplitComma(const String& text)
            {
                std::vector<String> parts;
                SizeType start = 0;
                for (;;)
                {
                    const SizeType comma = text.IndexOf(',', start);
                    const SizeType end = comma == InvalidIndex ? text.Length() : comma;
                    String part(text.Data() + start, end - start);
                    part = part.Trim();
                    if (!part.IsEmpty()) { parts.push_back(part); }
                    if (comma == InvalidIndex) { break; }
                    start = comma + 1;
                }
                return parts;
            }
        };

        friend class XamlPropertyBinderAccess;
        [[nodiscard]] static bool IsInteger(const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
            }
            return !text.IsEmpty();
        }

        [[nodiscard]] static Collections::Dictionary<String, Setter>& table()
        {
            static Collections::Dictionary<String, Setter> value;
            return value;
        }
    };

    /// <summary>把一个 XAML 属性setter应用到元素。</summary>
    inline bool ApplyXamlProperty(UiElement& element, const String& name,
                                  const String& value, XamlContext& context)
    {
        if (name == String("Command"))
        {
            // Command="名字"：先查上下文命令表，再查 DataContext 的命令
            GuiCommand command;
            GuiCommand* registered = context.Commands.TryGetValue(value);
            bool found = registered != nullptr;
            if (found) { command = *registered; }
            if (!found && context.DataContext != nullptr)
            {
                found = context.DataContext->TryGetCommand(StringView(value), command);
            }
            if (!found) { return false; }
            if (auto* button = dynamic_cast<Button*>(&element))
            {
                button->Command = command;
                return true;
            }
            return false;
        }
        return XamlPropertyBinder::Apply(name, element, value, context);
    }

    /// <summary>XAML 加载器：把 XAML 文本变成 UiElement 树。</summary>
    class XamlLoader final
    {
    public:
        /// <summary>构造 <c>XamlLoader</c>：按参数初始化实例。</summary>
        XamlLoader() = delete;

        /// <summary>解析 XAML 并返回根元素（所有权归调用方）。</summary>
        /// <param name="xaml">XAML 文本。</param>
        /// <param name="context">上下文（错误会写回这里）。</param>
        /// <returns>成功返回根元素；失败返回 nullptr。</returns>
        [[nodiscard]] static UiElement* Load(const String& xaml, XamlContext& context)
        {
            XamlElementFactory::EnsureBuiltins();
            XamlPropertyBinder::EnsureBuiltins();
            EnsureStyleProperties();
            const Xml::Linq::XDocument document = Xml::Linq::XDocument::Parse(xaml);
            const Xml::Linq::XElement* root = document.Root();
            if (root == nullptr)
            {
                context.Error(String("XAML 根节点不存在"));
                return nullptr;
            }
            UiElement* element = Build(*root, context);
            if (element == nullptr)
            {
                context.Error(String("XAML 根节点无法构造: ") + root->Name().LocalName());
            }
            return element;
        }

        /// <summary>解析 XAML 并挂到表面上。</summary>
        /// <param name="xaml">XAML 文本。</param>
        /// <param name="surface">目标表面。</param>
        /// <param name="context">上下文。</param>
        /// <returns>成功返回 true。</returns>
        /// <summary>从文件加载 XAML（自动把文件目录设为 BasePath）。</summary>
        /// <param name="path">文件路径。</param>
        /// <param name="surface">目标表面。</param>
        /// <param name="context">上下文。</param>
        /// <returns>成功返回 true。</returns>
        static bool ApplyFile(const String& path, UiSurface& surface, XamlContext& context)
        {
            String text;
            if (!IO::File::ReadAllText(path, text))
            {
                context.Error(String("打不开 XAML 文件: ") + path);
                return false;
            }
            if (context.BasePath.IsEmpty())
            {
                SizeType slash = path.LastIndexOf('/');
                if (slash == InvalidIndex) { slash = path.LastIndexOf('\\'); }
                if (slash != InvalidIndex)
                {
                    context.BasePath = String(path.Data(), slash);
                }
            }
            return Apply(text, surface, context);
        }

        /// <summary>函数 <c>Apply</c>：按参数完成对应操作。</summary>
        /// <param name="xaml">输入参数 <c>xaml</c>。</param>
        /// <param name="surface">输入参数 <c>surface</c>。</param>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        static bool Apply(const String& xaml, UiSurface& surface, XamlContext& context)
        {
            UiElement* root = Load(xaml, context);
            if (root == nullptr)
            {
                return false;
            }
            // 有错误就不挂树：调用方通常把 Apply 的返回值当作「XAML 完全可用」的信号。
            if (context.HasErrors())
            {
                delete root;
                return false;
            }
            surface.SetRoot(root);
            WireEvents(context);
            return true;
        }

    private:
        /// <summary>注册 XAML 动态资源可用的颜色属性。</summary>
        static void EnsureStyleProperties()
        {
            static bool ready = false;
            if (ready) { return; }
            ready = true;
            GuiStylePropertyRegistry::Register(String("Background"),
                [](UiElement& e, const GuiStyleValue& v)
                { if (v.IsColor()) { e.Background = v.ColorValue; } });
            GuiStylePropertyRegistry::Register(String("Foreground"),
                [](UiElement& e, const GuiStyleValue& v)
                { if (v.IsColor()) { e.ApplyThemeForeground(v.ColorValue); } });
            GuiStylePropertyRegistry::Register(String("BorderBrush"),
                [](UiElement& e, const GuiStyleValue& v)
                { if (v.IsColor()) { e.BorderBrush = v.ColorValue; } });
            GuiStylePropertyRegistry::Register(String("ShadowColor"),
                [](UiElement& e, const GuiStyleValue& v)
                { if (v.IsColor()) { e.ShadowColor = v.ColorValue; } });
            GuiStylePropertyRegistry::Register(String("NormalBackground"),
                [](UiElement& e, const GuiStyleValue& v)
                {
                    auto* button = dynamic_cast<Button*>(&e);
                    if (button != nullptr && v.IsColor())
                    {
                        button->NormalBackground = v.ColorValue;
                        button->Background = v.ColorValue;
                    }
                });
            GuiStylePropertyRegistry::Register(String("HoverBackground"),
                [](UiElement& e, const GuiStyleValue& v)
                {
                    auto* button = dynamic_cast<Button*>(&e);
                    if (button != nullptr && v.IsColor()) { button->HoverBackground = v.ColorValue; }
                });
            GuiStylePropertyRegistry::Register(String("PressedBackground"),
                [](UiElement& e, const GuiStyleValue& v)
                {
                    auto* button = dynamic_cast<Button*>(&e);
                    if (button != nullptr && v.IsColor()) { button->PressedBackground = v.ColorValue; }
                });
        }

        /// <summary>取标记扩展的参数部分。</summary>
        /// <param name="text">完整扩展文本。</param>
        /// <returns>参数文本。</returns>
        [[nodiscard]] static String ExtensionArgument(const String& text)
        {
            if (text.Length() < 2) { return String(); }
            const String body(text.Data() + 1, text.Length() - 2);
            const SizeType space = body.IndexOf(' ');
            if (space == InvalidIndex) { return String(); }
            String key(body.Data() + space + 1, body.Length() - space - 1);
            return key.Trim();
        }

        /// <summary>解析资源字典（Color / SolidColorBrush / x:Key）。</summary>
        /// <param name="node">ResourceDictionary 节点。</param>
        /// <param name="context">上下文。</param>
        static void ParseResources(const Xml::Linq::XElement& node, XamlContext& context)
        {
            if (context.Resources == nullptr)
            {
                context.Error(String("XAML 资源需要 ResourceDictionary 上下文"));
                return;
            }
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                (void)attribute;
            }
            for (const Xml::Linq::XElement& child : node.Elements())
            {
                String key;
                String colorText;
                for (const Xml::Linq::XAttribute& attribute : child.Attributes())
                {
                    const String name = attribute.Name().LocalName();
                    if (name == String("Key")) { key = attribute.Value(); }
                    else if (name == String("Color")) { colorText = attribute.Value(); }
                }
                if (key.IsEmpty()) { key = child.Name().LocalName(); }
                if (colorText.IsEmpty()) { colorText = child.Value(); }
                Drawing::Color color;
                if (!XamlPropertyBinder::ParseColor(colorText, color))
                {
                    context.Error(String("无效 XAML 颜色资源: ") + key);
                    continue;
                }
                context.Resources->AddColor(key, color);
            }
        }

        /// <summary>把 Style 节点解析进指定样式表。</summary>
        /// <param name="node">Style 节点。</param>
        /// <param name="context">上下文。</param>
        /// <param name="target">目标样式表。</param>
        static void ParseStyleInto(const Xml::Linq::XElement& node, XamlContext& context,
                                   StyleSheet& target)
        {
            StyleRule rule;
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                const String name = attribute.Name().LocalName();
                if (name == String("TargetType"))
                {
                    String type = attribute.Value();
                    const SizeType colon = type.IndexOf(':');
                    if (colon != InvalidIndex)
                    {
                        type = String(type.Data() + colon + 1, type.Length() - colon - 1);
                    }
                    rule.Selector.Type = type;
                }
                else if (name == String("BasedOn"))
                {
                    rule.BasedOn = attribute.Value();
                }
                else if (name == String("Key"))
                {
                    rule.Name = attribute.Value();
                }
                else if (name == String("StyleKey"))
                {
                    rule.Selector.Key = attribute.Value();
                }
            }
            for (const Xml::Linq::XElement& setter : node.Elements())
            {
                if (setter.Name().LocalName() != String("Setter")) { continue; }
                String property;
                String value;
                for (const Xml::Linq::XAttribute& attribute : setter.Attributes())
                {
                    const String name = attribute.Name().LocalName();
                    if (name == String("Property")) { property = attribute.Value(); }
                    else if (name == String("Value")) { value = attribute.Value(); }
                }
                if (property.IsEmpty()) { continue; }
                const String resolved = ResolveMarkup(value, context);
                Drawing::Color color;
                if (XamlPropertyBinder::ParseColor(resolved, color))
                {
                    if (property == String("Background")) { rule.Setters.Background = color; }
                    else if (property == String("Foreground")) { rule.Setters.Foreground = color; }
                    else if (property == String("BorderBrush")) { rule.Setters.BorderBrush = color; }
                    else if (property == String("ShadowColor")) { rule.Setters.ShadowColor = color; }
                    else if (property == String("HoverBackground"))
                    {
                        rule.Setters.HoverBackground = color;
                    }
                    else if (property == String("PressedBackground"))
                    {
                        rule.Setters.PressedBackground = color;
                    }
                    else
                    {
                        rule.Setters.SetProperty(property, GuiStyleValue::FromColor(color));
                    }
                }
                else if (property == String("CornerRadius"))
                {
                    rule.Setters.CornerRadius = XamlPropertyBinder::ParseInt(resolved);
                }
                else if (property == String("BorderThickness"))
                {
                    rule.Setters.BorderThickness = XamlPropertyBinder::ParseInt(resolved, 1);
                }
                else if (property == String("Margin"))
                {
                    UiThickness thickness;
                    if (!XamlPropertyBinder::ParseThickness(resolved, thickness))
                    {
                        context.Error(String("invalid Margin: ") + resolved);
                        continue;
                    }
                    rule.Setters.HasMargin = true;
                    rule.Setters.Margin = thickness;
                }
                else if (property == String("Padding"))
                {
                    UiThickness thickness;
                    if (!XamlPropertyBinder::ParseThickness(resolved, thickness))
                    {
                        context.Error(String("invalid Padding: ") + resolved);
                        continue;
                    }
                    rule.Setters.HasPadding = true;
                    rule.Setters.Padding = thickness;
                }
                else if (property == String("HorizontalAlignment"))
                {
                    rule.Setters.HasHorizontalAlignment = true;
                    rule.Setters.HorizontalAlignment =
                        resolved == String("Left") ? UiHorizontalAlignment::Left
                        : resolved == String("Center") ? UiHorizontalAlignment::Center
                        : resolved == String("Right") ? UiHorizontalAlignment::Right
                                                      : UiHorizontalAlignment::Stretch;
                }
                else if (property == String("VerticalAlignment"))
                {
                    rule.Setters.HasVerticalAlignment = true;
                    rule.Setters.VerticalAlignment =
                        resolved == String("Top") ? UiVerticalAlignment::Top
                        : resolved == String("Center") ? UiVerticalAlignment::Center
                        : resolved == String("Bottom") ? UiVerticalAlignment::Bottom
                                                       : UiVerticalAlignment::Stretch;
                }
                else if (property == String("FontScale"))
                {
                    rule.Setters.FontScale = XamlPropertyBinder::ParseInt(resolved, 1);
                }
                else
                {
                    // 自定义属性：纯数字按整数写，其余按文本写，交给属性注册表解释
                    bool numeric = !resolved.IsEmpty();
                    for (SizeType i = 0; i < resolved.Length(); ++i)
                    {
                        if (resolved[i] < '0' || resolved[i] > '9') { numeric = false; break; }
                    }
                    rule.Setters.SetProperty(property,
                        numeric ? GuiStyleValue::FromInt(XamlPropertyBinder::ParseInt(resolved))
                                : GuiStyleValue::FromText(resolved));
                }
            }
            target.Add(std::move(rule));
        }

        /// <summary>解析 Style 节点进上下文样式表。</summary>
        /// <param name="node">Style 节点。</param>
        /// <param name="context">上下文。</param>
        static void ParseStyle(const Xml::Linq::XElement& node, XamlContext& context)
        {
            if (context.Styles == nullptr)
            {
                context.Error(String("XAML 样式需要 StyleSheet 上下文"));
                return;
            }
            ParseStyleInto(node, context, *context.Styles);
        }

        /// <summary>解析 Grid 的行/列定义集合。</summary>
        /// <param name="node">RowDefinitions/ColumnDefinitions 节点。</param>
        /// <param name="grid">目标 Grid。</param>
        /// <param name="rows">true 解析行，false 解析列。</param>
        static void ParseGridDefinitions(const Xml::Linq::XElement& node, UiElement& grid,
                                         bool rows)
        {
            auto* target = dynamic_cast<Grid*>(&grid);
            if (target == nullptr) { return; }
            for (const Xml::Linq::XElement& definition : node.Elements())
            {
                String text;
                String sharedGroup;
                for (const Xml::Linq::XAttribute& attribute : definition.Attributes())
                {
                    const String key = attribute.Name().LocalName();
                    if (key == String("Height") || key == String("Width"))
                    {
                        text = attribute.Value();
                    }
                    else if (key == String("SharedSizeGroup"))
                    {
                        sharedGroup = attribute.Value();
                    }
                }
                GridLength length = ParseGridLength(text);
                if (!sharedGroup.IsEmpty())
                {
                    length = GridLength::Shared(sharedGroup);
                }
                if (rows) { target->AddRow(length); }
                else { target->AddColumn(length); }
            }
        }

        /// <summary>解析 GridLength（"Auto" / "*" / "2*" / "120"）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>长度。</returns>
        [[nodiscard]] static GridLength ParseGridLength(const String& text)
        {
            if (text.IsEmpty()) { return GridLength::Star(1); }
            if (text == String("Auto")) { return GridLength::Auto(); }
            const SizeType star = text.IndexOf('*');
            if (star != InvalidIndex)
            {
                const String weightText(text.Data(), star);
                const Int32 weight = weightText.IsEmpty() ? 1
                                                          : XamlPropertyBinder::ParseInt(weightText, 1);
                return GridLength::Star(weight < 1 ? 1 : weight);
            }
            return GridLength::Pixels(XamlPropertyBinder::ParseInt(text, 100));
        }

        /// <summary>解析 &lt;Styles Theme="Dark|Light"&gt; 容器。</summary>
        /// <param name="node">容器节点。</param>
        /// <param name="context">上下文。</param>
        static void ParseThemeStyles(const Xml::Linq::XElement& node, XamlContext& context)
        {
            if (context.ThemeStyles == nullptr)
            {
                context.Error(String("XAML 双主题样式需要 ThemeStyleSet 上下文"));
                return;
            }
            bool dark = true;
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                if (attribute.Name().LocalName() != String("Theme")) { continue; }
                dark = attribute.Value() != String("Light");
            }
            StyleSheet& target = context.ThemeStyles->For(dark);
            for (const Xml::Linq::XElement& child : node.Elements())
            {
                if (child.Name().LocalName() == String("Style"))
                {
                    ParseStyleInto(child, context, target);
                }
            }
        }

        /// <summary>解析外链样式文件（StyleSheet Source="..."）。</summary>
        /// <param name="node">StyleSheet 节点。</param>
        /// <param name="context">上下文。</param>
        static void LoadStyleSheet(const Xml::Linq::XElement& node, XamlContext& context)
        {
            String source;
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                if (attribute.Name().LocalName() == String("Source"))
                {
                    source = attribute.Value();
                }
            }
            if (source.IsEmpty())
            {
                context.Error(String("StyleSheet 缺少 Source"));
                return;
            }
            String path = source;
            const bool absolute = path.Length() > 1 &&
                (path[0] == '/' || path[0] == '\\' ||
                 (path.Length() > 2 && path[1] == ':'));
            if (!absolute && !context.BasePath.IsEmpty())
            {
                path = context.BasePath + String("/") + path;
            }
            const String text = IO::File::ReadAllText(path);
            if (text.IsEmpty())
            {
                context.Error(String("样式文件读取失败: ") + path);
                return;
            }
            const Xml::Linq::XDocument document = Xml::Linq::XDocument::Parse(text);
            const Xml::Linq::XElement* root = document.Root();
            if (root == nullptr)
            {
                context.Error(String("样式文件解析失败: ") + path);
                return;
            }
            const String name = root->Name().LocalName();
            if (name == String("StyleSheet"))
            {
                for (const Xml::Linq::XElement& child : root->Elements())
                {
                    if (child.Name().LocalName() == String("Styles"))
                    {
                        ParseThemeStyles(child, context);
                    }
                    else if (child.Name().LocalName() == String("Style"))
                    {
                        ParseStyle(child, context);
                    }
                }
            }
            else if (name == String("Styles"))
            {
                ParseThemeStyles(*root, context);
            }
            else if (name == String("Style"))
            {
                ParseStyle(*root, context);
            }
            else
            {
                context.Error(String("样式文件根元素不支持: ") + name);
            }
        }

        /// <summary>把加载期收集的事件属性接到注册表处理器上。</summary>
        /// <param name="context">上下文。</param>
        static void WireEvents(XamlContext& context)
        {
            for (SizeType i = 0; i < context.EventBindings.Count(); ++i)
            {
                const XamlContext::EventBinding& binding = context.EventBindings[i];
                if (binding.Element == nullptr) { continue; }
                if (binding.Event != String("Click"))
                {
                    context.Error(String("未支持的 XAML 事件: ") + binding.Event);
                    continue;
                }
                auto* button = dynamic_cast<Button*>(binding.Element);
                if (button == nullptr)
                {
                    context.Error(String("Click 只能绑定到 Button"));
                    continue;
                }
                const String handlerName = binding.Handler;
                button->AddClickHandler(
                    [handlerName](Button& source)
                    { (void)XamlEventRegistry::Invoke(handlerName, source); });
            }
        }

        /// <summary>递归构建一个元素及其子树。</summary>
        /// <param name="node">XML 节点。</param>
        /// <param name="context">上下文。</param>
        /// <returns>新元素；失败返回 nullptr。</returns>
        [[nodiscard]] static UiElement* Build(const Xml::Linq::XElement& node,
                                              XamlContext& context)
        {
            const String name = node.Name().LocalName();
            // 属性元素语法（如 <Button.Background>）不在本子集内，但忽略而非报错
            if (name.IndexOf('.') != InvalidIndex) { return nullptr; }
            if (name == String("ResourceDictionary"))
            {
                ParseResources(node, context);
                return nullptr;
            }
            if (name == String("Styles"))
            {
                ParseThemeStyles(node, context);
                return nullptr;
            }
            if (name == String("StyleSheet"))
            {
                LoadStyleSheet(node, context);
                return nullptr;
            }
            if (name == String("Style"))
            {
                ParseStyle(node, context);
                return nullptr;
            }
            UiElement* element = XamlElementFactory::Create(name);
            if (element == nullptr)
            {
                context.Error(String("未知 XAML 元素: ") + name);
                return nullptr;
            }
            bool hasTextAttribute = false;
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                const String key = attribute.Name().LocalName();
                if (key == String("Foreground")) { continue; }   // 第二轮再应用
                String bindingPath;
                bool bindingTwoWay = false;
                if (TryParseBindingEx(attribute.Value(), bindingPath, bindingTwoWay))
                {
                    (void)context.Bind(*element, key, bindingPath, bindingTwoWay);
                    continue;
                }
                if (key == String("Click"))
                {
                    XamlContext::EventBinding binding;
                    binding.Element = element;
                    binding.Event = key;
                    binding.Handler = attribute.Value();
                    context.EventBindings.PushBack(binding);
                    continue;
                }
                // DynamicResource 要在 ResolveMarkup 之前判断：后者会把它变成字面颜色
                const bool dynamic = attribute.Value().StartsWith(String("{DynamicResource"));
                String value = ResolveMarkup(attribute.Value(), context);
                if (dynamic)
                {
                    const String resourceKey = ExtensionArgument(attribute.Value());
                    if (context.Resources != nullptr)
                    {
                        context.Resources->BindColor(*element, resourceKey, key);
                    }
                    continue;
                }
                if (key == String("Name")) { element->Name = value; continue; }
                if (key == String("Text") || key == String("Content")) { hasTextAttribute = true; }
                if (!XamlPropertyBinder::Apply(key, *element, value, context))
                {
                    if (context.StrictProperties)
                    {
                        context.Error(String("未知 XAML 属性: ") + name + "." + key);
                    }
                }
            }
            // 显式前景色最后应用：背景 setter 可能自动推断了前景，别被文档顺序左右
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                if (attribute.Name().LocalName() != String("Foreground")) { continue; }
                String bindingPath;
                bool bindingTwoWay = false;
                if (TryParseBindingEx(attribute.Value(), bindingPath, bindingTwoWay))
                {
                    (void)context.Bind(*element, String("Foreground"), bindingPath,
                                       bindingTwoWay);
                    continue;
                }
                (void)XamlPropertyBinder::Apply(String("Foreground"), *element,
                                                ResolveMarkup(attribute.Value(), context),
                                                context);
            }
            // <Button>OK</Button> / <TextBlock>Hi</TextBlock>：元素文本即内容
            if (!hasTextAttribute && !node.HasElements())
            {
                String inlineText = node.Value();
                inlineText = inlineText.Trim();
                String bindingPath;
                bool bindingTwoWay = false;
                if (TryParseBindingEx(inlineText, bindingPath, bindingTwoWay))
                {
                    (void)context.Bind(*element, String("Text"), bindingPath, bindingTwoWay);
                }
                else if (!inlineText.IsEmpty())
                {
                    (void)XamlPropertyBinder::Apply(String("Text"), *element,
                                                    inlineText, context);
                }
            }
            for (const Xml::Linq::XElement& child : node.Elements())
            {
                const String childName = child.Name().LocalName();
                if (TryAppendItem(*element, child, context)) { continue; }
                if (childName == String("Grid.RowDefinitions") ||
                    childName == String("Grid.ColumnDefinitions"))
                {
                    ParseGridDefinitions(child, *element,
                                         childName == String("Grid.RowDefinitions"));
                    continue;
                }
                // 属性元素语法：<Button.Content>OK</Button.Content> /
                // <TabItem.Header>概览</TabItem.Header>（对应 WPF 的 Property Element）
                const SizeType dot = childName.IndexOf('.');
                if (dot != InvalidIndex)
                {
                    String owner(childName.Data(), dot);
                    String property(childName.Data() + dot + 1,
                                    childName.Length() - dot - 1);
                    if (!owner.IsEmpty() && owner != String(element->GetTypeName()))
                    {
                        context.Error(String("属性元素前缀与控件类型不符: ") + childName);
                        continue;
                    }
                    String value = child.Value().Trim();
                    if (value.IsEmpty())
                    {
                        for (const Xml::Linq::XAttribute& attribute : child.Attributes())
                        {
                            const String key = attribute.Name().LocalName();
                            if (key == String("Text") || key == String("Content") ||
                                key == String("Header") || key == String("Value"))
                            {
                                value = ResolveMarkup(attribute.Value(), context);
                            }
                        }
                    }
                    String bindingPath;
                    bool twoWay = false;
                    if (TryParseBindingEx(value, bindingPath, twoWay))
                    {
                        (void)context.Bind(*element, property, bindingPath, twoWay);
                    }
                    else if (!XamlPropertyBinder::Apply(property, *element, value, context))
                    {
                        context.Error(String("未知属性元素: ") + childName);
                    }
                    continue;
                }
                UiElement* built = Build(child, context);
                if (built == nullptr) { continue; }
                if (!AttachChild(*element, built, context))
                {
                    context.Error(String("元素不支持子元素: ") + name);
                    delete built;
                }
            }
            ApplyPendingSelection(*element, context);
            return element;
        }

        /// <summary>子项就绪后应用 SelectedIndex。</summary>
        /// <param name="element">宿主控件。</param>
        /// <param name="context">上下文。</param>
        static void ApplyPendingSelection(UiElement& element, XamlContext& context)
        {
            auto found = context.PendingSelection.find(&element);
            if (found == context.PendingSelection.end()) { return; }
            const Int32 index = found->second;
            if (index < 0) { return; }
            if (auto* combo = dynamic_cast<ComboBox*>(&element))
            {
                if (static_cast<SizeType>(index) < combo->Items.Count())
                {
                    combo->SelectedIndex = index;
                }
                return;
            }
            if (auto* list = dynamic_cast<ListBox*>(&element))
            {
                if (static_cast<SizeType>(index) < list->Items.Count())
                {
                    list->SelectedIndex = index;
                }
                return;
            }
            if (auto* tabs = dynamic_cast<TabControl*>(&element))
            {
                tabs->SetSelectedIndex(index);
            }
        }

        /// <summary>把列表/标签项简写挂到父控件（不创建控件树）。</summary>
        /// <param name="parent">父控件。</param>
        /// <param name="node">子节点。</param>
        /// <param name="context">上下文。</param>
        /// <returns>已作为「项」消费返回 true。</returns>
        /// <remarks>
        /// 支持 &lt;ComboBoxItem Content="A"/&gt;、&lt;ListBoxItem&gt;B&lt;/ListBoxItem&gt;
        /// 与 &lt;TabItem Header="T"&gt;内容&lt;/TabItem&gt;。这些不是普通子元素，
        /// 直接 AddChild 会被面板布局忽略，所以在这里转成控件的 Items/标签页。
        /// </remarks>
        static bool TryAppendItem(UiElement& parent, const Xml::Linq::XElement& node,
                                  XamlContext& context)
        {
            const String name = node.Name().LocalName();
            if (name != String("ComboBoxItem") && name != String("ListBoxItem") &&
                name != String("TabItem"))
            {
                return false;
            }
            String text;
            for (const Xml::Linq::XAttribute& attribute : node.Attributes())
            {
                const String key = attribute.Name().LocalName();
                if (key == String("Content") || key == String("Text") ||
                    key == String("Header"))
                {
                    text = ResolveMarkup(attribute.Value(), context);
                }
            }
            if (text.IsEmpty() && !node.HasElements()) { text = node.Value().Trim(); }

            if (name == String("ComboBoxItem"))
            {
                auto* combo = dynamic_cast<ComboBox*>(&parent);
                if (combo == nullptr) { return false; }
                combo->Items.PushBack(text);
                return true;
            }
            if (name == String("ListBoxItem"))
            {
                auto* list = dynamic_cast<ListBox*>(&parent);
                if (list == nullptr) { return false; }
                list->Items.PushBack(text);
                return true;
            }
            auto* tabs = dynamic_cast<TabControl*>(&parent);
            if (tabs == nullptr) { return false; }
            auto* item = new TabItem();
            item->Header = text;
            for (const Xml::Linq::XElement& child : node.Elements())
            {
                const String childName = child.Name().LocalName();
                const SizeType dot = childName.IndexOf('.');
                if (dot != InvalidIndex)
                {
                    // <TabItem.Header>…</TabItem.Header> 等属性元素
                    String property(childName.Data() + dot + 1,
                                    childName.Length() - dot - 1);
                    String value = child.Value().Trim();
                    if (!value.IsEmpty())
                    {
                        (void)XamlPropertyBinder::Apply(property, *item, value, context);
                    }
                    continue;
                }
                UiElement* built = Build(child, context);
                if (built != nullptr) { item->AddChild(built); }
            }
            tabs->AddTab(item);
            return true;
        }

        /// <summary>把子元素挂到父容器。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="child">子元素。</param>
        /// <returns>成功返回 true；非容器返回 false（调用方负责释放）。</returns>
        static bool AttachChild(UiElement& parent, UiElement* child, XamlContext& context)
        {
            auto applyHints = [&context](UiElement& host, UiElement& attached)
            {
                auto found = context.LayoutHints.find(&attached);
                if (found == context.LayoutHints.end()) { return; }
                const XamlContext::LayoutHint& hint = found->second;
                if (auto* grid = dynamic_cast<Grid*>(&host))
                {
                    if (hint.HasCell)
                    {
                        grid->SetCell(&attached, hint.Column, hint.Row,
                                      hint.ColumnSpan, hint.RowSpan);
                    }
                }
                else if (auto* dock = dynamic_cast<DockPanel*>(&host))
                {
                    if (hint.HasDock) { dock->SetDock(&attached, hint.Dock); }
                }
                else if (auto* relative = dynamic_cast<RelativePanel*>(&host))
                {
                    relative->SetPanelAlign(&attached, hint.RpLeft, hint.RpTop,
                                            hint.RpRight, hint.RpBottom);
                    if (!hint.RpRightOf.IsEmpty())
                    {
                        relative->SetRelation(&attached, 0, hint.RpRightOf);
                    }
                    if (!hint.RpBelow.IsEmpty())
                    {
                        relative->SetRelation(&attached, 1, hint.RpBelow);
                    }
                    if (!hint.RpLeftOf.IsEmpty())
                    {
                        relative->SetRelation(&attached, 2, hint.RpLeftOf);
                    }
                    if (!hint.RpAbove.IsEmpty())
                    {
                        relative->SetRelation(&attached, 3, hint.RpAbove);
                    }
                    if (!hint.RpAlignLeftWith.IsEmpty())
                    {
                        relative->SetAlignWith(&attached, 0, hint.RpAlignLeftWith);
                    }
                    if (!hint.RpAlignTopWith.IsEmpty())
                    {
                        relative->SetAlignWith(&attached, 1, hint.RpAlignTopWith);
                    }
                    if (!hint.RpAlignRightWith.IsEmpty())
                    {
                        relative->SetAlignWith(&attached, 2, hint.RpAlignRightWith);
                    }
                    if (!hint.RpAlignBottomWith.IsEmpty())
                    {
                        relative->SetAlignWith(&attached, 3, hint.RpAlignBottomWith);
                    }
                    if (!hint.RpAlignHorizontalCenterWith.IsEmpty())
                    {
                        relative->SetAlignWith(&attached, 4,
                                               hint.RpAlignHorizontalCenterWith);
                    }
                    if (!hint.RpAlignVerticalCenterWith.IsEmpty())
                    {
                        relative->SetAlignWith(&attached, 5,
                                               hint.RpAlignVerticalCenterWith);
                    }
                }
                else if (auto* canvas = dynamic_cast<Canvas*>(&host))
                {
                    // Canvas 以显式矩形定位：未写 Width/Height 的子元素取 0，需自行给定尺寸
                    const Int32 width = attached.DesiredWidth > 0 ? attached.DesiredWidth : 0;
                    const Int32 height = attached.DesiredHeight > 0 ? attached.DesiredHeight : 0;
                    canvas->SetChildRect(&attached,
                                         UiRect(hint.HasLeft ? hint.Left : 0,
                                                hint.HasTop ? hint.Top : 0, width, height));
                }
            };

            auto* panel = dynamic_cast<Panel*>(&parent);
            if (panel != nullptr)
            {
                panel->AddChild(child);
                applyHints(parent, *child);
                return true;
            }
            if (auto* viewbox = dynamic_cast<Viewbox*>(&parent))
            {
                viewbox->SetChild(child);
                return true;
            }
            if (auto* split = dynamic_cast<SplitView*>(&parent))
            {
                if (split->Pane() == nullptr) { split->SetPane(child); }
                else { split->SetContent(child); }
                return true;
            }
            if (auto* navigation = dynamic_cast<NavigationView*>(&parent))
            {
                const String header = child->Name.IsEmpty()
                    ? String("页") : child->Name;
                navigation->AddItem(header, child);
                return true;
            }
            if (auto* twoPane = dynamic_cast<TwoPaneView*>(&parent))
            {
                if (twoPane->Pane1() == nullptr) { twoPane->SetPane1(child); }
                else { twoPane->SetPane2(child); }
                return true;
            }
            if (auto* frame = dynamic_cast<Frame*>(&parent))
            {
                frame->Navigate(child);
                return true;
            }
            if (auto* status = dynamic_cast<StatusBar*>(&parent))
            {
                if (auto* item = dynamic_cast<StatusBarItem*>(child))
                {
                    status->AddItem(item);
                    return true;
                }
            }
            if (auto* dialog = dynamic_cast<ContentDialog*>(&parent))
            {
                if (dialog->Content() == nullptr)
                {
                    dialog->SetContent(child);
                    return true;
                }
            }
            if (auto* dockPane = dynamic_cast<DockPane*>(&parent))
            {
                if (dockPane->Content() == nullptr)
                {
                    dockPane->SetContent(child);
                    return true;
                }
            }
            if (auto* manager = dynamic_cast<DockingManager*>(&parent))
            {
                const SizeType slot = static_cast<SizeType>(manager->ChildCount());
                DockingManager::Edge edge = slot <= 4
                    ? static_cast<DockingManager::Edge>(slot)
                    : DockingManager::Edge::Center;
                const auto hinted = context.LayoutHints.find(child);
                if (hinted != context.LayoutHints.end() && hinted->second.HasDock)
                {
                    switch (hinted->second.Dock)
                    {
                    case UiDock::Left: edge = DockingManager::Edge::Left; break;
                    case UiDock::Top: edge = DockingManager::Edge::Top; break;
                    case UiDock::Right: edge = DockingManager::Edge::Right; break;
                    case UiDock::Bottom: edge = DockingManager::Edge::Bottom; break;
                    default: break;
                    }
                }
                if (auto* pane = dynamic_cast<DockPane*>(child))
                {
                    manager->SetPane(edge, pane);
                    return true;
                }
            }
            auto* border = dynamic_cast<Border*>(&parent);
            if (border != nullptr && border->ChildCount() == 0)
            {
                border->AddChild(child);
                applyHints(parent, *child);
                return true;
            }
            return false;
        }

        /// <summary>解析标记扩展；目前只做资源替换，未识别的原样返回。</summary>
        /// <param name="text">属性值。</param>
        /// <param name="context">上下文。</param>
        /// <returns>解析后的文本。</returns>
        [[nodiscard]] static String ResolveMarkup(const String& text, XamlContext& context)
        {
            if (!text.StartsWith(String("{")) || !text.EndsWith(String("}")))
            {
                return text;
            }
            const String body(text.Data() + 1, text.Length() - 2);
            const SizeType space = body.IndexOf(' ');
            if (space == InvalidIndex) { return text; }
            const String kind(body.Data(), space);
            String key(body.Data() + space + 1, body.Length() - space - 1);
            key = key.Trim();
            if (kind != String("StaticResource") && kind != String("DynamicResource"))
            {
                return text;
            }
            if (context.Resources == nullptr)
            {
                context.Error(String("标记扩展需要 ResourceDictionary: ") + text);
                return text;
            }
            Drawing::Color color;
            if (context.Resources->TryGetColor(key, color))
            {
                // 以 #AARRGGBB 形式回传，交给颜色属性 setter
                String result = String("#");
                UInt32 argb = color.ToArgb();
                const char* digits = "0123456789ABCDEF";
                for (Int32 shift = 28; shift >= 0; shift -= 4)
                {
                    result.PushBack(digits[(argb >> shift) & 0xFu]);
                }
                return result;
            }
            String value;
            if (context.Resources->TryGetString(key, value)) { return value; }
            context.Error(String("资源未找到: ") + key);
            return text;
        }
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_GUIXAML_H
