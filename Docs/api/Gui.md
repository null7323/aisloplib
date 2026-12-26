# ASL API 参考 · Gui

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 67 |
| 类型 / 别名 | 378 |
| 方法 / 函数 | 3091 |
| 字段 | 1266 |
| 枚举值 | 162 |
| 符号总数 | 4897 |
| 已文档化 | 4897 |

## 头文件

- `ASL/Gui/Gui.h`
- `ASL/Gui/GuiAnimation.h`
- `ASL/Gui/GuiBinding.h`
- `ASL/Gui/GuiCharts.h`
- `ASL/Gui/GuiChartsAdvanced.h`
- `ASL/Gui/GuiChartsExtra.h`
- `ASL/Gui/GuiChartsMore.h`
- `ASL/Gui/GuiContainers.h`
- `ASL/Gui/GuiControls.h`
- `ASL/Gui/GuiDamageRegion.h`
- `ASL/Gui/GuiDataBinding.h`
- `ASL/Gui/GuiDataDisplay.h`
- `ASL/Gui/GuiDatePicker.h`
- `ASL/Gui/GuiDocking.h`
- `ASL/Gui/GuiDragDrop.h`
- `ASL/Gui/GuiFileDialog.h`
- `ASL/Gui/GuiFontFamily.h`
- `ASL/Gui/GuiFontService.h`
- `ASL/Gui/GuiGeometry.h`
- `ASL/Gui/GuiHardware.h`
- `ASL/Gui/GuiHardwareWindow.h`
- `ASL/Gui/GuiInputControls.h`
- `ASL/Gui/GuiInteraction.h`
- `ASL/Gui/GuiInteractiveMore.h`
- `ASL/Gui/GuiItemsControl.h`
- `ASL/Gui/GuiKanbanBoard.h`
- `ASL/Gui/GuiLayoutMore.h`
- `ASL/Gui/GuiMenusMore.h`
- `ASL/Gui/GuiNavigation.h`
- `ASL/Gui/GuiNotificationCenter.h`
- `ASL/Gui/GuiOverlays.h`
- `ASL/Gui/GuiPrimitives.h`
- `ASL/Gui/GuiProgressMore.h`
- `ASL/Gui/GuiShapes.h`
- `ASL/Gui/GuiShell.h`
- `ASL/Gui/GuiSystemFont.h`
- `ASL/Gui/GuiTables.h`
- `ASL/Gui/GuiTemplates.h`
- `ASL/Gui/GuiTextEditor.h`
- `ASL/Gui/GuiTextLayout.h`
- `ASL/Gui/GuiTextMore.h`
- `ASL/Gui/GuiThemes.h`
- `ASL/Gui/GuiThemingMore.h`
- `ASL/Gui/GuiTransitions.h`
- `ASL/Gui/GuiTriggersMore.h`
- `ASL/Gui/GuiWidgets.h`
- `ASL/Gui/GuiWinUIAccordion.h`
- `ASL/Gui/GuiWinUICarousel.h`
- `ASL/Gui/GuiWinUIColor.h`
- `ASL/Gui/GuiWinUICommandPalette.h`
- `ASL/Gui/GuiWinUIExtra.h`
- `ASL/Gui/GuiWinUIFlip.h`
- `ASL/Gui/GuiWinUILayout.h`
- `ASL/Gui/GuiWinUIParallax.h`
- `ASL/Gui/GuiWinUIPivot.h`
- `ASL/Gui/GuiWinUIRefresh.h`
- `ASL/Gui/GuiWinUISwipe.h`
- `ASL/Gui/GuiWinUIToggleSplit.h`
- `ASL/Gui/GuiWindowFrame.h`
- `ASL/Gui/GuiWizard.h`
- `ASL/Gui/GuiWpfEssentials.h`
- `ASL/Gui/GuiXaml.h`
- `ASL/Gui/LayoutPerfKernels.h`
- `ASL/Gui/UiHtmlGenerator.h`
- `ASL/Gui/UiRuntime.h`
- `ASL/Gui/UiScriptBinding.h`
- `ASL/Gui/WebAppHost.h`

## ASL/Gui/Gui.h

#### `Position`（字段）

```cpp
UiPoint Position
```

表面坐标。

#### `Button`（字段）

```cpp
UiMouseButton Button = UiMouseButton::None
```

按键。

#### `Modifiers`（字段）

```cpp
GuiModifierKeys Modifiers = GuiModifierKeys::None
```

按下时的修饰键。

#### `MouseMoveEventArgs`（类型）

```cpp
struct MouseMoveEventArgs {
```

鼠标移动事件参数。

#### `MouseMoveEventArgs::Position`（字段）

```cpp
UiPoint Position
```

表面坐标。

#### `MouseMoveEventArgs::Modifiers`（字段）

```cpp
GuiModifierKeys Modifiers = GuiModifierKeys::None
```

移动时的修饰键。

#### `MouseWheelEventArgs`（类型）

```cpp
struct MouseWheelEventArgs {
```

鼠标滚轮事件参数。

#### `MouseWheelEventArgs::Position`（字段）

```cpp
UiPoint Position
```

表面坐标。

#### `MouseWheelEventArgs::Delta`（字段）

```cpp
Int32 Delta
```

滚轮增量（正 = 向上/远离用户；通常为 120 的倍数）。

#### `MouseWheelEventArgs::Modifiers`（字段）

```cpp
GuiModifierKeys Modifiers = GuiModifierKeys::None
```

滚轮时的修饰键。

#### `KeyEventArgs`（类型）

```cpp
struct KeyEventArgs {
```

键盘事件参数。

#### `KeyEventArgs::Key`（字段）

```cpp
UiKey Key = UiKey::None
```

语义键位。

#### `KeyEventArgs::Character`（字段）

```cpp
char Character = '\0'
```

可打印字符（非字符输入时为 '\0'）。

#### `KeyEventArgs::Modifiers`（字段）

```cpp
GuiModifierKeys Modifiers = GuiModifierKeys::None
```

按键时的修饰键（Ctrl/Shift/Alt）。

#### `UiElement`（类型）

```cpp
class UiElement {
```

UI 元素基类（WPF UIElement/FrameworkElement 的简化对应）。

#### `UiElement::~UiElement`（方法）

```cpp
virtual ~UiElement()
```

析构（同时析构全部子元素）。

#### `UiElement::void`（方法）

```cpp
DelegateList<void()> Destroying
```

析构通知（先于成员销毁触发）。

#### `UiElement::DesiredWidth`（字段）

```cpp
Int32 DesiredWidth = -1
```

期望宽度（-1 = 自动）。

#### `UiElement::DesiredHeight`（字段）

```cpp
Int32 DesiredHeight = -1
```

期望高度（-1 = 自动）。

#### `UiElement::MinWidth`（字段）

```cpp
Int32 MinWidth
```

最小宽度。

#### `UiElement::MinHeight`（字段）

```cpp
Int32 MinHeight
```

最小高度。

#### `UiElement::MaxWidth`（字段）

```cpp
Int32 MaxWidth
```

最大宽度（0 = 不限制；对应 WPF FrameworkElement.MaxWidth）。

#### `UiElement::MaxHeight`（字段）

```cpp
Int32 MaxHeight
```

最大高度（0 = 不限制）。

#### `UiElement::Margin`（字段）

```cpp
UiThickness Margin
```

外边距。

#### `UiElement::Padding`（字段）

```cpp
UiThickness Padding
```

内边距。

#### `UiElement::HorizontalAlignment`（字段）

```cpp
UiHorizontalAlignment HorizontalAlignment = UiHorizontalAlignment::Stretch
```

水平对齐。

#### `UiElement::VerticalAlignment`（字段）

```cpp
UiVerticalAlignment VerticalAlignment = UiVerticalAlignment::Stretch
```

垂直对齐。

#### `UiElement::HorizontalContentAlignment`（字段）

```cpp
UiHorizontalAlignment HorizontalContentAlignment = UiHorizontalAlignment::Center
```

内容水平对齐（对应 WPF HorizontalContentAlignment）。

#### `UiElement::VerticalContentAlignment`（字段）

```cpp
UiVerticalAlignment VerticalContentAlignment = UiVerticalAlignment::Center
```

内容垂直对齐（对应 WPF VerticalContentAlignment）。

#### `UiElement::FontFamily`（字段）

```cpp
String FontFamily
```

字体家族（空 = 继承界面字体）。

#### `UiElement::FontSize`（字段）

```cpp
Float32 FontSize = 0.0f
```

字号（磅；0 = 继承界面字号）。

#### `UiElement::FontStyle`（字段）

```cpp
Drawing::FontStyle FontStyle = Drawing::FontStyle::Regular
```

字重/斜体（对应 WPF FontWeight/FontStyle 的常用取值）。

#### `UiElement::FontOverride`（字段）

```cpp
const IGuiFontFace* FontOverride = nullptr
```

已解析的控件字体（由 XAML 或代码设置；空 = 继承）。

#### `UiElement::Visibility`（字段）

```cpp
UiVisibility Visibility = UiVisibility::Visible
```

可见性。

#### `UiElement::IsEnabled`（字段）

```cpp
bool IsEnabled = true
```

是否启用；禁用时不参与命中测试。

#### `UiElement::Name`（字段）

```cpp
String Name
```

元素名称；可通过树上的 FindName 查找。

#### `UiElement::ToolTip`（字段）

```cpp
String ToolTip
```

提示文本（对应 WPF FrameworkElement.ToolTip 的字符串形式）。

#### `UiElement::Tag`（字段）

```cpp
String Tag
```

用户数据标签（对应 WPF FrameworkElement.Tag）。

#### `UiElement::AccessKey`（字段）

```cpp
char AccessKey = '\0'
```

键盘助记符（Alt+键触发；'\0' 表示无）。

#### `UiElement::SetAccessKey`（方法）

```cpp
void SetAccessKey(char key) noexcept
```

设置键盘助记符（自动转小写，非 ASCII 可打印字符按 0 处理）。

- 参数 `key`：键。
#### `UiElement::OnAccessKey`（方法）

```cpp
virtual bool OnAccessKey()
```

响应 Alt 助记符；默认不处理，Button/CheckBox 等覆写。

- 返回：已处理返回 true。
#### `UiElement::AutomationName`（字段）

```cpp
String AutomationName
```

可访问性名称（对应 AutomationProperties.Name）。

#### `UiElement::AutomationHelpText`（字段）

```cpp
String AutomationHelpText
```

可访问性帮助文本（对应 AutomationProperties.HelpText）。

#### `UiElement::GetAutomationName`（方法）

```cpp
virtual String GetAutomationName() const
```

取可访问性名称；文本类控件在未设置时回退到自身文本。

- 返回：名称。
#### `UiElement::SetWidth`（方法）

```cpp
void SetWidth(Int32 value)
```

设置期望宽度（负值表示自动）并使布局失效。

#### `UiElement::SetHeight`（方法）

```cpp
void SetHeight(Int32 value)
```

设置期望高度（负值表示自动）并使布局失效。

#### `UiElement::SetMargin`（方法）

```cpp
void SetMargin(const UiThickness& value)
```

设置外边距并使布局失效。

#### `UiElement::SetPadding`（方法）

```cpp
void SetPadding(const UiThickness& value)
```

设置内边距并使布局失效。

#### `UiElement::SetVisibility`（方法）

```cpp
void SetVisibility(UiVisibility value)
```

设置可见性并使布局失效。

#### `UiElement::SetHorizontalAlignment`（方法）

```cpp
void SetHorizontalAlignment(UiHorizontalAlignment value)
```

设置水平对齐并使布局失效。

#### `UiElement::SetVerticalAlignment`（方法）

```cpp
void SetVerticalAlignment(UiVerticalAlignment value)
```

设置垂直对齐并使布局失效。

#### `UiElement::SetIsEnabled`（方法）

```cpp
void SetIsEnabled(bool value) noexcept
```

设置启用状态；禁用元素不会处理命中输入。

#### `UiElement::Background`（字段）

```cpp
Drawing::Color Background = Drawing::Color::Transparent
```

背景色（Transparent = 不绘制）。

#### `UiElement::BorderBrush`（字段）

```cpp
Drawing::Color BorderBrush = Drawing::Color::Transparent
```

边框色。

#### `UiElement::BorderThickness`（字段）

```cpp
Int32 BorderThickness = 1
```

边框厚度（像素）。

#### `UiElement::CornerRadius`（字段）

```cpp
Int32 CornerRadius
```

圆角半径（0 = 直角；按短边一半钳制）。

#### `UiElement::GradientTop`（字段）

```cpp
Drawing::Color GradientTop = Drawing::Color::Empty
```

渐变顶部颜色（Empty = 使用 Background）。

#### `UiElement::GradientBottom`（字段）

```cpp
Drawing::Color GradientBottom = Drawing::Color::Empty
```

渐变底部颜色（Empty = 使用 Background）。

#### `UiElement::ShadowColor`（字段）

```cpp
Drawing::Color ShadowColor = Drawing::Color::Empty
```

柔和阴影颜色（Empty/Transparent = 不绘制）。

#### `UiElement::ShadowOffsetX`（字段）

```cpp
Int32 ShadowOffsetX = 2
```

阴影水平偏移。

#### `UiElement::ShadowOffsetY`（字段）

```cpp
Int32 ShadowOffsetY = 4
```

阴影垂直偏移。

#### `UiElement::ShadowRadius`（字段）

```cpp
Int32 ShadowRadius = 6
```

阴影圆角半径。

#### `UiElement::StyleKey`（字段）

```cpp
String StyleKey
```

样式键（供 StyleSheet 选择器匹配）。

#### `UiElement::Classes`（字段）

```cpp
Collections::List<String> Classes
```

样式类名集合（供 StyleSheet 的 Class 选择器匹配）。

#### `UiElement::ZIndex`（字段）

```cpp
Int32 ZIndex
```

同一父元素内的绘制顺序（大者在上；相同值按添加顺序）。

- 说明：对应 WPF 的 Panel.ZIndex。只影响绘制与命中顺序，不影响布局。
#### `UiElement::Opacity`（字段）

```cpp
Float32 Opacity = 1.0f
```

元素及子树的整体不透明度（0..1；对应 WPF UIElement.Opacity）。

#### `UiElement::ClipToBounds`（字段）

```cpp
bool ClipToBounds = true
```

是否把自身内容与子元素裁剪到布局矩形（默认 true，保持既有行为）。

#### `UiElement::IsKeyboardFocused`（字段）

```cpp
bool IsKeyboardFocused = false
```

当前是否持有键盘焦点（由 UiSurface 维护，调用方按只读语义使用）。

#### `UiElement::ShowFocusVisual`（字段）

```cpp
bool ShowFocusVisual = true
```

是否绘制键盘焦点框（对应 WPF 的 FocusVisualStyle 开关）。

#### `UiElement::FromArgb`（方法）

```cpp
Drawing::Color FocusVisualColor = Drawing::Color::FromArgb(0xFF0078D7u)
```

键盘焦点框颜色。

#### `UiElement::FocusVisualInset`（字段）

```cpp
Int32 FocusVisualInset = 2
```

键盘焦点框相对元素边缘的内缩像素。

#### `UiElement::SetOpacity`（方法）

```cpp
void SetOpacity(Float32 value) noexcept
```

设置不透明度（钳制到 0..1）。

- 参数 `value`：不透明度。
#### `UiElement::AddClass`（方法）

```cpp
void AddClass(String name)
```

添加样式类（重复添加会被忽略）。

- 参数 `name`：类名。
#### `UiElement::RemoveClass`（方法）

```cpp
void RemoveClass(StringView name)
```

移除样式类。

- 参数 `name`：类名。
#### `UiElement::HasClass`（方法）

```cpp
bool HasClass(StringView name) const
```

是否带有指定样式类。

- 参数 `name`：类名。
- 返回：包含返回 true。
#### `UiElement::ClearClasses`（方法）

```cpp
void ClearClasses() noexcept
```

清空样式类。

#### `UiElement::SetCornerRadius`（方法）

```cpp
void SetCornerRadius(Int32 value) noexcept
```

设置圆角半径并使布局失效（布局尺寸不受影响，仅为重绘）。

- 参数 `value`：半径（负值按 0）。
#### `UiElement::SetStyleKey`（方法）

```cpp
void SetStyleKey(String key)
```

设置样式键。

- 参数 `key`：键。
#### `UiElement::SetGradient`（方法）

```cpp
void SetGradient(const Drawing::Color& top, const Drawing::Color& bottom)
```

设置垂直渐变；两者都为空时恢复纯色背景。

- 参数 `top`：顶部颜色。
- 参数 `bottom`：底部颜色。
#### `UiElement::SetShadow`（方法）

```cpp
void SetShadow(const Drawing::Color& color, Int32 offsetX = 2, Int32 offsetY = 4, Int32 radius = 6)
```

设置柔和阴影。

- 参数 `color`：颜色。
- 参数 `offsetX`：水平偏移。
- 参数 `offsetY`：垂直偏移。
- 参数 `radius`：阴影圆角。
#### `UiElement::GetParent`（方法）

```cpp
UiElement* GetParent() const noexcept
```

父元素（根为 nullptr）。

#### `UiElement::ChildCount`（方法）

```cpp
SizeType ChildCount() const noexcept
```

子元素数量。

#### `UiElement::GetChildAt`（方法）

```cpp
UiElement* GetChildAt(SizeType index) const
```

按下标取子元素。

- 参数 `index`：下标。
- 返回：子元素指针。
#### `UiElement::FindName`（方法）

```cpp
UiElement* FindName(StringView name) noexcept
```

按 Name 查找当前元素或后代；深度优先、先序匹配。

#### `UiElement::AddChild`（方法）

```cpp
void AddChild(UiElement* child)
```

接管子元素所有权并加入树（触发布局失效）。

- 参数 `child`：子元素（所有权转移）。
#### `UiElement::Add`（方法）

```cpp
Child& Add(Arguments&&... arguments)
```

创建、接管并返回子控件引用，便于直接组合界面树。

#### `UiElement::RemoveChildAt`（方法）

```cpp
virtual UiElement* RemoveChildAt(SizeType index)
```

移除并返回指定子元素（所有权交还调用方）。

- 参数 `index`：子元素下标。
- 返回：子元素指针；下标越界返回 nullptr。
- 说明：虚函数的理由：部分容器（TabControl / TreeView）除了 children 还维护 一份裸指针索引表，必须在移除时同步，否则索引表会指向已释放内存。
#### `UiElement::GetDesiredSize`（方法）

```cpp
const UiSize& GetDesiredSize() const noexcept
```

测量后的期望尺寸。

- 返回：期望尺寸。
#### `UiElement::GetFinalRect`（方法）

```cpp
const UiRect& GetFinalRect() const noexcept
```

排列后的最终矩形（表面绝对坐标）。

- 返回：最终矩形。
#### `UiElement::InvalidateMeasure`（方法）

```cpp
void InvalidateMeasure() noexcept
```

标记布局失效（沿父链上传）。

#### `UiElement::IsLayoutDirty`（方法）

```cpp
bool IsLayoutDirty() const noexcept
```

是否等待布局。

- 返回：布局脏时 true。
#### `UiElement::Measure`（方法）

```cpp
void Measure(const UiSize& available)
```

测量趟：约束可用空间，产出期望尺寸。

- 参数 `available`：可用空间。
#### `UiElement::Arrange`（方法）

```cpp
void Arrange(const UiRect& finalRect)
```

排列趟：确定最终矩形并递归子元素。

- 参数 `finalRect`：最终矩形（绝对坐标，含边距）。
#### `UiElement::HitTest`（方法）

```cpp
virtual UiElement* HitTest(const UiPoint& point)
```

命中测试：返回该点最顶层的可见元素（含自身）。

- 参数 `point`：表面坐标。
- 返回：命中元素；未命中返回 nullptr。
#### `UiElement::IsMouseOver`（字段）

```cpp
bool IsMouseOver = false
```

按下。

- 参数 `args`：事件参数。
- 返回：是否已处理。
- 说明：由 UiSurface 在移动事件里维护：命中链上的每个祖先都会被置为 true， 离开时整条链复位。触发器（GuiTemplates.h）直接读这个值做悬停样式。
#### `UiElement::IsFocusable`（方法）

```cpp
virtual bool IsFocusable() const noexcept
```

是否可以获得键盘焦点（ListView/ItemsControl 之类需要）。

- 返回：默认 false；子类按需覆写。
#### `UiElement::OnFocusChanged`（方法）

```cpp
virtual void OnFocusChanged(bool focused)
```

焦点变化通知。

- 参数 `focused`：是否获得焦点。
#### `UiElement::OnMousePressed`（方法）

```cpp
virtual bool OnMousePressed(const MouseButtonEventArgs& args)
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `UiElement::OnMouseReleased`（方法）

```cpp
virtual bool OnMouseReleased(const MouseButtonEventArgs& args)
```

释放。

- 参数 `args`：事件参数。
- 返回：是否已处理。
#### `UiElement::OnMouseMove`（方法）

```cpp
virtual bool OnMouseMove(const MouseMoveEventArgs& args)
```

移动。

- 参数 `args`：事件参数。
- 返回：是否已处理。
#### `UiElement::OnMouseWheel`（方法）

```cpp
virtual bool OnMouseWheel(const MouseWheelEventArgs& args)
```

滚轮虚函数（默认：不处理；ScrollViewer 等覆写）。

- 参数 `args`：事件参数。
- 返回：是否已处理。
#### `UiElement::OnKeyPressed`（方法）

```cpp
virtual bool OnKeyPressed(const KeyEventArgs& args)
```

键盘。

- 参数 `args`：事件参数。
- 返回：是否已处理。
#### `UiElement::AddMousePressedHandler`（方法）

```cpp
void AddMousePressedHandler(const Delegate<void(UiElement&, const MouseButtonEventArgs&)>& handler)
```

订阅按下事件。

- 参数 `handler`：回调。
#### `UiElement::AddMouseReleasedHandler`（方法）

```cpp
void AddMouseReleasedHandler(const Delegate<void(UiElement&, const MouseButtonEventArgs&)>& handler)
```

订阅释放事件。

- 参数 `handler`：回调。
#### `UiElement::AddMouseMoveHandler`（方法）

```cpp
void AddMouseMoveHandler(const Delegate<void(UiElement&, const MouseMoveEventArgs&)>& handler)
```

订阅移动事件。

- 参数 `handler`：回调。
#### `UiElement::AddKeyHandler`（方法）

```cpp
void AddKeyHandler(const Delegate<void(UiElement&, const KeyEventArgs&)>& handler)
```

订阅键盘事件。

- 参数 `handler`：回调。
#### `UiElement::AllowDrop`（字段）

```cpp
bool AllowDrop = false
```

是否接受作为放置目标。

#### `UiElement::OnDragEnter`（方法）

```cpp
virtual bool OnDragEnter(const GuiDragEventArgs& args)
```

拖拽进入；返回 true 表示接受（否则不会被当作目标）。

- 参数 `args`：事件参数。
- 返回：接受返回 true。
#### `UiElement::OnDragOver`（方法）

```cpp
virtual void OnDragOver(const GuiDragEventArgs& args)
```

拖拽在目标上方移动（不改变接受状态）。

- 参数 `args`：事件参数。
#### `UiElement::OnDragLeave`（方法）

```cpp
virtual void OnDragLeave()
```

拖拽离开目标。

#### `UiElement::OnDrop`（方法）

```cpp
virtual DragDropEffects OnDrop(const GuiDragEventArgs& args)
```

放下；返回接受的效果（None 表示不接受）。

- 参数 `args`：事件参数。
- 返回：效果。
#### `UiElement::CollectSharedSizesTree`（方法）

```cpp
virtual void CollectSharedSizesTree()
```

共享尺寸预扫描（Grid 会覆写；默认递归子树）。

#### `UiElement::InvalidateVisual`（方法）

```cpp
void InvalidateVisual()
```

标记本元素视觉脏（配合 UiSurface 局部重绘；定义见文件末尾）。

#### `UiElement::OnAnimationTick`（方法）

```cpp
virtual void OnAnimationTick(Int64 nowMs)
```

动画时钟推进（由 UiSurface::Tick 驱动；默认什么都不做）。

- 参数 `nowMs`：当前单调毫秒。
#### `UiElement::TickTree`（方法）

```cpp
void TickTree(Int64 nowMs)
```

递归推进动画时钟。

- 参数 `nowMs`：当前单调毫秒。
#### `UiElement::RenderSelfAndChildren`（方法）

```cpp
virtual void RenderSelfAndChildren(RenderContext& context)
```

绘制自身并递归子树（裁剪 = 自身矩形）。

- 参数 `context`：渲染上下文。
#### `UiElement::IsHitTestVisible`（字段）

```cpp
bool IsHitTestVisible = true
```

是否参与命中测试。

#### `UiElement::IsTabStop`（字段）

```cpp
bool IsTabStop = true
```

是否参与 Tab 焦点遍历（对应 WPF 的 IsTabStop；只对可聚焦元素有效）。

#### `UiElement::AsTextBox`（方法）

```cpp
virtual UiElement* AsTextBox() noexcept
```

类型查询（库禁 RTTI，供 Surface 做焦点转移）。

- 返回：TextBox 视角指针；非 TextBox 返回 nullptr。
#### `UiElement::AsTextBlock`（方法）

```cpp
virtual UiElement* AsTextBlock() noexcept
```

类型查询。

- 返回：TextBlock 视角指针。
#### `UiElement::AsButton`（方法）

```cpp
virtual UiElement* AsButton() noexcept
```

类型查询。

- 返回：Button 视角指针。
#### `UiElement::AsCheckBox`（方法）

```cpp
virtual UiElement* AsCheckBox() noexcept
```

类型查询。

- 返回：CheckBox 视角指针。
#### `UiElement::AsRadioButton`（方法）

```cpp
virtual UiElement* AsRadioButton() noexcept
```

类型查询。

- 返回：RadioButton 视角指针。
#### `UiElement::AsTabControl`（方法）

```cpp
virtual UiElement* AsTabControl() noexcept
```

类型查询。

- 返回：TabControl 视角指针；非 TabControl 返回 nullptr。
#### `UiElement::GetTypeName`（方法）

```cpp
virtual const char* GetTypeName() const noexcept
```

类型名（供样式选择器匹配；不依赖 RTTI）。

- 返回：静态类型名。
#### `UiElement::ApplyThemeAccent`（方法）

```cpp
virtual void ApplyThemeAccent(const Drawing::Color& color)
```

主题强调色钩子（默认忽略；图表/图标/徽章覆写）。

- 参数 `color`：强调色。
#### `UiElement::ApplyThemeForeground`（方法）

```cpp
virtual void ApplyThemeForeground(const Drawing::Color& color)
```

主题前景色钩子（默认忽略；轻量部件覆写）。

- 参数 `color`：前景色。
#### `UiElement::ApplyThemeSurface`（方法）

```cpp
virtual void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover)
```

主题表面/边框/悬停色钩子（默认忽略）。

- 参数 `surface`：次级表面色。
- 参数 `border`：边框色。
- 参数 `hover`：悬停表面色。
#### `UiElement::ApplyThemeFontScale`（方法）

```cpp
virtual void ApplyThemeFontScale(Int32 scale)
```

主题字体缩放钩子（默认忽略）。

- 参数 `scale`：缩放。
#### `Panel`（类型）

```cpp
class Panel : public UiElement {
```

面板基类（子元素集合）。

#### `Panel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Panel::Panel`（方法）

```cpp
Panel()
```

提供 `Panel` 相关的功能；具体语义见实现。

#### `Panel::ChildrenCount`（方法）

```cpp
SizeType ChildrenCount() const noexcept
```

子元素数量（便捷转发）。

- 返回：子元素数。
#### `StackPanel`（类型）

```cpp
class StackPanel final : public Panel {
```

堆叠面板。

#### `StackPanel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `StackPanel::Orientation`（字段）

```cpp
UiOrientation Orientation = UiOrientation::Vertical
```

排列方向。

#### `StackPanel::Spacing`（字段）

```cpp
Int32 Spacing
```

子元素间距（像素）。

#### `StackPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：求和子元素期望尺寸。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `StackPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：按方向依次分配。

- 参数 `finalRect`：最终矩形。
#### `GridLength`（类型）

```cpp
struct GridLength {
```

行列长度定义。

#### `GridLength::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

长度种类。

#### `GridLength::Pixel`（枚举值）

```cpp
Pixel
```

固定像素。

#### `GridLength::Star`（枚举值）

```cpp
Star
```

按比例分剩余空间（值 = 权重）。

#### `GridLength::Auto`（枚举值）

```cpp
Auto
```

按内容自适应。

#### `GridLength::KindValue`（字段）

```cpp
Kind KindValue = Kind::Pixel
```

种类。

#### `GridLength::Value`（字段）

```cpp
Int32 Value
```

像素值或星号权重。

#### `GridLength::SharedGroup`（字段）

```cpp
String SharedGroup
```

共享尺寸组名（非空 = 跨 Grid 取该组最大宽度）。

#### `GridLength::Shared`（方法）

```cpp
static GridLength Shared(String group)
```

按共享尺寸组自适应。

- 参数 `group`：组名。
- 返回：GridLength。
#### `GridLength::Pixels`（方法）

```cpp
static GridLength Pixels(Int32 pixels)
```

像素长度。

- 参数 `pixels`：像素数。
- 返回：GridLength。
#### `GridLength::Star`（方法）

```cpp
static GridLength Star(Int32 weight = 1)
```

星号长度。

- 参数 `weight`：权重（默认 1）。
- 返回：GridLength。
#### `GridLength::Auto`（方法）

```cpp
static GridLength Auto()
```

自适应长度。

- 返回：GridLength。
#### `Grid`（类型）

```cpp
class Grid final : public Panel {
```

表格面板（WPF Grid 的像素级对应：像素/星号/自动三种行高列宽）。

#### `Grid::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Grid::AddColumn`（方法）

```cpp
void AddColumn(const GridLength& length)
```

添加列定义。

- 参数 `length`：列宽。
#### `Grid::AddRow`（方法）

```cpp
void AddRow(const GridLength& length)
```

添加行定义。

- 参数 `length`：行高。
#### `Grid::ColumnSpacing`（字段）

```cpp
Int32 ColumnSpacing
```

列间距（像素；0 = 紧贴）。

#### `Grid::RowSpacing`（字段）

```cpp
Int32 RowSpacing
```

行间距（像素）。

#### `Grid::SharedSizeProbeWidth`（字段）

```cpp
static inline Int32 SharedSizeProbeWidth = 4096
```

共享尺寸采集时使用的探测尺寸（默认 4096）。

#### `Grid::SharedSizeProbeHeight`（字段）

```cpp
static inline Int32 SharedSizeProbeHeight = 4096
```

共享尺寸采集时使用的探测高度（默认 4096）。

#### `Grid::BeginSharedSizePass`（方法）

```cpp
static void BeginSharedSizePass()
```

开始一次跨 Grid 共享尺寸预扫描（UiSurface::Render 自动调用）。

#### `Grid::SharedSizeValue`（方法）

```cpp
static Int32 SharedSizeValue(const String& group)
```

查询共享尺寸组的当前最大宽度。

- 参数 `group`：组名。
- 返回：像素值；不存在返回 0。
#### `Grid::SharedSizeValue`（方法）

```cpp
static Int32 SharedSizeValue(const String& group, bool rows)
```

查询共享尺寸组的当前最大尺寸。

- 参数 `group`：组名。
- 参数 `rows`：true = 行高，false = 列宽。
- 返回：像素值；不存在返回 0。
#### `Grid::CollectSharedSizes`（方法）

```cpp
void CollectSharedSizes() const
```

采集本 Grid 中共享组的期望尺寸。

#### `Grid::CollectSharedSizesTree`（方法）

```cpp
void CollectSharedSizesTree() override
```

递归采集共享尺寸。

#### `Grid::ClearColumns`（方法）

```cpp
void ClearColumns()
```

清空列定义。

#### `Grid::ClearRows`（方法）

```cpp
void ClearRows()
```

清空行定义。

#### `Grid::SetCell`（方法）

```cpp
void SetCell(UiElement* child, SizeType column, SizeType row, SizeType columnSpan = 1, SizeType rowSpan = 1)
```

设置子元素所在的行列与跨度（附加属性，按子元素指针索引）。

- 参数 `child`：子元素（必须已 AddChild）。
- 参数 `column`：列下标。
- 参数 `row`：行下标。
- 参数 `columnSpan`：跨列数（≥1）。
- 参数 `rowSpan`：跨行数（≥1）。
- 说明：Auto 列/行只为不跨度的子元素计尺寸；跨度越大越适合配合 Pixel/Star。
#### `Grid::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：先算行列尺寸，再逐子测量其单元格。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `Grid::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：按行列累计偏移给每个子元素分配单元格矩形。

- 参数 `finalRect`：最终矩形。
#### `Border`（类型）

```cpp
class Border final : public UiElement {
```

单子元素包裹（边框 + 内边距）。

#### `Border::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Border::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：子元素 + 内边距 + 边框。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `Border::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：把子元素放进内边距内矩形。

- 参数 `finalRect`：最终矩形。
#### `TextBlock`（类型）

```cpp
class TextBlock final : public UiElement {
```

文本块。

#### `TextBlock::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TextBlock::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称：优先显式名称，其次文本内容。

#### `TextBlock::Text`（字段）

```cpp
String Text
```

文本内容。

#### `TextBlock::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `TextBlock::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放（整数倍）。

#### `TextBlock::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本并在尺寸变化时使布局失效。

#### `TextBlock::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本宽高 + 内边距。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `TextBlock::AsTextBlock`（方法）

```cpp
UiElement* AsTextBlock() noexcept override
```

类型查询覆写。

- 返回：this。
#### `TextBlock::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：绘制文本。

- 参数 `context`：渲染上下文。
#### `Button`（类型）

```cpp
class Button : public UiElement {
```

按钮（可派生以改变内容绘制，如 IconButton）。

#### `Button::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Button::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称：优先显式名称，其次按钮文本。

#### `Button::Text`（字段）

```cpp
String Text
```

按钮文本。

#### `Button::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `Button::FromArgb`（方法）

```cpp
Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFE1E1E1u)
```

常态背景。

#### `Button::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFD0EBFFu)
```

悬停背景。

#### `Button::FromArgb`（方法）

```cpp
Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFFB9D6F0u)
```

按下背景。

#### `Button::FromArgb`（方法）

```cpp
Drawing::Color ButtonBorder = Drawing::Color::FromArgb(0xFF707070u)
```

边框色。

#### `Button::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `Button::RippleEnabled`（字段）

```cpp
bool RippleEnabled = true
```

点击水波纹（Fluent 按下反馈）。

#### `Button::FromArgb`（方法）

```cpp
Drawing::Color RippleColor = Drawing::Color::FromArgb(0x80FFFFFFu)
```

水波纹颜色。

#### `Button::RippleDurationMs`（字段）

```cpp
Int32 RippleDurationMs = 320
```

水波纹时长（毫秒）。

#### `Button::Command`（字段）

```cpp
GuiCommand Command
```

可绑定的命令（XAML Command 属性或 {Binding}）。

#### `Button::RippleNowMs`（方法）

```cpp
static Int64 RippleNowMs()
```

当前单调时钟（毫秒）。

#### `Button::StartRipple`（方法）

```cpp
void StartRipple(const UiPoint& origin)
```

在指定位置启动水波纹。

- 参数 `origin`：按下位置。
#### `Button::StartRipple`（方法）

```cpp
void StartRipple(const UiPoint& origin, Int64 nowMs)
```

用给定时刻启动水波纹（可用假时钟做确定性测试）。

- 参数 `origin`：按下位置。
- 参数 `nowMs`：当前时刻（毫秒）。
#### `Button::IsRippleActive`（方法）

```cpp
bool IsRippleActive(Int64 nowMs) const
```

水波纹是否仍在播放。

- 参数 `nowMs`：当前时刻。
#### `Button::Button`（方法）

```cpp
Button()
```

构造 `Button`：按参数初始化实例。

#### `Button::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本并使布局失效；相同值不触发布局工作。

- 参数 `text`：新文本。
#### `Button::ClickToken`（别名）

```cpp
using ClickToken = DelegateList<void(Button&)>::Token
```

别名 `ClickToken`：等价于声明中的目标类型。

#### `Button::AddClickHandler`（方法）

```cpp
ClickToken AddClickHandler(const Delegate<void(Button&)>& handler)
```

订阅点击事件；返回令牌可在解除绑定时移除。

- 参数 `handler`：回调。
- 返回：用于 RemoveClickHandler 的令牌。
#### `Button::RemoveClickHandler`（方法）

```cpp
bool RemoveClickHandler(ClickToken token)
```

取消指定点击订阅。

- 参数 `token`：AddClickHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `Button::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本 + 内边距。

#### `Button::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，可用空格/回车激活。

- 返回：恒为 true。
#### `Button::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘激活：空格与回车等价于点击。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Button::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：进入按下态。

#### `Button::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：若仍在按钮内则触发 Click。

#### `Button::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：更新悬停态与背景。

#### `Button::AsButton`（方法）

```cpp
UiElement* AsButton() noexcept override
```

类型查询覆写。

#### `Button::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（派生类可覆写以同步自己的绘制颜色）。

#### `Button::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：背景 + 边框 + 居中文本。

#### `Button::OnAnimationTick`（方法）

```cpp
void OnAnimationTick(Int64 nowMs) override
```

动画时钟：水波纹到期后落旗，避免继续绘制。

#### `Button::PerformClick`（方法）

```cpp
bool PerformClick()
```

以编程方式触发 Click（AccessKey、命令与测试用）。

- 返回：已触发返回 true；禁用时返回 false。
#### `Button::OnAccessKey`（方法）

```cpp
bool OnAccessKey() override
```

Alt 助记符：等价于点击。

#### `CheckBox`（类型）

```cpp
class CheckBox final : public UiElement {
```

复选框。

#### `CheckBox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `CheckBox::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称：优先显式名称，其次标签文本。

#### `CheckBox::Text`（字段）

```cpp
String Text
```

标签文本。

#### `CheckBox::IsChecked`（字段）

```cpp
bool IsChecked = false
```

是否选中。

#### `CheckBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `CheckBox::BoxBorder`（字段）

```cpp
Drawing::Color BoxBorder = Drawing::Color::Black
```

选框边色。

#### `CheckBox::FromArgb`（方法）

```cpp
Drawing::Color CheckFill = Drawing::Color::FromArgb(0xFF0078D7u)
```

选中填充色。

#### `CheckBox::CheckedToken`（别名）

```cpp
using CheckedToken = DelegateList<void(CheckBox&, bool)>::Token
```

别名 `CheckedToken`：等价于声明中的目标类型。

#### `CheckBox::AddCheckedHandler`（方法）

```cpp
CheckedToken AddCheckedHandler(const Delegate<void(CheckBox&, bool)>& handler)
```

订阅选中变化；返回令牌可移除。

#### `CheckBox::RemoveCheckedHandler`（方法）

```cpp
bool RemoveCheckedHandler(CheckedToken token)
```

函数 `RemoveCheckedHandler`：按参数完成对应操作。

- 参数 `token`：输入参数 `token`。
- 返回：操作结果。
#### `CheckBox::SetText`（方法）

```cpp
void SetText(String text)
```

设置标签文本并使布局失效。

#### `CheckBox::SetIsChecked`（方法）

```cpp
void SetIsChecked(bool checkedValue)
```

设置选中态并通知全部订阅者。

#### `CheckBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：选框 + 文本。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `CheckBox::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，可用空格切换。

- 返回：恒为 true。
#### `CheckBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘切换：空格等价于点击。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `CheckBox::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

点击切换状态。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `CheckBox::AsCheckBox`（方法）

```cpp
UiElement* AsCheckBox() noexcept override
```

类型查询覆写。

- 返回：this。
#### `CheckBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：选框 + 对勾 + 标签。

- 参数 `context`：渲染上下文。
#### `CheckBox::Toggle`（方法）

```cpp
void Toggle()
```

切换选中状态并触发 Checked/Unchecked 回调。

#### `CheckBox::OnAccessKey`（方法）

```cpp
bool OnAccessKey() override
```

Alt 助记符：等价于切换。

#### `TextEditHistory`（类型）

```cpp
class TextEditHistory final {
```

文本撤销历史：保存修改前的文本与插入点，支持有限深度与重做。

#### `TextEditHistory::Capacity`（字段）

```cpp
SizeType Capacity = 100
```

历史深度上限（0 = 不记录）。

#### `TextEditHistory::Clear`（方法）

```cpp
void Clear() noexcept
```

清空撤销与重做栈。

#### `TextEditHistory::Record`（方法）

```cpp
void Record(const String& text, SizeType caret)
```

记录一次修改前的状态，并清空重做栈。

- 参数 `text`：修改前文本。
- 参数 `caret`：修改前插入点。
#### `TextEditHistory::CanUndo`（方法）

```cpp
bool CanUndo() const noexcept
```

是否有可撤销的历史。

#### `TextEditHistory::CanRedo`（方法）

```cpp
bool CanRedo() const noexcept
```

是否有可重做的历史。

#### `TextEditHistory::Undo`（方法）

```cpp
bool Undo(String& text, SizeType& caret)
```

撤销一步：当前状态压入重做栈，恢复上一状态。

- 参数 `text`：输入当前文本、输出恢复文本。
- 参数 `caret`：输入当前插入点、输出恢复插入点。
- 返回：发生恢复返回 true。
#### `TextEditHistory::Redo`（方法）

```cpp
bool Redo(String& text, SizeType& caret)
```

重做一步：当前状态压入撤销栈，恢复下一状态。

- 参数 `text`：输入当前文本、输出重做文本。
- 参数 `caret`：输入当前插入点、输出重做插入点。
- 返回：发生恢复返回 true。
#### `TextEditHistory::UndoCount`（方法）

```cpp
SizeType UndoCount() const noexcept
```

可撤销步数。

#### `TextEditHistory::RedoCount`（方法）

```cpp
SizeType RedoCount() const noexcept
```

可重做步数。

#### `TextBox`（类型）

```cpp
class TextBox final : public UiElement {
```

单行文本框。

#### `TextBox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TextBox::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称：优先显式名称，其次元素 Name。

#### `TextBox::Text`（字段）

```cpp
String Text
```

文本内容。

#### `TextBox::HasFocus`（字段）

```cpp
bool HasFocus = false
```

是否有焦点。

#### `TextBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `TextBox::FromArgb`（方法）

```cpp
Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

焦点边框色。

#### `TextBox::MaxLength`（字段）

```cpp
SizeType MaxLength
```

最大字符数（0 = 不限）。

#### `TextBox::Placeholder`（字段）

```cpp
String Placeholder
```

空文本时显示的占位提示（Watermark）。

#### `TextBox::TextAlignment`（字段）

```cpp
UiTextAlignment TextAlignment = UiTextAlignment::Left
```

文本对齐（对应 WPF TextBox.TextAlignment）。

#### `TextBox::FromArgb`（方法）

```cpp
Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF9A9A9Au)
```

占位提示颜色。

#### `TextBox::FromArgb`（方法）

```cpp
Drawing::Color SelectionColor = Drawing::Color::FromArgb(0x80339AF0u)
```

选区底色（默认半透明蓝）。

#### `TextBox::ScrollOffsetX`（字段）

```cpp
Int32 ScrollOffsetX
```

水平滚动偏移（像素）；文本不超出视口时恒为 0。

#### `TextBox::IsReadOnly`（字段）

```cpp
bool IsReadOnly = false
```

只读：可移动光标与选择，但不可改写文本。

#### `TextBox::IsUndoEnabled`（字段）

```cpp
bool IsUndoEnabled = true
```

是否记录撤销历史（对应 WPF IsUndoEnabled）。

#### `TextBox::HasValidationError`（字段）

```cpp
bool HasValidationError = false
```

是否处于校验失败状态（由绑定层或宿主写入）。

#### `TextBox::ValidationMessage`（字段）

```cpp
String ValidationMessage
```

校验失败消息（供宿主展示）。

#### `TextBox::FromArgb`（方法）

```cpp
Drawing::Color ErrorBorder = Drawing::Color::FromArgb(0xFFD13438u)
```

校验失败边框色。

#### `TextBox::void`（方法）

```cpp
Delegate<void(TextBox&)> TextChanged
```

文本变化回调。

#### `TextBox::ClipboardText`（字段）

```cpp
static inline String ClipboardText
```

进程内剪贴板（Ctrl+C/X/V；不访问系统剪贴板，与 TextEditor 一致）。

#### `TextBox::TextBox`（方法）

```cpp
TextBox()
```

提供 `TextBox` 相关的功能；具体语义见实现。

#### `TextBox::TextChangedToken`（别名）

```cpp
using TextChangedToken = DelegateList<void(TextBox&)>::Token
```

别名 `TextChangedToken`：等价于声明中的目标类型。

#### `TextBox::AddTextChangedHandler`（方法）

```cpp
TextChangedToken AddTextChangedHandler(const Delegate<void(TextBox&)>& handler)
```

订阅文本变化；返回令牌可在解除绑定时移除。

#### `TextBox::RemoveTextChangedHandler`（方法）

```cpp
bool RemoveTextChangedHandler(TextChangedToken token)
```

函数 `RemoveTextChangedHandler`：按参数完成对应操作。

- 参数 `token`：输入参数 `token`。
- 返回：操作结果。
#### `TextBox::CaretIndex`（方法）

```cpp
SizeType CaretIndex() const noexcept
```

当前插入点（0..Text.Length()）。

#### `TextBox::SetCaretIndex`（方法）

```cpp
void SetCaretIndex(SizeType index) noexcept
```

设置插入点（越界钳制），并清除选区。

- 参数 `index`：新插入点。
#### `TextBox::ViewportWidth`（方法）

```cpp
Int32 ViewportWidth() const noexcept
```

文本区可视宽度（扣除左右内边距）。

- 返回：视口宽度；布局前为 0。
#### `TextBox::TextStartX`（方法）

```cpp
Int32 TextStartX() const noexcept
```

文本起始 X（含对齐留白；滚动偏移由调用方减）。

#### `TextBox::MaxScrollOffsetX`（方法）

```cpp
Int32 MaxScrollOffsetX() const
```

水平滚动最大值（文本宽 + 光标位超出视口的像素数）。

- 返回：最大偏移；不溢出时为 0。
#### `TextBox::ClampScrollOffset`（方法）

```cpp
void ClampScrollOffset()
```

把水平偏移钳制到 0..MaxScrollOffsetX()。

#### `TextBox::ScrollToCaret`（方法）

```cpp
void ScrollToCaret()
```

滚动视口使插入点与 1 像素光标完整可见。

#### `TextBox::SelectionStart`（方法）

```cpp
SizeType SelectionStart() const noexcept
```

选区起点（无选区时等于插入点）。

#### `TextBox::SelectionEnd`（方法）

```cpp
SizeType SelectionEnd() const noexcept
```

选区终点（不含）。

#### `TextBox::SelectionLength`（方法）

```cpp
SizeType SelectionLength() const noexcept
```

选区长度（字符数）。

#### `TextBox::HasSelection`（方法）

```cpp
bool HasSelection() const noexcept
```

是否存在非空选区。

#### `TextBox::SelectedText`（方法）

```cpp
String SelectedText() const
```

取选中文本（无选区返回空串）。

#### `TextBox::Select`（方法）

```cpp
void Select(SizeType start, SizeType length) noexcept
```

选择 [start, start+length)，范围自动钳制。

- 参数 `start`：起点。
- 参数 `length`：长度。
#### `TextBox::SelectAll`（方法）

```cpp
void SelectAll() noexcept
```

全选。

#### `TextBox::ClearSelection`（方法）

```cpp
void ClearSelection() noexcept
```

清除选区（插入点保持不动）。

#### `TextBox::CanUndo`（方法）

```cpp
bool CanUndo() const noexcept
```

是否有可撤销的编辑。

#### `TextBox::CanRedo`（方法）

```cpp
bool CanRedo() const noexcept
```

是否有可重做的编辑。

#### `TextBox::Undo`（方法）

```cpp
bool Undo()
```

撤销一步（恢复文本与插入点并通知文本变化）。

- 返回：发生恢复返回 true。
#### `TextBox::Redo`（方法）

```cpp
bool Redo()
```

重做一步（恢复文本与插入点并通知文本变化）。

- 返回：发生恢复返回 true。
#### `TextBox::ClearUndoHistory`（方法）

```cpp
void ClearUndoHistory() noexcept
```

清空撤销与重做历史。

#### `TextBox::UndoCount`（方法）

```cpp
SizeType UndoCount() const noexcept
```

当前可撤销步数。

#### `TextBox::RedoCount`（方法）

```cpp
SizeType RedoCount() const noexcept
```

当前可重做步数。

#### `TextBox::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本、同步光标并触发文本变化通知（清空撤销历史）。

#### `TextBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本（或占位提示）+ 内边距 + 最小宽度。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `TextBox::SetFocus`（方法）

```cpp
void SetFocus(bool focused)
```

获得/失去焦点时刷新边框。

- 参数 `focused`：是否聚焦。
#### `TextBox::SetValidationError`（方法）

```cpp
void SetValidationError(bool hasError, String message = String())
```

设置校验错误态：错误时边框变红并保存消息（对应 WPF Validation.ErrorTemplate 的简化）。

- 参数 `hasError`：是否失败。
- 参数 `message`：失败消息。
#### `TextBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘编辑：字符插入 / 退格 / 删除 / 光标与选区移动 / 剪贴板。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `TextBox::PasteFromClipboard`（方法）

```cpp
bool PasteFromClipboard()
```

把进程内剪贴板内容插入到插入点（替换选区；遵守 MaxLength/IsReadOnly）。

- 返回：文本发生变化返回 true。
#### `TextBox::AsTextBox`（方法）

```cpp
TextBox* AsTextBox() noexcept override
```

类型查询覆写。

- 返回：this。
#### `TextBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：占位提示 / 选区 / 文本 / 光标（焦点边框由基类绘制）。

- 参数 `context`：渲染上下文。
#### `TextBox::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下左键：插入点定位到最近的字符边界（Shift 扩展选区）。

- 参数 `args`：事件参数。
- 返回：左键返回 true。
#### `TextBox::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

拖拽选择：锚点固定，插入点跟随鼠标 X。

- 参数 `args`：事件参数。
- 返回：正在拖拽返回 true。
#### `TextBox::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放左键结束拖拽选择。

- 参数 `args`：事件参数。
- 返回：结束了一次拖拽返回 true。
#### `TextBox::GetCaretIndex`（方法）

```cpp
SizeType GetCaretIndex() const noexcept
```

当前插入符字符下标（便于测试与导航）。

#### `UiSurface`（类型）

```cpp
class UiSurface final {
```

UI 表面：根元素 + 帧缓冲；负责布局驱动、渲染与输入路由。

#### `UiSurface::UiSurface`（方法）

```cpp
UiSurface(Int32 width, Int32 height, Float32 dpiScale = 1.0f) : frame(PhysicalSize(width, dpiScale), PhysicalSize(height, dpiScale), 0xFF202020u) , logicalWidth(width > 0 ? width : 1) , logicalHeight(height > 0 ? height : 1) , deviceScale(dpiScale > 0.0f ? dpiScale : 1.0f)
```

提供 `UiSurface` 相关的功能；具体语义见实现。

- 参数 `width`：逻辑宽。
- 参数 `height`：逻辑高。
- 参数 `dpiScale`：设备像素缩放（1 = 96 DPI，2 = 200%）。
#### `UiSurface::~UiSurface`（方法）

```cpp
~UiSurface()
```

析构：把自己的字体从全局度量里摘掉，避免留下悬垂指针。

#### `UiSurface::StartDrag`（方法）

```cpp
bool StartDrag(const GuiDragData& data, DragDropEffects allowed, UiElement* source = nullptr)
```

开始一次拖拽（按下后调用；移动超过阈值才真正进入拖拽态）。

- 参数 `data`：数据，文本为空时拒绝。
- 参数 `allowed`：源允许的效果。
- 参数 `source`：源元素（可为空）。
- 返回：接受返回 true。
#### `UiSurface::IsDragging`（方法）

```cpp
bool IsDragging() const noexcept
```

是否正在拖拽（已越过阈值）。

#### `UiSurface::IsDragPending`（方法）

```cpp
bool IsDragPending() const noexcept
```

是否有未完成的拖拽（含尚未越过阈值的待定状态）。

#### `UiSurface::DragData`（方法）

```cpp
const GuiDragData& DragData() const noexcept
```

当前拖拽数据。

#### `UiSurface::CancelDrag`（方法）

```cpp
void CancelDrag()
```

取消拖拽（不触发 Drop）。

#### `UiSurface::void`（方法）

```cpp
std::function<void(const GuiDragEventArgs&)> DragStarted
```

拖拽越过阈值开始时的回调。

#### `UiSurface::void`（方法）

```cpp
std::function<void(const GuiDragEventArgs&)> DragCompleted
```

拖拽结束（放下或取消）时的回调；Effect 为 None 表示未接受。

#### `UiSurface::DragAdornerEnabled`（字段）

```cpp
bool DragAdornerEnabled = true
```

是否绘制跟随鼠标的拖拽提示。

#### `UiSurface::DragThreshold`（字段）

```cpp
Int32 DragThreshold = 4
```

进入拖拽态所需的移动距离（像素）。

#### `UiSurface::SetRoot`（方法）

```cpp
void SetRoot(UiElement* rootElement)
```

设置根元素（接管所有权）；同时清理指向旧树的焦点/捕获/悬停状态。

- 参数 `rootElement`：根元素。
#### `UiSurface::GetRoot`（方法）

```cpp
UiElement* GetRoot() const noexcept
```

根元素。

- 返回：根元素指针。
#### `UiSurface::Resize`（方法）

```cpp
void Resize(Int32 width, Int32 height)
```

调整表面尺寸（触发重排）。

- 参数 `width`：逻辑宽。
- 参数 `height`：逻辑高。
#### `UiSurface::SetDpiScale`（方法）

```cpp
void SetDpiScale(Float32 scale)
```

设置设备像素缩放（High DPI）；逻辑尺寸不变，帧缓冲重建。

- 参数 `scale`：缩放倍数；≤0 按 1 处理。
#### `UiSurface::DpiScale`（方法）

```cpp
Float32 DpiScale() const noexcept
```

当前设备像素缩放。

#### `UiSurface::LogicalWidth`（方法）

```cpp
Int32 LogicalWidth() const noexcept
```

逻辑宽度（布局单位）。

#### `UiSurface::LogicalHeight`（方法）

```cpp
Int32 LogicalHeight() const noexcept
```

逻辑高度（布局单位）。

#### `UiSurface::Tick`（方法）

```cpp
void Tick(Int64 nowMs)
```

推进动画时钟（由宿主按帧率调用；推进后通常紧接 Render）。

- 参数 `nowMs`：单调毫秒。
#### `UiSurface::Render`（方法）

```cpp
void Render()
```

渲染出帧（布局脏时先跑 Measure/Arrange）。

#### `UiSurface::SetFontFace`（方法）

```cpp
void SetFontFace(const IGuiFontFace* face, const IGuiFontFace* deviceFace = nullptr) noexcept
```

设置外部字体源；nullptr 回到内嵌 5x7 点阵。

- 参数 `face`：逻辑字体（布局度量用）。
- 参数 `deviceFace`：设备字体（High DPI 绘制用）；为空时沿用 face。
- 说明：同时同步给 GuiTextMetrics：控件的 Measure 与绘制必须用同一套度量， 否则系统字体会量出点阵字体的宽度（文字溢出、居中偏、插入点错位）。 高 DPI 下应传入按 96×DpiScale 加载的 deviceFace，让字形以设备分辨率栅格化。
#### `UiSurface::SetDeviceScale`（方法）

```cpp
void SetDeviceScale(Float32 scale) noexcept
```

设置设备像素缩放并重建设备字体。

- 参数 `scale`：设备像素缩放（1 = 96 DPI）。
#### `UiSurface::DeviceScale`（方法）

```cpp
Float32 DeviceScale() const noexcept
```

当前设备像素缩放。

#### `UiSurface::SetBackend`（方法）

```cpp
void SetBackend(IGuiRenderBackend* value) noexcept
```

设置绘制后端；nullptr 回到软件像素缓冲。

- 参数 `value`：后端（生命周期必须长于本次 Render）。
#### `UiSurface::Backend`（方法）

```cpp
IGuiRenderBackend* Backend() const noexcept
```

当前绘制后端。

#### `UiSurface::Frame`（方法）

```cpp
Imaging::Image<UInt32>& Frame() noexcept
```

取帧缓冲。

- 返回：帧缓冲引用。
#### `UiSurface::LastTextDraws`（方法）

```cpp
UInt64 LastTextDraws() const noexcept
```

上一帧的文本绘制次数（性能观测/回归用）。

#### `UiSurface::SetPartialRendering`（方法）

```cpp
void SetPartialRendering(bool enabled)
```

开启/关闭局部重绘（默认关闭，行为与旧版全量重绘一致）。

- 参数 `enabled`：true 时只重画脏矩形。
#### `UiSurface::PartialRendering`（方法）

```cpp
bool PartialRendering() const noexcept
```

局部重绘是否启用。

#### `UiSurface::MaxDirtyRegions`（字段）

```cpp
Int32 MaxDirtyRegions = 8
```

脏矩形最大个数（超过后合并；默认 8）。

#### `UiSurface::DirtyRegionCount`（方法）

```cpp
SizeType DirtyRegionCount() const noexcept
```

当前脏矩形个数（测试/观测用）。

#### `UiSurface::Invalidate`（方法）

```cpp
void Invalidate(const UiRect& rect)
```

标记一块逻辑区域为脏；与相交/相邻区域合并，超限时收敛。

- 参数 `rect`：脏矩形。
#### `UiSurface::InvalidateAll`（方法）

```cpp
void InvalidateAll()
```

整帧失效（下一帧全量重画）。

#### `UiSurface::Active`（方法）

```cpp
static UiSurface* Active() noexcept
```

当前正在 Tick/Render 的表面（元素 InvalidateVisual 用）。

#### `UiSurface::HandleMouseMove`（方法）

```cpp
bool HandleMouseMove(Int32 x, Int32 y)
```

鼠标移动。

- 参数 `x`：X。
- 参数 `y`：Y。
- 返回：是否被 UI 处理。
#### `UiSurface::HandleMouseWheel`（方法）

```cpp
bool HandleMouseWheel(Int32 x, Int32 y, Int32 delta)
```

鼠标滚轮：路由到命中最深元素并沿父链冒泡。

- 参数 `x`：X。
- 参数 `y`：Y。
- 参数 `delta`：滚轮增量（正 = 向上）。
- 返回：是否被 UI 处理。
#### `UiSurface::HandleMousePressed`（方法）

```cpp
bool HandleMousePressed(Int32 x, Int32 y, UiMouseButton button)
```

鼠标按下（并设置捕获）。

- 参数 `x`：X。
- 参数 `y`：Y。
- 参数 `button`：按键。
- 返回：是否被 UI 处理。
#### `UiSurface::HandleMouseReleased`（方法）

```cpp
bool HandleMouseReleased(Int32 x, Int32 y, UiMouseButton button)
```

鼠标释放（发给捕获元素并冒泡）。

- 参数 `x`：X。
- 参数 `y`：Y。
- 参数 `button`：按键。
- 返回：是否被 UI 处理。
#### `UiSurface::HandleKey`（方法）

```cpp
bool HandleKey(UiKey key, char character)
```

键盘（发给焦点元素并冒泡）。

- 参数 `key`：键位。
- 参数 `character`：字符。
- 返回：是否被 UI 处理。
#### `UiSurface::SetInputModifiers`（方法）

```cpp
void SetInputModifiers(GuiModifierKeys modifiers) noexcept
```

设置当前修饰键状态（Win32 宿主在按键前调用）。

- 参数 `modifiers`：Ctrl/Shift/Alt 组合。
#### `UiSurface::InputModifiers`（方法）

```cpp
GuiModifierKeys InputModifiers() const noexcept
```

当前修饰键状态。

#### `UiSurface::InputBindings`（方法）

```cpp
GuiInputBindingCollection& InputBindings() noexcept
```

输入绑定集合（对应 UIElement.InputBindings）。

#### `UiSurface::AddInputBinding`（方法）

```cpp
void AddInputBinding(const KeyGesture& gesture, GuiCommand* command)
```

追加一条快捷键绑定。

- 参数 `gesture`：手势。
- 参数 `command`：命令。
#### `UiSurface::GetFocusedElement`（方法）

```cpp
UiElement* GetFocusedElement() const noexcept
```

当前焦点元素。

- 返回：焦点元素；无焦点返回 nullptr。
#### `UiSurface::SetFocusedElement`（方法）

```cpp
void SetFocusedElement(UiElement* element)
```

把键盘焦点移到指定元素（对应 WPF 的 Keyboard.Focus；nullptr 清除焦点）。

- 参数 `element`：目标元素；必须已在树中。
#### `InvalidateVisual`（方法）

```cpp
inline void UiElement::InvalidateVisual()
```

标记元素视觉脏（局部重绘开启时只重画该元素矩形）。

## ASL/Gui/GuiAnimation.h

#### `GuiEasing`（别名）

```cpp
using GuiEasing = float (*)(float)
```

缓动函数指针。

#### `EaseLinear`（方法）

```cpp
inline float EaseLinear(float t) noexcept
```

线性。

#### `EaseInCubic`（方法）

```cpp
inline float EaseInCubic(float t) noexcept
```

三次缓入。

#### `EaseOutCubic`（方法）

```cpp
inline float EaseOutCubic(float t) noexcept
```

三次缓出。

#### `EaseInOutCubic`（方法）

```cpp
inline float EaseInOutCubic(float t) noexcept
```

三次缓入缓出。

#### `EaseOutBack`（方法）

```cpp
inline float EaseOutBack(float t) noexcept
```

回弹缓出（允许略微过冲）。

#### `EaseInQuad`（方法）

```cpp
inline float EaseInQuad(float t) noexcept
```

二次缓入。

#### `EaseOutQuad`（方法）

```cpp
inline float EaseOutQuad(float t) noexcept
```

二次缓出。

#### `EaseInOutQuad`（方法）

```cpp
inline float EaseInOutQuad(float t) noexcept
```

二次缓入缓出。

#### `EaseInSine`（方法）

```cpp
inline float EaseInSine(float t) noexcept
```

正弦缓入。

#### `EaseOutSine`（方法）

```cpp
inline float EaseOutSine(float t) noexcept
```

正弦缓出。

#### `EaseInOutSine`（方法）

```cpp
inline float EaseInOutSine(float t) noexcept
```

正弦缓入缓出。

#### `EaseInExpo`（方法）

```cpp
inline float EaseInExpo(float t) noexcept
```

指数缓入。

#### `EaseOutExpo`（方法）

```cpp
inline float EaseOutExpo(float t) noexcept
```

指数缓出。

#### `EaseInOutExpo`（方法）

```cpp
inline float EaseInOutExpo(float t) noexcept
```

指数缓入缓出。

#### `EaseOutBounce`（方法）

```cpp
inline float EaseOutBounce(float t) noexcept
```

弹跳缓出。

#### `EaseInBounce`（方法）

```cpp
inline float EaseInBounce(float t) noexcept
```

弹跳缓入。

#### `EaseOutElastic`（方法）

```cpp
inline float EaseOutElastic(float t) noexcept
```

弹性缓出。

#### `EaseInElastic`（方法）

```cpp
inline float EaseInElastic(float t) noexcept
```

弹性缓入。

#### `EaseInOutBack`（方法）

```cpp
inline float EaseInOutBack(float t) noexcept
```

回弹缓入缓出。

#### `ColorTween`（类型）

```cpp
struct ColorTween final {
```

颜色补间。

#### `ColorTween::From`（字段）

```cpp
Drawing::Color From = Drawing::Color::Transparent
```

起始色。

#### `ColorTween::To`（字段）

```cpp
Drawing::Color To = Drawing::Color::Transparent
```

结束色。

#### `ColorTween::Sample`（方法）

```cpp
Drawing::Color Sample(float progress) const noexcept
```

按进度取样（0..1，自动钳制）。

- 参数 `progress`：进度。
- 返回：插值颜色。
#### `FloatTween`（类型）

```cpp
struct FloatTween final {
```

浮点补间。

#### `FloatTween::From`（字段）

```cpp
float From = 0.0f
```

起始值。

#### `FloatTween::To`（字段）

```cpp
float To = 0.0f
```

结束值。

#### `FloatTween::Sample`（方法）

```cpp
float Sample(float progress) const noexcept
```

按进度取样（0..1，自动钳制）。

- 参数 `progress`：进度。
- 返回：插值结果。
#### `FloatKeyFrame`（类型）

```cpp
struct FloatKeyFrame final {
```

浮点关键帧。

#### `FloatKeyFrame::Time`（字段）

```cpp
float Time = 0.0f
```

时间点（0..1）。

#### `FloatKeyFrame::Value`（字段）

```cpp
float Value = 0.0f
```

该时间点的值。

#### `FloatKeyFrame::Easing`（字段）

```cpp
GuiEasing Easing = EaseLinear
```

从上一帧到本帧的缓动。

#### `ColorKeyFrame`（类型）

```cpp
struct ColorKeyFrame final {
```

颜色关键帧。

#### `ColorKeyFrame::Time`（字段）

```cpp
float Time = 0.0f
```

时间点（0..1）。

#### `ColorKeyFrame::Value`（字段）

```cpp
Drawing::Color Value = Drawing::Color::Transparent
```

该时间点的颜色。

#### `ColorKeyFrame::Easing`（字段）

```cpp
GuiEasing Easing = EaseLinear
```

从上一帧到本帧的缓动。

#### `FloatKeyFrameTrack`（类型）

```cpp
class FloatKeyFrameTrack final {
```

浮点关键帧轨道（WPF DoubleAnimationUsingKeyFrames 的简化版）。

#### `FloatKeyFrameTrack::Frames`（字段）

```cpp
Collections::List<FloatKeyFrame> Frames
```

关键帧（按时间升序）。

#### `FloatKeyFrameTrack::AddFrame`（方法）

```cpp
void AddFrame(float time, float value, GuiEasing easing = EaseLinear)
```

插入关键帧并保持时间升序（同一时间后插入者排在后面）。

- 参数 `time`：时间点（负值按 0）。
- 参数 `value`：值。
- 参数 `easing`：进入本帧的缓动。
#### `FloatKeyFrameTrack::Clear`（方法）

```cpp
void Clear() noexcept
```

清空关键帧。

#### `FloatKeyFrameTrack::FrameCount`（方法）

```cpp
SizeType FrameCount() const noexcept
```

关键帧数量。

#### `FloatKeyFrameTrack::Sample`（方法）

```cpp
float Sample(float progress) const noexcept
```

按进度取样；无帧时返回 0，两端之外取端点值。

- 参数 `progress`：进度。
- 返回：插值结果。
#### `ColorKeyFrameTrack`（类型）

```cpp
class ColorKeyFrameTrack final {
```

颜色关键帧轨道。

#### `ColorKeyFrameTrack::Frames`（字段）

```cpp
Collections::List<ColorKeyFrame> Frames
```

关键帧（按时间升序）。

#### `ColorKeyFrameTrack::AddFrame`（方法）

```cpp
void AddFrame(float time, const Drawing::Color& value, GuiEasing easing = EaseLinear)
```

插入关键帧并保持时间升序。

- 参数 `time`：时间点（负值按 0）。
- 参数 `value`：颜色。
- 参数 `easing`：进入本帧的缓动。
#### `ColorKeyFrameTrack::Clear`（方法）

```cpp
void Clear() noexcept
```

清空关键帧。

#### `ColorKeyFrameTrack::FrameCount`（方法）

```cpp
SizeType FrameCount() const noexcept
```

关键帧数量。

#### `ColorKeyFrameTrack::Sample`（方法）

```cpp
Drawing::Color Sample(float progress) const noexcept
```

按进度取样；无帧时返回透明。

- 参数 `progress`：进度。
- 返回：插值颜色。
#### `AnimationClock`（类型）

```cpp
class AnimationClock final {
```

动画时钟。

#### `AnimationClock::Duration`（字段）

```cpp
double Duration = 0.25
```

时长（秒）。

#### `AnimationClock::Loop`（字段）

```cpp
bool Loop = false
```

是否循环。

#### `AnimationClock::AutoReverse`（字段）

```cpp
bool AutoReverse = false
```

自动反向：一次时长内进度先 0→1 再 1→0（对应 WPF AutoReverse）。

#### `AnimationClock::LoopCount`（字段）

```cpp
Int32 LoopCount
```

循环次数上限；≤0 表示无限（仅 Loop=true 时有效）。

#### `AnimationClock::AnimationClock`（方法）

```cpp
explicit AnimationClock(double duration = 0.25, bool loop = false) noexcept : Duration(duration < 0.0 ? 0.0 : duration) , Loop(loop)
```

构造。

- 参数 `duration`：时长（秒）。
- 参数 `loop`：是否循环。
#### `AnimationClock::Reset`（方法）

```cpp
void Reset() noexcept
```

重置到 0。

#### `AnimationClock::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进时间。

- 参数 `deltaSeconds`：增量（秒，负值按 0）。
#### `AnimationClock::Progress`（方法）

```cpp
float Progress() const noexcept
```

当前进度（0..1；AutoReverse 时先正向再反向）。

#### `AnimationClock::Finished`（方法）

```cpp
bool Finished() const noexcept
```

是否已结束（循环模式只有达到 LoopCount 才结束）。

#### `AnimationClock::Sample`（方法）

```cpp
float Sample(GuiEasing easing) const noexcept
```

用缓动函数取样进度。

- 参数 `easing`：缓动函数。
- 返回：缓动后的进度。
## ASL/Gui/GuiBinding.h

#### `BindingMode`（类型）

```cpp
enum class BindingMode : UInt8 {
```

决定可观察值变化时绑定向哪个方向搬运数据。

#### `OneTime`（枚举值）

```cpp
OneTime
```

只在建立绑定时同步一次，之后两端变化均不再传播。

#### `OneWay`（枚举值）

```cpp
OneWay
```

源变化时写入目标；目标变化不回写源。

#### `OneWayToSource`（枚举值）

```cpp
OneWayToSource
```

目标变化时写入源；源变化不写入目标。

#### `TwoWay`（枚举值）

```cpp
TwoWay
```

任一端变化都写入另一端，由绑定内部的重入标志阻断回环。

#### `ObservableValue`（类型）

```cpp
class ObservableValue final {
```

持有单个值并在值真正改变时通知订阅者。类型 `T` 必须支持 `operator==` 用于同值判定；比较相等时 Set 不写值也不通知。

#### `ObservableValue::ObservableValue`（方法）

```cpp
ObservableValue()
```

构造默认值。

#### `ObservableValue::~ObservableValue`（方法）

```cpp
virtual ~ObservableValue()
```

析构通知（绑定据此避免在对象销毁后退订）。

#### `ObservableValue::void`（方法）

```cpp
DelegateList<void()> Destroying
```

析构通知，先于成员销毁触发。

#### `ObservableValue::ObservableValue`（方法）

```cpp
explicit ObservableValue(const T& initial) : value(initial)
```

以初值构造。

- 参数 `initial`：初值，按值拷贝保存。
#### `ObservableValue::Set`（方法）

```cpp
void Set(const T& newValue)
```

赋值并（在值变化时）按注册顺序调用全部变更回调。同值赋值直接返回， 不调用回调；回调内再次修改本对象属于调用方契约，需自行避免无限递归。

- 参数 `newValue`：要写入的值。
#### `ObservableValue::Get`（方法）

```cpp
const T& Get() const noexcept
```

读取当前值，返回常量引用以避免不必要拷贝。

- 返回：当前保存的值。
#### `ObservableValue::AddChangedHandler`（方法）

```cpp
void AddChangedHandler(const Delegate<void(ObservableValue<T>&)>& handler)
```

追加一个变更回调；同一回调可注册多次，按注册顺序触发。

- 参数 `handler`：回调，接收被修改的 ObservableValue 引用。
#### `ObservableValue::ClearChangedHandlers`（方法）

```cpp
void ClearChangedHandlers() noexcept
```

清空所有变更回调，断开全部订阅。

#### `ObservableValue::AddOwnedHandler`（方法）

```cpp
void AddOwnedHandler(const void* owner, const Delegate<void(ObservableValue<T>&)>& handler)
```

绑定专用注册：把回调与所有者指针一起保存，便于 Stop 时精确移除 归属该所有者的条目而不影响同一值上的其他绑定。

- 参数 `owner`：所有者标识，通常取 Binding 的 this。
- 参数 `handler`：变更回调。
#### `ObservableValue::RemoveOwnedHandlers`（方法）

```cpp
void RemoveOwnedHandlers(const void* owner) noexcept
```

移除指定所有者注册的全部回调。

- 参数 `owner`：注册时传入的所有者标识。
#### `ObservableValue::HandlerCount`（方法）

```cpp
SizeType HandlerCount() const noexcept
```

当前注册的变更回调数量。

- 返回：回调条目数。
#### `ObservableValue::ObservableValue`（方法）

```cpp
ObservableValue(const ObservableValue&)
```

构造 `ObservableValue`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ObservableValue&`。
#### `ObservableValue::operator`（方法）

```cpp
ObservableValue& operator=(const ObservableValue&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ObservableValue&`。
- 返回：操作结果。
#### `IBinding`（类型）

```cpp
class IBinding {
```

绑定的类型无关接口，只暴露同步、退订与统计三个操作。

#### `IBinding::~IBinding`（方法）

```cpp
virtual ~IBinding()
```

虚析构：BindingGroup 通过本接口释放具体绑定。

#### `IBinding::Sync`（方法）

```cpp
virtual void Sync()
```

按绑定模式立即搬运一次数据。

#### `IBinding::Stop`（方法）

```cpp
virtual void Stop()
```

断开两端订阅，之后变化不再传播。

#### `IBinding::UpdateCount`（方法）

```cpp
virtual UInt64 UpdateCount() const noexcept
```

统计本绑定向接收端发起的写入次数。

- 返回：累计写入次数。
#### `Binding`（类型）

```cpp
class Binding final : public IBinding {
```

在两个 ObservableValue 之间按 BindingMode 搬运数据。构造时订阅相关端， 默认立即 Sync 一次。转换回调为空时按同类型直接赋值处理，因此省略转换 要求 `TSource` 与 `TTarget` 可静态转换（典型情形是二者相同）。 传播期间置重入标志，任何由写入引发的回调都不会再次触发传播，从而打断 双向绑定回环。本类不可拷贝或移动，因为回调捕获了 this。

#### `Binding::ForwardConverter`（别名）

```cpp
using ForwardConverter = Delegate<TTarget(const TSource&)>
```

源到目标的转换回调签名。

#### `Binding::BackwardConverter`（别名）

```cpp
using BackwardConverter = Delegate<TSource(const TTarget&)>
```

目标到源的转换回调签名。

#### `Binding::Binding`（方法）

```cpp
Binding(ObservableValue<TSource>& source, ObservableValue<TTarget>& target, BindingMode mode, const ForwardConverter& forward = nullptr, const BackwardConverter& backward = nullptr, bool immediate = true) : source(source) , target(target) , mode(mode) , forward(forward) , backward(backward)
```

建立绑定。传入的转换回调可以省略：为空时采用静态转换的恒等实现。

- 参数 `source`：源值（弱引用；析构早于绑定时会自动退订）。
- 参数 `target`：目标值（弱引用；析构早于绑定时会自动退订）。
- 参数 `mode`：传播方向。
- 参数 `forward`：源到目标转换；为空时按静态转换处理。
- 参数 `backward`：目标到源转换；为空时按静态转换处理。
- 参数 `immediate`：为 true 时在构造末尾调用 Sync。
#### `Binding::~Binding`（方法）

```cpp
~Binding() override
```

析构时自动退订，避免悬垂回调写进已销毁的 ObservableValue。

#### `Binding::Binding`（方法）

```cpp
Binding(const Binding&)
```

构造 `Binding`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Binding&`。
#### `Binding::operator`（方法）

```cpp
Binding& operator=(const Binding&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Binding&`。
- 返回：操作结果。
#### `Binding::Binding`（方法）

```cpp
Binding(Binding&&)
```

构造 `Binding`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Binding&&`。
#### `Binding::operator`（方法）

```cpp
Binding& operator=(Binding&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Binding&&`。
- 返回：操作结果。
#### `Binding::Sync`（方法）

```cpp
void Sync() override
```

按模式搬运一次：OneTime/OneWay/TwoWay 写目标，OneWayToSource 写源。 写入同样经过重入保护，因此不会引发反向回调链。

#### `Binding::Stop`（方法）

```cpp
void Stop() override
```

从两端移除本绑定的回调。可重复调用；Stop 后 Sync 不再产生写入。

#### `Binding::UpdateCount`（方法）

```cpp
UInt64 UpdateCount() const noexcept override
```

累计向接收端发起的写入次数；同值写入也计入。

- 返回：写入次数。
#### `Binding::IsStopped`（方法）

```cpp
bool IsStopped() const noexcept
```

本绑定是否已退订。

- 返回：已调用 Stop 时返回 true。
#### `ControlBinding`（类型）

```cpp
class ControlBinding final : public IBinding {
```

把 ObservableValue 与控件属性连接，并管理双向同步与退订。

#### `ControlBinding::ReadTarget`（别名）

```cpp
using ReadTarget = Delegate<T()>
```

别名 `ReadTarget`：等价于声明中的目标类型。

#### `ControlBinding::WriteTarget`（别名）

```cpp
using WriteTarget = Delegate<void(const T&)>
```

别名 `WriteTarget`：等价于声明中的目标类型。

#### `ControlBinding::SubscribeTarget`（别名）

```cpp
using SubscribeTarget = Delegate<UInt64(const Delegate<void()>&)>
```

别名 `SubscribeTarget`：等价于声明中的目标类型。

#### `ControlBinding::UnsubscribeTarget`（别名）

```cpp
using UnsubscribeTarget = Delegate<void(UInt64)>
```

别名 `UnsubscribeTarget`：等价于声明中的目标类型。

#### `ControlBinding::ControlBinding`（方法）

```cpp
ControlBinding(ObservableValue<T>& source, BindingMode mode, const ReadTarget& readTarget, const WriteTarget& writeTarget, const SubscribeTarget& subscribeTarget = nullptr, const UnsubscribeTarget& unsubscribeTarget = nullptr, DelegateList<void()>* targetDestroying = nullptr) : source(source), mo...
```

构造 `ControlBinding`：按参数初始化实例。

- 参数 `source`：输入参数 `source`。
- 参数 `mode`：输入参数 `mode`。
- 参数 `readTarget`：输入参数 `readTarget`。
- 参数 `writeTarget`：输入参数 `writeTarget`。
- 参数 `subscribeTarget`：输入参数 `subscribeTarget`。
- 参数 `unsubscribeTarget`：输入参数 `unsubscribeTarget`。
- 参数 `targetDestroying`：输入参数 `targetDestroying`。
#### `ControlBinding::~ControlBinding`（方法）

```cpp
~ControlBinding() override
```

函数 `~ControlBinding`：按参数完成对应操作。

- 返回：操作结果。
#### `ControlBinding::ControlBinding`（方法）

```cpp
ControlBinding(const ControlBinding&)
```

构造 `ControlBinding`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ControlBinding&`。
#### `ControlBinding::operator`（方法）

```cpp
ControlBinding& operator=(const ControlBinding&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ControlBinding&`。
- 返回：操作结果。
#### `ControlBinding::Sync`（方法）

```cpp
void Sync() override
```

函数 `Sync`：按参数完成对应操作。

- 返回：操作结果。
#### `ControlBinding::Stop`（方法）

```cpp
void Stop() override
```

函数 `Stop`：按参数完成对应操作。

- 返回：操作结果。
#### `ControlBinding::UpdateCount`（方法）

```cpp
UInt64 UpdateCount() const noexcept override
```

函数 `UpdateCount`：按参数完成对应操作。

- 返回：操作结果。
#### `ControlBinding::Validator`（别名）

```cpp
using Validator = Delegate<bool(const T&, String&)>
```

校验器签名：返回 false 并通过 message 输出失败原因。

#### `ControlBinding::SetValidator`（方法）

```cpp
void SetValidator(const Validator& value)
```

设置校验器；为空表示不校验。

- 参数 `value`：校验器。
#### `ControlBinding::HasError`（方法）

```cpp
bool HasError() const noexcept
```

是否处于校验失败状态。

#### `ControlBinding::ErrorMessage`（方法）

```cpp
const String& ErrorMessage() const noexcept
```

最近一次校验失败的消息；无错误时为空串。

#### `ControlBinding::void`（方法）

```cpp
Delegate<void(ControlBinding&)> ValidationErrorChanged
```

校验失败/恢复时触发（参数为本绑定）。

#### `ControlBinding::ValidateTarget`（方法）

```cpp
bool ValidateTarget()
```

对当前目标值执行一次校验（不写回源）。

- 返回：通过返回 true。
#### `BindingGroup`（方法）

```cpp
BindingGroup()
```

构造空组。

#### `~BindingGroup`（方法）

```cpp
~BindingGroup()
```

析构时退订并释放全部绑定。

#### `BindingGroup`（方法）

```cpp
BindingGroup(const BindingGroup&)
```

函数 `BindingGroup`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const BindingGroup&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
BindingGroup& operator=(const BindingGroup&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const BindingGroup&`。
- 返回：操作结果。
#### `BindingGroup`（方法）

```cpp
BindingGroup(BindingGroup&&)
```

函数 `BindingGroup`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `BindingGroup&&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
BindingGroup& operator=(BindingGroup&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `BindingGroup&&`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
void Add(IBinding* binding)
```

接管一条绑定的所有权。

- 参数 `binding`：绑定指针；为空时忽略。
#### `BindText`（方法）

```cpp
void BindText(ObservableValue<String>& source, TextBlock& target)
```

把字符串属性单向绑定到文本块。

#### `BindText`（方法）

```cpp
void BindText(ObservableValue<String>& source, Button& target)
```

把字符串属性单向绑定到按钮文本。

#### `BindText`（方法）

```cpp
void BindText(ObservableValue<String>& source, TextBox& target, BindingMode mode = BindingMode::TwoWay)
```

把字符串属性绑定到 TextBox；默认 TwoWay，匹配 WPF 的文本编辑体验。

#### `BindTextWithValidation`（方法）

```cpp
void BindTextWithValidation(ObservableValue<String>& source, TextBox& target, const ControlBinding<String>::Validator& validator, BindingMode mode = BindingMode::TwoWay)
```

把字符串属性双向绑定到 TextBox，并在写入源前校验；失败时不写回并给文本框标红。

- 参数 `source`：源属性。
- 参数 `target`：文本框。
- 参数 `validator`：校验器（返回 false 并填消息即失败）。
- 参数 `mode`：绑定模式；默认 TwoWay。
#### `BindIsChecked`（方法）

```cpp
void BindIsChecked(ObservableValue<bool>& source, CheckBox& target, BindingMode mode = BindingMode::TwoWay)
```

把布尔属性双向绑定到 CheckBox。

#### `Bind`（方法）

```cpp
void Bind(ObservableValue<String>& source, TextBlock& target)
```

将字符串值单向绑定到 TextBlock。

#### `Bind`（方法）

```cpp
void Bind(ObservableValue<String>& source, Button& target)
```

将字符串值单向绑定到 Button 文本。

#### `Bind`（方法）

```cpp
void Bind(ObservableValue<String>& source, TextBox& target, BindingMode mode = BindingMode::TwoWay)
```

将字符串值绑定到 TextBox；默认双向传播。

#### `Bind`（方法）

```cpp
void Bind(ObservableValue<bool>& source, CheckBox& target, BindingMode mode = BindingMode::TwoWay)
```

将布尔值绑定到 CheckBox；默认双向传播。

#### `BindCommand`（方法）

```cpp
void BindCommand(Button& target, RelayCommand& command)
```

把 RelayCommand 绑定到按钮的 Click 与 IsEnabled。

#### `Sync`（方法）

```cpp
void Sync()
```

对所有绑定依次调用 Sync。

#### `Stop`（方法）

```cpp
void Stop()
```

对所有绑定依次调用 Stop，随后仍保留所有权直到 Clear 或析构。

#### `Clear`（方法）

```cpp
void Clear() noexcept
```

释放全部绑定（先 Stop），组内元素数归零。

#### `Count`（方法）

```cpp
SizeType Count() const noexcept
```

组内绑定数量。

- 返回：当前拥有的绑定条数。
#### `TotalUpdateCount`（方法）

```cpp
UInt64 TotalUpdateCount() const noexcept
```

汇总各绑定的写入次数。

- 返回：组内所有绑定 UpdateCount 之和。
#### `bindings`（字段）

```cpp
Collections::List<Memory::UniquePointer<IBinding>> bindings
```

拥有的绑定集合。

#### `RelayCommand`（类型）

```cpp
class RelayCommand final {
```

把"能否执行"与"执行动作"打包成命令。CanExecute 为空时视为始终可执行； Execute 在不可执行时静默返回，不改变 ExecuteCount。

#### `RelayCommand::void`（方法）

```cpp
DelegateList<void()> Destroying
```

析构通知（命令绑定据此避免在销毁后退订）。

#### `RelayCommand::~RelayCommand`（方法）

```cpp
virtual ~RelayCommand()
```

函数 `~RelayCommand`：按参数完成对应操作。

- 返回：操作结果。
#### `RelayCommand::RelayCommand`（方法）

```cpp
RelayCommand(Delegate<void()> execute, Delegate<bool()> canExecute = nullptr) : execute(execute) , canExecute(canExecute)
```

构造命令。

- 参数 `execute`：执行动作；为空时 Execute 只增加计数而不做事。
- 参数 `canExecute`：可执行判定；为空时恒为 true。
#### `RelayCommand::Execute`（方法）

```cpp
void Execute()
```

在 CanExecute 为 true 时调用动作并递增 ExecuteCount；否则立即返回。

#### `RelayCommand::TryExecute`（方法）

```cpp
bool TryExecute()
```

尝试执行：可执行则调用动作并返回 true，不可执行则不调用并返回 false。 与 Execute 相比省去一次 CanExecute 询问，适合需要知道结果的场合。

- 返回：是否实际执行了动作。
#### `RelayCommand::CanExecute`（方法）

```cpp
bool CanExecute() const noexcept
```

查询当前是否可执行。

- 返回：判定回调返回 true 或判定回调为空时返回 true。
#### `RelayCommand::CanExecuteChangedToken`（别名）

```cpp
using CanExecuteChangedToken = DelegateList<void(RelayCommand&)>::Token
```

别名 `CanExecuteChangedToken`：等价于声明中的目标类型。

#### `RelayCommand::AddCanExecuteChangedHandler`（方法）

```cpp
CanExecuteChangedToken AddCanExecuteChangedHandler( const Delegate<void(RelayCommand&)>& handler)
```

订阅命令可执行状态变化；返回令牌可退订。

#### `RelayCommand::RemoveCanExecuteChangedHandler`（方法）

```cpp
bool RemoveCanExecuteChangedHandler(CanExecuteChangedToken token)
```

按令牌移除可执行状态订阅。

#### `RelayCommand::void`（方法）

```cpp
Delegate<void(RelayCommand&)> CanExecuteChanged
```

兼容的可执行状态变化回调。

#### `RelayCommand::ExecuteCount`（方法）

```cpp
UInt32 ExecuteCount() const noexcept
```

累计实际执行的次数。

#### `RelayCommand::RaiseCanExecuteChanged`（方法）

```cpp
void RaiseCanExecuteChanged()
```

通知界面重新查询可执行状态。

#### `CommandBinding`（类型）

```cpp
class CommandBinding final : public IBinding {
```

RelayCommand 到按钮的桥接，自动同步 IsEnabled 并管理退订。

#### `CommandBinding::CommandBinding`（方法）

```cpp
CommandBinding(Button& button, RelayCommand& command) : button(button), command(command), originalEnabled(button.IsEnabled)
```

构造 `CommandBinding`：按参数初始化实例。

- 参数 `button`：输入参数 `button`。
- 参数 `command`：输入参数 `command`。
#### `CommandBinding::~CommandBinding`（方法）

```cpp
~CommandBinding() override
```

函数 `~CommandBinding`：按参数完成对应操作。

- 返回：操作结果。
#### `CommandBinding::CommandBinding`（方法）

```cpp
CommandBinding(const CommandBinding&)
```

构造 `CommandBinding`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CommandBinding&`。
#### `CommandBinding::operator`（方法）

```cpp
CommandBinding& operator=(const CommandBinding&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const CommandBinding&`。
- 返回：操作结果。
#### `CommandBinding::Sync`（方法）

```cpp
void Sync() override
```

函数 `Sync`：按参数完成对应操作。

- 返回：操作结果。
#### `CommandBinding::Stop`（方法）

```cpp
void Stop() override
```

函数 `Stop`：按参数完成对应操作。

- 返回：操作结果。
#### `CommandBinding::UpdateCount`（方法）

```cpp
UInt64 UpdateCount() const noexcept override
```

函数 `UpdateCount`：按参数完成对应操作。

- 返回：操作结果。
#### `BindCommand`（方法）

```cpp
inline void BindingGroup::BindCommand(Button& target, RelayCommand& command)
```

函数 `BindCommand`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `command`：输入参数 `command`。
- 返回：操作结果。
#### `DataTemplate`（类型）

```cpp
class DataTemplate final {
```

按项值创建 UiElement 的工厂。创建出的元素所有权交回调用方；本类只保存 工厂回调，不持有任何元素。

#### `DataTemplate::CreateCallback`（别名）

```cpp
using CreateCallback = Delegate<UiElement*(const TItem&)>
```

创建元素的回调签名。

#### `DataTemplate::DataTemplate`（方法）

```cpp
DataTemplate()
```

构造空模板，CreateElement 恒返回 nullptr。

#### `DataTemplate::DataTemplate`（方法）

```cpp
explicit DataTemplate(const CreateCallback& create) : create(create)
```

以工厂回调构造模板。

- 参数 `create`：按项值返回新元素的回调。
#### `DataTemplate::CreateElement`（方法）

```cpp
UiElement* CreateElement(const TItem& item) const
```

调用工厂创建元素。

- 参数 `item`：用于创建的数据项。
- 返回：新建元素；工厂为空或返回空时得到 nullptr。
#### `DataTemplate::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

工厂是否有效。

- 返回：已设置非空回调时返回 true。
#### `DataTemplateSelector`（类型）

```cpp
class DataTemplateSelector final {
```

以字符串键保存多个 DataTemplate，按 key 选出模板并创建元素。本类记录 每次 SelectAndCreate 产出的元素；调用方把元素交给真正的容器（例如 Panel::AddChild）之前应先调用 Release 转移所有权，否则析构时会被释放。 本类不可拷贝，避免所有权记录被复制成双份。

#### `DataTemplateSelector::DataTemplateSelector`（方法）

```cpp
DataTemplateSelector()
```

构造空选择器。

#### `DataTemplateSelector::~DataTemplateSelector`（方法）

```cpp
~DataTemplateSelector()
```

析构时释放所有仍被托管的元素。

#### `DataTemplateSelector::DataTemplateSelector`（方法）

```cpp
DataTemplateSelector(const DataTemplateSelector&)
```

构造 `DataTemplateSelector`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DataTemplateSelector&`。
#### `DataTemplateSelector::operator`（方法）

```cpp
DataTemplateSelector& operator=(const DataTemplateSelector&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const DataTemplateSelector&`。
- 返回：操作结果。
#### `DataTemplateSelector::DataTemplateSelector`（方法）

```cpp
DataTemplateSelector(DataTemplateSelector&&)
```

构造 `DataTemplateSelector`：按参数初始化实例。

- 参数 `arg1`：输入参数 `DataTemplateSelector&&`。
#### `DataTemplateSelector::operator`（方法）

```cpp
DataTemplateSelector& operator=(DataTemplateSelector&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `DataTemplateSelector&&`。
- 返回：操作结果。
#### `DataTemplateSelector::Add`（方法）

```cpp
void Add(const String& key, DataTemplate<TItem> templ)
```

登记模板；同键重复登记时后者覆盖前者。

- 参数 `key`：模板键。
- 参数 `templ`：要保存的模板。
#### `DataTemplateSelector::SetDefault`（方法）

```cpp
void SetDefault(const String& key)
```

设置键为空时使用的默认模板键。

- 参数 `key`：默认模板键。
#### `DataTemplateSelector::SelectAndCreate`（方法）

```cpp
UiElement* SelectAndCreate(const String& key, const TItem& item) const
```

按键选模板并创建元素；创建结果加入托管列表。未找到键或工厂失败时 返回 nullptr，不写入托管列表。

- 参数 `key`：模板键；为空串时使用默认键。
- 参数 `item`：传给模板的数据项。
- 返回：新建元素所有权仍在托管列表中，需 Release 才能转交他人。
#### `DataTemplateSelector::Release`（方法）

```cpp
UiElement* Release(UiElement* element)
```

把元素从托管列表摘出并交还裸指针，调用方随后可把它交给容器。

- 参数 `element`：SelectAndCreate 返回过的元素。
- 返回：交还的元素；不属于本选择器时返回 nullptr。
#### `DataTemplateSelector::ReleaseAll`（方法）

```cpp
void ReleaseAll() noexcept
```

释放所有仍被托管的元素，清空记录。

#### `DataTemplateSelector::OwnedCount`（方法）

```cpp
SizeType OwnedCount() const noexcept
```

当前托管的元素数量。

- 返回：仍由本选择器负责释放的元素数。
#### `FocusNavigator`（类型）

```cpp
class FocusNavigator final {
```

维护一组弱引用的 UiElement 并按 tabOrder 排序做循环焦点导航。本类不 接管元素所有权：注册进来的元素若已被销毁，其指针将成为悬垂指针，继续 导航属调用方契约错误，须在销毁元素前调用 Unregister 或 Clear。

#### `FocusNavigator::FocusNavigator`（方法）

```cpp
FocusNavigator()
```

构造空导航器。

#### `FocusNavigator::Register`（方法）

```cpp
void Register(UiElement* element, Int32 tabOrder)
```

注册或更新一个元素。同一元素重复注册会覆盖其 tabOrder 并保持顺序稳定； tabOrder 相同者按注册先后排列。空指针被忽略。

- 参数 `element`：要注册的元素，弱引用。
- 参数 `tabOrder`：Tab 顺序，数值越小越靠前。
#### `FocusNavigator::Unregister`（方法）

```cpp
void Unregister(UiElement* element) noexcept
```

注销一个元素，不影响其余元素。

- 参数 `element`：此前注册过的元素。
#### `FocusNavigator::Current`（方法）

```cpp
UiElement* Current() const noexcept
```

读取当前焦点元素；若当前位置不可导航或尚未开始导航则返回 nullptr。

- 返回：当前焦点元素指针。
#### `FocusNavigator::MoveNext`（方法）

```cpp
bool MoveNext()
```

按 Tab 顺序前进到下一个可导航元素，末尾回到开头。

- 返回：找到可导航元素并返回 true；全部不可导航时返回 false。
#### `FocusNavigator::MovePrevious`（方法）

```cpp
bool MovePrevious()
```

按 Tab 顺序后退到上一个可导航元素，开头回到末尾。

- 返回：找到可导航元素并返回 true；全部不可导航时返回 false。
#### `FocusNavigator::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有注册并把当前位置复位。

#### `FocusNavigator::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册元素数量。

- 返回：注册条目数。
#### `UiRole`（类型）

```cpp
enum class UiRole : UInt8 {
```

无障碍节点扮演的语义角色。

#### `None`（枚举值）

```cpp
None
```

未指定角色。

#### `Button`（枚举值）

```cpp
Button
```

按钮。

#### `CheckBox`（枚举值）

```cpp
CheckBox
```

复选框（单选按钮也归入此类）。

#### `Text`（枚举值）

```cpp
Text
```

静态文本。

#### `Edit`（枚举值）

```cpp
Edit
```

可编辑文本框。

#### `List`（枚举值）

```cpp
List
```

列表容器。

#### `ListItem`（枚举值）

```cpp
ListItem
```

列表项。

#### `Panel`（枚举值）

```cpp
Panel
```

一般面板容器。

#### `Menu`（枚举值）

```cpp
Menu
```

菜单容器。

#### `MenuItem`（枚举值）

```cpp
MenuItem
```

菜单项。

#### `AccessibilityNode`（类型）

```cpp
struct AccessibilityNode {
```

无障碍树中的一个节点，字段由 Build 填充，调用方也可手工构造。

#### `AccessibilityNode::Element`（字段）

```cpp
UiElement* Element = nullptr
```

对应元素（生命周期由控件树保证）。

#### `AccessibilityNode::Role`（字段）

```cpp
UiRole Role = UiRole::None
```

语义角色。

#### `AccessibilityNode::Name`（字段）

```cpp
String Name
```

朗读名称，优先 AutomationName，其次控件的 Text。

#### `AccessibilityNode::Description`（字段）

```cpp
String Description
```

附加描述，取自 AutomationHelpText；Build 之后调用方也可补充。

#### `AccessibilityNode::Bounds`（字段）

```cpp
UiRect Bounds
```

屏幕坐标矩形，取自 UiElement::GetFinalRect。

#### `AccessibilityNode::IsFocusable`（字段）

```cpp
bool IsFocusable = false
```

是否可获得键盘焦点。

#### `AccessibilityNode::IsSelected`（字段）

```cpp
bool IsSelected = false
```

是否处于选中态，取自复选框的 IsChecked。

#### `AccessibilityNode::IsEnabled`（字段）

```cpp
bool IsEnabled = true
```

自身与祖先是否都启用。

#### `AccessibilityNode::IsFocused`（字段）

```cpp
bool IsFocused = false
```

是否为当前键盘焦点。

#### `AccessibilityNode::IsOffscreen`（字段）

```cpp
bool IsOffscreen = false
```

矩形为空（零宽/零高）时视为离屏。

#### `AccessibilityTree`（类型）

```cpp
class AccessibilityTree final {
```

从 UiElement 树导出无障碍节点。节点按前序排列：父节点紧随其子树之前， 因此 HitTest 取列表中最后一个命中点即视觉层叠上的最深节点。 库禁用 RTTI，角色识别一律通过 AsXxx 虚函数完成，必要时对 const 引用 去掉 const 调用这些非 const 查询函数，查询过程不修改元素状态。

#### `AccessibilityTree::Build`（方法）

```cpp
static Collections::List<AccessibilityNode> Build(const UiElement& root, const UiElement* focused = nullptr, bool namedOnly = false)
```

递归生成节点列表，含根本身及其全部后代。

- 参数 `root`：元素树根，必须有效。
- 参数 `focused`：当前键盘焦点（可为空，用于填充 IsFocused）。
- 参数 `namedOnly`：true 时只收集名称非空的节点（接近 UIA 内容视图）。
- 返回：前序排列的节点列表；Hidden/Collapsed 子树被跳过。
#### `AccessibilityTree::FindByName`（方法）

```cpp
static UiElement* FindByName(const UiElement& root, StringView name)
```

按可访问性名称查找第一个元素。

- 参数 `root`：元素树根。
- 参数 `name`：名称（精确匹配）。
- 返回：元素；未找到返回 nullptr。
#### `AccessibilityTree::HitTest`（方法）

```cpp
static const AccessibilityNode* HitTest( const Collections::List<AccessibilityNode>& nodes, const UiPoint& point)
```

查找包含给定屏幕坐标的最深层节点。

- 参数 `nodes`：Build 产生的节点列表。
- 参数 `point`：屏幕坐标点。
- 返回：命中的节点指针；无节点命中时返回 nullptr。
#### `AccessibilityTree::ToText`（方法）

```cpp
static String ToText(const Collections::List<AccessibilityNode>& nodes)
```

把节点列表序列化为便于日志输出的 XML 片段。

- 参数 `nodes`：Build 产生的节点列表。
- 返回：每个节点一行的 XML 文本，特殊字符已转义。
## ASL/Gui/GuiCharts.h

#### `Sparkline`（类型）

```cpp
class Sparkline final : public UiElement {
```

折线/面积图。

#### `Sparkline::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Sparkline::Values`（字段）

```cpp
std::vector<double> Values
```

数据点。

#### `Sparkline::FromArgb`（方法）

```cpp
Drawing::Color Stroke = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

线色。

#### `Sparkline::Fill`（字段）

```cpp
Drawing::Color Fill = Drawing::Color::Transparent
```

面积填充色（Transparent = 不填充）。

#### `Sparkline::LineThickness`（字段）

```cpp
Int32 LineThickness = 2
```

线宽。

#### `Sparkline::AutoRange`（字段）

```cpp
bool AutoRange = true
```

是否自动计算值域。

#### `Sparkline::Minimum`（字段）

```cpp
double Minimum = 0.0
```

固定最小值（AutoRange=false 时使用）。

#### `Sparkline::Maximum`（字段）

```cpp
double Maximum = 1.0
```

固定最大值。

#### `Sparkline::Sparkline`（方法）

```cpp
Sparkline()
```

构造 `Sparkline`：按参数初始化实例。

#### `Sparkline::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（线色 + 半透明面积）。

#### `Sparkline::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 120×36。

#### `Sparkline::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染折线与可选面积。

#### `BarChart`（类型）

```cpp
class BarChart final : public UiElement {
```

柱状图。

#### `BarChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `BarChart::Values`（字段）

```cpp
std::vector<double> Values
```

数据。

#### `BarChart::FromArgb`（方法）

```cpp
Drawing::Color BarColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

纯色柱色（渐变未设置时使用）。

#### `BarChart::BarTop`（字段）

```cpp
Drawing::Color BarTop = Drawing::Color::Empty
```

渐变顶部（Empty = 不用渐变）。

#### `BarChart::BarBottom`（字段）

```cpp
Drawing::Color BarBottom = Drawing::Color::Empty
```

渐变底部。

#### `BarChart::Gap`（字段）

```cpp
Int32 Gap = 6
```

柱间距。

#### `BarChart::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 4
```

柱圆角。

#### `BarChart::BarChart`（方法）

```cpp
BarChart()
```

构造 `BarChart`：按参数初始化实例。

#### `BarChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（纯色柱）。

#### `BarChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×96。

#### `BarChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染柱状图。

#### `DonutChart`（类型）

```cpp
class DonutChart final : public UiElement {
```

环形分段图。

#### `DonutChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DonutChart::Values`（字段）

```cpp
std::vector<double> Values
```

各段权重。

#### `DonutChart::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

各段颜色（不足时循环使用默认色）。

#### `DonutChart::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

轨道底色。

#### `DonutChart::Thickness`（字段）

```cpp
Int32 Thickness = 14
```

环厚度。

#### `DonutChart::CenterText`（字段）

```cpp
String CenterText
```

中心文本。

#### `DonutChart::CenterTextColor`（字段）

```cpp
Drawing::Color CenterTextColor = Drawing::Color::White
```

中心文本色。

#### `DonutChart::CenterTextScale`（字段）

```cpp
Int32 CenterTextScale = 2
```

中心文本缩放。

#### `DonutChart::DonutChart`（方法）

```cpp
DonutChart()
```

构造 `DonutChart`：按参数初始化实例。

#### `DonutChart::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（中心文本）。

#### `DonutChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（生成四档分段色）。

#### `DonutChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 120×120。

#### `DonutChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染环图。

## ASL/Gui/GuiChartsAdvanced.h

#### `ScatterPoint`（类型）

```cpp
struct ScatterPoint final {
```

散点。

#### `ScatterPoint::X`（字段）

```cpp
double X = 0.0
```

横轴值。

#### `ScatterPoint::Y`（字段）

```cpp
double Y = 0.0
```

纵轴值。

#### `ScatterPlot`（类型）

```cpp
class ScatterPlot final : public UiElement {
```

二维散点图。

#### `ScatterPlot::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ScatterPlot::Points`（字段）

```cpp
std::vector<ScatterPoint> Points
```

数据点。

#### `ScatterPlot::FromArgb`（方法）

```cpp
Drawing::Color PointColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

点颜色。

#### `ScatterPlot::PointSize`（字段）

```cpp
Int32 PointSize = 2
```

点半宽（0 = 不绘制）。

#### `ScatterPlot::FromArgb`（方法）

```cpp
Drawing::Color GridColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

网格颜色。

#### `ScatterPlot::ShowGrid`（字段）

```cpp
bool ShowGrid = true
```

是否显示网格。

#### `ScatterPlot::GridDivisions`（字段）

```cpp
Int32 GridDivisions = 4
```

网格分段数（横纵相同）。

#### `ScatterPlot::AutoRange`（字段）

```cpp
bool AutoRange = true
```

是否自动计算双轴值域。

#### `ScatterPlot::MinX`（字段）

```cpp
double MinX = 0.0
```

固定横轴最小值。

#### `ScatterPlot::MaxX`（字段）

```cpp
double MaxX = 1.0
```

固定横轴最大值。

#### `ScatterPlot::MinY`（字段）

```cpp
double MinY = 0.0
```

固定纵轴最小值。

#### `ScatterPlot::MaxY`（字段）

```cpp
double MaxY = 1.0
```

固定纵轴最大值。

#### `ScatterPlot::ScatterPlot`（方法）

```cpp
ScatterPlot()
```

构造 `ScatterPlot`：按参数初始化实例。

#### `ScatterPlot::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（点）。

#### `ScatterPlot::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×160。

#### `ScatterPlot::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染网格与散点。

#### `StackedBarChart`（类型）

```cpp
class StackedBarChart final : public UiElement {
```

堆叠柱状图。

#### `StackedBarChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `StackedBarChart::Series`（字段）

```cpp
std::vector<std::vector<double>> Series
```

系列数据：Series[系列][分组]，不足的末尾按 0 处理。

#### `StackedBarChart::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

系列颜色（不足时循环默认调色板）。

#### `StackedBarChart::Gap`（字段）

```cpp
Int32 Gap = 6
```

组间距。

#### `StackedBarChart::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 3
```

柱圆角。

#### `StackedBarChart::StackedBarChart`（方法）

```cpp
StackedBarChart()
```

构造 `StackedBarChart`：按参数初始化实例。

#### `StackedBarChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（单系列或第一系列）。

#### `StackedBarChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×140。

#### `StackedBarChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染堆叠柱。

#### `WaterfallBar`（类型）

```cpp
struct WaterfallBar final {
```

瀑布图中的一段。

#### `WaterfallBar::From`（字段）

```cpp
double From = 0.0
```

柱体底部值。

#### `WaterfallBar::To`（字段）

```cpp
double To = 0.0
```

柱体顶部值。

#### `WaterfallBar::IsTotal`（字段）

```cpp
bool IsTotal = false
```

是否为总计柱。

#### `WaterfallChart`（类型）

```cpp
class WaterfallChart final : public UiElement {
```

增量瀑布图。

#### `WaterfallChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `WaterfallChart::Deltas`（字段）

```cpp
std::vector<double> Deltas
```

增量序列。

#### `WaterfallChart::Start`（字段）

```cpp
double Start = 0.0
```

起始值（非 0 时绘制起始柱）。

#### `WaterfallChart::ShowTotal`（字段）

```cpp
bool ShowTotal = true
```

是否附加总计柱。

#### `WaterfallChart::FromArgb`（方法）

```cpp
Drawing::Color PositiveColor = Drawing::Color::FromArgb(0xFF22C55Eu)
```

正向增量颜色。

#### `WaterfallChart::FromArgb`（方法）

```cpp
Drawing::Color NegativeColor = Drawing::Color::FromArgb(0xFFEF4444u)
```

负向增量颜色。

#### `WaterfallChart::FromArgb`（方法）

```cpp
Drawing::Color TotalColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

起始/总计柱颜色。

#### `WaterfallChart::FromArgb`（方法）

```cpp
Drawing::Color ConnectorColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

相邻柱之间的连接线颜色。

#### `WaterfallChart::Gap`（字段）

```cpp
Int32 Gap = 4
```

柱间距。

#### `WaterfallChart::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 2
```

柱圆角。

#### `WaterfallChart::WaterfallChart`（方法）

```cpp
WaterfallChart()
```

构造 `WaterfallChart`：按参数初始化实例。

#### `WaterfallChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（总计柱）。

#### `WaterfallChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 260×140。

#### `WaterfallChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染瀑布柱、连接线与总计柱。

## ASL/Gui/GuiChartsExtra.h

#### `FunnelChart`（类型）

```cpp
class FunnelChart final : public UiElement {
```

转化漏斗。

#### `FunnelChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `FunnelChart::Values`（字段）

```cpp
std::vector<double> Values
```

各阶段数值。

#### `FunnelChart::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

阶段颜色（不足时循环默认调色板）。

#### `FunnelChart::Gap`（字段）

```cpp
Int32 Gap = 4
```

阶段间距。

#### `FunnelChart::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 3
```

阶段圆角。

#### `FunnelChart::ShowLabels`（字段）

```cpp
bool ShowLabels = false
```

是否绘制阶段数值文本。

#### `FunnelChart::LabelColor`（字段）

```cpp
Drawing::Color LabelColor = Drawing::Color::White
```

标签颜色。

#### `FunnelChart::AutoScale`（字段）

```cpp
bool AutoScale = true
```

是否自动取最大值。

#### `FunnelChart::Maximum`（字段）

```cpp
double Maximum = 100.0
```

固定最大值（AutoScale=false 时使用）。

#### `FunnelChart::FunnelChart`（方法）

```cpp
FunnelChart()
```

构造 `FunnelChart`：按参数初始化实例。

#### `FunnelChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（第一段或单色）。

#### `FunnelChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×160。

#### `FunnelChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染居中收窄的阶段条。

#### `Treemap`（类型）

```cpp
class Treemap final : public UiElement {
```

矩形树图。

#### `Treemap::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Treemap::Values`（字段）

```cpp
std::vector<double> Values
```

各矩形权重。

#### `Treemap::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

矩形颜色（不足时循环默认调色板）。

#### `Treemap::Gap`（字段）

```cpp
Int32 Gap = 2
```

矩形间距。

#### `Treemap::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 2
```

矩形圆角。

#### `Treemap::Labels`（字段）

```cpp
std::vector<String> Labels
```

标签（数量与 Values 对齐，空串表示不绘制）。

#### `Treemap::LabelColor`（字段）

```cpp
Drawing::Color LabelColor = Drawing::Color::White
```

标签颜色。

#### `Treemap::Treemap`（方法）

```cpp
Treemap()
```

构造 `Treemap`：按参数初始化实例。

#### `Treemap::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（第一个矩形）。

#### `Treemap::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×160。

#### `Treemap::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

按权重递归切分并绘制矩形。

#### `BulletChart`（类型）

```cpp
class BulletChart final : public UiElement {
```

子弹图（目标与实际）。

#### `BulletChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `BulletChart::Value`（字段）

```cpp
double Value = 0.0
```

实际值。

#### `BulletChart::Target`（字段）

```cpp
double Target = 0.0
```

目标值。

#### `BulletChart::Ranges`（字段）

```cpp
std::vector<double> Ranges
```

区间上限（升序）；为空时使用 MaxValue。

#### `BulletChart::MaxValue`（字段）

```cpp
double MaxValue = 100.0
```

固定最大值（Ranges 为空时使用）。

#### `BulletChart::BandColors`（字段）

```cpp
std::vector<Drawing::Color> BandColors
```

区间颜色（不足时循环默认三色）。

#### `BulletChart::FromArgb`（方法）

```cpp
Drawing::Color ValueColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

值条颜色。

#### `BulletChart::FromArgb`（方法）

```cpp
Drawing::Color TargetColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

目标线颜色。

#### `BulletChart::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 2
```

值条与背景圆角。

#### `BulletChart::BulletChart`（方法）

```cpp
BulletChart()
```

构造 `BulletChart`：按参数初始化实例。

#### `BulletChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（值条）。

#### `BulletChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 200×48。

#### `BulletChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染区间底、值条与目标线。

#### `RadarChart`（类型）

```cpp
class RadarChart final : public UiElement {
```

雷达图（多轴数据与网格环）。

#### `RadarChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RadarChart::Values`（字段）

```cpp
std::vector<double> Values
```

各轴数值。

#### `RadarChart::Labels`（字段）

```cpp
std::vector<String> Labels
```

各轴标签（不足时留空）。

#### `RadarChart::Rings`（字段）

```cpp
Int32 Rings = 4
```

网格环数（≥1）。

#### `RadarChart::AutoScale`（字段）

```cpp
bool AutoScale = true
```

是否按数据自动取最大值。

#### `RadarChart::Maximum`（字段）

```cpp
double Maximum = 100.0
```

固定最大值（AutoScale=false 时使用）。

#### `RadarChart::FromArgb`（方法）

```cpp
Drawing::Color GridColor = Drawing::Color::FromArgb(0xFF3A3A40u)
```

网格与轴线颜色。

#### `RadarChart::FromArgb`（方法）

```cpp
Drawing::Color FillColor = Drawing::Color::FromArgb(0x664F8CFFu)
```

数据多边形填充色（建议半透明）。

#### `RadarChart::FromArgb`（方法）

```cpp
Drawing::Color StrokeColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

数据多边形描边色。

#### `RadarChart::FromArgb`（方法）

```cpp
Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

标签颜色。

#### `RadarChart::RadarChart`（方法）

```cpp
RadarChart()
```

构造 `RadarChart`：按参数初始化实例。

#### `RadarChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×200。

#### `RadarChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染网格、数据多边形与轴标签。

#### `BubbleChart`（类型）

```cpp
class BubbleChart final : public UiElement {
```

气泡图（X/Y 坐标 + 尺寸权重）。

#### `BubbleChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `BubbleChart::Xs`（字段）

```cpp
std::vector<double> Xs
```

各点 X。

#### `BubbleChart::Ys`（字段）

```cpp
std::vector<double> Ys
```

各点 Y。

#### `BubbleChart::Sizes`（字段）

```cpp
std::vector<double> Sizes
```

各点权重（决定气泡半径）。

#### `BubbleChart::AutoScale`（字段）

```cpp
bool AutoScale = true
```

是否按数据自动计算坐标范围。

#### `BubbleChart::MinX`（字段）

```cpp
double MinX = 0.0
```

固定 X 范围。

#### `BubbleChart::MaxX`（字段）

```cpp
double MaxX = 1.0
```

固定 X 最大值。

#### `BubbleChart::MinY`（字段）

```cpp
double MinY = 0.0
```

固定 Y 范围。

#### `BubbleChart::MaxY`（字段）

```cpp
double MaxY = 1.0
```

固定 Y 最大值。

#### `BubbleChart::MinRadius`（字段）

```cpp
Int32 MinRadius = 3
```

最小气泡半径。

#### `BubbleChart::MaxRadius`（字段）

```cpp
Int32 MaxRadius = 18
```

最大气泡半径。

#### `BubbleChart::PaddingPixels`（字段）

```cpp
Int32 PaddingPixels = 10
```

绘图区内边距。

#### `BubbleChart::FromArgb`（方法）

```cpp
Drawing::Color FillColor = Drawing::Color::FromArgb(0x804F8CFFu)
```

气泡填充色（建议半透明）。

#### `BubbleChart::BubbleChart`（方法）

```cpp
BubbleChart()
```

构造 `BubbleChart`：按参数初始化实例。

#### `BubbleChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×180。

#### `BubbleChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染气泡。

#### `Candlestick`（类型）

```cpp
struct Candlestick final {
```

K 线（开高低收）数据点。

#### `Candlestick::Open`（字段）

```cpp
double Open = 0.0
```

开盘。

#### `Candlestick::High`（字段）

```cpp
double High = 0.0
```

最高。

#### `Candlestick::Low`（字段）

```cpp
double Low = 0.0
```

最低。

#### `Candlestick::Close`（字段）

```cpp
double Close = 0.0
```

收盘。

#### `CandlestickChart`（类型）

```cpp
class CandlestickChart final : public UiElement {
```

K 线图（蜡烛：影线 + 实体）。

#### `CandlestickChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `CandlestickChart::Candles`（字段）

```cpp
std::vector<Candlestick> Candles
```

蜡烛数据。

#### `CandlestickChart::AutoScale`（字段）

```cpp
bool AutoScale = true
```

是否按数据自动计算值范围。

#### `CandlestickChart::MinValue`（字段）

```cpp
double MinValue = 0.0
```

固定最小值。

#### `CandlestickChart::MaxValue`（字段）

```cpp
double MaxValue = 1.0
```

固定最大值。

#### `CandlestickChart::FromArgb`（方法）

```cpp
Drawing::Color UpColor = Drawing::Color::FromArgb(0xFF22C55Eu)
```

阳线颜色（收 ≥ 开）。

#### `CandlestickChart::FromArgb`（方法）

```cpp
Drawing::Color DownColor = Drawing::Color::FromArgb(0xFFEF4444u)
```

阴线颜色（收 < 开）。

#### `CandlestickChart::FromArgb`（方法）

```cpp
Drawing::Color WickColor = Drawing::Color::FromArgb(0xFF9CA3AFu)
```

影线颜色。

#### `CandlestickChart::Gap`（字段）

```cpp
Int32 Gap = 4
```

蜡烛间距。

#### `CandlestickChart::BodyPercent`（字段）

```cpp
Int32 BodyPercent = 70
```

实体宽度占柱槽位的百分比（0..100）。

#### `CandlestickChart::CandlestickChart`（方法）

```cpp
CandlestickChart()
```

构造 `CandlestickChart`：按参数初始化实例。

#### `CandlestickChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 260×160。

#### `CandlestickChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染影线与实体。

#### `BoxPlotDatum`（类型）

```cpp
struct BoxPlotDatum final {
```

箱线图数据：下须、四分位、中位数、上须。

#### `BoxPlotDatum::Minimum`（字段）

```cpp
double Minimum = 0.0
```

下须。

#### `BoxPlotDatum::Q1`（字段）

```cpp
double Q1 = 0.0
```

第一四分位。

#### `BoxPlotDatum::Median`（字段）

```cpp
double Median = 0.0
```

中位数。

#### `BoxPlotDatum::Q3`（字段）

```cpp
double Q3 = 0.0
```

第三四分位。

#### `BoxPlotDatum::Maximum`（字段）

```cpp
double Maximum = 0.0
```

上须。

#### `BoxPlotDatum::Color`（字段）

```cpp
Drawing::Color Color = Drawing::Color::Empty
```

箱体颜色（Empty = 使用 DefaultFill）。

#### `BoxPlotChart`（类型）

```cpp
class BoxPlotChart final : public UiElement {
```

箱线图：须线 + 四分位箱体 + 中位数线。

#### `BoxPlotChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `BoxPlotChart::Boxes`（字段）

```cpp
std::vector<BoxPlotDatum> Boxes
```

箱体数据。

#### `BoxPlotChart::FromArgb`（方法）

```cpp
Drawing::Color LineColor = Drawing::Color::FromArgb(0xFF404040u)
```

须线与中位数颜色。

#### `BoxPlotChart::FromArgb`（方法）

```cpp
Drawing::Color DefaultFill = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

默认箱体填充色。

#### `BoxPlotChart::Gap`（字段）

```cpp
Int32 Gap = 8
```

箱体间距。

#### `BoxPlotChart::AutoScale`（字段）

```cpp
bool AutoScale = true
```

是否根据数据自动确定纵轴范围。

#### `BoxPlotChart::AxisMinimum`（字段）

```cpp
double AxisMinimum = 0.0
```

固定纵轴下界（AutoScale=false 时使用）。

#### `BoxPlotChart::AxisMaximum`（字段）

```cpp
double AxisMaximum = 100.0
```

固定纵轴上界（AutoScale=false 时使用）。

#### `BoxPlotChart::BoxPlotChart`（方法）

```cpp
BoxPlotChart()
```

构造 `BoxPlotChart`：按参数初始化实例。

#### `BoxPlotChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（默认箱体填充）。

- 参数 `color`：强调色。
#### `BoxPlotChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×160。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `BoxPlotChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染箱线图。

- 参数 `context`：渲染上下文。
#### `GanttTask`（类型）

```cpp
struct GanttTask final {
```

甘特任务：名称、开始时间与持续时长。

#### `GanttTask::Name`（字段）

```cpp
String Name
```

任务名称（当前版本不绘制，供宿主使用）。

#### `GanttTask::Start`（字段）

```cpp
double Start = 0.0
```

开始时间。

#### `GanttTask::Duration`（字段）

```cpp
double Duration = 0.0
```

持续时长（负值按 0）。

#### `GanttTask::Color`（字段）

```cpp
Drawing::Color Color = Drawing::Color::Empty
```

条形颜色（Empty = 使用 DefaultFill）。

#### `GanttChart`（类型）

```cpp
class GanttChart final : public UiElement {
```

甘特图：每行一条时间条，背景为整条时间轴。

#### `GanttChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `GanttChart::Tasks`（字段）

```cpp
std::vector<GanttTask> Tasks
```

任务列表。

#### `GanttChart::RowHeight`（字段）

```cpp
Int32 RowHeight = 14
```

行高。

#### `GanttChart::RowGap`（字段）

```cpp
Int32 RowGap = 4
```

行间距。

#### `GanttChart::AutoScale`（字段）

```cpp
bool AutoScale = true
```

是否根据任务自动确定时间跨度。

#### `GanttChart::Maximum`（字段）

```cpp
double Maximum = 100.0
```

固定时间跨度（AutoScale=false 时使用）。

#### `GanttChart::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFFE6E6E6u)
```

时间轴底色。

#### `GanttChart::FromArgb`（方法）

```cpp
Drawing::Color DefaultFill = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

默认条形颜色。

#### `GanttChart::GanttChart`（方法）

```cpp
GanttChart()
```

构造 `GanttChart`：按参数初始化实例。

#### `GanttChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（默认条形填充）。

- 参数 `color`：强调色。
#### `GanttChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：高度按任务数计算。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `GanttChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染任务条。

- 参数 `context`：渲染上下文。
#### `ParetoChart`（类型）

```cpp
class ParetoChart final : public UiElement {
```

帕累托图：降序柱 + 累计百分比折线。

#### `ParetoChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ParetoChart::Values`（字段）

```cpp
std::vector<double> Values
```

数值（按输入顺序绘制，不自动排序）。

#### `ParetoChart::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

柱颜色（不足时循环默认调色板）。

#### `ParetoChart::FromArgb`（方法）

```cpp
Drawing::Color LineColor = Drawing::Color::FromArgb(0xFFD97706u)
```

累计折线颜色。

#### `ParetoChart::FromArgb`（方法）

```cpp
Drawing::Color DefaultBar = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

默认柱颜色。

#### `ParetoChart::Gap`（字段）

```cpp
Int32 Gap = 2
```

柱间距。

#### `ParetoChart::ParetoChart`（方法）

```cpp
ParetoChart()
```

构造 `ParetoChart`：按参数初始化实例。

#### `ParetoChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（默认柱颜色）。

- 参数 `color`：强调色。
#### `ParetoChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×160。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `ParetoChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染柱与累计折线。

- 参数 `context`：渲染上下文。
#### `SankeyLink`（类型）

```cpp
struct SankeyLink {
```

桑基图连边。

#### `SankeyLink::Source`（字段）

```cpp
Int32 Source
```

源节点下标。

#### `SankeyLink::Target`（字段）

```cpp
Int32 Target
```

目标节点下标。

#### `SankeyLink::Value`（字段）

```cpp
double Value = 0.0
```

流量（负值按 0）。

#### `SankeyLink::FromArgb`（方法）

```cpp
Drawing::Color Color = Drawing::Color::FromArgb(0x00000000u)
```

连边颜色；A 为 0 时按源节点颜色并统一使用半透明。

#### `SankeyChart`（类型）

```cpp
class SankeyChart final : public UiElement {
```

桑基图：节点按层排列，连边宽度与流量成正比。

- 说明：节点值取「流入之和 / 流出之和」的较大者；同层节点自上而下按输入顺序 堆叠，连边在源节点与目标节点内依次累加，绘制为平滑的带状多边形。
#### `SankeyChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SankeyChart::Nodes`（字段）

```cpp
std::vector<String> Nodes
```

节点标签。

#### `SankeyChart::Layers`（字段）

```cpp
std::vector<Int32> Layers
```

每个节点所在层（与 Nodes 一一对应，负值按 0）。

#### `SankeyChart::Links`（字段）

```cpp
std::vector<SankeyLink> Links
```

连边。

#### `SankeyChart::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

节点颜色（不足时循环）；为空则统一使用 DefaultNode。

#### `SankeyChart::FromArgb`（方法）

```cpp
Drawing::Color DefaultNode = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

默认节点颜色。

#### `SankeyChart::FromArgb`（方法）

```cpp
Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

标签颜色。

#### `SankeyChart::NodeWidth`（字段）

```cpp
Int32 NodeWidth = 10
```

节点宽度。

#### `SankeyChart::NodeGap`（字段）

```cpp
Int32 NodeGap = 6
```

同层节点间距。

#### `SankeyChart::ShowLabels`（字段）

```cpp
bool ShowLabels = false
```

是否在节点右侧绘制标签。

#### `SankeyChart::SankeyChart`（方法）

```cpp
SankeyChart()
```

构造 `SankeyChart`：按参数初始化实例。

#### `SankeyChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（默认节点颜色）。

- 参数 `color`：强调色。
#### `SankeyChart::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（标签）。

- 参数 `color`：前景色。
#### `SankeyChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 280×180。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `SankeyChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染节点与带状连边。

- 参数 `context`：渲染上下文。
#### `StreamGraph`（类型）

```cpp
class StreamGraph final : public UiElement {
```

流图：多序列以中心线为基线堆叠的平滑面积图。

#### `StreamGraph::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `StreamGraph::Series`（字段）

```cpp
std::vector<std::vector<double>> Series
```

序列数据（每个序列含相同或不同长度的采样值）。

#### `StreamGraph::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

序列颜色（不足时循环默认调色板）。

#### `StreamGraph::StreamGraph`（方法）

```cpp
StreamGraph()
```

构造 `StreamGraph`：按参数初始化实例。

#### `StreamGraph::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 260×160。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `StreamGraph::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染各序列的堆叠带。

- 参数 `context`：渲染上下文。
#### `PolarAreaChart`（类型）

```cpp
class PolarAreaChart final : public UiElement {
```

极区图：等角度扇区，用半径表达数值（南丁格尔玫瑰图）。

#### `PolarAreaChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PolarAreaChart::Values`（字段）

```cpp
std::vector<double> Values
```

扇区数值（负值按 0，不绘制）。

#### `PolarAreaChart::Colors`（字段）

```cpp
std::vector<Drawing::Color> Colors
```

扇区颜色（不足时循环默认调色板）。

#### `PolarAreaChart::StartAngle`（字段）

```cpp
double StartAngle = -90.0
```

起始角度（度，0 = 正右方，顺时针增长）。

#### `PolarAreaChart::GapDegrees`（字段）

```cpp
Int32 GapDegrees = 2
```

扇区间隔角度（度，≥0）。

#### `PolarAreaChart::PolarAreaChart`（方法）

```cpp
PolarAreaChart()
```

构造 `PolarAreaChart`：按参数初始化实例。

#### `PolarAreaChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 160×160。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `PolarAreaChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染扇区。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiChartsMore.h

#### `LineChart`（类型）

```cpp
class LineChart final : public UiElement {
```

带网格与标记的折线图。

#### `LineChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `LineChart::Values`（字段）

```cpp
std::vector<double> Values
```

数据点。

#### `LineChart::FromArgb`（方法）

```cpp
Drawing::Color Stroke = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

折线颜色。

#### `LineChart::Fill`（字段）

```cpp
Drawing::Color Fill = Drawing::Color::Transparent
```

面积填充色（Transparent = 不填充）。

#### `LineChart::FromArgb`（方法）

```cpp
Drawing::Color GridColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

网格线颜色。

#### `LineChart::FromArgb`（方法）

```cpp
Drawing::Color MarkerColor = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

数据点标记颜色。

#### `LineChart::LineThickness`（字段）

```cpp
Int32 LineThickness = 2
```

折线宽度。

#### `LineChart::MarkerSize`（字段）

```cpp
Int32 MarkerSize = 3
```

标记半宽（0 = 不画标记）。

#### `LineChart::GridDivisions`（字段）

```cpp
Int32 GridDivisions = 4
```

水平网格分段数。

#### `LineChart::ShowGrid`（字段）

```cpp
bool ShowGrid = true
```

是否显示网格。

#### `LineChart::AutoRange`（字段）

```cpp
bool AutoRange = true
```

是否自动计算值域。

#### `LineChart::Minimum`（字段）

```cpp
double Minimum = 0.0
```

固定最小值。

#### `LineChart::Maximum`（字段）

```cpp
double Maximum = 1.0
```

固定最大值。

#### `LineChart::LineChart`（方法）

```cpp
LineChart()
```

构造 `LineChart`：按参数初始化实例。

#### `LineChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（折线与半透明面积）。

#### `LineChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×120。

#### `LineChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染网格、面积、折线与标记。

#### `Heatmap`（类型）

```cpp
class Heatmap final : public UiElement {
```

二维强度热力图。

#### `Heatmap::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Heatmap::Values`（字段）

```cpp
std::vector<double> Values
```

按行优先排列的单元格数据。

#### `Heatmap::Columns`（字段）

```cpp
Int32 Columns
```

列数（0 = 按数据量开方自动）。

#### `Heatmap::Rows`（字段）

```cpp
Int32 Rows
```

行数（0 = 按列数向上取整自动）。

#### `Heatmap::FromArgb`（方法）

```cpp
Drawing::Color LowColor = Drawing::Color::FromArgb(0xFF1E3A8Au)
```

最小值颜色。

#### `Heatmap::FromArgb`（方法）

```cpp
Drawing::Color HighColor = Drawing::Color::FromArgb(0xFFF97316u)
```

最大值颜色。

#### `Heatmap::AutoRange`（字段）

```cpp
bool AutoRange = true
```

是否自动计算值域。

#### `Heatmap::Minimum`（字段）

```cpp
double Minimum = 0.0
```

固定最小值。

#### `Heatmap::Maximum`（字段）

```cpp
double Maximum = 1.0
```

固定最大值。

#### `Heatmap::Gap`（字段）

```cpp
Int32 Gap = 2
```

单元格间距。

#### `Heatmap::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 2
```

单元格圆角。

#### `Heatmap::Heatmap`（方法）

```cpp
Heatmap()
```

构造 `Heatmap`：按参数初始化实例。

#### `Heatmap::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色作为高值颜色。

#### `Heatmap::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240×120。

#### `Heatmap::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染单元格。

#### `GaugeChart`（类型）

```cpp
class GaugeChart final : public UiElement {
```

半圆仪表盘。

#### `GaugeChart::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `GaugeChart::Value`（字段）

```cpp
Float32 Value = 0.0f
```

当前值（0..1，负值按 0、超过 1 按 1）。

#### `GaugeChart::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

轨道颜色。

#### `GaugeChart::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

指示弧颜色。

#### `GaugeChart::FromArgb`（方法）

```cpp
Drawing::Color TickColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

刻度颜色。

#### `GaugeChart::Thickness`（字段）

```cpp
Int32 Thickness = 8
```

环厚度（像素）。

#### `GaugeChart::ShowTicks`（字段）

```cpp
bool ShowTicks = true
```

是否绘制 0/25/50/75/100 五道刻度。

#### `GaugeChart::Caption`（字段）

```cpp
String Caption
```

底部说明文字。

#### `GaugeChart::FromArgb`（方法）

```cpp
Drawing::Color CaptionColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

说明文字颜色。

#### `GaugeChart::CaptionScale`（字段）

```cpp
Int32 CaptionScale = 1
```

说明文字缩放。

#### `GaugeChart::GaugeChart`（方法）

```cpp
GaugeChart()
```

构造 `GaugeChart`：按参数初始化实例。

#### `GaugeChart::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（指示弧）。

#### `GaugeChart::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（说明文字）。

#### `GaugeChart::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 160×96。

#### `GaugeChart::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染半圆轨道、指示弧、刻度与说明文字。

## ASL/Gui/GuiContainers.h

#### `NonNegative`（方法）

```cpp
inline Int32 NonNegative(Int32 value) noexcept
```

把可能为负的剩余尺寸钳到 0，避免负宽高传进 Measure/Arrange。

- 参数 `value`：原始尺寸（可用空间减去已占用部分后可能为负）。
- 返回：不小于 0 的尺寸。
#### `MaxOf`（方法）

```cpp
inline Int32 MaxOf(Int32 left, Int32 right) noexcept
```

取两值中较大者。

- 参数 `left`：候选值之一。
- 参数 `right`：候选值之二。
- 返回：较大的那个值。
#### `GroupBox`（类型）

```cpp
class GroupBox final : public Panel {
```

带标题的分组框。顶部 `HeaderHeight` 像素用于标题，子元素排在这条带 下方并四周留 `Padding`（默认 6）。边框画成闭合矩形，但顶部横线在 标题文字两侧各留 `HeaderGap` 像素的缺口，标题文字正好落在缺口里， 这是分组框区别于普通 Border 的视觉特征。

- 说明：语义上只有一个内容元素（与 WPF GroupBox 一致）：多个可见子元素会全部排到 同一个内容矩形里（视觉上互相覆盖），需要排列多个元素时在内部再套一层 StackPanel/Grid。子元素的 HorizontalAlignment 不参与内容区内的二次对齐， 需要留白请用子元素自身的 Margin。
#### `GroupBox::Header`（字段）

```cpp
String Header
```

标题文本；设为空串时顶部横线不再断开，画成完整矩形。

#### `GroupBox::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 18
```

标题带高度（像素）；负值按 0 处理，文字在这条带内垂直居中。

#### `GroupBox::HeaderForeground`（字段）

```cpp
Drawing::Color HeaderForeground = Drawing::Color::Black
```

标题文字颜色。

#### `GroupBox::GroupBox`（方法）

```cpp
GroupBox()
```

默认四周内边距 6 像素，可在构造后改写 `Padding`。

#### `GroupBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：子元素按“可用空间减去标题带与内边距”后的矩形测量， 宽取“子元素最大宽”与“标题所需宽”中的较大者，高为 标题带 + 子元素最大高 + 内边距。

- 参数 `available`：父容器给出的可用空间（含本元素的内边距区域）。
- 返回：内容期望尺寸，不含本元素自身的 Margin。
#### `GroupBox::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：所有可见子元素都铺进“标题带下方、四边内缩 Padding”的内容矩形。

- 参数 `finalRect`：本元素的最终矩形（含内边距，绝对坐标）。
#### `GroupBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：先铺背景，再逐层画边框。这里**不调用** `UiElement::OnRender`， 因为基类画的是闭合矩形，而分组框要求顶部横线在标题处断开；最后把标题 文字画进缺口，使缺口看起来是被文字“占据”的。

- 参数 `context`：渲染上下文（已裁剪到本元素矩形）。
#### `Expander`（类型）

```cpp
class Expander final : public Panel {
```

可折叠面板：顶部一条 `HeaderHeight` 高的标题行，左侧画展开箭头 （展开为下向三角、折叠为右向三角，均为三笔轮廓线），右侧是标题文字； 标题行下方是内容区。

- 说明：只布局第一个子元素作为内容，其余子元素被忽略（不测量、不排列）。 折叠时内容元素既不测量也不排列（`finalRect` 被压成零宽高）， 因此期望高度只剩标题带；展开时重新测量，内容尺寸可能随可用空间变化。 点击标题行任意位置切换展开状态（左键），内容区的点击不会冒泡触发切换。
#### `Expander::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Expander::Header`（字段）

```cpp
String Header
```

标题行文本；为空时只显示箭头，标题行高度不变。

#### `Expander::IsExpanded`（字段）

```cpp
bool IsExpanded = true
```

内容区是否展开；直接改写不会触发 `ExpandedChanged`，请走 `SetExpanded`。

#### `Expander::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 18
```

标题行高度（像素），也是折叠状态下整个控件的期望高度。

#### `Expander::HeaderForeground`（字段）

```cpp
Drawing::Color HeaderForeground = Drawing::Color::Black
```

标题文字与箭头颜色。

#### `Expander::void`（方法）

```cpp
Delegate<void(Expander&)> ExpandedChanged
```

展开状态真正发生变化时触发（参数为状态已更新的本控件）。

#### `Expander::SetExpanded`（方法）

```cpp
void SetExpanded(bool expanded)
```

设置展开状态：值不变时直接返回，变化时使布局失效并触发回调。

- 参数 `expanded`：目标状态，true 为展开、false 为折叠。
#### `Expander::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容元素：先释放已有子元素，再接管新元素的所有权。

- 参数 `content`：新内容元素；传 nullptr 表示只清空内容。
#### `Expander::GetContent`（方法）

```cpp
UiElement* GetContent() const
```

当前内容元素（第一个子元素）。

- 返回：内容元素指针；没有子元素时返回 nullptr。
#### `Expander::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：折叠时只报标题行高（`HeaderHeight`），内容元素完全不参与测量； 展开时内容按“可用空间减去标题行”测量，宽高取标题行需求与内容需求的较大者。

- 参数 `available`：父容器给出的可用空间。
- 返回：内容期望尺寸，不含本元素自身的 Margin。
#### `Expander::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：展开时内容铺进标题行下方、内缩 Padding 的矩形；折叠时内容被压成 零宽高的矩形（保留左上角坐标，便于调试时定位）。

- 参数 `finalRect`：本元素的最终矩形（绝对坐标）。
#### `Expander::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：左键落在标题行内则切换展开状态并消费事件；落在内容区或其它按键时 交给基类处理（继续冒泡）。

- 参数 `args`：按下参数，使用其中的位置与按键。
- 返回：消费了切换动作返回 true，否则返回基类的处理结果。
#### `Expander::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类画背景与边框，本类再补上左上角的箭头三角与标题文字。 箭头用三笔 `DrawLine` 围成轮廓（折叠为右向、展开为下向）。

- 参数 `context`：渲染上下文（已裁剪到本元素矩形）。
#### `Header`（字段）

```cpp
String Header
```

标签头文本；宽度决定该标签在标签条上占多少像素。

#### `IsSelected`（字段）

```cpp
bool IsSelected = false
```

是否被 TabControl 选中（由容器写入，外部按只读语义使用）。

#### `CanClose`（字段）

```cpp
bool CanClose = true
```

是否允许通过标签条上的关闭按钮关闭本页。

#### `GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称：优先显式名称，其次标签头文本。

- 返回：可访问性名称。
#### `OnAccessKey`（方法）

```cpp
bool OnAccessKey() override
```

Alt 助记符：选中所属 TabControl 中的本页（定义在 TabControl 之后）。

- 返回：找到容器并选中返回 true。
#### `SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容元素：先释放已有子元素，再接管新元素的所有权。

- 参数 `content`：新内容元素；传 nullptr 表示只清空内容。
#### `GetContent`（方法）

```cpp
UiElement* GetContent() const
```

当前内容元素（第一个子元素）。

- 返回：内容元素指针；没有子元素时返回 nullptr。
#### `MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：内容按可用空间测量，期望尺寸 = 内容期望尺寸 + 内边距；没有内容时为 0。 标签头的宽高不计入，避免与 TabControl 的标签条重复占用。

- 参数 `available`：TabControl 分配的内容区可用空间。
- 返回：内容期望尺寸（含内边距，不含 Margin）。
#### `ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：内容铺满本页的最终矩形（内缩 Padding），忽略内容的对齐属性。

- 参数 `finalRect`：TabControl 分给本页的内容区矩形。
#### `ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

主题表面色（页面底色、边框与圆角）。

#### `TabControl`（类型）

```cpp
class TabControl final : public UiElement {
```

标签容器：顶部 `TabHeight` 高的标签条，每个标签宽度为 “标题文本宽 + 2×`TabPaddingX`”，标签条下方是选中页的内容区。 点击标签头切换选中页；键盘 Left/Right 在可见标签间前后移动（跳过 `Collapsed` 的标签，到两端后不再环绕）。

- 说明：只渲染选中页：未选中页的 `Visibility` 保持调用方设定的值，只是在 Arrange 时被压成零矩形，并在覆写的 `RenderSelfAndChildren` 里被跳过。 标签必须用 `AddTab` 或 `AddChild(TabItem*)` 加入，两者等价； 通过基类的 `AddChild(UiElement*)` 加入的元素不会进入标签条。
#### `TabControl::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TabControl::AsTabControl`（方法）

```cpp
UiElement* AsTabControl() noexcept override
```

类型查询（供 TabItem 助记符定位容器）。

- 返回：this。
#### `TabControl::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，并支持 Ctrl+Tab 翻页。

- 返回：恒为 true。
#### `TabControl::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前选中页在标签列表中的下标；越界或指向折叠页时会在下一次布局时被纠正。

#### `TabControl::TabHeight`（字段）

```cpp
Int32 TabHeight = 20
```

标签条高度（像素），同时是内容区上方的偏移量。

#### `TabControl::TabPaddingX`（字段）

```cpp
Int32 TabPaddingX = 8
```

每个标签头左右各留的内边距（像素），决定标签宽的加成。

#### `TabControl::FromArgb`（方法）

```cpp
Drawing::Color TabBackground = Drawing::Color::FromArgb(0xFFE4E4E4u)
```

未选中标签的背景色。

#### `TabControl::FromArgb`（方法）

```cpp
Drawing::Color SelectedTabBackground = Drawing::Color::FromArgb(0xFFF7F7F7u)
```

选中标签的背景色（与内容区同色，形成“连成一片”的视觉）。

#### `TabControl::TabForeground`（字段）

```cpp
Drawing::Color TabForeground = Drawing::Color::Black
```

标签头文字颜色。

#### `TabControl::FromArgb`（方法）

```cpp
Drawing::Color TabAccent = Drawing::Color::FromArgb(0xFF0078D7u)
```

选中标签底部的高亮条颜色（固定 2 像素高）。

#### `TabControl::TabCornerRadius`（字段）

```cpp
Int32 TabCornerRadius
```

标签圆角（0 = 直角；Fluent 主题会设为 6）。

#### `TabControl::FromArgb`（方法）

```cpp
Drawing::Color TabHoverBackground = Drawing::Color::FromArgb(0x00000000u)
```

悬停标签底色；透明表示沿用 TabBackground。

#### `TabControl::HoverIndex`（字段）

```cpp
Int32 HoverIndex = -1
```

当前悬停标签下标（-1 = 无）。

#### `TabControl::ShowCloseButtons`（字段）

```cpp
bool ShowCloseButtons = false
```

是否在标签头显示关闭按钮。

#### `TabControl::CloseButtonSize`（字段）

```cpp
Int32 CloseButtonSize = 10
```

关闭按钮边长（像素）。

#### `TabControl::FromArgb`（方法）

```cpp
Drawing::Color CloseButtonColor = Drawing::Color::FromArgb(0xFF5A5A5Au)
```

关闭按钮颜色。

#### `TabControl::void`（方法）

```cpp
Delegate<void(TabControl&, TabItem*)> TabClosing
```

标签关闭前通知（在读表移除之前触发）。

#### `TabControl::void`（方法）

```cpp
Delegate<void(TabControl&, Int32)> TabClosed
```

标签关闭后通知（参数为原下标）。

#### `TabControl::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：记录当前悬停的标签。

- 参数 `args`：鼠标事件。
- 返回：交给基类继续处理。
#### `TabControl::void`（方法）

```cpp
Delegate<void(TabControl&, Int32)> SelectionChanged
```

选中页真正改变时触发，第二个参数为新下标。

#### `TabControl::AddTab`（方法）

```cpp
void AddTab(TabItem* tab)
```

加入一个标签页（等价于 `AddChild(TabItem*)`）。

- 参数 `tab`：标签页（所有权转移给本容器）；传 nullptr 时忽略。
#### `TabControl::AddChild`（方法）

```cpp
void AddChild(TabItem* tab)
```

加入标签页并登记到标签条；这是把元素放到标签条里的唯一入口。

- 参数 `tab`：标签页（所有权转移）；传 nullptr 时忽略。
#### `TabControl::UiElement::AddChild`（别名）

```cpp
using UiElement::AddChild
```

保留基类的子元素入口，便于把非标签元素挂到容器上（它们不参与布局）。

#### `TabControl::RemoveChildAt`（方法）

```cpp
UiElement* RemoveChildAt(SizeType index) override
```

移除子元素，并同步标签条索引表。

- 参数 `index`：子元素下标。
- 返回：交还调用方的元素指针；越界返回 nullptr。
- 说明：基类只释放 UniquePointer，不知道 tabs 这份裸指针表的存在；不覆写这里， 移除后 GetTab / RenderSelfAndChildren 会继续解引用已释放的对象。
#### `TabControl::TabCount`（方法）

```cpp
SizeType TabCount() const noexcept
```

标签数量（含被设为 Collapsed 的标签）。

- 返回：登记在标签条里的页数。
#### `TabControl::GetTab`（方法）

```cpp
TabItem* GetTab(SizeType index) const
```

按下标取标签页。

- 参数 `index`：标签下标，从 0 开始。
- 返回：标签页指针；越界返回 nullptr。
#### `TabControl::SetSelectedIndex`（方法）

```cpp
void SetSelectedIndex(Int32 index)
```

切换选中页：下标非法或指向 `Collapsed` 的标签时不做任何事； 下标未变化时不触发 `SelectionChanged`。

- 参数 `index`：目标标签下标。
#### `TabControl::GetTabRect`（方法）

```cpp
UiRect GetTabRect(Int32 tabIndex) const noexcept
```

标签头的表面矩形；越界或折叠标签返回空矩形。

- 参数 `tabIndex`：标签下标。
- 返回：标签头矩形。
#### `TabControl::GetTabCloseRect`（方法）

```cpp
UiRect GetTabCloseRect(Int32 tabIndex) const noexcept
```

标签关闭按钮矩形；未显示关闭按钮或不可关闭时为空。

- 参数 `tabIndex`：标签下标。
- 返回：关闭按钮矩形。
#### `TabControl::CloseTab`（方法）

```cpp
bool CloseTab(Int32 tabIndex)
```

关闭并释放一个标签页（触发 TabClosing / TabClosed）。

- 参数 `tabIndex`：标签下标。
- 返回：关闭成功返回 true。
#### `TabControl::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：先纠正选中下标，再让每个可见标签页按内容区可用空间测量； 宽取“标签条总宽”与“各页最大宽”的较大者，高为标签条高 + 最大页高 + 内边距。

- 参数 `available`：父容器给出的可用空间。
- 返回：内容期望尺寸，不含本元素自身的 Margin。
#### `TabControl::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：选中页铺进标签条下方的内容区，其余页被压成零宽高矩形（坐标对齐到 内容区左上角），从而不影响命中测试——未选中页之后即使被渲染也不会 由于旧矩形残留在别处而误命中。

- 参数 `finalRect`：本元素的最终矩形（绝对坐标）。
#### `TabControl::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：左键命中标签条时切换到对应页并消费事件；落在内容区或其它按键时 交给基类（内容区的事件继续冒泡）。

- 参数 `args`：按下参数，使用其中的位置与按键。
- 返回：切换了标签返回 true，否则返回基类的处理结果。
#### `TabControl::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：Left/Right 在标签间移动选中页，跳过 `Collapsed` 的标签， 到达两端后保持不动；其它键交给基类继续冒泡。

- 参数 `args`：按键参数，仅使用 `Key`。
- 返回：移动了选中页返回 true，否则返回基类的处理结果。
#### `TabControl::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

主题表面色（页面底色、边框与圆角）。

#### `TabControl::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：背景与外边框交给基类，随后画标签条（每页底色 + 居中文字 + 选中页底部高亮条）。标签条只在自身矩形内绘制，越界部分被裁剪掉。

- 参数 `context`：渲染上下文（已裁剪到本元素矩形）。
#### `TabControl::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染自身与子树：压入裁剪后画自己（背景/边框/标签条），随后**只**递归 选中页，最后弹出裁剪。基类实现会递归全部子元素，所以这里必须覆写， 否则未选中页会盖在选中页上。

- 参数 `context`：渲染上下文。
#### `OnAccessKey`（方法）

```cpp
inline bool TabItem::OnAccessKey()
```

TabItem 的 Alt 助记符：沿父链找到 TabControl 并选中本页。

- 返回：找到容器并选中返回 true。
#### `UniformGrid`（类型）

```cpp
class UniformGrid final : public Panel {
```

等分格面板：把可用区域切成 `Rows` × `Columns` 个等大的格子，子元素 按行优先依次填入（先填满第一行再换行）。行列都为 0 时按可见子元素数开方 自动取列数（向上取整），再由列数推出行数。

- 说明：每个格子大小完全相同：最后一行子元素不足时，剩余格子留空但仍占同样的宽高， 因此子元素不会被拉大。`Collapsed` 的子元素被跳过，也不占用格子。
#### `UniformGrid::Rows`（字段）

```cpp
Int32 Rows
```

行数；0 表示自动（由列数与子元素数推出，或两者都自动时按开方算）。

#### `UniformGrid::Columns`（字段）

```cpp
Int32 Columns
```

列数；0 表示自动（按可见子元素数开方向上取整）。

#### `UniformGrid::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：先按子元素数解析行列，再逐个测量子元素（约束为完整可用空间）， 期望尺寸 = 单格最大子元素尺寸 × 行列数 + 内边距。

- 参数 `available`：父容器给出的可用空间。
- 返回：内容期望尺寸，不含本元素自身的 Margin。
#### `UniformGrid::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：内容区按行列等分（整除，余数留在右侧/下方），子元素按行优先填入 对应格子，并铺满整格。

- 参数 `finalRect`：本元素的最终矩形（绝对坐标）。
#### `RelativePanel`（类型）

```cpp
class RelativePanel final : public Panel {
```

RelativePanel：按「与面板对齐 / 相对兄弟元素」定位子元素（WinUI 同名面板）。

- 说明：支持 AlignLeft/Top/Right/BottomWithPanel，以及 RightOf / Below / LeftOf / Above 四种相对兄弟关系（按 Name 查找，间距 4 像素）。未命中关系的子元素退回 自身的 HorizontalAlignment / VerticalAlignment。
#### `RelativePanel::Placement`（类型）

```cpp
struct Placement final {
```

每个子元素的约束。

#### `RelativePanel::Placement::Child`（字段）

```cpp
UiElement* Child = nullptr
```

子元素。

#### `RelativePanel::Placement::AlignLeft`（字段）

```cpp
bool AlignLeft = false
```

与面板左/上/右/下对齐。

#### `RelativePanel::Placement::AlignTop`（字段）

```cpp
bool AlignTop = false
```

字段 `AlignTop`：保存所属类型的状态。

#### `RelativePanel::Placement::AlignRight`（字段）

```cpp
bool AlignRight = false
```

字段 `AlignRight`：保存所属类型的状态。

#### `RelativePanel::Placement::AlignBottom`（字段）

```cpp
bool AlignBottom = false
```

字段 `AlignBottom`：保存所属类型的状态。

#### `RelativePanel::Placement::RightOf`（字段）

```cpp
String RightOf
```

相对兄弟元素的名字（空 = 未设置）。

#### `RelativePanel::Placement::Below`（字段）

```cpp
String Below
```

字段 `Below`：保存所属类型的状态。

#### `RelativePanel::Placement::LeftOf`（字段）

```cpp
String LeftOf
```

字段 `LeftOf`：保存所属类型的状态。

#### `RelativePanel::Placement::Above`（字段）

```cpp
String Above
```

字段 `Above`：保存所属类型的状态。

#### `RelativePanel::Placement::AlignLeftWith`（字段）

```cpp
String AlignLeftWith
```

与兄弟元素对齐（按名字）。

#### `RelativePanel::Placement::AlignTopWith`（字段）

```cpp
String AlignTopWith
```

字段 `AlignTopWith`：保存所属类型的状态。

#### `RelativePanel::Placement::AlignRightWith`（字段）

```cpp
String AlignRightWith
```

字段 `AlignRightWith`：保存所属类型的状态。

#### `RelativePanel::Placement::AlignBottomWith`（字段）

```cpp
String AlignBottomWith
```

字段 `AlignBottomWith`：保存所属类型的状态。

#### `RelativePanel::Placement::AlignHorizontalCenterWith`（字段）

```cpp
String AlignHorizontalCenterWith
```

与兄弟元素中心对齐。

#### `RelativePanel::Placement::AlignVerticalCenterWith`（字段）

```cpp
String AlignVerticalCenterWith
```

字段 `AlignVerticalCenterWith`：保存所属类型的状态。

#### `RelativePanel::Gap`（字段）

```cpp
Int32 Gap = 4
```

元素间默认间距。

#### `RelativePanel::PlacementOf`（方法）

```cpp
Placement& PlacementOf(const UiElement* child)
```

取得（必要时创建）子元素约束。

- 参数 `child`：子元素。
- 返回：约束引用。
#### `RelativePanel::SetPanelAlign`（方法）

```cpp
void SetPanelAlign(const UiElement* child, bool left, bool top, bool right, bool bottom)
```

设置与面板边缘对齐（多次调用累加）。

- 参数 `child`：子元素。
- 参数 `left`：左对齐。
- 参数 `top`：上对齐。
- 参数 `right`：右对齐。
- 参数 `bottom`：下对齐。
#### `RelativePanel::SetRelation`（方法）

```cpp
void SetRelation(const UiElement* child, Int32 kind, String name)
```

设置相对兄弟关系。

- 参数 `child`：子元素。
- 参数 `kind`：0=RightOf、1=Below、2=LeftOf、3=Above。
- 参数 `name`：兄弟元素名。
#### `RelativePanel::SetAlignWith`（方法）

```cpp
void SetAlignWith(const UiElement* child, Int32 kind, String name)
```

设置与兄弟元素边对齐。

- 参数 `child`：子元素。
- 参数 `kind`：0=Left、1=Top、2=Right、3=Bottom。
- 参数 `name`：兄弟元素名。
#### `RelativePanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `RelativePanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `finalRect`：输入参数 `finalRect`。
- 返回：操作结果。
## ASL/Gui/GuiControls.h

#### `Canvas`（类型）

```cpp
class Canvas final : public Panel {
```

绝对定位面板（子元素矩形由附加属性显式指定）。

#### `Canvas::SetChildRect`（方法）

```cpp
void SetChildRect(const UiElement* child, const UiRect& rect)
```

设置子元素的画布矩形。

- 参数 `child`：子元素（必须已 AddChild）。
- 参数 `rect`：画布内矩形。
#### `Canvas::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：取所有子矩形的包围盒。

- 参数 `available`：可用空间。
- 返回：包围盒尺寸（至少为可用尺寸）。
#### `Canvas::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：按附加属性矩形放置。

- 参数 `finalRect`：最终矩形。
#### `WrapPanel`（类型）

```cpp
class WrapPanel final : public Panel {
```

按可用宽度折行的面板（水平方向）。

#### `WrapPanel::Spacing`（字段）

```cpp
Int32 Spacing = 4
```

条目间距。

#### `WrapPanel::ItemWidth`（字段）

```cpp
Int32 ItemWidth
```

固定单元格宽（0 = 用子元素自身宽度）。

#### `WrapPanel::ItemHeight`（字段）

```cpp
Int32 ItemHeight
```

固定单元格高（0 = 用子元素自身高度）。

#### `WrapPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：模拟折行得到总高。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `WrapPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：按测量时的折行布局放置。

- 参数 `finalRect`：最终矩形。
#### `UiDock`（类型）

```cpp
enum class UiDock : UInt8 {
```

停靠方向。

#### `Left`（枚举值）

```cpp
Left
```

靠左。

#### `Top`（枚举值）

```cpp
Top
```

靠上。

#### `Right`（枚举值）

```cpp
Right
```

靠右。

#### `Bottom`（枚举值）

```cpp
Bottom
```

靠下。

#### `DockPanel`（类型）

```cpp
class DockPanel final : public Panel {
```

停靠面板（按子元素顺序占据边缘，最后的填充剩余）。

#### `DockPanel::LastChildFill`（字段）

```cpp
bool LastChildFill = true
```

最后一个子元素是否填充剩余空间。

#### `DockPanel::SetDock`（方法）

```cpp
void SetDock(const UiElement* child, UiDock dock)
```

设置子元素停靠边。

- 参数 `child`：子元素。
- 参数 `dock`：停靠方向。
#### `DockPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：求和停靠子元素在主轴上的需求。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `DockPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：按停靠方向切分剩余矩形。

- 参数 `finalRect`：最终矩形。
#### `ListBox`（类型）

```cpp
class ListBox final : public UiElement {
```

文本列表（选中项 + 选择事件）。

#### `ListBox::SelectionModeType`（类型）

```cpp
enum class SelectionModeType : UInt8 {
```

选择模式（对应 WPF SelectionMode 的简化）。

#### `ListBox::Single`（枚举值）

```cpp
Single
```

单选。

#### `ListBox::Multiple`（枚举值）

```cpp
Multiple
```

点击切换多项，不做范围选择。

#### `ListBox::Extended`（枚举值）

```cpp
Extended
```

Shift 范围、Ctrl 切换的多选。

#### `ListBox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ListBox::Items`（字段）

```cpp
Collections::List<String> Items
```

条目文本列表。

#### `ListBox::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前活动（最后选中）下标（-1 = 无）。

#### `ListBox::SelectionMode`（字段）

```cpp
SelectionModeType SelectionMode = SelectionModeType::Single
```

选择模式。

#### `ListBox::VisibleRows`（字段）

```cpp
Int32 VisibleRows = 5
```

可见行数（决定期望高度）。

#### `ListBox::ScrollOffsetY`（字段）

```cpp
Int32 ScrollOffsetY
```

垂直滚动偏移（像素）。

#### `ListBox::ShowScrollBar`（字段）

```cpp
bool ShowScrollBar = true
```

是否显示垂直滚动条。

#### `ListBox::ScrollBarWidth`（字段）

```cpp
Int32 ScrollBarWidth = 6
```

滚动条宽度（像素）。

#### `ListBox::HoverIndex`（字段）

```cpp
Int32 HoverIndex = -1
```

当前悬停行（-1 = 无）。

#### `ListBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `ListBox::FromArgb`（方法）

```cpp
Drawing::Color DisabledForeground = Drawing::Color::FromArgb(0xFFA0A0A0u)
```

禁用行文本色。

#### `ListBox::DisabledIndices`（字段）

```cpp
Collections::List<Int32> DisabledIndices
```

禁用行下标集合（不参与选择、键盘导航与范围选择）。

#### `ListBox::FromArgb`（方法）

```cpp
Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF0078D7u)
```

选中高亮色。

#### `ListBox::FromArgb`（方法）

```cpp
Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFEDEDEDu)
```

悬停行底色。

#### `ListBox::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0x33202020u)
```

滚动条轨道色。

#### `ListBox::FromArgb`（方法）

```cpp
Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF808080u)
```

滚动条滑块色。

#### `ListBox::void`（方法）

```cpp
std::function<void(ListBox&, Int32)> SelectionChanged
```

选中变化回调（参数 = 新的活动下标，-1 = 清空）。

#### `ListBox::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘选择。

- 返回：恒为 true。
#### `ListBox::SelectedItem`（方法）

```cpp
String SelectedItem() const
```

选中项文本（活动项）；无选中返回空串。

- 返回：选中项文本。
#### `ListBox::IsSelected`（方法）

```cpp
bool IsSelected(Int32 index) const noexcept
```

指定行是否在选中集合内。

- 参数 `index`：行下标。
- 返回：已选中返回 true。
#### `ListBox::SelectedCount`（方法）

```cpp
SizeType SelectedCount() const noexcept
```

选中集合大小。

#### `ListBox::IsItemEnabled`（方法）

```cpp
bool IsItemEnabled(Int32 index) const noexcept
```

指定行是否可用（未列入禁用集合）。

- 参数 `index`：行下标。
- 返回：可用返回 true。
#### `ListBox::SetItemEnabled`（方法）

```cpp
void SetItemEnabled(Int32 index, bool enabled)
```

启用/禁用一行；禁用时若该行已选中会先移出选中集合。

- 参数 `index`：行下标。
- 参数 `enabled`：是否可用。
#### `ListBox::SelectedIndexAt`（方法）

```cpp
Int32 SelectedIndexAt(SizeType position) const noexcept
```

按位置取选中行下标（越界返回 -1）。

- 参数 `position`：集合位置。
- 返回：行下标。
#### `ListBox::ClearSelection`（方法）

```cpp
void ClearSelection()
```

清空选中集合并通知。

#### `ListBox::SelectOnly`（方法）

```cpp
void SelectOnly(Int32 index)
```

只选中一行（清空其它）；相同状态不重复通知。

- 参数 `index`：行下标；越界等价于清空。
#### `ListBox::Toggle`（方法）

```cpp
void Toggle(Int32 index)
```

切换一行的选中状态（Multiple/Extended 用）。

- 参数 `index`：行下标。
#### `ListBox::SelectRange`（方法）

```cpp
void SelectRange(Int32 from, Int32 to)
```

选中 [from, to] 范围（Extended 的 Shift 选择）。

- 参数 `from`：锚点行。
- 参数 `to`：活动行（SelectedIndex 落在这一端）。
#### `ListBox::SelectAll`（方法）

```cpp
void SelectAll()
```

全选（Extended 的 Ctrl+A）。

#### `ListBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：可见行数 × 行高。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `ListBox::MaxOffsetY`（方法）

```cpp
Int32 MaxOffsetY() const noexcept
```

最大垂直滚动偏移。

#### `ListBox::HasScrollBar`（方法）

```cpp
bool HasScrollBar() const noexcept
```

是否有可见滚动条。

#### `ListBox::ScrollTo`（方法）

```cpp
void ScrollTo(Int32 offset) noexcept
```

滚动到指定偏移（自动钳制）。

- 参数 `offset`：目标像素偏移。
#### `ListBox::ScrollBy`（方法）

```cpp
void ScrollBy(Int32 rows)
```

按行滚动（负数向上）。

- 参数 `rows`：行数。
#### `ListBox::EnsureVisible`（方法）

```cpp
void EnsureVisible(Int32 index)
```

让指定行进入可视区。

- 参数 `index`：行下标。
#### `ListBox::GetThumbRect`（方法）

```cpp
UiRect GetThumbRect() const noexcept
```

滚动条滑块矩形（表面坐标）；无滚动条时为空矩形。

#### `ListBox::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：按模式选择/切换/范围选择行。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `ListBox::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：更新悬停行。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `ListBox::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：每次 3 行。

- 参数 `args`：事件参数。
- 返回：有滚动空间返回 true。
#### `ListBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下/翻页/Home/End 移动，Shift 范围，Ctrl+A 全选，空格切换。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ListBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：行文本 + 悬停/选中高亮 + 滚动条。

- 参数 `context`：渲染上下文。
#### `ComboBox`（类型）

```cpp
class ComboBox final : public UiElement {
```

下拉选择框（展开时叠加列表；渲染需在兄弟元素之后—— 这里靠"展开时最后添加/置顶"由上层保证，或简单覆盖）。

#### `ComboBox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ComboBox::Items`（字段）

```cpp
Collections::List<String> Items
```

条目文本列表。

#### `ComboBox::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 无）。

#### `ComboBox::IsDropDownOpen`（字段）

```cpp
bool IsDropDownOpen = false
```

下拉列表是否展开。

#### `ComboBox::IsEditable`（字段）

```cpp
bool IsEditable = false
```

是否允许直接输入文本（可编辑下拉框）。

#### `ComboBox::EditText`（字段）

```cpp
String EditText
```

编辑态文本；非编辑态不参与渲染。

#### `ComboBox::IsReadOnly`（字段）

```cpp
bool IsReadOnly = false
```

编辑态是否只读（仍可移动光标与选择）。

#### `ComboBox::HasFocus`（字段）

```cpp
bool HasFocus = false
```

当前是否持有键盘焦点。

#### `ComboBox::TypeAheadBuffer`（字段）

```cpp
String TypeAheadBuffer
```

非编辑态 type-ahead 累积的前缀。

#### `ComboBox::DropDownHeight`（字段）

```cpp
Int32 DropDownHeight = 70
```

下拉列表高度（像素）。

#### `ComboBox::MaxDropDownHeight`（字段）

```cpp
Int32 MaxDropDownHeight
```

下拉列表最大高度（0 = 不限制）。

#### `ComboBox::DropDownWidth`（字段）

```cpp
Int32 DropDownWidth
```

下拉列表宽度（0 = 与控件同宽）。

#### `ComboBox::DropDownScrollOffsetY`（字段）

```cpp
Int32 DropDownScrollOffsetY
```

下拉列表滚动偏移（像素）。

#### `ComboBox::HoverIndex`（字段）

```cpp
Int32 HoverIndex = -1
```

下拉项悬停下标（-1 = 无）。

#### `ComboBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `ComboBox::DropDownBackground`（字段）

```cpp
Drawing::Color DropDownBackground = Drawing::Color::White
```

下拉背景色。

#### `ComboBox::FromArgb`（方法）

```cpp
Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFEDEDEDu)
```

下拉项悬停底色。

#### `ComboBox::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF0078D7u)
```

下拉项选中底色。

#### `ComboBox::void`（方法）

```cpp
std::function<void(ComboBox&, Int32)> SelectionChanged
```

选中变化回调。

#### `ComboBox::void`（方法）

```cpp
std::function<void(ComboBox&, const String&)> TextSubmitted
```

编辑文本提交回调（Enter 或失焦提交时触发）。

#### `ComboBox::ComboBox`（方法）

```cpp
ComboBox()
```

构造：下拉层可溢出控件矩形，避免被自身裁剪。

#### `ComboBox::SelectedItem`（方法）

```cpp
String SelectedItem() const
```

选中项文本；无选中返回空串。

- 返回：选中项文本。
#### `ComboBox::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `ComboBox::SetSelectedIndex`（方法）

```cpp
void SetSelectedIndex(Int32 index, bool notify = true)
```

设置选中下标（钳制到 [-1, Count-1]）并按需通知。

- 参数 `index`：新下标。
- 参数 `notify`：是否触发 SelectionChanged。
#### `ComboBox::BeginEdit`（方法）

```cpp
void BeginEdit()
```

进入编辑态并把当前选中项装入编辑文本。

#### `ComboBox::CaretIndex`（方法）

```cpp
SizeType CaretIndex() const noexcept
```

编辑光标位置。

- 返回：0..EditText.Length()。
#### `ComboBox::SetCaretIndex`（方法）

```cpp
void SetCaretIndex(SizeType index) noexcept
```

设置编辑光标（越界钳制）。

- 参数 `index`：新位置。
#### `ComboBox::SetEditText`（方法）

```cpp
void SetEditText(const String& text)
```

直接设置编辑文本（不触发提交回调）。

- 参数 `text`：新文本。
#### `ComboBox::CommitEditText`（方法）

```cpp
void CommitEditText()
```

提交编辑文本：精确匹配条目则选中，否则清空选中并通知。

#### `ComboBox::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化：同步 `HasFocus`。

- 参数 `focused`：是否聚焦。
#### `ComboBox::SelectByPrefix`（方法）

```cpp
bool SelectByPrefix(const String& prefix)
```

从当前选中项之后（循环）查找以 prefix 开头的条目并选中。

- 参数 `prefix`：前缀（ASCII 大小写不敏感）。
- 返回：找到返回 true。
#### `ComboBox::GetDropDownRect`（方法）

```cpp
UiRect GetDropDownRect() const noexcept
```

下拉列表矩形（表面坐标）。

- 返回：展开后的浮层矩形。
#### `ComboBox::MaxDropDownScroll`（方法）

```cpp
Int32 MaxDropDownScroll() const noexcept
```

下拉列表最大滚动偏移。

- 返回：内容高于浮层时的像素差。
#### `ComboBox::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：展开时浮层区域归本控件。

- 参数 `point`：表面坐标。
- 返回：目标元素。
#### `ComboBox::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：展开时更新悬停下标。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `ComboBox::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：展开时按 3 行滚动下拉列表；收起时不消费。

- 参数 `args`：事件参数。
- 返回：滚动了列表返回 true。
#### `ComboBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：编辑态输入文本，非编辑态上下选择；回车/空格展开收起。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ComboBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：收起态为单行 + 下拉箭头。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `ComboBox::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

点击：展开/收起，展开时点条目选择。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `ComboBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：收起态文本 + 箭头；展开态叠加可滚动列表。

- 参数 `context`：渲染上下文。
#### `Slider`（类型）

```cpp
class Slider final : public UiElement {
```

水平滑杆。

#### `Slider::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Slider::Minimum`（字段）

```cpp
double Minimum = 0.0
```

最小值。

#### `Slider::Maximum`（字段）

```cpp
double Maximum = 100.0
```

最大值。

#### `Slider::Value`（字段）

```cpp
double Value = 0.0
```

当前值。

#### `Slider::SmallChange`（字段）

```cpp
double SmallChange = 1.0
```

方向键步长。

#### `Slider::LargeChange`（字段）

```cpp
double LargeChange = 10.0
```

PageUp/PageDown 步长。

#### `Slider::OrientationType`（类型）

```cpp
enum class OrientationType : UInt8 {
```

方向（水平 / 垂直）。

#### `Slider::Horizontal`（枚举值）

```cpp
Horizontal
```

水平：左小右大。

#### `Slider::Vertical`（枚举值）

```cpp
Vertical
```

垂直：下小上大。

#### `Slider::Orientation`（字段）

```cpp
OrientationType Orientation = OrientationType::Horizontal
```

滑块方向。

#### `Slider::ShowTicks`（字段）

```cpp
bool ShowTicks = false
```

是否显示刻度。

#### `Slider::TickFrequency`（字段）

```cpp
double TickFrequency = 10.0
```

刻度间隔（≤0 时不绘制刻度，也不吸附）。

#### `Slider::IsSnapToTickEnabled`（字段）

```cpp
bool IsSnapToTickEnabled = false
```

是否把值吸附到最近的刻度。

#### `Slider::TickLength`（字段）

```cpp
Int32 TickLength = 4
```

刻度线长度（像素）。

#### `Slider::FromArgb`（方法）

```cpp
Drawing::Color TickColor = Drawing::Color::FromArgb(0xFF606060u)
```

刻度线颜色。

#### `Slider::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF909090u)
```

轨道颜色。

#### `Slider::FromArgb`（方法）

```cpp
Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF0078D7u)
```

滑块颜色。

#### `Slider::void`（方法）

```cpp
std::function<void(Slider&, double)> ValueChanged
```

值变化回调。

#### `Slider::Slider`（方法）

```cpp
Slider()
```

提供 `Slider` 相关的功能；具体语义见实现。

#### `Slider::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：固定高、填充宽。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `Slider::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `Slider::SetValue`（方法）

```cpp
void SetValue(double value)
```

设置当前值（钳制到 [Minimum, Maximum]）并在变化时通知。

- 参数 `value`：新值。
#### `Slider::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：方向键小步、PageUp/PageDown 大步、Home/End 到端点。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Slider::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：按 `SmallChange` 调整。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Slider::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下/拖动：按坐标更新值（方向感知）。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `Slider::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

拖动（按下期间）。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `Slider::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：轨道 + 刻度 + 滑块。

- 参数 `context`：渲染上下文。
#### `ProgressBar`（类型）

```cpp
class ProgressBar final : public UiElement {
```

水平进度条（0..100）。

#### `ProgressBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ProgressBar::Value`（字段）

```cpp
double Value = 0.0
```

当前进度（默认 0..100）。

#### `ProgressBar::Minimum`（字段）

```cpp
double Minimum = 0.0
```

进度下界。

#### `ProgressBar::Maximum`（字段）

```cpp
double Maximum = 100.0
```

进度上界。

#### `ProgressBar::IsIndeterminate`（字段）

```cpp
bool IsIndeterminate = false
```

是否处于不确定态（按 Phase 滑动的固定长度块）。

#### `ProgressBar::IndeterminatePeriodMs`（字段）

```cpp
Int32 IndeterminatePeriodMs = 1200
```

不确定态/条纹动画周期（毫秒）。

#### `ProgressBar::ShowStripes`（字段）

```cpp
bool ShowStripes = false
```

是否显示移动条纹。

#### `ProgressBar::FromArgb`（方法）

```cpp
Drawing::Color StripeColor = Drawing::Color::FromArgb(0xFF6FB1FFu)
```

条纹颜色。

#### `ProgressBar::OrientationType`（类型）

```cpp
enum class OrientationType : UInt8 {
```

方向。

#### `ProgressBar::Horizontal`（枚举值）

```cpp
Horizontal
```

水平（左到右）。

#### `ProgressBar::Vertical`（枚举值）

```cpp
Vertical
```

垂直（下到上）。

#### `ProgressBar::Orientation`（字段）

```cpp
OrientationType Orientation = OrientationType::Horizontal
```

进度条方向。

#### `ProgressBar::Phase`（字段）

```cpp
double Phase = 0.0
```

动画相位（0..1；由 Advance 推进，调用方也可直接写）。

#### `ProgressBar::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFFE6E6E6u)
```

轨道底色。

#### `ProgressBar::FromArgb`（方法）

```cpp
Drawing::Color Fill = Drawing::Color::FromArgb(0xFF0078D7u)
```

填充色。

#### `ProgressBar::ProgressBar`（方法）

```cpp
ProgressBar()
```

提供 `ProgressBar` 相关的功能；具体语义见实现。

#### `ProgressBar::Advance`（方法）

```cpp
void Advance(Int32 elapsedMs)
```

推进动画相位（仅不确定态或条纹可见时有效）。

- 参数 `elapsedMs`：距上一帧的毫秒数（≤0 忽略）。
#### `ProgressBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：水平 100×16，垂直 16×100。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `ProgressBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：轨道 + 按比例填充（或不确定态滑块）+ 可选条纹。

- 参数 `context`：渲染上下文。
#### `RadioButton`（类型）

```cpp
class RadioButton final : public UiElement {
```

单选按钮（同组名互斥；组注册表在静态存储里）。

#### `RadioButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RadioButton::Text`（字段）

```cpp
String Text
```

标签文本。

#### `RadioButton::GroupName`（字段）

```cpp
String GroupName
```

组名（同组互斥；空 = 不参与互斥）。

#### `RadioButton::IsChecked`（字段）

```cpp
bool IsChecked = false
```

是否选中。

#### `RadioButton::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `RadioButton::void`（方法）

```cpp
std::function<void(RadioButton&, bool)> CheckedChanged
```

选中变化回调。

#### `RadioButton::RadioButton`（方法）

```cpp
RadioButton()
```

提供 `RadioButton` 相关的功能；具体语义见实现。

#### `RadioButton::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称：优先显式名称，其次标签文本。

#### `RadioButton::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `RadioButton::Select`（方法）

```cpp
void Select()
```

选中本项并清除同父同组其它项；已选中时不重复通知。

#### `RadioButton::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：空格/回车选中；方向键在同组兄弟间循环移动选择。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `RadioButton::OnAccessKey`（方法）

```cpp
bool OnAccessKey() override
```

Alt 助记符：等价于选中。

- 返回：已处理返回 true。
#### `RadioButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

点击选中并清除同组其它选中。

- 参数 `args`：事件参数。
- 返回：已处理。
#### `RadioButton::AsRadioButton`（方法）

```cpp
UiElement* AsRadioButton() noexcept override
```

类型查询（供同组互斥遍历）。

- 返回：this。
#### `RadioButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `RadioButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：圆点选框（方框内画圆点近似）+ 标签。

- 参数 `context`：渲染上下文。
#### `RadioButton::AsRadioButtonBase`（方法）

```cpp
RadioButton* AsRadioButtonBase() noexcept
```

类型查询基类虚函数（UiElement 上声明，这里覆写）。

- 返回：this。
#### `ScrollViewer`（类型）

```cpp
class ScrollViewer final : public UiElement {
```

带滚动的视口（单子元素；滚动偏移裁剪内容）。

#### `ScrollViewer::ScrollOffsetY`（字段）

```cpp
Int32 ScrollOffsetY
```

垂直滚动偏移。

#### `ScrollViewer::ScrollOffsetX`（字段）

```cpp
Int32 ScrollOffsetX
```

水平滚动偏移。

#### `ScrollViewer::ContentHeight`（字段）

```cpp
Int32 ContentHeight
```

内容期望高度（测量后可知是否需要滚动）。

#### `ScrollViewer::ContentWidth`（字段）

```cpp
Int32 ContentWidth
```

内容期望宽度（测量后可知是否需要横向滚动）。

#### `ScrollViewer::CanScrollHorizontally`（字段）

```cpp
bool CanScrollHorizontally = false
```

是否启用横向滚动（默认关闭，保持既有纵向行为）。

#### `ScrollViewer::ShowScrollBar`（字段）

```cpp
bool ShowScrollBar = true
```

是否显示垂直滚动条。

#### `ScrollViewer::ShowHorizontalScrollBar`（字段）

```cpp
bool ShowHorizontalScrollBar = true
```

是否显示水平滚动条。

#### `ScrollViewer::ScrollBarWidth`（字段）

```cpp
Int32 ScrollBarWidth = 8
```

滚动条宽度（像素）。

#### `ScrollViewer::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0x88202020u)
```

滚动条轨道颜色。

#### `ScrollViewer::FromArgb`（方法）

```cpp
Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF808080u)
```

滚动条滑块颜色。

#### `ScrollViewer::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：支持方向键与翻页键滚动。

- 返回：恒为 true。
#### `ScrollViewer::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘滚动：上下/PageUp/PageDown/Home/End 纵向，左右横向。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ScrollViewer::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：给子元素视口宽度，取其期望高度。

- 参数 `available`：可用空间。
- 返回：视口尺寸。
#### `ScrollViewer::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：子元素在虚拟宽高内排列（最终矩形带负偏移由渲染裁剪）。

- 参数 `finalRect`：最终矩形。
#### `ScrollViewer::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染：裁剪到视口后再画子树，最后叠加滚动条。

- 参数 `context`：渲染上下文。
#### `ScrollViewer::MaxOffset`（方法）

```cpp
Int32 MaxOffset() const noexcept
```

最大滚动偏移（内容不超出视口时为 0）。

#### `ScrollViewer::HasScrollBar`（方法）

```cpp
bool HasScrollBar() const noexcept
```

是否有可见滚动条（显示开关 + 内容溢出）。

#### `ScrollViewer::ScrollTo`（方法）

```cpp
void ScrollTo(Int32 offset) noexcept
```

滚动到指定偏移（自动钳制到 0..MaxOffset）。

- 参数 `offset`：目标偏移。
#### `ScrollViewer::MaxOffsetX`（方法）

```cpp
Int32 MaxOffsetX() const noexcept
```

最大水平滚动偏移（内容不超出视口时为 0）。

#### `ScrollViewer::HasHorizontalScrollBar`（方法）

```cpp
bool HasHorizontalScrollBar() const noexcept
```

是否有可见水平滚动条（开关 + 内容溢出）。

#### `ScrollViewer::ScrollToX`（方法）

```cpp
void ScrollToX(Int32 offset) noexcept
```

横向滚动到指定偏移（自动钳制到 0..MaxOffsetX）。

- 参数 `offset`：目标偏移。
#### `ScrollViewer::GetHorizontalThumbRect`（方法）

```cpp
UiRect GetHorizontalThumbRect() const noexcept
```

水平滚动条滑块矩形（表面坐标）；无滚动条时为空矩形。

#### `ScrollViewer::GetThumbRect`（方法）

```cpp
UiRect GetThumbRect() const noexcept
```

滑块矩形（表面坐标）；无滚动条时为空矩形。

#### `ScrollViewer::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：滚动条区域优先命中自身，便于拖拽。

#### `ScrollViewer::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：默认纵向 3 行/格；Shift 或仅横向溢出时横向滚动。

#### `ScrollViewer::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：滑块进入拖拽；轨道按页滚动。

#### `ScrollViewer::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：拖拽滑块时按比例更新偏移。

#### `ScrollViewer::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：结束滑块拖拽。

#### `ScrollViewer::ScrollUp`（方法）

```cpp
void ScrollUp(Int32 delta = 3)
```

滚轮语义：向上滚（offset 减少）。

- 参数 `delta`：行数。
#### `ScrollViewer::ScrollDown`（方法）

```cpp
void ScrollDown(Int32 delta = 3)
```

滚轮语义：向下滚（offset 增加，钳制到内容高）。

- 参数 `delta`：行数。
#### `ScrollViewer::ScrollLeft`（方法）

```cpp
void ScrollLeft(Int32 pixels)
```

横向滚动：向左（offset 减少，按像素）。

- 参数 `pixels`：像素数。
#### `ScrollViewer::ScrollRight`（方法）

```cpp
void ScrollRight(Int32 pixels)
```

横向滚动：向右（offset 增加，按像素）。

- 参数 `pixels`：像素数。
#### `UiStyle`（类型）

```cpp
struct UiStyle {
```

控件样式（可选值语义：IsEmpty = 不覆盖）。

#### `UiStyle::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Empty
```

前景色。

#### `UiStyle::Background`（字段）

```cpp
Drawing::Color Background = Drawing::Color::Empty
```

背景色。

#### `UiStyle::BorderBrush`（字段）

```cpp
Drawing::Color BorderBrush = Drawing::Color::Empty
```

边框色。

#### `UiStyle::BorderThickness`（字段）

```cpp
Int32 BorderThickness = -1
```

边框厚度（-1 = 不覆盖）。

#### `UiStyle::FontScale`（字段）

```cpp
Int32 FontScale
```

字体缩放（0 = 不覆盖）。

#### `UiStyle::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空样式。

- 返回：全部未覆盖时 true。
#### `UiStyle::ApplyTo`（方法）

```cpp
void ApplyTo(TextBlock& target) const
```

应用到 TextBlock。

- 参数 `target`：目标。
#### `UiStyle::ApplyTo`（方法）

```cpp
void ApplyTo(Button& target) const
```

应用到 Button。

- 参数 `target`：目标。
#### `UiLoader`（类型）

```cpp
class UiLoader final {
```

从 JSON 声明构建元素树。

#### `UiLoader::IsSupported`（方法）

```cpp
static bool IsSupported(const StringView& typeName)
```

支持的元素类型名。

- 参数 `typeName`：类型名。
- 返回：能否构建。
#### `UiLoader::TryLoad`（方法）

```cpp
static bool TryLoad(const Serialization::JsonValue& spec, Memory::UniquePointer<UiElement>& output)
```

从 JSON 构建元素树。

- 参数 `spec`：形如 {"type":"StackPanel","props":{...},"children":[ {...}, ... ]} props 支持：text、width、height、margin（[l,t,r,b]）、padding、 background、foreground、spacing、orientation。
- 参数 `output`：输出根元素（所有权移交）。
- 返回：构建成功时 true。
#### `UiLoader::TryLoadText`（方法）

```cpp
static bool TryLoadText(const StringView& jsonText, Memory::UniquePointer<UiElement>& output)
```

从 JSON 文本构建。

- 参数 `jsonText`：JSON 文本。
- 参数 `output`：输出根元素。
- 返回：是否成功。
## ASL/Gui/GuiDamageRegion.h

#### `GuiDamageRegion`（类型）

```cpp
class GuiDamageRegion {
```

脏矩形集合（不含裁剪栈语义，只是一个可合并的矩形列表）。

#### `GuiDamageRegion::MaxRectangles`（字段）

```cpp
static constexpr SizeType MaxRectangles = 16
```

矩形数量上限；超过后合并成一个包围盒。

#### `GuiDamageRegion::GuiDamageRegion`（方法）

```cpp
GuiDamageRegion(Int32 width, Int32 height) : surface(0, 0, width > 0 ? width : 0, height > 0 ? height : 0)
```

用表面尺寸构造（默认裁剪边界为整个表面）。

- 参数 `width`：表面宽。
- 参数 `height`：表面高。
#### `GuiDamageRegion::SetSurface`（方法）

```cpp
void SetSurface(Int32 width, Int32 height)
```

更新表面尺寸（同时清空现有区域）。

- 参数 `width`：新宽。
- 参数 `height`：新高。
#### `GuiDamageRegion::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `GuiDamageRegion::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有待重绘区域。

#### `GuiDamageRegion::Count`（方法）

```cpp
SizeType Count() const noexcept
```

矩形数量。

#### `GuiDamageRegion::operator`（方法）

```cpp
const UiRect& operator[](SizeType index) const noexcept
```

第 index 个矩形。

#### `GuiDamageRegion::Add`（方法）

```cpp
void Add(const UiRect& rect)
```

加入一个矩形（与表面求交后合并）。

- 参数 `rect`：失效区域。
#### `GuiDamageRegion::Add`（方法）

```cpp
void Add(const GuiDamageRegion& other)
```

加入另一个区域的全部矩形。

- 参数 `other`：另一个区域。
#### `GuiDamageRegion::Inflate`（方法）

```cpp
void Inflate(Int32 amount)
```

向四周扩张每个矩形（用于覆盖阴影/抗锯齿边缘）。

- 参数 `amount`：扩张像素数；负数按 0 处理。
#### `GuiDamageRegion::Bounds`（方法）

```cpp
UiRect Bounds() const
```

所有矩形的包围盒；空集合返回空矩形。

## ASL/Gui/GuiDataBinding.h

#### `ObservableObject`（类型）

```cpp
class ObservableObject {
```

可观察对象：WPF INotifyPropertyChanged 的 C++ 对应物。

- 说明：视图模型继承本类（或直接使用 PropertyBag），在属性变更后调用 NotifyPropertyChanged；XAML 中的 {Binding X} 会自动重新读取并更新控件。
#### `ObservableObject::Handler`（别名）

```cpp
using Handler = Delegate<void(const ObservableObject&, StringView)>
```

属性变更回调签名。

#### `ObservableObject::Token`（别名）

```cpp
using Token = DelegateList<void(const ObservableObject&, StringView)>::Token
```

订阅令牌。

#### `ObservableObject::ObservableObject`（方法）

```cpp
ObservableObject()
```

构造 `ObservableObject`：按参数初始化实例。

#### `ObservableObject::ObservableObject`（方法）

```cpp
ObservableObject(const ObservableObject&)
```

构造 `ObservableObject`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ObservableObject&`。
#### `ObservableObject::operator`（方法）

```cpp
ObservableObject& operator=(const ObservableObject&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ObservableObject&`。
- 返回：操作结果。
#### `ObservableObject::~ObservableObject`（方法）

```cpp
virtual ~ObservableObject()
```

析构通知：订阅者据此避免在对象销毁后回调/退订。

#### `ObservableObject::void`（方法）

```cpp
DelegateList<void()> Destroying
```

析构通知（先于成员销毁触发）。

#### `ObservableObject::AddPropertyChangedHandler`（方法）

```cpp
Token AddPropertyChangedHandler(Handler handler)
```

订阅属性变更。

- 参数 `handler`：回调。
- 返回：令牌。
#### `ObservableObject::RemovePropertyChangedHandler`（方法）

```cpp
bool RemovePropertyChangedHandler(Token token)
```

取消订阅。

- 参数 `token`：令牌。
- 返回：成功移除返回 true。
#### `ObservableObject::TryGetProperty`（方法）

```cpp
virtual bool TryGetProperty(StringView name, String& output) const
```

读取属性值（字符串形式，供 XAML setter 解析）。

- 参数 `name`：属性名。
- 参数 `output`：输出值。
- 返回：属性存在返回 true。
#### `ObservableObject::TrySetProperty`（方法）

```cpp
virtual bool TrySetProperty(StringView name, StringView value)
```

写回属性（双向绑定用）。

- 参数 `name`：属性名。
- 参数 `value`：新值。
- 返回：属性存在且写入成功返回 true。
#### `ObservableObject::TryGetCommand`（方法）

```cpp
virtual bool TryGetCommand(StringView name, GuiCommand& output) const
```

读取命令（供 {Binding Command} 绑定到按钮）。

- 参数 `name`：命令名。
- 参数 `output`：输出命令。
- 返回：命令存在返回 true。
#### `ObservableObject::NotifyPropertyChanged`（方法）

```cpp
void NotifyPropertyChanged(StringView name)
```

通知属性已变更（path 为空表示「全部属性」）。

- 参数 `name`：属性名；空表示全部。
#### `PropertyBag`（类型）

```cpp
class PropertyBag final : public ObservableObject {
```

字符串属性包：不需要为演示模型写一堆 getter 时的便捷实现。

#### `PropertyBag::Set`（方法）

```cpp
bool Set(String name, String value)
```

设置（或覆盖）一个字符串属性并通知。

- 参数 `name`：属性名。
- 参数 `value`：属性值。
- 返回：总是返回 true。
#### `PropertyBag::Set`（方法）

```cpp
bool Set(String name, String value, String changedName)
```

设置一个属性并指定变更名（性能更好，绑定只刷新相关控件）。

- 参数 `name`：属性名。
- 参数 `value`：属性值。
- 参数 `changedName`：通知的属性名。
- 返回：总是返回 true。
#### `PropertyBag::Remove`（方法）

```cpp
bool Remove(const String& name)
```

移除属性。

- 参数 `name`：属性名。
- 返回：原本存在返回 true。
#### `PropertyBag::TryGetProperty`（方法）

```cpp
bool TryGetProperty(StringView name, String& output) const override
```

读取属性。

- 参数 `name`：属性名。
- 参数 `output`：输出值。
- 返回：存在返回 true。
#### `PropertyBag::TrySetProperty`（方法）

```cpp
bool TrySetProperty(StringView name, StringView value) override
```

写回属性（双向绑定）。

- 参数 `name`：属性名。
- 参数 `value`：新值。
- 返回：属性存在返回 true。
#### `PropertyBag::SetCommand`（方法）

```cpp
bool SetCommand(String name, GuiCommand command)
```

注册命令（可绑定函数）。

- 参数 `name`：命令名。
- 参数 `command`：命令。
#### `PropertyBag::TryGetCommand`（方法）

```cpp
bool TryGetCommand(StringView name, GuiCommand& output) const override
```

读取命令。

- 参数 `name`：命令名。
- 参数 `output`：输出。
- 返回：存在返回 true。
#### `PropertyBag::Count`（方法）

```cpp
SizeType Count() const noexcept
```

属性数量。

## ASL/Gui/GuiDataDisplay.h

#### `StatCard`（类型）

```cpp
class StatCard final : public UiElement {
```

关键指标统计卡。

#### `StatCard::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `StatCard::Title`（字段）

```cpp
String Title
```

标题。

#### `StatCard::Value`（字段）

```cpp
String Value
```

主数值文本。

#### `StatCard::Delta`（字段）

```cpp
String Delta
```

涨跌文本（空 = 不绘制）。

#### `StatCard::DeltaPositive`（字段）

```cpp
bool DeltaPositive = true
```

涨跌是否为正向（决定使用正向色还是负向色）。

#### `StatCard::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

标题颜色。

#### `StatCard::FromArgb`（方法）

```cpp
Drawing::Color ValueColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

数值颜色。

#### `StatCard::FromArgb`（方法）

```cpp
Drawing::Color PositiveColor = Drawing::Color::FromArgb(0xFF22C55Eu)
```

正向涨跌颜色。

#### `StatCard::FromArgb`（方法）

```cpp
Drawing::Color NegativeColor = Drawing::Color::FromArgb(0xFFEF4444u)
```

负向涨跌颜色。

#### `StatCard::TitleScale`（字段）

```cpp
Int32 TitleScale = 1
```

标题缩放。

#### `StatCard::ValueScale`（字段）

```cpp
Int32 ValueScale = 3
```

数值缩放。

#### `StatCard::DeltaScale`（字段）

```cpp
Int32 DeltaScale = 1
```

涨跌缩放。

#### `StatCard::Trend`（字段）

```cpp
std::vector<double> Trend
```

趋势数据（少于两点不绘制）。

#### `StatCard::FromArgb`（方法）

```cpp
Drawing::Color TrendColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

趋势线颜色。

#### `StatCard::TrendHeight`（字段）

```cpp
Int32 TrendHeight = 24
```

趋势区高度（0 = 不绘制趋势）。

#### `StatCard::StatCard`（方法）

```cpp
StatCard()
```

构造：默认 180×96，内边距 12。

#### `StatCard::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（趋势线）。

#### `StatCard::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（数值与标题）。

#### `StatCard::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 180×96。

#### `StatCard::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染标题、数值、涨跌与趋势线。

#### `TimelineItem`（类型）

```cpp
struct TimelineItem final {
```

时间线事件。

#### `TimelineItem::Title`（字段）

```cpp
String Title
```

标题。

#### `TimelineItem::Detail`（字段）

```cpp
String Detail
```

详情（空 = 不绘制）。

#### `TimelineItem::Time`（字段）

```cpp
String Time
```

右侧时间文本（空 = 不绘制）。

#### `TimelineItem::DotColor`（字段）

```cpp
Drawing::Color DotColor = Drawing::Color::Empty
```

圆点颜色（Empty = 使用主题强调色）。

#### `Timeline`（类型）

```cpp
class Timeline final : public UiElement {
```

竖直时间线。

#### `Timeline::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Timeline::Items`（字段）

```cpp
std::vector<TimelineItem> Items
```

事件列表。

#### `Timeline::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 46
```

每个事件的纵向高度。

#### `Timeline::DotRadius`（字段）

```cpp
Int32 DotRadius = 5
```

圆点半径。

#### `Timeline::FromArgb`（方法）

```cpp
Drawing::Color LineColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

连接线颜色。

#### `Timeline::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

标题颜色。

#### `Timeline::FromArgb`（方法）

```cpp
Drawing::Color DetailColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

详情颜色。

#### `Timeline::FromArgb`（方法）

```cpp
Drawing::Color TimeColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

时间颜色。

#### `Timeline::TitleScale`（字段）

```cpp
Int32 TitleScale = 1
```

标题缩放。

#### `Timeline::DetailScale`（字段）

```cpp
Int32 DetailScale = 1
```

详情缩放。

#### `Timeline::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（未显式指定颜色的圆点）。

#### `Timeline::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（标题）。

#### `Timeline::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（连接线使用边框色）。

#### `Timeline::AddItem`（方法）

```cpp
void AddItem(const String& title, const String& detail = String(), const String& time = String(), const Drawing::Color& dotColor = Drawing::Color::Empty)
```

追加一个事件；未指定颜色时使用主题强调色。

- 参数 `title`：标题。
- 参数 `detail`：详情。
- 参数 `time`：右侧时间。
- 参数 `dotColor`：圆点颜色；Empty 表示使用默认强调色。
#### `Timeline::Clear`（方法）

```cpp
void Clear()
```

清空事件。

#### `Timeline::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：高度由事件数决定，宽度取默认 260 或可用宽度。

#### `Timeline::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染连接线、圆点、标题、详情与时间。

#### `LegendItem`（类型）

```cpp
struct LegendItem final {
```

图例条目。

#### `LegendItem::Label`（字段）

```cpp
String Label
```

标签。

#### `LegendItem::Color`（字段）

```cpp
Drawing::Color Color = Drawing::Color::Transparent
```

色块颜色。

#### `Legend`（类型）

```cpp
class Legend final : public UiElement {
```

水平或竖直图例。

#### `Legend::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Legend::Items`（字段）

```cpp
std::vector<LegendItem> Items
```

条目。

#### `Legend::Orientation`（字段）

```cpp
UiOrientation Orientation = UiOrientation::Horizontal
```

排列方向。

#### `Legend::Spacing`（字段）

```cpp
Int32 Spacing = 12
```

条目间距。

#### `Legend::MarkerWidth`（字段）

```cpp
Int32 MarkerWidth = 10
```

色块宽度。

#### `Legend::MarkerHeight`（字段）

```cpp
Int32 MarkerHeight = 10
```

色块高度。

#### `Legend::MarkerRadius`（字段）

```cpp
Int32 MarkerRadius = 3
```

色块圆角。

#### `Legend::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

标签缩放。

#### `Legend::FromArgb`（方法）

```cpp
Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

标签颜色。

#### `Legend::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（标签）。

#### `Legend::Add`（方法）

```cpp
void Add(const String& label, const Drawing::Color& color)
```

追加条目。

- 参数 `label`：标签。
- 参数 `color`：色块颜色。
#### `Legend::Clear`（方法）

```cpp
void Clear()
```

清空条目。

#### `Legend::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：水平按内容累加，竖直按行堆叠。

#### `Legend::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染色块与标签。

#### `DescriptionList`（类型）

```cpp
class DescriptionList final : public UiElement {
```

名称/值两列明细列表。

#### `DescriptionList::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DescriptionList::Item`（类型）

```cpp
struct Item final {
```

一行明细。

#### `DescriptionList::Item::Label`（字段）

```cpp
String Label
```

名称（左列）。

#### `DescriptionList::Item::Value`（字段）

```cpp
String Value
```

值（右列）。

#### `DescriptionList::Items`（字段）

```cpp
Collections::List<Item> Items
```

明细行。

#### `DescriptionList::LabelWidth`（字段）

```cpp
Int32 LabelWidth
```

标签列宽（0 = 按最长标签 + 12 自动）。

#### `DescriptionList::RowHeight`（字段）

```cpp
Int32 RowHeight = 22
```

行高。

#### `DescriptionList::RowSpacing`（字段）

```cpp
Int32 RowSpacing
```

行间距。

#### `DescriptionList::ShowSeparators`（字段）

```cpp
bool ShowSeparators = false
```

是否绘制行间分隔线。

#### `DescriptionList::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `DescriptionList::FromArgb`（方法）

```cpp
Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFF808080u)
```

标签颜色。

#### `DescriptionList::ValueColor`（字段）

```cpp
Drawing::Color ValueColor = Drawing::Color::Black
```

值颜色。

#### `DescriptionList::FromArgb`（方法）

```cpp
Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFFE0E0E0u)
```

分隔线颜色。

#### `DescriptionList::DescriptionList`（方法）

```cpp
DescriptionList()
```

构造：默认内边距 8。

#### `DescriptionList::AddItem`（方法）

```cpp
void AddItem(String label, String value)
```

追加一行。

- 参数 `label`：名称。
- 参数 `value`：值。
#### `DescriptionList::Clear`（方法）

```cpp
void Clear()
```

清空全部行。

#### `DescriptionList::ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

行数。

- 返回：行数。
#### `DescriptionList::IndexOf`（方法）

```cpp
Int32 IndexOf(const String& label) const
```

按标签查找首个匹配行。

- 参数 `label`：标签文本。
- 返回：行下标；不存在返回 -1。
#### `DescriptionList::TryGetValue`（方法）

```cpp
bool TryGetValue(const String& label, String& value) const
```

按标签读值（只取首个匹配行）。

- 参数 `label`：标签文本。
- 参数 `value`：输出值。
- 返回：找到返回 true。
#### `DescriptionList::SetValue`（方法）

```cpp
bool SetValue(const String& label, const String& value)
```

按标签改值（只改首个匹配行；值相同不重绘）。

- 参数 `label`：标签文本。
- 参数 `value`：新值。
- 返回：找到并写入返回 true。
#### `DescriptionList::RemoveItem`（方法）

```cpp
bool RemoveItem(const String& label)
```

按标签删除首个匹配行。

- 参数 `label`：标签文本。
- 返回：删除成功返回 true。
#### `DescriptionList::GetRowRect`（方法）

```cpp
UiRect GetRowRect(Int32 index) const noexcept
```

第 index 行的矩形（表面坐标）。

- 参数 `index`：行下标。
- 返回：行矩形；越界为空。
#### `DescriptionList::EffectiveLabelWidth`（方法）

```cpp
Int32 EffectiveLabelWidth() const
```

实际标签列宽（固定值或自动值）。

- 返回：标签列宽。
#### `DescriptionList::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：标签列 + 最宽值 + 内边距。

- 参数 `available`：可用空间（未使用）。
- 返回：期望尺寸。
#### `DescriptionList::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：标签列 + 值列 + 可选分隔线。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiDatePicker.h

#### `GuiPadNumber`（方法）

```cpp
inline String GuiPadNumber(Int32 value, Int32 width)
```

把整数补零成固定宽度字符串（日期/时间显示用）。

- 参数 `value`：非负整数。
- 参数 `width`：最小宽度。
- 返回：补零后的字符串。
#### `DatePicker`（类型）

```cpp
class DatePicker final : public UiElement {
```

日期选择器：显示 ISO 日期，点击箭头弹出月历选日。

- 说明：日历浮层是控件自己绘制的（不在可视树里），点击时把坐标直接交给 Calendar； 选中结果由 AdoptCalendarSelection 同步回来并触发回调。
#### `DatePicker::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DatePicker::Year`（字段）

```cpp
Int32 Year = 2026
```

当前年份（1..9999）。

#### `DatePicker::Month`（字段）

```cpp
Int32 Month = 1
```

当前月份（1..12）。

#### `DatePicker::Day`（字段）

```cpp
Int32 Day = 1
```

当前日（按月份天数钳制）。

#### `DatePicker::IsDropDownOpen`（字段）

```cpp
bool IsDropDownOpen = false
```

浮层是否展开。

#### `DatePicker::PopupCalendar`（字段）

```cpp
mutable Calendar PopupCalendar
```

浮层中的月历（可配置单元格大小、主题色等）。

- 说明：mutable 是因为 const 的 GetDropDownRect() 也要向它查询期望尺寸。
#### `DatePicker::PopupBackground`（字段）

```cpp
Drawing::Color PopupBackground = Drawing::Color::White
```

浮层底色。

#### `DatePicker::FromArgb`（方法）

```cpp
Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

焦点边框色。

#### `DatePicker::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

文字色。

#### `DatePicker::void`（方法）

```cpp
Delegate<void(DatePicker&)> DateChanged
```

日期变化回调（只在值真的改变时触发）。

#### `DatePicker::DatePicker`（方法）

```cpp
DatePicker()
```

构造：白底、灰边框、4/2 内边距，浮层日历同步当前日期。

#### `DatePicker::DisplayText`（方法）

```cpp
String DisplayText() const
```

日期的 ISO 文本（yyyy-MM-dd）。

- 返回：格式化后的文本。
#### `DatePicker::SetDate`（方法）

```cpp
bool SetDate(Int32 year, Int32 month, Int32 day)
```

设置日期（自动钳制到合法范围）。

- 参数 `year`：年。
- 参数 `month`：月。
- 参数 `day`：日。
- 返回：值发生变化返回 true。
#### `DatePicker::GetToggleRect`（方法）

```cpp
UiRect GetToggleRect() const noexcept
```

下拉按钮矩形（表面坐标）。

- 返回：按钮矩形。
#### `DatePicker::GetDropDownRect`（方法）

```cpp
UiRect GetDropDownRect() const noexcept
```

浮层矩形（表面坐标）；收起时宽高为 0。

- 返回：浮层矩形。
#### `DatePicker::OpenDropDown`（方法）

```cpp
bool OpenDropDown()
```

展开浮层（同步显示月份）。

- 返回：状态发生变化返回 true。
#### `DatePicker::CloseDropDown`（方法）

```cpp
bool CloseDropDown()
```

收起浮层。

- 返回：状态发生变化返回 true。
#### `DatePicker::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可否获得键盘焦点。

#### `DatePicker::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化：同步边框色。

- 参数 `focused`：是否获得焦点。
#### `DatePicker::AdoptCalendarSelection`（方法）

```cpp
bool AdoptCalendarSelection()
```

把浮层日历里的选中日期同步回本控件，并关闭浮层。

- 返回：日期发生变化返回 true。
#### `DatePicker::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：日期文本 + 下拉按钮 + 内边距。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `DatePicker::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

绘制日期文本、下拉箭头与日历浮层。

- 参数 `context`：绘制上下文。
#### `DatePicker::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（聚焦描边）。

#### `DatePicker::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

#### `DatePicker::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `DatePicker::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标：箭头切换浮层，浮层内交给日历处理。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `DatePicker::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：浮层展开时其区域也归本控件。

- 参数 `point`：表面坐标。
- 返回：命中元素。
#### `DatePicker::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：Esc 收起、Enter 采用、Down 展开，导航键交给日历但保持浮层。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `TimePicker`（类型）

```cpp
class TimePicker final : public UiElement {
```

时间选择器：显示 HH:mm，左右键切字段、上下键步进。

#### `TimePicker::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TimePicker::Hour`（字段）

```cpp
Int32 Hour = 9
```

小时（0..23）。

#### `TimePicker::Minute`（字段）

```cpp
Int32 Minute = 30
```

分钟（0..59）。

#### `TimePicker::ActiveField`（字段）

```cpp
Int32 ActiveField
```

当前编辑字段（0 = 小时，1 = 分钟）。

#### `TimePicker::ShowButtons`（字段）

```cpp
bool ShowButtons = true
```

是否绘制上下步进按钮。

#### `TimePicker::FromArgb`（方法）

```cpp
Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

焦点边框色。

#### `TimePicker::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

文字色。

#### `TimePicker::FromArgb`（方法）

```cpp
Drawing::Color ActiveFieldBackground = Drawing::Color::FromArgb(0xFFD0EBFFu)
```

活动字段底色。

#### `TimePicker::void`（方法）

```cpp
Delegate<void(TimePicker&)> TimeChanged
```

时间变化回调。

#### `TimePicker::TimePicker`（方法）

```cpp
TimePicker()
```

构造：白底、灰边框、4/2 内边距。

#### `TimePicker::DisplayText`（方法）

```cpp
String DisplayText() const
```

时间文本（HH:mm）。

- 返回：格式化后的文本。
#### `TimePicker::SetTime`（方法）

```cpp
bool SetTime(Int32 hour, Int32 minute)
```

设置时间（自动取模回绕）。

- 参数 `hour`：小时。
- 参数 `minute`：分钟。
- 返回：值发生变化返回 true。
#### `TimePicker::Step`（方法）

```cpp
bool Step(Int32 delta)
```

按当前字段增减，字段自动回绕。

- 参数 `delta`：增量（负数表示减小）。
- 返回：值发生变化返回 true。
#### `TimePicker::SetActiveField`（方法）

```cpp
void SetActiveField(Int32 field) noexcept
```

切换编辑字段。

- 参数 `field`：0 = 小时，1 = 分钟。
#### `TimePicker::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可否获得键盘焦点。

#### `TimePicker::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化：同步边框色。

- 参数 `focused`：是否获得焦点。
#### `TimePicker::GetButtonRect`（方法）

```cpp
UiRect GetButtonRect(bool up) const noexcept
```

上/下按钮矩形。

- 参数 `up`：true 取上按钮。
- 返回：按钮矩形；隐藏按钮时为空。
#### `TimePicker::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：时间文本 + 按钮 + 内边距。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `TimePicker::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

绘制时间文本、活动字段底色与步进按钮。

- 参数 `context`：绘制上下文。
#### `TimePicker::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（聚焦描边）。

#### `TimePicker::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

#### `TimePicker::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `TimePicker::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标：按钮步进，点击文本切换字段。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `TimePicker::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右切字段、上下步进、Home/End 归零。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
## ASL/Gui/GuiDocking.h

#### `DockPane`（类型）

```cpp
class DockPane final : public UiElement {
```

可停靠窗格：标题条 + 单一内容元素（内容所有权归本窗格）。

#### `DockPane::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DockPane::Title`（字段）

```cpp
String Title
```

标题。

#### `DockPane::ShowHeader`（字段）

```cpp
bool ShowHeader = true
```

是否显示标题条。

#### `DockPane::ShowCloseButton`（字段）

```cpp
bool ShowCloseButton = true
```

是否显示关闭按钮。

#### `DockPane::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 24
```

标题条高度。

#### `DockPane::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFF2D2D30u)
```

标题条底色。

#### `DockPane::FromArgb`（方法）

```cpp
Drawing::Color ActiveHeaderBackground = Drawing::Color::FromArgb(0xFF094771u)
```

激活时标题条底色。

#### `DockPane::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

标题文字色。

#### `DockPane::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFF3F3F46u)
```

边框色。

#### `DockPane::IsActive`（字段）

```cpp
bool IsActive = false
```

是否被激活（由 DockingManager 写入）。

#### `DockPane::void`（方法）

```cpp
DelegateList<void(DockPane&)> Closing
```

关闭请求（在隐藏之前触发）。

#### `DockPane::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容（接管所有权；重复调用忽略）。

- 参数 `content`：内容元素。
#### `DockPane::Content`（方法）

```cpp
UiElement* Content() const noexcept
```

内容元素。

#### `DockPane::RequestClose`（方法）

```cpp
void RequestClose()
```

请求关闭（不直接隐藏，由宿主决定）。

#### `DockPane::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

期望尺寸：内容高度加标题条高度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `DockPane::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

把内容排到标题条下方。

- 参数 `rect`：最终矩形。
#### `DockPane::HeaderRect`（方法）

```cpp
UiRect HeaderRect() const noexcept
```

标题条矩形。

#### `DockPane::CloseButtonRect`（方法）

```cpp
UiRect CloseButtonRect() const noexcept
```

关闭按钮矩形。

#### `DockPane::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

绘制标题条并渲染内容。

- 参数 `context`：渲染上下文。
#### `DockPane::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：内容优先，其次窗格自身。

- 参数 `point`：表面坐标。
- 返回：命中的元素。
#### `DockPane::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

点击关闭按钮时发出 Closing 通知。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `DockPane::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

主题表面色写入背景、标题条与边框。

- 参数 `surface`：表面色。
- 参数 `border`：边框色。
- 参数 `accent`：强调色（未使用）。
#### `DockingManager`（类型）

```cpp
class DockingManager final : public UiElement {
```

四边停靠管理器：左/上/右/下窗格 + 中央内容。

#### `DockingManager::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DockingManager::Edge`（类型）

```cpp
enum class Edge : UInt8 {
```

停靠边；“Center” 表示中央内容。

#### `DockingManager::Left`（枚举值）

```cpp
Left
```

左侧。

#### `DockingManager::Top`（枚举值）

```cpp
Top
```

顶部。

#### `DockingManager::Right`（枚举值）

```cpp
Right
```

右侧。

#### `DockingManager::Bottom`（枚举值）

```cpp
Bottom
```

底部。

#### `DockingManager::Center`（枚举值）

```cpp
Center
```

中央。

#### `DockingManager::ParseEdge`（方法）

```cpp
static Edge ParseEdge(StringView text)
```

类型名。

#### `DockingManager::SplitterThickness`（字段）

```cpp
Int32 SplitterThickness = 4
```

分隔条厚度。

#### `DockingManager::ShowSplitters`（字段）

```cpp
bool ShowSplitters = true
```

是否绘制分隔条。

#### `DockingManager::FromArgb`（方法）

```cpp
Drawing::Color SplitterBrush = Drawing::Color::FromArgb(0xFF3F3F46u)
```

分隔条底色。

#### `DockingManager::FromArgb`（方法）

```cpp
Drawing::Color SplitterActiveBrush = Drawing::Color::FromArgb(0xFF007ACCu)
```

分隔条悬停/拖动底色。

#### `DockingManager::void`（方法）

```cpp
DelegateList<void(DockingManager&, DockPane*)> ActivePaneChanged
```

激活窗格变化。

#### `DockingManager::SetPane`（方法）

```cpp
void SetPane(Edge edge, DockPane* pane)
```

设置指定边的窗格（同类重复设置忽略）。

- 参数 `edge`：停靠边。
- 参数 `pane`：窗格（所有权转移）。
#### `DockingManager::Pane`（方法）

```cpp
DockPane* Pane(Edge edge) const noexcept
```

指定边的窗格。

- 参数 `edge`：停靠边。
- 返回：不存在返回空指针。
#### `DockingManager::SetEdgeSize`（方法）

```cpp
void SetEdgeSize(Edge edge, Int32 size)
```

设置边缘尺寸。

- 参数 `edge`：停靠边（Center 忽略）。
- 参数 `size`：像素尺寸。
#### `DockingManager::EdgeSize`（方法）

```cpp
Int32 EdgeSize(Edge edge) const noexcept
```

边缘尺寸。

#### `DockingManager::SetEdgeVisible`（方法）

```cpp
void SetEdgeVisible(Edge edge, bool visible)
```

隐藏/显示指定边。

- 参数 `edge`：停靠边。
- 参数 `visible`：是否显示。
#### `DockingManager::IsEdgeVisible`（方法）

```cpp
bool IsEdgeVisible(Edge edge) const noexcept
```

边缘是否显示。

#### `DockingManager::ActivePane`（方法）

```cpp
DockPane* ActivePane() const noexcept
```

当前激活窗格。

#### `DockingManager::SetActivePane`（方法）

```cpp
bool SetActivePane(DockPane* pane)
```

设置激活窗格。

- 参数 `pane`：窗格指针。
- 返回：发生变化返回 true。
#### `DockingManager::CenterRect`（方法）

```cpp
UiRect CenterRect() const noexcept
```

中央内容矩形。

#### `DockingManager::RectFor`（方法）

```cpp
UiRect RectFor(Edge edge) const noexcept
```

边缘矩形。

- 参数 `edge`：停靠边。
- 返回：矩形（隐藏时宽高为 0）。
#### `DockingManager::SplitterRect`（方法）

```cpp
UiRect SplitterRect(Edge edge) const noexcept
```

分隔条矩形。

- 参数 `edge`：停靠边。
- 返回：矩形。
#### `DockingManager::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

期望尺寸等于可用空间（边缘尺寸由调用方指定）。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `DockingManager::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

按五区域计算并排列窗格。

- 参数 `rect`：最终矩形。
#### `DockingManager::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染边框、分隔条与窗格。

#### `DockingManager::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：分隔条优先，其次窗格。

#### `DockingManager::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

拖动中改变边缘尺寸；否则更新分隔条悬停状态。

- 参数 `args`：鼠标移动参数。
- 返回：已处理返回 true。
#### `DockingManager::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下分隔条开始拖动；点击窗格更新 ActivePane。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `DockingManager::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放左键结束分隔条拖动。

- 参数 `args`：鼠标事件参数。
- 返回：基类处理结果。
#### `DockingManager::ResizeEdge`（方法）

```cpp
bool ResizeEdge(Edge edge, const UiPoint& point)
```

按鼠标位置调整边缘尺寸。

- 参数 `edge`：停靠边。
- 参数 `point`：鼠标位置。
- 返回：尺寸发生变化返回 true。
## ASL/Gui/GuiDragDrop.h

#### `MakeText`（方法）

```cpp
inline GuiDragData MakeText(String text, String format = String("text"))
```

构造文本拖拽数据。

- 参数 `text`：文本载荷。
- 参数 `format`：格式名。
- 返回：数据。
#### `Common`（方法）

```cpp
inline DragDropEffects Common(DragDropEffects left, DragDropEffects right) noexcept
```

求两个效果集合的交集（源允许 ∩ 目标接受）。

- 参数 `left`：第一个集合。
- 参数 `right`：第二个集合。
- 返回：交集。
#### `IsNone`（方法）

```cpp
inline bool IsNone(DragDropEffects effects) noexcept
```

效果是否为空。

- 参数 `effects`：效果集合。
- 返回：为空返回 true。
#### `Name`（方法）

```cpp
inline String Name(DragDropEffects effects)
```

效果名（"Copy"/"Move"/"Link"/"None"，组合用 | 连接）。

- 参数 `effects`：效果集合。
- 返回：可读文本。
## ASL/Gui/GuiFileDialog.h

#### `GuiFileFilter`（类型）

```cpp
struct GuiFileFilter {
```

单条过滤器（描述 + 通配符）。

#### `GuiFileFilter::Description`（字段）

```cpp
String Description
```

描述（如 "文本文件"）。

#### `GuiFileFilter::Pattern`（字段）

```cpp
String Pattern
```

通配符（如 "*.txt;*.md"）。

#### `GuiFileFilter::GuiFileFilter`（方法）

```cpp
GuiFileFilter()
```

构造。

#### `GuiFileFilter::GuiFileFilter`（方法）

```cpp
GuiFileFilter(String description, String pattern) : Description(std::move(description)) , Pattern(std::move(pattern))
```

按描述与通配符构造。

- 参数 `description`：描述。
- 参数 `pattern`：通配符。
#### `GuiFileDialog`（类型）

```cpp
class GuiFileDialog {
```

文件对话框。

#### `GuiFileDialog::String`（方法）

```cpp
String Title = String("打开")
```

对话框标题。

#### `GuiFileDialog::InitialDirectory`（字段）

```cpp
String InitialDirectory
```

初始目录（空表示系统默认）。

#### `GuiFileDialog::DefaultExtension`（字段）

```cpp
String DefaultExtension
```

默认扩展名（不含点，如 "txt"）。

#### `GuiFileDialog::Filters`（字段）

```cpp
Collections::List<GuiFileFilter> Filters
```

过滤器列表。

#### `GuiFileDialog::AllowMultiple`（字段）

```cpp
bool AllowMultiple = false
```

是否允许多选（ShowOpen 时生效）。

#### `GuiFileDialog::AddFilter`（方法）

```cpp
void AddFilter(String description, String pattern)
```

追加一条过滤器。

- 参数 `description`：描述。
- 参数 `pattern`：通配符。
#### `GuiFileDialog::BuildFilterString`（方法）

```cpp
String BuildFilterString() const
```

拼 Win32 需要的过滤器串（每段以 '\0' 分隔，整串以两个 '\0' 结尾）。

- 返回：可直接传给 OPENFILENAME.lpstrFilter 的字节串（不含结尾之外的填充）。
- 说明：返回值用 `String` 承载：它允许内嵌 '\0'，长度由 `Length()` 给出。 末尾固定压两个 '\0'，符合 Win32 的 "double null terminated" 要求。
#### `GuiFileDialog::ShowOpen`（方法）

```cpp
bool ShowOpen(String& path)
```

弹出打开对话框。

- 参数 `path`：成功时写入所选路径。
- 返回：用户确认返回 true。
#### `GuiFileDialog::ShowSave`（方法）

```cpp
bool ShowSave(String& path)
```

弹出保存对话框。

- 参数 `path`：成功时写入目标路径。
- 返回：用户确认返回 true。
#### `RunDialog`（方法）

```cpp
inline bool RunDialog(const GuiFileDialog& dialog, String& path, bool save)
```

把对话框对象填进 OPENFILENAMEA 并执行。

#### `ShowOpen`（方法）

```cpp
inline bool GuiFileDialog::ShowOpen(String& path)
```

函数 `ShowOpen`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
#### `ShowSave`（方法）

```cpp
inline bool GuiFileDialog::ShowSave(String& path)
```

函数 `ShowSave`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
#### `ShowOpen`（方法）

```cpp
inline bool GuiFileDialog::ShowOpen(String& path)
```

函数 `ShowOpen`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
#### `ShowSave`（方法）

```cpp
inline bool GuiFileDialog::ShowSave(String& path)
```

函数 `ShowSave`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
## ASL/Gui/GuiFontFamily.h

#### `FontStyleSlot`（类型）

```cpp
enum class FontStyleSlot : UInt8 {
```

一个字体家族的样式槽位。

#### `Regular`（枚举值）

```cpp
Regular = 0,      ///< 常规
```

枚举值 `Regular`。

#### `Bold`（枚举值）

```cpp
Bold = 1,         ///< 粗体
```

枚举值 `Bold`。

#### `Italic`（枚举值）

```cpp
Italic = 2,       ///< 斜体
```

枚举值 `Italic`。

#### `BoldItalic`（枚举值）

```cpp
BoldItalic = 3    ///< 粗斜体
```

枚举值 `BoldItalic`。

#### `FontFamily`（类型）

```cpp
class FontFamily {
```

字体家族：把一个家族名解析成四个样式变体，并按需栅格化。

- 说明：内部持有 SystemFontFace 的引用计数指针，拷贝家族对象不会重复加载字体文件； 字号通过 SetPoints 统一设置，改动后已加载的字形缓存会被清空。
#### `FontFamily::FontFamily`（方法）

```cpp
FontFamily()
```

构造空家族（IsValid 为 false）。

#### `FontFamily::Load`（方法）

```cpp
static FontFamily Load(const String& family)
```

按家族名解析（如 "Arial" / "Segoe UI" / "Microsoft YaHei"）。

- 参数 `family`：家族名或字体文件名（不带扩展名）。
- 返回：解析结果；找不到常规字体时返回无效家族。
#### `FontFamily::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否解析成功（至少存在常规字体）。

#### `FontFamily::Name`（方法）

```cpp
const String& Name() const noexcept
```

家族名（调用方传入的名字，不是 name 表里的正式名）。

#### `FontFamily::SetPoints`（方法）

```cpp
void SetPoints(Float32 points)
```

设置字号（磅）；字号变化会丢弃已加载的字形缓存。

- 参数 `points`：磅值（96 DPI 下 1pt ≈ 1.333px）。
#### `FontFamily::Points`（方法）

```cpp
Float32 Points() const noexcept
```

当前字号（磅）。

#### `FontFamily::VariantPath`（方法）

```cpp
const String& VariantPath(FontStyleSlot slot) const noexcept
```

取某个样式槽位的字体文件路径（可能为空 = 该槽位缺失）。

- 参数 `slot`：样式槽位。
- 返回：路径；缺失时为空串。
#### `FontFamily::Face`（方法）

```cpp
SystemFontFace* Face(FontStyleSlot slot)
```

取某个样式的字体；缺失时按 BoldItalic→Bold→Italic→Regular 的顺序退让。

- 参数 `slot`：期望样式。
- 返回：字体指针；家族无效时返回 nullptr。
#### `FontFamily::SlotOf`（方法）

```cpp
static FontStyleSlot SlotOf(Drawing::FontStyle style) noexcept
```

把 FontStyle 位标志折算成槽位（忽略下划线/删除线）。

- 参数 `style`：样式位标志。
- 返回：四个槽位之一。
#### `FontFallbackChain`（类型）

```cpp
class FontFallbackChain final : public IGuiFontFace {
```

逐码点字体回退链：依次询问每个字体，命中即用。

- 说明：典型用法是一个拉丁字体 + 一个 CJK 字体 + 一个符号字体。度量（Ascent/ LineHeight）取自链首，保证同一行文本的基线稳定；回退字体只提供字形， 不改变行高，避免混排时行距跳动。
#### `FontFallbackChain::FontFallbackChain`（方法）

```cpp
FontFallbackChain()
```

构造空链。

#### `FontFallbackChain::FontFallbackChain`（方法）

```cpp
explicit FontFallbackChain(const IGuiFontFace* primary)
```

用主字体构造链。

- 参数 `primary`：主字体（可为 nullptr）。
#### `FontFallbackChain::Add`（方法）

```cpp
void Add(const IGuiFontFace* face)
```

追加回退字体（重复追加同一个指针会被忽略）。

- 参数 `face`：字体；nullptr 被忽略。
#### `FontFallbackChain::Clear`（方法）

```cpp
void Clear() noexcept
```

清空回退链。

#### `FontFallbackChain::Count`（方法）

```cpp
SizeType Count() const noexcept
```

链中字体数量。

#### `FontFallbackChain::Primary`（方法）

```cpp
const IGuiFontFace* Primary() const noexcept
```

链首字体（无字体时为空）。

#### `FontFallbackChain::Ascent`（方法）

```cpp
Int32 Ascent() const noexcept override
```

基线以上像素数（链首决定）。

#### `FontFallbackChain::LineHeight`（方法）

```cpp
Int32 LineHeight() const noexcept override
```

行高（链首决定）。

#### `FontFallbackChain::~FontFallbackChain`（方法）

```cpp
~FontFallbackChain() override
```

析构：释放按 DPI 缓存的变体链。

#### `FontFallbackChain::FontFallbackChain`（方法）

```cpp
FontFallbackChain(const FontFallbackChain& other) : chain(other.chain)
```

拷贝：只复制回退顺序，DPI 变体按需重建。

#### `FontFallbackChain::operator`（方法）

```cpp
FontFallbackChain& operator=(const FontFallbackChain& other)
```

赋值：复制回退顺序，丢弃本对象的 DPI 变体。

#### `FontFallbackChain::GetGlyph`（方法）

```cpp
bool GetGlyph(UInt32 codePoint, Glyph& output) const override
```

按链序取字形；全部未命中时返回 false。

- 参数 `codePoint`：Unicode 码点。
- 参数 `output`：输出字形。
- 返回：命中返回 true。
#### `FontFallbackChain::Covers`（方法）

```cpp
bool Covers(UInt32 codePoint) const
```

判断链中是否有字体能画出该码点。

- 参数 `codePoint`：Unicode 码点。
- 返回：任一字体命中返回 true。
#### `FontFallbackChain::ForScale`（方法）

```cpp
const IGuiFontFace* ForScale(Int32 scale) const override
```

按整数倍放大构建整条回退链的变体（惰性缓存）。

- 参数 `scale`：整数缩放倍数（≥1）。
- 返回：放大后的链；无法重建时返回自身。
#### `FontFallbackChain::AtDpi`（方法）

```cpp
const IGuiFontFace* AtDpi(Float32 dpi) const override
```

按目标 DPI 构建整条回退链的设备分辨率变体（惰性缓存）。

- 参数 `dpi`：目标 DPI（96 = 100%）。
- 返回：变体链；无法重建时返回自身。
## ASL/Gui/GuiFontService.h

#### `FontService`（类型）

```cpp
class FontService {
```

字体服务：实例缓存 + DPI + 默认字体。

#### `FontService::FontService`（方法）

```cpp
FontService()
```

构造 `FontService`：按参数初始化实例。

#### `FontService::SetDpi`（方法）

```cpp
static void SetDpi(Float32 dpi) noexcept
```

设置 DPI（影响后续 Load 的磅→像素换算）。

- 参数 `dpi`：每英寸像素数；≤0 时按 96 处理。
#### `FontService::Dpi`（方法）

```cpp
static Float32 Dpi() noexcept
```

当前 DPI。

#### `FontService::PointsToPixels`（方法）

```cpp
static Int32 PointsToPixels(Float32 points, Float32 dpi = 0.0f) noexcept
```

磅值 → 像素 em 高度。

- 参数 `points`：磅值。
- 参数 `dpi`：DPI；≤0 时用当前值。
- 返回：像素高度（四舍五入到整数）。
#### `FontService::Load`（方法）

```cpp
static Memory::SharedPointer<SystemFontFace> Load(const String& family, Float32 points, Drawing::FontStyle style)
```

按家族 + 磅值加载字体（带缓存）。

- 参数 `family`：家族名。
- 参数 `points`：磅值。
- 参数 `style`：样式（Bold/Italic/粗斜体）；缺该变体时按家族规则退让。
- 返回：字体指针；失败返回空指针。
#### `FontService::Load`（方法）

```cpp
static Memory::SharedPointer<SystemFontFace> Load(const String& family, Float32 points)
```

按家族 + 磅值加载常规体。

#### `FontService::CachedCount`（方法）

```cpp
static SizeType CachedCount() noexcept
```

当前缓存的字体实例数量。

#### `FontService::ClearCache`（方法）

```cpp
static void ClearCache() noexcept
```

清空实例缓存（DPI 或主题大幅变化后调用）。

#### `FontService::SetDefaultFace`（方法）

```cpp
static void SetDefaultFace(const IGuiFontFace* face) noexcept
```

设置全局默认字体（控件在未显式指定字体时使用）。

- 参数 `face`：字体指针，不持有引用；调用方保证生命周期。
#### `FontService::DefaultFamily`（方法）

```cpp
static const String& DefaultFamily()
```

默认界面的家族名（首次调用时探测系统字体并缓存）。

- 返回：家族名；系统里没有可用字体时为空串。
#### `FontService::DefaultPoints`（方法）

```cpp
static Float32 DefaultPoints() noexcept
```

默认字体的磅值（9 磅 = 96 DPI 下的 12 像素，WPF 的常规界面字号）。

#### `FontService::SetDefaultPoints`（方法）

```cpp
static void SetDefaultPoints(Float32 points) noexcept
```

修改默认字号并重建默认字体链。

- 参数 `points`：磅值。
#### `FontService::DefaultMonoFace`（方法）

```cpp
static const IGuiFontFace* DefaultMonoFace()
```

默认等宽字体（编辑器/日志用；没装等宽字体时返回空指针）。

- 返回：字体；没有可用等宽字体时为空。
#### `FontService::DefaultFace`（方法）

```cpp
static const IGuiFontFace* DefaultFace()
```

全局默认字体：西文主字体 + 中日韩回退链（惰性构建，进程内缓存）。

- 返回：可用字体；系统里一个字体都没有时返回空指针。
- 说明：主字体只负责拉丁字母（Segoe UI 的西文比微软雅黑漂亮）， 中文/日文/韩文由回退链里的雅黑/等线补上——这也是 WPF 复合字体的做法。 返回的对象归本服务所有，生命周期到进程结束。
#### `FontService::DefaultFaceAtDpi`（方法）

```cpp
static const IGuiFontFace* DefaultFaceAtDpi(Float32 dpi)
```

按指定 DPI 构建默认界面字体链（High DPI 绘制用）。

- 参数 `dpi`：设备 DPI（96 = 100%，192 = 200%）。
- 返回：字体链；系统无可用字体时为空。
- 说明：逻辑布局仍用 96 DPI 的 DefaultFace；渲染到 2x 帧缓冲时用本函数 返回的 192 DPI 链，字形按设备分辨率栅格化，避免放大糊化。 结果按 DPI 缓存，生命周期到进程结束。
#### `FontService::DefaultMonoFaceAtDpi`（方法）

```cpp
static const IGuiFontFace* DefaultMonoFaceAtDpi(Float32 dpi)
```

按指定 DPI 获取默认等宽字体。

- 参数 `dpi`：设备 DPI。
- 返回：等宽字体；没有可用等宽字体时为空。
#### `FontService::DefaultChainLength`（方法）

```cpp
static SizeType DefaultChainLength()
```

默认字体链的长度（主字体 + 中文 + 符号）。

- 返回：链中字体数量。
#### `FontService::ResetDefaultChain`（方法）

```cpp
static void ResetDefaultChain()
```

重建默认字体链（改 DPI / 改默认字号后调用）。

#### `TextWidthCache`（类型）

```cpp
class TextWidthCache {
```

文本宽度 LRU 缓存：控件反复测量同一段文本时避免重复走字形度量。

- 说明：键是「字体指针 + 缩放 + 文本」，因此换字体或换字号不会命中旧值。 容量满时淘汰最久未使用的一条；命中会把条目移到队尾。
#### `TextWidthCache::DefaultCapacity`（字段）

```cpp
static constexpr SizeType DefaultCapacity = 512
```

默认容量。

#### `TextWidthCache::Width`（方法）

```cpp
static Int32 Width(const IGuiFontFace* face, const StringView& text, Int32 scale = 1)
```

读取宽度；未命中时计算并写入缓存。

- 参数 `face`：字体源；nullptr 时按内嵌点阵估算。
- 参数 `text`：UTF-8 文本。
- 参数 `scale`：整数倍缩放。
- 返回：像素宽度。
#### `TextWidthCache::HitCount`（方法）

```cpp
static UInt64 HitCount() noexcept
```

命中次数。

#### `TextWidthCache::MissCount`（方法）

```cpp
static UInt64 MissCount() noexcept
```

未命中次数。

#### `TextWidthCache::Count`（方法）

```cpp
static SizeType Count() noexcept
```

当前缓存条目数。

#### `TextWidthCache::SetCapacity`（方法）

```cpp
static void SetCapacity(SizeType value) noexcept
```

设置容量（0 表示禁用缓存）。

#### `TextWidthCache::Clear`（方法）

```cpp
static void Clear()
```

清空缓存与统计。

## ASL/Gui/GuiGeometry.h

#### `GuiTransform`（类型）

```cpp
struct GuiTransform {
```

2D 仿射变换（WPF RenderTransform 的矩阵部分）。

- 说明：行主序 2×3：[M11 M12; M21 M22] + 平移。与 WPF 的 Matrix 字段同名， 方便照着文档写：X' = X*M11 + Y*M21 + OffsetX，Y' = X*M12 + Y*M22 + OffsetY。
#### `GuiTransform::M11`（字段）

```cpp
Float32 M11 = 1.0f
```

X 方向对 X 的系数。

#### `GuiTransform::M12`（字段）

```cpp
Float32 M12 = 0.0f
```

X 方向对 Y 的系数。

#### `GuiTransform::M21`（字段）

```cpp
Float32 M21 = 0.0f
```

Y 方向对 X 的系数。

#### `GuiTransform::M22`（字段）

```cpp
Float32 M22 = 1.0f
```

Y 方向对 Y 的系数。

#### `GuiTransform::OffsetX`（字段）

```cpp
Float32 OffsetX = 0.0f
```

X 平移。

#### `GuiTransform::OffsetY`（字段）

```cpp
Float32 OffsetY = 0.0f
```

Y 平移。

#### `GuiTransform::Identity`（方法）

```cpp
static GuiTransform Identity() noexcept
```

单位变换。

#### `GuiTransform::Translate`（方法）

```cpp
static GuiTransform Translate(Float32 x, Float32 y) noexcept
```

平移。

- 参数 `x`：X 位移。
- 参数 `y`：Y 位移。
- 返回：变换。
#### `GuiTransform::Scale`（方法）

```cpp
static GuiTransform Scale(Float32 x, Float32 y) noexcept
```

缩放。

- 参数 `x`：X 倍率。
- 参数 `y`：Y 倍率。
- 返回：变换。
#### `GuiTransform::Rotate`（方法）

```cpp
static GuiTransform Rotate(Float32 degrees) noexcept
```

绕原点旋转（角度制，正值为屏幕坐标下的顺时针）。

- 参数 `degrees`：角度。
- 返回：变换。
#### `GuiTransform::RotateAt`（方法）

```cpp
static GuiTransform RotateAt(Float32 degrees, Float32 centerX, Float32 centerY) noexcept
```

绕指定点旋转。

- 参数 `degrees`：角度。
- 参数 `centerX`：中心 X。
- 参数 `centerY`：中心 Y。
- 返回：变换。
#### `GuiTransform::IsIdentity`（方法）

```cpp
bool IsIdentity() const noexcept
```

是否为单位变换。

#### `GuiTransform::IsAxisAligned`（方法）

```cpp
bool IsAxisAligned() const noexcept
```

是否含旋转/斜切（此时轴对齐原语必须降级为多边形）。

#### `GuiTransform::Then`（方法）

```cpp
GuiTransform Then(const GuiTransform& other) const noexcept
```

组合：先应用 other，再应用自身。

- 参数 `other`：先应用的变换。
- 返回：组合后的变换。
#### `GuiTransform::Apply`（方法）

```cpp
void Apply(Float32 x, Float32 y, Float32& outX, Float32& outY) const noexcept
```

变换一个点。

- 参数 `x`：输入 X。
- 参数 `y`：输入 Y。
- 参数 `outX`：输出 X。
- 参数 `outY`：输出 Y。
#### `GuiTransform::ApplyToRect`（方法）

```cpp
UiRect ApplyToRect(const UiRect& rect) const noexcept
```

变换矩形四个角并返回包围盒。

- 参数 `rect`：输入矩形。
- 返回：变换后的包围盒（外扩到整数像素）。
#### `GuiPointF`（类型）

```cpp
struct GuiPointF {
```

浮点路径点（形状在变换前用浮点，避免累积取整误差）。

#### `GuiPointF::X`（字段）

```cpp
Float32 X = 0.0f
```

字段 `X`：保存所属类型的状态。

#### `GuiPointF::Y`（字段）

```cpp
Float32 Y = 0.0f
```

字段 `Y`：保存所属类型的状态。

#### `GuiGeometry`（类型）

```cpp
class GuiGeometry {
```

几何算法集合。

#### `GuiGeometry::GuiGeometry`（方法）

```cpp
GuiGeometry()
```

构造 `GuiGeometry`：按参数初始化实例。

#### `GuiGeometry::SignedArea2`（方法）

```cpp
static Float32 SignedArea2(const GuiPointF* points, SizeType count) noexcept
```

多边形有向面积（正为顺时针，屏幕坐标下）。

- 参数 `points`：顶点。
- 参数 `count`：顶点数。
- 返回：面积的二倍。
#### `GuiGeometry::EllipsePoints`（方法）

```cpp
static void EllipsePoints(const UiRect& rect, Int32 segments, Collections::List<GuiPointF>& output)
```

生成椭圆近似多边形。

- 参数 `rect`：包围矩形。
- 参数 `segments`：段数（建议 16..64）。
- 参数 `output`：输出顶点（追加写入）。
#### `GuiGeometry::RoundedRectPoints`（方法）

```cpp
static void RoundedRectPoints(const UiRect& rect, Int32 radius, Int32 quarterSegments, Collections::List<GuiPointF>& output)
```

圆角矩形的多边形近似（每角 quarterSegments 段）。

- 参数 `rect`：矩形。
- 参数 `radius`：圆角半径。
- 参数 `quarterSegments`：每个圆角的段数。
- 参数 `output`：输出顶点。
#### `GuiGeometry::QuadraticTo`（方法）

```cpp
static void QuadraticTo(const GuiPointF& p0, const GuiPointF& control, const GuiPointF& p1, Int32 segments, Collections::List<GuiPointF>& output)
```

二次贝塞尔展平为折线。

- 参数 `p0`：起点。
- 参数 `control`：控制点。
- 参数 `p1`：终点。
- 参数 `segments`：段数。
- 参数 `output`：输出顶点（不含起点，含终点）。
#### `GuiGeometry::CubicTo`（方法）

```cpp
static void CubicTo(const GuiPointF& p0, const GuiPointF& c0, const GuiPointF& c1, const GuiPointF& p1, Int32 segments, Collections::List<GuiPointF>& output)
```

三次贝塞尔展平为折线。

- 参数 `p0`：起点。
- 参数 `c0`：控制 1。
- 参数 `c1`：控制 2。
- 参数 `p1`：终点。
- 参数 `segments`：段数。
- 参数 `output`：输出顶点（不含起点，含终点）。
#### `GuiGeometry::Triangulate`（方法）

```cpp
static SizeType Triangulate(const GuiPointF* points, SizeType count, Collections::List<GuiPointF>& output)
```

耳切法三角化简单多边形（支持凹多边形，逆/顺时针皆可）。

- 参数 `points`：顶点。
- 参数 `count`：顶点数。
- 参数 `output`：输出三角形顶点（3 个一组，追加写入）。
- 返回：三角形个数。
- 说明：不做自交多边形的正确性保证（WPF 的 Path 也不保证）；顶点数超过 256 时 直接放弃返回 0，避免 UI 线程上出现 O(n²) 的坏输入。
#### `GuiGeometry::PointInTriangle`（方法）

```cpp
static bool PointInTriangle(const GuiPointF& point, const GuiPointF& a, const GuiPointF& b, const GuiPointF& c) noexcept
```

点是否在三角形内（含边界，重心坐标法）。

## ASL/Gui/GuiHardware.h

#### `GuiHardwareBackend`（类型）

```cpp
class GuiHardwareBackend final : public IGuiRenderBackend {
```

把 Gui 绘制原语录进 GPU UI 绘制上下文的后端。

#### `GuiHardwareBackend::TextureResolver`（别名）

```cpp
using TextureResolver = std::function<Graphics::ITexture*(const UInt32*, Int32, Int32)>
```

构造后端。

- 参数 `context`：绘制上下文（生命周期必须长于本次 Render）。
- 参数 `atlas`：系统字体图集；为空时使用 UiRenderer 的默认图集。
#### `GuiHardwareBackend::GuiHardwareBackend`（方法）

```cpp
GuiHardwareBackend(Graphics::Ui::UiDrawContext& context, GuiGlyphAtlas* atlas = nullptr) : target(context) , glyphAtlas(atlas)
```

构造 `GuiHardwareBackend`：按参数初始化实例。

- 参数 `context`：输入参数 `context`。
- 参数 `atlas`：输入参数 `atlas`。
#### `GuiHardwareBackend::AtlasBinding`（类型）

```cpp
struct AtlasBinding {
```

一条「图集 + 已上传纹理」记录。

#### `GuiHardwareBackend::AtlasBinding::Atlas`（字段）

```cpp
GuiGlyphAtlas* Atlas = nullptr
```

字段 `Atlas`：保存所属类型的状态。

#### `GuiHardwareBackend::AtlasBinding::Texture`（字段）

```cpp
Graphics::ITexture* Texture = nullptr
```

字段 `Texture`：保存所属类型的状态。

#### `GuiHardwareBackend::SetAtlasBindings`（方法）

```cpp
void SetAtlasBindings(std::vector<AtlasBinding> bindings)
```

登记按倍率区分的多张图集。

- 参数 `bindings`：图集绑定列表（生命周期由宿主保证）。
- 说明：GPU 路径此前只有一张 1x 图集，FontScale > 1 时只能把字形四边形放大， 等于纹理拉伸。这里允许按倍率切换图集：绘制前选一张不小于目标倍率的图集， 通过 UiDrawContext::SetTexture 分批，渲染器会按命令切换纹理。
#### `GuiHardwareBackend::SelectAtlas`（方法）

```cpp
GuiGlyphAtlas* SelectAtlas(Int32 scale) const
```

按目标倍率挑选图集（优先精确匹配，其次最小的更大倍率）。

- 参数 `scale`：目标倍率（≥1）。
- 返回：选中的图集；没有可用图集时返回默认图集。
#### `GuiHardwareBackend::TextureOf`（方法）

```cpp
Graphics::ITexture* TextureOf(const GuiGlyphAtlas* atlas) const
```

取某张图集对应的 GPU 纹理（未登记时返回空）。

- 参数 `atlas`：图集。
- 返回：纹理指针。
#### `GuiHardwareBackend::SetTextureResolver`（方法）

```cpp
void SetTextureResolver(TextureResolver resolver)
```

设置图像纹理解析器；不设置时图像退化为纯色矩形。

- 参数 `resolver`：解析回调。
#### `GuiHardwareBackend::PushClip`（方法）

```cpp
void PushClip(const UiRect& rect) override
```

函数 `PushClip`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `GuiHardwareBackend::PopClip`（方法）

```cpp
void PopClip() override
```

函数 `PopClip`：按参数完成对应操作。

- 返回：操作结果。
#### `GuiHardwareBackend::FillRectangle`（方法）

```cpp
void FillRectangle(const UiRect& rect, const Drawing::Color& color) override
```

函数 `FillRectangle`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `GuiHardwareBackend::DrawRectangleOutline`（方法）

```cpp
void DrawRectangleOutline(const UiRect& rect, const Drawing::Color& color) override
```

函数 `DrawRectangleOutline`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillHorizontalLine`（方法）

```cpp
void FillHorizontalLine(Int32 x, Int32 y, Int32 width, const Drawing::Color& color) override
```

函数 `FillHorizontalLine`：按参数完成对应操作。

- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 参数 `width`：输入参数 `width`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `GuiHardwareBackend::DrawText`（方法）

```cpp
Int32 DrawText(const StringView& text, Int32 x, Int32 y, const Drawing::Color& color, Int32 scale) override
```

函数 `DrawText`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 参数 `color`：输入参数 `color`。
- 参数 `scale`：输入参数 `scale`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillRoundedRectangle`（方法）

```cpp
void FillRoundedRectangle(const UiRect& rect, const Drawing::Color& color, Int32 radius) override
```

函数 `FillRoundedRectangle`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillRoundedVerticalGradient`（方法）

```cpp
void FillRoundedVerticalGradient(const UiRect& rect, const Drawing::Color& top, const Drawing::Color& bottom, Int32 radius) override
```

函数 `FillRoundedVerticalGradient`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `top`：输入参数 `top`。
- 参数 `bottom`：输入参数 `bottom`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `GuiHardwareBackend::DrawRoundedRectangleOutline`（方法）

```cpp
void DrawRoundedRectangleOutline(const UiRect& rect, const Drawing::Color& color, Int32 radius, Int32 thickness) override
```

函数 `DrawRoundedRectangleOutline`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `thickness`：输入参数 `thickness`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillSoftShadow`（方法）

```cpp
void FillSoftShadow(const UiRect& rect, const Drawing::Color& color, Int32 radius, Int32 offsetX, Int32 offsetY, Int32 layers) override
```

函数 `FillSoftShadow`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `offsetX`：输入参数 `offsetX`。
- 参数 `offsetY`：输入参数 `offsetY`。
- 参数 `layers`：输入参数 `layers`。
- 返回：操作结果。
#### `GuiHardwareBackend::DrawLine`（方法）

```cpp
void DrawLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1, const Drawing::Color& color) override
```

函数 `DrawLine`：按参数完成对应操作。

- 参数 `x0`：输入参数 `x0`。
- 参数 `y0`：输入参数 `y0`。
- 参数 `x1`：输入参数 `x1`。
- 参数 `y1`：输入参数 `y1`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillEllipse`（方法）

```cpp
void FillEllipse(const UiRect& rect, const Drawing::Color& color) override
```

函数 `FillEllipse`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillVerticalGradient`（方法）

```cpp
void FillVerticalGradient(const UiRect& rect, const Drawing::Color& top, const Drawing::Color& bottom) override
```

函数 `FillVerticalGradient`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `top`：输入参数 `top`。
- 参数 `bottom`：输入参数 `bottom`。
- 返回：操作结果。
#### `GuiHardwareBackend::FillPolygon`（方法）

```cpp
void FillPolygon(const UiPoint* points, SizeType count, const Drawing::Color& color) override
```

函数 `FillPolygon`：按参数完成对应操作。

- 参数 `points`：输入参数 `points`。
- 参数 `count`：输入参数 `count`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `GuiHardwareBackend::DrawImage`（方法）

```cpp
void DrawImage(const UiRect& rect, const UInt32* pixels, Int32 width, Int32 height, const Drawing::Color& tint) override
```

函数 `DrawImage`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `pixels`：输入参数 `pixels`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `tint`：输入参数 `tint`。
- 返回：操作结果。
#### `GuiHardwareSurface`（类型）

```cpp
class GuiHardwareSurface {
```

GUI 硬件宿主：用一个 IGraphicsDevice 把软件控件树画到给定渲染目标。

- 说明：设备与渲染目标由调用方持有（可以是 D3D11/D3D12/9 后端，也可离屏）， 本类只负责建立 GPU 后端、上传字体图集并提交 UiDrawContext。
#### `GuiHardwareSurface::GuiHardwareSurface`（方法）

```cpp
GuiHardwareSurface(Graphics::IGraphicsDevice* device, Int32 width, Int32 height) : gpuDevice(device) , renderer(device) , viewWidth(width > 0 ? static_cast<Float32>(width) : 1.0f) , viewHeight(height > 0 ? static_cast<Float32>(height) : 1.0f)
```

构造宿主。

- 参数 `device`：图形设备（生命周期必须长于本对象）。
- 参数 `width`：绘制宽度。
- 参数 `height`：绘制高度。
#### `GuiHardwareSurface::SetViewSize`（方法）

```cpp
void SetViewSize(Int32 width, Int32 height) noexcept
```

更新绘制区域尺寸（窗口大小变化时调用）。

- 参数 `width`：新宽。
- 参数 `height`：新高。
#### `GuiHardwareSurface::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

渲染器是否可用。

#### `GuiHardwareSurface::Error`（方法）

```cpp
const String& Error() const noexcept
```

错误信息。

#### `GuiHardwareSurface::SetGlyphAtlas`（方法）

```cpp
bool SetGlyphAtlas(GuiGlyphAtlas& atlas)
```

上传系统字体图集并替换默认字形纹理。

- 参数 `atlas`：字形图集（生命周期必须长于本对象）。
- 返回：成功返回 true。
#### `GuiHardwareSurface::SetSystemFont`（方法）

```cpp
bool SetSystemFont(const IGuiFontFace* face, Int32 maxScale = 2)
```

按 1..maxScale 预先构建多张字形图集并上传。

- 参数 `face`：逻辑字体（图集会按倍率派生放大变体）。
- 参数 `maxScale`：最大倍率（≥1；建议 2–3）。
- 返回：至少一张图集上传成功返回 true。
- 说明：每张图集 16×16 格 × 80px，约 6.5 MB 显存；倍率越多显存与上传时间越高。 日常界面 1x/2x 足够，标题用 3x 已能覆盖 FontScale=3。
#### `GuiHardwareSurface::AtlasForScale`（方法）

```cpp
GuiGlyphAtlas* AtlasForScale(Int32 scale) const noexcept
```

取指定倍率的图集（优先精确，其次更大的倍率）。

- 参数 `scale`：倍率（≥1）。
- 返回：图集指针；未构建时返回默认图集。
#### `GuiHardwareSurface::AtlasCount`（方法）

```cpp
SizeType AtlasCount() const noexcept
```

已构建的图集数量。

#### `GuiHardwareSurface::Render`（方法）

```cpp
bool Render(UiSurface& surface, Graphics::ITexture* target, const Graphics::Color& clearColor = Graphics::Color::FromArgb(0xFF202020u))
```

把控件树渲染到渲染目标。

- 参数 `surface`：软件控件树所在的表面。
- 参数 `target`：GPU 渲染目标；空指针时直接返回 false。
- 参数 `clearColor`：清屏色。
- 返回：成功返回 true。
#### `GuiHardwareSurface::RenderToSwapChain`（方法）

```cpp
bool RenderToSwapChain(UiSurface& surface, Graphics::ISwapChain* swapChain, bool vsync = true)
```

渲染到交换链后台缓冲并呈现。

- 参数 `surface`：表面。
- 参数 `swapChain`：交换链。
- 参数 `vsync`：是否垂直同步。
- 返回：成功返回 true。
#### `GuiHardwareSurface::ClearImageCache`（方法）

```cpp
void ClearImageCache() noexcept
```

清空图像纹理缓存（源像素内容变化后调用）。

#### `GuiHardwareSurface::ImageTextureCount`（方法）

```cpp
SizeType ImageTextureCount() const noexcept
```

当前缓存的图像纹理数量。

## ASL/Gui/GuiHardwareWindow.h

#### `GuiHardwareWindow`（类型）

```cpp
class GuiHardwareWindow {
```

硬件加速的 GUI 窗口：内部用 GuiHardwareSurface 把控件树画到交换链。

#### `GuiHardwareWindow::GuiHardwareWindow`（方法）

```cpp
GuiHardwareWindow(Int32 width, Int32 height, const String& title, bool hidden = false) : surface(width, height) , damage(width, height) , viewWidth(width > 0 ? width : 1) , viewHeight(height > 0 ? height : 1)
```

创建窗口与渲染资源。

- 参数 `width`：客户区宽。
- 参数 `height`：客户区高。
- 参数 `title`：标题（仅取 ASCII 字节）。
- 参数 `hidden`：true 时创建后不显示（自动化测试用）。
#### `GuiHardwareWindow::~GuiHardwareWindow`（方法）

```cpp
~GuiHardwareWindow()
```

销毁渲染资源与窗口。

#### `GuiHardwareWindow::GuiHardwareWindow`（方法）

```cpp
GuiHardwareWindow(const GuiHardwareWindow&)
```

构造 `GuiHardwareWindow`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const GuiHardwareWindow&`。
#### `GuiHardwareWindow::operator`（方法）

```cpp
GuiHardwareWindow& operator=(const GuiHardwareWindow&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const GuiHardwareWindow&`。
- 返回：操作结果。
#### `GuiHardwareWindow::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

窗口与渲染资源是否可用。

#### `GuiHardwareWindow::Error`（方法）

```cpp
const String& Error() const noexcept
```

失败原因。

#### `GuiHardwareWindow::Surface`（方法）

```cpp
UiSurface& Surface() noexcept
```

控件树所在的表面（可直接 SetRoot / SetFontFace）。

#### `GuiHardwareWindow::Device`（方法）

```cpp
Graphics::IGraphicsDevice* Device() const noexcept
```

设备。

#### `GuiHardwareWindow::SetFontFace`（方法）

```cpp
void SetFontFace(const IGuiFontFace* face) noexcept
```

设置着色字体（可选；不设置则用内嵌点阵）。

- 参数 `face`：字体源，生命周期须长于窗口。
#### `GuiHardwareWindow::SetGlyphAtlas`（方法）

```cpp
bool SetGlyphAtlas(GuiGlyphAtlas& atlas)
```

上传系统字体图集（可选；用于 GPU 文本）。

- 参数 `atlas`：图集；须先 WarmUp 会用到的字符。
- 返回：成功返回 true。
#### `GuiHardwareWindow::SetContent`（方法）

```cpp
void SetContent(UiElement* root)
```

设置内容并接管所有权。

- 参数 `root`：根元素。
#### `GuiHardwareWindow::Invalidate`（方法）

```cpp
void Invalidate(const UiRect& rect)
```

标记一块区域需要重绘。

- 参数 `rect`：失效区域（表面坐标）。
#### `GuiHardwareWindow::InvalidateAll`（方法）

```cpp
void InvalidateAll()
```

标记整帧需要重绘。

#### `GuiHardwareWindow::Run`（方法）

```cpp
int Run()
```

进入消息循环（阻塞到窗口关闭）。

- 返回：退出码。
#### `GuiHardwareWindow::PumpOnce`（方法）

```cpp
bool PumpOnce()
```

处理一轮消息并渲染（供已有主循环集成）。

- 返回：窗口仍打开返回 true。
#### `GuiHardwareWindow::RenderFrame`（方法）

```cpp
void RenderFrame(bool force = false)
```

渲染一帧；没有失效区域时直接跳过。

- 参数 `force`：忽略脏标记强制重绘。
#### `GuiHardwareWindow::HasPendingDamage`（方法）

```cpp
bool HasPendingDamage() const noexcept
```

是否有待重绘区域。

#### `GuiHardwareWindow::PendingDamageCount`（方法）

```cpp
SizeType PendingDamageCount() const noexcept
```

待重绘矩形数量。

#### `GuiHardwareWindow`（类型）

```cpp
class GuiHardwareWindow {
```

非 Windows 平台的空实现：构造即失败，保证包含本头的代码可编译。

#### `GuiHardwareWindow::GuiHardwareWindow`（方法）

```cpp
GuiHardwareWindow(Int32, Int32, const String&, bool = false)
```

构造 `GuiHardwareWindow`：按参数初始化实例。

- 参数 `Int32`：输入参数 `Int32`。
- 参数 `arg3`：输入参数 `const String&`。
- 参数 `bool`：输入参数 `bool`。
#### `GuiHardwareWindow::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

恒为 false。

#### `GuiHardwareWindow::Error`（方法）

```cpp
const String& Error() const noexcept
```

固定错误文本。

#### `GuiHardwareWindow::Run`（方法）

```cpp
int Run()
```

恒为 1。

#### `GuiHardwareWindow::PumpOnce`（方法）

```cpp
bool PumpOnce()
```

恒为 false。

## ASL/Gui/GuiInputControls.h

#### `PasswordBox`（类型）

```cpp
class PasswordBox final : public UiElement {
```

单行密码框。内部只保存真实字符，渲染时按 `PasswordChar` 逐个掩码； 编辑语义与 `TextBox` 一致（插入/退格/删除/Home/End/左右移动）， 但插入受 `MaxLength` 限制，且任何内容变化都会触发 `PasswordChanged`，光标移动不算变化。

- 说明：控件不主动索取焦点：由上层在命中/制表切换时调用 `SetFocus`。 失焦后不再接收按键（`OnKeyPressed` 返回 false，事件继续冒泡）。
#### `PasswordBox::Text`（字段）

```cpp
String Text
```

真实明文内容（渲染时被掩码，不会被显示）。

#### `PasswordBox::PasswordChar`（字段）

```cpp
char PasswordChar = '*'
```

掩码字符，默认 '*'；可改成 '•' 之外的任意 ASCII 单字节。

#### `PasswordBox::MaxLength`（字段）

```cpp
SizeType MaxLength
```

允许的最大字符数；0 表示不限制。仅在插入新字符时检查。

#### `PasswordBox::Placeholder`（字段）

```cpp
String Placeholder
```

空内容时显示的占位提示（Watermark）。

#### `PasswordBox::FromArgb`（方法）

```cpp
Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF9A9A9Au)
```

占位提示颜色。

#### `PasswordBox::HasFocus`（字段）

```cpp
bool HasFocus = false
```

是否持有键盘焦点；为 true 时才绘制光标并响应编辑键。

#### `PasswordBox::RevealLast`（字段）

```cpp
bool RevealLast = true
```

是否把最后一个字符显示为明文。仅在 `HasFocus` 为 true 时生效， 便于用户确认刚输入的末位而不暴露整串内容。

#### `PasswordBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

明文与掩码字符的颜色。

#### `PasswordBox::FromArgb`（方法）

```cpp
Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

获得焦点时使用的边框色；失焦后恢复为中性灰。

#### `PasswordBox::void`（方法）

```cpp
Delegate<void(PasswordBox&)> PasswordChanged
```

内容变化通知。只在插入/退格/删除真正改动 `Text` 后调用一次， 纯光标移动不触发；回调参数为该密码框自身。

#### `PasswordBox::PasswordBox`（方法）

```cpp
PasswordBox()
```

构造：给定 4/2 像素内边距，并预置白底与中性灰边框， 使空内容在没有父容器背景时也可见。

#### `PasswordBox::CaretIndex`（方法）

```cpp
SizeType CaretIndex() const noexcept
```

当前光标在明文中的插入位置（0 到 `Text.Length()` 之间）。

- 返回：以字符个数计的光标下标，可直接用于切片。
#### `PasswordBox::SetCaretIndex`（方法）

```cpp
void SetCaretIndex(SizeType index) noexcept
```

设置插入位置（越界钳制）。

- 参数 `index`：新光标下标。
#### `PasswordBox::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，并在点击时由 UiSurface 转移焦点。

- 返回：恒为 true。
#### `PasswordBox::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化时同步 `HasFocus` 与边框色（由 UiSurface 调用）。

- 参数 `focused`：是否获得焦点。
#### `PasswordBox::SetFocus`（方法）

```cpp
void SetFocus(bool focused)
```

切换焦点态并同步边框颜色：聚焦用 `FocusBorder`， 失焦用 0xFF707070 中性灰。不清空内容，也不移动光标。

- 参数 `focused`：true 表示获得焦点，false 表示失去焦点。
#### `PasswordBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取明文长度对应字宽与 60 像素的较大值再加内边距， 高度为单行字形高加内边距。可用空间不参与裁剪，交由父面板决定。

- 参数 `available`：父元素给出的可用空间，本控件不据此收缩。
- 返回：不含外边距的内容期望尺寸。
#### `PasswordBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘编辑。映射规则与 `TextBox` 完全一致： 左右移动一格、Home/End 跳到两端；退格删除光标前一字符并左移， 删除移除光标处字符（光标不动）；0x20..0x7E 的可打印字符插入到光标处。 达到 `MaxLength` 后插入被静默忽略，但按键仍算已消费。

- 参数 `args`：键位与可打印字符；箭头键时字符字段应为 '\0'。
- 返回：有焦点时恒为 true（本控件消费全部编辑键），无焦点时为 false。
#### `PasswordBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：先由基类铺背景与边框，再把明文逐字符替换成掩码后绘制。 当 `RevealLast` 且持焦点时末字符保留原文；持焦点时在光标下标处 画一条 1 像素宽、字形高的竖线（闪烁节奏由上层驱动）。

- 参数 `context`：渲染上下文，裁剪区域已由 RenderSelfAndChildren 压好。
#### `NumericUpDown`（类型）

```cpp
class NumericUpDown final : public UiElement {
```

整数数值框。右端带有上下两个步进按钮（各占高度一半）， 支持鼠标点击与键盘 Up/Down（±`Step`）、PageUp/PageDown（±10 倍步长）、 Home/End（直达下/上界）。所有写入都经 `Clamp` 限制在 [`Minimum`, `Maximum`] 内，值真正变化时才回调 `ValueChanged`。

- 说明：本控件不做焦点仲裁：键盘处理不检查 `HasFocus`，由上层（如 `UiSurface`）只把按键投递给焦点元素；`HasFocus` 仅用于视觉。
#### `NumericUpDown::Value`（字段）

```cpp
Int32 Value
```

当前值，恒位于 [Minimum, Maximum] 区间内。

#### `NumericUpDown::Minimum`（字段）

```cpp
Int32 Minimum
```

允许的下界（含）；区间反序时以本轮 Minimum 为准。

#### `NumericUpDown::Maximum`（字段）

```cpp
Int32 Maximum = 100
```

允许的上界（含）。

#### `NumericUpDown::Step`（字段）

```cpp
Int32 Step = 1
```

单次步进量，可为负值（此时 Up 实际递减）。

#### `NumericUpDown::ButtonWidth`（字段）

```cpp
Int32 ButtonWidth = 14
```

右端步进按钮列宽（像素）；<= 0 时不显示按钮，也不响应点击。

#### `NumericUpDown::HasFocus`（字段）

```cpp
bool HasFocus = false
```

是否持焦点；仅影响是否重绘焦点边框，不影响按键处理。

#### `NumericUpDown::Prefix`（字段）

```cpp
String Prefix
```

显示在数值前的前缀（不参与编辑与解析）。

#### `NumericUpDown::Suffix`（字段）

```cpp
String Suffix
```

显示在数值后的后缀（不参与编辑与解析）。

#### `NumericUpDown::IsWrapEnabled`（字段）

```cpp
bool IsWrapEnabled = false
```

到达端点后是否回绕到另一端（默认关闭，保持旧版钳制语义）。

#### `NumericUpDown::void`（方法）

```cpp
Delegate<void(NumericUpDown&)> ValueChanged
```

值变化通知。只有钳制后的结果与旧值不同才调用一次， 递增递减撞到边界后重复操作不会重复通知。

#### `NumericUpDown::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色（数值文本与步进三角共用）。

#### `NumericUpDown::FromArgb`（方法）

```cpp
Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

获得焦点时的边框色。

#### `NumericUpDown::NumericUpDown`（方法）

```cpp
NumericUpDown()
```

构造：预置 4/2 内边距、白底与中性灰边框， 并把初始 `Value`（默认 0）按当前区间钳制一次。

#### `NumericUpDown::Clamp`（方法）

```cpp
Int32 Clamp(Int32 value) const noexcept
```

把任意整数收进当前合法区间。区间反序（Minimum 大于 Maximum）时 直接返回 Minimum，保证结果确定而不是随机落在端点。

- 参数 `value`：待钳制的原始值，可远超出区间。
- 返回：位于 [Minimum, Maximum] 内的结果。
#### `NumericUpDown::SetValue`（方法）

```cpp
void SetValue(Int32 value)
```

写入新值：先钳制，再与旧值比较；相同则静默返回，不同才赋值并触发 `ValueChanged`。用于程序化赋值与全部交互路径。

- 参数 `value`：目标值，超出区间会被钳制而非拒绝。
#### `NumericUpDown::StepBy`（方法）

```cpp
void StepBy(Int32 steps)
```

按步数前进（正数递增、负数递减），等价于连续按键。

- 参数 `steps`：步数，内部按 64 位计算避免溢出。
#### `NumericUpDown::DisplayText`（方法）

```cpp
String DisplayText() const
```

显示文本（前缀 + 数值 + 后缀），编辑中返回编辑缓冲。

- 返回：用于绘制/测量的文本。
#### `NumericUpDown::SetFocus`（方法）

```cpp
void SetFocus(bool focused)
```

切换焦点态并同步边框颜色（聚焦用 FocusBorder，失焦用中性灰）。

- 参数 `focused`：true 表示获得焦点，false 表示失去焦点。
#### `NumericUpDown::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘编辑。

- 返回：恒为 true。
#### `NumericUpDown::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化时同步焦点态（由 UiSurface 调用）。

- 参数 `focused`：是否获得焦点。
#### `NumericUpDown::IsEditing`（方法）

```cpp
bool IsEditing() const noexcept
```

是否正在编辑文本缓冲。

- 返回：编辑中返回 true。
#### `NumericUpDown::EditingText`（方法）

```cpp
const String& EditingText() const noexcept
```

当前编辑缓冲（未编辑时为空串）。

- 返回：编辑文本。
#### `NumericUpDown::CommitEdit`（方法）

```cpp
bool CommitEdit()
```

提交编辑缓冲：解析整数、钳制后写入 Value 并触发通知。

- 返回：提交了有效文本返回 true。
#### `NumericUpDown::CancelEdit`（方法）

```cpp
void CancelEdit() noexcept
```

放弃编辑缓冲，不改变 Value。

#### `NumericUpDown::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：以 60 像素为文本区最小宽，加上右端按钮列与内边距； 高度为字形高加内边距，不足以容纳步进按钮时仍由 Arrange 阶段拉伸。

- 参数 `available`：父元素给出的可用空间，本控件不据此收缩。
- 返回：不含外边距的内容期望尺寸。
#### `NumericUpDown::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：仅接受落在自身矩形内的左键。命中上半按钮加 `Step`， 命中下半按钮减 `Step`，点中文本区只吞掉事件不改值； 越界坐标不处理，交还基类回调。

- 参数 `args`：表面坐标与按键；坐标按 finalRect 判定，不做越界钳制。
- 返回：坐标命中且为左键时 true，否则转发基类结果。
#### `NumericUpDown::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘步进：Up/Down 各走一个 Step，PageUp/PageDown 走 10 个 Step， Home/End 直接落到 Minimum/Maximum。delta 用 64 位计算后钳制， 因此大 Step 也不会溢出回绕。

- 参数 `args`：键位；其它键不消费并返回 false 以便冒泡。
- 返回：处理了上述六种键之一时 true。
#### `NumericUpDown::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：按 Step 递增/递减（编辑中先提交）。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `NumericUpDown::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类背景与边框之后，画左对齐的数值文本（裁剪在文本区内， 不会压到按钮列），再画右端分隔线与上下两个三级阶梯三角。 按钮列过窄或矩形过小时跳过对应装饰，不越出 finalRect。

- 参数 `context`：渲染上下文，坐标全部基于 finalRect 计算。
#### `UiToggleState`（类型）

```cpp
enum class UiToggleState : UInt8 {
```

开关按钮的三种选中态。

#### `Unchecked`（枚举值）

```cpp
Unchecked
```

未选中（默认）。

#### `Checked`（枚举值）

```cpp
Checked
```

已选中。

#### `Indeterminate`（枚举值）

```cpp
Indeterminate
```

不确定态，仅在 IsThreeState 时可进入。

#### `ToggleButton`（类型）

```cpp
class ToggleButton final : public UiElement {
```

开关按钮。两态时点击在 Unchecked/Checked 之间来回； 三态时按 Unchecked → Checked → Indeterminate → Unchecked 循环。 状态每次真正变化只触发与目标态对应的那一个回调。

- 说明：左侧固定 16 像素作为勾选区：Checked 画两笔对勾，Indeterminate 画一条横杠， Unchecked 留空。按下、悬停、选中各用不同底色，边框在选中时加深。
#### `ToggleButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ToggleButton::Text`（字段）

```cpp
String Text
```

按钮标签文本；为空时只显示左侧勾选区。

#### `ToggleButton::State`（字段）

```cpp
UiToggleState State = UiToggleState::Unchecked
```

当前状态；通过 `SetState` 写入以保证回调成对。

#### `ToggleButton::IsThreeState`（字段）

```cpp
bool IsThreeState = false
```

是否允许 Indeterminate 态参与点击循环；默认两态。

#### `ToggleButton::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

文本缩放倍数（大于等于 1 的整数）。

#### `ToggleButton::void`（方法）

```cpp
Delegate<void(ToggleButton&)> Checked
```

进入 Checked 时调用，参数为按钮自身；重复置同一状态不触发。

#### `ToggleButton::void`（方法）

```cpp
Delegate<void(ToggleButton&)> Unchecked
```

回到 Unchecked 时调用；初始构造不触发。

#### `ToggleButton::void`（方法）

```cpp
Delegate<void(ToggleButton&)> Indeterminate
```

进入 Indeterminate 时调用；两态模式下永远不会触发。

#### `ToggleButton::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色（标签与勾选标记共用）。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFE1E1E1u)
```

普通未选中态底色。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFD0EBFFu)
```

悬停底色（未选中时）。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFFB9D6F0u)
```

按下瞬间的底色，优先于选中/悬停色。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color CheckedBackground = Drawing::Color::FromArgb(0xFFCCE4F7u)
```

Checked 态底色。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color IndeterminateBackground = Drawing::Color::FromArgb(0xFFEDEDEDu)
```

Indeterminate 态底色。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color NormalBorder = Drawing::Color::FromArgb(0xFF707070u)
```

普通边框色。

#### `ToggleButton::FromArgb`（方法）

```cpp
Drawing::Color CheckedBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

Checked 态的加深边框色。

#### `ToggleButton::ToggleButton`（方法）

```cpp
ToggleButton()
```

构造：4/2 内边距 + 常态底色与边框，尺寸随内容自适应。

#### `ToggleButton::IsChecked`（方法）

```cpp
bool IsChecked() const noexcept
```

当前是否处于 Checked 态（Indeterminate 不算选中）。

- 返回：State 为 Checked 时 true。
#### `ToggleButton::SetState`（方法）

```cpp
void SetState(UiToggleState state)
```

设置状态：与当前相同则直接返回；变化后只调用目标态对应的那一个回调， 不额外补发“离开旧态”的通知。

- 参数 `state`：目标状态；即使 IsThreeState 为 false 也允许程序化置为 Indeterminate。
#### `ToggleButton::Toggle`（方法）

```cpp
void Toggle()
```

按当前模式推进一档：两态在 Unchecked/Checked 间翻转 （程序化置入的 Indeterminate 也视作未选中而进入 Checked）； 三态按 Unchecked → Checked → Indeterminate → Unchecked 循环。

#### `ToggleButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：16 像素勾选区 + 文本宽（按 FontScale 缩放）+ 内边距； 高度取勾选区与字形高的较大者再加内边距。

- 参数 `available`：父元素给出的可用空间，本控件不据此收缩。
- 返回：不含外边距的内容期望尺寸。
#### `ToggleButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

左键按下：记录按下态用于配色，立即调用 `Toggle` 切换一档。

- 参数 `args`：事件参数；非左键转发基类（不改变状态）。
- 返回：左键时 true，表示事件已消费。
#### `ToggleButton::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

左键释放：清除按下态（切换发生在按下时，释放不再改变状态）。

- 参数 `args`：事件参数。
- 返回：按下过时 true。
#### `ToggleButton::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：按是否位于矩形内更新悬停态，用于切换底色。

- 参数 `args`：事件参数，坐标为表面绝对坐标。
- 返回：转发基类结果（保证外部订阅的移动回调仍被调用）。
#### `ToggleButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类背景/边框后，按 按下 > 选中 > 悬停 > 常态 的优先级 铺内层底色，选中时加深边框，最后在左侧勾选区画对勾或横杠。

- 参数 `context`：渲染上下文，坐标基于 finalRect。
#### `RepeatButton`（类型）

```cpp
class RepeatButton final : public UiElement {
```

连发按钮：按下瞬间触发一次 `Click`，此后由调用方每帧调用 `Advance` 推进虚拟时间；累计时间越过 `InitialDelayMs` 后， 每 `RepeatIntervalMs` 再触发一次，直到释放或 `Reset`。

- 说明：控件内不设时钟、不占线程，时间完全由 `Advance` 的入参驱动， 因此行为在测试中完全确定。计数口径：按下时的首次触发发生在 `OnMousePressed` 内，并通过紧随其后的第一次 `Advance` 返回值补报， 所以“各次 Advance 返回值之和”等于 `GetClickCount()`（释放后不再增长）。
#### `RepeatButton::Text`（字段）

```cpp
String Text
```

按钮文本。

#### `RepeatButton::InitialDelayMs`（字段）

```cpp
Int32 InitialDelayMs = 400
```

按下到第一次重复之间的等待毫秒数；<= 0 视为无等待。

#### `RepeatButton::RepeatIntervalMs`（字段）

```cpp
Int32 RepeatIntervalMs = 80
```

首次重复之后每次触发的间隔毫秒数；<= 0 按 1 毫秒处理以避免死循环。

#### `RepeatButton::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色（居中文本）。

#### `RepeatButton::FromArgb`（方法）

```cpp
Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFE1E1E1u)
```

常态背景。

#### `RepeatButton::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFD0EBFFu)
```

悬停背景。

#### `RepeatButton::FromArgb`（方法）

```cpp
Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFFB9D6F0u)
```

按下背景。

#### `RepeatButton::FromArgb`（方法）

```cpp
Drawing::Color ButtonBorder = Drawing::Color::FromArgb(0xFF707070u)
```

边框色。

#### `RepeatButton::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放倍数（大于等于 1 的整数）。

#### `RepeatButton::void`（方法）

```cpp
Delegate<void(RepeatButton&)> Click
```

每次触发（含按下那一次）都会调用的通知，参数为按钮自身。

#### `RepeatButton::RepeatButton`（方法）

```cpp
RepeatButton()
```

构造：16 像素左右留白、常态底色与边框，文本居中绘制。

#### `RepeatButton::GetClickCount`（方法）

```cpp
UInt32 GetClickCount() const noexcept
```

累计触发次数（含按下那一次），只增不减，由 `Reset` 清零。

- 返回：从构造或上次 Reset 起的触发总次数。
#### `RepeatButton::IsPressing`（方法）

```cpp
bool IsPressing() const noexcept
```

当前是否处于按下（连发进行中）状态。

- 返回：按下且尚未释放/Reset 时 true。
#### `RepeatButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

左键按下：进入按下态、清零计时、`ClickCount` 加一并立即回调一次。 首次触发同时记为“待上报”，由下一次 `Advance` 纳入返回值。

- 参数 `args`：事件参数；仅左键触发，其它键转发基类。
- 返回：左键时 true（即使没有订阅回调也消费事件）。
#### `RepeatButton::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

左键释放：停止连发、丢弃残余计时与未上报计数。 释放本身不再触发点击（点击只在按下与重复时发生）。

- 参数 `args`：事件参数。
- 返回：此前处于按下态时 true，否则转发基类结果。
#### `RepeatButton::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：更新悬停底色；按下期间保持按下色不变。

- 参数 `args`：事件参数，坐标为表面绝对坐标。
- 返回：转发基类结果，外部订阅的移动回调照常执行。
#### `RepeatButton::Advance`（方法）

```cpp
Int32 Advance(Int32 elapsedMs)
```

推进虚拟时间并返回本次新增的触发次数（含按下首次触发的补报）。 未按下时立即返回 0 且不累计时间；入参不为正时只做补报不做重复触发。 第一次重复发生在累计时间达到 `InitialDelayMs` 时，之后按 `RepeatIntervalMs` 等间隔推进，跨越多个间隔会一次返回多次。

- 参数 `elapsedMs`：距上一帧的毫秒数；负数与 0 都不会产生重复触发。
- 返回：本次新增触发次数，同时已累加到 `GetClickCount()`。
#### `RepeatButton::Reset`（方法）

```cpp
void Reset()
```

强制结束连发：清空按下态、计时与未上报计数，并把底色复位为常态。 用于指针离开窗口等无法收到释放事件的场景。

#### `RepeatButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本宽（按 FontScale）加内边距与 16 像素横向留白， 高度为字形高加内边距与 8 像素纵向留白，与普通按钮的松紧一致。

- 参数 `available`：父元素给出的可用空间，本控件不据此收缩。
- 返回：不含外边距的内容期望尺寸。
#### `RepeatButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类背景与边框之后画居中文本，文本过长时被 finalRect 裁剪， 不会溢出到相邻控件。

- 参数 `context`：渲染上下文，坐标基于 finalRect。
#### `IsLeapYear`（方法）

```cpp
inline bool IsLeapYear(Int32 year) noexcept
```

是否闰年。

- 参数 `year`：年份。
- 返回：闰年返回 true。
#### `DaysInMonth`（方法）

```cpp
inline Int32 DaysInMonth(Int32 year, Int32 month) noexcept
```

某年某月的天数（月份越界时按 31）。

- 参数 `year`：年份。
- 参数 `month`：月份 1..12。
- 返回：天数。
#### `WeekdayOf`（方法）

```cpp
inline Int32 WeekdayOf(Int32 year, Int32 month, Int32 day) noexcept
```

星期几（0 = 周日，6 = 周六）。

- 参数 `year`：年份。
- 参数 `month`：月份 1..12。
- 参数 `day`：日 1..31。
- 返回：0..6。
#### `DaysFromCivil`（方法）

```cpp
inline Int64 DaysFromCivil(Int32 year, UInt32 month, UInt32 day) noexcept
```

公历日期 → 自 1970-01-01 起的天数（Howard Hinnant 算法）。

- 参数 `year`：年。
- 参数 `month`：月。
- 参数 `day`：日。
- 返回：天数（可为负）。
#### `FormatNumber`（方法）

```cpp
inline String FormatNumber(Int32 value, Int32 digits)
```

两位补零的整数文本。

- 参数 `value`：非负整数。
- 参数 `digits`：位数（≤9）。
- 返回：固定宽度的数字字符串。
#### `Calendar`（类型）

```cpp
class Calendar final : public UiElement {
```

月历：月份标题、前后月按钮与 6×7 日期网格。

- 说明：日期算法是纯整数的公历换算，不读取系统时间；选中日期可以超出当前 显示月份，`SetSelectedDate` 会同步翻页。鼠标点击日期或导航按钮， 键盘方向键逐日、PageUp/PageDown 翻月、Home/End 到当月首尾。
#### `Calendar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Calendar::Year`（字段）

```cpp
Int32 Year = 2024
```

当前显示年份（1..9999）。

#### `Calendar::Month`（字段）

```cpp
Int32 Month = 1
```

当前显示月份（1..12）。

#### `Calendar::SelectedYear`（字段）

```cpp
Int32 SelectedYear = 2024
```

选中日期的年份。

#### `Calendar::SelectedMonth`（字段）

```cpp
Int32 SelectedMonth = 1
```

选中日期的月份。

#### `Calendar::SelectedDay`（字段）

```cpp
Int32 SelectedDay = 1
```

选中日期的日。

#### `Calendar::HasSelection`（字段）

```cpp
bool HasSelection = true
```

是否有选中日期。

#### `Calendar::AllowRangeSelection`（字段）

```cpp
bool AllowRangeSelection = false
```

是否允许 Shift+点击选择连续日期区间。

#### `Calendar::HasRange`（字段）

```cpp
bool HasRange = false
```

是否存在选中区间。

#### `Calendar::RangeStartYear`（字段）

```cpp
Int32 RangeStartYear
```

区间起始年份。

#### `Calendar::RangeStartMonth`（字段）

```cpp
Int32 RangeStartMonth
```

区间起始月份。

#### `Calendar::RangeStartDay`（字段）

```cpp
Int32 RangeStartDay
```

区间起始日。

#### `Calendar::RangeEndYear`（字段）

```cpp
Int32 RangeEndYear
```

区间结束年份。

#### `Calendar::RangeEndMonth`（字段）

```cpp
Int32 RangeEndMonth
```

区间结束月份。

#### `Calendar::RangeEndDay`（字段）

```cpp
Int32 RangeEndDay
```

区间结束日。

#### `Calendar::FromArgb`（方法）

```cpp
Drawing::Color RangeBackground = Drawing::Color::FromArgb(0xFFD6E4F7u)
```

区间内日期的底色。

#### `Calendar::CellWidth`（字段）

```cpp
Int32 CellWidth = 24
```

单元格宽度。

#### `Calendar::CellHeight`（字段）

```cpp
Int32 CellHeight = 20
```

单元格高度。

#### `Calendar::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 22
```

标题栏高度。

#### `Calendar::WeekdayHeight`（字段）

```cpp
Int32 WeekdayHeight = 14
```

星期行高度。

#### `Calendar::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

日期与标题文字色。

#### `Calendar::FromArgb`（方法）

```cpp
Drawing::Color Accent = Drawing::Color::FromArgb(0xFF0078D7u)
```

选中日期底色。

#### `Calendar::SelectedForeground`（字段）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::White
```

选中日期文字色。

#### `Calendar::FromArgb`（方法）

```cpp
Drawing::Color SecondaryForeground = Drawing::Color::FromArgb(0xFF5A5A5Au)
```

星期与月份标题文字色。

#### `Calendar::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFE8F0FEu)
```

悬停日期底色。

#### `Calendar::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

标题栏底色。

#### `Calendar::void`（方法）

```cpp
Delegate<void(Calendar&)> SelectedDateChanged
```

选中日期变化通知。

#### `Calendar::Calendar`（方法）

```cpp
Calendar()
```

构造：白底、灰边框与鼠标悬停状态复位。

#### `Calendar::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与方向键选日。

- 返回：恒为 true。
#### `Calendar::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（选中日期底色）。

- 参数 `color`：强调色。
#### `Calendar::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（日历底色）。

- 参数 `surface`：表面色。
- 参数 `border`：边框色。
- 参数 `hover`：悬停色。
#### `Calendar::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：前景色。
#### `Calendar::SetDisplayedMonth`（方法）

```cpp
void SetDisplayedMonth(Int32 year, Int32 month)
```

切换显示月份（不改变选中日期）。

- 参数 `year`：年份，钳制到 1..9999。
- 参数 `month`：月份，钳制到 1..12。
#### `Calendar::SetSelectedDate`（方法）

```cpp
void SetSelectedDate(Int32 year, Int32 month, Int32 day)
```

设置选中日期（日越界按当月天数钳制），并同步显示月份。

- 参数 `year`：年份。
- 参数 `month`：月份。
- 参数 `day`：日。
#### `Calendar::SetSelectedRange`（方法）

```cpp
void SetSelectedRange(Int32 startYear, Int32 startMonth, Int32 startDay, Int32 endYear, Int32 endMonth, Int32 endDay)
```

设置连续日期区间（自动排序，选中较晚的一天并显示其月份）。

- 参数 `startYear`：起点年。
- 参数 `startMonth`：起点月。
- 参数 `startDay`：起点日。
- 参数 `endYear`：终点年。
- 参数 `endMonth`：终点月。
- 参数 `endDay`：终点日。
#### `Calendar::ClearRange`（方法）

```cpp
void ClearRange()
```

清除区间（保留单日选中）。

#### `Calendar::IsDayInRange`（方法）

```cpp
bool IsDayInRange(Int32 day) const noexcept
```

当前显示月份中的某天是否落在选中区间内。

- 参数 `day`：日 1..当月天数。
- 返回：在区间内返回 true。
#### `Calendar::ClearSelection`（方法）

```cpp
void ClearSelection() noexcept
```

清除选中日期（不改变显示月份）。

#### `Calendar::SelectedDateText`（方法）

```cpp
String SelectedDateText() const
```

选中日期文本（YYYY-MM-DD）；无选中时为空串。

- 返回：格式化日期。
#### `Calendar::MonthTitle`（方法）

```cpp
String MonthTitle() const
```

显示月份标题（YYYY-MM）。

- 返回：标题文本。
#### `Calendar::DaysInDisplayedMonth`（方法）

```cpp
Int32 DaysInDisplayedMonth() const noexcept
```

显示月份的天数。

- 返回：28..31。
#### `Calendar::GetDayRect`（方法）

```cpp
UiRect GetDayRect(Int32 day) const noexcept
```

某一天的单元格矩形（表面坐标）；越界返回空矩形。

- 参数 `day`：日 1..当月天数。
- 返回：单元格矩形。
#### `Calendar::GetNavigationRect`（方法）

```cpp
UiRect GetNavigationRect(bool next) const noexcept
```

前一月 / 后一月导航按钮矩形。

- 参数 `next`：true 取后一月按钮。
- 返回：按钮矩形。
#### `Calendar::AddMonths`（方法）

```cpp
void AddMonths(Int32 delta)
```

翻到前/后 N 个月。

- 参数 `delta`：月份增量。
#### `Calendar::MoveSelectionDays`（方法）

```cpp
void MoveSelectionDays(Int32 delta, bool extendRange = false)
```

相对当前选中日移动若干天（跨月/跨年自动进位）。

- 参数 `delta`：天数增量。
- 参数 `extendRange`：true 时把移动终点并入现有区间（Shift 导航）。
#### `Calendar::MoveSelectionMonths`（方法）

```cpp
void MoveSelectionMonths(Int32 delta)
```

相对选中日期移动整数个月（日按目标月天数钳制）。

- 参数 `delta`：月份增量。
#### `Calendar::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：方向键逐日、PageUp/PageDown 翻月、Home/End 当月首尾。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Calendar::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：记录悬停日期。

- 参数 `args`：事件参数。
- 返回：基类结果。
#### `Calendar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：导航按钮翻月，日期格选中日期。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Calendar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：固定 7 列 × 6 行。

- 参数 `available`：可用空间。
- 返回：日历期望尺寸。
#### `Calendar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染标题栏、星期行与日期网格。

- 参数 `context`：渲染上下文。
#### `AutoCompleteTextBox`（类型）

```cpp
class AutoCompleteTextBox final : public UiElement {
```

前缀补全的单行输入框：编辑区 + 浮层建议列表。

- 说明：输入时按前缀过滤 `Suggestions`（默认不区分 ASCII 大小写），最多显示 `MaxSuggestions` 行；上下键移动高亮，Enter 采用建议，Esc 关闭浮层。 点击输入区打开列表，点击建议行直接采用。浮层绘制在控件矩形之外， 因此构造时关闭 `ClipToBounds`，并覆写 `HitTest` 让浮层可点击。
#### `AutoCompleteTextBox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `AutoCompleteTextBox::Text`（字段）

```cpp
String Text
```

当前文本。

#### `AutoCompleteTextBox::Placeholder`（字段）

```cpp
String Placeholder
```

空文本占位提示。

#### `AutoCompleteTextBox::Suggestions`（字段）

```cpp
std::vector<String> Suggestions
```

候选列表。

#### `AutoCompleteTextBox::IsDropDownOpen`（字段）

```cpp
bool IsDropDownOpen = false
```

浮层是否展开。

#### `AutoCompleteTextBox::SelectedSuggestion`（字段）

```cpp
Int32 SelectedSuggestion
```

高亮建议下标（0 基）。

#### `AutoCompleteTextBox::MaxSuggestions`（字段）

```cpp
Int32 MaxSuggestions = 6
```

浮层最多显示行数（≤0 按 1）。

#### `AutoCompleteTextBox::CaseSensitive`（字段）

```cpp
bool CaseSensitive = false
```

前缀匹配是否区分大小写。

#### `AutoCompleteTextBox::IsReadOnly`（字段）

```cpp
bool IsReadOnly = false
```

是否只读。

#### `AutoCompleteTextBox::HasFocus`（字段）

```cpp
bool HasFocus = false
```

当前是否持有键盘焦点。

#### `AutoCompleteTextBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

文字色。

#### `AutoCompleteTextBox::FromArgb`（方法）

```cpp
Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF9A9A9Au)
```

占位提示色。

#### `AutoCompleteTextBox::FromArgb`（方法）

```cpp
Drawing::Color FocusBorder = Drawing::Color::FromArgb(0xFF0078D7u)
```

焦点边框色。

#### `AutoCompleteTextBox::SuggestionBackground`（字段）

```cpp
Drawing::Color SuggestionBackground = Drawing::Color::White
```

浮层底色。

#### `AutoCompleteTextBox::FromArgb`（方法）

```cpp
Drawing::Color SuggestionHover = Drawing::Color::FromArgb(0xFFEDEDEDu)
```

高亮建议底色。

#### `AutoCompleteTextBox::void`（方法）

```cpp
Delegate<void(AutoCompleteTextBox&)> TextChanged
```

文本变化回调。

#### `AutoCompleteTextBox::void`（方法）

```cpp
Delegate<void(AutoCompleteTextBox&, const String&)> SuggestionChosen
```

采用建议回调（第二个参数为被采用的文本）。

#### `AutoCompleteTextBox::AutoCompleteTextBox`（方法）

```cpp
AutoCompleteTextBox()
```

构造：白底、灰边框与 4/2 内边距。

#### `AutoCompleteTextBox::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `AutoCompleteTextBox::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化：同步 `HasFocus` 与边框色。

- 参数 `focused`：是否获得焦点。
#### `AutoCompleteTextBox::SetFocus`（方法）

```cpp
void SetFocus(bool focused)
```

切换焦点态并刷新边框。

- 参数 `focused`：是否聚焦。
#### `AutoCompleteTextBox::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：表面色。
- 参数 `border`：边框色。
- 参数 `hover`：悬停色。
#### `AutoCompleteTextBox::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：前景色。
#### `AutoCompleteTextBox::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（焦点边框）。

- 参数 `color`：强调色。
#### `AutoCompleteTextBox::SetText`（方法）

```cpp
void SetText(const String& text)
```

设置文本、重建过滤并通知（光标移到末尾）。

- 参数 `text`：新文本。
#### `AutoCompleteTextBox::VisibleCount`（方法）

```cpp
Int32 VisibleCount() const noexcept
```

当前可见建议数（受 `MaxSuggestions` 限制）。

- 返回：可见行数。
#### `AutoCompleteTextBox::VisibleSuggestion`（方法）

```cpp
String VisibleSuggestion(Int32 index) const
```

可见建议文本；越界返回空串。

- 参数 `index`：可见行下标。
- 返回：建议文本。
#### `AutoCompleteTextBox::GetDropDownRect`（方法）

```cpp
UiRect GetDropDownRect() const noexcept
```

浮层矩形（表面坐标）；收起时高度为 0。

- 返回：建议列表矩形。
#### `AutoCompleteTextBox::GetRowRect`（方法）

```cpp
UiRect GetRowRect(Int32 index) const noexcept
```

某行建议矩形；越界返回空矩形。

- 参数 `index`：行下标。
- 返回：行矩形。
#### `AutoCompleteTextBox::CommitSuggestion`（方法）

```cpp
bool CommitSuggestion()
```

采用当前高亮建议并关闭浮层。

- 返回：采用了建议返回 true。
#### `AutoCompleteTextBox::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：浮层展开时其区域归本控件。

- 参数 `point`：表面坐标。
- 返回：命中元素。
#### `AutoCompleteTextBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘编辑与建议导航。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `AutoCompleteTextBox::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：输入区定位光标并展开，建议行直接采用。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `AutoCompleteTextBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本/占位提示 + 内边距，最小宽度 160。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `AutoCompleteTextBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染输入区与展开的建议列表。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiInteraction.h

#### `ScrollBar`（类型）

```cpp
class ScrollBar final : public UiElement {
```

单轴滚动条：值域为 `[Minimum, Maximum]` 的滚动偏移，视口长度由 `ViewportSize` 给出。滑块长度与位置按“内容总长 : 视口长度”的比例 换算，两端各留出一段箭头区（点击箭头区与点击轨道一样按页翻动）。

#### `ScrollBar::Orientation`（字段）

```cpp
UiOrientation Orientation = UiOrientation::Vertical
```

滚动轴方向：Vertical 为竖向条（上下滚动），Horizontal 为横向条。

#### `ScrollBar::Minimum`（字段）

```cpp
Int32 Minimum
```

值域下界，通常为 0。

#### `ScrollBar::Maximum`（字段）

```cpp
Int32 Maximum = 100
```

值域上界，代表内容总长度（像素或逻辑单位，与 ViewportSize 同量纲）。

#### `ScrollBar::Value`（字段）

```cpp
Int32 Value
```

当前滚动偏移，写入时请走 `SetValue` 以保持钳制与通知一致。

#### `ScrollBar::ViewportSize`（字段）

```cpp
Int32 ViewportSize = 20
```

视口长度（与 Maximum 同量纲），决定滑块占比与翻页步长。

#### `ScrollBar::Thickness`（字段）

```cpp
Int32 Thickness = 12
```

条的粗细（竖向条的宽度 / 横向条的高度），也是箭头区的上限。

#### `ScrollBar::MinimumThumbSize`（字段）

```cpp
Int32 MinimumThumbSize = 8
```

滑块的最小长度，内容极长时仍保证滑块可被抓住。

#### `ScrollBar::SmallChange`（字段）

```cpp
Int32 SmallChange = 1
```

方向键/滚轮步长。

#### `ScrollBar::void`（方法）

```cpp
Delegate<void(ScrollBar&)> ValueChanged
```

值实际发生变化时触发（重复写入同一个值不会触发）。

#### `ScrollBar::ScrollBar`（方法）

```cpp
ScrollBar()
```

构造：给出浅灰底色，使滚动条在深色内容上可见。

#### `ScrollBar::SetValue`（方法）

```cpp
void SetValue(Int32 newValue)
```

写入滚动偏移。上界按“内容总长减去视口长度”计算，滚动到末尾时 最后一行（列）仍留在视口内；当 `Maximum` 不超过 `ViewportSize` 时没有可滚动余量，直接钳到 `[Minimum, Maximum]`。仅当结果与当前值不同时才触发 `ValueChanged`，避免拖拽时对同一像素反复通知。

- 参数 `newValue`：期望写入的滚动偏移。
#### `ScrollBar::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，可用方向键/翻页键滚动。

- 返回：恒为 true。
#### `ScrollBar::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘滚动：方向键小步、PageUp/PageDown 一页、Home/End 到端点。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ScrollBar::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：每次 3 个步长；没有滚动余量时不消费。

- 参数 `args`：事件参数。
- 返回：滚动了滚动条返回 true。
#### `ScrollBar::ThumbSize`（方法）

```cpp
Int32 ThumbSize() const noexcept
```

滑块沿轴方向的长度：等于滚动轨道长度乘以“视口 / 内容”的占比， 再夹到 `[MinimumThumbSize, 轨道长度]`。最终矩形为空（宽或高 不大于 0）时返回 0，调用方可据此跳过渲染。

- 返回：滑块长度像素。
#### `ScrollBar::ThumbPosition`（方法）

```cpp
Int32 ThumbPosition() const noexcept
```

滑块起点的绝对坐标（竖向取 Y、横向取 X）。按当前 `Value` 在可移动距离上线性插值，可移动距离为零或值域退化时 落在轨道起点。最终矩形为空时返回 0。

- 返回：滑块起点坐标（表面绝对像素）。
#### `ScrollBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：沿轴方向取 4 倍粗细作为默认长度（竖向条 12×48），横轴方向 取 `Thickness`，让它在 StackPanel 中无需显式尺寸也有合理外观。

- 参数 `available`：父级给出的可用空间，本控件不依赖它。
- 返回：内容期望尺寸。
#### `ScrollBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：落在滑块上则进入拖拽并记住“抓取点到滑块起点”的偏移， 落在轨道或箭头区的空白处则按一个视口长度向前 / 向后翻页。

- 参数 `args`：按下事件参数（表面坐标）。
- 返回：左键按下时恒为 true（消费事件以取得拖拽捕获）。
#### `ScrollBar::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：拖拽期间把指针位置换算回滚动偏移（按轨道可移动距离等比映射 到可滚动值域），非拖拽时只更新悬停态以便渲染时提亮滑块。

- 参数 `args`：移动事件参数（表面坐标）。
- 返回：拖拽中返回 true，否则交回基类做回调派发。
#### `ScrollBar::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：结束拖拽；未处于拖拽时按基类语义派发回调。

- 参数 `args`：释放事件参数。
- 返回：结束了一次拖拽时返回 true。
#### `ScrollBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：先由基类画背景与边框，再叠轨道、滑块与两端箭头。 滑块在悬停时提亮一档、拖拽时再提亮一档，作为按下反馈。

- 参数 `context`：渲染上下文。
#### `Splitter`（类型）

```cpp
class Splitter final : public UiElement {
```

分隔条：只负责把拖拽换算成像素增量并回调，具体如何调整两侧区域由 上层订阅 `Dragged` 决定。累计位移可用 `Minimum` / `Maximum` 限制，超出后不再发出增量（`Maximum` 为 0 表示不限）。

#### `Splitter::Orientation`（字段）

```cpp
UiOrientation Orientation = UiOrientation::Vertical
```

方向：Vertical 表示竖条、拖动改变左右宽度（增量取 X 位移）； Horizontal 表示横条、拖动改变上下高度（增量取 Y 位移）。

#### `Splitter::Thickness`（字段）

```cpp
Int32 Thickness = 6
```

条的粗细（竖条的宽 / 横条的高）。

#### `Splitter::Minimum`（字段）

```cpp
Int32 Minimum
```

允许的最小累计位移；仅在设置了正的 `Maximum` 时参与钳制。

#### `Splitter::Maximum`（字段）

```cpp
Int32 Maximum
```

允许的最大累计位移，0 表示不限制。

#### `Splitter::SmallChange`（字段）

```cpp
Int32 SmallChange = 1
```

方向键步长。

#### `Splitter::LargeChange`（字段）

```cpp
Int32 LargeChange = 10
```

PageUp/PageDown 步长。

#### `Splitter::void`（方法）

```cpp
Delegate<void(Splitter&, Int32)> Dragged
```

拖拽回调，第二个参数是相对上一次移动事件的像素位移。

#### `Splitter::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，可用方向键/翻页键调整。

- 返回：恒为 true。
#### `Splitter::IsDragging`（方法）

```cpp
bool IsDragging() const noexcept
```

一次拖拽是否仍在进行中。

- 返回：按下后到释放前为 true。
#### `Splitter::Reset`（方法）

```cpp
void Reset() noexcept
```

复位交互状态：结束拖拽、清空累计位移与上次指针坐标。上层在重建 布局或取消拖拽（例如按 Esc）时调用，可避免下一次拖拽沿用旧基线。

#### `Splitter::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：横轴取 8 倍粗细作为默认长度（竖条 6×48），保证放进 StackPanel 时不指定尺寸也有可抓取区域。

- 参数 `available`：父级给出的可用空间，本控件不依赖它。
- 返回：内容期望尺寸。
#### `Splitter::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录起始轴坐标并进入拖拽（只看左键与自身矩形内）。

- 参数 `args`：按下事件参数。
- 返回：成功进入拖拽时 true。
#### `Splitter::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：拖拽中计算与上次位置的差值，按 `Minimum` / `Maximum` 截断后触发 `Dragged`；非拖拽时只更新悬停态。

- 参数 `args`：移动事件参数。
- 返回：拖拽中返回 true。
#### `Splitter::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：结束拖拽；未拖拽时交回基类派发回调。

- 参数 `args`：释放事件参数。
- 返回：结束了一次拖拽时 true。
#### `Splitter::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘调整：方向键小步、PageUp/PageDown 大步、Home/End 到端点。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Splitter::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：竖条用竖向渐变条加两条竖线构成“抓手”，横条用平色条加两条 横线；悬停或拖拽时抓手改用高亮色，提示可以拖动。

- 参数 `context`：渲染上下文。
#### `ToolTip`（类型）

```cpp
class ToolTip final : public UiElement {
```

延迟弹出的浮动提示。悬停计时、显隐时机都由调用方每帧调用 `Advance` 驱动：连续悬停累计到 `ShowDelayMs` 后打开， 指针离开则立刻关闭并把计时归零。

#### `ToolTip::Text`（字段）

```cpp
String Text
```

提示文本（单行；超出 `MaxWidth` 时截断并补省略号）。

#### `ToolTip::ShowDelayMs`（字段）

```cpp
int ShowDelayMs = 500
```

悬停多少毫秒后才弹出，0 表示下一帧立即弹出。

#### `ToolTip::MaxWidth`（字段）

```cpp
Int32 MaxWidth = 200
```

弹窗最大宽度（含内边距与边框），超出按字符截断。

#### `ToolTip::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF2D2D30u)
```

弹窗底色。

#### `ToolTip::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::White
```

文字颜色。

#### `ToolTip::IsHovered`（字段）

```cpp
bool IsHovered = true
```

指针当前是否停留在被提示元素上。`Advance` 用它区分“继续计时” 与“应当关闭”；若上层已有自己的悬停判断，请在每帧驱动前写入。

#### `ToolTip::PlacementMode`（类型）

```cpp
enum class PlacementMode : UInt8 {
```

弹窗相对锚点的方位。

#### `ToolTip::Bottom`（枚举值）

```cpp
Bottom
```

锚点下方居中（放不下时翻到上方）。

#### `ToolTip::Top`（枚举值）

```cpp
Top
```

锚点上方居中（放不下时翻到下方）。

#### `ToolTip::Right`（枚举值）

```cpp
Right
```

锚点右侧垂直居中（越界时翻到左侧）。

#### `ToolTip::Left`（枚举值）

```cpp
Left
```

锚点左侧垂直居中（越界时翻到右侧）。

#### `ToolTip::Placement`（字段）

```cpp
PlacementMode Placement = PlacementMode::Bottom
```

方位。

#### `ToolTip::OffsetX`（字段）

```cpp
Int32 OffsetX
```

水平偏移（像素）。

#### `ToolTip::OffsetY`（字段）

```cpp
Int32 OffsetY
```

垂直偏移（像素）。

#### `ToolTip::FollowMouse`（字段）

```cpp
bool FollowMouse = false
```

是否跟随鼠标（使用 `MousePosition` 而非锚点矩形）。

#### `ToolTip::MousePosition`（字段）

```cpp
UiPoint MousePosition
```

最近一次鼠标位置（FollowMouse 模式使用）。

#### `ToolTip::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

文本缩放倍数（≥1）。

#### `ToolTip::SetMousePosition`（方法）

```cpp
void SetMousePosition(const UiPoint& position) noexcept
```

记录鼠标位置（跟随模式下决定弹窗位置）。

- 参数 `position`：表面坐标。
#### `ToolTip::ToolTip`（方法）

```cpp
ToolTip()
```

构造：设默认内边距与边框，使弹窗有 1 像素描边。

#### `ToolTip::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

弹窗是否处于展开状态。

- 返回：已 Show 且未 Hide 时为 true。
#### `ToolTip::Show`（方法）

```cpp
void Show() noexcept
```

立即打开弹窗并把悬停计时清零，供“已悬停足够久”之后的显式打开使用。

#### `ToolTip::Hide`（方法）

```cpp
void Hide() noexcept
```

立即关闭弹窗并清零悬停计时。清零是必要的：否则指针仍停在目标上时 下一帧会因累计时间已达标而立刻重新弹出。

#### `ToolTip::Advance`（方法）

```cpp
void Advance(Int32 elapsedMs)
```

推进悬停计时：未悬停则关闭并归零；已打开则保持；否则累计毫秒数， 达到 `ShowDelayMs` 时打开。只维护状态，不产生任何绘制。

- 参数 `elapsedMs`：距上一帧的毫秒数（不大于 0 时忽略）。
#### `ToolTip::SetAnchor`（方法）

```cpp
void SetAnchor(const UiRect& rect) noexcept
```

记录被悬停元素的矩形（表面绝对坐标）。弹窗默认贴在锚点下方居中， 放不下时翻到锚点上方；锚点宽高为 0 时按“无锚点”处理。

- 参数 `rect`：锚点矩形。
#### `ToolTip::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本宽 + 内边距 + 双侧边框，宽度不超过 `MaxWidth`； 高度固定为单行字高加内边距与边框。

- 参数 `available`：父级给出的可用空间，本控件不依赖它。
- 返回：弹窗期望尺寸。
#### `ToolTip::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：忽略父级给出的矩形，按锚点重新计算弹窗矩形并写回 `finalRect`，这样渲染裁剪与命中测试都落在弹窗自身范围内。

- 参数 `finalRect`：父级建议的矩形（被本控件覆盖）。
#### `ToolTip::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：未打开时直接返回；打开时画圆角底色、1 像素描边与单行文本。 圆角与描边由本类整体绘制而不调用基类实现——基类是方形填充， 会把圆角之外的角像素一起涂满，破坏浮层的圆角外观。

- 参数 `context`：渲染上下文。
#### `ProgressRing`（类型）

```cpp
class ProgressRing final : public UiElement {
```

环形进度指示器。确定态按 `Value` 比例画指示弧（从 12 点方向 顺时针）；不确定态（`Value` 为负）画一段 90 度的弧，由 `Advance` 推进旋转角度。

#### `ProgressRing::Value`（字段）

```cpp
Float32 Value = 0.0f
```

进度比例（0 到 1）。负值表示“不确定”，此时改为绘制一段随 `Advance` 旋转的弧。

#### `ProgressRing::Thickness`（字段）

```cpp
Int32 Thickness = 3
```

环的线宽（由外向内叠画的同心线段数量）。

#### `ProgressRing::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3A3A3Au)
```

整圈轨道色；设为透明则不画轨道，只画指示弧。

#### `ProgressRing::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF3FA9F5u)
```

指示弧颜色。

#### `ProgressRing::Radius`（字段）

```cpp
Int32 Radius
```

环半径；0 表示按控件短边一半减去线宽自动推算。

#### `ProgressRing::RotationDegrees`（方法）

```cpp
Float32 RotationDegrees() const noexcept
```

不确定态弧段的当前旋转角度（度，0 到 360）。

- 返回：旋转角度。
#### `ProgressRing::Advance`（方法）

```cpp
void Advance(Int32 elapsedMs)
```

推进不确定态的旋转角度（每毫秒 0.36 度，约 1 秒一圈），并对 360 度取模。确定态下调用不会影响画面，但保留角度可避免状态切换时跳变。

- 参数 `elapsedMs`：距上一帧的毫秒数（不大于 0 时忽略）。
#### `ProgressRing::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 32×32，足以容纳常见图标尺寸的环。

- 参数 `available`：父级给出的可用空间，本控件不依赖它。
- 返回：内容期望尺寸。
#### `ProgressRing::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：先由基类画背景，再叠整圈轨道（若轨道色不透明）与指示弧。 弧按 6 度一段用线段连接，线宽通过叠画同心半径实现。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiInteractiveMore.h

#### `SegmentedControl`（类型）

```cpp
class SegmentedControl final : public UiElement {
```

分段选择器。

#### `SegmentedControl::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SegmentedControl::Segments`（字段）

```cpp
std::vector<String> Segments
```

分段文本。

#### `SegmentedControl::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前选中下标（空列表时为 -1）。

#### `SegmentedControl::FromArgb`（方法）

```cpp
Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF2D2D30u)
```

常态背景。

#### `SegmentedControl::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

选中背景。

#### `SegmentedControl::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u)
```

悬停背景。

#### `SegmentedControl::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

前景色。

#### `SegmentedControl::SelectedForeground`（字段）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::White
```

选中文字色。

#### `SegmentedControl::FromArgb`（方法）

```cpp
Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

边框色。

#### `SegmentedControl::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 8
```

圆角。

#### `SegmentedControl::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `SegmentedControl::SelectionToken`（别名）

```cpp
using SelectionToken = DelegateList<void(SegmentedControl&, Int32)>::Token
```

别名 `SelectionToken`：等价于声明中的目标类型。

#### `SegmentedControl::AddSelectionHandler`（方法）

```cpp
SelectionToken AddSelectionHandler( const Delegate<void(SegmentedControl&, Int32)>& handler)
```

订阅选中变化。

- 参数 `handler`：回调（控件引用 + 新下标）。
- 返回：移除令牌。
#### `SegmentedControl::RemoveSelectionHandler`（方法）

```cpp
bool RemoveSelectionHandler(SelectionToken token)
```

取消选中变化订阅。

- 参数 `token`：AddSelectionHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `SegmentedControl::SetSelected`（方法）

```cpp
void SetSelected(Int32 index)
```

设置选中下标并通知（越界自动钳制）。

- 参数 `index`：下标。
#### `SegmentedControl::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，可用左右键切换分段。

- 返回：恒为 true。
#### `SegmentedControl::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/上下移动分段，Home/End 到首尾。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `SegmentedControl::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（选中背景）。

#### `SegmentedControl::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（未选中文字）。

#### `SegmentedControl::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（背景/边框/悬停）。

#### `SegmentedControl::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按最长分段文本与分段数估算。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `SegmentedControl::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染背景、分段与选中/悬停高亮。

#### `SegmentedControl::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：更新悬停分段。

#### `SegmentedControl::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录待选分段。

#### `SegmentedControl::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：在同一分段内完成选择。

#### `Switch`（类型）

```cpp
class Switch final : public UiElement {
```

开关。

#### `Switch::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Switch::TrackWidth`（字段）

```cpp
Int32 TrackWidth = 44
```

开关轨道宽度。

#### `Switch::TrackHeight`（字段）

```cpp
Int32 TrackHeight = 24
```

开关轨道高度。

#### `Switch::IsOn`（字段）

```cpp
bool IsOn = false
```

是否为开。

#### `Switch::FromArgb`（方法）

```cpp
Drawing::Color OffColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

关闭轨道色。

#### `Switch::FromArgb`（方法）

```cpp
Drawing::Color OnColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

开启轨道色。

#### `Switch::KnobColor`（字段）

```cpp
Drawing::Color KnobColor = Drawing::Color::White
```

旋钮颜色。

#### `Switch::Duration`（字段）

```cpp
double Duration = 0.15
```

过渡时长（秒）。

#### `Switch::ToggleToken`（别名）

```cpp
using ToggleToken = DelegateList<void(Switch&, bool)>::Token
```

别名 `ToggleToken`：等价于声明中的目标类型。

#### `Switch::AddToggleHandler`（方法）

```cpp
ToggleToken AddToggleHandler( const Delegate<void(Switch&, bool)>& handler)
```

订阅开关变化。

- 参数 `handler`：回调（控件引用 + 新状态）。
- 返回：移除令牌。
#### `Switch::RemoveToggleHandler`（方法）

```cpp
bool RemoveToggleHandler(ToggleToken token)
```

取消开关变化订阅。

- 参数 `token`：AddToggleHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `Switch::SetIsOn`（方法）

```cpp
void SetIsOn(bool value, bool animate = true)
```

设置开关状态。

- 参数 `value`：新状态。
- 参数 `animate`：是否播放过渡；false 时直接到位。
#### `Switch::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（开启轨道）。

#### `Switch::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `Switch::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：空格/回车切换开关。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Switch::OnAccessKey`（方法）

```cpp
bool OnAccessKey() override
```

Alt 助记符：等价于切换。

- 返回：已处理返回 true。
#### `Switch::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（关闭轨道使用边框色）。

#### `Switch::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进旋钮过渡。

- 参数 `deltaSeconds`：增量（秒，负值忽略）。
#### `Switch::Progress`（方法）

```cpp
double Progress() const noexcept
```

旋钮过渡进度（0..1）。

#### `Switch::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：轨道尺寸。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Switch::TrackRect`（方法）

```cpp
UiRect TrackRect() const noexcept
```

点击位置是否在轨道内。

#### `Switch::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染轨道与旋钮。

#### `Switch::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录按压。

#### `Switch::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：在控件内切换状态。

#### `RatingControl`（类型）

```cpp
class RatingControl final : public UiElement {
```

星级评分。

#### `RatingControl::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RatingControl::Value`（字段）

```cpp
Int32 Value
```

当前星级（0..Max）。

#### `RatingControl::Max`（字段）

```cpp
Int32 Max = 5
```

最大星级。

#### `RatingControl::AllowClear`（字段）

```cpp
bool AllowClear = true
```

再次点击当前星级时是否清零。

#### `RatingControl::FromArgb`（方法）

```cpp
Drawing::Color StarColor = Drawing::Color::FromArgb(0xFFF59E0Bu)
```

已选星颜色。

#### `RatingControl::FromArgb`（方法）

```cpp
Drawing::Color EmptyColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

未选星颜色。

#### `RatingControl::FromArgb`（方法）

```cpp
Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFFBBF24u)
```

悬停预览颜色。

#### `RatingControl::RatingControl`（方法）

```cpp
RatingControl()
```

构造：默认 140×24。

#### `RatingControl::RateToken`（别名）

```cpp
using RateToken = DelegateList<void(RatingControl&, Int32)>::Token
```

别名 `RateToken`：等价于声明中的目标类型。

#### `RatingControl::AddRateHandler`（方法）

```cpp
RateToken AddRateHandler( const Delegate<void(RatingControl&, Int32)>& handler)
```

订阅评分变化。

- 参数 `handler`：回调（控件引用 + 新星级）。
- 返回：移除令牌。
#### `RatingControl::RemoveRateHandler`（方法）

```cpp
bool RemoveRateHandler(RateToken token)
```

取消评分变化订阅。

- 参数 `token`：AddRateHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `RatingControl::SetValue`（方法）

```cpp
void SetValue(Int32 value)
```

设置星级并通知。

- 参数 `value`：星级（自动钳制到 0..Max）。
#### `RatingControl::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（已选星）。

#### `RatingControl::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `RatingControl::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/上下增减星级，Home 清零、End 满星。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `RatingControl::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（未选星使用边框色）。

#### `RatingControl::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 140×24。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `RatingControl::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染五角星。

#### `RatingControl::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：更新悬停预览星级。

#### `RatingControl::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录按压。

#### `RatingControl::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：按点击位置设置星级。

#### `ColorPicker`（类型）

```cpp
class ColorPicker final : public UiElement {
```

调色板取色器：顶部预览条 + 网格色块。

- 说明：色块按 `Columns` 等宽排列；点击或方向键选择后更新 `SelectedColor` 并通过订阅通知。颜色使用 ARGB 整数比较，`SetSelectedColor` 传入 不在调色板中的颜色时 `SelectedIndex` 变为 -1，预览仍显示该颜色。
#### `ColorPicker::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ColorPicker::Palette`（字段）

```cpp
std::vector<Drawing::Color> Palette
```

调色板颜色。

#### `ColorPicker::Columns`（字段）

```cpp
Int32 Columns = 8
```

每行色块数（≤0 按 1）。

#### `ColorPicker::SwatchSize`（字段）

```cpp
Int32 SwatchSize = 18
```

色块边长。

#### `ColorPicker::Gap`（字段）

```cpp
Int32 Gap = 4
```

色块间距。

#### `ColorPicker::PreviewHeight`（字段）

```cpp
Int32 PreviewHeight = 24
```

预览条高度（0 = 不绘制预览）。

#### `ColorPicker::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前选中色块下标（-1 = 自定义颜色）。

#### `ColorPicker::FromArgb`（方法）

```cpp
Drawing::Color SelectedColor = Drawing::Color::FromArgb(0xFF000000u)
```

当前颜色。

#### `ColorPicker::SelectionBorder`（字段）

```cpp
Drawing::Color SelectionBorder = Drawing::Color::White
```

选中色块的描边色。

#### `ColorPicker::FromArgb`（方法）

```cpp
Drawing::Color PreviewBorder = Drawing::Color::FromArgb(0xFF707070u)
```

预览条描边色。

#### `ColorPicker::ColorToken`（别名）

```cpp
using ColorToken = DelegateList<void(ColorPicker&, Drawing::Color)>::Token
```

别名 `ColorToken`：等价于声明中的目标类型。

#### `ColorPicker::ColorPicker`（方法）

```cpp
ColorPicker()
```

构造：装入默认 24 色调色板并选中第一项。

#### `ColorPicker::AddColorHandler`（方法）

```cpp
ColorToken AddColorHandler( const Delegate<void(ColorPicker&, Drawing::Color)>& handler)
```

订阅颜色变化。

- 参数 `handler`：回调（控件引用 + 新颜色）。
- 返回：移除令牌。
#### `ColorPicker::RemoveColorHandler`（方法）

```cpp
bool RemoveColorHandler(ColorToken token)
```

取消颜色变化订阅。

- 参数 `token`：AddColorHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `ColorPicker::SetSelectedIndex`（方法）

```cpp
void SetSelectedIndex(Int32 index)
```

按色块下标选择，并更新当前颜色。

- 参数 `index`：下标（自动钳制；空调色板忽略）。
#### `ColorPicker::SetSelectedColor`（方法）

```cpp
void SetSelectedColor(Drawing::Color color)
```

直接设置颜色；若能在调色板中精确匹配则同步下标。

- 参数 `color`：新颜色。
#### `ColorPicker::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `ColorPicker::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（选中描边）。

- 参数 `color`：强调色。
#### `ColorPicker::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（预览描边使用边框色）。

- 参数 `surface`：表面色。
- 参数 `border`：边框色。
- 参数 `hover`：悬停色。
#### `ColorPicker::GetPreviewRect`（方法）

```cpp
UiRect GetPreviewRect() const noexcept
```

预览条矩形。

- 返回：预览区域；高度为 0 时返回空矩形。
#### `ColorPicker::GetSwatchRect`（方法）

```cpp
UiRect GetSwatchRect(Int32 index) const noexcept
```

色块矩形；越界返回空矩形。

- 参数 `index`：下标。
- 返回：色块矩形。
#### `ColorPicker::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：预览条 + 色块网格。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ColorPicker::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/上下移动色块，Home/End 到首尾。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ColorPicker::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：命中色块即选择。

- 参数 `args`：事件参数。
- 返回：命中色块返回 true。
#### `ColorPicker::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染预览条与色块。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiItemsControl.h

#### `ItemsControl`（类型）

```cpp
class ItemsControl : public UiElement {
```

虚拟化列表控件。

#### `ItemsControl::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ItemsControl::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

列表可以获得键盘焦点（点击后 Up/Down 才生效）。

#### `ItemsControl::Items`（字段）

```cpp
Collections::List<String> Items
```

数据项（对应 ItemsSource）。

#### `ItemsControl::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 22
```

行高（像素，≥1）。

#### `ItemsControl::ItemSpacing`（字段）

```cpp
Int32 ItemSpacing
```

行间距。

#### `ItemsControl::ViewportRows`（字段）

```cpp
Int32 ViewportRows = 8
```

未显式指定高度时用于测量的可见行数。

#### `ItemsControl::IsVirtualizing`（字段）

```cpp
bool IsVirtualizing = true
```

是否启用虚拟化。

#### `ItemsControl::ScrollOffset`（字段）

```cpp
Int32 ScrollOffset
```

垂直滚动偏移（像素）。

#### `ItemsControl::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 无）。

#### `ItemsControl::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `ItemsControl::FromArgb`（方法）

```cpp
Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF0078D7u)
```

选中高亮色。

#### `ItemsControl::FromArgb`（方法）

```cpp
Drawing::Color AlternatingRowBackground = Drawing::Color::FromArgb(0x00000000u)
```

交替行底色（完全透明表示不画）。

#### `ItemsControl::void`（方法）

```cpp
std::function<void(ItemsControl&, Int32)> SelectionChanged
```

选中变化回调。

#### `ItemsControl::SetItemTemplate`（方法）

```cpp
void SetItemTemplate(std::function<UiElement*(SizeType, const String&)> factory)
```

设置条目模板（会触发重新布局）。

- 参数 `factory`：模板回调；空表示直接绘制文本。
#### `ItemsControl::AddItem`（方法）

```cpp
void AddItem(String item)
```

追加一项。

- 参数 `item`：文本。
#### `ItemsControl::ClearItems`（方法）

```cpp
void ClearItems()
```

清空数据与容器。

#### `ItemsControl::RealizedCount`（方法）

```cpp
SizeType RealizedCount() const noexcept
```

当前已实例化的条目数（可视区 + overscan；虚拟化是否生效的直接证据）。

#### `ItemsControl::FirstRealizedIndex`（方法）

```cpp
Int32 FirstRealizedIndex() const noexcept
```

第一个已实例化的数据下标。

#### `ItemsControl::ScrollIntoView`（方法）

```cpp
void ScrollIntoView(Int32 index)
```

把选中项滚入视野。

- 参数 `index`：数据下标。
#### `ItemsControl::SetScrollOffset`（方法）

```cpp
void SetScrollOffset(Int32 offset)
```

设置滚动偏移（自动夹到合法范围）。

- 参数 `offset`：像素偏移。
#### `ItemsControl::ContentHeight`（方法）

```cpp
Int32 ContentHeight() const noexcept
```

内容总高度（像素）。

#### `ItemsControl::MaxScrollOffset`（方法）

```cpp
Int32 MaxScrollOffset() const noexcept
```

最大滚动偏移。

#### `ItemsControl::SelectedItem`（方法）

```cpp
String SelectedItem() const
```

选中的文本；无选中为空串。

#### `ItemsControl::IndexAt`（方法）

```cpp
Int32 IndexAt(Int32 y) const noexcept
```

按表面 Y 坐标反查数据下标（命中测试用）。

- 参数 `y`：表面 Y。
- 返回：下标；不在条目区时返回 -1。
#### `ItemsControl::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取最长条目，高度取可见行数或显式高度。

#### `ItemsControl::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：重建可视区容器并摆位。

#### `ItemsControl::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染：选中/交替底色 + 文本或模板子元素。

#### `ItemsControl::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：选中命中行。

#### `ItemsControl::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：Up/Down/Home/End/PageUp/PageDown。

#### `ItemsControl::SetSelectedIndex`（方法）

```cpp
void SetSelectedIndex(Int32 index)
```

设置选中并通知。

- 参数 `index`：下标；越界按 -1 处理。
## ASL/Gui/GuiKanbanBoard.h

#### `KanbanCard`（类型）

```cpp
struct KanbanCard {
```

看板上的一张卡片。

#### `KanbanCard::Id`（字段）

```cpp
String Id
```

稳定标识（用于查找与跨列移动）。

#### `KanbanCard::Title`（字段）

```cpp
String Title
```

标题。

#### `KanbanCard::Description`（字段）

```cpp
String Description
```

描述（可为空）。

#### `KanbanCard::Tag`（字段）

```cpp
String Tag
```

标签文本（可为空）。

#### `KanbanCard::FromArgb`（方法）

```cpp
Drawing::Color Accent = Drawing::Color::FromArgb(0xFF3B82F6u)
```

左侧强调色条。

#### `KanbanColumn`（类型）

```cpp
struct KanbanColumn {
```

看板中的一列。

#### `KanbanColumn::Title`（字段）

```cpp
String Title
```

列标题。

#### `KanbanColumn::Cards`（字段）

```cpp
Collections::List<KanbanCard> Cards
```

该列的卡片（顺序即显示顺序）。

#### `KanbanColumn::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF1F3F5u)
```

列标题栏底色。

#### `KanbanBoard`（类型）

```cpp
class KanbanBoard final : public UiElement {
```

看板控件。

#### `KanbanBoard::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `KanbanBoard::Columns`（字段）

```cpp
Collections::List<KanbanColumn> Columns
```

全部列。

#### `KanbanBoard::SelectedColumn`（字段）

```cpp
Int32 SelectedColumn
```

选中列（-1 = 无）。

#### `KanbanBoard::SelectedCard`（字段）

```cpp
Int32 SelectedCard
```

选中卡片在该列中的位置（-1 = 无）。

#### `KanbanBoard::ColumnWidth`（字段）

```cpp
Int32 ColumnWidth = 240
```

列宽。

#### `KanbanBoard::CardHeight`（字段）

```cpp
Int32 CardHeight = 64
```

卡片高度。

#### `KanbanBoard::CardSpacing`（字段）

```cpp
Int32 CardSpacing = 8
```

卡片垂直间距。

#### `KanbanBoard::ColumnSpacing`（字段）

```cpp
Int32 ColumnSpacing = 12
```

列水平间距。

#### `KanbanBoard::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 32
```

列标题栏高度。

#### `KanbanBoard::Padding`（字段）

```cpp
Int32 Padding = 10
```

看板内边距。

#### `KanbanBoard::CardPadding`（字段）

```cpp
Int32 CardPadding = 8
```

卡片与列边的水平内边距。

#### `KanbanBoard::ShowCardCount`（字段）

```cpp
bool ShowCardCount = true
```

是否在标题栏右侧显示卡片数量。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color BoardBackground = Drawing::Color::FromArgb(0xFFFAFAFAu)
```

看板底色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color ColumnBackground = Drawing::Color::FromArgb(0xFFECEEF0u)
```

列底色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color CardBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

卡片底色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color CardBorder = Drawing::Color::FromArgb(0xFFD8DCE0u)
```

卡片边框颜色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF1A73E8u)
```

选中卡片边框颜色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202124u)
```

标题文字颜色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color DescriptionColor = Drawing::Color::FromArgb(0xFF5F6368u)
```

描述文字颜色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color TagBackground = Drawing::Color::FromArgb(0xFFE8F0FEu)
```

标签底色。

#### `KanbanBoard::FromArgb`（方法）

```cpp
Drawing::Color TagForeground = Drawing::Color::FromArgb(0xFF1A73E8u)
```

标签文字颜色。

#### `KanbanBoard::void`（方法）

```cpp
DelegateList<void(KanbanBoard&, Int32, Int32)> SelectionChanged
```

选中变化通知。

#### `KanbanBoard::void`（方法）

```cpp
DelegateList<void(KanbanBoard&, Int32, Int32, Int32, Int32)> CardMoved
```

卡片移动通知（源列、源行、目标列、目标行）。

#### `KanbanBoard::void`（方法）

```cpp
DelegateList<void(KanbanBoard&, Int32, Int32)> CardActivated
```

卡片激活通知（Enter 或重复点击）。

#### `KanbanBoard::CardCount`（方法）

```cpp
Int32 CardCount() const
```

卡片总数。

- 返回：所有列的卡片数之和。
#### `KanbanBoard::Clear`（方法）

```cpp
void Clear()
```

清空所有列与选中状态。

#### `KanbanBoard::AddColumn`（方法）

```cpp
Int32 AddColumn(StringView title)
```

追加一列。

- 参数 `title`：列标题。
- 返回：新列的下标。
#### `KanbanBoard::AddCard`（方法）

```cpp
bool AddCard(Int32 column, const KanbanCard& card)
```

向指定列追加卡片。

- 参数 `column`：列下标。
- 参数 `card`：卡片。
- 返回：列下标非法返回 false。
#### `KanbanBoard::RemoveCard`（方法）

```cpp
bool RemoveCard(Int32 column, Int32 row)
```

删除指定卡片。

- 参数 `column`：列下标。
- 参数 `row`：行下标。
- 返回：删除成功返回 true。
#### `KanbanBoard::FindCard`（方法）

```cpp
bool FindCard(StringView id, Int32& column, Int32& row) const
```

按 Id 查找卡片。

- 参数 `id`：卡片标识。
- 参数 `column`：输出列下标。
- 参数 `row`：输出行下标。
- 返回：找到返回 true。
#### `KanbanBoard::CardAt`（方法）

```cpp
const KanbanCard* CardAt(Int32 column, Int32 row) const
```

取卡片。

- 参数 `column`：列下标。
- 参数 `row`：行下标。
- 返回：卡片指针；越界返回 nullptr。
#### `KanbanBoard::SelectedCardPtr`（方法）

```cpp
const KanbanCard* SelectedCardPtr() const
```

当前选中的卡片。

- 返回：卡片指针；未选中返回 nullptr。
#### `KanbanBoard::Select`（方法）

```cpp
bool Select(Int32 column, Int32 card)
```

设置选中位置（自动钳制，空列选中为 -1）。

- 参数 `column`：列下标。
- 参数 `card`：行下标。
- 返回：选中发生变化返回 true。
#### `KanbanBoard::MoveSelection`（方法）

```cpp
bool MoveSelection(Int32 deltaColumn, Int32 deltaRow)
```

在列/行方向移动选中。

- 参数 `deltaColumn`：列增量。
- 参数 `deltaRow`：行增量。
- 返回：选中发生变化返回 true。
#### `KanbanBoard::MoveCard`（方法）

```cpp
bool MoveCard(Int32 fromColumn, Int32 fromRow, Int32 toColumn, Int32 toRow = -1)
```

把卡片移动到另一列（或同列另一位置）。

- 参数 `fromColumn`：源列。
- 参数 `fromRow`：源行。
- 参数 `toColumn`：目标列。
- 参数 `toRow`：目标位置；负数表示追加到末尾。
- 返回：移动成功返回 true。
#### `KanbanBoard::ActivateSelected`（方法）

```cpp
bool ActivateSelected()
```

触发当前选中卡片的激活通知。

- 返回：有选中卡片并已触发返回 true。
#### `KanbanBoard::BoardRect`（方法）

```cpp
UiRect BoardRect() const noexcept
```

看板可用区域。

- 返回：矩形。
#### `KanbanBoard::ColumnRect`（方法）

```cpp
UiRect ColumnRect(Int32 column) const noexcept
```

第 column 列的矩形。

- 参数 `column`：列下标。
- 返回：矩形；越界返回空矩形。
#### `KanbanBoard::HeaderRect`（方法）

```cpp
UiRect HeaderRect(Int32 column) const noexcept
```

列标题栏矩形。

- 参数 `column`：列下标。
- 返回：矩形；越界返回空矩形。
#### `KanbanBoard::CardRect`（方法）

```cpp
UiRect CardRect(Int32 column, Int32 row) const noexcept
```

卡片矩形。

- 参数 `column`：列下标。
- 参数 `row`：行下标。
- 返回：矩形；越界返回空矩形。
#### `KanbanBoard::VisibleCardRows`（方法）

```cpp
Int32 VisibleCardRows() const noexcept
```

当前高度下每列可完整显示的行数。

- 返回：行数（至少 0）。
#### `KanbanBoard::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按列数计算宽高。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `KanbanBoard::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录矩形并钳制选中。

- 参数 `rect`：最终矩形。
#### `KanbanBoard::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：看板范围内命中自身。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `KanbanBoard::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：列背景、标题栏、卡片与选中框。

- 参数 `context`：渲染上下文。
#### `KanbanBoard::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：选中命中的卡片。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `KanbanBoard::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：方向键移动选中、Enter 激活、Home/End 与翻页。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
## ASL/Gui/GuiLayoutMore.h

#### `OverlayPanel`（类型）

```cpp
class OverlayPanel final : public Panel {
```

叠放面板：所有子元素共享同一内容区的对齐布局。

#### `OverlayPanel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `OverlayPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：取所有可见子元素期望尺寸的最大值。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `OverlayPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& arrangedRect) override
```

排列：每个子元素都放在内容区内，按自身对齐方式定位。

- 参数 `arrangedRect`：最终矩形。
#### `AspectRatioPanel`（类型）

```cpp
class AspectRatioPanel final : public Panel {
```

比例约束面板：把子元素放进固定宽高比的内容框并居中。

#### `AspectRatioPanel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `AspectRatioPanel::AspectRatio`（字段）

```cpp
double AspectRatio = 16.0 / 9.0
```

宽高比（宽除以高，必须为正；否则回退 16:9）。

#### `AspectRatioPanel::AspectRatioPanel`（方法）

```cpp
AspectRatioPanel()
```

构造：默认 320×180。

#### `AspectRatioPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：子元素期望尺寸按比例约束，同时不超出可用空间。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `AspectRatioPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& arrangedRect) override
```

排列：内容区内按比例取最大矩形，居中后排列全部子元素。

- 参数 `arrangedRect`：最终矩形。
#### `PercentSlot`（类型）

```cpp
struct PercentSlot final {
```

百分比槽位（相对内容区的 0..1 矩形）。

#### `PercentSlot::X`（字段）

```cpp
double X = 0.0
```

左边缘比例。

#### `PercentSlot::Y`（字段）

```cpp
double Y = 0.0
```

上边缘比例。

#### `PercentSlot::Width`（字段）

```cpp
double Width = 1.0
```

宽度比例。

#### `PercentSlot::Height`（字段）

```cpp
double Height = 1.0
```

高度比例。

#### `PercentPanel`（类型）

```cpp
class PercentPanel final : public Panel {
```

百分比定位面板：每个子元素按比例矩形摆放，随容器缩放。

#### `PercentPanel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PercentPanel::SetSlot`（方法）

```cpp
void SetSlot(SizeType index, const PercentSlot& slot)
```

设置指定下标的比例槽位（超出时自动补齐默认整区槽位）。

- 参数 `index`：子元素下标。
- 参数 `slot`：比例矩形。
#### `PercentPanel::GetSlot`（方法）

```cpp
PercentSlot GetSlot(SizeType index) const
```

读取指定下标的槽位；未设置时返回整区。

- 参数 `index`：子元素下标。
- 返回：槽位。
#### `PercentPanel::SlotCount`（方法）

```cpp
SizeType SlotCount() const noexcept
```

已设置槽位数。

#### `PercentPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：每个子元素按完整可用空间测量，期望取最大值。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `PercentPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& arrangedRect) override
```

排列：按槽位比例换算成像素矩形并排列子元素。

- 参数 `arrangedRect`：最终矩形。
## ASL/Gui/GuiMenusMore.h

#### `PopupMenuItem`（类型）

```cpp
struct PopupMenuItem final {
```

弹出菜单条目。

#### `PopupMenuItem::Text`（字段）

```cpp
String Text
```

文本。

#### `PopupMenuItem::Shortcut`（字段）

```cpp
String Shortcut
```

右对齐快捷键。

#### `PopupMenuItem::Enabled`（字段）

```cpp
bool Enabled = true
```

是否启用。

#### `PopupMenuItem::Checked`（字段）

```cpp
bool Checked = false
```

是否显示勾选标记。

#### `PopupMenuItem::Separator`（字段）

```cpp
bool Separator = false
```

是否为分隔线。

#### `PopupMenu`（类型）

```cpp
class PopupMenu final : public UiElement {
```

弹出菜单。

#### `PopupMenu::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PopupMenu::Items`（字段）

```cpp
std::vector<PopupMenuItem> Items
```

条目。

#### `PopupMenu::IsOpen`（字段）

```cpp
bool IsOpen = false
```

是否打开。

#### `PopupMenu::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 28
```

条目高度。

#### `PopupMenu::SeparatorHeight`（字段）

```cpp
Int32 SeparatorHeight = 9
```

分隔线高度。

#### `PopupMenu::MinWidth`（字段）

```cpp
Int32 MinWidth = 140
```

最小宽度。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u)
```

背景色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

边框色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u)
```

悬停背景。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

文本色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color DisabledColor = Drawing::Color::FromArgb(0xFF707070u)
```

禁用文本色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color ShortcutColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

快捷键颜色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color CheckColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

勾选标记颜色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

分隔线颜色。

#### `PopupMenu::FromArgb`（方法）

```cpp
Drawing::Color ShadowColor = Drawing::Color::FromArgb(0x80000000u)
```

阴影颜色。

#### `PopupMenu::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 8
```

圆角。

#### `PopupMenu::PopupMenu`（方法）

```cpp
PopupMenu()
```

构造：内边距 6。

#### `PopupMenu::ClickToken`（别名）

```cpp
using ClickToken = DelegateList<void(PopupMenu&, Int32)>::Token
```

别名 `ClickToken`：等价于声明中的目标类型。

#### `PopupMenu::AddClickHandler`（方法）

```cpp
ClickToken AddClickHandler( const Delegate<void(PopupMenu&, Int32)>& handler)
```

订阅条目点击。

- 参数 `handler`：回调（控件引用 + 条目下标）。
- 返回：移除令牌。
#### `PopupMenu::RemoveClickHandler`（方法）

```cpp
bool RemoveClickHandler(ClickToken token)
```

取消条目点击订阅。

- 参数 `token`：AddClickHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `PopupMenu::Open`（方法）

```cpp
void Open()
```

打开菜单并清空悬停。

#### `PopupMenu::Close`（方法）

```cpp
void Close()
```

关闭菜单。

#### `PopupMenu::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（勾选标记）。

#### `PopupMenu::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（背景/边框/悬停）。

#### `PopupMenu::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（文本）。

#### `PopupMenu::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：内容宽度或最小宽度，高度按条目累加。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `PopupMenu::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染菜单背景、条目、快捷键、勾选与分隔线。

#### `PopupMenu::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：更新悬停条目。

#### `PopupMenu::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录可点击条目。

#### `PopupMenu::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：同一条目内完成点击并关闭。

## ASL/Gui/GuiNavigation.h

#### `TreeView`（字段）

```cpp
friend class TreeView
```

字段 `TreeView`：保存所属类型的状态。

#### `Text`（字段）

```cpp
String Text
```

标题行显示的文本（单行，超出宽度不换行）。

#### `IsExpanded`（字段）

```cpp
bool IsExpanded = false
```

子节点是否展开；收起时子节点照常完成布局但不绘制。

#### `IsSelected`（字段）

```cpp
bool IsSelected = false
```

是否被选中；同一棵树中最多一个节点为 true。

#### `Indent`（字段）

```cpp
Int32 Indent = 12
```

每一层子节点相对父节点标题左边缘的缩进像素。

#### `FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

标题文本与展开三角的颜色。

#### `FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFCCE8FFu)
```

选中标题行的底色。

#### `TreeViewItem`（方法）

```cpp
TreeViewItem()
```

构造一个空节点（无子节点、未展开、未选中）。

#### `AddItem`（方法）

```cpp
void AddItem(TreeViewItem* item)
```

追加一个子节点（所有权移交本节点）。

- 参数 `item`：子节点；传入 nullptr 时不做任何事。
#### `ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

子节点数量。

- 返回：直接子节点个数（不含更深层）。
#### `ItemAt`（方法）

```cpp
TreeViewItem* ItemAt(SizeType index) const
```

按下标取子节点。

- 参数 `index`：子节点下标。
- 返回：子节点指针；下标越界返回 nullptr。
#### `Depth`（方法）

```cpp
Int32 Depth() const noexcept
```

节点深度（顶层节点为 0），沿构建树时记录的父链向上数。

- 返回：父节点层数。
#### `TitleHeight`（方法）

```cpp
Int32 TitleHeight() const noexcept
```

标题行高度：字形高 + 上下各 2 像素留白。

- 返回：标题行像素高。
#### `MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：标题行 + 展开时全部子节点的高度；宽度取标题与最深子链的最大值。

- 参数 `available`：父级给出的可用空间。
- 返回：内容期望尺寸（含内边距，不含外边距）。
#### `ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：标题行占据顶部，展开时子节点依次排在下方并右移 `Indent`。

- 参数 `rect`：本节点的最终矩形（绝对坐标）。
#### `OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

绘制标题行与（展开时的）子树。选中态先铺底色，有子节点时左侧画 8×8 展开三角，随后画文本，最后按显示顺序递归绘制子节点。

- 参数 `context`：渲染上下文（裁剪已由基类压入本节点矩形）。
#### `RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

覆盖基类的子树遍历：节点的子项是否绘制取决于 `IsExpanded`， 因此这里只负责「裁剪 + 绘制自身」，递归下探交给 `OnRender`。

- 参数 `context`：渲染上下文。
#### `OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：标题行内选中自己；点在左侧三角区或连续两次按下同一节点时切换展开。 点击子节点区域由子节点自己的命中优先处理（子节点在树的更内层）。

- 参数 `args`：鼠标事件参数（表面坐标）。
- 返回：命中标题行时返回 true。
#### `ToggleExpanded`（方法）

```cpp
void ToggleExpanded()
```

切换展开状态；没有子节点时保持原状。

#### `SelectSelf`（方法）

```cpp
void SelectSelf(GuiModifierKeys modifiers = GuiModifierKeys::None)
```

把自己设为同级唯一选中项，并通知所属 `TreeView` 更新选中记录。 带修饰键时由树决定区间 / 切换语义。

- 参数 `modifiers`：点击时的 Ctrl/Shift 组合。
#### `GlyphBox`（字段）

```cpp
static constexpr Int32 GlyphBox = 8
```

展开三角占据的方形边长。

#### `Unbounded`（字段）

```cpp
static constexpr Int32 Unbounded = 2147483647
```

测量子节点时代表「不限高度」的哨兵值。

#### `PropagateOwner`（方法）

```cpp
void PropagateOwner()
```

把所属 `TreeView` 指针向下传播到整棵子树。

#### `DrawExpansionGlyph`（方法）

```cpp
void DrawExpansionGlyph(RenderContext& context, Int32 x, Int32 y) const
```

在标题行左侧画出方向随展开状态变化的实心三角。

- 参数 `context`：渲染上下文。
- 参数 `x`：三角区左边缘。
- 参数 `y`：三角区上边缘。
#### `IsRepeatedPress`（方法）

```cpp
static bool IsRepeatedPress(const TreeViewItem* item) noexcept
```

判断本次按下是否紧接在「同一节点」的上一次按下之后（双击近似）。

- 参数 `item`：本次按下的节点。
- 返回：连续按下同一节点时返回 true。
#### `parentItem`（字段）

```cpp
TreeViewItem* parentItem = nullptr
```

父节点（由 `AddItem` 维护；顶层节点为 nullptr）。

#### `Owner`（字段）

```cpp
TreeView* Owner = nullptr
```

所属树（由 `TreeView::AddItem` 向下传播；游离节点为 nullptr）。

#### `pressSequence`（字段）

```cpp
inline static Int32 pressSequence
```

全局按下序号，用于识别连续两次按下。

#### `lastPressSequence`（字段）

```cpp
inline static Int32 lastPressSequence = -1
```

上一次按下被记录时的序号。

#### `lastPressItem`（字段）

```cpp
inline static const TreeViewItem* lastPressItem = nullptr
```

上一次按下的节点。

#### `TreeView`（类型）

```cpp
class TreeView : public UiElement {
```

树控件根：维护顶层节点顺序、当前选中记录与键盘导航。顶层节点同时是 `UiElement` 子元素（所有权在基类 `children` 中），类内的 `items` 只是同序的非拥有索引，便于按顶层下标访问。

#### `TreeView::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

选中节点所在的顶层下标（-1 = 无选中）。

#### `TreeView::SelectedItem`（字段）

```cpp
TreeViewItem* SelectedItem = nullptr
```

当前选中节点；只读语义，选中变化由控件内部维护。

#### `TreeView::void`（方法）

```cpp
Delegate<void(TreeView&, TreeViewItem*)> SelectionChanged
```

选中变化回调（参数 = 本树与被选中的节点）。

#### `TreeView::ScrollOffsetY`（字段）

```cpp
Int32 ScrollOffsetY
```

垂直滚动偏移（像素）。

#### `TreeView::ShowScrollBar`（字段）

```cpp
bool ShowScrollBar = true
```

是否显示垂直滚动条。

#### `TreeView::ScrollBarWidth`（字段）

```cpp
Int32 ScrollBarWidth = 6
```

滚动条宽度（像素）。

#### `TreeView::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0x33202020u)
```

滚动条轨道色。

#### `TreeView::FromArgb`（方法）

```cpp
Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF808080u)
```

滚动条滑块色。

#### `TreeView::TypeAheadBuffer`（字段）

```cpp
String TypeAheadBuffer
```

键盘 type-ahead 累积的前缀（非空表示正在输入）。

#### `TreeView::AllowMultiSelect`（字段）

```cpp
bool AllowMultiSelect = false
```

是否允许 Ctrl/Shift 多选；默认 false 时行为与单选完全一致 （第 447 批的既有语义）。

#### `TreeView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘选择。

- 返回：恒为 true。
#### `TreeView::TreeView`（方法）

```cpp
TreeView()
```

构造一棵白底、带灰色边框的空树。

#### `TreeView::AddItem`（方法）

```cpp
void AddItem(TreeViewItem* item)
```

追加一个顶层节点（所有权移交本控件），并把它接入所属树关系。

- 参数 `item`：顶层节点；传入 nullptr 时忽略。
#### `TreeView::RemoveChildAt`（方法）

```cpp
UiElement* RemoveChildAt(SizeType index) override
```

移除顶层节点，并同步 items 索引表与当前选中项。

- 参数 `index`：子元素下标。
- 返回：交还调用方的节点指针；越界返回 nullptr。
- 说明：items 是与 children 平行的裸指针表；基类单独移除会留下悬垂索引， 后续 ItemAt / FlattenVisible / 渲染都会解引用已释放对象。
#### `TreeView::ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

顶层节点数量。

- 返回：顶层节点个数。
#### `TreeView::ItemAt`（方法）

```cpp
TreeViewItem* ItemAt(SizeType index) const
```

按下标取顶层节点。

- 参数 `index`：顶层下标。
- 返回：节点指针；下标越界返回 nullptr。
#### `TreeView::SelectedCount`（方法）

```cpp
SizeType SelectedCount() const noexcept
```

多选集合中的节点数量（单选模式下为 0 或 1）。

- 返回：被标记选中的节点数。
#### `TreeView::SelectedItemAt`（方法）

```cpp
TreeViewItem* SelectedItemAt(SizeType index) const
```

按选中顺序取多选集合中的节点。

- 参数 `index`：下标。
- 返回：节点指针；越界返回 nullptr。
#### `TreeView::IsItemSelected`（方法）

```cpp
bool IsItemSelected(const TreeViewItem* item) const noexcept
```

指定节点是否在选中集合中。

- 参数 `item`：节点。
- 返回：在集合中返回 true。
#### `TreeView::ClearSelection`（方法）

```cpp
void ClearSelection()
```

清除全部选中标记与多选集合。

#### `TreeView::SelectItem`（方法）

```cpp
void SelectItem(TreeViewItem* item, GuiModifierKeys modifiers = GuiModifierKeys::None)
```

按修饰键选择节点：无修饰键为单选，Shift 为区间选择， Ctrl 为切换单个节点的选中状态（仅在 `AllowMultiSelect` 时生效）。

- 参数 `item`：目标节点。
- 参数 `modifiers`：Ctrl/Shift/Alt 组合。
#### `TreeView::FlattenVisible`（方法）

```cpp
Collections::List<TreeViewItem*> FlattenVisible() const
```

按显示顺序把当前可见节点拍平：节点自身在前，展开时紧随其子节点。 收起节点只出现在序列里自己的位置，其子节点不进入序列。

- 返回：可见节点指针序列（非拥有）。
#### `TreeView::VisibleCount`（方法）

```cpp
SizeType VisibleCount() const
```

当前可见节点数（折叠子节点不计）。

- 返回：可见节点个数。
#### `TreeView::ExpandAll`（方法）

```cpp
void ExpandAll()
```

展开全部含子节点的节点。

#### `TreeView::CollapseAll`（方法）

```cpp
void CollapseAll()
```

折叠全部节点。

#### `TreeView::ExpandTo`（方法）

```cpp
void ExpandTo(TreeViewItem* item)
```

展开目标节点的所有祖先（自身是否含子节点不影响）。

- 参数 `item`：目标节点。
#### `TreeView::FindByText`（方法）

```cpp
TreeViewItem* FindByText(const String& text) const
```

按标题深度优先查找节点（含折叠子树）。

- 参数 `text`：标题文本（精确匹配）。
- 返回：节点指针；未找到为 nullptr。
#### `TreeView::VisibleIndexOf`（方法）

```cpp
Int32 VisibleIndexOf(const TreeViewItem* item) const
```

节点在当前可见序列中的下标。

- 参数 `item`：节点。
- 返回：可见下标；不可见或不在树中返回 -1。
#### `TreeView::MaxOffset`（方法）

```cpp
Int32 MaxOffset() const noexcept
```

最大垂直滚动偏移。

#### `TreeView::HasScrollBar`（方法）

```cpp
bool HasScrollBar() const noexcept
```

是否有可见滚动条。

#### `TreeView::ScrollTo`（方法）

```cpp
void ScrollTo(Int32 offset) noexcept
```

滚动到指定偏移（自动钳制）。

- 参数 `offset`：目标像素偏移。
#### `TreeView::ScrollBy`（方法）

```cpp
void ScrollBy(Int32 rows)
```

按行滚动（负数向上）。

- 参数 `rows`：行数。
#### `TreeView::GetThumbRect`（方法）

```cpp
UiRect GetThumbRect() const noexcept
```

滚动条滑块矩形（表面坐标）；无滚动条时为空。

#### `TreeView::FindByPrefix`（方法）

```cpp
bool FindByPrefix(const String& prefix)
```

从当前选中项开始（含自身，循环）查找标题以 prefix 开头的可见节点。

- 参数 `prefix`：前缀（ASCII 大小写不敏感）。
- 返回：找到并选中返回 true。
#### `TreeView::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：每次 3 行；无余量时不消费。

- 参数 `args`：事件参数。
- 返回：滚动了树返回 true。
#### `TreeView::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：背景与树内容（由子节点绘制），最后叠加滚动条。

- 参数 `context`：渲染上下文。
#### `TreeView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：取所有顶层节点期望宽的最大值，高度为各顶层节点之和。

- 参数 `available`：父级给出的可用空间。
- 返回：内容期望尺寸（含内边距）。
#### `TreeView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：顶层节点自上而下堆叠（带滚动偏移），宽度取父级内容宽。

- 参数 `rect`：本控件的最终矩形。
#### `TreeView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘导航：Up/Down 在可见节点序列中移动，Left 折叠或跳到父节点， Right 展开或进入第一个子节点，Home/End 跳到序列首尾， Enter/Space 切换当前节点展开。

- 参数 `args`：键盘事件参数。
- 返回：键位被本控件消费时返回 true。
#### `SelectSelf`（方法）

```cpp
inline void TreeViewItem::SelectSelf(GuiModifierKeys modifiers)
```

清除同一父节点下其它节点的选中标记，然后标记自己并上报所属树。

#### `MenuItem`（类型）

```cpp
class MenuItem : public UiElement {
```

菜单项：可作菜单栏顶级项、下拉项或上下文菜单项。子菜单放在独立的 `Children` 列表里（不进入 `UiElement` 子元素树），因为这些 项由浮层自绘、不参与父容器布局；析构时由本类逐个释放。

#### `MenuItem::Text`（字段）

```cpp
String Text
```

菜单项文本（分隔线时忽略）。

#### `MenuItem::IsSeparator`（字段）

```cpp
bool IsSeparator = false
```

是否为分隔线（只画一条横线，不响应点击动作）。

#### `MenuItem::IsCheckable`（字段）

```cpp
bool IsCheckable = false
```

是否在左侧显示勾选标记（配合 `IsChecked`）。

#### `MenuItem::IsChecked`（字段）

```cpp
bool IsChecked = false
```

勾选标记是否点亮。

#### `MenuItem::IsHighlighted`（字段）

```cpp
bool IsHighlighted = false
```

键盘导航高亮（由所在菜单维护）。

#### `MenuItem::FromArgb`（方法）

```cpp
Drawing::Color HighlightColor = Drawing::Color::FromArgb(0xFFD6E6F5u)
```

高亮底色。

#### `MenuItem::IsSubmenuOpen`（字段）

```cpp
bool IsSubmenuOpen = false
```

子菜单是否处于展开状态（由所在容器或本项点击切换）。

#### `MenuItem::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 18
```

作为下拉项时的行高（像素）。

#### `MenuItem::void`（方法）

```cpp
Delegate<void(MenuItem&)> Clicked
```

命令回调；无子项的菜单项被点击时触发。

#### `MenuItem::Children`（字段）

```cpp
Collections::List<MenuItem*> Children
```

子菜单项（裸指针，本类拥有所有权）。

#### `MenuItem::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

文本与勾选标记的颜色。

#### `MenuItem::FromArgb`（方法）

```cpp
Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFFC0C0C0u)
```

分隔线颜色。

#### `MenuItem::MenuItem`（方法）

```cpp
MenuItem()
```

构造一个普通（非分隔、非复选、无子项）菜单项。

#### `MenuItem::~MenuItem`（方法）

```cpp
~MenuItem() override
```

析构：释放 `Children` 中的全部子菜单项（递归）。

#### `MenuItem::MenuItem`（方法）

```cpp
MenuItem(const MenuItem&)
```

复制构造被禁用：菜单项持有裸指针子项，浅拷贝会造成重复释放。

#### `MenuItem::operator`（方法）

```cpp
MenuItem& operator=(const MenuItem&)
```

复制赋值被禁用：理由同复制构造。

#### `MenuItem::AddItem`（方法）

```cpp
void AddItem(MenuItem* item)
```

追加子菜单项（所有权移交本项）。

- 参数 `item`：子菜单项；传入 nullptr 时忽略。
#### `MenuItem::ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

子菜单项数量。

- 返回：直接子项个数。
#### `MenuItem::ItemAt`（方法）

```cpp
MenuItem* ItemAt(SizeType index) const
```

按下标取子菜单项。

- 参数 `index`：子项下标。
- 返回：子项指针；越界返回 nullptr。
#### `MenuItem::HasChildren`（方法）

```cpp
bool HasChildren() const noexcept
```

是否包含子菜单项（决定是否画右向箭头并切换子菜单）。

- 返回：有子项时返回 true。
#### `MenuItem::Invoke`（方法）

```cpp
void Invoke()
```

触发命令回调；未订阅时什么也不做。

#### `MenuItem::MeasureWidth`（方法）

```cpp
Int32 MeasureWidth() const noexcept
```

下拉项宽度：左侧 16 像素勾选区 + 文本 + 右侧 10 像素箭头区 + 左右内边距。

- 返回：该菜单项作为下拉项时需要的像素宽度。
#### `MenuItem::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度按下拉项规则计算，高度取 `ItemHeight`。

- 参数 `available`：父级给出的可用空间（本控件不看它）。
- 返回：内容期望尺寸。
#### `MenuItem::RenderItem`（方法）

```cpp
void RenderItem(RenderContext& context, const UiRect& bounds) const
```

在给定矩形内绘制菜单项内容：分隔线只画横线；普通项按需画勾选标记、 文本，以及有子项时右侧的右向三角。

- 参数 `context`：渲染上下文。
- 参数 `bounds`：该项占据的矩形（浮层内绝对坐标）。
#### `MenuItem::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类背景/边框 + 按自身矩形绘制菜单项内容。

- 参数 `context`：渲染上下文。
#### `MenuItem::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：分隔线吞掉事件；有子项时切换子菜单，否则触发命令回调。

- 参数 `args`：鼠标事件参数。
- 返回：左键按下时返回 true。
#### `MenuBar`（类型）

```cpp
class MenuBar : public UiElement {
```

水平菜单栏：顶级项按文本宽 + 左右内边距依次排列；展开时在栏体下方 自绘一块下拉浮层（不进入子元素布局，避免被父容器裁剪），下拉项的 命中判断由本控件在 `OnMousePressed` 里按行计算完成。

#### `MenuBar::OpenIndex`（字段）

```cpp
Int32 OpenIndex = -1
```

当前展开的顶级项下标（-1 = 没有展开）。

#### `MenuBar::HighlightedIndex`（字段）

```cpp
Int32 HighlightedIndex = -1
```

键盘导航的顶级高亮（-1 = 无）。

#### `MenuBar::DropHighlight`（字段）

```cpp
Int32 DropHighlight = -1
```

展开菜单中键盘高亮的下拉项（-1 = 无）。

#### `MenuBar::ItemPaddingX`（字段）

```cpp
Int32 ItemPaddingX = 10
```

顶级项左右各留的内边距（像素）。

#### `MenuBar::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

顶级项与下拉项文本的颜色。

#### `MenuBar::FromArgb`（方法）

```cpp
Drawing::Color HighlightBackground = Drawing::Color::FromArgb(0xFFCCE8FFu)
```

展开状态下顶级项的底色。

#### `MenuBar::DropDownBackground`（字段）

```cpp
Drawing::Color DropDownBackground = Drawing::Color::White
```

下拉浮层的底色。

#### `MenuBar::FromArgb`（方法）

```cpp
Drawing::Color DropDownBorder = Drawing::Color::FromArgb(0xFF707070u)
```

下拉浮层的边框色。

#### `MenuBar::MenuBar`（方法）

```cpp
MenuBar()
```

构造一个浅灰底、带 1 像素边框的空菜单栏。

#### `MenuBar::~MenuBar`（方法）

```cpp
~MenuBar() override
```

析构：释放全部顶级菜单项（其子菜单由 `MenuItem` 自行释放）。

#### `MenuBar::MenuBar`（方法）

```cpp
MenuBar(const MenuBar&)
```

复制构造被禁用：菜单栏持有裸指针顶级项。

#### `MenuBar::operator`（方法）

```cpp
MenuBar& operator=(const MenuBar&)
```

复制赋值被禁用：理由同复制构造。

#### `MenuBar::AddMenu`（方法）

```cpp
void AddMenu(MenuItem* menu)
```

追加一个顶级菜单（所有权移交本控件）。

- 参数 `menu`：顶级菜单项；传入 nullptr 时忽略。
#### `MenuBar::MenuCount`（方法）

```cpp
SizeType MenuCount() const noexcept
```

顶级菜单数量。

- 返回：顶级项个数。
#### `MenuBar::MenuAt`（方法）

```cpp
MenuItem* MenuAt(SizeType index) const
```

按下标取顶级菜单。

- 参数 `index`：顶级下标。
- 返回：菜单项指针；越界返回 nullptr。
#### `MenuBar::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

是否有顶级菜单处于展开状态。

- 返回：OpenIndex 指向有效顶级项时返回 true。
#### `MenuBar::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，并支持方向键/回车/Esc。

- 返回：恒为 true。
#### `MenuBar::OpenMenu`（方法）

```cpp
void OpenMenu(Int32 index)
```

展开指定顶级菜单并清除旧菜单的下拉高亮。

- 参数 `index`：顶级下标；越界等价于关闭。
#### `MenuBar::Close`（方法）

```cpp
void Close()
```

收起展开菜单并清除下拉高亮。

#### `MenuBar::SetDropHighlight`（方法）

```cpp
void SetDropHighlight(Int32 index)
```

设置展开菜单中的高亮项（分隔线按无高亮处理）。

- 参数 `index`：下拉项下标。
#### `MenuBar::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘导航：左右切换顶级，上下移动下拉高亮，回车激活，Esc 收起。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `MenuBar::GetDropDownRect`（方法）

```cpp
UiRect GetDropDownRect() const
```

当前下拉浮层的矩形（表面坐标）；未展开时返回空矩形。

- 返回：浮层矩形。
#### `MenuBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度为各顶级项宽度之和，高度为单行栏高。

- 参数 `available`：父级给出的可用空间（本控件不看它）。
- 返回：内容期望尺寸。
#### `MenuBar::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：顶级项自绘，没有子元素需要分配矩形。

- 参数 `rect`：本控件的最终矩形。
#### `MenuBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：先画顶级项（展开项带高亮底色），再按需画下拉浮层——浮层内逐行 绘制子项，行高与命中判断使用同一套 `RowHeightOf` 规则。

- 参数 `context`：渲染上下文。
#### `MenuBar::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

覆盖基类遍历：下拉浮层伸到栏体下方，因此把裁剪区放宽为「栏体 ∪ 浮层」， 否则浮层会被自身矩形裁掉；顶级项与浮层都在 `OnRender` 中绘制完成。

- 参数 `context`：渲染上下文。
#### `MenuBar::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：栏体内自然命中；展开时浮层覆盖的区域也算命中，这样点击 落在栏体下方的下拉项上仍能进入本控件的 `OnMousePressed`。

- 参数 `point`：表面坐标。
- 返回：命中时返回本控件，否则返回 nullptr。
#### `MenuBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：先判下拉浮层（项行 → 触发命令或切换子菜单并收起浮层）， 再判顶级项（同一项二次点击收起，换项则切换展开），最后处理栏外点击。

- 参数 `args`：鼠标事件参数。
- 返回：点击落在栏体或浮层内时返回 true。
#### `ContextMenu`（类型）

```cpp
class ContextMenu : public UiElement {
```

上下文菜单浮层：`ShowAt` 决定出现位置并直接写好自身最终矩形； 展开时在右侧与下方各多画 2 像素阴影，点击面板外即关闭。因为它是浮层 而非布局元素，建议作为根元素或独立元素使用，不要交给父容器排列。

#### `ContextMenu::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 18
```

每个菜单项的行高（像素）。

#### `ContextMenu::HighlightIndex`（字段）

```cpp
Int32 HighlightIndex = -1
```

键盘导航当前高亮项（-1 = 无）。

#### `ContextMenu::void`（方法）

```cpp
Delegate<void(ContextMenu&)> Closed
```

关闭回调（内部调用 `Close` 时触发，参数为本菜单）。

#### `ContextMenu::FromArgb`（方法）

```cpp
Drawing::Color ShadowColor = Drawing::Color::FromArgb(0xFF404040u)
```

面板阴影颜色（右侧与下方各铺 2 像素）。

#### `ContextMenu::ContextMenu`（方法）

```cpp
ContextMenu()
```

构造一个白底、灰边、未展开的上下文菜单。

#### `ContextMenu::~ContextMenu`（方法）

```cpp
~ContextMenu() override
```

析构：释放全部菜单项（子菜单由 `MenuItem` 递归释放）。

#### `ContextMenu::ContextMenu`（方法）

```cpp
ContextMenu(const ContextMenu&)
```

复制构造被禁用：上下文菜单持有裸指针菜单项。

#### `ContextMenu::operator`（方法）

```cpp
ContextMenu& operator=(const ContextMenu&)
```

复制赋值被禁用：理由同复制构造。

#### `ContextMenu::AddItem`（方法）

```cpp
void AddItem(MenuItem* item)
```

追加一个菜单项（所有权移交本控件），并同步其行高。

- 参数 `item`：菜单项；传入 nullptr 时忽略。
#### `ContextMenu::ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

菜单项数量。

- 返回：直接菜单项个数。
#### `ContextMenu::ItemAt`（方法）

```cpp
MenuItem* ItemAt(SizeType index) const
```

按下标取菜单项。

- 参数 `index`：菜单项下标。
- 返回：菜单项指针；越界返回 nullptr。
#### `ContextMenu::ShowAt`（方法）

```cpp
void ShowAt(const UiPoint& position)
```

在指定表面坐标展开菜单：面板左上角对齐该点，尺寸按项计算。

- 参数 `position`：展开位置（表面坐标）。
#### `ContextMenu::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：展开后可用方向键/回车选择，Esc 关闭。

- 返回：恒为 true。
#### `ContextMenu::SetHighlight`（方法）

```cpp
void SetHighlight(Int32 index)
```

设置高亮项（分隔线与越界按“无高亮”处理）。

- 参数 `index`：菜单项下标。
#### `ContextMenu::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下/Home/End 移动高亮，回车/空格激活，Esc 关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ContextMenu::Close`（方法）

```cpp
void Close()
```

收起菜单；已收起时不做任何事，也不重复触发 `Closed`。

#### `ContextMenu::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

菜单是否处于展开状态。

- 返回：展开时返回 true。
#### `ContextMenu::GetPanelRect`（方法）

```cpp
UiRect GetPanelRect() const noexcept
```

当前面板矩形（表面坐标）；未展开时为最后一次展开时的矩形。

- 返回：面板矩形。
#### `ContextMenu::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取最宽项，高度为各项行高之和。

- 参数 `available`：父级给出的可用空间（本控件不看它）。
- 返回：面板内容尺寸。
#### `ContextMenu::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

绘制阴影 + 面板 + 全部菜单项；未展开时完全不出图。

- 参数 `context`：渲染上下文。
#### `ContextMenu::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

覆盖基类遍历：未展开时不出图；展开时把裁剪区放宽到含阴影的范围， 先铺阴影再走正常的面板绘制，避免 2 像素阴影被自身矩形裁掉。

- 参数 `context`：渲染上下文。
#### `ContextMenu::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：面板外关闭并放行事件；面板内命中项则先收起再触发命令， 落在内边距/分隔线等非项区域只吞掉事件。

- 参数 `args`：鼠标事件参数。
- 返回：点在面板内返回 true；点在面板外返回 false。
#### `StatusBarItem`（类型）

```cpp
class StatusBarItem : public UiElement {
```

状态栏中的一个分格：一段文本，可自动测宽或固定宽度。

#### `StatusBarItem::Text`（字段）

```cpp
String Text
```

分格文本。

#### `StatusBarItem::Width`（字段）

```cpp
Int32 Width = -1
```

固定宽度（像素）；-1 表示按文本宽 + 内边距自动计算。

#### `StatusBarItem::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

文本颜色。

#### `StatusBarItem::StatusBarItem`（方法）

```cpp
StatusBarItem()
```

构造一个左右各 4 像素内边距、默认自动宽度的分格。

#### `StatusBarItem::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

测量：固定宽优先，否则文本宽 + 左右内边距；高度按字形高。

- 参数 `available`：父级给出的可用空间（本控件不看它）。
- 返回：内容期望尺寸。
#### `StatusBarItem::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `StatusBarItem::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：在分格矩形内垂直居中绘制文本。

- 参数 `context`：渲染上下文。
#### `StatusBar`（类型）

```cpp
class StatusBar : public UiElement {
```

底部状态栏：分格从左到右排列、垂直居中，右端保留 4 像素内边距； 自身画浅色背景与一条上边框线。分格是真正的 `UiElement` 子元素， 由基类负责绘制与释放。

#### `StatusBar::ItemSpacing`（字段）

```cpp
Int32 ItemSpacing = 12
```

相邻分格之间的水平间距（像素）。

#### `StatusBar::Height`（字段）

```cpp
Int32 Height = 16
```

状态栏总高度（像素）。

#### `StatusBar::FromArgb`（方法）

```cpp
Drawing::Color TopLineColor = Drawing::Color::FromArgb(0xFF909090u)
```

上边框线颜色。

#### `StatusBar::StatusBar`（方法）

```cpp
StatusBar()
```

构造一个浅灰底、贴底对齐的状态栏。

#### `StatusBar::AddItem`（方法）

```cpp
void AddItem(StatusBarItem* item)
```

追加一个分格（所有权移交本控件）。

- 参数 `item`：分格；传入 nullptr 时忽略。
#### `StatusBar::ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

分格数量。

- 返回：子元素个数。
#### `StatusBar::ItemAt`（方法）

```cpp
StatusBarItem* ItemAt(SizeType index) const
```

按下标取分格。

- 参数 `index`：分格下标。
- 返回：分格指针；越界返回 nullptr。
#### `StatusBar::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

测量：分格宽度之和（含间距）+ 内边距 + 右端 4 像素；高度取 `Height`。

- 参数 `available`：父级给出的可用空间。
- 返回：内容期望尺寸。
#### `StatusBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `StatusBar::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：分格自左向右依次放置并垂直居中，最右一格不越过右端 4 像素内边距。

- 参数 `rect`：本控件的最终矩形。
#### `StatusBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：背景 + 顶部一条 1 像素横线（分格由基类随后绘制）。

- 参数 `context`：渲染上下文。
#### `ListViewColumn`（类型）

```cpp
struct ListViewColumn {
```

明细表的一列定义：表头文本与固定列宽。

#### `ListViewColumn::Header`（字段）

```cpp
String Header
```

表头文本。

#### `ListViewColumn::Width`（字段）

```cpp
Int32 Width = 80
```

列宽（像素）。

#### `ListView`（类型）

```cpp
class ListView : public UiElement {
```

明细表：固定列表头 + 等行高的数据行。行数据是字符串网格（每行按列数 取单元格），渲染时按列宽裁剪并在超宽时补 "..."；选中行整行高亮，偶数 数据行使用交替底色。控件不创建子元素，全部内容自绘。支持键盘导航： 上下移动、Home/End、PageUp/PageDown 与 Esc 清除选中。

#### `ListView::rows`（字段）

```cpp
Collections::List<Collections::List<String>> rows
```

行数据：外层为行，内层为单元格文本（长度可小于列数）。

#### `ListView::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中行下标（-1 = 无选中）。

#### `ListView::RowHeight`（字段）

```cpp
Int32 RowHeight = 16
```

数据行高度（像素）。

#### `ListView::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 18
```

表头高度（像素）。

#### `ListView::void`（方法）

```cpp
Delegate<void(ListView&, Int32)> SelectionChanged
```

选中行变化回调（参数 = 本控件与新下标，-1 = 取消选中）。

#### `ListView::void`（方法）

```cpp
Delegate<void(ListView&, Int32)> HeaderClicked
```

表头点击回调（参数 = 本控件与被点击的列下标）。

#### `ListView::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

单元格与表头文本颜色。

#### `ListView::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFE8E8E8u)
```

表头背景色。

#### `ListView::FromArgb`（方法）

```cpp
Drawing::Color AlternateRowBackground = Drawing::Color::FromArgb(0xFFF7F7F7u)
```

奇数数据行的交替底色。

#### `ListView::FromArgb`（方法）

```cpp
Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFFCCE8FFu)
```

选中行的高亮底色。

#### `ListView::FromArgb`（方法）

```cpp
Drawing::Color GridLineColor = Drawing::Color::FromArgb(0xFFC8C8C8u)
```

列分隔线与表头下边线的颜色。

#### `ListView::SortColumn`（字段）

```cpp
Int32 SortColumn = -1
```

当前排序列（-1 = 未排序）。

#### `ListView::SortAscending`（字段）

```cpp
bool SortAscending = true
```

当前排序方向（true = 升序）。

#### `ListView::ListView`（方法）

```cpp
ListView()
```

构造一个白底、灰边、无列无行的明细表。

#### `ListView::AddColumn`（方法）

```cpp
void AddColumn(const ListViewColumn& column)
```

追加一列（列宽决定该列所有单元格的可用宽度）。

- 参数 `column`：列定义（拷贝保存）。
#### `ListView::AddRow`（方法）

```cpp
void AddRow(const Collections::List<String>& cells)
```

追加一行数据（单元格按列顺序对应）。

- 参数 `cells`：该行的单元格文本（拷贝保存）。
#### `ListView::ColumnCount`（方法）

```cpp
SizeType ColumnCount() const noexcept
```

列数。

- 返回：已添加的列定义个数。
#### `ListView::RowCount`（方法）

```cpp
SizeType RowCount() const noexcept
```

行数。

- 返回：已添加的数据行个数。
#### `ListView::ColumnAt`（方法）

```cpp
const ListViewColumn* ColumnAt(SizeType index) const
```

按下标取列定义。

- 参数 `index`：列下标。
- 返回：列定义指针；越界返回 nullptr。
#### `ListView::SortByColumn`（方法）

```cpp
void SortByColumn(Int32 column, bool ascending)
```

按列排序（数值优先，其次字典序）；无效列取消排序状态。

- 参数 `column`：列下标；负数表示取消排序。
- 参数 `ascending`：是否升序。
#### `ListView::CellAt`（方法）

```cpp
static String CellAt(const Collections::List<String>& cells, SizeType column)
```

取一行中指定列的单元格（缺失为空串）。

- 参数 `cells`：行。
- 参数 `column`：列下标。
- 返回：单元格文本。
#### `ListView::CellLess`（方法）

```cpp
static bool CellLess(const String& left, const String& right)
```

单元格比较：两侧都是数值时按数值，否则按字典序。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：左值更小返回 true。
#### `ListView::TryParseNumber`（方法）

```cpp
static bool TryParseNumber(const String& text, Float64& value)
```

整串解析为浮点数（前后不允许残留字符）。

- 参数 `text`：文本。
- 参数 `value`：输出值。
- 返回：解析成功返回 true。
#### `ListView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与方向键选择。

- 返回：恒为 true。
#### `ListView::PageRows`（方法）

```cpp
Int32 PageRows() const noexcept
```

一页可显示的数据行数（按当前高度与表头计算，至少 1）。

- 返回：PageUp/PageDown 的步长。
#### `ListView::SelectRow`（方法）

```cpp
bool SelectRow(Int32 index)
```

选中指定行（越界钳制；无数据行时清除选中）。

- 参数 `index`：行下标。
- 返回：选中发生变化返回 true；同一行重复选中不回调。
#### `ListView::ClearSelection`（方法）

```cpp
bool ClearSelection()
```

清除选中（-1）；已有选中时回调一次。

- 返回：选中发生变化返回 true。
#### `ListView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下移动、Home/End 首末行、PageUp/PageDown 翻页、Esc 清除选中。 未选中时按下键选第一行、按上键选最后一行。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ListView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度为各列宽之和，高度为表头 + 全部数据行。

- 参数 `available`：父级给出的可用空间（本控件只看宽度上限）。
- 返回：内容期望尺寸。
#### `ListView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：全部内容自绘，没有子元素需要分配矩形。

- 参数 `rect`：本控件的最终矩形。
#### `ListView::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：表头（背景 + 竖分隔线 + 文本）、数据行（交替底色 / 选中高亮 + 按列裁剪的文本），最后补一条表头下边线与各列竖线。

- 参数 `context`：渲染上下文。
#### `ListView::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：点表头按列触发 `HeaderClicked`；点数据行选中该行并触发 `SelectionChanged`；点行区之外则取消选中。

- 参数 `args`：鼠标事件参数。
- 返回：左键按下时返回 true。
## ASL/Gui/GuiNotificationCenter.h

#### `NotificationSeverity`（类型）

```cpp
enum class NotificationSeverity : UInt8 {
```

通知严重级别。

#### `Info`（枚举值）

```cpp
Info = 0
```

普通信息。

#### `Success`（枚举值）

```cpp
Success = 1
```

成功。

#### `Warning`（枚举值）

```cpp
Warning = 2
```

警告。

#### `Error`（枚举值）

```cpp
Error = 3
```

错误。

#### `NotificationPlacement`（类型）

```cpp
enum class NotificationPlacement : UInt8 {
```

通知堆叠位置。

#### `TopRight`（枚举值）

```cpp
TopRight = 0
```

右上角。

#### `TopLeft`（枚举值）

```cpp
TopLeft = 1
```

左上角。

#### `BottomRight`（枚举值）

```cpp
BottomRight = 2
```

右下角。

#### `BottomLeft`（枚举值）

```cpp
BottomLeft = 3
```

左下角。

#### `NotificationItem`（类型）

```cpp
struct NotificationItem {
```

一条通知。

#### `NotificationItem::Id`（字段）

```cpp
String Id
```

标识（用于去重与关闭；可为空）。

#### `NotificationItem::Title`（字段）

```cpp
String Title
```

标题。

#### `NotificationItem::Message`（字段）

```cpp
String Message
```

正文（可为空）。

#### `NotificationItem::Severity`（字段）

```cpp
NotificationSeverity Severity = NotificationSeverity::Info
```

严重级别。

#### `NotificationItem::DurationMs`（字段）

```cpp
Int32 DurationMs = 4000
```

存活毫秒数；0 表示常驻不自动关闭。

#### `NotificationItem::CreatedMs`（字段）

```cpp
Int64 CreatedMs
```

创建时刻（毫秒，由调用方时钟提供）。

#### `NotificationCenter`（类型）

```cpp
class NotificationCenter final : public UiElement {
```

通知中心控件。

#### `NotificationCenter::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `NotificationCenter::Items`（字段）

```cpp
Collections::List<NotificationItem> Items
```

全部通知（新通知在末尾）。

#### `NotificationCenter::Placement`（字段）

```cpp
NotificationPlacement Placement = NotificationPlacement::TopRight
```

堆叠位置。

#### `NotificationCenter::MaxVisible`（字段）

```cpp
Int32 MaxVisible = 3
```

最多同时显示/保留的条数。

#### `NotificationCenter::ItemWidth`（字段）

```cpp
Int32 ItemWidth = 320
```

单条宽度。

#### `NotificationCenter::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 72
```

单条高度。

#### `NotificationCenter::Spacing`（字段）

```cpp
Int32 Spacing = 8
```

卡片间距。

#### `NotificationCenter::EdgeMargin`（字段）

```cpp
Int32 EdgeMargin = 16
```

与控件边缘的留白。

#### `NotificationCenter::CloseSize`（字段）

```cpp
Int32 CloseSize = 16
```

关闭按钮边长。

#### `NotificationCenter::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

选中项（-1 = 无）。

#### `NotificationCenter::FromArgb`（方法）

```cpp
Drawing::Color CardBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

卡片底色。

#### `NotificationCenter::FromArgb`（方法）

```cpp
Drawing::Color CardBorder = Drawing::Color::FromArgb(0xFFE0E0E0u)
```

卡片边框颜色。

#### `NotificationCenter::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202124u)
```

标题文字颜色。

#### `NotificationCenter::FromArgb`（方法）

```cpp
Drawing::Color MessageColor = Drawing::Color::FromArgb(0xFF5F6368u)
```

正文文字颜色。

#### `NotificationCenter::FromArgb`（方法）

```cpp
Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFF808080u)
```

关闭按钮颜色。

#### `NotificationCenter::FromArgb`（方法）

```cpp
Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF1A73E8u)
```

选中/悬停时的边框颜色。

#### `NotificationCenter::void`（方法）

```cpp
DelegateList<void(NotificationCenter&, Int32)> NotificationShown
```

新通知出现通知（下标）。

#### `NotificationCenter::void`（方法）

```cpp
DelegateList<void(NotificationCenter&, StringView)> NotificationDismissed
```

通知关闭通知（Id 可能为空）。

#### `NotificationCenter::void`（方法）

```cpp
DelegateList<void(NotificationCenter&, Int32)> Activated
```

点击卡片正文（非关闭按钮）通知。

#### `NotificationCenter::AccentFor`（方法）

```cpp
static Drawing::Color AccentFor(NotificationSeverity severity) noexcept
```

按级别取强调色。

- 参数 `severity`：级别。
- 返回：颜色。
#### `NotificationCenter::Notify`（方法）

```cpp
Int32 Notify(StringView title, StringView message, NotificationSeverity severity = NotificationSeverity::Info, Int32 durationMs = 4000, StringView id = StringView(), Int64 nowMs = 0)
```

推送一条通知；同 Id 存在时更新并重置计时。

- 参数 `title`：标题。
- 参数 `message`：正文。
- 参数 `severity`：级别。
- 参数 `durationMs`：存活毫秒；0 表示常驻。
- 参数 `id`：标识，可为空。
- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：该通知在 Items 中的下标。
#### `NotificationCenter::IndexOfId`（方法）

```cpp
Int32 IndexOfId(StringView id) const
```

按 Id 查找下标。

- 参数 `id`：标识。
- 返回：下标；未找到返回 -1。
#### `NotificationCenter::Dismiss`（方法）

```cpp
bool Dismiss(Int32 index)
```

关闭指定下标。

- 参数 `index`：下标。
- 返回：关闭成功返回 true。
#### `NotificationCenter::DismissById`（方法）

```cpp
bool DismissById(StringView id)
```

按 Id 关闭。

- 参数 `id`：标识。
- 返回：关闭成功返回 true。
#### `NotificationCenter::DismissAll`（方法）

```cpp
void DismissAll()
```

关闭全部通知。

#### `NotificationCenter::Update`（方法）

```cpp
Int32 Update(Int64 nowMs)
```

按时刻清理过期通知。

- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：关闭的条数。
#### `NotificationCenter::Count`（方法）

```cpp
Int32 Count() const noexcept
```

通知总条数。

- 返回：条数。
#### `NotificationCenter::ItemAt`（方法）

```cpp
const NotificationItem* ItemAt(Int32 index) const
```

取通知。

- 参数 `index`：下标。
- 返回：指针；越界返回 nullptr。
#### `NotificationCenter::VisibleCount`（方法）

```cpp
Int32 VisibleCount() const noexcept
```

当前可见条数（受 MaxVisible 限制）。

- 返回：条数。
#### `NotificationCenter::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 position) const noexcept
```

第 position 条（从最新开始计数）的矩形。

- 参数 `position`：0 = 最新一条。
- 返回：矩形；越界返回空矩形。
#### `NotificationCenter::CloseRect`（方法）

```cpp
UiRect CloseRect(Int32 position) const noexcept
```

第 position 条的关闭按钮矩形。

- 参数 `position`：0 = 最新一条。
- 返回：矩形；越界返回空矩形。
#### `NotificationCenter::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：所有通知堆叠后的尺寸。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `NotificationCenter::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录矩形并钳制选中。

- 参数 `rect`：最终矩形。
#### `NotificationCenter::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：通知区域内命中自身。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `NotificationCenter::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：堆叠卡片、级别色条、标题、正文与关闭按钮。

- 参数 `context`：渲染上下文。
#### `NotificationCenter::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：关闭按钮关闭，其余区域激活。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `NotificationCenter::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下/Home/End 选择，Enter 激活，Delete/Escape 关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
## ASL/Gui/GuiOverlays.h

#### `Toast`（类型）

```cpp
class Toast final : public UiElement {
```

自动消失通知。

#### `Toast::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Toast::Severity`（字段）

```cpp
GuiSeverity Severity = GuiSeverity::Info
```

级别。

#### `Toast::Message`（字段）

```cpp
String Message
```

文本。

#### `Toast::IsOpen`（字段）

```cpp
bool IsOpen = true
```

是否显示。

#### `Toast::ShowClose`（字段）

```cpp
bool ShowClose = true
```

是否显示关闭按钮。

#### `Toast::Duration`（字段）

```cpp
double Duration = 3.0
```

显示时长（秒）。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u)
```

背景色。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

文本色。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

关闭按钮颜色。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color InfoColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

信息级颜色。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu)
```

成功级颜色。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color WarningColor = Drawing::Color::FromArgb(0xFFF59E0Bu)
```

警告级颜色。

#### `Toast::FromArgb`（方法）

```cpp
Drawing::Color ErrorColor = Drawing::Color::FromArgb(0xFFEF4444u)
```

错误级颜色。

#### `Toast::ClosedToken`（别名）

```cpp
using ClosedToken = DelegateList<void(Toast&)>::Token
```

别名 `ClosedToken`：等价于声明中的目标类型。

#### `Toast::AddClosedHandler`（方法）

```cpp
ClosedToken AddClosedHandler(const Delegate<void(Toast&)>& handler)
```

订阅关闭。

- 参数 `handler`：回调。
- 返回：移除令牌。
#### `Toast::RemoveClosedHandler`（方法）

```cpp
bool RemoveClosedHandler(ClosedToken token)
```

取消关闭订阅。

- 参数 `token`：AddClosedHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `Toast::Show`（方法）

```cpp
void Show(const String& message, double seconds)
```

重新显示并重置剩余时间。

- 参数 `message`：文本。
- 参数 `seconds`：显示时长（秒，负值按 0）。
#### `Toast::Close`（方法）

```cpp
void Close()
```

立即关闭并通知。

#### `Toast::Remaining`（方法）

```cpp
double Remaining() const noexcept
```

剩余时间（秒）。

#### `Toast::Advance`（方法）

```cpp
void Advance(double deltaSeconds)
```

推进倒计时。

- 参数 `deltaSeconds`：增量（秒，负值忽略）。
#### `Toast::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（背景）。

#### `Toast::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（文本）。

#### `Toast::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：图标 + 文本 + 关闭按钮。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Toast::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染通知条。

#### `Toast::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录关闭按钮按压。

#### `Toast::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：在关闭按钮内完成关闭。

#### `ModalDialog`（类型）

```cpp
class ModalDialog final : public UiElement {
```

模态对话框。

#### `ModalDialog::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ModalDialog::Title`（字段）

```cpp
String Title
```

标题。

#### `ModalDialog::Message`（字段）

```cpp
String Message
```

正文。

#### `ModalDialog::String`（方法）

```cpp
String ConfirmText = String("OK")
```

确认按钮文本。

#### `ModalDialog::String`（方法）

```cpp
String CancelText = String("Cancel")
```

取消按钮文本。

#### `ModalDialog::ShowCancel`（字段）

```cpp
bool ShowCancel = true
```

是否显示取消按钮。

#### `ModalDialog::IsOpen`（字段）

```cpp
bool IsOpen = false
```

是否打开。

#### `ModalDialog::FromArgb`（方法）

```cpp
Drawing::Color ScrimColor = Drawing::Color::FromArgb(0x99000000u)
```

遮罩颜色。

#### `ModalDialog::FromArgb`（方法）

```cpp
Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u)
```

对话框背景。

#### `ModalDialog::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

标题颜色。

#### `ModalDialog::FromArgb`（方法）

```cpp
Drawing::Color MessageColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

正文颜色。

#### `ModalDialog::FromArgb`（方法）

```cpp
Drawing::Color ConfirmColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

确认按钮颜色。

#### `ModalDialog::FromArgb`（方法）

```cpp
Drawing::Color CancelBorder = Drawing::Color::FromArgb(0xFF3F3F46u)
```

取消按钮边框。

#### `ModalDialog::ButtonTextColor`（字段）

```cpp
Drawing::Color ButtonTextColor = Drawing::Color::White
```

按钮文本色。

#### `ModalDialog::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 12
```

圆角。

#### `ModalDialog::ResultToken`（别名）

```cpp
using ResultToken = DelegateList<void(ModalDialog&, bool)>::Token
```

别名 `ResultToken`：等价于声明中的目标类型。

#### `ModalDialog::AddResultHandler`（方法）

```cpp
ResultToken AddResultHandler( const Delegate<void(ModalDialog&, bool)>& handler)
```

订阅结果（true = 确认，false = 取消）。

- 参数 `handler`：回调。
- 返回：移除令牌。
#### `ModalDialog::RemoveResultHandler`（方法）

```cpp
bool RemoveResultHandler(ResultToken token)
```

取消结果订阅。

- 参数 `token`：AddResultHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `ModalDialog::Open`（方法）

```cpp
void Open()
```

打开对话框。

#### `ModalDialog::Close`（方法）

```cpp
void Close(bool confirmed)
```

关闭对话框并通知结果。

- 参数 `confirmed`：是否确认。
#### `ModalDialog::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（确认按钮）。

#### `ModalDialog::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（对话框背景/取消边框）。

#### `ModalDialog::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（标题）。

#### `ModalDialog::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：打开时固定 320×180，关闭时为 0。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ModalDialog::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染遮罩与居中对话框。

#### `ModalDialog::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：打开后可用 Enter/Esc 返回结果。

- 返回：恒为 true。
#### `ModalDialog::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：Enter 确认，Esc 取消（无取消按钮时按取消结果关闭）。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `ModalDialog::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录按钮按压。

#### `ModalDialog::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：点击同一按钮时返回结果并关闭。

#### `ToastHost`（类型）

```cpp
class ToastHost final : public UiElement {
```

通知宿主：按四角堆叠多条 Toast，自动移除到期通知并路由鼠标。

#### `ToastHost::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ToastHost::PlacementMode`（类型）

```cpp
enum class PlacementMode : UInt8 {
```

堆叠方位。

#### `ToastHost::TopRight`（枚举值）

```cpp
TopRight
```

右上。

#### `ToastHost::TopLeft`（枚举值）

```cpp
TopLeft
```

左上。

#### `ToastHost::BottomRight`（枚举值）

```cpp
BottomRight
```

右下。

#### `ToastHost::BottomLeft`（枚举值）

```cpp
BottomLeft
```

左下。

#### `ToastHost::Placement`（字段）

```cpp
PlacementMode Placement = PlacementMode::TopRight
```

堆叠方位（默认右上）。

#### `ToastHost::Spacing`（字段）

```cpp
Int32 Spacing = 8
```

通知间距。

#### `ToastHost::EdgeMargin`（字段）

```cpp
Int32 EdgeMargin = 12
```

与宿主边缘的留白。

#### `ToastHost::MaxToasts`（字段）

```cpp
SizeType MaxToasts = 5
```

同时保留的最大通知数（超出时删除最旧的）。

#### `ToastHost::ToastHost`（方法）

```cpp
ToastHost()
```

构造：浮层可溢出自身矩形。

#### `ToastHost::~ToastHost`（方法）

```cpp
~ToastHost() override
```

析构：释放全部通知。

#### `ToastHost::ToastHost`（方法）

```cpp
ToastHost(const ToastHost&)
```

构造 `ToastHost`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ToastHost&`。
#### `ToastHost::operator`（方法）

```cpp
ToastHost& operator=(const ToastHost&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ToastHost&`。
- 返回：操作结果。
#### `ToastHost::Show`（方法）

```cpp
Toast* Show(const String& message, GuiSeverity severity = GuiSeverity::Info, double seconds = 3.0)
```

创建并显示一条通知。

- 参数 `message`：文本。
- 参数 `severity`：级别。
- 参数 `seconds`：显示时长（秒）。
- 返回：新建通知（所有权归宿主）。
#### `ToastHost::Add`（方法）

```cpp
void Add(Toast* toast)
```

接管一条通知（所有权移交宿主）。

- 参数 `toast`：通知；为空时忽略。
#### `ToastHost::Advance`（方法）

```cpp
void Advance(double deltaSeconds)
```

推进全部通知倒计时并移除已关闭项。

- 参数 `deltaSeconds`：增量（秒）。
#### `ToastHost::Clear`（方法）

```cpp
void Clear()
```

释放全部通知。

#### `ToastHost::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前通知数量。

#### `ToastHost::At`（方法）

```cpp
Toast* At(SizeType index) const
```

按下标取通知。

- 参数 `index`：下标。
- 返回：通知指针；越界返回 nullptr。
#### `ToastHost::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取最宽通知，高度为全部通知之和。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `ToastHost::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：按方位逐条堆叠。

- 参数 `rect`：本控件矩形。
#### `ToastHost::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染全部通知。

- 参数 `context`：渲染上下文。
#### `ToastHost::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：通知优先于宿主自身。

- 参数 `point`：表面坐标。
- 返回：命中的通知或宿主。
## ASL/Gui/GuiPrimitives.h

#### `UiSize`（类型）

```cpp
struct UiSize {
```

整数尺寸。

#### `UiSize::Width`（字段）

```cpp
Int32 Width
```

宽。

#### `UiSize::Height`（字段）

```cpp
Int32 Height
```

高。

#### `UiSize::UiSize`（方法）

```cpp
constexpr UiSize() noexcept
```

提供 `UiSize` 相关的功能；具体语义见实现。

#### `UiSize::UiSize`（方法）

```cpp
constexpr UiSize(Int32 width, Int32 height) noexcept : Width(width) , Height(height)
```

提供 `UiSize` 相关的功能；具体语义见实现。

- 参数 `width`：宽。
- 参数 `height`：高。
#### `UiSize::operator`（方法）

```cpp
constexpr bool operator==(const UiSize& other) const noexcept
```

相等比较。

#### `UiPoint`（类型）

```cpp
struct UiPoint {
```

整数坐标点。

#### `UiPoint::X`（字段）

```cpp
Int32 X
```

X。

#### `UiPoint::Y`（字段）

```cpp
Int32 Y
```

Y。

#### `UiPoint::UiPoint`（方法）

```cpp
constexpr UiPoint() noexcept
```

提供 `UiPoint` 相关的功能；具体语义见实现。

#### `UiPoint::UiPoint`（方法）

```cpp
constexpr UiPoint(Int32 x, Int32 y) noexcept : X(x) , Y(y)
```

提供 `UiPoint` 相关的功能；具体语义见实现。

- 参数 `x`：X。
- 参数 `y`：Y。
#### `UiPoint::operator`（方法）

```cpp
constexpr bool operator==(const UiPoint& other) const noexcept
```

相等比较。

#### `UiRect`（类型）

```cpp
struct UiRect {
```

整数矩形（X/Y 为左上角）。

#### `UiRect::X`（字段）

```cpp
Int32 X
```

X。

#### `UiRect::Y`（字段）

```cpp
Int32 Y
```

Y。

#### `UiRect::Width`（字段）

```cpp
Int32 Width
```

宽。

#### `UiRect::Height`（字段）

```cpp
Int32 Height
```

高。

#### `UiRect::UiRect`（方法）

```cpp
constexpr UiRect() noexcept
```

提供 `UiRect` 相关的功能；具体语义见实现。

#### `UiRect::UiRect`（方法）

```cpp
constexpr UiRect(Int32 x, Int32 y, Int32 width, Int32 height) noexcept : X(x) , Y(y) , Width(width) , Height(height)
```

提供 `UiRect` 相关的功能；具体语义见实现。

- 参数 `x`：X。
- 参数 `y`：Y。
- 参数 `width`：宽。
- 参数 `height`：高。
#### `UiRect::operator`（方法）

```cpp
constexpr bool operator==(const UiRect& other) const noexcept
```

相等比较（四个分量全等）。

- 参数 `other`：另一个矩形。
- 返回：完全相同时返回 true。
#### `UiRect::operator`（方法）

```cpp
constexpr bool operator!=(const UiRect& other) const noexcept
```

不等比较。

- 参数 `other`：另一个矩形。
- 返回：任一分量不同时返回 true。
#### `UiRect::Contains`（方法）

```cpp
constexpr bool Contains(const UiPoint& point) const noexcept
```

是否包含点（含右/下边界内）。

- 参数 `point`：点。
- 返回：包含时 true。
#### `UiRect::Intersect`（方法）

```cpp
constexpr UiRect Intersect(const UiRect& other) const noexcept
```

两矩形交集；不相交时结果为空（宽或高 ≤ 0）。

- 参数 `other`：另一矩形。
- 返回：交集。
#### `UiRect::Union`（方法）

```cpp
constexpr UiRect Union(const UiRect& other) const noexcept
```

两矩形并集（空矩形被忽略）。

- 参数 `other`：另一矩形。
- 返回：并集。
#### `UiRect::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

是否为空矩形。

- 返回：宽或高 ≤ 0 时 true。
#### `UiThickness`（类型）

```cpp
struct UiThickness {
```

四边厚度（margin / padding / border 宽度）。

#### `UiThickness::Left`（字段）

```cpp
Int32 Left
```

左。

#### `UiThickness::Top`（字段）

```cpp
Int32 Top
```

上。

#### `UiThickness::Right`（字段）

```cpp
Int32 Right
```

右。

#### `UiThickness::Bottom`（字段）

```cpp
Int32 Bottom
```

下。

#### `UiThickness::UiThickness`（方法）

```cpp
constexpr explicit UiThickness(Int32 all = 0) noexcept : Left(all) , Top(all) , Right(all) , Bottom(all)
```

成员 `UiThickness`（四边同值）。

- 参数 `all`：统一值。
#### `UiThickness::UiThickness`（方法）

```cpp
constexpr UiThickness(Int32 left, Int32 top, Int32 right, Int32 bottom) noexcept : Left(left) , Top(top) , Right(right) , Bottom(bottom)
```

提供 `UiThickness` 相关的功能；具体语义见实现。

- 参数 `left`：左。
- 参数 `top`：上。
- 参数 `right`：右。
- 参数 `bottom`：下。
#### `UiThickness::Horizontal`（方法）

```cpp
constexpr Int32 Horizontal() const noexcept
```

水平总厚度。

- 返回：左 + 右。
#### `UiThickness::Vertical`（方法）

```cpp
constexpr Int32 Vertical() const noexcept
```

垂直总厚度。

- 返回：上 + 下。
#### `UiOrientation`（类型）

```cpp
enum class UiOrientation : UInt8 {
```

面板方向。

#### `Horizontal`（枚举值）

```cpp
Horizontal
```

水平。

#### `Vertical`（枚举值）

```cpp
Vertical
```

垂直。

#### `UiTextAlignment`（类型）

```cpp
enum class UiTextAlignment : UInt8 {
```

文本框内文字的水平对齐。

#### `Left`（枚举值）

```cpp
Left
```

左对齐。

#### `Center`（枚举值）

```cpp
Center
```

居中。

#### `Right`（枚举值）

```cpp
Right
```

右对齐。

#### `UiHorizontalAlignment`（类型）

```cpp
enum class UiHorizontalAlignment : UInt8 {
```

水平对齐。

#### `Left`（枚举值）

```cpp
Left
```

靠左。

#### `Center`（枚举值）

```cpp
Center
```

居中。

#### `Right`（枚举值）

```cpp
Right
```

靠右。

#### `Stretch`（枚举值）

```cpp
Stretch
```

拉伸填满。

#### `UiVerticalAlignment`（类型）

```cpp
enum class UiVerticalAlignment : UInt8 {
```

垂直对齐。

#### `Top`（枚举值）

```cpp
Top
```

靠上。

#### `Center`（枚举值）

```cpp
Center
```

居中。

#### `Bottom`（枚举值）

```cpp
Bottom
```

靠下。

#### `Stretch`（枚举值）

```cpp
Stretch
```

拉伸填满。

#### `UiVisibility`（类型）

```cpp
enum class UiVisibility : UInt8 {
```

可见性（WPF 语义）。

#### `Visible`（枚举值）

```cpp
Visible
```

可见。

#### `Hidden`（枚举值）

```cpp
Hidden
```

隐藏（占位不绘制）。

#### `Collapsed`（枚举值）

```cpp
Collapsed
```

折叠（不占位不绘制）。

#### `UiKey`（类型）

```cpp
enum class UiKey : UInt8 {
```

键盘键位（UI 语义子集；字符输入经 Char 传递）。

#### `None`（枚举值）

```cpp
None
```

无。

#### `Backspace`（枚举值）

```cpp
Backspace
```

退格。

#### `Delete`（枚举值）

```cpp
Delete
```

删除。

#### `Left`（枚举值）

```cpp
Left
```

左。

#### `Right`（枚举值）

```cpp
Right
```

右。

#### `Up`（枚举值）

```cpp
Up
```

上。

#### `Down`（枚举值）

```cpp
Down
```

下。

#### `Home`（枚举值）

```cpp
Home
```

Home。

#### `End`（枚举值）

```cpp
End
```

End。

#### `Enter`（枚举值）

```cpp
Enter
```

回车。

#### `Escape`（枚举值）

```cpp
Escape
```

Esc。

#### `Tab`（枚举值）

```cpp
Tab
```

Tab。

#### `Space`（枚举值）

```cpp
Space
```

空格（容器类控件用来切换选中）。

#### `PageUp`（枚举值）

```cpp
PageUp
```

PageUp（长列表翻页）。

#### `PageDown`（枚举值）

```cpp
PageDown
```

PageDown。

#### `Insert`（枚举值）

```cpp
Insert
```

Insert。

#### `UiMouseButton`（类型）

```cpp
enum class UiMouseButton : UInt8 {
```

鼠标按键。

#### `None`（枚举值）

```cpp
None
```

无。

#### `Left`（枚举值）

```cpp
Left
```

左键。

#### `Right`（枚举值）

```cpp
Right
```

右键。

#### `Middle`（枚举值）

```cpp
Middle
```

中键。

#### `GuiModifierKeys`（类型）

```cpp
enum class GuiModifierKeys : UInt8 {
```

修饰键位标志（对应 WPF ModifierKeys）。

#### `None`（枚举值）

```cpp
None = 0
```

无修饰。

#### `Alt`（枚举值）

```cpp
Alt = 1
```

Alt。

#### `Control`（枚举值）

```cpp
Control = 2
```

Ctrl。

#### `Shift`（枚举值）

```cpp
Shift = 4
```

Shift。

#### `Windows`（枚举值）

```cpp
Windows = 8
```

Windows 键。

#### `operator`（方法）

```cpp
constexpr GuiModifierKeys operator|(GuiModifierKeys left, GuiModifierKeys right) noexcept
```

组合修饰键。

#### `HasModifier`（方法）

```cpp
constexpr bool HasModifier(GuiModifierKeys value, GuiModifierKeys flag) noexcept
```

是否包含某个修饰键。

#### `KeyGesture`（类型）

```cpp
struct KeyGesture {
```

按键手势。

#### `KeyGesture::Key`（字段）

```cpp
UiKey Key = UiKey::None
```

按键。

#### `KeyGesture::Modifiers`（字段）

```cpp
GuiModifierKeys Modifiers = GuiModifierKeys::None
```

修饰键。

#### `KeyGesture::KeyGesture`（方法）

```cpp
constexpr KeyGesture() noexcept
```

构造。

#### `KeyGesture::KeyGesture`（方法）

```cpp
constexpr KeyGesture(UiKey key, GuiModifierKeys modifiers = GuiModifierKeys::None) noexcept : Key(key) , Modifiers(modifiers)
```

按按键与修饰键构造。

- 参数 `key`：按键。
- 参数 `modifiers`：修饰键。
#### `KeyGesture::Matches`（方法）

```cpp
bool Matches(UiKey key, GuiModifierKeys modifiers) const noexcept
```

是否匹配一次按键（修饰键必须完全相等，与 WPF 一致）。

- 参数 `key`：实际按键。
- 参数 `modifiers`：实际修饰键。
- 返回：匹配返回 true。
#### `KeyGesture::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

手势是否有效。

#### `MouseGesture`（类型）

```cpp
struct MouseGesture {
```

鼠标手势（按键 + 修饰键）。

#### `MouseGesture::Button`（字段）

```cpp
UiMouseButton Button = UiMouseButton::None
```

鼠标键。

#### `MouseGesture::Modifiers`（字段）

```cpp
GuiModifierKeys Modifiers = GuiModifierKeys::None
```

修饰键。

#### `MouseGesture::Matches`（方法）

```cpp
bool Matches(UiMouseButton button, GuiModifierKeys modifiers) const noexcept
```

是否匹配。

#### `GuiCommand`（类型）

```cpp
class GuiCommand {
```

命令（对应 ICommand）。

#### `GuiCommand::GuiCommand`（方法）

```cpp
explicit GuiCommand(String name = String(), Delegate<void()> execute = nullptr, Delegate<bool()> canExecute = nullptr) : commandName(std::move(name)) , executeHandler(execute) , canExecuteHandler(canExecute)
```

构造命令。

- 参数 `name`：命令名（便于调试与菜单显示）。
- 参数 `execute`：执行回调。
- 参数 `canExecute`：可执行判定；为空时恒为 true。
#### `GuiCommand::Name`（方法）

```cpp
const String& Name() const noexcept
```

命令名。

#### `GuiCommand::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否挂了执行体（可绑定到控件）。

#### `GuiCommand::CanExecute`（方法）

```cpp
bool CanExecute() const
```

是否可执行。

- 返回：未设置判定时恒为 true。
#### `GuiCommand::Execute`（方法）

```cpp
bool Execute()
```

执行；不可执行时什么都不做。

- 返回：真正执行返回 true。
#### `GuiCommand::ChangedToken`（别名）

```cpp
using ChangedToken = DelegateList<void(GuiCommand&)>::Token
```

可执行状态变化的通知令牌。

#### `GuiCommand::AddCanExecuteChangedHandler`（方法）

```cpp
ChangedToken AddCanExecuteChangedHandler(const Delegate<void(GuiCommand&)>& handler)
```

订阅状态变化。

- 参数 `handler`：回调。
- 返回：解除订阅用的令牌。
#### `GuiCommand::RemoveCanExecuteChangedHandler`（方法）

```cpp
bool RemoveCanExecuteChangedHandler(ChangedToken token)
```

移除订阅。

- 参数 `token`：令牌。
- 返回：成功移除返回 true。
#### `GuiCommand::RaiseCanExecuteChanged`（方法）

```cpp
void RaiseCanExecuteChanged()
```

广播可执行状态变化（对应 CommandManager.InvalidateRequerySuggested）。

#### `GuiInputBinding`（类型）

```cpp
struct GuiInputBinding {
```

输入绑定：手势 → 命令。

#### `GuiInputBinding::Gesture`（字段）

```cpp
KeyGesture Gesture
```

按键手势。

#### `GuiInputBinding::Command`（字段）

```cpp
GuiCommand* Command = nullptr
```

目标命令（不持有引用）。

#### `GuiInputBinding::GuiInputBinding`（方法）

```cpp
GuiInputBinding()
```

构造。

#### `GuiInputBinding::GuiInputBinding`（方法）

```cpp
GuiInputBinding(const KeyGesture& gesture, GuiCommand* command) noexcept : Gesture(gesture) , Command(command)
```

按手势与命令构造。

- 参数 `gesture`：手势。
- 参数 `command`：命令。
#### `GuiInputBindingCollection`（类型）

```cpp
class GuiInputBindingCollection {
```

输入绑定集合。

#### `GuiInputBindingCollection::Add`（方法）

```cpp
void Add(const KeyGesture& gesture, GuiCommand* command)
```

添加绑定。

- 参数 `gesture`：手势。
- 参数 `command`：命令。
#### `GuiInputBindingCollection::Remove`（方法）

```cpp
bool Remove(const KeyGesture& gesture)
```

移除某个手势的绑定。

- 参数 `gesture`：手势。
- 返回：移除成功返回 true。
#### `GuiInputBindingCollection::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `GuiInputBindingCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

绑定数量。

#### `GuiInputBindingCollection::Find`（方法）

```cpp
GuiCommand* Find(const KeyGesture& gesture) const noexcept
```

按手势查找命令。

- 参数 `gesture`：手势。
- 返回：命令指针；未绑定返回 nullptr。
#### `GuiInputBindingCollection::TryInvoke`（方法）

```cpp
bool TryInvoke(UiKey key, GuiModifierKeys modifiers)
```

尝试按一次按键触发命令。

- 参数 `key`：按键。
- 参数 `modifiers`：修饰键。
- 返回：命中的命令执行成功返回 true。
#### `DragDropEffects`（类型）

```cpp
enum class DragDropEffects : UInt8 {
```

拖放效果（位标志，可组合）。

#### `None`（枚举值）

```cpp
None = 0
```

不接受。

#### `Copy`（枚举值）

```cpp
Copy = 1
```

复制。

#### `Move`（枚举值）

```cpp
Move = 2
```

移动。

#### `Link`（枚举值）

```cpp
Link = 4
```

建立链接。

#### `operator`（方法）

```cpp
constexpr DragDropEffects operator|(DragDropEffects left, DragDropEffects right) noexcept
```

组合拖放效果。

#### `HasDragEffect`（方法）

```cpp
constexpr bool HasDragEffect(DragDropEffects value, DragDropEffects flag) noexcept
```

是否包含某个效果。

#### `GuiDragData`（类型）

```cpp
struct GuiDragData {
```

拖拽携带的数据。

#### `GuiDragData::Text`（字段）

```cpp
String Text
```

文本载荷（列表项文本、文件路径等）。

#### `GuiDragData::String`（方法）

```cpp
String Format = String("text")
```

格式名（默认 "text"）。

#### `GuiDragData::Tag`（字段）

```cpp
void* Tag = nullptr
```

自定义标签（不参与所有权，调用方保证生命周期）。

#### `GuiDragData::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

数据是否有效（文本非空）。

#### `GuiDragEventArgs`（类型）

```cpp
struct GuiDragEventArgs {
```

拖放事件参数。

#### `GuiDragEventArgs::Position`（字段）

```cpp
UiPoint Position
```

表面坐标。

#### `GuiDragEventArgs::Data`（字段）

```cpp
const GuiDragData* Data = nullptr
```

拖拽数据。

#### `GuiDragEventArgs::AllowedEffects`（字段）

```cpp
DragDropEffects AllowedEffects = DragDropEffects::None
```

源允许的效果。

#### `GuiDragEventArgs::Effect`（字段）

```cpp
DragDropEffects Effect = DragDropEffects::None
```

目标接受的效果（Drop 时由目标决定）。

#### `GuiFont`（类型）

```cpp
class GuiFont final {
```

内嵌位图字体。

#### `GuiFont::GlyphWidth`（字段）

```cpp
static constexpr Int32 GlyphWidth = 5
```

字形宽度（像素，不含字间距）。

#### `GuiFont::GlyphHeight`（字段）

```cpp
static constexpr Int32 GlyphHeight = 7
```

字形高度（像素）。

#### `GuiFont::Advance`（字段）

```cpp
static constexpr Int32 Advance = 6
```

字符步进（含 1 像素间距）。

#### `GuiFont::LineHeight`（字段）

```cpp
static constexpr Int32 LineHeight = 10
```

行高（缩放 1 倍）。

#### `GuiFont::FirstChar`（字段）

```cpp
static constexpr char FirstChar = 0x20
```

可打印 ASCII 区间起点（空格）。

#### `GuiFont::LastChar`（字段）

```cpp
static constexpr char LastChar = 0x7E
```

可打印 ASCII 区间终点（~）。

#### `GuiFont::GuiFont`（方法）

```cpp
GuiFont()
```

禁用实例化，字体度量都是静态函数。

#### `GuiFont::Glyph`（方法）

```cpp
static const UInt8* Glyph(char character) noexcept
```

取字形行位图（7 行，每行低 5 位有效，从高位到低位是左到右）。

- 参数 `character`：字符（超出可打印范围按 '?' 处理）。
- 返回：7 行位图指针（常量静态数据）。
#### `GuiFont::MeasureWidth`（方法）

```cpp
static Int32 MeasureWidth(const StringView& text, Int32 scale = 1) noexcept
```

测量文本宽度（scale 为整数倍缩放）。

- 参数 `text`：文本。
- 参数 `scale`：缩放倍数（≥1）。
- 返回：宽度像素。
#### `GuiFont::MeasureHeight`（方法）

```cpp
static Int32 MeasureHeight(Int32 scale = 1) noexcept
```

测量文本高度。

- 参数 `scale`：缩放倍数（≥1）。
- 返回：高度像素。
#### `IGuiFontFace`（类型）

```cpp
class IGuiFontFace {
```

外部字体源（如系统 TrueType 字体）提供给软件光栅器的字形信息。

#### `IGuiFontFace::Glyph`（类型）

```cpp
struct Glyph {
```

单个字形的覆盖度位图与步进。

#### `IGuiFontFace::Glyph::Advance`（字段）

```cpp
Int32 Advance = 0; ///< 笔位置前进量（像素）
```

字段 `Advance`：保存所属类型的状态。

#### `IGuiFontFace::Glyph::Width`（字段）

```cpp
Int32 Width = 0; ///< 覆盖度宽度
```

字段 `Width`：保存所属类型的状态。

#### `IGuiFontFace::Glyph::Height`（字段）

```cpp
Int32 Height = 0; ///< 覆盖度高度
```

字段 `Height`：保存所属类型的状态。

#### `IGuiFontFace::Glyph::OffsetX`（字段）

```cpp
Int32 OffsetX = 0; ///< 相对笔位置的水平偏移
```

字段 `OffsetX`：保存所属类型的状态。

#### `IGuiFontFace::Glyph::OffsetY`（字段）

```cpp
Int32 OffsetY = 0; ///< 相对笔位置的垂直偏移（向下为正）
```

字段 `OffsetY`：保存所属类型的状态。

#### `IGuiFontFace::Glyph::Coverage`（字段）

```cpp
const Byte* Coverage = nullptr; ///< Width*Height，行跨度 Stride
```

字段 `Coverage`：保存所属类型的状态。

#### `IGuiFontFace::Glyph::Stride`（字段）

```cpp
Int32 Stride = 0; ///< 覆盖度行跨度（字节）
```

字段 `Stride`：保存所属类型的状态。

#### `IGuiFontFace::~IGuiFontFace`（方法）

```cpp
virtual ~IGuiFontFace()
```

函数 `~IGuiFontFace`：按参数完成对应操作。

- 返回：操作结果。
#### `IGuiFontFace::Ascent`（方法）

```cpp
virtual Int32 Ascent() const noexcept
```

基线以上的像素数。

#### `IGuiFontFace::LineHeight`（方法）

```cpp
virtual Int32 LineHeight() const noexcept
```

行高（像素）。

#### `IGuiFontFace::GetGlyph`（方法）

```cpp
virtual bool GetGlyph(UInt32 codePoint, Glyph& output) const
```

取字形覆盖度；找不到字形时返回 false，调用方回退到 '?'。

#### `IGuiFontFace::AtDpi`（方法）

```cpp
virtual const IGuiFontFace* AtDpi(Float32 dpi) const
```

取同一字体在指定 DPI 下的设备分辨率变体。

- 参数 `dpi`：目标 DPI（96 = 100%）。
- 返回：变体指针；无法重建时返回自身。
- 说明：High DPI 绘制用：控件里的自定义字体（等宽编辑器等）通常按 96 DPI 加载， 直接画到 2x 帧缓冲上会缩小一半。RenderContext 在绘制前调用本函数换成 按设备 DPI 栅格化的同一字体。内嵌点阵/自定义实现返回自身即可。
#### `IGuiFontFace::ForScale`（方法）

```cpp
virtual const IGuiFontFace* ForScale(Int32 scale) const
```

取适合整数倍放大的字体变体。

- 参数 `scale`：整数缩放倍数（≥1）。
- 返回：按目标像素尺寸栅格化的变体；无法重采样时返回自身。
- 说明：大字号文本必须换用按目标像素尺寸栅格化的字体：把 12 像素字形按整数块 放大只是最近邻拉伸，边缘会出现方块与锯齿，看起来就是「糊」。 内嵌点阵字体返回自身（它本来就只有一种尺寸）。
#### `DecodeUtf8CodePoint`（方法）

```cpp
inline UInt32 DecodeUtf8CodePoint(StringView text, SizeType& consumed) noexcept
```

从 UTF-8 视图读一个码点；非法序列消费 1 字节并返回 U+FFFD。

- 参数 `text`：UTF-8 文本。
- 参数 `consumed`：返回实际消费的字节数。
- 返回：Unicode 码点。
#### `IGuiRenderBackend`（类型）

```cpp
class IGuiRenderBackend {
```

可替换的绘制后端：软件 RenderContext 与 GPU 录制器共用同一组原语。

- 说明：方法签名与 RenderContext 一一对应；RenderContext 在有后端时把调用直接转发， 因此现有几十个控件无需任何改动即可走硬件渲染。
#### `IGuiRenderBackend::~IGuiRenderBackend`（方法）

```cpp
virtual ~IGuiRenderBackend()
```

函数 `~IGuiRenderBackend`：按参数完成对应操作。

- 返回：操作结果。
#### `IGuiRenderBackend::PushClip`（方法）

```cpp
virtual void PushClip(const UiRect& rect)
```

函数 `PushClip`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `IGuiRenderBackend::PopClip`（方法）

```cpp
virtual void PopClip()
```

函数 `PopClip`：按参数完成对应操作。

- 返回：操作结果。
#### `IGuiRenderBackend::FillRectangle`（方法）

```cpp
virtual void FillRectangle(const UiRect& rect, const Drawing::Color& color)
```

函数 `FillRectangle`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `IGuiRenderBackend::DrawRectangleOutline`（方法）

```cpp
virtual void DrawRectangleOutline(const UiRect& rect, const Drawing::Color& color)
```

函数 `DrawRectangleOutline`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillHorizontalLine`（方法）

```cpp
virtual void FillHorizontalLine(Int32 x, Int32 y, Int32 width, const Drawing::Color& color)
```

函数 `FillHorizontalLine`：按参数完成对应操作。

- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 参数 `width`：输入参数 `width`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `IGuiRenderBackend::DrawText`（方法）

```cpp
virtual Int32 DrawText(const StringView& text, Int32 x, Int32 y, const Drawing::Color& color, Int32 scale)
```

函数 `DrawText`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 参数 `color`：输入参数 `color`。
- 参数 `scale`：输入参数 `scale`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillRoundedRectangle`（方法）

```cpp
virtual void FillRoundedRectangle(const UiRect& rect, const Drawing::Color& color, Int32 radius)
```

函数 `FillRoundedRectangle`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillRoundedVerticalGradient`（方法）

```cpp
virtual void FillRoundedVerticalGradient(const UiRect& rect, const Drawing::Color& top, const Drawing::Color& bottom, Int32 radius)
```

函数 `FillRoundedVerticalGradient`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `top`：输入参数 `top`。
- 参数 `bottom`：输入参数 `bottom`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `IGuiRenderBackend::DrawRoundedRectangleOutline`（方法）

```cpp
virtual void DrawRoundedRectangleOutline(const UiRect& rect, const Drawing::Color& color, Int32 radius, Int32 thickness)
```

函数 `DrawRoundedRectangleOutline`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `thickness`：输入参数 `thickness`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillSoftShadow`（方法）

```cpp
virtual void FillSoftShadow(const UiRect& rect, const Drawing::Color& color, Int32 radius, Int32 offsetX, Int32 offsetY, Int32 layers)
```

函数 `FillSoftShadow`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `offsetX`：输入参数 `offsetX`。
- 参数 `offsetY`：输入参数 `offsetY`。
- 参数 `layers`：输入参数 `layers`。
- 返回：操作结果。
#### `IGuiRenderBackend::DrawLine`（方法）

```cpp
virtual void DrawLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1, const Drawing::Color& color)
```

函数 `DrawLine`：按参数完成对应操作。

- 参数 `x0`：输入参数 `x0`。
- 参数 `y0`：输入参数 `y0`。
- 参数 `x1`：输入参数 `x1`。
- 参数 `y1`：输入参数 `y1`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillEllipse`（方法）

```cpp
virtual void FillEllipse(const UiRect& rect, const Drawing::Color& color)
```

函数 `FillEllipse`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillVerticalGradient`（方法）

```cpp
virtual void FillVerticalGradient(const UiRect& rect, const Drawing::Color& top, const Drawing::Color& bottom)
```

函数 `FillVerticalGradient`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `top`：输入参数 `top`。
- 参数 `bottom`：输入参数 `bottom`。
- 返回：操作结果。
#### `IGuiRenderBackend::FillPolygon`（方法）

```cpp
virtual void FillPolygon(const UiPoint* points, SizeType count, const Drawing::Color& color)
```

函数 `FillPolygon`：按参数完成对应操作。

- 参数 `points`：输入参数 `points`。
- 参数 `count`：输入参数 `count`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `IGuiRenderBackend::DrawImage`（方法）

```cpp
virtual void DrawImage(const UiRect& rect, const UInt32* pixels, Int32 width, Int32 height, const Drawing::Color& tint)
```

函数 `DrawImage`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 参数 `pixels`：输入参数 `pixels`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `tint`：输入参数 `tint`。
- 返回：操作结果。
#### `GuiFontMetrics`（类型）

```cpp
class GuiFontMetrics {
```

文本度量：控件布局与绘制必须用同一套字体，否则量出来的宽度和画出来的不一致。

- 说明：控件里的「测量」发生在 MeasureOverride 里，签名里没有 RenderContext， 因此这里用一个进程级的当前字体：UiSurface::SetFontFace 时同步进来， 未设置系统字体时逐字节回落到内嵌 5×7 点阵（既有行为完全不变）。 一个进程只应有一个界面字体（WPF 也是这样：Application 级默认字体）。
#### `GuiFontMetrics::SetFace`（方法）

```cpp
static void SetFace(const IGuiFontFace* face) noexcept
```

设置当前界面字体（nullptr 表示用内嵌点阵）。

- 参数 `face`：字体指针，不持有引用。
#### `GuiFontMetrics::Face`（方法）

```cpp
static const IGuiFontFace* Face() noexcept
```

当前界面字体（可能为空）。

#### `GuiFontMetrics::MeasureWidth`（方法）

```cpp
static Int32 MeasureWidth(const StringView& text, Int32 scale = 1)
```

测量文本宽度（像素）。

- 参数 `text`：UTF-8 文本。
- 参数 `scale`：缩放倍数（≥1）。
- 返回：宽度像素。
#### `GuiFontMetrics::LineHeight`（方法）

```cpp
static Int32 LineHeight()
```

单行行高（像素）。

- 返回：行高。
#### `GuiFontMetrics::LineHeight`（方法）

```cpp
static Int32 LineHeight(Int32 scale)
```

指定缩放下的行高（用缩放变体，避免行高不成比例）。

- 参数 `scale`：缩放倍数（≥1）。
- 返回：行高像素。
#### `GuiFontMetrics::MeasureHeight`（方法）

```cpp
static Int32 MeasureHeight(Int32 scale = 1)
```

文本高度（行高 × 缩放）。

- 参数 `scale`：缩放倍数（≥1）。
- 返回：高度像素。
#### `GuiFontMetrics::GlyphHeight`（方法）

```cpp
static Int32 GlyphHeight()
```

字身高度（像素），用于垂直居中与插入点高度。

- 返回：字身高度。
#### `GuiFontMetrics::Baseline`（方法）

```cpp
static Int32 Baseline()
```

字身顶部到基线的距离，等于 Ascent。

- 返回：基线偏移。
#### `RenderContext`（类型）

```cpp
class RenderContext final {
```

渲染上下文：往 0xAARRGGBB 像素缓冲绘制，带裁剪栈。

#### `RenderContext::RenderContext`（方法）

```cpp
RenderContext(Imaging::Image<UInt32>& frame, const IGuiFontFace* font = nullptr, IGuiRenderBackend* backend = nullptr) noexcept : frame(frame) , clip(0, 0, static_cast<Int32>(frame.Width()), static_cast<Int32>(frame.Height())) , fontFace(font) , backend(backend)
```

提供 `RenderContext` 相关的功能；具体语义见实现。

- 参数 `frame`：目标像素缓冲（0xAARRGGBB）。
- 参数 `font`：外部字体源；nullptr 表示使用内嵌 5x7 点阵。
- 参数 `backend`：绘制后端；nullptr 表示软件光栅化。
#### `RenderContext::SetFontFace`（方法）

```cpp
void SetFontFace(const IGuiFontFace* font) noexcept
```

切换外部字体源；nullptr 回到内嵌点阵。

#### `RenderContext::SetBackend`（方法）

```cpp
void SetBackend(IGuiRenderBackend* value) noexcept
```

切换绘制后端；nullptr 回到软件光栅化。

#### `RenderContext::SetDeviceScale`（方法）

```cpp
void SetDeviceScale(Float32 scale) noexcept
```

设置逻辑像素到设备像素的缩放（High DPI；1 = 96 DPI）。

- 参数 `scale`：缩放倍数；≤0 时按 1 处理。
#### `RenderContext::DeviceScale`（方法）

```cpp
Float32 DeviceScale() const noexcept
```

当前设备像素缩放。

#### `RenderContext::TextDrawCount`（方法）

```cpp
UInt64 TextDrawCount() const noexcept
```

本帧文本绘制次数（性能观测）。

#### `RenderContext::PushViewScale`（方法）

```cpp
void PushViewScale(Float32 zoom, Int32 offsetX, Int32 offsetY)
```

压入子坐标变换（Viewbox 缩放）：x' = offset + x × zoom（叠加在当前变换上）。

- 参数 `zoom`：缩放倍数（整数更利于文字清晰）。
- 参数 `offsetX`：平移 X（父逻辑坐标）。
- 参数 `offsetY`：平移 Y。
#### `RenderContext::PopViewScale`（方法）

```cpp
void PopViewScale()
```

弹出子坐标变换。

#### `RenderContext::ViewScale`（方法）

```cpp
Float32 ViewScale() const noexcept
```

当前视图缩放（默认 1）。

#### `RenderContext::RenderOpacity`（方法）

```cpp
Float32 RenderOpacity() const noexcept
```

当前累计不透明度（0..1；由元素树在渲染时写入）。

#### `RenderContext::SetRenderOpacity`（方法）

```cpp
void SetRenderOpacity(Float32 value) noexcept
```

设置累计不透明度（0..1；软件混合与后端转发都会应用）。

- 参数 `value`：不透明度；≤0 全透明，≥1 不透明。
#### `RenderContext::Backend`（方法）

```cpp
IGuiRenderBackend* Backend() const noexcept
```

当前绘制后端。

#### `RenderContext::FontFace`（方法）

```cpp
const IGuiFontFace* FontFace() const noexcept
```

当前字体源（为空表示内嵌 5x7 点阵）。

#### `RenderContext::SetLogicalFontFace`（方法）

```cpp
void SetLogicalFontFace(const IGuiFontFace* face) noexcept
```

设置逻辑字体（布局度量用；High DPI 下与绘制字体分离）。

- 参数 `face`：96 DPI 逻辑字体；为空时回落到绘制字体。
#### `RenderContext::LogicalFontFace`（方法）

```cpp
const IGuiFontFace* LogicalFontFace() const noexcept
```

逻辑字体（控件在绘制阶段做度量/换行时使用）。

- 返回：逻辑字体；未设置时返回 FontFace()。
- 说明：2x 帧缓冲下 FontFace() 是按 192 DPI 栅格化的设备字体，直接拿它算 逻辑坐标会得到双倍宽度。换行、省略号、选区等“先量后画”的控件必须用本函数。
#### `RenderContext::Clip`（方法）

```cpp
const UiRect& Clip() const noexcept
```

当前裁剪矩形。

- 返回：裁剪矩形。
#### `RenderContext::IsClippedOut`（方法）

```cpp
bool IsClippedOut(const UiRect& rect) const
```

矩形是否完全在当前裁剪外（局部重绘时整棵子树可跳过）。

- 参数 `rect`：逻辑矩形。
- 返回：完全不可见返回 true。
#### `RenderContext::PushClip`（方法）

```cpp
void PushClip(const UiRect& rect)
```

压入裁剪矩形（与当前裁剪取交集）。

- 参数 `rect`：新裁剪矩形。
#### `RenderContext::PopClip`（方法）

```cpp
void PopClip()
```

弹出裁剪矩形。

#### `RenderContext::FillRectangle`（方法）

```cpp
void FillRectangle(const UiRect& rect, const Drawing::Color& color)
```

填充矩形（带裁剪；颜色 Alpha < 255 时做 alpha 混合）。

- 参数 `rect`：目标矩形。
- 参数 `color`：填充色。
#### `RenderContext::DrawRectangleOutline`（方法）

```cpp
void DrawRectangleOutline(const UiRect& rect, const Drawing::Color& color)
```

绘制矩形边框（1 像素宽）。

- 参数 `rect`：目标矩形。
- 参数 `color`：边框色。
#### `RenderContext::FillHorizontalLine`（方法）

```cpp
void FillHorizontalLine(Int32 x, Int32 y, Int32 width, const Drawing::Color& color)
```

填充一条水平线。

- 参数 `x`：起点。
- 参数 `y`：所在行。
- 参数 `width`：长度。
- 参数 `color`：颜色。
#### `RenderContext::TextAlphaTable`（方法）

```cpp
static const Byte* TextAlphaTable(bool lightOnDark) noexcept
```

文本 alpha 曲线表（按前景极性选择指数）。

- 参数 `lightOnDark`：前景是否比背景亮。
- 返回：256 项映射表。
#### `RenderContext::DrawTextWith`（方法）

```cpp
Int32 DrawTextWith(const IGuiFontFace* face, const StringView& text, Int32 x, Int32 y, const Drawing::Color& color, Int32 scale = 1)
```

用指定字体绘制文本（临时替换当前字体，返回后恢复）。

- 参数 `face`：字体；为空时等同于 DrawText。
- 参数 `text`：UTF-8 文本。
- 参数 `x`：起始笔位置 X。
- 参数 `y`：字形顶 Y。
- 参数 `color`：文本色。
- 参数 `scale`：缩放倍数（≥1）。
- 返回：终点 X。
- 说明：控件自带字体（例如编辑器用等宽字体）时必须走这里：只改测量不改绘制， 插入点和选区会与字形错位。硬件后端只有一张图集，GPU 路径仍以图集字体为准。
#### `RenderContext::DrawText`（方法）

```cpp
Int32 DrawText(const StringView& text, Int32 x, Int32 y, const Drawing::Color& color, Int32 scale = 1)
```

绘制文本（不裁剪行、受裁剪矩形约束；逐像素 alpha 混合）。

- 参数 `text`：文本（ASCII；其它字节按 '?' 绘制）。
- 参数 `x`：起点 X。
- 参数 `y`：起点 Y（字形顶）。
- 参数 `color`：文本色。
- 参数 `scale`：整数倍缩放（≥1）。
- 返回：绘制后的终点 X（下一个字符将绘制的位置）。
#### `RenderContext::FillRoundedRectangle`（方法）

```cpp
void FillRoundedRectangle(const UiRect& rect, const Drawing::Color& color, Int32 radius)
```

填充圆角矩形。

- 参数 `rect`：目标矩形。
- 参数 `color`：填充色（Alpha < 255 时混合）。
- 参数 `radius`：圆角半径（按短边的一半钳制；<= 0 等于普通矩形）。
- 说明：圆角按整像素近似：每行用圆方程算出左右内缩量，只填中间跨度。 圆角区域外的像素完全不动（保留已有内容），所以可以叠加在背景上。 半径与坐标运算走 64 位——rect 可以远大于帧缓冲（由裁剪决定真正落笔范围）， 用 32 位平方会在半径 > 46340 时溢出，导致整块圆角矩形被跳过。
#### `RenderContext::FillRoundedVerticalGradient`（方法）

```cpp
void FillRoundedVerticalGradient(const UiRect& rect, const Drawing::Color& top, const Drawing::Color& bottom, Int32 radius)
```

填充圆角垂直渐变（逐行插值 + 圆角内缩）。

- 参数 `rect`：目标矩形。
- 参数 `top`：顶部颜色。
- 参数 `bottom`：底部颜色。
- 参数 `radius`：圆角半径（按短边一半钳制）。
#### `RenderContext::DrawRoundedRectangleOutline`（方法）

```cpp
void DrawRoundedRectangleOutline(const UiRect& rect, const Drawing::Color& color, Int32 radius, Int32 thickness = 1)
```

绘制圆角矩形描边（按整像素近似，厚度 ≥1）。

- 参数 `rect`：外框矩形。
- 参数 `color`：描边色。
- 参数 `radius`：外圆角半径。
- 参数 `thickness`：描边厚度（像素）。
#### `RenderContext::FillSoftShadow`（方法）

```cpp
void FillSoftShadow(const UiRect& rect, const Drawing::Color& color, Int32 radius, Int32 offsetX, Int32 offsetY, Int32 layers = 6)
```

绘制多层柔和阴影（圆角 + 逐层扩张 + 递减 Alpha）。

- 参数 `rect`：内容矩形。
- 参数 `color`：阴影色（使用其 RGB 与 Alpha 上限）。
- 参数 `radius`：内容圆角半径。
- 参数 `offsetX`：水平偏移。
- 参数 `offsetY`：垂直偏移。
- 参数 `layers`：层数（1..16）。
#### `RenderContext::FillPolygon`（方法）

```cpp
void FillPolygon(const UiPoint* points, SizeType count, const Drawing::Color& color)
```

填充任意简单多边形（4× 垂直子采样抗锯齿，奇偶环绕规则）。

- 参数 `points`：顶点（屏幕坐标）。
- 参数 `count`：顶点数。
- 参数 `color`：填充色。
#### `RenderContext::DrawImage`（方法）

```cpp
void DrawImage(const UiRect& rect, const UInt32* pixels, Int32 width, Int32 height, const Drawing::Color& tint)
```

绘制图像（最近邻缩放 + 染色 + alpha 混合）。

- 参数 `rect`：目标矩形。
- 参数 `pixels`：源像素（0xAARRGGBB，行优先）。
- 参数 `width`：源宽。
- 参数 `height`：源高。
- 参数 `tint`：染色（与源色相乘；白色表示原样）。
#### `RenderContext::DrawLine`（方法）

```cpp
void DrawLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1, const Drawing::Color& color)
```

绘制一条 1 像素宽线段（Bresenham，含两端点）。

- 参数 `x0`：起点 X。
- 参数 `y0`：起点 Y。
- 参数 `x1`：终点 X。
- 参数 `y1`：终点 Y。
- 参数 `color`：颜色。
- 说明：先用 Liang–Barsky 把线段裁到当前裁剪矩形，再走 Bresenham。两件事由此保证： 一是 INT_MIN→INT_MAX 这类极端坐标不会让差值在 Int32 里溢出；二是循环步数 被裁剪框尺寸限制，不会因为一条几乎水平的超长线在可见区域外空转。
#### `RenderContext::FillEllipse`（方法）

```cpp
void FillEllipse(const UiRect& rect, const Drawing::Color& color)
```

填充椭圆（内切于给定矩形）。

- 参数 `rect`：外接矩形。
- 参数 `color`：填充色。
- 说明：逐行按椭圆方程计算跨度，边缘不做抗锯齿（与本模块整数像素风格一致）。
#### `RenderContext::FillEllipseAA`（方法）

```cpp
void FillEllipseAA(const UiRect& rect, const Drawing::Color& color)
```

抗锯齿椭圆（4x4 子采样覆盖率；High DPI 下按设备像素采样）。

- 参数 `rect`：外接矩形（逻辑坐标）。
- 参数 `color`：填充色。
- 说明：与 `FillEllipse` 的整数跨度不同，边缘像素按实际覆盖率与背景混合， 因此曲线不会出现阶梯。内部像素覆盖率为 100%，颜色保持纯色。 硬件后端没有覆盖率采样，退化为普通椭圆。
#### `RenderContext::FillRoundedRectangleAA`（方法）

```cpp
void FillRoundedRectangleAA(const UiRect& rect, const Drawing::Color& color, Int32 radius)
```

抗锯齿圆角矩形（角落按四分之一圆覆盖率混合）。

- 参数 `rect`：目标矩形（逻辑坐标）。
- 参数 `color`：填充色。
- 参数 `radius`：圆角半径（逻辑像素）。
#### `RenderContext::DrawLineAA`（方法）

```cpp
void DrawLineAA(Int32 x0, Int32 y0, Int32 x1, Int32 y1, const Drawing::Color& color)
```

抗锯齿直线（1 设备像素宽，按到线段的距离采样覆盖率）。

- 参数 `x0`：起点 X（逻辑）。
- 参数 `y0`：起点 Y。
- 参数 `x1`：终点 X。
- 参数 `y1`：终点 Y。
- 参数 `color`：颜色。
#### `RenderContext::FillVerticalGradient`（方法）

```cpp
void FillVerticalGradient(const UiRect& rect, const Drawing::Color& top, const Drawing::Color& bottom)
```

垂直线性渐变填充。

- 参数 `rect`：目标矩形。
- 参数 `top`：顶边颜色。
- 参数 `bottom`：底边颜色。
- 说明：逐行线性插值（含 Alpha），每行内部是纯色，因此长条渐变会出现轻微色带。
## ASL/Gui/GuiProgressMore.h

#### `Skeleton`（类型）

```cpp
class Skeleton final : public UiElement {
```

多行骨架占位。

#### `Skeleton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Skeleton::Lines`（字段）

```cpp
Int32 Lines = 3
```

行数。

#### `Skeleton::LineHeight`（字段）

```cpp
Int32 LineHeight = 10
```

行高。

#### `Skeleton::Gap`（字段）

```cpp
Int32 Gap = 8
```

行间距。

#### `Skeleton::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 4
```

行圆角。

#### `Skeleton::FromArgb`（方法）

```cpp
Drawing::Color BaseColor = Drawing::Color::FromArgb(0xFF2D2D30u)
```

底色。

#### `Skeleton::FromArgb`（方法）

```cpp
Drawing::Color HighlightColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

高光色。

#### `Skeleton::Speed`（字段）

```cpp
double Speed = 0.4
```

高光移动速度（周期数/秒）。

#### `Skeleton::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（底色）。

#### `Skeleton::Phase`（方法）

```cpp
double Phase() const noexcept
```

当前高光相位（0..1）。

#### `Skeleton::Reset`（方法）

```cpp
void Reset() noexcept
```

重置高光相位。

#### `Skeleton::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进高光。

- 参数 `deltaSeconds`：增量（秒，负值忽略）。
#### `Skeleton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 240 宽，高度由行数与行高决定。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Skeleton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染骨架条与高光。

#### `BusySpinner`（类型）

```cpp
class BusySpinner final : public UiElement {
```

旋转加载指示器。

#### `BusySpinner::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `BusySpinner::Thickness`（字段）

```cpp
Int32 Thickness = 3
```

环厚。

#### `BusySpinner::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

指示弧颜色。

#### `BusySpinner::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

轨道颜色（Transparent = 不绘制）。

#### `BusySpinner::SpeedDegrees`（字段）

```cpp
double SpeedDegrees = 360.0
```

旋转速度（度/秒）。

#### `BusySpinner::BusySpinner`（方法）

```cpp
BusySpinner()
```

构造 `BusySpinner`：按参数初始化实例。

#### `BusySpinner::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色。

#### `BusySpinner::AngleDegrees`（方法）

```cpp
double AngleDegrees() const noexcept
```

当前角度（度，0..360）。

#### `BusySpinner::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进旋转。

- 参数 `deltaSeconds`：增量（秒，负值忽略）。
#### `BusySpinner::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 24×24。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `BusySpinner::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

逐像素绘制圆弧。

#### `StepIndicator`（类型）

```cpp
class StepIndicator final : public UiElement {
```

横向步骤条。

#### `StepIndicator::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `StepIndicator::Steps`（字段）

```cpp
std::vector<String> Steps
```

步骤标签。

#### `StepIndicator::CurrentStep`（字段）

```cpp
Int32 CurrentStep
```

当前步骤下标（0 起）。

#### `StepIndicator::Radius`（字段）

```cpp
Int32 Radius = 8
```

圆半径。

#### `StepIndicator::FromArgb`（方法）

```cpp
Drawing::Color CompletedColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

已完成/当前步骤颜色。

#### `StepIndicator::FromArgb`（方法）

```cpp
Drawing::Color PendingColor = Drawing::Color::FromArgb(0xFF3E3E42u)
```

待办步骤颜色。

#### `StepIndicator::FromArgb`（方法）

```cpp
Drawing::Color ConnectorColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

连接线颜色。

#### `StepIndicator::FromArgb`（方法）

```cpp
Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

普通标签颜色。

#### `StepIndicator::FromArgb`（方法）

```cpp
Drawing::Color CurrentLabelColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

当前标签颜色。

#### `StepIndicator::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

步骤序号/标签缩放。

#### `StepIndicator::StepToken`（别名）

```cpp
using StepToken = DelegateList<void(StepIndicator&, Int32)>::Token
```

别名 `StepToken`：等价于声明中的目标类型。

#### `StepIndicator::AddStepHandler`（方法）

```cpp
StepToken AddStepHandler( const Delegate<void(StepIndicator&, Int32)>& handler)
```

订阅步骤变化。

- 参数 `handler`：回调（控件引用 + 新下标）。
- 返回：移除令牌。
#### `StepIndicator::RemoveStepHandler`（方法）

```cpp
bool RemoveStepHandler(StepToken token)
```

取消步骤变化订阅。

- 参数 `token`：AddStepHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `StepIndicator::AddStep`（方法）

```cpp
void AddStep(const String& label)
```

追加步骤。

- 参数 `label`：标签。
#### `StepIndicator::Clear`（方法）

```cpp
void Clear()
```

清空步骤。

#### `StepIndicator::SetCurrentStep`（方法）

```cpp
void SetCurrentStep(Int32 index)
```

设置当前步骤并通知（越界钳制）。

- 参数 `index`：下标。
#### `StepIndicator::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（完成/当前）。

#### `StepIndicator::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（待办/连接线）。

#### `StepIndicator::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取步骤数 × 最小格宽，高度由圆与标签决定。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `StepIndicator::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染连接线、圆与标签。

#### `StepIndicator::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：无需悬停态，保留基类行为。

#### `StepIndicator::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录按键。

#### `StepIndicator::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：按点击的格子切步骤。

## ASL/Gui/GuiShapes.h

#### `GuiStretch`（类型）

```cpp
enum class GuiStretch : UInt8 {
```

图片拉伸模式（对应 WPF Stretch）。

#### `None`（枚举值）

```cpp
None
```

不缩放，按原始尺寸绘制（超出部分裁剪）。

#### `Fill`（枚举值）

```cpp
Fill
```

拉伸填满，忽略宽高比。

#### `Uniform`（枚举值）

```cpp
Uniform
```

等比缩放，完整显示（可能留白）。

#### `UniformToFill`（枚举值）

```cpp
UniformToFill
```

等比缩放，填满（可能裁剪）。

#### `Shape`（类型）

```cpp
class Shape : public UiElement {
```

形状基类。

#### `Shape::FromArgb`（方法）

```cpp
Drawing::Color Fill = Drawing::Color::FromArgb(0x00000000u)
```

填充色；完全透明表示不填充。

#### `Shape::FromArgb`（方法）

```cpp
Drawing::Color Stroke = Drawing::Color::FromArgb(0x00000000u)
```

描边色；完全透明表示不描边。

#### `Shape::StrokeThickness`（字段）

```cpp
Int32 StrokeThickness = 1
```

描边宽度（像素，≥0）。

#### `Shape::Transform`（字段）

```cpp
GuiTransform Transform
```

局部坐标到父坐标的变换。

#### `Shape::AntiAlias`（字段）

```cpp
bool AntiAlias = true
```

是否使用覆盖率抗锯齿（默认开启）。

- 说明：关闭后椭圆/圆角边缘回到整数跨度填充，适合像素画或与旧截图逐像素对齐。
#### `Shape::HasFill`（方法）

```cpp
bool HasFill() const noexcept
```

是否有可见填充。

#### `Shape::HasStroke`（方法）

```cpp
bool HasStroke() const noexcept
```

是否有可见描边。

#### `RectangleShape`（类型）

```cpp
class RectangleShape final : public Shape {
```

矩形（可带圆角）。

#### `RectangleShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RectangleShape::CornerRadius`（字段）

```cpp
Int32 CornerRadius
```

圆角半径（0 = 直角）。

#### `RectangleShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：使用显式尺寸，未指定时给 100×60。

#### `RectangleShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `EllipseShape`（类型）

```cpp
class EllipseShape final : public Shape {
```

椭圆。

#### `EllipseShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `EllipseShape::Segments`（字段）

```cpp
Int32 Segments = 32
```

多边形近似段数。

#### `EllipseShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量。

#### `EllipseShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `LineShape`（类型）

```cpp
class LineShape final : public Shape {
```

线段。

#### `LineShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `LineShape::X1`（字段）

```cpp
Int32 X1
```

起点坐标（相对元素左上角）。

#### `LineShape::Y1`（字段）

```cpp
Int32 Y1
```

起点 Y。

#### `LineShape::X2`（字段）

```cpp
Int32 X2 = -1
```

终点 X（-1 表示元素右下角）。

#### `LineShape::Y2`（字段）

```cpp
Int32 Y2 = -1
```

终点 Y（-1 表示元素右下角）。

#### `LineShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量。

#### `LineShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `PolygonShape`（类型）

```cpp
class PolygonShape final : public Shape {
```

多边形（填充 + 描边）。

#### `PolygonShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PolygonShape::Points`（字段）

```cpp
Collections::List<GuiPointF> Points
```

顶点（局部坐标）。

#### `PolygonShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：取顶点包围盒。

#### `PolygonShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `PolylineShape`（类型）

```cpp
class PolylineShape final : public Shape {
```

折线（只描边）。

#### `PolylineShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PolylineShape::Points`（字段）

```cpp
Collections::List<GuiPointF> Points
```

顶点（局部坐标）。

#### `PolylineShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量。

#### `PolylineShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `PathShape`（类型）

```cpp
class PathShape final : public Shape {
```

路径：支持 M/L/H/V/C/Q/Z（大小写皆可）的简版几何路径。

- 说明：仅支持单一路径数据字符串；不支持圆弧 A、圆弧参数化与填充规则切换。 曲线按固定 16 段展平，足够界面图标与装饰图形使用。
#### `PathShape::Data`（字段）

```cpp
String Data
```

路径数据（如 "M0,0 L100,0 L50,80 Z"）。

#### `PathShape::CurveSegments`（字段）

```cpp
Int32 CurveSegments = 16
```

每条曲线的展平段数。

#### `PathShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按路径点包围盒；解析失败时为 0×0。

#### `PathShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `ArcShape`（类型）

```cpp
class ArcShape final : public Shape {
```

圆弧：按起始角与扫掠角绘制椭圆弧（填充时闭合弦）。

#### `ArcShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ArcShape::StartAngle`（字段）

```cpp
double StartAngle = 0.0
```

起始角（度；0 = 3 点钟方向，顺时针为正）。

#### `ArcShape::SweepAngle`（字段）

```cpp
double SweepAngle = 90.0
```

扫掠角（度；自动钳制到 -360..360）。

#### `ArcShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 100×100。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `ArcShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染圆弧。

- 参数 `context`：渲染上下文。
#### `PieShape`（类型）

```cpp
class PieShape final : public Shape {
```

扇形：圆弧 + 中心点闭合，用于饼图/仪表。

#### `PieShape::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PieShape::StartAngle`（字段）

```cpp
double StartAngle = 0.0
```

起始角（度；0 = 3 点钟方向，顺时针为正）。

#### `PieShape::SweepAngle`（字段）

```cpp
double SweepAngle = 90.0
```

扫掠角（度；自动钳制到 -360..360）。

#### `PieShape::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 100×100。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `PieShape::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染扇形。

- 参数 `context`：渲染上下文。
#### `Image`（类型）

```cpp
class Image final : public UiElement {
```

图片控件（对应 WPF Image）。

#### `Image::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Image::Source`（字段）

```cpp
const Imaging::Image<UInt32>* Source = nullptr
```

图像源（0xAARRGGBB）；生命周期由调用方保证。

#### `Image::Stretch`（字段）

```cpp
GuiStretch Stretch = GuiStretch::Uniform
```

拉伸模式。

#### `Image::FromArgb`（方法）

```cpp
Drawing::Color Tint = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

染色（白 = 原样）。

#### `Image::Transform`（字段）

```cpp
GuiTransform Transform
```

仅支持缩放/平移；旋转与斜切会被忽略（软件采样器只能轴对齐）。

#### `Image::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：未指定尺寸时取源图尺寸。

#### `Image::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染。

#### `NinePatchImage`（类型）

```cpp
class NinePatchImage final : public UiElement {
```

九宫格图片：四角保持原尺寸，四边与中心随控件拉伸。

#### `NinePatchImage::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `NinePatchImage::Source`（字段）

```cpp
const Imaging::Image<UInt32>* Source = nullptr
```

图像源（0xAARRGGBB）；生命周期由调用方保证。

#### `NinePatchImage::Left`（字段）

```cpp
Int32 Left = 8
```

左侧边框宽度（源像素）。

#### `NinePatchImage::Top`（字段）

```cpp
Int32 Top = 8
```

上侧边框高度（源像素）。

#### `NinePatchImage::Right`（字段）

```cpp
Int32 Right = 8
```

右侧边框宽度（源像素）。

#### `NinePatchImage::Bottom`（字段）

```cpp
Int32 Bottom = 8
```

下侧边框高度（源像素）。

#### `NinePatchImage::FromArgb`（方法）

```cpp
Drawing::Color Tint = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

整体染色（白 = 原样）。

#### `NinePatchImage::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：未指定尺寸时取源图尺寸。

- 参数 `available`：可用空间。
- 返回：内容期望尺寸。
#### `NinePatchImage::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染九个切片（角落原尺寸，边与中心拉伸）。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiShell.h

#### `GuiSeverity`（类型）

```cpp
enum class GuiSeverity : UInt8 {
```

信息条级别。

#### `Info`（枚举值）

```cpp
Info
```

信息。

#### `Success`（枚举值）

```cpp
Success
```

成功。

#### `Warning`（枚举值）

```cpp
Warning
```

警告。

#### `Error`（枚举值）

```cpp
Error
```

错误。

#### `InfoBar`（类型）

```cpp
class InfoBar final : public UiElement {
```

信息横幅。

#### `InfoBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `InfoBar::Severity`（字段）

```cpp
GuiSeverity Severity = GuiSeverity::Info
```

级别。

#### `InfoBar::Text`（字段）

```cpp
String Text
```

主文本。

#### `InfoBar::Detail`（字段）

```cpp
String Detail
```

详情文本（空 = 不绘制）。

#### `InfoBar::IsOpen`（字段）

```cpp
bool IsOpen = true
```

是否展开。

#### `InfoBar::ShowClose`（字段）

```cpp
bool ShowClose = true
```

是否显示关闭按钮。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u)
```

背景色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

主文本色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color DetailColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

详情文本色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

关闭按钮颜色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color InfoColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

信息级颜色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu)
```

成功级颜色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color WarningColor = Drawing::Color::FromArgb(0xFFF59E0Bu)
```

警告级颜色。

#### `InfoBar::FromArgb`（方法）

```cpp
Drawing::Color ErrorColor = Drawing::Color::FromArgb(0xFFEF4444u)
```

错误级颜色。

#### `InfoBar::CloseToken`（别名）

```cpp
using CloseToken = DelegateList<void(InfoBar&)>::Token
```

别名 `CloseToken`：等价于声明中的目标类型。

#### `InfoBar::AddCloseHandler`（方法）

```cpp
CloseToken AddCloseHandler(const Delegate<void(InfoBar&)>& handler)
```

订阅关闭。

- 参数 `handler`：回调。
- 返回：移除令牌。
#### `InfoBar::RemoveCloseHandler`（方法）

```cpp
bool RemoveCloseHandler(CloseToken token)
```

取消关闭订阅。

- 参数 `token`：AddCloseHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `InfoBar::Close`（方法）

```cpp
void Close()
```

关闭信息条并通知。

#### `InfoBar::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（背景）。

#### `InfoBar::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（主文本）。

#### `InfoBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：图标 + 文本 + 关闭按钮。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `InfoBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染色条、图标、文本与关闭按钮。

#### `InfoBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录关闭按钮按压。

#### `InfoBar::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：在关闭按钮内完成关闭。

#### `BreadcrumbBar`（类型）

```cpp
class BreadcrumbBar final : public UiElement {
```

面包屑导航。

#### `BreadcrumbBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `BreadcrumbBar::Items`（字段）

```cpp
std::vector<String> Items
```

条目文本。

#### `BreadcrumbBar::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 无）。

#### `BreadcrumbBar::String`（方法）

```cpp
String Separator = String(">")
```

分隔符。

#### `BreadcrumbBar::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

常规前景色。

#### `BreadcrumbBar::FromArgb`（方法）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

选中前景色。

#### `BreadcrumbBar::FromArgb`（方法）

```cpp
Drawing::Color HoverForeground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

悬停前景色。

#### `BreadcrumbBar::FromArgb`（方法）

```cpp
Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFF707070u)
```

分隔符颜色。

#### `BreadcrumbBar::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `BreadcrumbBar::SelectToken`（别名）

```cpp
using SelectToken = DelegateList<void(BreadcrumbBar&, Int32)>::Token
```

别名 `SelectToken`：等价于声明中的目标类型。

#### `BreadcrumbBar::AddSelectHandler`（方法）

```cpp
SelectToken AddSelectHandler( const Delegate<void(BreadcrumbBar&, Int32)>& handler)
```

订阅选中变化。

- 参数 `handler`：回调（控件引用 + 新下标）。
- 返回：移除令牌。
#### `BreadcrumbBar::RemoveSelectHandler`（方法）

```cpp
bool RemoveSelectHandler(SelectToken token)
```

取消选中变化订阅。

- 参数 `token`：AddSelectHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `BreadcrumbBar::AddItem`（方法）

```cpp
void AddItem(const String& text)
```

追加条目。

- 参数 `text`：文本。
#### `BreadcrumbBar::Clear`（方法）

```cpp
void Clear()
```

清空条目。

#### `BreadcrumbBar::SetSelected`（方法）

```cpp
void SetSelected(Int32 index)
```

设置选中下标并通知（越界钳制）。

- 参数 `index`：下标。
#### `BreadcrumbBar::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（选中条目）。

#### `BreadcrumbBar::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（常规条目）。

#### `BreadcrumbBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：条目 + 分隔符宽度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `BreadcrumbBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染条目、分隔符与选中/悬停下划线。

#### `BreadcrumbBar::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

移动：更新悬停条目。

#### `BreadcrumbBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录待选条目。

#### `BreadcrumbBar::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：同一选区内完成选择。

#### `ToolBar`（类型）

```cpp
class ToolBar final : public Panel {
```

水平工具栏容器。

#### `ToolBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ToolBar::Spacing`（字段）

```cpp
Int32 Spacing = 6
```

子元素间距。

#### `ToolBar::ToolBar`（方法）

```cpp
ToolBar()
```

构造：默认高度 34、内边距 6。

#### `ToolBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度求和，高度取最大子元素。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ToolBar::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& arrangedRect) override
```

排列：子元素从左到右、垂直居中。

- 参数 `arrangedRect`：最终矩形。
#### `Divider`（类型）

```cpp
class Divider final : public UiElement {
```

分隔线。

#### `Divider::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Divider::Orientation`（字段）

```cpp
UiOrientation Orientation = UiOrientation::Horizontal
```

方向。

#### `Divider::FromArgb`（方法）

```cpp
Drawing::Color LineColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

线颜色。

#### `Divider::Thickness`（字段）

```cpp
Int32 Thickness = 1
```

线宽。

#### `Divider::Label`（字段）

```cpp
String Label
```

居中标签（仅水平方向）。

#### `Divider::FromArgb`（方法）

```cpp
Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

标签颜色。

#### `Divider::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

标签缩放。

#### `Divider::Gap`（字段）

```cpp
Int32 Gap = 8
```

标签两侧留白。

#### `Divider::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（线）。

#### `Divider::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（标签）。

#### `Divider::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：水平取标签宽度或默认 40；竖直固定 1×32。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Divider::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染线或带标签的双段线。

## ASL/Gui/GuiSystemFont.h

#### `SystemFontEntry`（类型）

```cpp
struct SystemFontEntry {
```

系统字体目录中的一项（家族名 + 字体文件路径）。

#### `SystemFontEntry::Family`（字段）

```cpp
String Family
```

字段 `Family`：保存所属类型的状态。

#### `SystemFontEntry::Path`（字段）

```cpp
String Path
```

字段 `Path`：保存所属类型的状态。

#### `SystemFontCatalog`（类型）

```cpp
class SystemFontCatalog {
```

系统字体发现：按家族名找到对应的字体文件。

- 说明：不依赖 GDI+/DirectWrite：直接枚举系统字体目录并读取 sfnt 头里的 name 表， 因此无需窗口、无需平台链接库，headless 也能用。
#### `SystemFontCatalog::FontDirectories`（方法）

```cpp
static Collections::List<String> FontDirectories()
```

默认字体目录（按平台返回，可能含不存在的路径）。

- 返回：目录列表。
#### `SystemFontCatalog::Installed`（方法）

```cpp
static Collections::List<SystemFontEntry> Installed()
```

枚举已安装字体（.ttf / .otf / .ttc；TrueType 解析器已支持 TTC 容器）。

- 返回：字体项列表。
#### `SystemFontCatalog::DefaultUiFamilies`（方法）

```cpp
static Collections::List<String> DefaultUiFamilies()
```

平台默认界面字体的候选家族（按优先级排列，可能含未安装的）。

- 返回：候选家族名。
#### `SystemFontCatalog::DefaultUiFamily`（方法）

```cpp
static String DefaultUiFamily()
```

第一个真正安装了的默认界面字体。

- 返回：家族名；一个都没装时返回空串。
#### `SystemFontCatalog::DefaultCjkFamily`（方法）

```cpp
static String DefaultCjkFamily()
```

默认的中日韩回退字体（拉丁主字体缺字时使用）。

- 返回：家族名；没装时返回空串。
#### `SystemFontCatalog::DefaultMonoFamilies`（方法）

```cpp
static Collections::List<String> DefaultMonoFamilies()
```

平台默认的等宽字体候选（编辑器、日志、代码用）。

- 返回：候选家族名。
#### `SystemFontCatalog::DefaultMonoFamily`（方法）

```cpp
static String DefaultMonoFamily()
```

第一个安装了的等宽字体。

- 返回：家族名；没有时返回空串。
#### `SystemFontCatalog::DefaultSymbolFamily`（方法）

```cpp
static String DefaultSymbolFamily()
```

符号回退字体（箭头、勾叉、星级、货币符号等）。

- 返回：家族名；没有时返回空串。
#### `SystemFontCatalog::Resolve`（方法）

```cpp
static String Resolve(const String& family)
```

把家族名（可带空格/大小写差异）解析成字体文件路径。

- 参数 `family`：家族名或文件名（不带扩展名）。
- 返回：找到时返回文件路径，否则返回空串。
#### `SystemFontFace`（类型）

```cpp
class SystemFontFace final : public IGuiFontFace {
```

把系统 TrueType 字体包装成 IGuiFontFace，供 UiSurface / RenderContext 使用。

#### `SystemFontFace::Load`（方法）

```cpp
static Memory::SharedPointer<SystemFontFace> Load(const String& family, Float32 points)
```

按家族名加载系统字体。

- 参数 `family`：家族名，如 "Segoe UI" / "Arial" / "SimHei"。
- 参数 `points`：字号（磅，按 96 DPI 换算成像素）。
- 返回：成功返回字体对象；失败返回空指针（调用方应回退到点阵字体）。
#### `SystemFontFace::LoadFile`（方法）

```cpp
static Memory::SharedPointer<SystemFontFace> LoadFile( const String& path, Float32 points, Float32 dpi = 96.0f)
```

从字体文件直接加载（跳过家族名解析）。

- 参数 `path`：.ttf / .otf 路径。
- 参数 `points`：字号（磅）。
- 参数 `dpi`：目标 DPI；≤0 按 96 处理。High DPI 时传 96×缩放。
- 返回：成功返回字体对象；失败返回空指针。
#### `SystemFontFace::LoadFileAtDpi`（方法）

```cpp
static Memory::SharedPointer<SystemFontFace> LoadFileAtDpi( const String& path, Float32 points, Float32 dpi)
```

从字体文件按指定 DPI 加载（High DPI 设备字体）。

- 参数 `path`：字体文件。
- 参数 `points`：磅值。
- 参数 `dpi`：DPI。
- 返回：字体对象。
#### `SystemFontFace::SourcePath`（方法）

```cpp
const String& SourcePath() const noexcept
```

源字体文件路径。

#### `SystemFontFace::Points`（方法）

```cpp
Float32 Points() const noexcept
```

加载时使用的磅值。

#### `SystemFontFace::Dpi`（方法）

```cpp
Float32 Dpi() const noexcept
```

加载时使用的 DPI。

#### `SystemFontFace::ForScale`（方法）

```cpp
const IGuiFontFace* ForScale(Int32 scale) const override
```

取按整数倍放大栅格化的字体变体。

- 参数 `scale`：整数缩放倍数（≥1）。
- 返回：放大后的字体；无法重建时返回自身。
- 说明：直接复用 AtDpi 的变体缓存：倍数 2 等价于 192 DPI， 这样大字号文本是按目标像素尺寸重新栅格化的，而不是块状拉伸。
#### `SystemFontFace::AtDpi`（方法）

```cpp
const IGuiFontFace* AtDpi(Float32 targetDpi) const override
```

取同一字体文件在目标 DPI 下的设备分辨率变体。

- 参数 `targetDpi`：目标 DPI；96 = 100%，192 = 200%。
- 返回：按目标 DPI 栅格化的字体；无法重建时返回自身。
- 说明：变体按 (路径, 磅值, DPI) 在进程内缓存，生命周期到进程结束， 因此可以安全地挂进长期存活的回退链。
#### `SystemFontFace::FamilyName`（方法）

```cpp
const String& FamilyName() const noexcept
```

家族名（TrueType name 表给出，解析失败时为空）。

#### `SystemFontFace::PixelSize`（方法）

```cpp
Float32 PixelSize() const noexcept
```

像素 em 高度。

#### `SystemFontFace::Font`（方法）

```cpp
Drawing::TrueTypeFont* Font() const noexcept
```

底层 TrueType 字体（可换字号后重新 SetSize）。

#### `SystemFontFace::Ascent`（方法）

```cpp
Int32 Ascent() const noexcept override
```

基线以上的像素数。

#### `SystemFontFace::LineHeight`（方法）

```cpp
Int32 LineHeight() const noexcept override
```

行高（像素）。

#### `SystemFontFace::GetGlyph`（方法）

```cpp
bool GetGlyph(UInt32 codePoint, Glyph& output) const override
```

取字形覆盖度（按码点缓存）。

- 参数 `codePoint`：Unicode 码点。
- 参数 `output`：输出的字形信息。
- 返回：找到字形时返回 true。
#### `SystemFontFace::ClearCache`（方法）

```cpp
void ClearCache() noexcept
```

清空字形缓存（改变字号后必须调用）。

#### `SystemFontFace::SetCoverageGamma`（方法）

```cpp
static void SetCoverageGamma(Float32 gamma) noexcept
```

覆盖度 → alpha 的 gamma 指数（1.0 = 直接线性映射）。

- 参数 `gamma`：指数；≤0 按 1.0 处理。
- 说明：几何覆盖率是**线性**的面积比例，而合成发生在 sRGB 空间： 直接把 0.5 的覆盖度当成 0.5 的 alpha，屏幕上看只有约 0.2 的线性亮度， 笔画因此发灰、发虚。取 1.4~1.8 的指数把中间覆盖度抬到 0.6~0.7， 观感才接近 DirectWrite/GDI 的字重。改动只影响之后栅格化的字形。
#### `SystemFontFace::CoverageGamma`（方法）

```cpp
static Float32 CoverageGamma() noexcept
```

当前覆盖度 gamma。

#### `GuiGlyphAtlas`（类型）

```cpp
class GuiGlyphAtlas {
```

系统字形的 RGBA8 图集：把 IGuiFontFace 的 8 位覆盖度打包成 GPU 可直接采样的纹理。

- 说明：每个字形占一个固定大小的格子；格子按需分配，0 号格子保留给纯白像素 （GPU 后端用它画实心矩形与线段），避免「找不到字形」时采样到脏数据。
#### `GuiGlyphAtlas::Ptr`（别名）

```cpp
using Ptr = Memory::SharedPointer<GuiGlyphAtlas>
```

共享所有权指针类型（宿主按倍率持有多张图集时需要）。

#### `GuiGlyphAtlas::Glyph`（类型）

```cpp
struct Glyph {
```

图集中的一个字形。

#### `GuiGlyphAtlas::Glyph::U0`（字段）

```cpp
Float32 U0 = 0.0f
```

字段 `U0`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::V0`（字段）

```cpp
Float32 V0 = 0.0f
```

字段 `V0`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::U1`（字段）

```cpp
Float32 U1 = 0.0f
```

字段 `U1`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::V1`（字段）

```cpp
Float32 V1 = 0.0f
```

字段 `V1`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::Width`（字段）

```cpp
Float32 Width = 0.0f
```

字段 `Width`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::Height`（字段）

```cpp
Float32 Height = 0.0f
```

字段 `Height`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::OffsetX`（字段）

```cpp
Float32 OffsetX = 0.0f
```

字段 `OffsetX`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::OffsetY`（字段）

```cpp
Float32 OffsetY = 0.0f
```

字段 `OffsetY`：保存所属类型的状态。

#### `GuiGlyphAtlas::Glyph::Advance`（字段）

```cpp
Float32 Advance = 0.0f
```

字段 `Advance`：保存所属类型的状态。

#### `GuiGlyphAtlas::GuiGlyphAtlas`（方法）

```cpp
explicit GuiGlyphAtlas(const IGuiFontFace* face, Int32 cellSize = 80, Int32 columns = 16, Int32 rows = 16, Int32 scale = 1) : sourceFace(face) , fontFace(face != nullptr && scale > 1 ? face->ForScale(scale) : face) , cell(cellSize < 16 ? 16 : cellSize) , columns(columns < 2 ? 2 : columns) , rows(...
```

构造空图集（首次用到某个码点时才栅格化并填入）。

- 参数 `face`：系统字体（生命周期必须长于本图集）。
- 参数 `cellSize`：格子边长，须不小于该倍率下最大字形。
- 参数 `columns`：列数。
- 参数 `rows`：行数。
- 参数 `scale`：目标像素倍率；大于 1 时按该倍率重新栅格化字形。
#### `GuiGlyphAtlas::Ascent`（方法）

```cpp
Int32 Ascent() const noexcept
```

字体基线以上的像素数（字形已按 `Scale()` 栅格化）。

#### `GuiGlyphAtlas::Scale`（方法）

```cpp
Int32 Scale() const noexcept
```

图集的栅格化倍率（1 = 逻辑像素）。

#### `GuiGlyphAtlas::FaceForScale`（方法）

```cpp
const IGuiFontFace* FaceForScale(Int32 scale) const noexcept
```

解析给定倍率对应的字体：与图集倍率一致时零开销。

- 参数 `scale`：请求倍率（≥1）。
- 返回：该倍率的字形来源；图集未放大时返回原始字体。
#### `GuiGlyphAtlas::Width`（方法）

```cpp
Int32 Width() const noexcept
```

图集宽（像素）。

#### `GuiGlyphAtlas::Height`（方法）

```cpp
Int32 Height() const noexcept
```

图集高（像素）。

#### `GuiGlyphAtlas::CellSize`（方法）

```cpp
Int32 CellSize() const noexcept
```

格子边长。

#### `GuiGlyphAtlas::Columns`（方法）

```cpp
Int32 Columns() const noexcept
```

列数。

#### `GuiGlyphAtlas::Rows`（方法）

```cpp
Int32 Rows() const noexcept
```

行数。

#### `GuiGlyphAtlas::Pixels`（方法）

```cpp
const Collections::List<Byte>& Pixels() const noexcept
```

RGBA8 像素（行优先，行 0 在纹理顶部）。

#### `GuiGlyphAtlas::White`（方法）

```cpp
Glyph White() const noexcept
```

纯白像素的 UV（供实心图元使用）。

#### `GuiGlyphAtlas::Get`（方法）

```cpp
bool Get(UInt32 codePoint, Glyph& output)
```

取码点对应的图集条目；不存在时按需栅格化。

- 参数 `codePoint`：Unicode 码点。
- 参数 `output`：图集条目（宽度/高度/偏移按图集倍率计）。
- 返回：成功返回 true；字体缺字或图集已满返回 false。
#### `GuiGlyphAtlas::WarmUp`（方法）

```cpp
void WarmUp(StringView text)
```

预热：一次性把一段文本里所有码点栅格化进图集。

- 参数 `text`：UTF-8 文本（可拼接全部控件文本）。
- 说明：GPU 图集是启动时上传的纹理，渲染过程中新增的格子不会自动同步到显存， 所以调用 GuiHardwareSurface::SetGlyphAtlas 之前必须先预热全部会用到的字符。
#### `GuiGlyphAtlas::Clear`（方法）

```cpp
void Clear()
```

清空图集（改变字号后调用）。

#### `GuiGlyphAtlas::SetScale`（方法）

```cpp
void SetScale(Int32 scale)
```

运行时切换倍率（图集内容会失效，须重新预热并上传）。

- 参数 `scale`：新倍率（≥1）。
## ASL/Gui/GuiTables.h

#### `DataGrid`（类型）

```cpp
class DataGrid final : public UiElement {
```

数据表格。

#### `DataGrid::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DataGrid::Columns`（字段）

```cpp
std::vector<String> Columns
```

列标题。

#### `DataGrid::Rows`（字段）

```cpp
std::vector<std::vector<String>> Rows
```

行数据（每行按列顺序）。

#### `DataGrid::ColumnWidths`（字段）

```cpp
std::vector<Int32> ColumnWidths
```

列宽（0 或数量不足时等分）。

#### `DataGrid::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 24
```

表头高度。

#### `DataGrid::RowHeight`（字段）

```cpp
Int32 RowHeight = 24
```

行高。

#### `DataGrid::SelectedRow`（字段）

```cpp
Int32 SelectedRow = -1
```

选中行（-1 = 无）。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFF2D2D30u)
```

表头背景。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color RowBackground = Drawing::Color::FromArgb(0xFF252526u)
```

奇数行背景。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color AlternateRowBackground = Drawing::Color::FromArgb(0xFF2A2A2Au)
```

偶数行背景。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF3A5F8Au)
```

选中行背景。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color GridLineColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

网格线颜色。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

单元格文本色。

#### `DataGrid::FromArgb`（方法）

```cpp
Drawing::Color HeaderForeground = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

表头文本色。

#### `DataGrid::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

文本缩放。

#### `DataGrid::SortColumn`（字段）

```cpp
Int32 SortColumn = -1
```

排序列（-1 = 不排序）。

#### `DataGrid::SortAscending`（字段）

```cpp
bool SortAscending = true
```

升序（true）或降序（false）。

#### `DataGrid::FilterText`（字段）

```cpp
String FilterText
```

过滤文本（任一单元格包含即保留；ASCII 大小写无关）。

#### `DataGrid::SelectToken`（别名）

```cpp
using SelectToken = DelegateList<void(DataGrid&, Int32)>::Token
```

别名 `SelectToken`：等价于声明中的目标类型。

#### `DataGrid::AddSelectHandler`（方法）

```cpp
SelectToken AddSelectHandler( const Delegate<void(DataGrid&, Int32)>& handler)
```

订阅行选中变化。

- 参数 `handler`：回调（控件引用 + 新行号）。
- 返回：移除令牌。
#### `DataGrid::RemoveSelectHandler`（方法）

```cpp
bool RemoveSelectHandler(SelectToken token)
```

取消行选中订阅。

- 参数 `token`：AddSelectHandler 返回的令牌。
- 返回：移除成功返回 true。
#### `DataGrid::SetSelectedRow`（方法）

```cpp
void SetSelectedRow(Int32 row)
```

设置选中行并通知（自动钳制）。

- 参数 `row`：行号；-1 表示清除选中。
#### `DataGrid::MoveSelection`（方法）

```cpp
void MoveSelection(Int32 delta)
```

按增量移动选中行（无行时无操作）。

- 参数 `delta`：增量，可正可负。
#### `DataGrid::ClearRows`（方法）

```cpp
void ClearRows()
```

清空行并复位选中。

#### `DataGrid::ContainsNoCase`（方法）

```cpp
static bool ContainsNoCase(const String& text, const String& needle)
```

ASCII 大小写无关的子串查找。

#### `DataGrid::VisibleRows`（方法）

```cpp
std::vector<Int32> VisibleRows() const
```

当前可见行（Rows 的原始下标，已应用过滤与排序）。

- 返回：原始下标序列。
#### `DataGrid::VisibleRowCount`（方法）

```cpp
Int32 VisibleRowCount() const noexcept
```

可见行数。

#### `DataGrid::SourceRow`（方法）

```cpp
Int32 SourceRow(Int32 visible) const
```

可见行下标对应的原始行号；越界返回 -1。

- 参数 `visible`：可见行下标。
- 返回：原始行号。
#### `DataGrid::SortBy`（方法）

```cpp
bool SortBy(Int32 column)
```

按列排序；同一列再次调用切换升降序。

- 参数 `column`：列号。
#### `DataGrid::ResetView`（方法）

```cpp
void ResetView()
```

清除排序与过滤。

#### `DataGrid::SetFilter`（方法）

```cpp
bool SetFilter(const String& text)
```

设置过滤文本。

- 参数 `text`：过滤文本；空串表示不过滤。
- 返回：过滤结果发生变化返回 true。
#### `DataGrid::SortIndicator`（方法）

```cpp
String SortIndicator(Int32 column) const
```

列标题的排序指示（升序 '^'，降序 'v'）。

- 参数 `column`：列号。
- 返回：指示字符；未排序该列时为空串。
#### `DataGrid::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（单元格与表头）。

#### `DataGrid::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（选中行）。

#### `DataGrid::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（表头/网格线/斑马纹）。

#### `DataGrid::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取列宽之和或默认 320；高度为表头加全部行。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `DataGrid::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染表头、行、斑马纹、选中与网格线。

#### `DataGrid::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：记录待选行。

#### `DataGrid::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：同一行内完成选中。

#### `PropertyEntry`（类型）

```cpp
struct PropertyEntry final {
```

属性表条目。

#### `PropertyEntry::Name`（字段）

```cpp
String Name
```

属性名。

#### `PropertyEntry::Value`（字段）

```cpp
String Value
```

属性值。

#### `PropertyGrid`（类型）

```cpp
class PropertyGrid final : public UiElement {
```

两列属性表。

#### `PropertyGrid::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PropertyGrid::Entries`（字段）

```cpp
std::vector<PropertyEntry> Entries
```

条目。

#### `PropertyGrid::NameWidth`（字段）

```cpp
Int32 NameWidth = 120
```

名称列宽度。

#### `PropertyGrid::RowHeight`（字段）

```cpp
Int32 RowHeight = 24
```

行高。

#### `PropertyGrid::FromArgb`（方法）

```cpp
Drawing::Color RowBackground = Drawing::Color::FromArgb(0xFF252526u)
```

奇数行背景。

#### `PropertyGrid::FromArgb`（方法）

```cpp
Drawing::Color AlternateRowBackground = Drawing::Color::FromArgb(0xFF2A2A2Au)
```

偶数行背景。

#### `PropertyGrid::FromArgb`（方法）

```cpp
Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u)
```

分隔线颜色。

#### `PropertyGrid::FromArgb`（方法）

```cpp
Drawing::Color NameColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

属性名颜色。

#### `PropertyGrid::FromArgb`（方法）

```cpp
Drawing::Color ValueColor = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

属性值颜色。

#### `PropertyGrid::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

文本缩放。

#### `PropertyGrid::Add`（方法）

```cpp
void Add(const String& name, const String& value)
```

追加条目。

- 参数 `name`：名称。
- 参数 `value`：值。
#### `PropertyGrid::Clear`（方法）

```cpp
void Clear()
```

清空条目。

#### `PropertyGrid::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（名称与值）。

#### `PropertyGrid::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色（斑马纹/分隔线）。

#### `PropertyGrid::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：名称列 + 最宽值 + 留白。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `PropertyGrid::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染斑马纹行、名称列、值列与分隔线。

## ASL/Gui/GuiTemplates.h

#### `ResourceDictionary`（类型）

```cpp
class ResourceDictionary {
```

资源字典：按名字查字符串与颜色，支持合并与回退。

- 说明：只存字符串与颜色两种值——界面里真正需要按名字引用的也就是文案与配色。 查找顺序是「自身 → 合并进来的字典（先合并的优先）」。
#### `ResourceDictionary::ResourceToken`（别名）

```cpp
using ResourceToken = DelegateList<void(ResourceDictionary&, const String&)>::Token
```

资源变化订阅令牌。

#### `ResourceDictionary::AddString`（方法）

```cpp
void AddString(const String& key, const String& value)
```

添加或覆盖字符串资源。

- 参数 `key`：键。
- 参数 `value`：值。
#### `ResourceDictionary::AddColor`（方法）

```cpp
void AddColor(const String& key, const Drawing::Color& value)
```

添加或覆盖颜色资源。

- 参数 `key`：键。
- 参数 `value`：颜色。
#### `ResourceDictionary::Merge`（方法）

```cpp
void Merge(const ResourceDictionary& other, bool overwrite = false)
```

合并另一个字典（默认不覆盖已有的键）。

- 参数 `other`：源字典（生命周期须长于本字典）。
- 参数 `overwrite`：true 时用源字典覆盖同名键。
#### `ResourceDictionary::TryGetString`（方法）

```cpp
bool TryGetString(const String& key, String& value) const
```

查字符串。

- 参数 `key`：键。
- 参数 `value`：命中时写入。
- 返回：找到返回 true。
#### `ResourceDictionary::TryGetColor`（方法）

```cpp
bool TryGetColor(const String& key, Drawing::Color& value) const
```

查颜色。

- 参数 `key`：键。
- 参数 `value`：命中时写入。
- 返回：找到返回 true。
#### `ResourceDictionary::LookupString`（方法）

```cpp
String LookupString(const String& key, const String& fallback) const
```

查字符串，缺失时返回回退值。

- 参数 `key`：键。
- 参数 `fallback`：回退值。
- 返回：资源值或回退值。
#### `ResourceDictionary::LookupColor`（方法）

```cpp
Drawing::Color LookupColor(const String& key, const Drawing::Color& fallback) const
```

查颜色，缺失时返回回退值。

- 参数 `key`：键。
- 参数 `fallback`：回退值。
- 返回：资源颜色或回退值。
#### `ResourceDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

自身条目数（不含合并进来的字典）。

#### `ResourceDictionary::Clear`（方法）

```cpp
void Clear()
```

清空自身条目（不动合并关系）。

#### `ResourceDictionary::AddChangedHandler`（方法）

```cpp
ResourceToken AddChangedHandler( const Delegate<void(ResourceDictionary&, const String&)>& handler)
```

订阅资源变化（键为空表示 Clear）。

- 参数 `handler`：回调。
- 返回：可移除的令牌。
#### `ResourceDictionary::RemoveChangedHandler`（方法）

```cpp
bool RemoveChangedHandler(ResourceToken token)
```

移除资源变化订阅。

- 参数 `token`：令牌。
- 返回：移除成功返回 true。
#### `ResourceDictionary::BindColor`（方法）

```cpp
Int32 BindColor(UiElement& element, const String& key, const String& property, const Drawing::Color& fallback = Drawing::Color())
```

把颜色资源绑定到控件属性；资源变化时自动重写该属性。

- 参数 `element`：目标控件（生命周期须长于绑定）。
- 参数 `key`：资源键。
- 参数 `property`：已注册的样式属性名。
- 参数 `fallback`：资源缺失时使用的颜色。
- 返回：绑定编号（>0），用于 Unbind。
#### `ResourceDictionary::BindString`（方法）

```cpp
Int32 BindString(UiElement& element, const String& key, const String& property, const String& fallback = String())
```

把字符串资源绑定到控件属性。

- 参数 `element`：目标控件。
- 参数 `key`：资源键。
- 参数 `property`：已注册的样式属性名。
- 参数 `fallback`：资源缺失时使用的文本。
- 返回：绑定编号（>0）。
#### `ResourceDictionary::Unbind`（方法）

```cpp
bool Unbind(Int32 id)
```

解除一个动态绑定。

- 参数 `id`：绑定编号。
- 返回：存在并返回 true。
#### `ResourceDictionary::UnbindAll`（方法）

```cpp
void UnbindAll()
```

解除全部动态绑定。

#### `ResourceDictionary::BindingCount`（方法）

```cpp
Int32 BindingCount() const noexcept
```

当前动态绑定数量。

#### `ResourceDictionary::Refresh`（方法）

```cpp
Int32 Refresh(const String& key)
```

手动重新应用某个资源键的全部绑定（主题切换后可调用）。

- 参数 `key`：资源键；空串表示全部。
- 返回：应用成功的绑定数量。
#### `ResourceDictionary::ApplyTheme`（方法）

```cpp
void ApplyTheme(const GuiTheme& theme)
```

把主题的调色板写成标准资源键（Theme.*），自动通知绑定。

- 参数 `theme`：主题。
#### `ResourceDictionary::BindTheme`（方法）

```cpp
ResourceToken BindTheme(ThemeController& controller)
```

绑定主题控制器：主题变化时自动刷新本字典的标准键。

- 参数 `controller`：主题控制器。
- 返回：可移除的令牌（同时必须在控制器上保留引用）。
#### `ControlTemplate`（类型）

```cpp
class ControlTemplate {
```

控件模板：按宿主构造一棵可视树。

- 说明：工厂返回的元素归模板宿主所有；再次应用模板时旧树会被销毁。 控件自身仍然负责测量/排列/命中，模板只决定「长什么样」。
#### `ControlTemplate::Factory`（别名）

```cpp
using Factory = std::function<UiElement*(UiElement& owner)>
```

工厂签名：参数是被套模板的控件。

#### `ControlTemplate::ControlTemplate`（方法）

```cpp
ControlTemplate()
```

构造空模板。

#### `ControlTemplate::ControlTemplate`（方法）

```cpp
explicit ControlTemplate(Factory factory) : create(std::move(factory))
```

用工厂构造。

- 参数 `factory`：工厂回调。
#### `ControlTemplate::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

模板是否可用。

#### `ControlTemplate::Instantiate`（方法）

```cpp
UiElement* Instantiate(UiElement& owner) const
```

实例化一棵新树。

- 参数 `owner`：宿主控件。
- 返回：根元素；工厂为空或返回空时得到 nullptr。
#### `TemplatedControl`（类型）

```cpp
class TemplatedControl : public Panel {
```

带模板的控件：模板树作为唯一子元素参与测量/排列/命中。

#### `TemplatedControl::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TemplatedControl::~TemplatedControl`（方法）

```cpp
~TemplatedControl() override
```

销毁时先清空模板树。

#### `TemplatedControl::SetTemplate`（方法）

```cpp
void SetTemplate(const ControlTemplate* value)
```

设置模板并立即应用。

- 参数 `value`：模板；nullptr 表示清空。
#### `TemplatedControl::Template`（方法）

```cpp
const ControlTemplate* Template() const noexcept
```

当前模板。

#### `TemplatedControl::ApplyTemplate`（方法）

```cpp
void ApplyTemplate()
```

应用模板（重建可视树）。

#### `TemplatedControl::TemplateRoot`（方法）

```cpp
UiElement* TemplateRoot() const noexcept
```

模板根（未应用模板时为空）。

#### `TemplatedControl::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：把可用空间交给模板根。

#### `TemplatedControl::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：模板根铺满自身矩形。

#### `Trigger`（类型）

```cpp
class Trigger {
```

触发器：条件成立时应用 setter，条件撤销时还原。

#### `Trigger::Condition`（别名）

```cpp
using Condition = std::function<bool(const UiElement&)>
```

条件判定：返回 true 表示处于该状态。

#### `Trigger::Setter`（别名）

```cpp
using Setter = std::function<void(UiElement&, bool active)>
```

状态 setter：active 为 true 时设置，为 false 时还原。

#### `Trigger::Trigger`（方法）

```cpp
Trigger()
```

构造空触发器。

#### `Trigger::Trigger`（方法）

```cpp
Trigger(Condition condition, Setter setter) : conditionValue(std::move(condition)) , setterValue(std::move(setter))
```

按条件与 setter 构造。

- 参数 `condition`：条件。
- 参数 `setter`：状态 setter。
#### `Trigger::Update`（方法）

```cpp
void Update(UiElement& element)
```

生效时应用，失效时还原；状态未变化时不做多余工作。

- 参数 `element`：目标控件。
#### `Trigger::ForceUpdate`（方法）

```cpp
void ForceUpdate(UiElement& element)
```

强制重新求值。

- 参数 `element`：目标控件。
#### `Trigger::IsActive`（方法）

```cpp
bool IsActive() const noexcept
```

当前是否处于激活状态。

#### `TriggerCollection`（类型）

```cpp
class TriggerCollection {
```

一组触发器，按登记顺序依次求值。

#### `TriggerCollection::Add`（方法）

```cpp
void Add(Trigger::Condition condition, Trigger::Setter setter)
```

追加一条触发器。

- 参数 `condition`：条件。
- 参数 `setter`：setter。
#### `TriggerCollection::UpdateAll`（方法）

```cpp
void UpdateAll(UiElement& element)
```

让全部触发器按当前状态求值。

- 参数 `element`：目标控件。
#### `TriggerCollection::ForceUpdateAll`（方法）

```cpp
void ForceUpdateAll(UiElement& element)
```

强制全部重新求值。

- 参数 `element`：目标控件。
#### `TriggerCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

触发器数量。

#### `TriggerCollection::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `VisualState`（类型）

```cpp
class VisualState final {
```

一个具名视觉状态：进入时 setter(active=true)，离开时 false。

#### `VisualState::Name`（字段）

```cpp
String Name
```

状态名。

#### `VisualState::Setters`（字段）

```cpp
Collections::List<Trigger::Setter> Setters
```

状态 setter（按添加顺序执行）。

#### `VisualState::VisualState`（方法）

```cpp
VisualState()
```

构造 `VisualState`：按参数初始化实例。

#### `VisualState::VisualState`（方法）

```cpp
explicit VisualState(String name) : Name(std::move(name))
```

以名称构造。

#### `VisualState::Add`（方法）

```cpp
void Add(Trigger::Setter setter)
```

追加一条 setter。

#### `VisualStateGroup`（类型）

```cpp
class VisualStateGroup final {
```

视觉状态组（WPF VisualStateGroup 的简化版）：同一时刻只有一个状态生效， 切换时先对旧状态执行 setter(false)，再对新状态执行 setter(true)。 不含过渡动画，调用方可在外层用 GuiAnimation 驱动颜色/数值变化。

#### `VisualStateGroup::Name`（字段）

```cpp
String Name
```

组名（如 CommonStates）。

#### `VisualStateGroup::AddState`（方法）

```cpp
void AddState(String name)
```

添加一个空状态；同名状态不会重复创建。

- 参数 `name`：状态名。
#### `VisualStateGroup::AddSetter`（方法）

```cpp
void AddSetter(StringView name, Trigger::Setter setter)
```

给指定状态追加 setter；状态不存在时先创建。

- 参数 `name`：状态名。
- 参数 `setter`：setter。
#### `VisualStateGroup::SetState`（方法）

```cpp
bool SetState(UiElement& target, StringView name)
```

切换到指定状态：先退出旧状态，再进入新状态。

- 参数 `target`：目标元素。
- 参数 `name`：状态名。
- 返回：状态确实变化返回 true；未知状态或同状态返回 false。
#### `VisualStateGroup::Reset`（方法）

```cpp
void Reset(UiElement& target)
```

退出当前状态（对它的 setter 执行 active=false）。

- 参数 `target`：目标元素。
#### `VisualStateGroup::CurrentState`（方法）

```cpp
const String& CurrentState() const noexcept
```

当前状态名；未进入任何状态时为空。

#### `VisualStateGroup::StateCount`（方法）

```cpp
SizeType StateCount() const noexcept
```

状态数量。

#### `VisualStateGroup::FindState`（方法）

```cpp
Int32 FindState(StringView name) const
```

查找状态下标；未找到返回 -1。

#### `TriggeredElement`（类型）

```cpp
class TriggeredElement : public UiElement {
```

把触发器集合挂在控件上的便捷基类（每帧渲染前求值）。

#### `TriggeredElement::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染前先跑一遍触发器，再走正常绘制。

#### `TriggeredElement::Triggers`（字段）

```cpp
TriggerCollection Triggers
```

该元素的触发器集合。

## ASL/Gui/GuiTextEditor.h

#### `TextEditor`（类型）

```cpp
class TextEditor : public UiElement {
```

多行文本编辑器。

#### `TextEditor::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TextEditor::Text`（字段）

```cpp
String Text
```

文本内容。

#### `TextEditor::CaretIndex`（字段）

```cpp
Int32 CaretIndex
```

插入点（字节偏移，0..Text.Length()）。

#### `TextEditor::SelectionAnchor`（字段）

```cpp
Int32 SelectionAnchor = -1
```

选区锚点；-1 表示没有选区。

#### `TextEditor::IsReadOnly`（字段）

```cpp
bool IsReadOnly = false
```

只读。

#### `TextEditor::IsUndoEnabled`（字段）

```cpp
bool IsUndoEnabled = true
```

是否记录撤销历史（对应 WPF IsUndoEnabled）。

#### `TextEditor::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

整数倍缩放。

#### `TextEditor::Font`（字段）

```cpp
const IGuiFontFace* Font = nullptr
```

显式字体；为空时用 RenderContext 的字体源。

#### `TextEditor::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `TextEditor::FromArgb`（方法）

```cpp
Drawing::Color SelectionBackground = Drawing::Color::FromArgb(0xFF264F78u)
```

选区底色。

#### `TextEditor::Padding`（字段）

```cpp
Int32 Padding = 6
```

内边距。

#### `TextEditor::ScrollLines`（字段）

```cpp
Int32 ScrollLines
```

垂直滚动行数（以硬换行行的整行为单位）。

#### `TextEditor::ScrollX`（字段）

```cpp
Int32 ScrollX
```

水平滚动像素。

#### `TextEditor::ClipboardText`（字段）

```cpp
static inline String ClipboardText
```

进程内剪贴板（跨编辑器共享，模拟系统剪贴板）。

#### `TextEditor::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

获得焦点（可编辑控件需要）。

#### `TextEditor::OnFocusChanged`（方法）

```cpp
void OnFocusChanged(bool focused) override
```

焦点变化：记录状态用于绘制插入点。

- 参数 `focused`：是否获得焦点。
#### `TextEditor::LineCount`（方法）

```cpp
Int32 LineCount() const
```

计算行数（硬换行）。

#### `TextEditor::SelectedText`（方法）

```cpp
String SelectedText() const
```

取选区文本（无序锚点也能正确返回）。

#### `TextEditor::HasSelection`（方法）

```cpp
bool HasSelection() const noexcept
```

是否有选区。

#### `TextEditor::SelectionStart`（方法）

```cpp
Int32 SelectionStart() const noexcept
```

选区起点（较小的一端）。

#### `TextEditor::SelectionEnd`（方法）

```cpp
Int32 SelectionEnd() const noexcept
```

选区终点（较大的一端）。

#### `TextEditor::SelectAll`（方法）

```cpp
void SelectAll()
```

全选。

#### `TextEditor::ClearSelection`（方法）

```cpp
void ClearSelection() noexcept
```

清空选区（插入点留在原处）。

#### `TextEditor::DeleteSelection`（方法）

```cpp
bool DeleteSelection()
```

删除选区（记录撤销历史），返回是否删除了内容。

#### `TextEditor::InsertText`（方法）

```cpp
void InsertText(const StringView& value)
```

在插入点插入文本（有选区时先替换）。

- 参数 `value`：待插入文本。
#### `TextEditor::InsertNewLine`（方法）

```cpp
void InsertNewLine()
```

插入换行。

#### `TextEditor::Backspace`（方法）

```cpp
void Backspace()
```

删除插入点前的一个码点（或选区）。

#### `TextEditor::DeleteForward`（方法）

```cpp
void DeleteForward()
```

删除插入点后的一个码点（或选区）。

#### `TextEditor::Copy`（方法）

```cpp
bool Copy()
```

复制选区到内建剪贴板。

- 返回：有选区返回 true。
#### `TextEditor::Cut`（方法）

```cpp
bool Cut()
```

剪切选区。

- 返回：有选区返回 true。
#### `TextEditor::Paste`（方法）

```cpp
bool Paste()
```

粘贴内建剪贴板。

- 返回：剪贴板非空且成功插入返回 true。
#### `TextEditor::CanUndo`（方法）

```cpp
bool CanUndo() const noexcept
```

是否有可撤销的编辑。

#### `TextEditor::CanRedo`（方法）

```cpp
bool CanRedo() const noexcept
```

是否有可重做的编辑。

#### `TextEditor::Undo`（方法）

```cpp
bool Undo()
```

撤销一步，恢复文本与插入点。

- 返回：发生恢复返回 true。
#### `TextEditor::Redo`（方法）

```cpp
bool Redo()
```

重做一步，恢复文本与插入点。

- 返回：发生恢复返回 true。
#### `TextEditor::ClearUndoHistory`（方法）

```cpp
void ClearUndoHistory() noexcept
```

清空撤销与重做历史。

#### `TextEditor::UndoCount`（方法）

```cpp
SizeType UndoCount() const noexcept
```

当前可撤销步数。

#### `TextEditor::RedoCount`（方法）

```cpp
SizeType RedoCount() const noexcept
```

当前可重做步数。

#### `TextEditor::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按硬换行行数 × 行高，宽度取最宽行。

#### `TextEditor::ResolveFace`（方法）

```cpp
const IGuiFontFace* ResolveFace() const
```

当前生效字体：显式字体 + 界面字体回退。

- 返回：字体；两者都没有时为空（调用方回退到内嵌点阵）。
- 说明：编辑器常用等宽字体，而等宽字体通常没有中文；不挂回退的话 中文会变成 '?'，测量和绘制也会各用一套宽度。
#### `TextEditor::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：选区底色 + 文本 + 插入点。

#### `TextEditor::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：按位置定位插入点；Shift 扩展选区。

#### `TextEditor::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：拖选。

#### `TextEditor::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

鼠标释放：结束拖选。

#### `TextEditor::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘编辑与导航。

#### `TextEditor::SetInputModifiers`（方法）

```cpp
void SetInputModifiers(GuiModifierKeys value) noexcept
```

设置当前修饰键（UiSurface 在按键前调用）。

- 参数 `value`：修饰键。
## ASL/Gui/GuiTextLayout.h

#### `GuiTextMetrics`（类型）

```cpp
struct GuiTextMetrics {
```

像素级文本度量。

#### `GuiTextMetrics::MaxLineWidth`（字段）

```cpp
Int32 MaxLineWidth
```

最宽一行的像素宽。

#### `GuiTextMetrics::LineCount`（字段）

```cpp
Int32 LineCount
```

行数（硬换行；空文本为 1）。

#### `GuiTextMetrics::Height`（字段）

```cpp
Int32 Height
```

总高度（LineCount × 行高）。

#### `IsWideBreakable`（方法）

```cpp
inline bool IsWideBreakable(UInt32 codePoint) noexcept
```

是否为可以单独断行的宽字符（CJK / 全角标点 / 假名 / 谚文）。

#### `IsClosingPunctuation`（方法）

```cpp
inline bool IsClosingPunctuation(UInt32 codePoint) noexcept
```

是否为不能出现在行首的闭合标点。

#### `IsSpace`（方法）

```cpp
inline bool IsSpace(UInt32 codePoint) noexcept
```

是否为空白（空格/制表）。

#### `NextCodePoint`（方法）

```cpp
inline UInt32 NextCodePoint(const char* data, SizeType remaining, SizeType& consumed) noexcept
```

取下一个码点与字节长度。

#### `CharWidth`（方法）

```cpp
inline Int32 CharWidth(const IGuiFontFace* face, UInt32 codePoint, Int32 scale) noexcept
```

计算一个码点的像素宽（找不到字形时按行高的一半估算）。

#### `GuiTextMeasure`（类型）

```cpp
class GuiTextMeasure {
```

像素级文本测量与排版工具。

#### `GuiTextMeasure::GuiTextMeasure`（方法）

```cpp
GuiTextMeasure()
```

构造 `GuiTextMeasure`：按参数初始化实例。

#### `GuiTextMeasure::Measure`（方法）

```cpp
static GuiTextMetrics Measure(const IGuiFontFace* face, const StringView& text, Int32 scale = 1)
```

测量单行/多行文本的像素宽度（取最宽一行）、行数与总高度。

- 参数 `face`：字体源；nullptr 时按内嵌点阵 6px/字估算。
- 参数 `text`：UTF-8 文本。
- 参数 `scale`：整数倍缩放。
- 返回：度量结果。
#### `GuiTextMeasure::Width`（方法）

```cpp
static Int32 Width(const IGuiFontFace* face, const StringView& text, Int32 scale = 1)
```

单行文本像素宽（遇到换行按最宽一行算）。

#### `GuiTextMeasure::LineHeight`（方法）

```cpp
static Int32 LineHeight(const IGuiFontFace* face, Int32 scale = 1) noexcept
```

行高（像素）。

#### `GuiWordWrapper`（类型）

```cpp
class GuiWordWrapper {
```

按像素宽度换行。

#### `GuiWordWrapper::Options`（类型）

```cpp
struct Options {
```

换行参数。

#### `GuiWordWrapper::Options::MaxWidth`（字段）

```cpp
Int32 MaxWidth = 200
```

每行最大像素宽；≤0 时返回空列表。

#### `GuiWordWrapper::Options::Scale`（字段）

```cpp
Int32 Scale = 1
```

整数倍缩放。

#### `GuiWordWrapper::Options::BreakLongWords`（字段）

```cpp
bool BreakLongWords = true
```

超长单词是否允许硬断（无空格的长标识符）。

#### `GuiWordWrapper::Wrap`（方法）

```cpp
static Collections::List<String> Wrap(const IGuiFontFace* face, const StringView& text, const Options& options)
```

把文本折成多行（不含行尾空白，空行保留）。

- 参数 `face`：字体源；nullptr 时按 6px/字估算。
- 参数 `text`：UTF-8 文本。
- 参数 `options`：参数。
- 返回：行列表；MaxWidth ≤ 0 时为空。
#### `GuiTextTruncator`（类型）

```cpp
class GuiTextTruncator {
```

按像素宽度截断并追加省略号。

#### `GuiTextTruncator::Ellipsis`（方法）

```cpp
static String Ellipsis(const IGuiFontFace* face, const StringView& text, Int32 maxWidth, const StringView& ellipsis, Int32 scale = 1)
```

截断到 maxWidth 像素内，末尾用省略号补齐。

- 参数 `face`：字体源；nullptr 时按 6px/字估算。
- 参数 `text`：UTF-8 文本（只看第一行）。
- 参数 `maxWidth`：允许的最大像素宽。
- 参数 `ellipsis`：省略号文本，默认 "..."。
- 参数 `scale`：整数倍缩放。
- 返回：截断结果；放得下时原样返回（不含省略号）。
#### `GuiTextTruncator::Ellipsis`（方法）

```cpp
static String Ellipsis(const IGuiFontFace* face, const StringView& text, Int32 maxWidth, Int32 scale = 1)
```

默认省略号（"..."）的重载。

#### `WrappedText`（类型）

```cpp
class WrappedText final : public UiElement {
```

多行文本块：按控件宽度自动换行。

#### `WrappedText::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `WrappedText::Text`（字段）

```cpp
String Text
```

文本内容。

#### `WrappedText::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `WrappedText::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

整数倍缩放。

#### `WrappedText::Font`（字段）

```cpp
const IGuiFontFace* Font = nullptr
```

显式字体；为空时使用 RenderContext 的字体源。

#### `WrappedText::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本并使布局失效。

- 参数 `text`：新文本。
#### `WrappedText::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度按内容，高度按换行后的行数。

#### `WrappedText::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：逐行绘制，行高来自字体。

#### `EllipsisText`（类型）

```cpp
class EllipsisText final : public UiElement {
```

单行文本块：超出宽度时用省略号截断。

#### `EllipsisText::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `EllipsisText::Text`（字段）

```cpp
String Text
```

文本内容。

#### `EllipsisText::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `EllipsisText::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

整数倍缩放。

#### `EllipsisText::String`（方法）

```cpp
String EllipsisMarker = String("...")
```

省略号文本（可换成 "…"）。

#### `EllipsisText::Font`（字段）

```cpp
const IGuiFontFace* Font = nullptr
```

显式字体；为空时使用 RenderContext 的字体源。

#### `EllipsisText::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本并使布局失效。

- 参数 `text`：新文本。
#### `EllipsisText::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：单行高度，宽度取文本宽。

#### `EllipsisText::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：按可用宽度截断。

## ASL/Gui/GuiTextMore.h

#### `TextRun`（类型）

```cpp
struct TextRun final {
```

富文本片段。

#### `TextRun::Text`（字段）

```cpp
String Text
```

文本内容（可包含换行符）。

#### `TextRun::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Empty
```

前景色（Empty = 继承 RichTextBlock 的前景色）。

#### `TextRun::Scale`（字段）

```cpp
Int32 Scale = 1
```

字体缩放。

#### `TextRun::Underline`（字段）

```cpp
bool Underline = false
```

是否绘制下划线。

#### `TextRun::Highlight`（字段）

```cpp
Drawing::Color Highlight = Drawing::Color::Transparent
```

高亮背景色（Transparent = 不绘制）。

#### `TextRun::SpacingAfter`（字段）

```cpp
Int32 SpacingAfter
```

片段结束后的额外水平间距。

#### `TextRun::Link`（字段）

```cpp
String Link
```

超链接目标（空 = 普通文本）；非空时默认用链接色并加下划线。

#### `RichTextBlock`（类型）

```cpp
class RichTextBlock final : public UiElement {
```

多片段富文本块。

#### `RichTextBlock::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RichTextBlock::Runs`（字段）

```cpp
std::vector<TextRun> Runs
```

片段列表。

#### `RichTextBlock::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

默认前景色（片段颜色为 Empty 时使用）。

#### `RichTextBlock::FromArgb`（方法）

```cpp
Drawing::Color LinkColor = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

链接颜色（片段未显式指定颜色时使用）。

#### `RichTextBlock::void`（方法）

```cpp
std::function<void(const String&)> LinkClicked
```

链接点击回调（参数为 TextRun::Link）。

#### `RichTextBlock::Wrap`（字段）

```cpp
bool Wrap = true
```

是否按内容宽度自动换行。

#### `RichTextBlock::LineSpacing`（字段）

```cpp
Int32 LineSpacing = 2
```

行间距。

#### `RichTextBlock::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（只改默认色，保留片段显式颜色）。

#### `RichTextBlock::AddRun`（方法）

```cpp
void AddRun(const String& text, const Drawing::Color& color, Int32 scale = 1, bool underline = false, const Drawing::Color& highlight = Drawing::Color::Transparent)
```

追加片段。

- 参数 `text`：文本。
- 参数 `color`：前景色。
- 参数 `scale`：缩放。
- 参数 `underline`：是否下划线。
- 参数 `highlight`：高亮背景色（默认透明）。
#### `RichTextBlock::AddLinkRun`（方法）

```cpp
void AddLinkRun(const String& text, const String& link)
```

追加链接片段（链接色 + 下划线，点击回调 LinkClicked）。

- 参数 `text`：显示文本。
- 参数 `link`：链接目标。
#### `RichTextBlock::Clear`（方法）

```cpp
void Clear()
```

清空片段。

#### `RichTextBlock::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按可用宽度排布并返回内容尺寸（含内边距）。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `RichTextBlock::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染全部片段。

#### `RichTextBlock::LinkAt`（方法）

```cpp
String LinkAt(const UiPoint& point) const
```

命中测试：返回坐标所在的链接目标（空 = 不在链接上）。

- 参数 `point`：表面坐标。
- 返回：链接目标。
#### `RichTextBlock::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

点击链接时回调 LinkClicked；普通文本不消费事件。

#### `EllipsisLabel`（类型）

```cpp
class EllipsisLabel final : public UiElement {
```

单行省略标签。

#### `EllipsisLabel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `EllipsisLabel::Text`（字段）

```cpp
String Text
```

完整文本。

#### `EllipsisLabel::String`（方法）

```cpp
String Ellipsis = String("...")
```

省略号文本。

#### `EllipsisLabel::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

前景色。

#### `EllipsisLabel::Scale`（字段）

```cpp
Int32 Scale = 1
```

字体缩放。

#### `EllipsisLabel::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

#### `EllipsisLabel::Compose`（方法）

```cpp
String Compose(Int32 availableWidth) const
```

按可用宽度组合显示文本（不含内边距扣除）。

- 参数 `availableWidth`：可用宽度。
- 返回：显示文本；完全放不下时返回空串。
#### `EllipsisLabel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：宽度取文本宽度但不超过可用宽度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `EllipsisLabel::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染组合后的单行文本。

#### `MarqueeText`（类型）

```cpp
class MarqueeText final : public UiElement {
```

水平跑马灯文本。

#### `MarqueeText::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `MarqueeText::Text`（字段）

```cpp
String Text
```

文本。

#### `MarqueeText::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

前景色。

#### `MarqueeText::Scale`（字段）

```cpp
Int32 Scale = 1
```

字体缩放。

#### `MarqueeText::Speed`（字段）

```cpp
double Speed = 40.0
```

滚动速度（像素/秒）。

#### `MarqueeText::Gap`（字段）

```cpp
Int32 Gap = 24
```

两段文本之间的间隔。

#### `MarqueeText::Paused`（字段）

```cpp
bool Paused = false
```

是否暂停。

#### `MarqueeText::MarqueeText`（方法）

```cpp
MarqueeText()
```

构造：默认 160×16。

#### `MarqueeText::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

#### `MarqueeText::Offset`（方法）

```cpp
double Offset() const noexcept
```

当前滚动偏移。

#### `MarqueeText::Reset`（方法）

```cpp
void Reset() noexcept
```

回到起点。

#### `MarqueeText::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

按秒推进偏移并在一个周期内回绕。

- 参数 `deltaSeconds`：增量（秒，负值忽略）。
#### `MarqueeText::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 160×16，并受文本高度约束。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `MarqueeText::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染跑马灯；文本放得下时静态显示。

## ASL/Gui/GuiThemes.h

#### `GuiPalette`（类型）

```cpp
struct GuiPalette final {
```

主题调色板。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color Window = Drawing::Color::FromArgb(0xFF1E1E1E)
```

窗口背景。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color Surface = Drawing::Color::FromArgb(0xFF252526)
```

卡片/面板表面。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color SurfaceAlt = Drawing::Color::FromArgb(0xFF2D2D30)
```

次级表面（按钮常态、输入框）。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color SurfaceHover = Drawing::Color::FromArgb(0xFF3E3E42)
```

悬停表面。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color TextPrimary = Drawing::Color::FromArgb(0xFFF5F5F5)
```

主文本。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color TextSecondary = Drawing::Color::FromArgb(0xFFB0B0B0)
```

次级文本。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color Accent = Drawing::Color::FromArgb(0xFF4F8CFF)
```

强调色。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color AccentHover = Drawing::Color::FromArgb(0xFF6BA0FF)
```

强调色悬停。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color AccentPressed = Drawing::Color::FromArgb(0xFF3A6FD8)
```

强调色按下。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color Border = Drawing::Color::FromArgb(0xFF3F3F46)
```

边框。

#### `GuiPalette::FromArgb`（方法）

```cpp
Drawing::Color Shadow = Drawing::Color::FromArgb(0x80000000)
```

阴影。

#### `GuiColorContrast`（类型）

```cpp
class GuiColorContrast {
```

颜色对比度工具：按 WCAG 相对亮度挑选可读的前景色。

- 说明：主题、样式与 XAML 都可能把背景改成任意颜色（包括强调色）， 文字色不能写死。这里用 Rec.709 亮度与 WCAG 对比度公式， 在「浅色前景」与「深色前景」中选对比度更高的那个。
#### `GuiColorContrast::Luminance`（方法）

```cpp
static Float32 Luminance(const Drawing::Color& color) noexcept
```

相对亮度（0..1，已做 sRGB 反伽马）。

- 参数 `color`：颜色。
- 返回：亮度。
#### `GuiColorContrast::Ratio`（方法）

```cpp
static Float32 Ratio(const Drawing::Color& first, const Drawing::Color& second) noexcept
```

对比度（1..21）。

- 参数 `first`：颜色一。
- 参数 `second`：颜色二。
- 返回：对比度。
#### `GuiColorContrast::IsDark`（方法）

```cpp
static bool IsDark(const Drawing::Color& background) noexcept
```

背景是否偏暗。

- 参数 `background`：背景色。
- 返回：亮度低于 0.5 时返回 true。
#### `GuiColorContrast::BestForeground`（方法）

```cpp
static Drawing::Color BestForeground( const Drawing::Color& background, const Drawing::Color& light = Drawing::Color::FromArgb(0xFFFFFFFFu), const Drawing::Color& dark = Drawing::Color::FromArgb(0xFF1A1A1Au)) noexcept
```

为背景挑选可读前景色。

- 参数 `background`：背景色。
- 参数 `light`：浅色候选（默认白）。
- 参数 `dark`：深色候选（默认近黑）。
- 返回：对比度更高的候选。
#### `GuiColorContrast::EnsureContrast`（方法）

```cpp
static Drawing::Color EnsureContrast( const Drawing::Color& foreground, const Drawing::Color& background, Float32 minimum = 4.5f) noexcept
```

保证前景与背景达到最小对比度，不够就换成更合适的候选。

- 参数 `foreground`：期望前景色。
- 参数 `background`：背景色。
- 参数 `minimum`：最小对比度（WCAG AA 正文为 4.5）。
- 返回：满足对比度的前景色。
#### `GuiColorApply`（类型）

```cpp
class GuiColorApply {
```

把前景色写到具体控件（各控件字段名一致但基类没有 Foreground）。

- 说明：UiElement::ApplyThemeForeground 默认是空实现，只有覆盖过它的控件才生效； 样式与 XAML 的自动选色必须真正落到 TextBlock/Button 等字段上， 否则「自动选出的颜色」会被静默丢掉。
#### `GuiColorApply::Foreground`（方法）

```cpp
static bool Foreground(UiElement& element, const Drawing::Color& color)
```

写入前景色。

- 参数 `element`：目标控件。
- 参数 `color`：颜色。
- 返回：命中了具体控件字段返回 true。
#### `GuiColorApply::HasOwnBackground`（方法）

```cpp
static bool HasOwnBackground(const UiElement& element) noexcept
```

元素是否自带不透明背景（A != 0）。

- 参数 `element`：元素。
- 返回：自带背景返回 true。
#### `GuiTheme`（类型）

```cpp
struct GuiTheme final {
```

一套主题（调色板 + 应用逻辑）。

#### `GuiTheme::Palette`（字段）

```cpp
GuiPalette Palette
```

调色板。

#### `GuiTheme::Dark`（方法）

```cpp
static GuiTheme Dark()
```

暗色主题。

- 返回：主题。
#### `GuiTheme::Light`（方法）

```cpp
static GuiTheme Light()
```

亮色主题。

- 返回：主题。
#### `GuiTheme::FluentDark`（方法）

```cpp
static GuiTheme FluentDark()
```

Fluent（WinUI）暗色预设。

- 返回：主题。
#### `GuiTheme::FluentLight`（方法）

```cpp
static GuiTheme FluentLight()
```

Fluent（WinUI）亮色预设。

- 返回：主题。
#### `GuiTheme::WithAccent`（方法）

```cpp
static GuiTheme WithAccent(const Drawing::Color& accent)
```

以亮色为底、替换强调色。

- 参数 `accent`：强调色。
- 返回：主题。
#### `GuiTheme::Apply`（方法）

```cpp
void Apply(UiElement& root) const
```

递归应用主题默认样式；只给根元素铺窗口背景。

- 参数 `root`：根元素。
- 说明：子元素背景保持原值：若主题也覆盖子元素背景，调用方预先设置的 彩色色块、卡片表面与角标会被统一刷成窗口色，组合结果无法预期。
#### `ThemeTokens`（类型）

```cpp
struct ThemeTokens final {
```

设计令牌：把间距/圆角/字号从魔法数字变成语义刻度。

#### `ThemeTokens::SpaceExtraSmall`（字段）

```cpp
Int32 SpaceExtraSmall = 2
```

最小间距。

#### `ThemeTokens::SpaceSmall`（字段）

```cpp
Int32 SpaceSmall = 4
```

小间距。

#### `ThemeTokens::SpaceMedium`（字段）

```cpp
Int32 SpaceMedium = 8
```

中间距。

#### `ThemeTokens::SpaceLarge`（字段）

```cpp
Int32 SpaceLarge = 16
```

大间距。

#### `ThemeTokens::SpaceExtraLarge`（字段）

```cpp
Int32 SpaceExtraLarge = 24
```

最大间距。

#### `ThemeTokens::RadiusSmall`（字段）

```cpp
Int32 RadiusSmall = 4
```

小圆角。

#### `ThemeTokens::RadiusMedium`（字段）

```cpp
Int32 RadiusMedium = 8
```

中圆角。

#### `ThemeTokens::RadiusLarge`（字段）

```cpp
Int32 RadiusLarge = 14
```

大圆角。

#### `ThemeTokens::FontTitle`（字段）

```cpp
Int32 FontTitle = 2
```

标题字号（FontScale）。

#### `ThemeTokens::FontHero`（字段）

```cpp
Int32 FontHero = 3
```

主标题字号。

#### `ThemeTokens::Spacing`（方法）

```cpp
Int32 Spacing(Int32 level) const noexcept
```

按 0..4 取间距刻度（越界钳制）。

- 参数 `level`：刻度。
- 返回：像素值。
#### `ThemeTokens::Radius`（方法）

```cpp
Int32 Radius(Int32 level) const noexcept
```

按 0..2 取圆角刻度（越界钳制）。

- 参数 `level`：刻度。
- 返回：半径。
#### `ThemeTokens::Compact`（方法）

```cpp
static ThemeTokens Compact() noexcept
```

紧凑刻度：间距/圆角更小。

#### `ThemeTokens::Comfortable`（方法）

```cpp
static ThemeTokens Comfortable() noexcept
```

舒适刻度：间距/圆角更大。

#### `StyleSelector`（类型）

```cpp
struct StyleSelector final {
```

样式选择器；空字段表示不限制。

#### `StyleSelector::Type`（字段）

```cpp
String Type
```

类型名（如 Button）。

#### `StyleSelector::Key`（字段）

```cpp
String Key
```

StyleKey。

#### `StyleSelector::Name`（字段）

```cpp
String Name
```

元素 Name。

#### `StyleSelector::Class`（字段）

```cpp
String Class
```

样式类名（对应 UiElement::AddClass）。

#### `StyleSelector::Matches`（方法）

```cpp
bool Matches(const UiElement& element) const
```

是否匹配元素。

- 参数 `element`：元素。
- 返回：全部非空条件都满足时 true。
#### `StyleSelector::Specificity`（方法）

```cpp
Int32 Specificity() const noexcept
```

特异度：Key 4、Name/Class 2、Type 1。

- 返回：权重。
#### `GuiStyleValue`（类型）

```cpp
struct GuiStyleValue final {
```

样式属性的类型化值（自定义风格属性用）。

- 说明：固定的 StyleSetters 字段覆盖不了用户自己的控件属性。这里提供一个轻量 variant： 用户为自定义控件注册属性名 + setter，样式表里就能像内置字段一样写这些属性。
#### `GuiStyleValue::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

值类型。

#### `GuiStyleValue::Empty`（枚举值）

```cpp
Empty
```

空（不覆盖）。

#### `GuiStyleValue::Color`（枚举值）

```cpp
Color
```

颜色。

#### `GuiStyleValue::Int`（枚举值）

```cpp
Int
```

整数。

#### `GuiStyleValue::Float`（枚举值）

```cpp
Float
```

浮点数。

#### `GuiStyleValue::Bool`（枚举值）

```cpp
Bool
```

布尔。

#### `GuiStyleValue::Text`（枚举值）

```cpp
Text
```

文本。

#### `GuiStyleValue::Thickness`（枚举值）

```cpp
Thickness
```

四边厚度。

#### `GuiStyleValue::Type`（字段）

```cpp
Kind Type = Kind::Empty
```

当前类型。

#### `GuiStyleValue::ColorValue`（字段）

```cpp
Drawing::Color ColorValue
```

颜色值。

#### `GuiStyleValue::IntValue`（字段）

```cpp
Int32 IntValue
```

整数值。

#### `GuiStyleValue::FloatValue`（字段）

```cpp
Float32 FloatValue = 0.0f
```

浮点值。

#### `GuiStyleValue::BoolValue`（字段）

```cpp
bool BoolValue = false
```

布尔值。

#### `GuiStyleValue::TextValue`（字段）

```cpp
String TextValue
```

文本值。

#### `GuiStyleValue::ThicknessValue`（字段）

```cpp
UiThickness ThicknessValue
```

厚度值。

#### `GuiStyleValue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

#### `GuiStyleValue::IsColor`（方法）

```cpp
bool IsColor() const noexcept
```

是否为颜色。

#### `GuiStyleValue::IsInt`（方法）

```cpp
bool IsInt() const noexcept
```

是否为整数。

#### `GuiStyleValue::IsFloat`（方法）

```cpp
bool IsFloat() const noexcept
```

是否为浮点数。

#### `GuiStyleValue::IsBool`（方法）

```cpp
bool IsBool() const noexcept
```

是否为布尔。

#### `GuiStyleValue::IsText`（方法）

```cpp
bool IsText() const noexcept
```

是否为文本。

#### `GuiStyleValue::IsThickness`（方法）

```cpp
bool IsThickness() const noexcept
```

是否为厚度。

#### `GuiStyleValue::FromColor`（方法）

```cpp
static GuiStyleValue FromColor(const Drawing::Color& value)
```

构造颜色值。

#### `GuiStyleValue::FromInt`（方法）

```cpp
static GuiStyleValue FromInt(Int32 value)
```

构造整数值。

#### `GuiStyleValue::FromFloat`（方法）

```cpp
static GuiStyleValue FromFloat(Float32 value)
```

构造浮点值。

#### `GuiStyleValue::FromBool`（方法）

```cpp
static GuiStyleValue FromBool(bool value)
```

构造布尔值。

#### `GuiStyleValue::FromText`（方法）

```cpp
static GuiStyleValue FromText(String value)
```

构造文本值。

#### `GuiStyleValue::FromThickness`（方法）

```cpp
static GuiStyleValue FromThickness(const UiThickness& value)
```

构造厚度值。

#### `GuiStylePropertyRegistry`（类型）

```cpp
class GuiStylePropertyRegistry {
```

样式属性注册表：把「属性名」映射到「如何写到控件上」。

- 说明：这是自定义风格的关键扩展点：用户控件只需注册一次属性名与 setter， 之后样式表、ResourceDictionary 与触发器都能按同一个名字写这个属性。 内置属性（Opacity / CornerRadius / ZIndex 等）在首次使用时自动注册。
#### `GuiStylePropertyRegistry::Setter`（别名）

```cpp
using Setter = std::function<void(UiElement&, const GuiStyleValue&)>
```

属性 setter。

#### `GuiStylePropertyRegistry::Register`（方法）

```cpp
static bool Register(const String& name, Setter setter)
```

注册或替换一个属性。

- 参数 `name`：属性名（区分大小写）。
- 参数 `setter`：写入回调。
- 返回：成功返回 true。
#### `GuiStylePropertyRegistry::Unregister`（方法）

```cpp
static bool Unregister(const String& name)
```

注销属性。

- 参数 `name`：属性名。
- 返回：原本存在返回 true。
#### `GuiStylePropertyRegistry::IsRegistered`（方法）

```cpp
static bool IsRegistered(const String& name)
```

是否已注册。

- 参数 `name`：属性名。
- 返回：已注册返回 true。
#### `GuiStylePropertyRegistry::Count`（方法）

```cpp
static SizeType Count()
```

已注册属性数量（含内置）。

#### `GuiStylePropertyRegistry::Apply`（方法）

```cpp
static bool Apply(const String& name, UiElement& element, const GuiStyleValue& value)
```

把属性值写到元素上；未注册或空值忽略。

- 参数 `name`：属性名。
- 参数 `element`：目标元素。
- 参数 `value`：值。
- 返回：成功写入返回 true。
#### `StyleSetters`（类型）

```cpp
struct StyleSetters final {
```

一组可选样式字段；Empty/负值表示不覆盖。

#### `StyleSetters::Background`（字段）

```cpp
Drawing::Color Background = Drawing::Color::Empty
```

背景。

#### `StyleSetters::GradientTop`（字段）

```cpp
Drawing::Color GradientTop = Drawing::Color::Empty
```

渐变顶部。

#### `StyleSetters::GradientBottom`（字段）

```cpp
Drawing::Color GradientBottom = Drawing::Color::Empty
```

渐变底部。

#### `StyleSetters::BorderBrush`（字段）

```cpp
Drawing::Color BorderBrush = Drawing::Color::Empty
```

边框色。

#### `StyleSetters::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Empty
```

前景色。

#### `StyleSetters::ShadowColor`（字段）

```cpp
Drawing::Color ShadowColor = Drawing::Color::Empty
```

阴影色。

#### `StyleSetters::NormalBackground`（字段）

```cpp
Drawing::Color NormalBackground = Drawing::Color::Empty
```

按钮常态背景。

#### `StyleSetters::HoverBackground`（字段）

```cpp
Drawing::Color HoverBackground = Drawing::Color::Empty
```

按钮悬停背景。

#### `StyleSetters::PressedBackground`（字段）

```cpp
Drawing::Color PressedBackground = Drawing::Color::Empty
```

按钮按下背景。

#### `StyleSetters::ButtonBorder`（字段）

```cpp
Drawing::Color ButtonBorder = Drawing::Color::Empty
```

按钮边框。

#### `StyleSetters::TrackColor`（字段）

```cpp
Drawing::Color TrackColor = Drawing::Color::Empty
```

滑杆轨道。

#### `StyleSetters::ThumbColor`（字段）

```cpp
Drawing::Color ThumbColor = Drawing::Color::Empty
```

滑杆滑块。

#### `StyleSetters::StrokeColor`（字段）

```cpp
Drawing::Color StrokeColor = Drawing::Color::Empty
```

折线/图标描边色。

#### `StyleSetters::ChartBarColor`（字段）

```cpp
Drawing::Color ChartBarColor = Drawing::Color::Empty
```

柱状图柱色。

#### `StyleSetters::FillColor`（字段）

```cpp
Drawing::Color FillColor = Drawing::Color::Empty
```

进度条填充。

#### `StyleSetters::BorderThickness`（字段）

```cpp
Int32 BorderThickness = -1
```

边框厚度（-1 = 不覆盖）。

#### `StyleSetters::CornerRadius`（字段）

```cpp
Int32 CornerRadius = -1
```

圆角半径（-1 = 不覆盖）。

#### `StyleSetters::FontScale`（字段）

```cpp
Int32 FontScale
```

字体缩放（0 = 不覆盖）。

#### `StyleSetters::HasPadding`（字段）

```cpp
bool HasPadding = false
```

是否有内边距覆盖。

#### `StyleSetters::Padding`（字段）

```cpp
UiThickness Padding
```

内边距。

#### `StyleSetters::HasWidth`（字段）

```cpp
bool HasWidth = false
```

是否有宽度覆盖。

#### `StyleSetters::Width`（字段）

```cpp
Int32 Width
```

宽度。

#### `StyleSetters::HasHeight`（字段）

```cpp
bool HasHeight = false
```

是否有高度覆盖。

#### `StyleSetters::Height`（字段）

```cpp
Int32 Height
```

高度。

#### `StyleSetters::HasMargin`（字段）

```cpp
bool HasMargin = false
```

是否有外边距覆盖。

#### `StyleSetters::Margin`（字段）

```cpp
UiThickness Margin
```

外边距。

#### `StyleSetters::HasMinWidth`（字段）

```cpp
bool HasMinWidth = false
```

是否有最小宽度覆盖。

#### `StyleSetters::MinWidth`（字段）

```cpp
Int32 MinWidth
```

最小宽度。

#### `StyleSetters::HasMinHeight`（字段）

```cpp
bool HasMinHeight = false
```

是否有最小高度覆盖。

#### `StyleSetters::MinHeight`（字段）

```cpp
Int32 MinHeight
```

最小高度。

#### `StyleSetters::HasHorizontalAlignment`（字段）

```cpp
bool HasHorizontalAlignment = false
```

是否有水平对齐覆盖。

#### `StyleSetters::HorizontalAlignment`（字段）

```cpp
UiHorizontalAlignment HorizontalAlignment = UiHorizontalAlignment::Stretch
```

水平对齐。

#### `StyleSetters::HasVerticalAlignment`（字段）

```cpp
bool HasVerticalAlignment = false
```

是否有垂直对齐覆盖。

#### `StyleSetters::VerticalAlignment`（字段）

```cpp
UiVerticalAlignment VerticalAlignment = UiVerticalAlignment::Stretch
```

垂直对齐。

#### `StyleSetters::CustomProperties`（字段）

```cpp
std::vector<std::pair<String, GuiStyleValue>> CustomProperties
```

自定义命名属性（按注册顺序应用）。

#### `StyleSetters::SetProperty`（方法）

```cpp
bool SetProperty(const String& name, const GuiStyleValue& value)
```

设置自定义样式属性（同名覆盖）。

- 参数 `name`：已注册的属性名。
- 参数 `value`：属性值。
- 返回：成功返回 true；空名或空值返回 false。
#### `StyleSetters::GetProperty`（方法）

```cpp
bool GetProperty(const String& name, GuiStyleValue& output) const
```

取自定义样式属性。

- 参数 `name`：属性名。
- 参数 `output`：值。
- 返回：存在返回 true。
#### `StyleSetters::HasProperty`（方法）

```cpp
bool HasProperty(const String& name) const noexcept
```

是否有某个自定义属性。

- 参数 `name`：属性名。
- 返回：存在返回 true。
#### `StyleSetters::ApplyNeutral`（方法）

```cpp
void ApplyNeutral(UiElement& element) const
```

把本样式写过的字段恢复为中性默认值。

- 参数 `element`：目标元素。
- 说明：换肤（暗↔亮切样式集）时，只套新样式会留下旧样式写过的字段。 这里只重置「本样式确实会写」的字段，不碰调用方自己设的颜色， 再由新主题与新样式覆盖，得到确定的外观。 自定义命名属性无法反推默认值，不在此处理。
#### `StyleSetters::ApplyTo`（方法）

```cpp
void ApplyTo(UiElement& element) const
```

把显式字段写入元素。

- 参数 `element`：目标元素。
#### `GuiThemePreset`（类型）

```cpp
enum class GuiThemePreset : UInt8 {
```

主题预设。

#### `Classic`（枚举值）

```cpp
Classic
```

经典灰阶（默认）。

#### `Fluent`（枚举值）

```cpp
Fluent
```

Fluent / WinUI 调色板。

#### `ThemeController`（类型）

```cpp
class ThemeController final {
```

主题管理器：持有当前主题，切换时通知订阅者并可重新应用到元素树。

#### `ThemeController::Token`（别名）

```cpp
using Token = DelegateList<void(ThemeController&)>::Token
```

主题变化订阅令牌。

#### `ThemeController::ThemeController`（方法）

```cpp
ThemeController()
```

构造：默认暗色主题。

#### `ThemeController::ThemeController`（方法）

```cpp
explicit ThemeController(const GuiTheme& theme, bool dark = true) : current(theme) , isDark(dark)
```

以指定主题构造。

- 参数 `theme`：初始主题。
- 参数 `dark`：是否视为暗色主题。
#### `ThemeController::Current`（方法）

```cpp
const GuiTheme& Current() const noexcept
```

当前主题。

#### `ThemeController::IsDarkTheme`（方法）

```cpp
bool IsDarkTheme() const noexcept
```

当前是否为暗色主题。

#### `ThemeController::Preset`（方法）

```cpp
GuiThemePreset Preset() const noexcept
```

当前预设（Classic / Fluent）。

#### `ThemeController::SetPreset`（方法）

```cpp
void SetPreset(GuiThemePreset value, bool dark)
```

按预设与明暗切换主题（Fluent 用 WinUI 调色板）。

- 参数 `value`：预设。
- 参数 `dark`：true 用暗色。
#### `ThemeController::AddThemeChangedHandler`（方法）

```cpp
Token AddThemeChangedHandler(const Delegate<void(ThemeController&)>& handler)
```

订阅主题变化；返回令牌可移除。

- 参数 `handler`：回调。
- 返回：订阅令牌。
#### `ThemeController::RemoveThemeChangedHandler`（方法）

```cpp
bool RemoveThemeChangedHandler(Token token)
```

移除主题变化订阅。

- 参数 `token`：订阅令牌。
- 返回：移除成功返回 true。
#### `ThemeController::SetTheme`（方法）

```cpp
void SetTheme(const GuiTheme& theme, bool dark = false)
```

替换主题并通知订阅者。

- 参数 `theme`：新主题。
- 参数 `dark`：是否视为暗色主题。
#### `ThemeController::SetDark`（方法）

```cpp
void SetDark(bool dark)
```

切换暗色/亮色主题（相同状态不重复通知）。

- 参数 `dark`：true 使用暗色。
#### `ThemeController::ToggleDarkLight`（方法）

```cpp
void ToggleDarkLight()
```

在暗色与亮色之间切换。

#### `ThemeController::SetAccentColor`（方法）

```cpp
void SetAccentColor(const Drawing::Color& accent)
```

替换强调色并派生悬停/按下色。

- 参数 `accent`：新强调色。
#### `ThemeController::ApplyTo`（方法）

```cpp
void ApplyTo(UiElement& root) const
```

把当前主题应用到元素树。

- 参数 `root`：根元素。
#### `StyleRule`（类型）

```cpp
struct StyleRule final {
```

一条样式规则。

#### `StyleRule::Name`（字段）

```cpp
String Name
```

规则名（供 BasedOn 引用；可为空）。

#### `StyleRule::BasedOn`（字段）

```cpp
String BasedOn
```

基础规则名（对应 WPF 的 Style.BasedOn；可为空）。

#### `StyleRule::Selector`（字段）

```cpp
StyleSelector Selector
```

选择器。

#### `StyleRule::Setters`（字段）

```cpp
StyleSetters Setters
```

样式字段。

#### `StyleSheet`（类型）

```cpp
class StyleSheet final {
```

样式表：递归匹配并应用规则。

#### `StyleSheet::Add`（方法）

```cpp
void Add(StyleRule rule)
```

添加规则。

- 参数 `rule`：规则。
#### `StyleSheet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空规则。

#### `StyleSheet::RuleCount`（方法）

```cpp
SizeType RuleCount() const noexcept
```

规则数量。

- 返回：数量。
#### `StyleSheet::ApplyNeutral`（方法）

```cpp
void ApplyNeutral(UiElement& root) const
```

递归把本样式表写过的字段恢复为中性值。

- 参数 `root`：根元素。
#### `StyleSheet::Apply`（方法）

```cpp
void Apply(UiElement& root) const
```

递归应用样式表。

- 参数 `root`：根元素。
#### `ThemeStyleSet`（类型）

```cpp
class ThemeStyleSet final {
```

亮/暗两套样式，跟随主题自动切换。

- 说明：换肤时只套新样式会留下旧样式写过的字段：这里每次切换都先按当前主题 重置默认外观，再套对应的一套 StyleSheet，保证暗→亮→暗 来回切换不残留。 根元素指针由调用方保证生命周期。
#### `ThemeStyleSet::Token`（别名）

```cpp
using Token = DelegateList<void(ThemeStyleSet&, bool dark)>::Token
```

主题变化订阅令牌。

#### `ThemeStyleSet::LightStyles`（字段）

```cpp
StyleSheet LightStyles
```

亮色样式表。

#### `ThemeStyleSet::DarkStyles`（字段）

```cpp
StyleSheet DarkStyles
```

暗色样式表。

#### `ThemeStyleSet::For`（方法）

```cpp
StyleSheet& For(bool dark) noexcept
```

按明暗取样式表。

- 参数 `dark`：true 取暗色。
- 返回：样式表引用。
#### `ThemeStyleSet::For`（方法）

```cpp
const StyleSheet& For(bool dark) const noexcept
```

按明暗取样式表（只读）。

#### `ThemeStyleSet::AddRule`（方法）

```cpp
void AddRule(bool dark, StyleRule rule)
```

向指定一侧追加一条规则。

- 参数 `dark`：true 加到暗色。
- 参数 `rule`：规则。
#### `ThemeStyleSet::RuleCount`（方法）

```cpp
SizeType RuleCount() const noexcept
```

两套规则总数。

#### `ThemeStyleSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空两套样式。

#### `ThemeStyleSet::Apply`（方法）

```cpp
void Apply(const ThemeController& controller, UiElement& root) const
```

应用当前主题 + 对应样式到元素树（不订阅）。

- 参数 `controller`：主题控制器。
- 参数 `root`：根元素。
#### `ThemeStyleSet::Bind`（方法）

```cpp
Token Bind(ThemeController& controller, UiElement& root)
```

订阅主题变化并立即应用一次。

- 参数 `controller`：主题控制器。
- 参数 `root`：根元素（生命周期须长于订阅）。
- 返回：订阅令牌。
#### `ThemeStyleSet::AddAppliedHandler`（方法）

```cpp
Token AddAppliedHandler(const Delegate<void(ThemeStyleSet&, bool)>& handler)
```

订阅「样式已随主题重新应用」。

- 参数 `handler`：回调（第二参数为当前是否暗色）。
- 返回：令牌。
#### `ThemeStyleSet::RemoveAppliedHandler`（方法）

```cpp
bool RemoveAppliedHandler(Token token)
```

移除「重新应用」订阅。

#### `ThemeStyleSet::Unbind`（方法）

```cpp
void Unbind() noexcept
```

解绑根元素（不解除主题订阅，只让回调不再作用于它）。

## ASL/Gui/GuiThemingMore.h

#### `AccentPalette`（类型）

```cpp
struct AccentPalette final {
```

由强调色派生的配色组。

#### `AccentPalette::FromArgb`（方法）

```cpp
Drawing::Color Base = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

基础强调色。

#### `AccentPalette::FromArgb`（方法）

```cpp
Drawing::Color Hover = Drawing::Color::FromArgb(0xFF6BA0FFu)
```

悬停色（向白色混合）。

#### `AccentPalette::FromArgb`（方法）

```cpp
Drawing::Color Pressed = Drawing::Color::FromArgb(0xFF3A6FD8u)
```

按下色（向黑色混合）。

#### `AccentPalette::FromArgb`（方法）

```cpp
Drawing::Color Soft = Drawing::Color::FromArgb(0x334F8CFFu)
```

柔和背景色（低 Alpha）。

#### `AccentPalette::OnAccent`（字段）

```cpp
Drawing::Color OnAccent = Drawing::Color::White
```

强调色上的前景色（黑或白）。

#### `AccentPalette::From`（方法）

```cpp
static AccentPalette From(const Drawing::Color& base)
```

由基础色派生整套强调色。

- 参数 `base`：基础强调色。
- 返回：派生配色。
#### `AnimatedTheme`（类型）

```cpp
class AnimatedTheme final {
```

两套主题之间的进度插值。

#### `AnimatedTheme::Easing`（字段）

```cpp
GuiEasing Easing = EaseInOutCubic
```

缓动函数。

#### `AnimatedTheme::AnimatedTheme`（方法）

```cpp
AnimatedTheme() : fromTheme(GuiTheme::Dark()) , toTheme(GuiTheme::Dark())
```

构造：默认从暗色开始。

#### `AnimatedTheme::SetImmediate`（方法）

```cpp
void SetImmediate(const GuiTheme& theme)
```

立即设置为指定主题（不播放动画）。

- 参数 `theme`：主题。
#### `AnimatedTheme::TransitionTo`（方法）

```cpp
void TransitionTo(const GuiTheme& target, double seconds)
```

从当前取样主题过渡到目标主题。

- 参数 `target`：目标主题。
- 参数 `seconds`：时长（秒，负值按 0）。
#### `AnimatedTheme::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进动画。

- 参数 `deltaSeconds`：增量（秒，负值忽略）。
#### `AnimatedTheme::IsAnimating`（方法）

```cpp
bool IsAnimating() const noexcept
```

是否仍在过渡。

#### `AnimatedTheme::Progress`（方法）

```cpp
float Progress() const noexcept
```

原始进度（0..1）。

#### `AnimatedTheme::Target`（方法）

```cpp
const GuiTheme& Target() const noexcept
```

目标主题。

#### `AnimatedTheme::Sample`（方法）

```cpp
GuiTheme Sample() const
```

按当前进度取样主题。

- 返回：插值后的主题。
#### `ThemeManager`（类型）

```cpp
class ThemeManager final {
```

命名主题注册表。

#### `ThemeManager::ThemeManager`（方法）

```cpp
ThemeManager()
```

构造：默认注册 Dark 与 Light。

#### `ThemeManager::Register`（方法）

```cpp
void Register(const String& name, const GuiTheme& theme)
```

注册或覆盖命名主题。

- 参数 `name`：名称。
- 参数 `theme`：主题。
#### `ThemeManager::Has`（方法）

```cpp
bool Has(const String& name) const
```

是否存在指定名称。

- 参数 `name`：名称。
- 返回：存在返回 true。
#### `ThemeManager::SetTheme`（方法）

```cpp
bool SetTheme(const String& name)
```

切换当前主题；未知名称返回 false。

- 参数 `name`：名称。
- 返回：切换成功返回 true。
#### `ThemeManager::CurrentTheme`（方法）

```cpp
const GuiTheme& CurrentTheme() const noexcept
```

当前主题。

#### `ThemeManager::CurrentThemeName`（方法）

```cpp
const String& CurrentThemeName() const noexcept
```

当前主题名称。

#### `ThemeManager::ThemeCount`（方法）

```cpp
SizeType ThemeCount() const noexcept
```

注册主题数量。

#### `ThemeManager::Apply`（方法）

```cpp
void Apply(UiElement& root) const
```

把当前主题应用到元素树。

- 参数 `root`：根元素。
#### `ThemeManager::ApplyStyled`（方法）

```cpp
void ApplyStyled(UiElement& root, const StyleSheet& sheet) const
```

先应用当前主题再应用样式表。

- 参数 `root`：根元素。
- 参数 `sheet`：样式表。
## ASL/Gui/GuiTransitions.h

#### `FloatKeyframe`（类型）

```cpp
struct FloatKeyframe final {
```

浮点关键帧。

#### `FloatKeyframe::Time`（字段）

```cpp
double Time = 0.0
```

时间（秒）。

#### `FloatKeyframe::Value`（字段）

```cpp
float Value = 0.0f
```

数值。

#### `FloatKeyframe::Easing`（字段）

```cpp
GuiEasing Easing = EaseLinear
```

进入本关键帧所用的缓动。

#### `FloatTrack`（类型）

```cpp
class FloatTrack final {
```

浮点关键帧轨道。

#### `FloatTrack::Keyframes`（字段）

```cpp
std::vector<FloatKeyframe> Keyframes
```

关键帧（按时间升序）。

#### `FloatTrack::Loop`（字段）

```cpp
bool Loop = false
```

是否循环。

#### `FloatTrack::Add`（方法）

```cpp
void Add(double time, float value, GuiEasing easing = EaseLinear)
```

插入关键帧并保持时间升序。

- 参数 `time`：时间（秒，负值按 0）。
- 参数 `value`：数值。
- 参数 `easing`：缓动。
#### `FloatTrack::Duration`（方法）

```cpp
double Duration() const noexcept
```

轨道时长（最后一个关键帧的时间）。

#### `FloatTrack::Sample`（方法）

```cpp
float Sample(double time) const noexcept
```

按绝对时间取样。

- 参数 `time`：时间（秒）。
- 返回：插值结果；空轨道返回 0。
#### `ColorKeyframe`（类型）

```cpp
struct ColorKeyframe final {
```

颜色关键帧。

#### `ColorKeyframe::Time`（字段）

```cpp
double Time = 0.0
```

时间（秒）。

#### `ColorKeyframe::Value`（字段）

```cpp
Drawing::Color Value = Drawing::Color::Transparent
```

颜色。

#### `ColorKeyframe::Easing`（字段）

```cpp
GuiEasing Easing = EaseLinear
```

进入本关键帧所用的缓动。

#### `ColorTrack`（类型）

```cpp
class ColorTrack final {
```

颜色关键帧轨道。

#### `ColorTrack::Keyframes`（字段）

```cpp
std::vector<ColorKeyframe> Keyframes
```

关键帧（按时间升序）。

#### `ColorTrack::Loop`（字段）

```cpp
bool Loop = false
```

是否循环。

#### `ColorTrack::Add`（方法）

```cpp
void Add(double time, const Drawing::Color& value, GuiEasing easing = EaseLinear)
```

插入关键帧并保持时间升序。

- 参数 `time`：时间（秒，负值按 0）。
- 参数 `value`：颜色。
- 参数 `easing`：缓动。
#### `ColorTrack::Duration`（方法）

```cpp
double Duration() const noexcept
```

轨道时长。

#### `ColorTrack::Sample`（方法）

```cpp
Drawing::Color Sample(double time) const noexcept
```

按绝对时间取样。

- 参数 `time`：时间（秒）。
- 返回：插值颜色；空轨道返回透明。
#### `StoryboardStep`（类型）

```cpp
struct StoryboardStep final {
```

故事板步骤：一段时长内同时驱动一个数值与一个颜色。

#### `StoryboardStep::Duration`（字段）

```cpp
double Duration = 0.25
```

时长（秒）。

#### `StoryboardStep::Easing`（字段）

```cpp
GuiEasing Easing = EaseLinear
```

缓动。

#### `StoryboardStep::Numbers`（字段）

```cpp
FloatTween Numbers
```

数值补间。

#### `StoryboardStep::Colors`（字段）

```cpp
ColorTween Colors
```

颜色补间。

#### `StoryboardStep::AnimateColor`（字段）

```cpp
bool AnimateColor = false
```

是否取样颜色（false 时 SampleColor 返回 To 以外的透明色）。

#### `Storyboard`（类型）

```cpp
class Storyboard final {
```

顺序故事板。

#### `Storyboard::Steps`（字段）

```cpp
std::vector<StoryboardStep> Steps
```

步骤列表。

#### `Storyboard::Loop`（字段）

```cpp
bool Loop = false
```

是否循环。

#### `Storyboard::Reset`（方法）

```cpp
void Reset() noexcept
```

重置到第一步起点。

#### `Storyboard::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进时间。

- 参数 `deltaSeconds`：增量（秒，负值按 0）。
#### `Storyboard::CurrentStepIndex`（方法）

```cpp
SizeType CurrentStepIndex() const noexcept
```

当前步骤下标（空故事板为 0）。

#### `Storyboard::Progress`（方法）

```cpp
float Progress() const noexcept
```

当前步骤进度（0..1）。

#### `Storyboard::Finished`（方法）

```cpp
bool Finished() const noexcept
```

是否全部完成（循环模式永不完成）。

#### `Storyboard::SampleNumber`（方法）

```cpp
float SampleNumber() const noexcept
```

取样当前步骤的数值。

- 返回：缓动后的数值。
#### `Storyboard::SampleColor`（方法）

```cpp
Drawing::Color SampleColor() const noexcept
```

取样当前步骤的颜色。

- 返回：缓动后的颜色；步骤未启用颜色时返回透明。
#### `YoyoTransition`（类型）

```cpp
class YoyoTransition final {
```

自动往返的补间。

#### `YoyoTransition::Tween`（字段）

```cpp
FloatTween Tween
```

补间。

#### `YoyoTransition::Duration`（字段）

```cpp
double Duration = 0.5
```

单程时长（秒）。

#### `YoyoTransition::StartReversed`（字段）

```cpp
bool StartReversed = false
```

是否从终点方向开始。

#### `YoyoTransition::Reset`（方法）

```cpp
void Reset() noexcept
```

重置。

#### `YoyoTransition::Advance`（方法）

```cpp
void Advance(double deltaSeconds) noexcept
```

推进时间（在 2×Duration 处回绕）。

- 参数 `deltaSeconds`：增量（秒，负值按 0）。
#### `YoyoTransition::Progress`（方法）

```cpp
float Progress() const noexcept
```

三角波进度（0..1，自动往返）。

#### `YoyoTransition::Sample`（方法）

```cpp
float Sample() const noexcept
```

取样补间。

- 返回：往返插值结果。
## ASL/Gui/GuiTriggersMore.h

#### `GuiCondition`（类型）

```cpp
class GuiCondition final {
```

可组合的样式条件。

#### `GuiCondition::Predicate`（别名）

```cpp
using Predicate = std::function<bool(const UiElement&)>
```

条件判定函数。

#### `GuiCondition::GuiCondition`（方法）

```cpp
GuiCondition()
```

空条件（永不成立）。

#### `GuiCondition::GuiCondition`（方法）

```cpp
GuiCondition(Predicate predicate, String description = String()) : predicateValue(std::move(predicate)) , description(std::move(description))
```

按判定函数构造。

- 参数 `predicate`：判定函数。
- 参数 `description`：调试描述。
#### `GuiCondition::Matches`（方法）

```cpp
bool Matches(const UiElement& element) const
```

判定元素是否满足条件。

- 参数 `element`：目标元素。
- 返回：满足返回 true。
#### `GuiCondition::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否有有效判定函数。

#### `GuiCondition::Description`（方法）

```cpp
const String& Description() const noexcept
```

调试描述。

#### `GuiCondition::StyleKeyEquals`（方法）

```cpp
static GuiCondition StyleKeyEquals(String expected)
```

StyleKey 相等条件。

#### `GuiCondition::HasClass`（方法）

```cpp
static GuiCondition HasClass(String className)
```

样式类条件。

#### `GuiCondition::NameEquals`（方法）

```cpp
static GuiCondition NameEquals(String expected)
```

元素名条件。

#### `GuiCondition::TypeEquals`（方法）

```cpp
static GuiCondition TypeEquals(String expected)
```

控件类型条件。

#### `GuiCondition::MouseOver`（方法）

```cpp
static GuiCondition MouseOver()
```

鼠标悬停条件。

#### `GuiCondition::KeyboardFocused`（方法）

```cpp
static GuiCondition KeyboardFocused()
```

键盘焦点条件。

#### `GuiCondition::Boolean`（方法）

```cpp
static GuiCondition Boolean( std::function<bool(const UiElement&)> selector, bool expected)
```

布尔属性条件。

- 参数 `selector`：取值函数。
- 参数 `expected`：期望值。
#### `GuiCondition::Color`（方法）

```cpp
static GuiCondition Color( std::function<Drawing::Color(const UiElement&)> selector, Drawing::Color expected)
```

颜色属性条件。

#### `GuiCondition::Integer`（方法）

```cpp
static GuiCondition Integer( std::function<Int32(const UiElement&)> selector, Int32 expected)
```

整数属性条件。

#### `SameStyleValue`（方法）

```cpp
inline bool SameStyleValue(const GuiStyleValue& left, const GuiStyleValue& right)
```

类型化值比较（DataTrigger 的条件判定）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：类型与对应字段都相等时返回 true。
#### `MultiTrigger`（类型）

```cpp
class MultiTrigger final {
```

多条件触发器：全部条件同时成立才激活。

#### `MultiTrigger::Add`（方法）

```cpp
void Add(GuiCondition condition)
```

追加一个条件（AND）。

- 参数 `condition`：条件。
#### `MultiTrigger::SetSetter`（方法）

```cpp
void SetSetter(Trigger::Setter setter)
```

设置状态切换回调。

- 参数 `setter`：setter。
#### `MultiTrigger::Update`（方法）

```cpp
void Update(UiElement& element)
```

按当前状态求值（状态未变时不重复调用 setter）。

- 参数 `element`：目标元素。
#### `MultiTrigger::ForceUpdate`（方法）

```cpp
void ForceUpdate(UiElement& element)
```

强制重新求值。

- 参数 `element`：目标元素。
#### `MultiTrigger::IsActive`（方法）

```cpp
bool IsActive() const noexcept
```

当前是否激活。

#### `MultiTrigger::ConditionCount`（方法）

```cpp
SizeType ConditionCount() const noexcept
```

条件数量。

#### `MultiTrigger::Clear`（方法）

```cpp
void Clear() noexcept
```

清空条件。

#### `DataTrigger`（类型）

```cpp
class DataTrigger final {
```

数据触发器：取值与期望值相等时激活。

#### `DataTrigger::Selector`（别名）

```cpp
using Selector = std::function<GuiStyleValue(const UiElement&)>
```

取值函数。

#### `DataTrigger::DataTrigger`（方法）

```cpp
DataTrigger()
```

默认构造。

#### `DataTrigger::DataTrigger`（方法）

```cpp
DataTrigger(Selector selector, GuiStyleValue expected) : selectorValue(std::move(selector)) , expectedValue(std::move(expected))
```

按取值函数与期望值构造。

- 参数 `selector`：取值函数。
- 参数 `expected`：期望值。
#### `DataTrigger::SetSelector`（方法）

```cpp
void SetSelector(Selector selector)
```

替换取值函数。

- 参数 `selector`：取值函数。
#### `DataTrigger::SetExpected`（方法）

```cpp
void SetExpected(const GuiStyleValue& value)
```

替换期望值。

- 参数 `value`：期望值。
#### `DataTrigger::SetSetter`（方法）

```cpp
void SetSetter(Trigger::Setter setter)
```

设置状态切换回调。

- 参数 `setter`：setter。
#### `DataTrigger::Update`（方法）

```cpp
void Update(UiElement& element)
```

按当前状态求值。

- 参数 `element`：目标元素。
#### `DataTrigger::ForceUpdate`（方法）

```cpp
void ForceUpdate(UiElement& element)
```

强制重新求值。

- 参数 `element`：目标元素。
#### `DataTrigger::IsActive`（方法）

```cpp
bool IsActive() const noexcept
```

当前是否激活。

#### `MultiTriggerCollection`（类型）

```cpp
class MultiTriggerCollection {
```

多条件触发器集合。

#### `MultiTriggerCollection::Add`（方法）

```cpp
MultiTrigger& Add()
```

新增触发器并返回引用，便于继续 Add 条件。

- 返回：新增的触发器。
#### `MultiTriggerCollection::UpdateAll`（方法）

```cpp
void UpdateAll(UiElement& element)
```

求值全部触发器。

- 参数 `element`：目标元素。
#### `MultiTriggerCollection::ForceUpdateAll`（方法）

```cpp
void ForceUpdateAll(UiElement& element)
```

强制求值全部触发器。

- 参数 `element`：目标元素。
#### `MultiTriggerCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

触发器数量。

#### `MultiTriggerCollection::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `DataTriggerCollection`（类型）

```cpp
class DataTriggerCollection {
```

数据触发器集合。

#### `DataTriggerCollection::Add`（方法）

```cpp
void Add(DataTrigger::Selector selector, GuiStyleValue expected)
```

新增触发器。

- 参数 `selector`：取值函数。
- 参数 `expected`：期望值。
#### `DataTriggerCollection::UpdateAll`（方法）

```cpp
void UpdateAll(UiElement& element)
```

求值全部触发器。

- 参数 `element`：目标元素。
#### `DataTriggerCollection::ForceUpdateAll`（方法）

```cpp
void ForceUpdateAll(UiElement& element)
```

强制求值全部触发器。

- 参数 `element`：目标元素。
#### `DataTriggerCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

触发器数量。

#### `DataTriggerCollection::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `AdvancedTriggeredElement`（类型）

```cpp
class AdvancedTriggeredElement : public TriggeredElement {
```

带全部三类触发器的元素：渲染前自动求值。

#### `AdvancedTriggeredElement::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染前依次求值普通、多条件与数据触发器。

- 参数 `context`：绘制上下文。
#### `AdvancedTriggeredElement::MultiTriggers`（字段）

```cpp
MultiTriggerCollection MultiTriggers
```

多条件触发器集合。

#### `AdvancedTriggeredElement::DataTriggers`（字段）

```cpp
DataTriggerCollection DataTriggers
```

数据触发器集合。

## ASL/Gui/GuiWidgets.h

#### `GuiIconKind`（类型）

```cpp
enum class GuiIconKind : UInt8 {
```

内置矢量图标种类。

#### `Check`（枚举值）

```cpp
Check
```

勾选。

#### `ChevronRight`（枚举值）

```cpp
ChevronRight
```

右箭头。

#### `ChevronDown`（枚举值）

```cpp
ChevronDown
```

下箭头。

#### `ChevronUp`（枚举值）

```cpp
ChevronUp
```

上箭头。

#### `ChevronLeft`（枚举值）

```cpp
ChevronLeft
```

左箭头。

#### `Plus`（枚举值）

```cpp
Plus
```

加号。

#### `Minus`（枚举值）

```cpp
Minus
```

减号。

#### `Close`（枚举值）

```cpp
Close
```

关闭叉。

#### `Star`（枚举值）

```cpp
Star
```

五角星（Filled 决定空心/实心）。

#### `Info`（枚举值）

```cpp
Info
```

信息。

#### `Warning`（枚举值）

```cpp
Warning
```

警告。

#### `Play`（枚举值）

```cpp
Play
```

播放三角形。

#### `Pause`（枚举值）

```cpp
Pause
```

暂停双竖条。

#### `Refresh`（枚举值）

```cpp
Refresh
```

刷新。

#### `Download`（枚举值）

```cpp
Download
```

下载。

#### `Upload`（枚举值）

```cpp
Upload
```

上传。

#### `Home`（枚举值）

```cpp
Home
```

主页。

#### `Menu`（枚举值）

```cpp
Menu
```

汉堡菜单。

#### `Search`（枚举值）

```cpp
Search
```

搜索。

#### `Bell`（枚举值）

```cpp
Bell
```

铃铛。

#### `User`（枚举值）

```cpp
User
```

用户。

#### `Grid`（枚举值）

```cpp
Grid
```

九宫格。

#### `Settings`（枚举值）

```cpp
Settings
```

设置（齿轮近似）。

#### `Icon`（类型）

```cpp
class Icon final : public UiElement {
```

矢量图标。

#### `Icon::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Icon::Kind`（字段）

```cpp
GuiIconKind Kind = GuiIconKind::Check
```

图标种类。

#### `Icon::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

前景色。

#### `Icon::Thickness`（字段）

```cpp
Int32 Thickness = 2
```

线宽。

#### `Icon::Filled`（字段）

```cpp
bool Filled = false
```

实心绘制（目前用于 Star；其余图标忽略）。

#### `Icon::Icon`（方法）

```cpp
Icon()
```

构造 `Icon`：按参数初始化实例。

#### `Icon::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

#### `Icon::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：固定 16×16 + 内边距。

#### `Icon::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染图标。

#### `Icon::RenderGlyph`（方法）

```cpp
void RenderGlyph(RenderContext& context, const UiRect& rect) const
```

在指定矩形内绘制图标（供其它部件复用，不依赖元素树）。

- 参数 `context`：渲染上下文。
- 参数 `rect`：目标矩形。
#### `IconButton`（类型）

```cpp
class IconButton final : public Button {
```

图标按钮：用矢量图标代替文本的按钮，保留点击/水波纹/键盘激活。

#### `IconButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `IconButton::Kind`（字段）

```cpp
GuiIconKind Kind = GuiIconKind::Settings
```

图标种类。

#### `IconButton::IconForeground`（字段）

```cpp
Drawing::Color IconForeground = Drawing::Color::Black
```

图标前景色。

#### `IconButton::IconThickness`（字段）

```cpp
Int32 IconThickness = 2
```

图标线宽。

#### `IconButton::IconFilled`（字段）

```cpp
bool IconFilled = false
```

实心绘制（目前只影响 Star）。

#### `IconButton::BoxSize`（字段）

```cpp
Int32 BoxSize = 32
```

方形边长下限（含内边距）。

#### `IconButton::IconButton`（方法）

```cpp
IconButton()
```

构造 `IconButton`：按参数初始化实例。

#### `IconButton::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色同时作用于图标。

#### `IconButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：正方形（边长不小于 16）。

#### `IconButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：背景 + 水波纹 + 居中图标（禁用时与文本按钮同色）。

#### `Badge`（类型）

```cpp
class Badge final : public UiElement {
```

圆角徽章。

#### `Badge::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Badge::Text`（字段）

```cpp
String Text
```

文本。

#### `Badge::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::White
```

前景色。

#### `Badge::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `Badge::Badge`（方法）

```cpp
Badge()
```

构造 `Badge`：按参数初始化实例。

#### `Badge::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本并使布局失效。

#### `Badge::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

#### `Badge::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色：背景用强调色，文字保持白色。

#### `Badge::ApplyThemeFontScale`（方法）

```cpp
void ApplyThemeFontScale(Int32 scale) override
```

主题字体缩放。

#### `Badge::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本 + 内边距。

#### `Badge::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：圆角底色 + 居中文本。

#### `Avatar`（类型）

```cpp
class Avatar final : public UiElement {
```

圆形头像。

#### `Avatar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Avatar::Initials`（字段）

```cpp
String Initials
```

首字母或短文本。

#### `Avatar::FromArgb`（方法）

```cpp
Drawing::Color Fill = Drawing::Color::FromArgb(0xFF6D28D9u)
```

圆的填充色。

#### `Avatar::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::White
```

文字色。

#### `Avatar::Ring`（字段）

```cpp
Drawing::Color Ring = Drawing::Color::Transparent
```

描边色（Transparent = 无）。

#### `Avatar::RingThickness`（字段）

```cpp
Int32 RingThickness = 2
```

描边厚度。

#### `Avatar::Avatar`（方法）

```cpp
Avatar()
```

构造 `Avatar`：按参数初始化实例。

#### `Avatar::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（圆形填充）。

#### `Avatar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：固定 40×40。

#### `Avatar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：圆底 + 居中首字母。

#### `Rating`（类型）

```cpp
class Rating final : public UiElement {
```

星级评分（悬停预览、点击与键盘改值）。

#### `Rating::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Rating::MaxValue`（字段）

```cpp
Int32 MaxValue = 5
```

星数（下限 1）。

#### `Rating::Value`（字段）

```cpp
Int32 Value
```

当前值（0..MaxValue；0 表示未评分）。

#### `Rating::HoverValue`（字段）

```cpp
Int32 HoverValue = -1
```

悬停预览值（-1 = 无悬停）；不放持久状态由鼠标移动维护。

#### `Rating::IsReadOnly`（字段）

```cpp
bool IsReadOnly = false
```

只读：不响应鼠标与键盘，只展示 Value。

#### `Rating::AllowClear`（字段）

```cpp
bool AllowClear = true
```

允许点击当前值清零（评分控件的常见语义）。

#### `Rating::ShowValueText`（字段）

```cpp
bool ShowValueText = false
```

是否在星星右侧绘制 "value/max" 文本。

#### `Rating::StarSize`（字段）

```cpp
Int32 StarSize = 18
```

单颗星的边长（下限 6）。

#### `Rating::Spacing`（字段）

```cpp
Int32 Spacing = 2
```

星间距（像素）。

#### `Rating::FromArgb`（方法）

```cpp
Drawing::Color FilledColor = Drawing::Color::FromArgb(0xFFF6B73Cu)
```

已点亮星色。

#### `Rating::FromArgb`（方法）

```cpp
Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFFFD166u)
```

悬停预览色。

#### `Rating::FromArgb`（方法）

```cpp
Drawing::Color EmptyColor = Drawing::Color::FromArgb(0xFFD9D9D9u)
```

未点亮星色。

#### `Rating::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

数值文本色。

#### `Rating::void`（方法）

```cpp
std::function<void(Rating&, Int32)> ValueChanged
```

值变化回调（参数 = 新值）。

#### `Rating::Rating`（方法）

```cpp
Rating()
```

构造：默认高度跟随星尺寸，按左上角对齐（不被父容器拉伸）。

#### `Rating::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：只读时不参与 Tab 导航。

- 返回：可编辑返回 true。
#### `Rating::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（点亮星与悬停色）。

#### `Rating::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（数值文本）。

#### `Rating::SetValue`（方法）

```cpp
void SetValue(Int32 value)
```

设置当前值：钳制到 [0, MaxValue] 并在变化时回调。

- 参数 `value`：新值。
#### `Rating::SetMaxValue`（方法）

```cpp
void SetMaxValue(Int32 maximum)
```

设置星数：小于 1 按 1 处理，收窄时同步钳制当前值。

- 参数 `maximum`：星数。
#### `Rating::ValueText`（方法）

```cpp
String ValueText() const
```

数值文本（"value/max"）。

- 返回：文本。
#### `Rating::GetStarRect`（方法）

```cpp
UiRect GetStarRect(Int32 index) const noexcept
```

计算第 index 颗星的矩形（表面坐标）；越界返回空矩形。

- 参数 `index`：星下标（0 起）。
- 返回：星矩形。
#### `Rating::ValueAt`（方法）

```cpp
Int32 ValueAt(Int32 x) const noexcept
```

横坐标映射到评分值（左侧外为 0，右侧外为 MaxValue）。

- 参数 `x`：表面 X 坐标。
- 返回：1..MaxValue 或 0。
#### `Rating::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：星带宽度（可选数值文本）+ 内边距。

- 参数 `available`：可用空间（未使用）。
- 返回：期望尺寸。
#### `Rating::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：更新悬停预览值。

- 参数 `args`：事件参数。
- 返回：指针在本控件内时返回 true。
#### `Rating::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：按点击位置设值；点当前值且在 AllowClear 时清零。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Rating::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/上下 ±1，Home/End 到两端，空格/回车在两端切换。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Rating::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：逐颗星（点亮/悬停/空心）+ 可选数值文本。

- 参数 `context`：渲染上下文。
#### `Chip`（类型）

```cpp
class Chip final : public UiElement {
```

可关闭的标签片（选中态 + 关闭按钮 + 点击/关闭回调）。

#### `Chip::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Chip::Text`（字段）

```cpp
String Text
```

文本。

#### `Chip::IsSelected`（字段）

```cpp
bool IsSelected = false
```

是否处于选中态（用 SelectedBackground 绘制）。

#### `Chip::ShowCloseButton`（字段）

```cpp
bool ShowCloseButton = true
```

是否显示右侧关闭叉。

#### `Chip::IsClosed`（字段）

```cpp
bool IsClosed = false
```

是否已被关闭（关闭后置 Collapsed）。

#### `Chip::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `Chip::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::White
```

文本色。

#### `Chip::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

常态背景。

#### `Chip::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF6FA2FFu)
```

悬停背景。

#### `Chip::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF2F6FE0u)
```

选中背景。

#### `Chip::BorderColor`（字段）

```cpp
Drawing::Color BorderColor = Drawing::Color::Transparent
```

边框色（Transparent = 无）。

#### `Chip::CloseSize`（字段）

```cpp
Int32 CloseSize = 8
```

关闭叉尺寸（下限 6）。

#### `Chip::void`（方法）

```cpp
std::function<void(Chip&)> Clicked
```

点击（非关闭区域）回调。

#### `Chip::void`（方法）

```cpp
std::function<void(Chip&)> Closed
```

关闭回调（只触发一次）。

#### `Chip::Chip`（方法）

```cpp
Chip()
```

构造：默认内边距与圆角。

#### `Chip::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，可用回车/空格点击。

- 返回：恒为 true。
#### `Chip::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色（背景）。

#### `Chip::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色（文本）。

#### `Chip::SetText`（方法）

```cpp
void SetText(String text)
```

设置文本并使布局失效。

- 参数 `text`：新文本。
#### `Chip::Close`（方法）

```cpp
void Close()
```

关闭：置 Collapsed 并回调一次；已关闭时重复调用无副作用。

#### `Chip::Reopen`（方法）

```cpp
void Reopen()
```

重新打开（恢复可见并允许再次关闭回调）。

#### `Chip::GetCloseRect`（方法）

```cpp
UiRect GetCloseRect() const noexcept
```

关闭按钮矩形（表面坐标）；不显示关闭按钮时为空矩形。

- 返回：叉形命中区域。
#### `Chip::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本 + 内边距 +（可选）关闭叉占位。

- 参数 `available`：可用空间（未使用）。
- 返回：期望尺寸。
#### `Chip::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：更新悬停底色。

- 参数 `args`：事件参数。
- 返回：指针在本控件内时返回 true。
#### `Chip::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：关闭叉上关闭，其余区域触发 Clicked。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Chip::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：回车/空格点击，Delete/Backspace 关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Chip::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：圆角底色 + 边框 + 文本 + 关闭叉。

- 参数 `context`：渲染上下文。
#### `SplitButton`（类型）

```cpp
class SplitButton final : public UiElement {
```

分裂按钮：左侧主操作 + 右侧箭头展开下拉菜单。

#### `SplitButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SplitButton::Text`（字段）

```cpp
String Text
```

主区域文本。

#### `SplitButton::Items`（字段）

```cpp
Collections::List<String> Items
```

下拉条目。

#### `SplitButton::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中条目（-1 = 无）。

#### `SplitButton::IsDropDownOpen`（字段）

```cpp
bool IsDropDownOpen = false
```

下拉是否展开。

#### `SplitButton::ArrowWidth`（字段）

```cpp
Int32 ArrowWidth = 22
```

右侧箭头区宽度。

#### `SplitButton::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 22
```

下拉条目行高。

#### `SplitButton::DropDownWidth`（字段）

```cpp
Int32 DropDownWidth = 160
```

下拉宽度（0 = 跟随按钮宽度）。

#### `SplitButton::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `SplitButton::FromArgb`（方法）

```cpp
Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

常态底色。

#### `SplitButton::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF6FA2FFu)
```

悬停底色。

#### `SplitButton::FromArgb`（方法）

```cpp
Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFF2F6FE0u)
```

按下底色。

#### `SplitButton::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::White
```

文本与箭头色。

#### `SplitButton::FromArgb`（方法）

```cpp
Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0x66FFFFFFu)
```

主区域与箭头之间的分隔线色。

#### `SplitButton::DropDownBackground`（字段）

```cpp
Drawing::Color DropDownBackground = Drawing::Color::White
```

下拉底色。

#### `SplitButton::DropDownForeground`（字段）

```cpp
Drawing::Color DropDownForeground = Drawing::Color::Black
```

下拉文本色。

#### `SplitButton::FromArgb`（方法）

```cpp
Drawing::Color DropDownBorder = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

下拉边框色。

#### `SplitButton::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFCCE8FFu)
```

下拉选中行底色。

#### `SplitButton::void`（方法）

```cpp
std::function<void(SplitButton&)> Clicked
```

主区域点击回调。

#### `SplitButton::void`（方法）

```cpp
std::function<void(SplitButton&, Int32)> SelectionChanged
```

下拉选中回调（参数 = 条目下标）。

#### `SplitButton::SplitButton`（方法）

```cpp
SplitButton()
```

构造：默认内边距与圆角。

#### `SplitButton::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘展开。

- 返回：恒为 true。
#### `SplitButton::SetText`（方法）

```cpp
void SetText(String text)
```

设置主文本并使布局失效。

- 参数 `text`：新文本。
#### `SplitButton::GetArrowRect`（方法）

```cpp
UiRect GetArrowRect() const noexcept
```

右侧箭头区矩形（表面坐标）。

- 返回：箭头命中区。
#### `SplitButton::GetDropDownRect`（方法）

```cpp
UiRect GetDropDownRect() const noexcept
```

下拉浮层矩形（按钮下方；未展开或没有条目时为空）。

- 返回：浮层矩形。
#### `SplitButton::GetItemRect`（方法）

```cpp
UiRect GetItemRect(Int32 index) const noexcept
```

第 index 个下拉条目的矩形；越界为空。

- 参数 `index`：条目下标。
- 返回：条目矩形。
#### `SplitButton::Select`（方法）

```cpp
void Select(Int32 index)
```

选中一个条目并回调。

- 参数 `index`：条目下标。
#### `SplitButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：文本 + 箭头 + 内边距，最小高度 26。

- 参数 `available`：可用空间（未使用）。
- 返回：期望尺寸。
#### `SplitButton::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：更新悬停态。

- 参数 `args`：事件参数。
- 返回：指针在按钮或浮层内时返回 true。
#### `SplitButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：条目选中 / 箭头展开 / 主区域点击 / 点外关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `SplitButton::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放：结束按下态。

- 参数 `args`：事件参数。
- 返回：按下过返回 true。
#### `SplitButton::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下展开/移动，回车选中，Esc 关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `SplitButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：按钮底色 + 文本 + 分隔线 + 箭头 + 可选下拉浮层。

- 参数 `context`：渲染上下文。
#### `DropdownButton`（类型）

```cpp
class DropdownButton final : public UiElement {
```

下拉按钮：整块按钮展开下拉，选中项显示为按钮文本。

#### `DropdownButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DropdownButton::Text`（字段）

```cpp
String Text
```

未选中任何条目时显示的文本。

#### `DropdownButton::Items`（字段）

```cpp
Collections::List<String> Items
```

下拉条目。

#### `DropdownButton::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中条目（-1 = 无）。

#### `DropdownButton::IsDropDownOpen`（字段）

```cpp
bool IsDropDownOpen = false
```

下拉是否展开。

#### `DropdownButton::ArrowWidth`（字段）

```cpp
Int32 ArrowWidth = 22
```

右侧箭头区宽度。

#### `DropdownButton::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 22
```

下拉条目行高。

#### `DropdownButton::DropDownWidth`（字段）

```cpp
Int32 DropDownWidth = 160
```

下拉宽度（0 = 跟随按钮宽度）。

#### `DropdownButton::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `DropdownButton::FromArgb`（方法）

```cpp
Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

常态底色。

#### `DropdownButton::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFE8E8E8u)
```

悬停底色。

#### `DropdownButton::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

文本与箭头色。

#### `DropdownButton::DropDownBackground`（字段）

```cpp
Drawing::Color DropDownBackground = Drawing::Color::White
```

下拉底色。

#### `DropdownButton::DropDownForeground`（字段）

```cpp
Drawing::Color DropDownForeground = Drawing::Color::Black
```

下拉文本色。

#### `DropdownButton::FromArgb`（方法）

```cpp
Drawing::Color DropDownBorder = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

下拉边框色。

#### `DropdownButton::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFCCE8FFu)
```

下拉选中行底色。

#### `DropdownButton::void`（方法）

```cpp
std::function<void(DropdownButton&, Int32)> SelectionChanged
```

下拉选中回调（参数 = 条目下标）。

#### `DropdownButton::DropdownButton`（方法）

```cpp
DropdownButton()
```

构造：默认内边距与圆角。

#### `DropdownButton::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘展开。

- 返回：恒为 true。
#### `DropdownButton::DisplayText`（方法）

```cpp
String DisplayText() const
```

当前显示文本：优先选中条目，否则 Text。

- 返回：显示文本。
#### `DropdownButton::GetArrowRect`（方法）

```cpp
UiRect GetArrowRect() const noexcept
```

右侧箭头区矩形（表面坐标）。

- 返回：箭头命中区。
#### `DropdownButton::GetDropDownRect`（方法）

```cpp
UiRect GetDropDownRect() const noexcept
```

下拉浮层矩形（按钮下方；未展开或没有条目时为空）。

- 返回：浮层矩形。
#### `DropdownButton::GetItemRect`（方法）

```cpp
UiRect GetItemRect(Int32 index) const noexcept
```

第 index 个下拉条目的矩形；越界为空。

- 参数 `index`：条目下标。
- 返回：条目矩形。
#### `DropdownButton::Select`（方法）

```cpp
void Select(Int32 index)
```

选中一个条目并回调。

- 参数 `index`：条目下标。
#### `DropdownButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：显示文本 + 箭头 + 内边距，最小高度 26。

- 参数 `available`：可用空间（未使用）。
- 返回：期望尺寸。
#### `DropdownButton::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：更新悬停态。

- 参数 `args`：事件参数。
- 返回：指针在按钮或浮层内时返回 true。
#### `DropdownButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：条目选中 / 按钮切换展开 / 点外关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `DropdownButton::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下展开/移动，回车选中，Esc 关闭。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `DropdownButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：按钮底色 + 显示文本 + 箭头 + 可选下拉浮层。

- 参数 `context`：渲染上下文。
#### `TagEditor`（类型）

```cpp
class TagEditor final : public UiElement {
```

标签输入框：已确认标签 + 末尾输入区，自动换行。

#### `TagEditor::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TagEditor::Tags`（字段）

```cpp
Collections::List<String> Tags
```

已确认的标签（顺序即显示顺序）。

#### `TagEditor::Text`（字段）

```cpp
String Text
```

当前输入缓冲。

#### `TagEditor::String`（方法）

```cpp
String Placeholder = String("Add tag...")
```

输入区占位文本。

#### `TagEditor::MaxTags`（字段）

```cpp
Int32 MaxTags
```

最大标签数（0 = 不限）。

#### `TagEditor::TagHeight`（字段）

```cpp
Int32 TagHeight = 20
```

标签行高。

#### `TagEditor::Spacing`（字段）

```cpp
Int32 Spacing = 4
```

标签间距与行距。

#### `TagEditor::IsReadOnly`（字段）

```cpp
bool IsReadOnly = false
```

只读：忽略键盘与删除。

#### `TagEditor::BackgroundColor`（字段）

```cpp
Drawing::Color BackgroundColor = Drawing::Color::White
```

背景色。

#### `TagEditor::FromArgb`（方法）

```cpp
Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

边框色。

#### `TagEditor::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

输入文本色。

#### `TagEditor::FromArgb`（方法）

```cpp
Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF909090u)
```

占位文本色。

#### `TagEditor::FromArgb`（方法）

```cpp
Drawing::Color TagBackground = Drawing::Color::FromArgb(0xFF4F8CFFu)
```

标签底色。

#### `TagEditor::TagForeground`（字段）

```cpp
Drawing::Color TagForeground = Drawing::Color::White
```

标签文本与关闭叉色。

#### `TagEditor::void`（方法）

```cpp
std::function<void(TagEditor&)> TagsChanged
```

标签集合变化回调。

#### `TagEditor::TagEditor`（方法）

```cpp
TagEditor()
```

构造：默认内边距与圆角。

#### `TagEditor::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航。

- 返回：恒为 true。
#### `TagEditor::AddTag`（方法）

```cpp
bool AddTag(String tag)
```

追加一个标签（裁剪空白；空串/重复/超上限返回 false）。

- 参数 `tag`：标签文本。
- 返回：已加入返回 true。
#### `TagEditor::RemoveTag`（方法）

```cpp
bool RemoveTag(Int32 index)
```

删除指定标签。

- 参数 `index`：标签下标。
- 返回：删除成功返回 true。
#### `TagEditor::ClearTags`（方法）

```cpp
void ClearTags()
```

清空全部标签。

#### `TagEditor::Contains`（方法）

```cpp
bool Contains(const String& tag) const
```

是否已包含某个标签。

- 参数 `tag`：标签文本。
- 返回：包含返回 true。
#### `TagEditor::CommitInput`（方法）

```cpp
void CommitInput()
```

提交当前输入（裁剪后加入并清空缓冲）。

#### `TagEditor::GetTagRect`（方法）

```cpp
UiRect GetTagRect(Int32 index) const
```

第 index 个标签的矩形（表面坐标）。

- 参数 `index`：标签下标。
- 返回：标签矩形；越界为空。
#### `TagEditor::GetTagCloseRect`（方法）

```cpp
UiRect GetTagCloseRect(Int32 index) const
```

第 index 个标签的关闭叉命中区。

- 参数 `index`：标签下标。
- 返回：关闭区；越界为空。
#### `TagEditor::GetInputRect`（方法）

```cpp
UiRect GetInputRect() const
```

输入区矩形。

- 返回：输入区。
#### `TagEditor::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按可用宽度模拟折行，得出总高。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `TagEditor::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：点击标签关闭叉删除，其余区域只消费事件。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `TagEditor::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：字符追加、退格删除、回车/逗号提交、Esc 清空缓冲。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `TagEditor::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：边框 + 标签（含关闭叉）+ 输入区文本/占位。

- 参数 `context`：渲染上下文。
## ASL/Gui/GuiWinUIAccordion.h

#### `AccordionSection`（类型）

```cpp
struct AccordionSection {
```

折叠面板的一段。

#### `AccordionSection::Header`（字段）

```cpp
String Header
```

标题文本。

#### `AccordionSection::IsExpanded`（字段）

```cpp
bool IsExpanded = false
```

是否展开。

#### `Accordion`（类型）

```cpp
class Accordion final : public Panel {
```

多段折叠面板。

#### `Accordion::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Accordion::Sections`（字段）

```cpp
Collections::List<AccordionSection> Sections
```

段列表（下标与子元素一一对应）。

#### `Accordion::FocusedIndex`（字段）

```cpp
Int32 FocusedIndex
```

键盘焦点所在段下标。

#### `Accordion::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 36
```

标题栏高度。

#### `Accordion::Spacing`（字段）

```cpp
Int32 Spacing = 4
```

段间距。

#### `Accordion::ContentInset`（字段）

```cpp
Int32 ContentInset = 8
```

内容左右内缩。

#### `Accordion::IsSingleExpand`（字段）

```cpp
bool IsSingleExpand = true
```

是否只允许同时展开一段。

#### `Accordion::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

收起状态标题底色。

#### `Accordion::FromArgb`（方法）

```cpp
Drawing::Color ExpandedHeaderBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

展开状态标题底色。

#### `Accordion::FromArgb`（方法）

```cpp
Drawing::Color HeaderForeground = Drawing::Color::FromArgb(0xFF202020u)
```

标题文字颜色。

#### `Accordion::FromArgb`（方法）

```cpp
Drawing::Color ContentBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

内容底色。

#### `Accordion::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

边框颜色。

#### `Accordion::FromArgb`（方法）

```cpp
Drawing::Color FocusColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

键盘焦点框颜色。

#### `Accordion::void`（方法）

```cpp
DelegateList<void(Accordion&, Int32, bool)> ExpandedChanged
```

展开状态变化通知（参数为段下标与新状态）。

#### `Accordion::AddSection`（方法）

```cpp
void AddSection(StringView header, UiElement* content, bool expanded = false)
```

追加一段（接管内容所有权）。

- 参数 `header`：标题。
- 参数 `content`：内容元素；nullptr 表示占位。
- 参数 `expanded`：初始是否展开。
#### `Accordion::SyncSections`（方法）

```cpp
void SyncSections()
```

补齐缺失的段（XAML 直接挂子元素时使用）。

#### `Accordion::SyncChildVisibility`（方法）

```cpp
void SyncChildVisibility()
```

按段状态同步子元素可见性（收起 = Collapsed）。

#### `Accordion::IsExpanded`（方法）

```cpp
bool IsExpanded(Int32 index) const
```

查询某段是否展开。

- 参数 `index`：段下标。
- 返回：展开返回 true。
#### `Accordion::ExpandedIndex`（方法）

```cpp
Int32 ExpandedIndex() const noexcept
```

第一个展开段的下标。

- 返回：下标；全部收起返回 -1。
#### `Accordion::SetExpanded`（方法）

```cpp
bool SetExpanded(Int32 index, bool expanded)
```

设置展开状态（单展开模式会收起其它段）。

- 参数 `index`：段下标。
- 参数 `expanded`：目标状态。
- 返回：发生变化返回 true。
#### `Accordion::Toggle`（方法）

```cpp
bool Toggle(Int32 index)
```

切换某段展开状态。

- 参数 `index`：段下标。
- 返回：发生变化返回 true。
#### `Accordion::SetFocusedIndex`（方法）

```cpp
bool SetFocusedIndex(Int32 index)
```

设置键盘焦点段（不改变展开状态）。

- 参数 `index`：段下标（钳制到有效范围）。
- 返回：发生变化返回 true。
#### `Accordion::HeaderRect`（方法）

```cpp
UiRect HeaderRect(Int32 index) const noexcept
```

标题栏矩形。

- 参数 `index`：段下标。
- 返回：矩形；越界返回空矩形。
#### `Accordion::ContentRect`（方法）

```cpp
UiRect ContentRect(Int32 index) const noexcept
```

内容矩形（收起时高度为 0）。

- 参数 `index`：段下标。
- 返回：矩形；越界返回空矩形。
#### `Accordion::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：标题栏 + 已展开内容的高度和。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Accordion::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：逐段放置标题与内容。

- 参数 `rect`：最终矩形。
#### `Accordion::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：段标题、展开内容底色、焦点框与箭头。

- 参数 `context`：渲染上下文。
#### `Accordion::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击标题：聚焦并切换展开状态。

- 参数 `args`：事件参数。
- 返回：命中标题返回 true。
#### `Accordion::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下/Home/End 移动焦点，空格/回车切换。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Accordion::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：标题颜色。
#### `Accordion::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：标题底色。
- 参数 `border`：边框颜色。
- 参数 `hover`：强调色（焦点框）。
## ASL/Gui/GuiWinUICarousel.h

#### `Carousel`（类型）

```cpp
class Carousel final : public UiElement {
```

封面流轮播控件。

#### `Carousel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Carousel::Items`（字段）

```cpp
Collections::List<String> Items
```

项标题。

#### `Carousel::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前居中项下标（空列表为 -1）。

#### `Carousel::ItemWidth`（字段）

```cpp
Int32 ItemWidth = 200
```

居中项宽度。

#### `Carousel::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 140
```

居中项高度。

#### `Carousel::SideScalePercent`（字段）

```cpp
Int32 SideScalePercent = 70
```

侧项缩放百分比（0..100）。

#### `Carousel::Spacing`（字段）

```cpp
Int32 Spacing = 90
```

侧项中心相对居中项中心的水平偏移。

#### `Carousel::ArrowSize`（字段）

```cpp
Int32 ArrowSize = 24
```

左右箭头边长。

#### `Carousel::IsLooping`（字段）

```cpp
bool IsLooping = true
```

是否循环浏览。

#### `Carousel::ShowArrows`（字段）

```cpp
bool ShowArrows = true
```

是否显示左右箭头。

#### `Carousel::FromArgb`（方法）

```cpp
Drawing::Color ItemBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

卡片底色。

#### `Carousel::FromArgb`（方法）

```cpp
Drawing::Color ItemBorder = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

卡片边框颜色。

#### `Carousel::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

文字颜色。

#### `Carousel::FromArgb`（方法）

```cpp
Drawing::Color Accent = Drawing::Color::FromArgb(0xFF0067C0u)
```

居中项强调色（边框与箭头）。

#### `Carousel::void`（方法）

```cpp
DelegateList<void(Carousel&, Int32)> SelectionChanged
```

选中项变化通知（参数为新的下标）。

#### `Carousel::void`（方法）

```cpp
DelegateList<void(Carousel&, RenderContext&, Int32, const UiRect&)> ItemRenderer
```

自定义项绘制回调（参数为下标与矩形；未设置时绘制标题）。

#### `Carousel::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中下标钳制到有效范围。

#### `Carousel::SetSelectedIndex`（方法）

```cpp
bool SetSelectedIndex(Int32 index)
```

选择指定项。

- 参数 `index`：目标下标（越界时钳制）。
- 返回：发生变化返回 true。
#### `Carousel::Next`（方法）

```cpp
bool Next()
```

下一项（循环或钳制）。

- 返回：发生变化返回 true。
#### `Carousel::Previous`（方法）

```cpp
bool Previous()
```

上一项（循环或钳制）。

- 返回：发生变化返回 true。
#### `Carousel::RelativeOffset`（方法）

```cpp
Int32 RelativeOffset(Int32 index) const noexcept
```

相对居中项的有符号偏移（循环时取最短环距）。

- 参数 `index`：项下标。
- 返回：偏移：0 居中、±1 为左右侧项、其余隐藏。
#### `Carousel::CenterRect`（方法）

```cpp
UiRect CenterRect() const noexcept
```

居中项矩形。

- 返回：矩形。
#### `Carousel::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

项矩形（仅居中项与相邻两项有值）。

- 参数 `index`：项下标。
- 返回：矩形；不可见项返回空矩形。
#### `Carousel::LeftArrowRect`（方法）

```cpp
UiRect LeftArrowRect() const noexcept
```

左箭头矩形。

- 返回：矩形；隐藏时为空。
#### `Carousel::RightArrowRect`（方法）

```cpp
UiRect RightArrowRect() const noexcept
```

右箭头矩形。

- 返回：矩形；隐藏时为空。
#### `Carousel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按可用空间与项尺寸决定期望尺寸。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Carousel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录矩形。

- 参数 `rect`：最终矩形。
#### `Carousel::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：侧项（变暗）→ 居中项 → 箭头。

- 参数 `context`：渲染上下文。
#### `Carousel::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：整体矩形。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `Carousel::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：箭头翻页、侧项切换、居中项不处理。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Carousel::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：向上/左切换上一项。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Carousel::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/Home/End 切换。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Carousel::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：文字颜色。
#### `Carousel::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：卡片底色。
- 参数 `border`：卡片边框。
- 参数 `hover`：强调色。
## ASL/Gui/GuiWinUIColor.h

#### `ColorSpectrum`（类型）

```cpp
class ColorSpectrum final : public UiElement {
```

颜色光谱：左侧为饱和度（横轴）/明度（纵轴）色板，右侧为色相条。 支持鼠标取色、方向键调色，以及 HSV/ARGB 互转。

#### `ColorSpectrum::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ColorSpectrum::Hue`（字段）

```cpp
Float64 Hue = 0.0
```

色相（0..360；超出范围自动环绕）。

#### `ColorSpectrum::Saturation`（字段）

```cpp
Float64 Saturation = 1.0
```

饱和度（0..1）。

#### `ColorSpectrum::Value`（字段）

```cpp
Float64 Value = 1.0
```

明度（0..1）。

#### `ColorSpectrum::HueBarWidth`（字段）

```cpp
Int32 HueBarWidth = 20
```

色相条宽度。

#### `ColorSpectrum::Gap`（字段）

```cpp
Int32 Gap = 8
```

色板与色相条的间距。

#### `ColorSpectrum::BlockSize`（字段）

```cpp
Int32 BlockSize = 2
```

色板渲染块大小（越小越细腻，1 = 逐像素）。

#### `ColorSpectrum::ThumbRadius`（字段）

```cpp
Int32 ThumbRadius = 5
```

缩略指示器半径。

#### `ColorSpectrum::FromArgb`（方法）

```cpp
Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF8A8A8Au)
```

边框颜色。

#### `ColorSpectrum::ThumbOutline`（字段）

```cpp
Drawing::Color ThumbOutline = Drawing::Color::White
```

指示器描边颜色。

#### `ColorSpectrum::void`（方法）

```cpp
DelegateList<void(ColorSpectrum&, Drawing::Color)> ColorChanged
```

颜色变化（参数为新颜色）。

#### `ColorSpectrum::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `ColorSpectrum::SelectedColor`（方法）

```cpp
Drawing::Color SelectedColor() const noexcept
```

当前 HSV 对应的 ARGB 颜色。

- 返回：不透明颜色。
#### `ColorSpectrum::HsvToColor`（方法）

```cpp
static Drawing::Color HsvToColor(Float64 hue, Float64 saturation, Float64 value) noexcept
```

把 HSV 转成 ARGB（H 环绕、S/V 钳制）。

- 参数 `hue`：色相（度）。
- 参数 `saturation`：饱和度。
- 参数 `value`：明度。
- 返回：不透明颜色。
#### `ColorSpectrum::ColorToHsv`（方法）

```cpp
static void ColorToHsv(const Drawing::Color& color, Float64& hue, Float64& saturation, Float64& value) noexcept
```

把 ARGB 转成 HSV；灰色时 Hue 为 0。

- 参数 `color`：输入颜色。
- 参数 `hue`：输出色相（度）。
- 参数 `saturation`：输出饱和度。
- 参数 `value`：输出明度。
#### `ColorSpectrum::SetColor`（方法）

```cpp
void SetColor(const Drawing::Color& color)
```

按 ARGB 颜色设置 HSV 并触发回调。

- 参数 `color`：输入颜色。
#### `ColorSpectrum::SetHsv`（方法）

```cpp
void SetHsv(Float64 hue, Float64 saturation, Float64 value)
```

按 HSV 设置颜色并触发回调。

- 参数 `hue`：色相（度）。
- 参数 `saturation`：饱和度。
- 参数 `value`：明度。
#### `ColorSpectrum::SpectrumRect`（方法）

```cpp
UiRect SpectrumRect() const noexcept
```

色板矩形（左侧，去掉色相条与间距）。

- 返回：色板矩形。
#### `ColorSpectrum::HueRect`（方法）

```cpp
UiRect HueRect() const noexcept
```

色相条矩形（右侧）。

- 返回：色相条矩形。
#### `ColorSpectrum::ThumbRect`（方法）

```cpp
UiRect ThumbRect() const noexcept
```

当前颜色的指示器矩形。

- 返回：指示器矩形。
#### `ColorSpectrum::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：默认 200×160，色相条与间距占用宽度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ColorSpectrum::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形。

- 参数 `rect`：最终矩形。
#### `ColorSpectrum::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：色板、色相条、边框与指示器。

- 参数 `context`：渲染上下文。
#### `ColorSpectrum::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：色板设置饱和度/明度，色相条设置色相。

- 参数 `args`：鼠标事件参数。
- 返回：命中控件返回 true。
#### `ColorSpectrum::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右调色相、上下调明度、PageUp/PageDown 调饱和度。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ColorSpectrum::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：指示器描边颜色。
#### `ColorSpectrum::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：未使用。
- 参数 `border`：边框颜色。
- 参数 `hover`：未使用。
## ASL/Gui/GuiWinUICommandPalette.h

#### `CommandPaletteItem`（类型）

```cpp
struct CommandPaletteItem {
```

命令面板中的一条命令。

#### `CommandPaletteItem::Title`（字段）

```cpp
String Title
```

标题（主文本）。

#### `CommandPaletteItem::Subtitle`（字段）

```cpp
String Subtitle
```

副标题（可选）。

#### `CommandPaletteItem::Shortcut`（字段）

```cpp
String Shortcut
```

快捷键提示（右侧）。

#### `CommandPalette`（类型）

```cpp
class CommandPalette final : public UiElement {
```

命令面板控件。

#### `CommandPalette::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `CommandPalette::Items`（字段）

```cpp
Collections::List<CommandPaletteItem> Items
```

全部命令。

#### `CommandPalette::Query`（字段）

```cpp
String Query
```

当前查询文本。

#### `CommandPalette::String`（方法）

```cpp
String Placeholder = String("输入命令…")
```

空查询时的占位文本。

#### `CommandPalette::IsOpen`（字段）

```cpp
bool IsOpen = false
```

是否展开。

#### `CommandPalette::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

选中项（过滤后列表中的位置，-1 = 无）。

#### `CommandPalette::SearchHeight`（字段）

```cpp
Int32 SearchHeight = 40
```

搜索行高度。

#### `CommandPalette::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 44
```

单行高度。

#### `CommandPalette::MaxVisible`（字段）

```cpp
Int32 MaxVisible = 8
```

最多显示的行数。

#### `CommandPalette::PanelWidth`（字段）

```cpp
Int32 PanelWidth = 420
```

面板宽度。

#### `CommandPalette::FromArgb`（方法）

```cpp
Drawing::Color PanelBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

面板底色。

#### `CommandPalette::FromArgb`（方法）

```cpp
Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

边框颜色。

#### `CommandPalette::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202020u)
```

标题颜色。

#### `CommandPalette::FromArgb`（方法）

```cpp
Drawing::Color SubtitleColor = Drawing::Color::FromArgb(0xFF808080u)
```

副标题/占位文本颜色。

#### `CommandPalette::FromArgb`（方法）

```cpp
Drawing::Color ShortcutColor = Drawing::Color::FromArgb(0xFF606060u)
```

快捷键颜色。

#### `CommandPalette::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFE5F1FBu)
```

选中行底色。

#### `CommandPalette::void`（方法）

```cpp
DelegateList<void(CommandPalette&, StringView)> QueryChanged
```

查询变化通知。

#### `CommandPalette::void`（方法）

```cpp
DelegateList<void(CommandPalette&, Int32)> ItemInvoked
```

命令触发通知（参数为原始 Items 下标）。

#### `CommandPalette::void`（方法）

```cpp
DelegateList<void(CommandPalette&)> Closed
```

面板关闭通知。

#### `CommandPalette::void`（方法）

```cpp
DelegateList<void(CommandPalette&, bool)> OpenChanged
```

展开状态变化通知。

#### `CommandPalette::CommandPalette`（方法）

```cpp
CommandPalette()
```

构造：默认不裁剪，便于作为覆盖层。

#### `CommandPalette::Open`（方法）

```cpp
bool Open(StringView initialQuery = StringView())
```

展开面板（可带初始查询）。

- 参数 `initialQuery`：初始查询。
- 返回：由关闭变为展开返回 true。
#### `CommandPalette::Close`（方法）

```cpp
bool Close()
```

关闭面板并清空查询。

- 返回：由展开变为关闭返回 true。
#### `CommandPalette::SetQuery`（方法）

```cpp
bool SetQuery(StringView query)
```

设置查询文本并重新过滤。

- 参数 `query`：查询。
- 返回：文本变化返回 true。
#### `CommandPalette::Matches`（方法）

```cpp
bool Matches(const CommandPaletteItem& item) const
```

判断命令是否匹配当前查询。

- 参数 `item`：命令。
- 返回：匹配返回 true。
#### `CommandPalette::FilteredCount`（方法）

```cpp
Int32 FilteredCount() const
```

过滤后的命令数量。

- 返回：数量。
#### `CommandPalette::VisibleCount`（方法）

```cpp
Int32 VisibleCount() const
```

可见行数（过滤数量按 MaxVisible 钳制）。

- 返回：可见行数。
#### `CommandPalette::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中位置钳制到有效范围。

#### `CommandPalette::SetSelectedIndex`（方法）

```cpp
bool SetSelectedIndex(Int32 index)
```

设置选中位置。

- 参数 `index`：过滤后列表位置。
- 返回：发生变化返回 true。
#### `CommandPalette::FilteredItem`（方法）

```cpp
const CommandPaletteItem* FilteredItem(Int32 position) const
```

取过滤后指定位置的命令。

- 参数 `position`：过滤后位置。
- 返回：命令指针；越界返回 nullptr。
#### `CommandPalette::SearchRect`（方法）

```cpp
UiRect SearchRect() const noexcept
```

搜索行矩形。

- 返回：矩形。
#### `CommandPalette::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 position) const noexcept
```

过滤后第 position 行的矩形。

- 参数 `position`：过滤后位置。
- 返回：矩形；越界返回空矩形。
#### `CommandPalette::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：展开时返回面板尺寸，关闭时为 0。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `CommandPalette::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录矩形并钳制选中。

- 参数 `rect`：最终矩形。
#### `CommandPalette::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：面板、搜索行与命令列表。

- 参数 `context`：渲染上下文。
#### `CommandPalette::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：展开时覆盖面板范围。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `CommandPalette::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：命令行触发，搜索行仅聚焦。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `CommandPalette::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：上下移动选中。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `CommandPalette::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：字符输入、Backspace、上下/Home/End、Enter、Escape。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `CommandPalette::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：标题颜色。
#### `CommandPalette::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：面板底色。
- 参数 `border`：边框颜色。
- 参数 `hover`：选中行底色。
## ASL/Gui/GuiWinUIExtra.h

#### `PipsPager`（类型）

```cpp
class PipsPager final : public UiElement {
```

分页圆点：显示当前位置并支持点击/键盘切换。

#### `PipsPager::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `PipsPager::PagerOrientation`（类型）

```cpp
enum class PagerOrientation : UInt8 {
```

方向。

#### `PipsPager::Horizontal`（枚举值）

```cpp
Horizontal
```

水平排列。

#### `PipsPager::Vertical`（枚举值）

```cpp
Vertical
```

垂直排列。

#### `PipsPager::NumberOfPages`（字段）

```cpp
Int32 NumberOfPages = 5
```

总页数。

#### `PipsPager::SelectedPageIndex`（字段）

```cpp
Int32 SelectedPageIndex
```

当前页（0 基）。

#### `PipsPager::Orientation`（字段）

```cpp
PagerOrientation Orientation = PagerOrientation::Horizontal
```

排列方向。

#### `PipsPager::PipSize`（字段）

```cpp
Int32 PipSize = 8
```

圆点直径。

#### `PipsPager::PipSpacing`（字段）

```cpp
Int32 PipSpacing = 6
```

圆点间距。

#### `PipsPager::WrapAround`（字段）

```cpp
bool WrapAround = true
```

是否首尾环绕。

#### `PipsPager::FromArgb`（方法）

```cpp
Drawing::Color PipColor = Drawing::Color::FromArgb(0x66FFFFFFu)
```

普通圆点色。

#### `PipsPager::FromArgb`（方法）

```cpp
Drawing::Color SelectedPipColor = Drawing::Color::FromArgb(0xFF4CC2FFu)
```

选中圆点色。

#### `PipsPager::void`（方法）

```cpp
DelegateList<void(PipsPager&, Int32)> SelectedIndexChanged
```

选中页变化（参数为新下标）。

#### `PipsPager::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `PipsPager::SetSelectedPage`（方法）

```cpp
bool SetSelectedPage(Int32 index)
```

设置当前页（越界忽略）。

- 参数 `index`：页下标。
- 返回：发生变化返回 true。
#### `PipsPager::Step`（方法）

```cpp
void Step(Int32 step)
```

前进/后退一页。

- 参数 `step`：步长（正负）。
#### `PipsPager::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `PipsPager::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `PipsPager::PipRect`（方法）

```cpp
UiRect PipRect(Int32 index) const noexcept
```

单个圆点矩形。

#### `PipsPager::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `PipsPager::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `PipsPager::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

函数 `OnKeyPressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `TwoPaneView`（类型）

```cpp
class TwoPaneView final : public Panel {
```

双窗格视图：按可用空间在 Wide/Tall/Narrow 间自适应。

#### `TwoPaneView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TwoPaneView::ViewMode`（类型）

```cpp
enum class ViewMode : UInt8 {
```

视图模式。

#### `TwoPaneView::Wide`（枚举值）

```cpp
Wide
```

宽屏：左右并排。

#### `TwoPaneView::Tall`（枚举值）

```cpp
Tall
```

高屏：上下排列。

#### `TwoPaneView::Narrow`（枚举值）

```cpp
Narrow
```

窄屏：只显示优先窗格。

#### `TwoPaneView::PanePriority`（类型）

```cpp
enum class PanePriority : UInt8 {
```

优先窗格。

#### `TwoPaneView::Pane1`（枚举值）

```cpp
Pane1
```

Pane1。

#### `TwoPaneView::Pane2`（枚举值）

```cpp
Pane2
```

Pane2。

#### `TwoPaneView::UseAutomaticMode`（字段）

```cpp
bool UseAutomaticMode = true
```

是否按尺寸自动选择模式。

#### `TwoPaneView::Mode`（字段）

```cpp
ViewMode Mode = ViewMode::Wide
```

强制模式（UseAutomaticMode = false 时生效）。

#### `TwoPaneView::Priority`（字段）

```cpp
PanePriority Priority = PanePriority::Pane1
```

窄屏显示的优先窗格。

#### `TwoPaneView::MinWideModeWidth`（字段）

```cpp
Int32 MinWideModeWidth = 641
```

进入 Wide 模式的最小宽度。

#### `TwoPaneView::MinTallModeHeight`（字段）

```cpp
Int32 MinTallModeHeight = 641
```

进入 Tall 模式的最小高度。

#### `TwoPaneView::Pane1Length`（字段）

```cpp
Int32 Pane1Length = 320
```

Wide 模式下 Pane1 宽度（0 = 与 Pane2 平分）。

#### `TwoPaneView::ColumnSpacing`（字段）

```cpp
Int32 ColumnSpacing
```

Wide 模式窗格间距。

#### `TwoPaneView::RowSpacing`（字段）

```cpp
Int32 RowSpacing
```

Tall 模式窗格间距。

#### `TwoPaneView::EffectiveMode`（字段）

```cpp
ViewMode EffectiveMode = ViewMode::Wide
```

当前实际模式。

#### `TwoPaneView::SetPane1`（方法）

```cpp
void SetPane1(UiElement* pane)
```

设置 Pane1（首个未占用槽位）。

#### `TwoPaneView::SetPane2`（方法）

```cpp
void SetPane2(UiElement* pane)
```

设置 Pane2（第二个槽位）。

#### `TwoPaneView::Pane1`（方法）

```cpp
UiElement* Pane1() const noexcept
```

Pane1。

#### `TwoPaneView::Pane2`（方法）

```cpp
UiElement* Pane2() const noexcept
```

Pane2。

#### `TwoPaneView::UpdateMode`（方法）

```cpp
ViewMode UpdateMode(const UiSize& available)
```

按可用尺寸更新模式。

- 参数 `available`：可用空间。
- 返回：实际模式。
#### `TwoPaneView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `TwoPaneView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& box) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `box`：分配到的矩形。
#### `TwoPaneView::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

函数 `RenderSelfAndChildren`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `TwoPaneView::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

函数 `HitTest`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `DropDownButton`（类型）

```cpp
class DropDownButton final : public UiElement {
```

带下拉菜单的按钮：整块点击展开，选中项回填到 Text。

#### `DropDownButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `DropDownButton::Text`（字段）

```cpp
String Text
```

按钮文本。

#### `DropDownButton::Items`（字段）

```cpp
Collections::List<String> Items
```

菜单条目。

#### `DropDownButton::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

选中条目（-1 = 无）。

#### `DropDownButton::IsOpen`（字段）

```cpp
bool IsOpen = false
```

菜单是否展开。

#### `DropDownButton::ArrowWidth`（字段）

```cpp
Int32 ArrowWidth = 22
```

箭头区宽度。

#### `DropDownButton::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 24
```

条目行高。

#### `DropDownButton::MenuMinWidth`（字段）

```cpp
Int32 MenuMinWidth = 140
```

菜单最小宽度（0 = 跟随按钮）。

#### `DropDownButton::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 4
```

圆角。

#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF2D2D30u)
```

常态/悬停/按下底色。

#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF3E3E42u`：输入参数 `xFF3E3E42u`。
- 返回：操作结果。
#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFF007ACC)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF007ACC`：输入参数 `xFF007ACC`。
- 返回：操作结果。
#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color MenuBackground = Drawing::Color::FromArgb(0xFF1E1E1Eu)
```

菜单底色与边框。

#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color MenuBorder = Drawing::Color::FromArgb(0xFF3F3F46u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF3F3F46u`：输入参数 `xFF3F3F46u`。
- 返回：操作结果。
#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

文本色。

#### `DropDownButton::FromArgb`（方法）

```cpp
Drawing::Color ItemHoverBackground = Drawing::Color::FromArgb(0xFF094771u)
```

条目悬停底色。

#### `DropDownButton::void`（方法）

```cpp
DelegateList<void(DropDownButton&)> Click
```

主区域点击。

#### `DropDownButton::void`（方法）

```cpp
DelegateList<void(DropDownButton&, Int32)> ItemInvoked
```

选中条目变化（参数为下标）。

#### `DropDownButton::void`（方法）

```cpp
DelegateList<void(DropDownButton&)> OpenChanged
```

展开状态变化。

#### `DropDownButton::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `DropDownButton::MenuRect`（方法）

```cpp
UiRect MenuRect() const noexcept
```

菜单区域（按钮下方）。

#### `DropDownButton::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

条目矩形。

#### `DropDownButton::SetOpen`（方法）

```cpp
void SetOpen(bool open)
```

设置展开状态。

#### `DropDownButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `DropDownButton::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `DropDownButton::ArrowRect`（方法）

```cpp
UiRect ArrowRect() const noexcept
```

箭头区矩形。

#### `DropDownButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `DropDownButton::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

函数 `OnMouseMove`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `DropDownButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `DropDownButton::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

函数 `OnMouseReleased`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `DropDownButton::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

函数 `OnKeyPressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `DropDownButton::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

函数 `ApplyThemeSurface`：按参数完成对应操作。

- 参数 `surface`：输入参数 `surface`。
- 参数 `border`：输入参数 `border`。
- 参数 `arg3`：输入参数 `const Drawing::Color&`。
- 返回：操作结果。
#### `ItemsRepeater`（类型）

```cpp
class ItemsRepeater final : public UiElement {
```

虚拟化列表：只渲染可视行，适合大列表。

#### `ItemsRepeater::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ItemsRepeater::ItemCount`（字段）

```cpp
Int32 ItemCount
```

条目总数。

#### `ItemsRepeater::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 24
```

条目高度。

#### `ItemsRepeater::ItemSpacing`（字段）

```cpp
Int32 ItemSpacing
```

条目间距。

#### `ItemsRepeater::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 无）。

#### `ItemsRepeater::ScrollOffset`（字段）

```cpp
Int32 ScrollOffset
```

滚动偏移（像素）。

#### `ItemsRepeater::WheelStep`（字段）

```cpp
Int32 WheelStep = 60
```

滚轮每 120 增量滚动的像素。

#### `ItemsRepeater::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF1E1E1Eu)
```

列表底色。

#### `ItemsRepeater::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF094771u)
```

选中行底色。

#### `ItemsRepeater::void`（方法）

```cpp
Delegate<void(RenderContext&, Int32, const UiRect&)> ItemTemplate
```

可视化回调：context / 下标 / 行矩形。

#### `ItemsRepeater::void`（方法）

```cpp
DelegateList<void(ItemsRepeater&, Int32)> ItemInvoked
```

条目点击。

#### `ItemsRepeater::void`（方法）

```cpp
DelegateList<void(ItemsRepeater&, Int32)> SelectionChanged
```

选中下标变化。

#### `ItemsRepeater::void`（方法）

```cpp
DelegateList<void(ItemsRepeater&, Int32)> Scrolled
```

滚动（参数为新偏移）。

#### `ItemsRepeater::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `ItemsRepeater::RowStride`（方法）

```cpp
Int32 RowStride() const noexcept
```

行距（含间距）。

#### `ItemsRepeater::ContentHeight`（方法）

```cpp
Int32 ContentHeight() const noexcept
```

内容总高度。

#### `ItemsRepeater::FirstVisibleIndex`（方法）

```cpp
Int32 FirstVisibleIndex() const noexcept
```

首个可见行。

#### `ItemsRepeater::MaxScroll`（方法）

```cpp
Int32 MaxScroll() const noexcept
```

最大滚动偏移。

#### `ItemsRepeater::SetScrollOffset`（方法）

```cpp
bool SetScrollOffset(Int32 offset)
```

滚动到指定偏移（自动钳制）。

- 返回：发生变化返回 true。
#### `ItemsRepeater::ScrollToItem`（方法）

```cpp
void ScrollToItem(Int32 index)
```

滚动到指定条目。

#### `ItemsRepeater::SetSelectedIndex`（方法）

```cpp
bool SetSelectedIndex(Int32 index)
```

设置选中行并滚动到可见。

- 返回：发生变化返回 true。
#### `ItemsRepeater::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `ItemsRepeater::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `ItemsRepeater::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

条目矩形（含滚动偏移）。

#### `ItemsRepeater::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `ItemsRepeater::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

函数 `HitTest`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `ItemsRepeater::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

函数 `OnMouseWheel`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `ItemsRepeater::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：鼠标事件参数。
- 返回：操作结果。
#### `ItemsRepeater::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

函数 `OnKeyPressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `TeachingTip`（类型）

```cpp
class TeachingTip final : public UiElement {
```

指向目标矩形的教学提示；点外部或关闭按钮关闭。

#### `TeachingTip::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TeachingTip::TipPlacement`（类型）

```cpp
enum class TipPlacement : UInt8 {
```

相对目标的位置。

#### `TeachingTip::Top`（枚举值）

```cpp
Top
```

目标上方。

#### `TeachingTip::Bottom`（枚举值）

```cpp
Bottom
```

目标下方。

#### `TeachingTip::Left`（枚举值）

```cpp
Left
```

目标左侧。

#### `TeachingTip::Right`（枚举值）

```cpp
Right
```

目标右侧。

#### `TeachingTip::Title`（字段）

```cpp
String Title
```

标题。

#### `TeachingTip::Subtitle`（字段）

```cpp
String Subtitle
```

副标题/正文。

#### `TeachingTip::IsOpen`（字段）

```cpp
bool IsOpen = false
```

是否显示。

#### `TeachingTip::Target`（字段）

```cpp
UiRect Target
```

指向的目标矩形（表面坐标）。

#### `TeachingTip::Placement`（字段）

```cpp
TipPlacement Placement = TipPlacement::Bottom
```

摆放方向。

#### `TeachingTip::TipWidth`（字段）

```cpp
Int32 TipWidth = 260
```

提示宽度。

#### `TeachingTip::TipHeight`（字段）

```cpp
Int32 TipHeight
```

提示高度（0 = 按内容估算）。

#### `TeachingTip::Gap`（字段）

```cpp
Int32 Gap = 8
```

与目标的间距。

#### `TeachingTip::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 6
```

圆角。

#### `TeachingTip::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF252526u)
```

底色。

#### `TeachingTip::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFF3F3F46u)
```

边框色。

#### `TeachingTip::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

标题/正文色。

#### `TeachingTip::FromArgb`（方法）

```cpp
Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFF9A9A9Au)
```

关闭按钮色。

#### `TeachingTip::void`（方法）

```cpp
DelegateList<void(TeachingTip&, bool)> OpenChanged
```

展示/关闭通知（参数为是否打开）。

#### `TeachingTip::void`（方法）

```cpp
DelegateList<void(TeachingTip&)> Closed
```

点击关闭按钮（LightDismiss 为 false）。

#### `TeachingTip::Open`（方法）

```cpp
void Open()
```

打开提示。

#### `TeachingTip::Close`（方法）

```cpp
void Close(bool lightDismiss = false)
```

关闭提示。

- 参数 `lightDismiss`：是否由点外部触发。
#### `TeachingTip::SetOpen`（方法）

```cpp
void SetOpen(bool open)
```

设置打开状态。

#### `TeachingTip::TipRect`（方法）

```cpp
UiRect TipRect() const noexcept
```

提示矩形（按目标与方向计算）。

#### `TeachingTip::CloseButtonRect`（方法）

```cpp
UiRect CloseButtonRect() const noexcept
```

关闭按钮矩形。

#### `TeachingTip::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `TeachingTip::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `TeachingTip::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `TeachingTip::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

函数 `HitTest`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `TeachingTip::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `TeachingTip::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

函数 `OnKeyPressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `TeachingTip::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

函数 `ApplyThemeSurface`：按参数完成对应操作。

- 参数 `surface`：输入参数 `surface`。
- 参数 `border`：输入参数 `border`。
- 参数 `arg3`：输入参数 `const Drawing::Color&`。
- 返回：操作结果。
#### `InfoBadge`（类型）

```cpp
class InfoBadge final : public UiElement {
```

信息徽标：在图标或入口旁显示未读数。`Value` 为负时显示为圆点， 超过 `MaxDisplayValue` 时显示 `99+` 形式。

#### `InfoBadge::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `InfoBadge::Value`（字段）

```cpp
Int32 Value = -1
```

数值；负数表示无数字的圆点。

#### `InfoBadge::FromArgb`（方法）

```cpp
Drawing::Color BadgeColor = Drawing::Color::FromArgb(0xFFE81123u)
```

徽标底色。

#### `InfoBadge::TextColor`（字段）

```cpp
Drawing::Color TextColor = Drawing::Color::White
```

数字颜色。

#### `InfoBadge::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `InfoBadge::DotSize`（字段）

```cpp
Int32 DotSize = 8
```

圆点直径，也是徽标高度。

#### `InfoBadge::MaxDisplayValue`（字段）

```cpp
Int32 MaxDisplayValue = 99
```

数字显示上限；超过时显示 “上限+”。

#### `InfoBadge::InfoBadge`（方法）

```cpp
InfoBadge()
```

构造：默认显示圆点（Value = -1）。

#### `InfoBadge::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录最终矩形（无子元素）。

- 参数 `rect`：最终矩形。
#### `InfoBadge::SetValue`（方法）

```cpp
void SetValue(Int32 value)
```

设置数值并使布局失效。

- 参数 `value`：新数值；负数表示圆点。
#### `InfoBadge::DisplayText`（方法）

```cpp
String DisplayText() const
```

当前显示文本（圆点模式为空串）。

- 返回：显示文本。
#### `InfoBadge::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：圆点为正方形，数字徽标按文本宽度加内边距。

- 参数 `available`：可用空间（忽略）。
- 返回：期望尺寸。
#### `InfoBadge::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：圆角底色 + 居中数字。

- 参数 `context`：渲染上下文。
#### `NumberBox`（类型）

```cpp
class NumberBox final : public UiElement {
```

数字输入框：值钳制在 [Minimum, Maximum]，支持步进按钮、方向键、 PageUp/PageDown、Home/End、鼠标滚轮与可选环绕。

#### `NumberBox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `NumberBox::Value`（字段）

```cpp
Float64 Value = 0.0
```

当前值（始终位于区间内）。

#### `NumberBox::Minimum`（字段）

```cpp
Float64 Minimum = 0.0
```

允许的最小值。

#### `NumberBox::Maximum`（字段）

```cpp
Float64 Maximum = 100.0
```

允许的最大值。

#### `NumberBox::Step`（字段）

```cpp
Float64 Step = 1.0
```

单步增量（方向键/按钮）。

#### `NumberBox::DecimalPlaces`（字段）

```cpp
Int32 DecimalPlaces
```

小数位数（0..9）。

#### `NumberBox::Suffix`（字段）

```cpp
String Suffix
```

数值后缀，例如 “ kg”“%”。

#### `NumberBox::IsWrap`（字段）

```cpp
bool IsWrap = true
```

越界步进时是否环绕。

#### `NumberBox::ButtonsVisible`（字段）

```cpp
bool ButtonsVisible = true
```

是否显示右侧上下按钮。

#### `NumberBox::Foreground`（字段）

```cpp
Drawing::Color Foreground = Drawing::Color::Black
```

文字颜色。

#### `NumberBox::FromArgb`（方法）

```cpp
Drawing::Color ArrowColor = Drawing::Color::FromArgb(0xFF404040u)
```

按钮箭头颜色。

#### `NumberBox::FromArgb`（方法）

```cpp
Drawing::Color ButtonHoverBackground = Drawing::Color::FromArgb(0x22000000u)
```

按钮悬停底色。

#### `NumberBox::ButtonWidth`（字段）

```cpp
Int32 ButtonWidth = 18
```

按钮列宽。

#### `NumberBox::NumberBox`（方法）

```cpp
NumberBox()
```

构造：区间 [0,100]、步长 1、整数显示。

#### `NumberBox::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘调值。

- 返回：恒为 true。
#### `NumberBox::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录最终矩形（无子元素）。

- 参数 `rect`：最终矩形。
#### `NumberBox::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色同时作用于文字与箭头。

- 参数 `color`：前景色。
#### `NumberBox::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：底色。
- 参数 `border`：边框色。
- 参数 `hover`：悬停底色（用于按钮区）。
#### `NumberBox::SetValue`（方法）

```cpp
bool SetValue(Float64 value)
```

把外部值钳制到区间并写入。

- 参数 `value`：新值。
- 返回：数值发生变化返回 true。
#### `NumberBox::StepBy`（方法）

```cpp
bool StepBy(Int32 count)
```

按步长调整数值（可选环绕）。

- 参数 `count`：步数，可为负。
- 返回：数值发生变化返回 true。
#### `NumberBox::FormatText`（方法）

```cpp
String FormatText() const
```

当前显示文本：固定小数位 + 后缀。

- 返回：显示文本。
#### `NumberBox::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容区（去掉按钮列与内边距）。

- 返回：文本区域。
#### `NumberBox::UpButtonRect`（方法）

```cpp
UiRect UpButtonRect() const noexcept
```

加号按钮矩形（右列上半）。

- 返回：按钮矩形。
#### `NumberBox::DownButtonRect`（方法）

```cpp
UiRect DownButtonRect() const noexcept
```

减号按钮矩形（右列下半）。

- 返回：按钮矩形。
#### `NumberBox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：最宽文本 + 按钮列 + 内边距。

- 参数 `available`：可用空间（忽略）。
- 返回：期望尺寸。
#### `NumberBox::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：底色、文本、分隔线与上下箭头。

- 参数 `context`：渲染上下文。
#### `NumberBox::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：命中上下按钮时步进。

- 参数 `args`：鼠标事件参数。
- 返回：命中按钮返回 true。
#### `NumberBox::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下键单步、PageUp/PageDown 十步、Home/End 到端点。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `NumberBox::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：向上加一步、向下减一步。

- 参数 `args`：滚轮事件参数。
- 返回：已处理返回 true。
#### `TabView`（类型）

```cpp
class TabView final : public UiElement {
```

标签视图：可关闭标签条 + 内容区（内容由调用方在同一区域自绘）。 支持点击选中、关闭按钮、加号按钮与键盘左右/Home/End/Delete 操作。

#### `TabView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `TabView::Items`（字段）

```cpp
Collections::List<String> Items
```

标签文本（按顺序排列）。

#### `TabView::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前选中标签下标；空列表为 -1。

#### `TabView::IsClosable`（字段）

```cpp
bool IsClosable = true
```

是否显示每个标签的关闭按钮。

#### `TabView::IsAddable`（字段）

```cpp
bool IsAddable = true
```

是否显示末尾的加号按钮。

#### `TabView::TabHeight`（字段）

```cpp
Int32 TabHeight = 28
```

标签条高度。

#### `TabView::TabMinWidth`（字段）

```cpp
Int32 TabMinWidth = 80
```

单个标签最小宽度。

#### `TabView::TabMaxWidth`（字段）

```cpp
Int32 TabMaxWidth = 180
```

单个标签最大宽度。

#### `TabView::AddButtonWidth`（字段）

```cpp
Int32 AddButtonWidth = 28
```

加号按钮宽度。

#### `TabView::ContentMinimumHeight`（字段）

```cpp
Int32 ContentMinimumHeight = 80
```

内容区最小高度（仅影响测量）。

#### `TabView::FromArgb`（方法）

```cpp
Drawing::Color TabBackground = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

普通标签背景。

#### `TabView::SelectedTabBackground`（字段）

```cpp
Drawing::Color SelectedTabBackground = Drawing::Color::White
```

选中标签背景。

#### `TabView::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF606060u)
```

普通标签文字色。

#### `TabView::SelectedForeground`（字段）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::Black
```

选中标签文字色。

#### `TabView::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

标签条底边与分隔线颜色。

#### `TabView::void`（方法）

```cpp
DelegateList<void(TabView&, Int32)> SelectedIndexChanged
```

选中标签变化。

#### `TabView::void`（方法）

```cpp
DelegateList<void(TabView&, Int32)> TabClosed
```

标签被关闭（参数为关闭前下标）。

#### `TabView::void`（方法）

```cpp
DelegateList<void(TabView&)> AddRequested
```

点击加号。

#### `TabView::TabView`（方法）

```cpp
TabView()
```

构造：白底、圆角 6、浅灰标签条。

#### `TabView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与左右键切换。

- 返回：恒为 true。
#### `TabView::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色同时作用于普通/选中标签文字。

- 参数 `color`：前景色。
#### `TabView::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：内容区底色。
- 参数 `border`：边框与分隔线色。
- 参数 `hover`：标签条底色。
#### `TabView::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中下标钳制到合法范围（空列表为 -1）。

#### `TabView::SelectTab`（方法）

```cpp
bool SelectTab(Int32 index)
```

选中指定标签。

- 参数 `index`：标签下标。
- 返回：选中发生变化返回 true。
#### `TabView::AddTab`（方法）

```cpp
Int32 AddTab(String title)
```

追加标签并返回其下标（空列表时自动选中）。

- 参数 `title`：标签文本。
- 返回：新标签下标。
#### `TabView::CloseTab`（方法）

```cpp
bool CloseTab(Int32 index)
```

关闭指定标签并调整选中项。

- 参数 `index`：标签下标。
- 返回：关闭成功返回 true。
#### `TabView::TabWidth`（方法）

```cpp
Int32 TabWidth(Int32 index) const
```

单标签宽度：文字 + 内边距（可含关闭按钮），钳制到上下限。

- 参数 `index`：标签下标。
- 返回：像素宽度。
#### `TabView::TabRect`（方法）

```cpp
UiRect TabRect(Int32 index) const noexcept
```

标签矩形（表面坐标）。

- 参数 `index`：标签下标。
- 返回：标签矩形；越界为空。
#### `TabView::CloseButtonRect`（方法）

```cpp
UiRect CloseButtonRect(Int32 index) const noexcept
```

关闭按钮矩形（标签右侧的方形区域）。

- 参数 `index`：标签下标。
- 返回：按钮矩形；不可关闭或越界时为空。
#### `TabView::AddButtonRect`（方法）

```cpp
UiRect AddButtonRect() const noexcept
```

加号按钮矩形。

- 返回：按钮矩形；不可添加时为空。
#### `TabView::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容区矩形（标签条下方）。

- 返回：内容区。
#### `TabView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：标签总宽 + 加号；高度为标签条 + 内容最小高度。

- 参数 `available`：可用空间（忽略）。
- 返回：期望尺寸。
#### `TabView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录最终矩形（内容由调用方绘制）。

- 参数 `rect`：最终矩形。
#### `TabView::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：内容区、标签条、关闭叉与加号。

- 参数 `context`：渲染上下文。
#### `TabView::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：关闭按钮 → 关闭；标签 → 选中；加号 → 请求新增。

- 参数 `args`：鼠标事件参数。
- 返回：命中标签条返回 true。
#### `TabView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/Home/End 切换、Delete 关闭当前、Insert 请求新增。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `CommandBarItem`（类型）

```cpp
struct CommandBarItem final {
```

命令栏条目：标签 + 是否可用。

#### `CommandBarItem::Label`（字段）

```cpp
String Label
```

显示文本。

#### `CommandBarItem::IsEnabled`（字段）

```cpp
bool IsEnabled = true
```

是否可用；禁用项被点击时不会触发回调。

#### `CommandBar`（类型）

```cpp
class CommandBar final : public UiElement {
```

命令栏：一排主要命令 + 右侧溢出按钮，溢出项通过下拉菜单呈现。 支持鼠标点击、左右键切换焦点、Enter/Space 执行、Esc 关闭菜单。

#### `CommandBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `CommandBar::PrimaryItems`（字段）

```cpp
Collections::List<CommandBarItem> PrimaryItems
```

主要命令（直接显示在栏上）。

#### `CommandBar::SecondaryItems`（字段）

```cpp
Collections::List<CommandBarItem> SecondaryItems
```

溢出命令（显示在下拉菜单中）。

#### `CommandBar::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 32
```

条目高度，也是命令栏高度。

#### `CommandBar::ItemPadding`（字段）

```cpp
Int32 ItemPadding = 12
```

主要条目的左右内边距。

#### `CommandBar::OverflowWidth`（字段）

```cpp
Int32 OverflowWidth = 32
```

溢出按钮宽度。

#### `CommandBar::IsOverflowOpen`（字段）

```cpp
bool IsOverflowOpen = false
```

溢出菜单是否展开。

#### `CommandBar::FocusIndex`（字段）

```cpp
Int32 FocusIndex
```

键盘焦点下标：0..PrimaryItems.Count()，最后一个为溢出按钮。

#### `CommandBar::MenuIndex`（字段）

```cpp
Int32 MenuIndex = -1
```

溢出菜单中的高亮项（-1 表示无）。

#### `CommandBar::FromArgb`（方法）

```cpp
Drawing::Color BarBackground = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

命令栏底色。

#### `CommandBar::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

前景色。

#### `CommandBar::FromArgb`（方法）

```cpp
Drawing::Color DisabledForeground = Drawing::Color::FromArgb(0xFFA0A0A0u)
```

禁用项前景色。

#### `CommandBar::FromArgb`（方法）

```cpp
Drawing::Color HoverBackground = Drawing::Color::FromArgb(0x22000000u)
```

悬停底色。

#### `CommandBar::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

边框与菜单分隔线颜色。

#### `CommandBar::MenuBackground`（字段）

```cpp
Drawing::Color MenuBackground = Drawing::Color::White
```

菜单底色。

#### `CommandBar::MenuMinWidth`（字段）

```cpp
Int32 MenuMinWidth = 140
```

菜单项最小宽度。

#### `CommandBar::void`（方法）

```cpp
DelegateList<void(CommandBar&, const CommandBarItem&, Int32)> ItemInvoked
```

条目被执行（参数为条目与全局下标：主要项 0..N-1，溢出项 N+i）。

#### `CommandBar::CommandBar`（方法）

```cpp
CommandBar()
```

构造：浅灰栏底、圆角 4。

#### `CommandBar::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航与键盘执行。

- 返回：恒为 true。
#### `CommandBar::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：前景色。
#### `CommandBar::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：底色。
- 参数 `border`：边框色。
- 参数 `hover`：悬停底色。
#### `CommandBar::PrimaryWidth`（方法）

```cpp
Int32 PrimaryWidth(Int32 index) const
```

主要条目宽度（文本 + 内边距）。

- 参数 `index`：主要条目下标。
- 返回：像素宽度。
#### `CommandBar::PrimaryRect`（方法）

```cpp
UiRect PrimaryRect(Int32 index) const noexcept
```

主要条目矩形。

- 参数 `index`：主要条目下标。
- 返回：条目矩形；越界为空。
#### `CommandBar::OverflowRect`（方法）

```cpp
UiRect OverflowRect() const noexcept
```

溢出按钮矩形（栏右端）。

- 返回：按钮矩形。
#### `CommandBar::MenuRect`（方法）

```cpp
UiRect MenuRect() const noexcept
```

溢出菜单矩形。

- 返回：菜单矩形；无溢出项时高度为 0。
#### `CommandBar::MenuItemRect`（方法）

```cpp
UiRect MenuItemRect(Int32 index) const noexcept
```

溢出菜单项矩形。

- 参数 `index`：菜单项下标。
- 返回：条目矩形；越界为空。
#### `CommandBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：主要条目总宽 + 溢出按钮，高度为条目高度。

- 参数 `available`：可用空间（忽略）。
- 返回：期望尺寸。
#### `CommandBar::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录最终矩形（菜单自绘为浮层）。

- 参数 `rect`：最终矩形。
#### `CommandBar::Invoke`（方法）

```cpp
bool Invoke(Int32 index)
```

执行指定全局下标的命令（禁用项返回 false）。

- 参数 `index`：0..主要项数-1 为主要项，其后为溢出项。
- 返回：命令被执行返回 true。
#### `CommandBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：栏底、主要条目、溢出按钮与可选的菜单。

- 参数 `context`：渲染上下文。
#### `CommandBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下：菜单项/溢出按钮/主要条目。

- 参数 `args`：鼠标事件参数。
- 返回：命中命令栏返回 true。
#### `CommandBar::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右切换焦点、Enter/Space 执行、上下选择菜单、Esc 关闭。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `SelectorBar`（类型）

```cpp
class SelectorBar final : public UiElement {
```

选择条：等宽分段选择器，选中项带圆角高亮与底部指示条。 支持鼠标点击、左右方向键、Home/End 与 Enter/Space。

#### `SelectorBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SelectorBar::Items`（字段）

```cpp
Collections::List<String> Items
```

分段文本（按顺序排列）。

#### `SelectorBar::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前选中下标（空列表为 -1）。

#### `SelectorBar::BarHeight`（字段）

```cpp
Int32 BarHeight = 32
```

选择条高度。

#### `SelectorBar::MinItemWidth`（字段）

```cpp
Int32 MinItemWidth = 72
```

单个分段的最小宽度（用于测量）。

#### `SelectorBar::CornerRadius`（字段）

```cpp
Int32 CornerRadius = 4
```

高亮块圆角。

#### `SelectorBar::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

底色。

#### `SelectorBar::SelectedBackground`（字段）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::White
```

选中分段底色。

#### `SelectorBar::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF606060u)
```

普通分段文字色。

#### `SelectorBar::SelectedForeground`（字段）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::Black
```

选中分段文字色。

#### `SelectorBar::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

选中项底部指示条颜色。

#### `SelectorBar::void`（方法）

```cpp
DelegateList<void(SelectorBar&, Int32)> SelectedIndexChanged
```

选中项变化（参数为新下标）。

#### `SelectorBar::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `SelectorBar::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中下标钳制到合法范围（空列表为 -1）。

#### `SelectorBar::Select`（方法）

```cpp
bool Select(Int32 index)
```

选中指定分段。

- 参数 `index`：分段下标；越界时钳制到首尾。
- 返回：选中发生变化返回 true。
#### `SelectorBar::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

单个分段矩形（等分宽度，最后一个吸收余数）。

- 参数 `index`：分段下标。
- 返回：分段矩形；越界返回空矩形。
#### `SelectorBar::IndicatorRect`（方法）

```cpp
UiRect IndicatorRect() const noexcept
```

选中项底部指示条矩形。

- 返回：指示条矩形；无选中项时为空矩形。
#### `SelectorBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按分段数与最小宽度得到期望宽度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `SelectorBar::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形并钳制选中项。

- 参数 `rect`：最终矩形。
#### `SelectorBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：底色、选中高亮、文字与指示条。

- 参数 `context`：渲染上下文。
#### `SelectorBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：命中分段即选中。

- 参数 `args`：鼠标事件参数。
- 返回：命中分段返回 true。
#### `SelectorBar::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右切换、Home/End 到端点。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `SelectorBar::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色同时作用于普通/选中文字。

- 参数 `color`：前景色。
#### `SelectorBar::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色：底色、选中块与边框。

- 参数 `surface`：底色。
- 参数 `border`：边框/指示条色。
- 参数 `hover`：选中块底色。
#### `RadioButtons`（类型）

```cpp
class RadioButtons final : public UiElement {
```

单选按钮组：垂直排列的选项列表，同一时刻最多一个选中。 支持鼠标点击、上下方向键、Home/End 与 Space。

#### `RadioButtons::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RadioButtons::Items`（字段）

```cpp
Collections::List<String> Items
```

选项文本（按顺序排列）。

#### `RadioButtons::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 未选中）。

#### `RadioButtons::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 28
```

单行高度。

#### `RadioButtons::Spacing`（字段）

```cpp
Int32 Spacing = 4
```

行间距。

#### `RadioButtons::IndicatorSize`（字段）

```cpp
Int32 IndicatorSize = 14
```

圆形指示器直径。

#### `RadioButtons::TextGap`（字段）

```cpp
Int32 TextGap = 8
```

文字与指示器之间的间距。

#### `RadioButtons::Background`（字段）

```cpp
Drawing::Color Background = Drawing::Color::White
```

底色（未选中圆环内部用它填充）。

#### `RadioButtons::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF303030u)
```

普通文字色。

#### `RadioButtons::FromArgb`（方法）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::FromArgb(0xFF0067C0u)
```

选中文字色。

#### `RadioButtons::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

圆环与选中圆点颜色。

#### `RadioButtons::FromArgb`（方法）

```cpp
Drawing::Color UnselectedIndicatorColor = Drawing::Color::FromArgb(0xFF8A8A8Au)
```

未选中圆环颜色。

#### `RadioButtons::void`（方法）

```cpp
DelegateList<void(RadioButtons&, Int32)> SelectionChanged
```

选中项变化（参数为新下标，-1 表示清空）。

#### `RadioButtons::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `RadioButtons::Select`（方法）

```cpp
bool Select(Int32 index)
```

选中指定选项。

- 参数 `index`：选项下标；-1 表示清空选择。
- 返回：选中发生变化返回 true。
#### `RadioButtons::AddItem`（方法）

```cpp
Int32 AddItem(String label)
```

追加一个选项并返回其下标。

- 参数 `label`：选项文本。
- 返回：新选项下标。
#### `RadioButtons::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

选项矩形（含指示器与文字区域）。

- 参数 `index`：选项下标。
- 返回：选项矩形；越界返回空矩形。
#### `RadioButtons::IndicatorRect`（方法）

```cpp
UiRect IndicatorRect(Int32 index) const noexcept
```

圆形指示器矩形。

- 参数 `index`：选项下标。
- 返回：指示器矩形；越界返回空矩形。
#### `RadioButtons::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按选项数与行高计算期望高度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `RadioButtons::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形。

- 参数 `rect`：最终矩形。
#### `RadioButtons::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：圆环、选中圆点与文字。

- 参数 `context`：渲染上下文。
#### `RadioButtons::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：命中选项即选中。

- 参数 `args`：鼠标事件参数。
- 返回：命中选项返回 true。
#### `RadioButtons::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下切换、Home/End 到端点、Space 选中当前项。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `RadioButtons::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：文字与选中指示器颜色。
#### `RadioButtons::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：圆环内部底色。
- 参数 `border`：未选中圆环颜色。
- 参数 `hover`：选中文字颜色。
#### `AnnotatedScrollBar`（类型）

```cpp
class AnnotatedScrollBar final : public UiElement {
```

带注释的垂直滚动条：轨道、滑块与若干注释刻度（例如搜索结果或错误位置）。 支持点击轨道跳转、滚轮、上下方向键、PageUp/PageDown 与 Home/End。

#### `AnnotatedScrollBar::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `AnnotatedScrollBar::Minimum`（字段）

```cpp
Int32 Minimum
```

最小值。

#### `AnnotatedScrollBar::Maximum`（字段）

```cpp
Int32 Maximum = 100
```

最大值（小于 Minimum 时按交换后的区间处理）。

#### `AnnotatedScrollBar::Value`（字段）

```cpp
Int32 Value
```

当前值。

#### `AnnotatedScrollBar::SmallChange`（字段）

```cpp
Int32 SmallChange = 1
```

键盘/滚轮的小步长。

#### `AnnotatedScrollBar::LargeChange`（字段）

```cpp
Int32 LargeChange = 10
```

PageUp/PageDown 的大步长。

#### `AnnotatedScrollBar::TrackWidth`（字段）

```cpp
Int32 TrackWidth = 12
```

轨道宽度。

#### `AnnotatedScrollBar::ThumbHeight`（字段）

```cpp
Int32 ThumbHeight = 24
```

滑块高度。

#### `AnnotatedScrollBar::AnnotationWidth`（字段）

```cpp
Int32 AnnotationWidth = 4
```

注释刻度宽度。

#### `AnnotatedScrollBar::FromArgb`（方法）

```cpp
Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFFE5E5E5u)
```

轨道底色。

#### `AnnotatedScrollBar::FromArgb`（方法）

```cpp
Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF8A8A8Au)
```

滑块颜色。

#### `AnnotatedScrollBar::FromArgb`（方法）

```cpp
Drawing::Color AnnotationColor = Drawing::Color::FromArgb(0xFFE81123u)
```

注释刻度颜色。

#### `AnnotatedScrollBar::Annotations`（字段）

```cpp
Collections::List<Int32> Annotations
```

注释值列表（应位于 [Minimum, Maximum] 内）。

#### `AnnotatedScrollBar::void`（方法）

```cpp
DelegateList<void(AnnotatedScrollBar&, Int32)> ValueChanged
```

值变化（参数为新值）。

#### `AnnotatedScrollBar::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `AnnotatedScrollBar::AddAnnotation`（方法）

```cpp
void AddAnnotation(Int32 value)
```

添加注释值并刷新。

- 参数 `value`：注释对应的值。
#### `AnnotatedScrollBar::SetValue`（方法）

```cpp
bool SetValue(Int32 value)
```

设置当前值（自动钳制到区间）。

- 参数 `value`：目标值。
- 返回：值发生变化返回 true。
#### `AnnotatedScrollBar::StepBy`（方法）

```cpp
bool StepBy(Int32 delta)
```

按步长调整当前值。

- 参数 `delta`：增量（可正可负）。
- 返回：值发生变化返回 true。
#### `AnnotatedScrollBar::TrackRect`（方法）

```cpp
UiRect TrackRect() const noexcept
```

轨道矩形（在最终矩形中水平居中）。

- 返回：轨道矩形。
#### `AnnotatedScrollBar::ValueToY`（方法）

```cpp
Int32 ValueToY(Int32 value) const noexcept
```

值到轨道像素的映射（0 在顶部）。

- 参数 `value`：输入值。
- 返回：轨道内的 Y 坐标。
#### `AnnotatedScrollBar::ThumbRect`（方法）

```cpp
UiRect ThumbRect() const noexcept
```

滑块矩形。

- 返回：滑块矩形。
#### `AnnotatedScrollBar::AnnotationRect`（方法）

```cpp
UiRect AnnotationRect(Int32 index) const noexcept
```

第 index 个注释的刻度矩形。

- 参数 `index`：注释下标。
- 返回：刻度矩形；越界返回空矩形。
#### `AnnotatedScrollBar::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：固定轨道宽度，高度取可用高度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `AnnotatedScrollBar::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形并钳制当前值。

- 参数 `rect`：最终矩形。
#### `AnnotatedScrollBar::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：轨道、注释刻度与滑块。

- 参数 `context`：渲染上下文。
#### `AnnotatedScrollBar::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：按点击位置换算值（点击滑块时保持不变）。

- 参数 `args`：鼠标事件参数。
- 返回：命中轨道返回 true。
#### `AnnotatedScrollBar::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下小步、PageUp/PageDown 大步、Home/End 到端点。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `AnnotatedScrollBar::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：向上增大、向下减小。

- 参数 `args`：滚轮事件参数。
- 返回：值发生变化返回 true。
#### `AnnotatedScrollBar::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色：作用于滑块。

- 参数 `color`：滑块颜色。
#### `AnnotatedScrollBar::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色：轨道与注释。

- 参数 `surface`：轨道颜色。
- 参数 `border`：滑轨边框色（未使用）。
- 参数 `hover`：悬停色（未使用）。
#### `SelectableTextBlock`（类型）

```cpp
class SelectableTextBlock final : public UiElement {
```

只读文本块；支持鼠标拖选、键盘复制与选区高亮。

#### `SelectableTextBlock::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SelectableTextBlock::Text`（字段）

```cpp
String Text
```

文本内容。

#### `SelectableTextBlock::SelectionStart`（字段）

```cpp
SizeType SelectionStart
```

选区起点（字符下标，含）。

#### `SelectableTextBlock::SelectionLength`（字段）

```cpp
SizeType SelectionLength
```

选区长度（字符数）。

#### `SelectableTextBlock::FromArgb`（方法）

```cpp
Drawing::Color SelectionBackground = Drawing::Color::FromArgb(0x50007ACCu)
```

选区底色。

#### `SelectableTextBlock::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

文本色。

#### `SelectableTextBlock::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字号缩放。

#### `SelectableTextBlock::void`（方法）

```cpp
DelegateList<void(SelectableTextBlock&, const String&)> CopyRequested
```

请求复制选中文本（参数为文本）。

#### `SelectableTextBlock::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦（Ctrl+C 复制）。

#### `SelectableTextBlock::SelectedText`（方法）

```cpp
String SelectedText() const noexcept
```

当前选中的文本。

#### `SelectableTextBlock::ClearSelection`（方法）

```cpp
void ClearSelection() noexcept
```

清空选区。

#### `SelectableTextBlock::SelectAll`（方法）

```cpp
void SelectAll() noexcept
```

全选。

#### `SelectableTextBlock::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

期望尺寸为文本度量（受可用宽度限制）。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `SelectableTextBlock::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

保存最终矩形。

- 参数 `rect`：最终矩形。
#### `SelectableTextBlock::CharOffsetX`（方法）

```cpp
Int32 CharOffsetX(SizeType index) const noexcept
```

字符下标对应的像素 X。

- 参数 `index`：字符下标。
- 返回：相对控件左边的像素 X。
#### `SelectableTextBlock::IndexAtX`（方法）

```cpp
SizeType IndexAtX(Int32 x) const noexcept
```

像素 X 对应的字符下标。

- 参数 `x`：相对控件左边的像素 X。
- 返回：字符下标。
#### `SelectableTextBlock::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染文本与选区。

- 参数 `context`：渲染上下文。
#### `SelectableTextBlock::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

按下时设定选区锚点。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `SelectableTextBlock::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

拖动时更新选区。

- 参数 `args`：鼠标移动参数。
- 返回：已处理返回 true。
#### `SelectableTextBlock::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

释放左键结束拖选。

- 参数 `args`：鼠标事件参数。
- 返回：处理过选区返回 true。
#### `SelectableTextBlock::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

Ctrl+C 复制选区、Escape 清空选区。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ContentDialog`（类型）

```cpp
class ContentDialog final : public UiElement {
```

模态内容对话框：遮罩 + 标题 + 内容 + 三个标准按钮。

#### `ContentDialog::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ContentDialog::DialogResult`（类型）

```cpp
enum class DialogResult : UInt8 {
```

对话框关闭方式。

#### `ContentDialog::None`（枚举值）

```cpp
None
```

尚未关闭。

#### `ContentDialog::Primary`（枚举值）

```cpp
Primary
```

主按钮。

#### `ContentDialog::Secondary`（枚举值）

```cpp
Secondary
```

次按钮。

#### `ContentDialog::Close`（枚举值）

```cpp
Close
```

关闭按钮/Escape。

#### `ContentDialog::Title`（字段）

```cpp
String Title
```

标题。

#### `ContentDialog::String`（方法）

```cpp
String PrimaryButtonText = String("确定")
```

主按钮文本（空 = 不显示）。

#### `ContentDialog::String`（方法）

```cpp
String SecondaryButtonText = String("取消")
```

次按钮文本（空 = 不显示）。

#### `ContentDialog::CloseButtonText`（字段）

```cpp
String CloseButtonText
```

关闭按钮文本（空 = 不显示）。

#### `ContentDialog::IsOpen`（字段）

```cpp
bool IsOpen = false
```

是否显示。

#### `ContentDialog::DialogWidth`（字段）

```cpp
Int32 DialogWidth = 400
```

对话框宽度（0 = 400）。

#### `ContentDialog::MinDialogHeight`（字段）

```cpp
Int32 MinDialogHeight = 140
```

最小高度。

#### `ContentDialog::ButtonHeight`（字段）

```cpp
Int32 ButtonHeight = 32
```

按钮高度。

#### `ContentDialog::FromArgb`（方法）

```cpp
Drawing::Color DimBrush = Drawing::Color::FromArgb(0x99000000u)
```

遮罩颜色。

#### `ContentDialog::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF252526u)
```

面板底色。

#### `ContentDialog::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFF3F3F46u)
```

面板边框色。

#### `ContentDialog::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

文本色。

#### `ContentDialog::FromArgb`（方法）

```cpp
Drawing::Color PrimaryButtonBackground = Drawing::Color::FromArgb(0xFF0078D4u)
```

主按钮底色。

#### `ContentDialog::Result`（字段）

```cpp
DialogResult Result = DialogResult::None
```

最近一次结果。

#### `ContentDialog::void`（方法）

```cpp
DelegateList<void(ContentDialog&, DialogResult)> Closed
```

关闭通知（参数为结果）。

#### `ContentDialog::void`（方法）

```cpp
DelegateList<void(ContentDialog&)> PrimaryButtonClick
```

主按钮点击。

#### `ContentDialog::void`（方法）

```cpp
DelegateList<void(ContentDialog&)> SecondaryButtonClick
```

次按钮点击。

#### `ContentDialog::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `ContentDialog::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容元素（接管所有权）。

- 参数 `content`：内容。
#### `ContentDialog::Content`（方法）

```cpp
UiElement* Content() const noexcept
```

内容元素。

#### `ContentDialog::Show`（方法）

```cpp
void Show()
```

显示对话框。

#### `ContentDialog::Hide`（方法）

```cpp
void Hide(DialogResult result)
```

按结果关闭。

- 参数 `result`：关闭方式。
#### `ContentDialog::PanelRect`（方法）

```cpp
UiRect PanelRect() const noexcept
```

对话框面板矩形。

#### `ContentDialog::ButtonRect`（方法）

```cpp
UiRect ButtonRect(Int32 index) const noexcept
```

可见按钮矩形（按下标 0..ButtonCount()-1 的排列顺序）。

- 参数 `index`：可见按钮下标（非主/次/关闭的语义下标）。
- 返回：矩形；越界或没有按钮时宽高为 0。
#### `ContentDialog::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

对话框铺满表面。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ContentDialog::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列内容与按钮区域。

- 参数 `rect`：最终矩形。
#### `ContentDialog::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染遮罩、面板、标题、内容与按钮。

- 参数 `context`：渲染上下文。
#### `ContentDialog::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

打开时吞掉整个表面的命中（模态）。

- 参数 `point`：表面坐标。
- 返回：命中元素。
#### `ContentDialog::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

点击按钮关闭或吞掉面板外点击。

- 参数 `args`：鼠标事件参数。
- 返回：始终消费事件。
#### `ContentDialog::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

Enter 主按钮、Escape 关闭、Tab 切换焦点按钮。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ContentDialog::Activate`（方法）

```cpp
void Activate(Int32 index)
```

触发指定语义按钮；该按钮隐藏时回退到首个可见按钮。

- 参数 `index`：语义下标（0=主、1=次、2=关闭）。
## ASL/Gui/GuiWinUIFlip.h

#### `FlipView`（类型）

```cpp
class FlipView final : public UiElement {
```

轮播视图：显示当前项文本，左右导航按钮与底部圆点可切页。 支持循环、鼠标点击、左右方向键、Home/End 与滚轮。

#### `FlipView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `FlipView::Items`（字段）

```cpp
Collections::List<String> Items
```

每页的标题文本（按顺序排列）。

#### `FlipView::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前页下标（空列表为 -1）。

#### `FlipView::IsLooping`（字段）

```cpp
bool IsLooping = true
```

是否首尾循环。

#### `FlipView::ShowNavigation`（字段）

```cpp
bool ShowNavigation = true
```

是否显示左右导航按钮。

#### `FlipView::NavigationWidth`（字段）

```cpp
Int32 NavigationWidth = 32
```

导航按钮宽度。

#### `FlipView::DotSize`（字段）

```cpp
Int32 DotSize = 6
```

圆点直径。

#### `FlipView::DotSpacing`（字段）

```cpp
Int32 DotSpacing = 6
```

圆点间距。

#### `FlipView::ContentMinimumHeight`（字段）

```cpp
Int32 ContentMinimumHeight = 120
```

页面内容最小高度。

#### `FlipView::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFFFAFAFAu)
```

页面底色。

#### `FlipView::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

标题文字色。

#### `FlipView::FromArgb`（方法）

```cpp
Drawing::Color AccentColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

导航箭头与当前圆点颜色。

#### `FlipView::FromArgb`（方法）

```cpp
Drawing::Color DotColor = Drawing::Color::FromArgb(0xFFB0B0B0u)
```

未选中圆点颜色。

#### `FlipView::void`（方法）

```cpp
DelegateList<void(FlipView&, Int32)> SelectedIndexChanged
```

选中页变化（参数为新下标）。

#### `FlipView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `FlipView::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中下标钳制到合法范围（空列表为 -1）。

#### `FlipView::GoTo`（方法）

```cpp
bool GoTo(Int32 index)
```

切换到指定页。

- 参数 `index`：页下标；循环时越界环绕，否则钳制。
- 返回：选中发生变化返回 true。
#### `FlipView::Next`（方法）

```cpp
void Next()
```

下一页（循环或停在末页）。

#### `FlipView::Previous`（方法）

```cpp
void Previous()
```

上一页（循环或停在首页）。

#### `FlipView::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容区矩形（左右让出导航按钮）。

- 返回：内容区矩形。
#### `FlipView::PreviousButtonRect`（方法）

```cpp
UiRect PreviousButtonRect() const noexcept
```

上一页按钮矩形。

- 返回：按钮矩形；不显示导航时为空。
#### `FlipView::NextButtonRect`（方法）

```cpp
UiRect NextButtonRect() const noexcept
```

下一页按钮矩形。

- 返回：按钮矩形；不显示导航时为空。
#### `FlipView::DotRect`（方法）

```cpp
UiRect DotRect(Int32 index) const noexcept
```

第 index 个圆点矩形（底部居中排列）。

- 参数 `index`：圆点下标。
- 返回：圆点矩形；越界返回空矩形。
#### `FlipView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：未给尺寸时使用 320×200 的默认画布。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `FlipView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形并钳制选中页。

- 参数 `rect`：最终矩形。
#### `FlipView::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：底色、标题、导航箭头与圆点。

- 参数 `context`：渲染上下文。
#### `FlipView::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：导航按钮、圆点或内容区左右半区切页。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `FlipView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右切页、Home/End 到首尾、Space 下一页。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `FlipView::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：向上上一页、向下一页。

- 参数 `args`：滚轮事件参数。
- 返回：已处理返回 true。
#### `FlipView::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：标题文字颜色。
#### `FlipView::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：页面底色。
- 参数 `border`：未选中圆点颜色。
- 参数 `hover`：导航箭头/当前圆点颜色。
#### `ViewSwitcher`（类型）

```cpp
class ViewSwitcher final : public UiElement {
```

视图切换条：可选的返回按钮 + 等宽视图项；选中项带高亮与下划线。 支持鼠标点击、左右方向键、Home/End、Backspace 触发返回。

#### `ViewSwitcher::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ViewSwitcher::Items`（字段）

```cpp
Collections::List<String> Items
```

视图标题（按顺序排列）。

#### `ViewSwitcher::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex
```

当前视图下标（空列表为 -1）。

#### `ViewSwitcher::IsBackButtonVisible`（字段）

```cpp
bool IsBackButtonVisible = true
```

是否显示左侧返回按钮。

#### `ViewSwitcher::IsBackButtonEnabled`（字段）

```cpp
bool IsBackButtonEnabled = true
```

返回按钮是否可用。

#### `ViewSwitcher::BackButtonWidth`（字段）

```cpp
Int32 BackButtonWidth = 32
```

返回按钮宽度。

#### `ViewSwitcher::BarHeight`（字段）

```cpp
Int32 BarHeight = 36
```

选择条高度。

#### `ViewSwitcher::MinItemWidth`（字段）

```cpp
Int32 MinItemWidth = 96
```

单个视图项最小宽度。

#### `ViewSwitcher::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

底色。

#### `ViewSwitcher::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF606060u)
```

普通文字色。

#### `ViewSwitcher::SelectedForeground`（字段）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::Black
```

选中文字色。

#### `ViewSwitcher::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

选中项下划线颜色。

#### `ViewSwitcher::void`（方法）

```cpp
DelegateList<void(ViewSwitcher&, Int32)> SelectedIndexChanged
```

选中项变化（参数为新下标）。

#### `ViewSwitcher::void`（方法）

```cpp
DelegateList<void(ViewSwitcher&)> BackRequested
```

点击返回按钮或按 Backspace。

#### `ViewSwitcher::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `ViewSwitcher::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中下标钳制到合法范围（空列表为 -1）。

#### `ViewSwitcher::Select`（方法）

```cpp
bool Select(Int32 index)
```

切换视图。

- 参数 `index`：视图下标；越界时钳制。
- 返回：选中发生变化返回 true。
#### `ViewSwitcher::RequestBack`（方法）

```cpp
void RequestBack()
```

触发返回请求。

#### `ViewSwitcher::BackButtonRect`（方法）

```cpp
UiRect BackButtonRect() const noexcept
```

返回按钮矩形。

- 返回：按钮矩形；不可见时为空。
#### `ViewSwitcher::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

第 index 个视图项矩形（返回按钮右侧等宽排列）。

- 参数 `index`：视图下标。
- 返回：视图项矩形；越界返回空矩形。
#### `ViewSwitcher::IndicatorRect`（方法）

```cpp
UiRect IndicatorRect() const noexcept
```

选中项底部指示条矩形。

- 返回：指示条矩形；无选中项时为空。
#### `ViewSwitcher::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：返回按钮 + 视图项最小宽度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ViewSwitcher::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形并钳制选中项。

- 参数 `rect`：最终矩形。
#### `ViewSwitcher::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：底色、返回箭头、视图文字与选中下划线。

- 参数 `context`：渲染上下文。
#### `ViewSwitcher::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：返回按钮或视图项。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `ViewSwitcher::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右切换、Home/End、Backspace 返回。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ViewSwitcher::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：普通与选中文字颜色。
#### `ViewSwitcher::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：底色。
- 参数 `border`：下划线颜色。
- 参数 `hover`：选中文字颜色。
## ASL/Gui/GuiWinUILayout.h

#### `MasonryPanel`（类型）

```cpp
class MasonryPanel final : public Panel {
```

瀑布流面板：按最短列依次放置子元素，列高由子元素期望高度决定。 列数固定或按最小列宽自动计算。

#### `MasonryPanel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `MasonryPanel::Columns`（字段）

```cpp
Int32 Columns
```

固定列数；0 表示按 `MinColumnWidth` 自动计算。

#### `MasonryPanel::MinColumnWidth`（字段）

```cpp
Int32 MinColumnWidth = 160
```

自动列宽下限。

#### `MasonryPanel::ColumnSpacing`（字段）

```cpp
Int32 ColumnSpacing = 8
```

列间距。

#### `MasonryPanel::RowSpacing`（字段）

```cpp
Int32 RowSpacing = 8
```

行间距。

#### `MasonryPanel::EffectiveColumns`（方法）

```cpp
Int32 EffectiveColumns(Int32 width) const noexcept
```

按可用宽度计算实际列数（至少 1）。

- 参数 `width`：可用宽度。
- 返回：列数。
#### `MasonryPanel::ColumnWidth`（方法）

```cpp
Int32 ColumnWidth(Int32 width, Int32 index) const noexcept
```

第 index 列的宽度（余数分给最后一列）。

- 参数 `width`：可用宽度。
- 参数 `index`：列下标。
- 返回：列宽。
#### `MasonryPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：依次放入最短列，返回总高度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `MasonryPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：按最短列放置子元素。

- 参数 `rect`：最终矩形。
#### `VirtualizingStackPanel`（类型）

```cpp
class VirtualizingStackPanel final : public Panel {
```

固定行高的虚拟化纵向面板：只排列视口内的子元素，其余子元素收到空矩形。 支持滚轮与程序化滚动，适合长列表。

#### `VirtualizingStackPanel::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `VirtualizingStackPanel::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 28
```

每行高度。

#### `VirtualizingStackPanel::ScrollOffset`（字段）

```cpp
Int32 ScrollOffset
```

当前滚动偏移（像素）。

#### `VirtualizingStackPanel::WheelStep`（字段）

```cpp
Int32 WheelStep = 60
```

滚轮每 120 增量滚动的像素。

#### `VirtualizingStackPanel::ExtentHeight`（方法）

```cpp
Int32 ExtentHeight() const noexcept
```

内容总高度。

- 返回：子元素数 × 行高。
#### `VirtualizingStackPanel::MaxScroll`（方法）

```cpp
Int32 MaxScroll() const noexcept
```

最大滚动偏移。

- 返回：内容高度超视口的部分；无溢出为 0。
#### `VirtualizingStackPanel::FirstVisibleIndex`（方法）

```cpp
Int32 FirstVisibleIndex() const noexcept
```

当前视口内的首个子元素下标。

- 返回：首下标。
#### `VirtualizingStackPanel::SetScrollOffset`（方法）

```cpp
bool SetScrollOffset(Int32 offset)
```

设置滚动偏移（自动钳制）。

- 参数 `offset`：目标偏移。
- 返回：发生变化返回 true。
#### `VirtualizingStackPanel::ScrollToIndex`（方法）

```cpp
void ScrollToIndex(Int32 index)
```

滚动到指定子元素。

- 参数 `index`：子元素下标。
#### `VirtualizingStackPanel::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：只测量视口内的子元素。

- 参数 `available`：可用空间。
- 返回：视口尺寸。
#### `VirtualizingStackPanel::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：只排列视口内的子元素。

- 参数 `rect`：最终矩形。
#### `VirtualizingStackPanel::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮滚动。

- 参数 `args`：滚轮事件参数。
- 返回：偏移变化返回 true。
#### `VirtualizingStackPanel::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：上下键滚动一行、PageUp/PageDown 滚动一页、Home/End 到端点。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ItemsView`（类型）

```cpp
class ItemsView final : public Panel {
```

虚拟化网格视图：固定单元格大小，按列数排布，只渲染可视行。 支持选中、鼠标点击、方向键/Page/Home/End 与滚轮。

#### `ItemsView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ItemsView::ItemCount`（字段）

```cpp
Int32 ItemCount
```

条目总数。

#### `ItemsView::ItemWidth`（字段）

```cpp
Int32 ItemWidth = 120
```

单元格宽度。

#### `ItemsView::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 80
```

单元格高度。

#### `ItemsView::ColumnSpacing`（字段）

```cpp
Int32 ColumnSpacing = 8
```

列间距。

#### `ItemsView::RowSpacing`（字段）

```cpp
Int32 RowSpacing = 8
```

行间距。

#### `ItemsView::ScrollOffset`（字段）

```cpp
Int32 ScrollOffset
```

垂直滚动偏移。

#### `ItemsView::WheelStep`（字段）

```cpp
Int32 WheelStep = 60
```

滚轮每 120 增量滚动的像素。

#### `ItemsView::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 无）。

#### `ItemsView::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFF1E1E1Eu)
```

视图底色。

#### `ItemsView::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF094771u)
```

选中单元格底色。

#### `ItemsView::void`（方法）

```cpp
Delegate<void(RenderContext&, Int32, const UiRect&)> ItemTemplate
```

单元格绘制回调：context / 下标 / 单元格矩形。

#### `ItemsView::void`（方法）

```cpp
DelegateList<void(ItemsView&, Int32)> ItemInvoked
```

单元格点击（参数为下标）。

#### `ItemsView::void`（方法）

```cpp
DelegateList<void(ItemsView&, Int32)> SelectionChanged
```

选中变化（参数为下标）。

#### `ItemsView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `ItemsView::Columns`（方法）

```cpp
Int32 Columns() const noexcept
```

当前列数（至少 1）。

- 返回：列数。
#### `ItemsView::RowCount`（方法）

```cpp
Int32 RowCount() const noexcept
```

行数。

- 返回：行数。
#### `ItemsView::ContentHeight`（方法）

```cpp
Int32 ContentHeight() const noexcept
```

内容总高度。

- 返回：行数 × 行高与间距。
#### `ItemsView::MaxScroll`（方法）

```cpp
Int32 MaxScroll() const noexcept
```

最大滚动偏移。

- 返回：内容高度超视口的部分；无溢出为 0。
#### `ItemsView::SetScrollOffset`（方法）

```cpp
bool SetScrollOffset(Int32 offset)
```

设置滚动偏移（自动钳制）。

- 参数 `offset`：目标偏移。
- 返回：发生变化返回 true。
#### `ItemsView::ScrollToItem`（方法）

```cpp
void ScrollToItem(Int32 index)
```

滚动到指定条目。

- 参数 `index`：条目下标。
#### `ItemsView::SetSelectedIndex`（方法）

```cpp
bool SetSelectedIndex(Int32 index)
```

选中指定条目。

- 参数 `index`：条目下标；-1 表示清空选择。
- 返回：选中发生变化返回 true。
#### `ItemsView::ItemRect`（方法）

```cpp
UiRect ItemRect(Int32 index) const noexcept
```

条目矩形（含滚动偏移）。

- 参数 `index`：条目下标。
- 返回：单元格矩形；越界返回空矩形。
#### `ItemsView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：视口高度（内容高度不足时取内容高度）。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ItemsView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形并钳制滚动。

- 参数 `rect`：最终矩形。
#### `ItemsView::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：底色、选中单元格与可视条目。

- 参数 `context`：渲染上下文。
#### `ItemsView::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `ItemsView::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：选中并触发条目回调。

- 参数 `args`：鼠标事件参数。
- 返回：命中条目返回 true。
#### `ItemsView::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：改变垂直偏移。

- 参数 `args`：滚轮事件参数。
- 返回：偏移变化返回 true。
#### `ItemsView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：方向键按行列移动选中项，Page/Home/End 跳转。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
## ASL/Gui/GuiWinUIParallax.h

#### `ParallaxView`（类型）

```cpp
class ParallaxView final : public Panel {
```

视差容器：按滚动偏移比例平移内容，形成分层滚动效果。

- 说明：继承 Panel 以便直接承载内容子元素，并支持 XAML 子元素语法。
#### `ParallaxView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ParallaxView::ScrollOffset`（字段）

```cpp
Int32 ScrollOffset
```

当前滚动偏移（像素，>= 0）。

#### `ParallaxView::ParallaxFactor`（字段）

```cpp
Float32 ParallaxFactor = 0.35f
```

视差比例（0 = 不动，1 = 与滚动同步；构造钳制到 0..1）。

#### `ParallaxView::MaxOffset`（字段）

```cpp
Int32 MaxOffset = 160
```

最大视差位移（像素，限制内容被平移的距离）。

#### `ParallaxView::WheelStep`（字段）

```cpp
Int32 WheelStep = 40
```

滚轮每格调整的滚动偏移。

#### `ParallaxView::IsHorizontal`（字段）

```cpp
bool IsHorizontal = false
```

true = 水平视差（内容左右平移），false = 垂直视差。

#### `ParallaxView::void`（方法）

```cpp
DelegateList<void(ParallaxView&, Int32)> OffsetChanged
```

滚动偏移变化通知（参数为新的偏移）。

#### `ParallaxView::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容（替换已有子元素，所有权转移）。

- 参数 `content`：内容元素；nullptr 表示清空。
#### `ParallaxView::Content`（方法）

```cpp
UiElement* Content() noexcept
```

取内容元素。

- 返回：内容指针；无内容返回 nullptr。
#### `ParallaxView::ParallaxOffset`（方法）

```cpp
Int32 ParallaxOffset() const noexcept
```

当前视差位移（负值 = 内容向滚动反方向平移，已按 MaxOffset 钳制）。

- 返回：位移像素。
#### `ParallaxView::SetScrollOffset`（方法）

```cpp
bool SetScrollOffset(Int32 value)
```

设置滚动偏移（负值按 0 处理），并触发重排与通知。

- 参数 `value`：新的偏移。
- 返回：发生变化返回 true。
#### `ParallaxView::SetParallaxFactor`（方法）

```cpp
bool SetParallaxFactor(Float32 value)
```

设置视差比例（钳制到 0..1）。

- 参数 `value`：比例。
- 返回：发生变化返回 true。
#### `ParallaxView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：内容按可用空间测量，容器取其期望尺寸。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ParallaxView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：内容在视口矩形基础上按视差位移平移。

- 参数 `rect`：最终矩形。
#### `ParallaxView::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类绘制背景/边框，子元素由基类递归绘制。

- 参数 `context`：渲染上下文。
#### `ParallaxView::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：把坐标反平移后交给内容。

- 参数 `point`：表面坐标。
- 返回：命中的元素。
#### `ParallaxView::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：向上滚动内容（偏移减小）。

- 参数 `args`：滚轮参数。
- 返回：已处理返回 true。
#### `ParallaxView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：方向键/Page/Home/End 调整滚动偏移。

- 参数 `args`：键盘参数。
- 返回：已处理返回 true。
## ASL/Gui/GuiWinUIPivot.h

#### `Pivot`（类型）

```cpp
class Pivot final : public UiElement {
```

页签条 + 内容区的旋转视图。

#### `Pivot::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Pivot::Items`（字段）

```cpp
Collections::List<String> Items
```

页签文本。

#### `Pivot::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（无项时为 -1）。

#### `Pivot::HeaderHeight`（字段）

```cpp
Int32 HeaderHeight = 40
```

页签条高度。

#### `Pivot::ItemMinWidth`（字段）

```cpp
Int32 ItemMinWidth = 90
```

单个页签最小宽度。

#### `Pivot::ItemPadding`（字段）

```cpp
Int32 ItemPadding = 12
```

页签左右内边距。

#### `Pivot::ScrollOffset`（字段）

```cpp
Int32 ScrollOffset
```

页签条水平滚动偏移。

#### `Pivot::WheelStep`（字段）

```cpp
Int32 WheelStep = 24
```

滚轮每格滚动距离。

#### `Pivot::IsLooping`（字段）

```cpp
bool IsLooping = false
```

是否循环切换（首尾相接）。

#### `Pivot::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF5F5F5u)
```

页签条底色。

#### `Pivot::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF505050u)
```

未选中页签文字颜色。

#### `Pivot::FromArgb`（方法）

```cpp
Drawing::Color SelectedForeground = Drawing::Color::FromArgb(0xFF0067C0u)
```

选中页签文字颜色。

#### `Pivot::FromArgb`（方法）

```cpp
Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

选中指示条颜色。

#### `Pivot::void`（方法）

```cpp
DelegateList<void(Pivot&, Int32)> SelectionChanged
```

选中项变化通知（参数为新的下标）。

#### `Pivot::void`（方法）

```cpp
DelegateList<void(Pivot&, RenderContext&, const UiRect&)> ContentRenderer
```

内容区绘制回调（参数为内容矩形）。

#### `Pivot::Pivot`（方法）

```cpp
Pivot()
```

构造：默认选中第 0 页（有项时由调用方补设）。

#### `Pivot::NormalizeSelection`（方法）

```cpp
void NormalizeSelection() noexcept
```

把选中下标钳制到有效范围（无项时为 -1）。

#### `Pivot::SetSelectedIndex`（方法）

```cpp
bool SetSelectedIndex(Int32 index)
```

选择指定页签（自动可见并按需滚动）。

- 参数 `index`：页签下标。
- 返回：发生变化返回 true。
#### `Pivot::ItemWidth`（方法）

```cpp
Int32 ItemWidth(Int32 index) const noexcept
```

单个页签宽度（按文本估算，不小于 ItemMinWidth）。

- 参数 `index`：页签下标。
- 返回：宽度；越界返回 0。
#### `Pivot::HeaderContentWidth`（方法）

```cpp
Int32 HeaderContentWidth() const noexcept
```

全部页签的总宽度。

- 返回：总宽度。
#### `Pivot::MaxScroll`（方法）

```cpp
Int32 MaxScroll() const noexcept
```

页签条最大滚动偏移。

- 返回：最大偏移（不小于 0）。
#### `Pivot::SetScrollOffset`（方法）

```cpp
bool SetScrollOffset(Int32 value)
```

设置滚动偏移（自动钳制）。

- 参数 `value`：目标偏移。
- 返回：发生变化返回 true。
#### `Pivot::HeaderRect`（方法）

```cpp
UiRect HeaderRect(Int32 index) const noexcept
```

页签矩形。

- 参数 `index`：页签下标。
- 返回：矩形；越界返回空矩形。
#### `Pivot::SelectedHeaderRect`（方法）

```cpp
UiRect SelectedHeaderRect() const noexcept
```

当前选中页签矩形。

- 返回：矩形；无选中返回空矩形。
#### `Pivot::ContentArea`（方法）

```cpp
UiRect ContentArea() const noexcept
```

内容区矩形（页签条下方）。

- 返回：内容矩形。
#### `Pivot::EnsureVisible`（方法）

```cpp
void EnsureVisible(Int32 index) noexcept
```

确保指定页签可见（按需调整 ScrollOffset）。

- 参数 `index`：页签下标。
#### `Pivot::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：高度取页签条高度。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Pivot::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录矩形并钳制滚动偏移。

- 参数 `rect`：最终矩形。
#### `Pivot::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：页签条、选中指示条与内容区回调。

- 参数 `context`：渲染上下文。
#### `Pivot::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：整体矩形。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `Pivot::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击页签。

- 参数 `args`：事件参数。
- 返回：命中页签返回 true。
#### `Pivot::OnMouseWheel`（方法）

```cpp
bool OnMouseWheel(const MouseWheelEventArgs& args) override
```

滚轮：水平滚动页签条。

- 参数 `args`：事件参数。
- 返回：可滚动时返回 true。
#### `Pivot::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右/Home/End 切换，PageUp/PageDown 滚动。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Pivot::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：文字颜色。
#### `Pivot::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：页签条底色。
- 参数 `border`：边框颜色。
- 参数 `hover`：强调色（用作选中文字/指示条）。
## ASL/Gui/GuiWinUIRefresh.h

#### `RefreshContainer`（类型）

```cpp
class RefreshContainer final : public Panel {
```

下拉刷新容器。

#### `RefreshContainer::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `RefreshContainer::PullThreshold`（字段）

```cpp
Int32 PullThreshold = 64
```

触发刷新所需的下拉距离（像素）。

#### `RefreshContainer::IndicatorHeight`（字段）

```cpp
Int32 IndicatorHeight = 40
```

刷新中指示条高度（像素）。

#### `RefreshContainer::MaxPullDistance`（字段）

```cpp
Int32 MaxPullDistance = 120
```

拖动阶段的最大下拉距离（像素）。

#### `RefreshContainer::PullDistance`（字段）

```cpp
Int32 PullDistance
```

当前下拉距离（像素，0 表示未下拉）。

#### `RefreshContainer::IsRefreshing`（字段）

```cpp
bool IsRefreshing = false
```

是否正在刷新。

#### `RefreshContainer::FromArgb`（方法）

```cpp
Drawing::Color IndicatorBackground = Drawing::Color::FromArgb(0xFFF3F3F3u)
```

指示条底色。

#### `RefreshContainer::FromArgb`（方法）

```cpp
Drawing::Color IndicatorForeground = Drawing::Color::FromArgb(0xFF404040u)
```

指示条文字颜色。

#### `RefreshContainer::FromArgb`（方法）

```cpp
Drawing::Color ProgressColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

进度条颜色。

#### `RefreshContainer::void`（方法）

```cpp
DelegateList<void(RefreshContainer&)> RefreshRequested
```

用户请求刷新（进入刷新状态后触发）。

#### `RefreshContainer::void`（方法）

```cpp
DelegateList<void(RefreshContainer&, bool)> RefreshingChanged
```

刷新状态变化（参数为新状态）。

#### `RefreshContainer::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容（替换已有子元素，所有权转移）。

- 参数 `content`：内容元素；nullptr 表示清空。
#### `RefreshContainer::Content`（方法）

```cpp
UiElement* Content() noexcept
```

取内容元素。

- 返回：内容指针；无内容返回 nullptr。
#### `RefreshContainer::BeginRefresh`（方法）

```cpp
bool BeginRefresh()
```

进入刷新状态；已在刷新中返回 false。

- 返回：状态发生变化返回 true。
#### `RefreshContainer::EndRefresh`（方法）

```cpp
bool EndRefresh()
```

结束刷新状态；未在刷新返回 false。

- 返回：状态发生变化返回 true。
#### `RefreshContainer::ContentShift`（方法）

```cpp
Int32 ContentShift() const noexcept
```

当前内容相对视口的下移量。

- 返回：下移像素。
#### `RefreshContainer::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容矩形（已按刷新状态下移）。

- 返回：内容矩形。
#### `RefreshContainer::IndicatorRect`（方法）

```cpp
UiRect IndicatorRect() const noexcept
```

指示条矩形（无下移时为空矩形）。

- 返回：指示条矩形。
#### `RefreshContainer::PullProgress`（方法）

```cpp
Float32 PullProgress() const noexcept
```

拖动进度（0..1；刷新中为 1）。

- 返回：进度比例。
#### `RefreshContainer::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：内容按可用空间测量。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `RefreshContainer::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：内容按当前下移量放置。

- 参数 `rect`：最终矩形。
#### `RefreshContainer::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：基类背景 + 指示条与进度。

- 参数 `context`：渲染上下文。
#### `RefreshContainer::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：记录起点，不阻止内容点击。

- 参数 `args`：事件参数。
- 返回：始终交给基类决定。
#### `RefreshContainer::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：下拉超过 8 像素后进入拖动。

- 参数 `args`：事件参数。
- 返回：拖动中返回 true。
#### `RefreshContainer::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

鼠标释放：超过阈值进入刷新，否则回弹。

- 参数 `args`：事件参数。
- 返回：处理了拖动返回 true。
#### `RefreshContainer::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：Ctrl+R 发起刷新。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `RefreshContainer::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：文字颜色。
#### `RefreshContainer::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：表面颜色。
- 参数 `border`：边框颜色（用作进度底色）。
- 参数 `hover`：强调色（用作进度色）。
## ASL/Gui/GuiWinUISwipe.h

#### `SwipeControl`（类型）

```cpp
class SwipeControl final : public UiElement {
```

滑动操作容器：左右滑动露出操作按钮。

#### `SwipeControl::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SwipeControl::StartActions`（字段）

```cpp
Collections::List<String> StartActions
```

从左侧展开的操作（右滑露出）。

#### `SwipeControl::EndActions`（字段）

```cpp
Collections::List<String> EndActions
```

从右侧展开的操作（左滑露出）。

#### `SwipeControl::ActionWidth`（字段）

```cpp
Int32 ActionWidth = 72
```

单个操作按钮宽度。

#### `SwipeControl::SwipeThreshold`（字段）

```cpp
Int32 SwipeThreshold = 40
```

触发展开的最小水平位移。

#### `SwipeControl::IsOpen`（字段）

```cpp
bool IsOpen = false
```

是否已展开。

#### `SwipeControl::OpenAtStart`（字段）

```cpp
bool OpenAtStart = true
```

展开侧：true 为左侧操作，false 为右侧操作。

#### `SwipeControl::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFFFAFAFAu)
```

内容底色。

#### `SwipeControl::FromArgb`（方法）

```cpp
Drawing::Color StartActionColor = Drawing::Color::FromArgb(0xFF0067C0u)
```

左侧操作底色。

#### `SwipeControl::FromArgb`（方法）

```cpp
Drawing::Color EndActionColor = Drawing::Color::FromArgb(0xFFC42B1Cu)
```

右侧操作底色。

#### `SwipeControl::ActionForeground`（字段）

```cpp
Drawing::Color ActionForeground = Drawing::Color::White
```

操作文字颜色。

#### `SwipeControl::void`（方法）

```cpp
DelegateList<void(SwipeControl&, bool)> OpenChanged
```

展开状态变化（参数为是否展开）。

#### `SwipeControl::void`（方法）

```cpp
DelegateList<void(SwipeControl&, Int32, Int32)> ActionInvoked
```

操作被触发（侧：0 左/1 右；下标）。

#### `SwipeControl::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `SwipeControl::Open`（方法）

```cpp
void Open(bool atStart)
```

展开左侧操作。

#### `SwipeControl::Close`（方法）

```cpp
void Close()
```

收起操作区。

#### `SwipeControl::StartActionRect`（方法）

```cpp
UiRect StartActionRect(Int32 index) const noexcept
```

左侧操作按钮矩形。

- 参数 `index`：操作下标。
- 返回：按钮矩形；越界返回空矩形。
#### `SwipeControl::EndActionRect`（方法）

```cpp
UiRect EndActionRect(Int32 index) const noexcept
```

右侧操作按钮矩形（从右向左排列）。

- 参数 `index`：操作下标。
- 返回：按钮矩形；越界返回空矩形。
#### `SwipeControl::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容区矩形（展开时让出操作区）。

- 返回：内容矩形。
#### `SwipeControl::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：沿用可用尺寸。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `SwipeControl::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形。

- 参数 `rect`：最终矩形。
#### `SwipeControl::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：内容底色与展开的操作按钮。

- 参数 `context`：渲染上下文。
#### `SwipeControl::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `SwipeControl::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：记录滑动起点或点击已展开的操作。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `SwipeControl::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

鼠标释放：按水平位移决定展开方向。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `SwipeControl::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左右展开、Escape 收起、Enter 触发第一个操作。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `SwipeControl::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：操作文字颜色。
#### `SwipeControl::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：内容底色。
- 参数 `border`：左侧操作底色。
- 参数 `hover`：右侧操作底色。
## ASL/Gui/GuiWinUIToggleSplit.h

#### `ToggleSplitButton`（类型）

```cpp
class ToggleSplitButton final : public UiElement {
```

切换式分裂按钮：主体切换 IsChecked，右侧箭头展开命令菜单。

#### `ToggleSplitButton::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `ToggleSplitButton::Text`（字段）

```cpp
String Text
```

按钮文本。

#### `ToggleSplitButton::IsChecked`（字段）

```cpp
bool IsChecked = false
```

是否处于按下/选中状态。

#### `ToggleSplitButton::IsOpen`（字段）

```cpp
bool IsOpen = false
```

菜单是否展开。

#### `ToggleSplitButton::Items`（字段）

```cpp
Collections::List<String> Items
```

菜单项文本。

#### `ToggleSplitButton::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前菜单项下标（-1 = 无）。

#### `ToggleSplitButton::ButtonHeight`（字段）

```cpp
Int32 ButtonHeight = 32
```

按钮高度。

#### `ToggleSplitButton::SplitWidth`（字段）

```cpp
Int32 SplitWidth = 28
```

右侧箭头宽度。

#### `ToggleSplitButton::MenuMinWidth`（字段）

```cpp
Int32 MenuMinWidth = 120
```

菜单最小宽度。

#### `ToggleSplitButton::MenuItemHeight`（字段）

```cpp
Int32 MenuItemHeight = 28
```

菜单项高度。

#### `ToggleSplitButton::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFFFAFAFAu)
```

常态底色。

#### `ToggleSplitButton::FromArgb`（方法）

```cpp
Drawing::Color CheckedBackground = Drawing::Color::FromArgb(0xFF0067C0u)
```

按下状态底色。

#### `ToggleSplitButton::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u)
```

文字颜色。

#### `ToggleSplitButton::CheckedForeground`（字段）

```cpp
Drawing::Color CheckedForeground = Drawing::Color::White
```

按下状态文字颜色。

#### `ToggleSplitButton::FromArgb`（方法）

```cpp
Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u)
```

边框/分隔线颜色。

#### `ToggleSplitButton::FromArgb`（方法）

```cpp
Drawing::Color MenuBackground = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

菜单底色。

#### `ToggleSplitButton::void`（方法）

```cpp
DelegateList<void(ToggleSplitButton&, bool)> CheckedChanged
```

按下状态变化。

#### `ToggleSplitButton::void`（方法）

```cpp
DelegateList<void(ToggleSplitButton&, Int32)> ItemInvoked
```

菜单项被点击（参数为下标）。

#### `ToggleSplitButton::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦。

#### `ToggleSplitButton::ToggleSplitButton`（方法）

```cpp
ToggleSplitButton()
```

构造：关闭裁剪，让展开菜单可绘制到本体之外。

#### `ToggleSplitButton::SetChecked`（方法）

```cpp
bool SetChecked(bool checked)
```

设置按下状态并触发回调。

- 参数 `checked`：目标状态。
- 返回：发生变化返回 true。
#### `ToggleSplitButton::Toggle`（方法）

```cpp
void Toggle()
```

切换按下状态。

#### `ToggleSplitButton::MainRect`（方法）

```cpp
UiRect MainRect() const noexcept
```

主体按钮矩形（左侧）。

- 返回：主体矩形。
#### `ToggleSplitButton::SplitRect`（方法）

```cpp
UiRect SplitRect() const noexcept
```

右侧箭头矩形。

- 返回：箭头矩形。
#### `ToggleSplitButton::MenuRect`（方法）

```cpp
UiRect MenuRect() const noexcept
```

菜单矩形（按钮下方）。

- 返回：菜单矩形。
#### `ToggleSplitButton::MenuItemRect`（方法）

```cpp
UiRect MenuItemRect(Int32 index) const noexcept
```

第 index 个菜单项矩形。

- 参数 `index`：菜单项下标。
- 返回：菜单项矩形；越界返回空矩形。
#### `ToggleSplitButton::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：按文本宽度与固定高度估算。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `ToggleSplitButton::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

布局：记录最终矩形。

- 参数 `rect`：最终矩形。
#### `ToggleSplitButton::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：主体、箭头、分隔线与菜单。

- 参数 `context`：渲染上下文。
#### `ToggleSplitButton::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：本体或展开的菜单。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `ToggleSplitButton::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：主体切换、箭头展开、菜单项触发。

- 参数 `args`：鼠标事件参数。
- 返回：已处理返回 true。
#### `ToggleSplitButton::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：Space/Enter 切换、Down/Up 菜单、Escape 关闭。

- 参数 `args`：键盘事件参数。
- 返回：已处理返回 true。
#### `ToggleSplitButton::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

主题前景色。

- 参数 `color`：文字颜色。
#### `ToggleSplitButton::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color& hover) override
```

主题表面色。

- 参数 `surface`：常态底色。
- 参数 `border`：边框颜色。
- 参数 `hover`：按下状态底色。
## ASL/Gui/GuiWindowFrame.h

#### `WindowFrame`（类型）

```cpp
class WindowFrame : public UiElement {
```

窗口外壳控件。

#### `WindowFrame::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `WindowFrame::String`（方法）

```cpp
String Title = String("Window")
```

标题。

#### `WindowFrame::TitleBarHeight`（字段）

```cpp
Int32 TitleBarHeight = 30
```

标题栏高度。

#### `WindowFrame::ButtonWidth`（字段）

```cpp
Int32 ButtonWidth = 32
```

按钮宽度。

#### `WindowFrame::ShowMinimizeButton`（字段）

```cpp
bool ShowMinimizeButton = true
```

是否显示最小化按钮。

#### `WindowFrame::ShowMaximizeButton`（字段）

```cpp
bool ShowMaximizeButton = true
```

是否显示最大化按钮。

#### `WindowFrame::ShowCloseButton`（字段）

```cpp
bool ShowCloseButton = true
```

是否显示关闭按钮。

#### `WindowFrame::FromArgb`（方法）

```cpp
Drawing::Color TitleBarBackground = Drawing::Color::FromArgb(0xFF2D2D30u)
```

标题栏背景。

#### `WindowFrame::FromArgb`（方法）

```cpp
Drawing::Color TitleBarForeground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

标题文字色。

#### `WindowFrame::FromArgb`（方法）

```cpp
Drawing::Color ButtonHoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u)
```

按钮悬停背景。

#### `WindowFrame::FromArgb`（方法）

```cpp
Drawing::Color CloseHoverBackground = Drawing::Color::FromArgb(0xFFC42B1Cu)
```

关闭按钮悬停背景。

#### `WindowFrame::FromArgb`（方法）

```cpp
Drawing::Color FrameBorder = Drawing::Color::FromArgb(0xFF3F3F46u)
```

边框色。

#### `WindowFrame::void`（方法）

```cpp
std::function<void(WindowFrame&)> Closed
```

关闭回调。

#### `WindowFrame::void`（方法）

```cpp
std::function<void(WindowFrame&, bool)> MaximizedChanged
```

最大化状态变化回调。

#### `WindowFrame::IsMaximized`（方法）

```cpp
bool IsMaximized() const noexcept
```

是否已最大化。

#### `WindowFrame::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置内容（接管所有权，替换旧内容）。

- 参数 `content`：内容元素。
#### `WindowFrame::Content`（方法）

```cpp
UiElement* Content() const noexcept
```

当前内容。

#### `WindowFrame::Close`（方法）

```cpp
void Close()
```

关闭窗口（隐藏 + 回调）。

#### `WindowFrame::ToggleMaximize`（方法）

```cpp
void ToggleMaximize()
```

切换最大化。

#### `WindowFrame::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：标题栏 + 内容。

#### `WindowFrame::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

排列：内容放在标题栏之下。

#### `WindowFrame::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染：边框 + 标题栏 + 按钮 + 内容。

#### `WindowFrame::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标按下：按钮 / 标题栏拖动。

#### `WindowFrame::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

鼠标移动：拖动窗口或更新按钮悬停。

#### `WindowFrame::OnMouseReleased`（方法）

```cpp
bool OnMouseReleased(const MouseButtonEventArgs& args) override
```

鼠标释放：触发按钮动作。

## ASL/Gui/GuiWizard.h

#### `WizardStep`（类型）

```cpp
struct WizardStep {
```

向导中的一个步骤。

#### `WizardStep::Title`（字段）

```cpp
String Title
```

步骤标题。

#### `WizardStep::Description`（字段）

```cpp
String Description
```

步骤描述。

#### `WizardStep::CanAdvance`（字段）

```cpp
bool CanAdvance = true
```

是否允许点击"下一步"（可由校验逻辑更新）。

#### `Wizard`（类型）

```cpp
class Wizard final : public UiElement {
```

向导控件。

#### `Wizard::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Wizard::Steps`（字段）

```cpp
Collections::List<WizardStep> Steps
```

步骤列表。

#### `Wizard::CurrentIndex`（字段）

```cpp
Int32 CurrentIndex
```

当前步骤下标。

#### `Wizard::StepHeaderHeight`（字段）

```cpp
Int32 StepHeaderHeight = 56
```

顶部步骤指示器高度。

#### `Wizard::FooterHeight`（字段）

```cpp
Int32 FooterHeight = 56
```

底部按钮栏高度。

#### `Wizard::ButtonWidth`（字段）

```cpp
Int32 ButtonWidth = 96
```

按钮宽度。

#### `Wizard::ButtonHeight`（字段）

```cpp
Int32 ButtonHeight = 36
```

按钮高度。

#### `Wizard::PreferredWidth`（字段）

```cpp
Int32 PreferredWidth = 560
```

控件首选宽度。

#### `Wizard::PreferredHeight`（字段）

```cpp
Int32 PreferredHeight = 360
```

控件首选高度。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color Background = Drawing::Color::FromArgb(0xFFFFFFFFu)
```

背景色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF5F7FAu)
```

顶部指示器底色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color CompletedColor = Drawing::Color::FromArgb(0xFF1E8E3Eu)
```

已完成步骤圆点颜色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color CurrentColor = Drawing::Color::FromArgb(0xFF1A73E8u)
```

当前步骤圆点颜色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color PendingColor = Drawing::Color::FromArgb(0xFFD0D4D9u)
```

未到达步骤圆点颜色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202124u)
```

标题文字颜色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color DescriptionColor = Drawing::Color::FromArgb(0xFF5F6368u)
```

描述文字颜色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color PrimaryColor = Drawing::Color::FromArgb(0xFF1A73E8u)
```

主按钮底色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color SecondaryColor = Drawing::Color::FromArgb(0xFFE8EAEDu)
```

次按钮底色。

#### `Wizard::FromArgb`（方法）

```cpp
Drawing::Color DisabledColor = Drawing::Color::FromArgb(0xFFF1F3F4u)
```

禁用按钮底色。

#### `Wizard::void`（方法）

```cpp
DelegateList<void(Wizard&, Int32)> StepChanged
```

步骤切换通知。

#### `Wizard::void`（方法）

```cpp
DelegateList<void(Wizard&)> Finished
```

完成（末步前进）通知。

#### `Wizard::void`（方法）

```cpp
DelegateList<void(Wizard&)> Cancelled
```

取消通知。

#### `Wizard::Wizard`（方法）

```cpp
Wizard()
```

构造：默认裁剪内容区。

#### `Wizard::StepCount`（方法）

```cpp
Int32 StepCount() const noexcept
```

步骤数量。

- 返回：步骤数。
#### `Wizard::IsLastStep`（方法）

```cpp
bool IsLastStep() const noexcept
```

是否处于最后一步。

- 返回：最后一步返回 true。
#### `Wizard::IsFirstStep`（方法）

```cpp
bool IsFirstStep() const noexcept
```

是否处于第一步。

- 返回：第一步返回 true。
#### `Wizard::CurrentStep`（方法）

```cpp
const WizardStep* CurrentStep() const
```

当前步骤。

- 返回：步骤指针；无步骤返回 nullptr。
#### `Wizard::AddStep`（方法）

```cpp
Int32 AddStep(StringView title, StringView description = StringView())
```

追加一个步骤。

- 参数 `title`：标题。
- 参数 `description`：描述。
- 返回：新步骤下标。
#### `Wizard::GoTo`（方法）

```cpp
bool GoTo(Int32 index)
```

跳转到指定步骤。

- 参数 `index`：目标下标。
- 返回：发生切换返回 true。
#### `Wizard::Next`（方法）

```cpp
bool Next()
```

前进一步；末步触发 Finished。

- 返回：已处理返回 true。
#### `Wizard::Back`（方法）

```cpp
bool Back()
```

后退一步。

- 返回：发生切换返回 true。
#### `Wizard::Cancel`（方法）

```cpp
void Cancel()
```

触发取消通知。

#### `Wizard::Reset`（方法）

```cpp
void Reset()
```

回到第一步。

#### `Wizard::HeaderRect`（方法）

```cpp
UiRect HeaderRect() const noexcept
```

顶部指示器矩形。

- 返回：矩形。
#### `Wizard::FooterRect`（方法）

```cpp
UiRect FooterRect() const noexcept
```

底部按钮栏矩形。

- 返回：矩形。
#### `Wizard::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容区矩形。

- 返回：矩形。
#### `Wizard::DotRect`（方法）

```cpp
UiRect DotRect(Int32 index) const noexcept
```

步骤圆点矩形。

- 参数 `index`：步骤下标。
- 返回：矩形；越界返回空矩形。
#### `Wizard::ButtonRect`（方法）

```cpp
UiRect ButtonRect(Int32 slot) const noexcept
```

底部按钮矩形。

- 参数 `slot`：0 = 取消，1 = 上一步，2 = 下一步。
- 返回：矩形；越界返回空矩形。
#### `Wizard::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

测量：返回首选尺寸。

- 参数 `available`：可用空间。
- 返回：期望尺寸。
#### `Wizard::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& rect) override
```

排列：记录矩形并钳制当前步骤。

- 参数 `rect`：最终矩形。
#### `Wizard::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

命中测试：控件范围内命中自身。

- 参数 `point`：表面坐标。
- 返回：命中时返回自身。
#### `Wizard::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

渲染：背景、步骤指示器、内容与底部按钮。

- 参数 `context`：渲染上下文。
#### `Wizard::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

鼠标点击：底部三个按钮。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
#### `Wizard::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

键盘：左/PageUp 后退，右/PageDown/Enter 前进，Escape 取消。

- 参数 `args`：事件参数。
- 返回：已处理返回 true。
## ASL/Gui/GuiWpfEssentials.h

#### `Label`（类型）

```cpp
class Label final : public UiElement {
```

文本标签：WPF Label 的最小实现（Content + Target + 字体缩放）。

#### `Label::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Label::Content`（字段）

```cpp
String Content
```

标签内容。

#### `Label::Target`（字段）

```cpp
String Target
```

助记符目标控件名（WPF Target 的字符串形式）。

#### `Label::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF1A1A1Au)
```

文字颜色。

#### `Label::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `Label::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称优先取内容。

#### `Label::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `Label::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `Label::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

函数 `ApplyThemeForeground`：按参数完成对应操作。

- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `Label::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

函数 `ApplyThemeSurface`：按参数完成对应操作。

- 参数 `surface`：输入参数 `surface`。
- 参数 `border`：输入参数 `border`。
- 参数 `arg3`：输入参数 `const Drawing::Color&`。
- 返回：操作结果。
#### `SplitView`（类型）

```cpp
class SplitView final : public Panel {
```

分栏视图：侧边面板 + 内容区（UWP/WinUI SplitView 的核心行为）。

#### `SplitView::PanePlacement`（类型）

```cpp
enum class PanePlacement : UInt8 {
```

侧边位置。

#### `SplitView::Left`（枚举值）

```cpp
Left
```

左侧。

#### `SplitView::Right`（枚举值）

```cpp
Right
```

右侧。

#### `SplitView::DisplayMode`（类型）

```cpp
enum class DisplayMode : UInt8 {
```

显示模式。

#### `SplitView::Overlay`（枚举值）

```cpp
Overlay
```

浮层；打开时覆盖内容。

#### `SplitView::CompactOverlay`（枚举值）

```cpp
CompactOverlay
```

紧凑浮层。

#### `SplitView::Inline`（枚举值）

```cpp
Inline
```

内联；打开时压缩内容。

#### `SplitView::CompactInline`（枚举值）

```cpp
CompactInline
```

紧凑内联。

#### `SplitView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `SplitView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦（Escape 关闭侧栏）。

#### `SplitView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

Escape 折叠侧栏；侧栏折叠时 Enter 展开。

#### `SplitView::IsPaneOpen`（字段）

```cpp
bool IsPaneOpen = true
```

侧边是否展开（写入请用 SetIsPaneOpen 以触发通知）。

#### `SplitView::PaneOpenChangedToken`（别名）

```cpp
using PaneOpenChangedToken = DelegateList<void(SplitView&)>::Token
```

侧边开合变化令牌。

#### `SplitView::void`（方法）

```cpp
DelegateList<void(SplitView&)> PaneOpenChanged
```

侧边开合变化（双向绑定用）。

#### `SplitView::SetIsPaneOpen`（方法）

```cpp
void SetIsPaneOpen(bool open)
```

设置侧边开合并通知绑定。

- 参数 `open`：是否展开。
#### `SplitView::Close`（方法）

```cpp
void Close()
```

折叠侧边。

#### `SplitView::PlacementSide`（字段）

```cpp
PanePlacement PlacementSide = PanePlacement::Left
```

侧边位置。

#### `SplitView::Mode`（字段）

```cpp
DisplayMode Mode = DisplayMode::Inline
```

显示模式。

#### `SplitView::OpenPaneLength`（字段）

```cpp
Int32 OpenPaneLength = 200
```

展开宽度。

#### `SplitView::CompactPaneLength`（字段）

```cpp
Int32 CompactPaneLength = 48
```

紧凑宽度。

#### `SplitView::FromArgb`（方法）

```cpp
Drawing::Color PaneBackground = Drawing::Color::FromArgb(0xFF2D2D30u)
```

侧边底色。

#### `SplitView::SetPane`（方法）

```cpp
void SetPane(UiElement* pane)
```

设置侧边内容（第一个子元素；已有侧边时忽略）。

- 参数 `pane`：侧边元素（所有权转移）。
#### `SplitView::SetContent`（方法）

```cpp
void SetContent(UiElement* content)
```

设置主内容（第二个子元素；已有内容时忽略）。

- 参数 `content`：内容元素（所有权转移）。
#### `SplitView::Pane`（方法）

```cpp
UiElement* Pane() const noexcept
```

侧边元素。

#### `SplitView::Content`（方法）

```cpp
UiElement* Content() const noexcept
```

主内容元素。

#### `SplitView::EffectivePaneLength`（方法）

```cpp
Int32 EffectivePaneLength() const noexcept
```

当前侧边宽度（紧凑模式下取紧凑宽度）。

#### `SplitView::PaneRect`（方法）

```cpp
UiRect PaneRect() const noexcept
```

侧边矩形（按 finalRect 计算，不影响布局缓存）。

#### `SplitView::ContentRect`（方法）

```cpp
UiRect ContentRect() const noexcept
```

内容区矩形。

#### `SplitView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `SplitView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `finalRect`：输入参数 `finalRect`。
- 返回：操作结果。
#### `SplitView::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

分别裁剪侧边与内容后绘制（浮层模式侧边在上）。

#### `SplitView::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

函数 `HitTest`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `SplitView::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

主题底色与边框。

#### `NavigationView`（类型）

```cpp
class NavigationView final : public UiElement {
```

导航视图：左侧条目列表 + 右侧当前页（WinUI NavigationView 的轻量版）。

#### `NavigationView::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `NavigationView::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦（上下键切换页面）。

#### `NavigationView::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

Up/Down/Home/End 切换页面，Escape 折叠，Right/Enter 展开。

#### `NavigationView::SelectionChangedToken`（别名）

```cpp
using SelectionChangedToken = DelegateList<void(NavigationView&)>::Token
```

选择变化令牌。

#### `NavigationView::Item`（类型）

```cpp
struct Item final {
```

条目：标题 + 页面；Page 为空时是分组标题。

#### `NavigationView::Item::Header`（字段）

```cpp
String Header
```

标题。

#### `NavigationView::Item::Page`（字段）

```cpp
UiElement* Page = nullptr
```

页面（空 = 分组标题）。

#### `NavigationView::PaneLength`（字段）

```cpp
Int32 PaneLength = 180
```

侧栏宽度。

#### `NavigationView::CollapsedPaneLength`（字段）

```cpp
Int32 CollapsedPaneLength = 48
```

折叠后的侧栏宽度。

#### `NavigationView::IsPaneOpen`（字段）

```cpp
bool IsPaneOpen = true
```

是否展开（请用 SetIsPaneOpen 写入）。

#### `NavigationView::PaneOpenChangedToken`（别名）

```cpp
using PaneOpenChangedToken = DelegateList<void(NavigationView&)>::Token
```

开合变化令牌。

#### `NavigationView::void`（方法）

```cpp
DelegateList<void(NavigationView&)> PaneOpenChanged
```

开合变化（双向绑定用）。

#### `NavigationView::ItemHeight`（字段）

```cpp
Int32 ItemHeight = 40
```

条目高度。

#### `NavigationView::SelectedIndex`（字段）

```cpp
Int32 SelectedIndex = -1
```

当前选中下标（-1 = 无）。

#### `NavigationView::FromArgb`（方法）

```cpp
Drawing::Color PaneBackground = Drawing::Color::FromArgb(0xFF252526u)
```

侧栏底色。

#### `NavigationView::FromArgb`（方法）

```cpp
Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF094771u)
```

选中条底色。

#### `NavigationView::FromArgb`（方法）

```cpp
Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u)
```

条目前景色。

#### `NavigationView::void`（方法）

```cpp
DelegateList<void(NavigationView&)> SelectionChanged
```

选中变化。

#### `NavigationView::AddItem`（方法）

```cpp
Int32 AddItem(String header, UiElement* page)
```

添加条目（接管页面所有权）。

- 参数 `header`：标题。
- 参数 `page`：页面元素。
- 返回：条目下标。
#### `NavigationView::AddHeader`（方法）

```cpp
void AddHeader(String header)
```

添加分组标题（不可选中）。

- 参数 `header`：标题。
#### `NavigationView::SetFooter`（方法）

```cpp
void SetFooter(UiElement* footer)
```

设置侧栏页脚（所有权转移；只能是最后一个额外子元素）。

- 参数 `footer`：页脚元素。
#### `NavigationView::Footer`（方法）

```cpp
UiElement* Footer() const noexcept
```

页脚元素。

#### `NavigationView::EffectivePaneLength`（方法）

```cpp
Int32 EffectivePaneLength() const noexcept
```

当前侧栏宽度。

#### `NavigationView::SetIsPaneOpen`（方法）

```cpp
void SetIsPaneOpen(bool open)
```

设置侧栏开合并通知绑定。

- 参数 `open`：是否展开。
#### `NavigationView::TogglePane`（方法）

```cpp
void TogglePane()
```

切换侧栏开合。

#### `NavigationView::ItemCount`（方法）

```cpp
SizeType ItemCount() const noexcept
```

条目数。

#### `NavigationView::ItemAt`（方法）

```cpp
const Item& ItemAt(SizeType index) const
```

条目。

#### `NavigationView::CurrentPage`（方法）

```cpp
UiElement* CurrentPage() const noexcept
```

当前页面。

#### `NavigationView::SetSelectedIndex`（方法）

```cpp
bool SetSelectedIndex(Int32 index)
```

选中指定条目。

- 参数 `index`：下标。
- 返回：发生切换返回 true。
#### `NavigationView::PaneRect`（方法）

```cpp
UiRect PaneRect() const noexcept
```

侧栏矩形。

#### `NavigationView::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `NavigationView::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `finalRect`：输入参数 `finalRect`。
- 返回：操作结果。
#### `NavigationView::ItemRect`（方法）

```cpp
UiRect ItemRect(SizeType index) const noexcept
```

侧栏条矩形。

#### `NavigationView::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

只渲染当前页（避免隐藏页覆盖）。

#### `NavigationView::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `NavigationView::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

函数 `HitTest`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `NavigationView::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color& surface, const Drawing::Color& border, const Drawing::Color&) override
```

函数 `ApplyThemeSurface`：按参数完成对应操作。

- 参数 `surface`：输入参数 `surface`。
- 参数 `border`：输入参数 `border`。
- 参数 `arg3`：输入参数 `const Drawing::Color&`。
- 返回：操作结果。
#### `NavigationView::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

函数 `ApplyThemeAccent`：按参数完成对应操作。

- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `NavigationView::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

函数 `ApplyThemeForeground`：按参数完成对应操作。

- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `Viewbox`（类型）

```cpp
class Viewbox final : public UiElement {
```

Viewbox：把单个子元素按整数倍放大铺满自身矩形（对应 WPF Viewbox）。

- 说明：软件渲染器没有通用仿射变换；这里用 RenderContext 的缩放通道实现整数倍缩放， 文字同步按倍数栅格化，因此放大后不会发虚。小数倍率会向下取整到整数倍。
#### `Viewbox::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Viewbox::MinZoom`（字段）

```cpp
Int32 MinZoom = 1
```

最小放大倍数（默认 1）。

#### `Viewbox::MaxZoom`（字段）

```cpp
Int32 MaxZoom = 8
```

最大放大倍数（默认 8）。

#### `Viewbox::SetChild`（方法）

```cpp
void SetChild(UiElement* content)
```

设置唯一子元素（接管所有权；传 nullptr 清空）。

- 参数 `content`：子元素。
#### `Viewbox::Child`（方法）

```cpp
UiElement* Child() const noexcept
```

子元素。

#### `Viewbox::EffectiveZoom`（方法）

```cpp
Int32 EffectiveZoom() const
```

当前生效的整数放大倍数（按 finalRect 与子元素尺寸计算）。

#### `Viewbox::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `Viewbox::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `finalRect`：输入参数 `finalRect`。
- 返回：操作结果。
#### `Viewbox::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

渲染自身（背景/边框）后，按缩放通道画唯一子元素。

#### `Frame`（类型）

```cpp
class Frame final : public UiElement {
```

Frame：单页导航宿主（对应 WPF Frame 的核心行为）。

#### `Frame::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Frame::Navigate`（方法）

```cpp
void Navigate(UiElement* page)
```

导航到新页并接管其所有权（旧页保留以便回退）。

- 参数 `page`：新页面。
#### `Frame::CanGoBack`（方法）

```cpp
bool CanGoBack() const noexcept
```

是否可回退。

#### `Frame::GoBack`（方法）

```cpp
bool GoBack()
```

回退一页。

- 返回：发生回退返回 true。
#### `Frame::CurrentPage`（方法）

```cpp
UiElement* CurrentPage() const noexcept
```

当前页。

#### `Frame::PageCount`（方法）

```cpp
SizeType PageCount() const noexcept
```

页数。

#### `Frame::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `Frame::ArrangeOverride`（方法）

```cpp
void ArrangeOverride(const UiRect& finalRect) override
```

函数 `ArrangeOverride`：按参数完成对应操作。

- 参数 `finalRect`：输入参数 `finalRect`。
- 返回：操作结果。
#### `Frame::RenderSelfAndChildren`（方法）

```cpp
void RenderSelfAndChildren(RenderContext& context) override
```

函数 `RenderSelfAndChildren`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `Frame::HitTest`（方法）

```cpp
UiElement* HitTest(const UiPoint& point) override
```

函数 `HitTest`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `Hyperlink`（类型）

```cpp
class Hyperlink final : public UiElement {
```

超链接：WPF Hyperlink 的轻量实现（文本 + 点击回调 + 悬停下划线）。

#### `Hyperlink::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Hyperlink::Text`（字段）

```cpp
String Text
```

链接文本。

#### `Hyperlink::FromArgb`（方法）

```cpp
Drawing::Color LinkColor = Drawing::Color::FromArgb(0xFF0078D4u)
```

链接色。

#### `Hyperlink::FromArgb`（方法）

```cpp
Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFF3399FFu)
```

悬停色。

#### `Hyperlink::FontScale`（字段）

```cpp
Int32 FontScale = 1
```

字体缩放。

#### `Hyperlink::void`（方法）

```cpp
DelegateList<void(Hyperlink&)> Navigate
```

点击回调。

#### `Hyperlink::Hyperlink`（方法）

```cpp
Hyperlink()
```

构造 `Hyperlink`：按参数初始化实例。

#### `Hyperlink::GetAutomationName`（方法）

```cpp
String GetAutomationName() const override
```

可访问性名称优先取文本。

#### `Hyperlink::IsFocusable`（方法）

```cpp
bool IsFocusable() const noexcept override
```

可聚焦：参与 Tab 导航，回车/空格触发。

#### `Hyperlink::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `Hyperlink::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `Hyperlink::OnMouseMove`（方法）

```cpp
bool OnMouseMove(const MouseMoveEventArgs& args) override
```

函数 `OnMouseMove`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `Hyperlink::OnMousePressed`（方法）

```cpp
bool OnMousePressed(const MouseButtonEventArgs& args) override
```

函数 `OnMousePressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `Hyperlink::OnKeyPressed`（方法）

```cpp
bool OnKeyPressed(const KeyEventArgs& args) override
```

函数 `OnKeyPressed`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `Hyperlink::ApplyThemeAccent`（方法）

```cpp
void ApplyThemeAccent(const Drawing::Color& color) override
```

主题强调色即链接色。

#### `Hyperlink::ApplyThemeForeground`（方法）

```cpp
void ApplyThemeForeground(const Drawing::Color& color) override
```

函数 `ApplyThemeForeground`：按参数完成对应操作。

- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `Separator`（类型）

```cpp
class Separator final : public UiElement {
```

分隔线：WPF Separator（横向或纵向）。

#### `Separator::GetTypeName`（方法）

```cpp
const char* GetTypeName() const noexcept override
```

类型名。

#### `Separator::Orientation`（字段）

```cpp
UiOrientation Orientation = UiOrientation::Horizontal
```

方向。

#### `Separator::Thickness`（字段）

```cpp
Int32 Thickness = 1
```

线宽（像素）。

#### `Separator::FromArgb`（方法）

```cpp
Drawing::Color Brush = Drawing::Color::FromArgb(0xFF3F3F46u)
```

线色。

#### `Separator::MeasureOverride`（方法）

```cpp
UiSize MeasureOverride(const UiSize& available) override
```

函数 `MeasureOverride`：按参数完成对应操作。

- 参数 `available`：输入参数 `available`。
- 返回：操作结果。
#### `Separator::OnRender`（方法）

```cpp
void OnRender(RenderContext& context) override
```

函数 `OnRender`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `Separator::ApplyThemeSurface`（方法）

```cpp
void ApplyThemeSurface(const Drawing::Color&, const Drawing::Color& border, const Drawing::Color&) override
```

函数 `ApplyThemeSurface`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Drawing::Color&`。
- 参数 `border`：输入参数 `border`。
- 参数 `arg3`：输入参数 `const Drawing::Color&`。
- 返回：操作结果。
#### `Make`（方法）

```cpp
T* Make(Args&&... arguments)
```

创建并初始化任意控件（所有权交给调用方/父容器）。

#### `Text`（方法）

```cpp
inline TextBlock* Text(String text)
```

创建文本块。

- 参数 `text`：文本。
- 返回：文本块。
#### `Action`（方法）

```cpp
inline Button* Action(String text, Delegate<void(Button&)> handler)
```

创建按钮并挂点击回调。

- 参数 `text`：按钮文本。
- 参数 `handler`：点击回调。
- 返回：按钮。
#### `Stack`（方法）

```cpp
inline StackPanel* Stack( std::initializer_list<UiElement*> children, Int32 spacing = 0, bool vertical = true)
```

创建横向/纵向堆叠面板并接管传入子元素。

- 参数 `children`：子元素列表。
- 参数 `spacing`：间距。
- 参数 `vertical`：true = 纵向。
- 返回：面板。
#### `Table`（方法）

```cpp
inline Grid* Table(Int32 columnCount, std::initializer_list<UiElement*> children, Int32 columnSpacing = 0, Int32 rowSpacing = 0)
```

创建表格面板并按列数自动分配单元格。

- 参数 `columnCount`：列数（≥1）。
- 参数 `children`：子元素（按行优先顺序）。
- 参数 `columnSpacing`：列间距。
- 参数 `rowSpacing`：行间距。
- 返回：表格面板。
#### `Scroll`（方法）

```cpp
inline ScrollViewer* Scroll(UiElement* child)
```

创建滚动面板并接管子元素。

- 参数 `child`：子元素。
- 返回：滚动面板。
#### `Split`（方法）

```cpp
inline SplitView* Split(UiElement* pane, UiElement* content)
```

创建侧边栏并接管侧边与内容。

- 参数 `pane`：侧边元素。
- 参数 `content`：内容元素。
- 返回：侧边栏。
#### `Navigation`（方法）

```cpp
inline NavigationView* Navigation( std::initializer_list<std::pair<String, UiElement*>> items, Int32 paneLength = 180)
```

创建导航视图并批量添加页面。

- 参数 `items`：标题与页面的配对（页面所有权转移）。
- 参数 `paneLength`：侧栏宽度。
- 返回：导航视图。
#### `Box`（方法）

```cpp
inline Border* Box( UiElement* child, Drawing::Color background = Drawing::Color::Empty)
```

创建带背景的边框容器并接管子元素。

- 参数 `child`：子元素。
- 参数 `background`：背景色。
- 返回：边框容器。
## ASL/Gui/GuiXaml.h

#### `XamlBinding`（类型）

```cpp
class XamlBinding final {
```

一条 XAML 数据绑定：源属性变化时重新写回控件属性。

#### `XamlBinding::XamlBinding`（方法）

```cpp
XamlBinding(XamlContext& context, UiElement& target, String property, ObservableObject& source, String path, bool twoWay = false) : context(context), target(&target), property(std::move(property)), source(&source), path(std::move(path))
```

构造 `XamlBinding`：按参数初始化实例。

- 参数 `context`：输入参数 `context`。
- 参数 `target`：输入参数 `target`。
- 参数 `property`：输入参数 `property`。
- 参数 `source`：输入参数 `source`。
- 参数 `path`：输入参数 `path`。
- 参数 `twoWay`：输入参数 `twoWay`。
#### `XamlBinding::~XamlBinding`（方法）

```cpp
~XamlBinding()
```

函数 `~XamlBinding`：按参数完成对应操作。

- 返回：操作结果。
#### `XamlBinding::XamlBinding`（方法）

```cpp
XamlBinding(const XamlBinding&)
```

构造 `XamlBinding`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const XamlBinding&`。
#### `XamlBinding::operator`（方法）

```cpp
XamlBinding& operator=(const XamlBinding&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const XamlBinding&`。
- 返回：操作结果。
#### `XamlBinding::Property`（方法）

```cpp
const String& Property() const noexcept
```

函数 `Property`：按参数完成对应操作。

- 返回：操作结果。
#### `XamlBinding::Path`（方法）

```cpp
const String& Path() const noexcept
```

函数 `Path`：按参数完成对应操作。

- 返回：操作结果。
#### `XamlBinding::Target`（方法）

```cpp
UiElement* Target() const noexcept
```

函数 `Target`：按参数完成对应操作。

- 返回：操作结果。
#### `XamlBinding::Refresh`（方法）

```cpp
void Refresh()
```

函数 `Refresh`：按参数完成对应操作。

- 返回：操作结果。
#### `TryParseBindingEx`（方法）

```cpp
inline bool TryParseBindingEx(const String& text, String& path, bool& twoWay)
```

解析 {Binding Path} / {Binding Path=X, Mode=TwoWay}。

- 参数 `text`：属性值。
- 参数 `path`：输出属性名。
- 参数 `twoWay`：输出是否双向。
- 返回：是绑定表达式返回 true。
#### `TryParseBinding`（方法）

```cpp
inline bool TryParseBinding(const String& text, String& path)
```

解析 {Binding Path}（单向）。

#### `XamlContext`（类型）

```cpp
struct XamlContext final {
```

类型 `XamlContext`：职责与用法见下列公开成员。

#### `XamlContext::DataContext`（字段）

```cpp
ObservableObject* DataContext = nullptr
```

数据绑定源（{Binding X} 从这里读取）。

#### `XamlContext::Bindings`（字段）

```cpp
std::vector<Memory::SharedPointer<XamlBinding>> Bindings
```

本上下文创建的绑定（生命周期与上下文一致）。

#### `XamlContext::Commands`（字段）

```cpp
Collections::Dictionary<String, GuiCommand> Commands
```

命令表：XAML 的 Command="名字" 从这里取函数。

#### `XamlContext::RegisterCommand`（方法）

```cpp
bool RegisterCommand(String name, GuiCommand command)
```

注册可绑定函数。

- 参数 `name`：命令名。
- 参数 `command`：命令。
- 返回：成功返回 true。
#### `XamlContext::Resources`（字段）

```cpp
ResourceDictionary* Resources = nullptr
```

解析期使用的资源字典（可为空）。

#### `XamlContext::Styles`（字段）

```cpp
StyleSheet* Styles = nullptr
```

解析期使用的样式表（可为空）。

#### `XamlContext::ThemeStyles`（字段）

```cpp
ThemeStyleSet* ThemeStyles = nullptr
```

亮/暗双套样式（解析 <Styles Theme="..."/> 时使用）。

#### `XamlContext::BasePath`（字段）

```cpp
String BasePath
```

外链样式文件的相对基准目录。

#### `XamlContext::Errors`（字段）

```cpp
Collections::List<String> Errors
```

解析/应用过程中收集的错误信息。

#### `XamlContext::StrictProperties`（字段）

```cpp
bool StrictProperties = true
```

是否把未知属性当作错误（默认 true）。

#### `XamlContext::EventBinding`（类型）

```cpp
struct EventBinding {
```

解析期记录的事件绑定（控件 + 处理器名）。

#### `XamlContext::EventBinding::Element`（字段）

```cpp
UiElement* Element = nullptr
```

字段 `Element`：保存所属类型的状态。

#### `XamlContext::EventBinding::Handler`（字段）

```cpp
String Handler
```

字段 `Handler`：保存所属类型的状态。

#### `XamlContext::EventBinding::Event`（字段）

```cpp
String Event
```

字段 `Event`：保存所属类型的状态。

#### `XamlContext::EventBindings`（字段）

```cpp
Collections::List<EventBinding> EventBindings
```

待绑定的事件列表。

#### `XamlContext::LayoutHint`（类型）

```cpp
struct LayoutHint {
```

子元素附着到父容器后才生效的布局提示（Grid/Dock/Canvas）。

#### `XamlContext::LayoutHint::Column`（字段）

```cpp
SizeType Column
```

Grid 单元格。

#### `XamlContext::LayoutHint::Row`（字段）

```cpp
SizeType Row
```

字段 `Row`：保存所属类型的状态。

#### `XamlContext::LayoutHint::ColumnSpan`（字段）

```cpp
SizeType ColumnSpan = 1
```

字段 `ColumnSpan`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RowSpan`（字段）

```cpp
SizeType RowSpan = 1
```

字段 `RowSpan`：保存所属类型的状态。

#### `XamlContext::LayoutHint::HasCell`（字段）

```cpp
bool HasCell = false
```

是否显式给了 Grid 单元格。

#### `XamlContext::LayoutHint::Dock`（字段）

```cpp
UiDock Dock = UiDock::Left
```

DockPanel 停靠方向。

#### `XamlContext::LayoutHint::HasDock`（字段）

```cpp
bool HasDock = false
```

是否显式给了 Dock。

#### `XamlContext::LayoutHint::Left`（字段）

```cpp
Int32 Left
```

Canvas 坐标。

#### `XamlContext::LayoutHint::Top`（字段）

```cpp
Int32 Top
```

字段 `Top`：保存所属类型的状态。

#### `XamlContext::LayoutHint::HasLeft`（字段）

```cpp
bool HasLeft = false
```

字段 `HasLeft`：保存所属类型的状态。

#### `XamlContext::LayoutHint::HasTop`（字段）

```cpp
bool HasTop = false
```

字段 `HasTop`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpLeft`（字段）

```cpp
bool RpLeft = false
```

RelativePanel 与面板边缘对齐。

#### `XamlContext::LayoutHint::RpTop`（字段）

```cpp
bool RpTop = false
```

字段 `RpTop`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpRight`（字段）

```cpp
bool RpRight = false
```

字段 `RpRight`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpBottom`（字段）

```cpp
bool RpBottom = false
```

字段 `RpBottom`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpRightOf`（字段）

```cpp
String RpRightOf
```

RelativePanel 相对兄弟关系（按名字）。

#### `XamlContext::LayoutHint::RpBelow`（字段）

```cpp
String RpBelow
```

字段 `RpBelow`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpLeftOf`（字段）

```cpp
String RpLeftOf
```

字段 `RpLeftOf`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpAbove`（字段）

```cpp
String RpAbove
```

字段 `RpAbove`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpAlignLeftWith`（字段）

```cpp
String RpAlignLeftWith
```

RelativePanel 与兄弟元素边对齐。

#### `XamlContext::LayoutHint::RpAlignTopWith`（字段）

```cpp
String RpAlignTopWith
```

字段 `RpAlignTopWith`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpAlignRightWith`（字段）

```cpp
String RpAlignRightWith
```

字段 `RpAlignRightWith`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpAlignBottomWith`（字段）

```cpp
String RpAlignBottomWith
```

字段 `RpAlignBottomWith`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpAlignHorizontalCenterWith`（字段）

```cpp
String RpAlignHorizontalCenterWith
```

字段 `RpAlignHorizontalCenterWith`：保存所属类型的状态。

#### `XamlContext::LayoutHint::RpAlignVerticalCenterWith`（字段）

```cpp
String RpAlignVerticalCenterWith
```

字段 `RpAlignVerticalCenterWith`：保存所属类型的状态。

#### `XamlContext::LayoutHints`（字段）

```cpp
std::unordered_map<const UiElement*, LayoutHint> LayoutHints
```

元素 → 布局提示。

#### `XamlContext::PendingSelection`（字段）

```cpp
std::unordered_map<const UiElement*, Int32> PendingSelection
```

元素 → 待应用的选中下标（属性先于子项解析）。

#### `XamlContext::HintFor`（方法）

```cpp
LayoutHint& HintFor(const UiElement* element)
```

取（必要时创建）元素的布局提示。

- 参数 `element`：子元素。
- 返回：提示引用。
#### `XamlContext::Bind`（方法）

```cpp
bool Bind(UiElement& element, const String& property, const String& path, bool twoWay = false)
```

建立一条数据绑定（需要 DataContext）。

- 参数 `element`：目标控件。
- 参数 `property`：目标属性名。
- 参数 `path`：源属性名。
- 返回：成功返回 true。
#### `XamlContext::Error`（方法）

```cpp
void Error(String message)
```

追加一条错误。

- 参数 `message`：错误文本。
#### `XamlContext::HasErrors`（方法）

```cpp
bool HasErrors() const noexcept
```

是否有错误。

#### `XamlEventRegistry`（类型）

```cpp
class XamlEventRegistry {
```

XAML 事件处理器注册表（Click / Checked 等）。

#### `XamlEventRegistry::Handler`（别名）

```cpp
using Handler = std::function<void(UiElement&)>
```

处理器签名。

#### `XamlEventRegistry::Register`（方法）

```cpp
static bool Register(const String& name, Handler handler)
```

注册处理器（同名覆盖）。

- 参数 `name`：XAML 中写的处理器名。
- 参数 `handler`：回调。
- 返回：成功返回 true。
#### `XamlEventRegistry::Invoke`（方法）

```cpp
static bool Invoke(const String& name, UiElement& element)
```

触发处理器。

- 参数 `name`：处理器名。
- 参数 `element`：事件源控件。
- 返回：找到并返回 true。
#### `XamlEventRegistry::IsRegistered`（方法）

```cpp
static bool IsRegistered(const String& name)
```

是否已注册。

#### `XamlElementFactory`（类型）

```cpp
class XamlElementFactory {
```

控件工厂：XAML 元素名 → UiElement。

#### `XamlElementFactory::Factory`（别名）

```cpp
using Factory = std::function<UiElement*()>
```

工厂函数类型。

#### `XamlElementFactory::Register`（方法）

```cpp
static bool Register(const String& name, Factory factory)
```

注册元素名（同名覆盖）。

- 参数 `name`：XAML 元素名（不带命名空间前缀）。
- 参数 `factory`：工厂函数。
- 返回：成功返回 true。
#### `XamlElementFactory::IsRegistered`（方法）

```cpp
static bool IsRegistered(const String& name)
```

是否已注册。

- 参数 `name`：元素名。
#### `XamlElementFactory::Create`（方法）

```cpp
static UiElement* Create(const String& name)
```

构造控件；未知名字返回 nullptr。

- 参数 `name`：元素名。
- 返回：新控件（所有权归调用方）。
#### `XamlElementFactory::Count`（方法）

```cpp
static SizeType Count()
```

注册数量。

#### `XamlElementFactory::EnsureBuiltins`（方法）

```cpp
static void EnsureBuiltins()
```

注册内置控件工厂（首次使用时）。

#### `XamlPropertyBinder`（类型）

```cpp
class XamlPropertyBinder {
```

XAML 属性 setter：属性名 + 字符串值 → 控件字段。

#### `XamlPropertyBinder::Setter`（别名）

```cpp
using Setter = std::function<bool(UiElement&, const String&, XamlContext&)>
```

setter 类型。

#### `XamlPropertyBinder::Register`（方法）

```cpp
static bool Register(const String& name, Setter setter)
```

注册属性 setter（同名覆盖）。

- 参数 `name`：属性名（不带命名空间前缀）。
- 参数 `setter`：setter。
- 返回：成功返回 true。
#### `XamlPropertyBinder::IsRegistered`（方法）

```cpp
static bool IsRegistered(const String& name)
```

是否已注册。

#### `XamlPropertyBinder::Apply`（方法）

```cpp
static bool Apply(const String& name, UiElement& element, const String& value, XamlContext& context)
```

应用一个属性。

- 参数 `name`：属性名。
- 参数 `element`：目标控件。
- 参数 `value`：属性值。
- 参数 `context`：加载上下文。
- 返回：成功返回 true。
#### `XamlPropertyBinder::ParseBool`（方法）

```cpp
static bool ParseBool(const String& text)
```

解析布尔文本（True/true/1）。

#### `XamlPropertyBinder::ResolveFont`（方法）

```cpp
static void ResolveFont(UiElement& element)
```

按控件 FontFamily/FontSize/FontStyle 解析字体实例。

- 参数 `element`：目标元素。
#### `XamlPropertyBinder::ParseHorizontal`（方法）

```cpp
static bool ParseHorizontal(const String& text, UiHorizontalAlignment& output)
```

解析水平对齐文本。

#### `XamlPropertyBinder::ParseVertical`（方法）

```cpp
static bool ParseVertical(const String& text, UiVerticalAlignment& output)
```

解析垂直对齐文本。

#### `XamlPropertyBinder::ParseInt`（方法）

```cpp
static Int32 ParseInt(const String& text, Int32 fallback = 0)
```

解析整数，失败返回 fallback。

- 参数 `text`：文本。
- 参数 `fallback`：回退值。
- 返回：整数。
#### `XamlPropertyBinder::ParseFloat`（方法）

```cpp
static Float32 ParseFloat(const String& text, Float32 fallback = 0.0f)
```

解析浮点数。

#### `XamlPropertyBinder::ParseDock`（方法）

```cpp
static UiDock ParseDock(const String& text)
```

解析 DockPanel 停靠方向。

- 参数 `text`：文本。
- 返回：停靠方向；无法识别时按 Left。
#### `XamlPropertyBinder::ParseColor`（方法）

```cpp
static bool ParseColor(const String& text, Drawing::Color& output)
```

解析颜色（#RGB / #RRGGBB / #AARRGGBB 与常见命名）。

- 参数 `text`：颜色文本。
- 参数 `output`：颜色。
- 返回：解析成功返回 true。
#### `XamlPropertyBinder::ParseThickness`（方法）

```cpp
static bool ParseThickness(const String& text, UiThickness& output)
```

解析四边厚度（"1" 或 "1,2,3,4"）。

#### `XamlPropertyBinder::EnsureBuiltins`（方法）

```cpp
static void EnsureBuiltins()
```

注册内置属性 setter（首次使用时）。

#### `ApplyXamlProperty`（方法）

```cpp
inline bool ApplyXamlProperty(UiElement& element, const String& name, const String& value, XamlContext& context)
```

把一个 XAML 属性setter应用到元素。

#### `XamlLoader`（类型）

```cpp
class XamlLoader final {
```

XAML 加载器：把 XAML 文本变成 UiElement 树。

#### `XamlLoader::XamlLoader`（方法）

```cpp
XamlLoader()
```

构造 `XamlLoader`：按参数初始化实例。

#### `XamlLoader::Load`（方法）

```cpp
static UiElement* Load(const String& xaml, XamlContext& context)
```

解析 XAML 并返回根元素（所有权归调用方）。

- 参数 `xaml`：XAML 文本。
- 参数 `context`：上下文（错误会写回这里）。
- 返回：成功返回根元素；失败返回 nullptr。
#### `XamlLoader::ApplyFile`（方法）

```cpp
static bool ApplyFile(const String& path, UiSurface& surface, XamlContext& context)
```

解析 XAML 并挂到表面上。

- 参数 `xaml`：XAML 文本。
- 参数 `surface`：目标表面。
- 参数 `context`：上下文。
- 参数 `path`：文件路径。
- 返回：成功返回 true。
#### `XamlLoader::Apply`（方法）

```cpp
static bool Apply(const String& xaml, UiSurface& surface, XamlContext& context)
```

函数 `Apply`：按参数完成对应操作。

- 参数 `xaml`：输入参数 `xaml`。
- 参数 `surface`：输入参数 `surface`。
- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
## ASL/Gui/LayoutPerfKernels.h

#### `LayoutPerfKernels`（类型）

```cpp
class LayoutPerfKernels final {
```

布局数值窗口与缩放内核。

#### `LayoutPerfKernels::LayoutPerfKernels`（方法）

```cpp
LayoutPerfKernels()
```

静态类，禁止实例化。

#### `LayoutPerfKernels::LayoutPerfKernelsSlidingSum`（方法）

```cpp
static void LayoutPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `LayoutPerfKernels::LayoutPerfKernelsPrefixSum`（方法）

```cpp
static void LayoutPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `LayoutPerfKernels::LayoutPerfKernelsTrailingZeros64`（方法）

```cpp
static int LayoutPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
## ASL/Gui/UiHtmlGenerator.h

#### `UiHtmlGenerator`（类型）

```cpp
class UiHtmlGenerator final {
```

UI 控件树 → HTML。

#### `UiHtmlGenerator::UiHtmlGenerator`（方法）

```cpp
UiHtmlGenerator()
```

构造 `UiHtmlGenerator`：按参数初始化实例。

#### `UiHtmlGenerator::Generate`（方法）

```cpp
static String Generate(UiRuntime& runtime, Float32 width, Float32 height, StringView title = StringView("ASL UI"))
```

生成 HTML 文本。

## ASL/Gui/UiRuntime.h

#### `UiRuntime`（类型）

```cpp
class UiRuntime final {
```

轻量 UI 运行时。

#### `UiRuntime::UiRuntime`（方法）

```cpp
UiRuntime()
```

构造 `UiRuntime`：按参数初始化实例。

#### `UiRuntime::UiRuntime`（方法）

```cpp
explicit UiRuntime(CodeDom::UiMarkupDocument document) : document_(std::move(document))
```

接管一个已构建的标记文档。

#### `UiRuntime::SetDocument`（方法）

```cpp
bool SetDocument(CodeDom::UiMarkupDocument document)
```

替换文档并清空动作绑定。

#### `UiRuntime::Root`（方法）

```cpp
Graphics::Ui::UiElement* Root() const noexcept
```

根控件。

#### `UiRuntime::Find`（方法）

```cpp
Graphics::Ui::UiElement* Find(StringView name) const noexcept
```

按 name 查找控件（有序索引 + 二分，零分配）。

- 说明：原先每次查找线性扫描 document_.Names：64 个控件时实测 57ns/次， 脚本驱动的界面每帧要做几十次 SetText/Find，累计可观。改为在 设置文档时建一份按名字排序的索引，查找变成 O(log n) 的 string_view 比较，不构造临时字符串。
#### `UiRuntime::Layout`（方法）

```cpp
void Layout(Float32 width, Float32 height)
```

执行一次布局。

#### `UiRuntime::HitTest`（方法）

```cpp
Graphics::Ui::UiElement* HitTest(Float32 x, Float32 y) noexcept
```

命中测试，返回最深元素。

#### `UiRuntime::IsChecked`（方法）

```cpp
bool IsChecked(StringView name) const
```

读取 CheckBox 勾选状态（类型不符返回 false）。

#### `UiRuntime::GetValue`（方法）

```cpp
Float32 GetValue(StringView name) const
```

读取 Slider / ProgressBar 的数值（类型不符返回 0）。

#### `UiRuntime::Bind`（方法）

```cpp
void Bind(StringView name, std::function<void()> action)
```

按 name 绑定动作。

#### `UiRuntime::Invoke`（方法）

```cpp
bool Invoke(StringView name)
```

按 name 触发动作。

#### `UiRuntime::ClickAt`（方法）

```cpp
bool ClickAt(Float32 x, Float32 y)
```

在坐标处点击：命中元素有绑定动作时触发。

#### `UiRuntime::Text`（方法）

```cpp
String Text(StringView name) const
```

读取文本（TextBlock / Button / TextBox）。

#### `UiRuntime::SetText`（方法）

```cpp
bool SetText(StringView name, StringView text)
```

设置文本（TextBlock / Button / TextBox）。

#### `UiRuntime::SetChecked`（方法）

```cpp
bool SetChecked(StringView name, bool value)
```

设置勾选状态（CheckBox）。

#### `UiRuntime::SetValue`（方法）

```cpp
bool SetValue(StringView name, Float32 value)
```

设置数值（Slider / ProgressBar）。

## ASL/Gui/UiScriptBinding.h

#### `UiScriptBinding`（类型）

```cpp
class UiScriptBinding final {
```

脚本驱动的 UI 动作绑定。

#### `UiScriptBinding::UiScriptBinding`（方法）

```cpp
UiScriptBinding()
```

构造 `UiScriptBinding`：按参数初始化实例。

#### `UiScriptBinding::Attach`（方法）

```cpp
bool Attach(UiRuntime& runtime, StringView actionName, StringView source, StringView outputName, StringView resultVariable = StringView("result"), SizeType stepLimit = 1000000)
```

编译脚本并绑定到 actionName，结果写入 outputName 控件。

- 参数 `runtime`：已构建文档的运行时。
- 参数 `actionName`：触发动作的控件 name。
- 参数 `source`：TypedScript 源码。
- 参数 `outputName`：接收结果的控件 name（可为空 = 不写控件）。
- 参数 `resultVariable`：结果变量名，默认 result。
- 参数 `stepLimit`：单次执行步数上限。
#### `UiScriptBinding::LastSucceeded`（方法）

```cpp
bool LastSucceeded() const noexcept
```

最后一次执行是否成功。

#### `UiScriptBinding::Diagnostic`（方法）

```cpp
const Scripting::TsDiagnostic& Diagnostic() const noexcept
```

编译期诊断。

#### `UiScriptBinding::Execute`（方法）

```cpp
bool Execute()
```

手动执行一次（便于测试与无 UI 场景）。

## ASL/Gui/WebAppHost.h

#### `WebAppHost`（类型）

```cpp
class WebAppHost final {
```

轻量应用宿主。

#### `WebAppHost::WebAppHost`（方法）

```cpp
WebAppHost()
```

构造并注册 ui.* 宿主函数。

#### `WebAppHost::Load`（方法）

```cpp
bool Load(StringView markupSource, Float32 width, Float32 height)
```

加载标记并完成首次布局。

#### `WebAppHost::RunMainScript`（方法）

```cpp
bool RunMainScript(StringView source, Scripting::ScriptLanguage language = Scripting::ScriptLanguage::JavaScript)
```

执行一段主脚本（通常用于初始化控件）。

#### `WebAppHost::BindAction`（方法）

```cpp
bool BindAction(StringView controlName, StringView script)
```

把事件片段绑定到控件 name。

#### `WebAppHost::BindHandler`（方法）

```cpp
bool BindHandler(StringView controlName, StringView scriptSource)
```

把脚本闭包绑定成控件事件处理器。

- 说明：源码的最后表达式可以是箭头函数（推荐）： `() => { uiSetNumber("count", uiGetNumber("count") + 1); }`； 也可以定义 `function handler()` 或 `let handler = ...`， 宿主按 handler / onClick / 最后表达式 的顺序取函数值。 与 BindAction 的区别：处理器是**闭包**，可在多次点击间持有捕获状态， 且宿主与脚本之间是真正的函数值互操作，而不是每次重跑一段源码。
#### `WebAppHost::ClickAt`（方法）

```cpp
bool ClickAt(Float32 x, Float32 y)
```

在坐标处点击并派发动作。

#### `WebAppHost::Snapshot`（方法）

```cpp
String Snapshot(StringView title = StringView("ASL App"))
```

导出 HTML 快照（用于评审 / 回归）。

#### `WebAppHost::Runtime`（方法）

```cpp
UiRuntime& Runtime() noexcept
```

控件树运行时。

#### `WebAppHost::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次错误。

#### `WebAppHost::Log`（方法）

```cpp
const String& Log() const noexcept
```

脚本 print 的累积输出。
