# GUI 子系统

`ASL/Gui` 约 50 个头文件、116 个控件类，是库内最大的子系统。设计目标是：
**XAML 可声明、C++ 可组合、像素级可控、无外部依赖**。

## 1. 入口与最小程序

```cpp
#include "ASL/Gui/GuiXaml.h"

using namespace ASL;
using namespace ASL::Gui;

int main()
{
    UiSurface surface(640, 400);
    XamlContext context;
    if (!XamlLoader::Apply(String(
            "<StackPanel Spacing=\"8\" Padding=\"12\">"
            "  <TextBlock Text=\"Hello ASL\" FontSize=\"20\"/>"
            "  <Button Text=\"确定\"/>"
            "</StackPanel>"), surface, context))
    {
        return 1;
    }
    surface.Render();          // 软件光栅化到帧缓冲
}
```

- `UiSurface`：根元素 + 帧缓冲 + 布局驱动 + 输入路由。
- `XamlContext`：名字、事件、资源、数据上下文、布局提示、绑定表。
- `surface.SetRoot(element)`：C++ 直接建树；`XamlLoader::Apply` 也可直接装载。

## 2. 布局

| 面板 | 行为 |
|---|---|
| `StackPanel` | 纵向/横向堆叠，`Spacing` |
| `Grid` | 像素/星号/自动行列，`RowSpacing` / `ColumnSpacing`，`SharedSizeGroup` 跨网格共享列宽/行高 |
| `DockPanel` | 按顺序停靠，`LastChildFill` |
| `Canvas` | 绝对坐标 |
| `WrapPanel` | 折行，`ItemWidth` / `ItemHeight` 固定格 |
| `UniformGrid` | 等分网格，`Rows` / `Columns` |
| `RelativePanel` | 面板四边对齐 + 兄弟相对定位/边对齐/中心对齐 |
| `SplitView` | 侧边 + 内容，Inline/Overlay/Compact 四种模式 |
| `NavigationView` | 侧栏条目 + 当前页，分组标题、页脚、折叠 |
| `TwoPaneView` | 双窗格自适应：宽屏并排 / 高屏上下 / 窄屏单窗格 |
| `AspectRatioPanel` | 固定宽高比 |
| `OverlayPanel` / `PercentPanel` | 叠层、百分比布局 |

共享尺寸组：

```xml
<Grid>
  <Grid.ColumnDefinitions>
    <ColumnDefinition Width="Auto" SharedSizeGroup="labels"/>
    <ColumnDefinition Width="*"/>
  </Grid.ColumnDefinitions>
  <TextBlock Text="用户名" Grid.Column="0"/>
</Grid>
```

`UiSurface::Render` 在布局前扫描全部 Grid，按组取最大列宽/行高再参与分配。
探测尺寸可用 `Grid::SharedSizeProbeWidth/Height` 调整。

## 3. 控件分类（节选）

- **文本**：`TextBlock`、`WrappedText`、`EllipsisText`、`RichTextBlock`、`Label`、`MarqueeText`
- **按钮**：`Button`、`RepeatButton`、`ToggleButton`、`IconButton`、`Hyperlink`
- **输入**：`TextBox`、`PasswordBox`、`NumericUpDown`、`ComboBox`、`AutoCompleteTextBox`、`DatePicker`、`TimePicker`、`Slider`、`Switch`、`CheckBox`、`RadioButton`、`RatingControl`
- **选择**：`ListBox`、`ListView`、`TreeView`、`DataGrid`、`TabControl`、`SegmentedControl`、`Calendar`
- **容器**：`Border`、`Expander`、`GroupBox`、`ScrollViewer`、`Viewbox`、`Frame`、`PopupMenu`、`ContextMenu`、`ToolBar`、`MenuBar`、`StatusBar`
- **信息**：`ProgressBar`、`ProgressRing`、`Badge`、`InfoBar`、`Toast`、`ToolTip`、`Skeleton`、`StepIndicator`、`BreadcrumbBar`、`PropertyGrid`
- **WinUI 补充**：`PipsPager`、`DropDownButton`、`ItemsRepeater`（虚拟化）、`TeachingTip`、`TwoPaneView`、`InfoBadge`、`NumberBox`、`TabView`、`CommandBar`、`SelectorBar`、`RadioButtons`、`AnnotatedScrollBar`、`FlipView`、`ViewSwitcher`、`ColorSpectrum`、`MasonryPanel`、`VirtualizingStackPanel`、`ItemsView`、`SwipeControl`、`ToggleSplitButton`、`ParallaxView`、`RefreshContainer`、`Pivot`、`Carousel`、`Accordion`、`CommandPalette`、`DockingManager`、`SelectableTextBlock`、`ContentDialog`
- **图表**：`LineChart`、`BarChart`、`StackedBarChart`、`Pie` 系（`DonutChart`）、`ScatterPlot`、`Heatmap`、`Treemap`、`GanttChart`、`GaugeChart`、`Sparkline` 等

## 4. XAML

- 属性：`Text="..."`、`Width="120"`、`Background="#FF202020"`、枚举名直接写。
- 附加属性：`Grid.Row/Column/RowSpan/ColumnSpan`、`DockPanel.Dock`、`Canvas.Left/Top`、
  `RelativePanel.*`、`SplitView.DisplayMode`。
- 属性元素：`<Grid.ColumnDefinitions>`、`<SplitView.DisplayMode>`、`<Styles>`。
- 事件：`Click="HandlerName"`，由 `XamlContext.EventHandlers` 或代码注册解析。
- 资源与主题：`<Styles Theme="Dark">`、`ResourceDictionary`、`StyleSheet`。
- 数据绑定：`Text="{Binding Name, Mode=TwoWay}"`；`IsPaneOpen` 等布尔属性同样支持双向。

## 5. 绑定与命令

```cpp
ObservableValue<String> name(String("ASL"));
TextBlock label;
BindingGroup group;
group.BindText(name, label);          // 单向
group.BindText(name, textBox, BindingMode::TwoWay);

RelayCommand save([]{ /* ... */ }, []{ return true; });
Button button;
group.BindCommand(button, save);
```

- `Binding<T>`：`ObservableValue` ↔ `ObservableValue`。
- `ControlBinding<T>`：`ObservableValue` ↔ 控件属性，支持校验（`BindTextWithValidation`）。
- `CommandBinding`：按钮点击 → 命令，命令 `CanExecuteChanged` → 按钮 `IsEnabled`。
- 所有绑定都跟踪源/目标存活状态，任一方先销毁都不会悬垂回调。

## 6. 主题与样式

- `GuiTheme::FluentDark()` / `FluentLight()`：调色板 + 控件默认样式。
- `StyleSheet`：按类型/StyleKey/Name 匹配，specificity 依次为 Key 4 / Name 2 / Type 1。
- 触发器：`TriggeredElement`、样式属性注册表 `GuiStylePropertyRegistry`。
- 自定义属性：`GuiStylePropertyRegistry::Register("MyProp", setter)`，同名注册会覆盖。

## 7. 输入、焦点与键盘

- 鼠标/键盘/滚轮事件从 `UiSurface` 路由到命中元素并冒泡。
- Tab 焦点遍历由 `UiSurface::MoveFocus` 处理；`IsTabStop` 控制是否参与。
- `IsKeyboardFocused` + `ShowFocusVisual` 时绘制焦点轮廓；覆写 `RenderSelfAndChildren`
  的容器要自行补画。
- `TabControl`：Left/Right/Home/End/Ctrl+Tab，跳过折叠与**禁用**标签。
- `NavigationView`：Up/Down/Home/End 切页并跳过分组标题，Escape 折叠、Right 展开。
- `SplitView`：Escape 折叠、Enter 展开。

## 8. 渲染与后端

- 默认软件光栅化：`RenderContext` 提供矩形、圆角、渐变、文本、裁剪、透明度。
- 局部重绘：脏矩形合并，只重画变化区域。
- GPU 后端：D3D11 / D3D12 / OpenGL / Vulkan，通过 `IGuiRenderBackend` 接入。
- 文本度量由 `GuiFontMetrics` 统一，布局与绘制必须使用同一套度量。

## 9. C++ 组合器

```cpp
auto* panel = Ui::Stack({
    Ui::Text("标题"),
    Ui::Action("确定", [](Button&) { /* ... */ }),
    Ui::Table(2, {Ui::Text("A"), Ui::Text("B")}, 8, 4)
}, 6);
```

- `Ui::Make<T>`、`Text`、`Action`、`Stack`、`Box`、`Table`、`Scroll`、`Split`、`Navigation`。
- 传入的子元素所有权转移给容器，调用方不要再释放。

## 10. WinUI 补充控件

| 控件 | 关键属性 | 行为 |
|---|---|---|
| `PipsPager` | `NumberOfPages`、`SelectedPageIndex`、`Orientation`、`WrapAround` | 圆点点击/方向键/Home/End 切页，越界环绕 |
| `TwoPaneView` | `Pane1Length`、`MinWideModeWidth`、`MinTallModeHeight`、`Priority` | 按可用尺寸自动进入 Wide/Tall/Narrow；窄屏只显示优先窗格 |
| `DropDownButton` | `Items`、`IsOpen`、`SelectedIndex`、`MenuMinWidth` | 点击展开菜单，选中项回填 `Text`；Up/Down/Enter/Escape 键盘操作 |
| `ItemsRepeater` | `ItemCount`、`ItemHeight`、`ScrollOffset`、`ItemTemplate` | 只渲染可视行；滚轮/上下键/PageUp/PageDown/Home/End；自动滚动到选中项 |
| `TeachingTip` | `Title`、`Subtitle`、`Target`、`Placement`、`IsOpen` | 相对目标四向定位；关闭按钮与 Escape 关闭 |
| `DockingManager` / `DockPane` | `Edge`、`EdgeSize`、`SplitterThickness`、`ActivePane` | 四边停靠 + 中央区；拖动分隔条改尺寸，点击窗格激活，关闭按钮发 `Closing` |
| `SelectableTextBlock` | `Text`、`SelectionStart`、`SelectionLength`、`CopyRequested` | 只读文本拖选高亮，Ctrl+C 发复制通知，Escape 清空，XAML 可绑定 Text |
| `ContentDialog` | `Title`、`IsOpen`、`PrimaryButtonText`、`DialogResult` | 模态遮罩 + 标题/内容/三按钮，Show/Hide 返回结果，Enter/Escape 快捷操作 |
| `ContentDialog` | `Title`、`IsOpen`、`PrimaryButtonText`、`DialogResult` | 模态遮罩 + 标题/内容/三按钮，Show/Hide 返回结果，Enter/Escape 快捷操作 |
| `SelectableTextBlock` | `Text`、`SelectionStart`、`SelectionLength`、`CopyRequested` | 只读文本拖选高亮，Ctrl+C 发复制通知，Escape 清空，XAML 可绑定 Text |
| `DockingManager` / `DockPane` | `Edge`、`EdgeSize`、`SplitterThickness`、`ActivePane` | 四边停靠 + 中央区；拖动分隔条改尺寸，点击窗格激活，关闭按钮发 `Closing` |
| `InfoBadge` | `Value`、`BadgeColor`、`TextColor`、`DotSize`、`MaxDisplayValue` | 负值显示圆点，超过上限显示 `99+`；圆角底色 + 居中数字 |
| `NumberBox` | `Value`、`Minimum`、`Maximum`、`Step`、`DecimalPlaces`、`Suffix`、`IsWrap` | 值钳制/步进/环绕；上下按钮、方向键、PageUp/PageDown、Home/End 与滚轮 |
| `TabView` | `Items`、`SelectedIndex`、`IsClosable`、`IsAddable` | 可关闭标签条 + 加号；左右/Home/End 切换、Delete 关闭；点击关闭按钮与空白区分发 |
| `CommandBar` | `PrimaryItems`、`SecondaryItems`、`IsOverflowOpen` | 主要命令 + 溢出菜单；鼠标/左右键/Enter/Esc；禁用项不触发回调 |
| `SelectorBar` | `Items`、`SelectedIndex`、`MinItemWidth`、`IndicatorColor` | 等宽分段选择；点击/左右键/Home/End；选中块与底部指示条 |
| `RadioButtons` | `Items`、`SelectedIndex`、`IndicatorSize`、`Spacing` | 单选组；点击/上下键/Home/End/Space；圆环 + 选中圆点 |
| `AnnotatedScrollBar` | `Minimum`、`Maximum`、`Value`、`Annotations` | 垂直滚动条 + 注释刻度；点击轨道/滚轮/方向键/Page/Home/End |
| `FlipView` | `Items`、`SelectedIndex`、`IsLooping`、`ShowNavigation` | 轮播视图；左右按钮/圆点/方向键/Home/End/滚轮，循环或钳制 |
| `ViewSwitcher` | `Items`、`SelectedIndex`、`IsBackButtonVisible`、`IsBackButtonEnabled` | 返回按钮 + 等宽视图项；左右键/Home/End、Backspace 触发返回 |
| `ColorSpectrum` | `Hue`、`Saturation`、`Value`、`HueBarWidth`、`BlockSize` | 饱和度/明度色板 + 色相条；鼠标取色、方向键调色，提供 HSV/ARGB 互转 |
| `MasonryPanel` | `Columns`、`MinColumnWidth`、`ColumnSpacing`、`RowSpacing` | 瀑布流：按最短列放置子元素，列数固定或按最小列宽自动计算 |
| `VirtualizingStackPanel` | `ItemHeight`、`ScrollOffset`、`WheelStep` | 固定行高虚拟化：只排列视口内子元素，滚轮/方向键/Page/Home/End 滚动 |
| `ItemsView` | `ItemCount`、`ItemWidth`、`ItemHeight`、`ColumnSpacing`、`RowSpacing` | 虚拟化 2D 网格；只绘制可视行，选中/点击/方向键/Page/Home/End/滚轮 |
| `SwipeControl` | `StartActions`、`EndActions`、`SwipeThreshold`、`IsOpen` | 左右滑动露出操作按钮；拖动/左右键/Escape/Enter，点击操作后自动收起 |
| `ToggleSplitButton` | `Text`、`IsChecked`、`IsOpen`、`Items`、`SelectedIndex`、`SplitWidth` | 左侧切换按下状态、右侧展开命令菜单；点击/空格/回车/Down/Up/Escape |
| `ParallaxView` | `ScrollOffset`、`ParallaxFactor`、`MaxOffset`、`IsHorizontal`、`WheelStep` | 按滚动偏移比例平移内容形成视差；滚轮/方向键/Page/Home/End |
| `RefreshContainer` | `PullThreshold`、`IndicatorHeight`、`MaxPullDistance`、`IsRefreshing` | 下拉刷新：拖动超过阈值触发、刷新中内容下移、Ctrl+R 发起 |
| `Pivot` | `Items`、`SelectedIndex`、`HeaderHeight`、`ItemMinWidth`、`IsLooping` | 顶部页签导航 + 内容区回调；点击/左右键/Home/End/Page/滚轮 |
| `Carousel` | `Items`、`SelectedIndex`、`ItemWidth`、`ItemHeight`、`SideScalePercent`、`Spacing`、`IsLooping` | 封面流轮播：居中项 + 两侧缩小变暗项；箭头/侧项/滚轮/方向键切换 |
| `Accordion` | `Items`、`ExpandedIndex`、`HeaderHeight`、`IsSingleExpand`、`Spacing` | 多段折叠面板：点击/上下键/空格切换，单展开或同时展开多段 |
| `CommandPalette` | `Items`、`Query`、`IsOpen`、`MaxVisible`、`Placeholder`、`PanelWidth` | 命令面板：实时过滤、上下/Page/滚轮选择、Enter 触发、Esc 关闭、字符输入与退格 |
| `KanbanBoard` | `ColumnWidth`、`CardHeight`、`ShowCardCount` | 看板：多列卡片、按 Id 查找、方向键选中、Enter 激活、跨列/同列移动卡片 |
| `NotificationCenter` | `MaxVisible`、`ItemWidth`、`ItemHeight` | 通知中心：按 Id 去重、按毫秒过期、四角堆叠、点 x 关闭、方向键选中 |
| `Wizard` | `Steps`、`CurrentIndex`、`StepHeaderHeight` | 步骤向导：步骤圆点、校验拦截、上一步/下一步/取消、完成回调 |

```xml
<TwoPaneView Pane1Length="120" MinWideModeWidth="400">
  <Border/>
  <Border/>
</TwoPaneView>

<PipsPager NumberOfPages="3" SelectedPageIndex="1"/>

<ItemsRepeater ItemCount="40"/>

<NumberBox Value="5" Minimum="0" Maximum="10" Step="2" DecimalPlaces="1" Suffix="%"/>
<InfoBadge Value="12" MaxDisplayValue="9" DotSize="10"/>

<SelectorBar Items="日,周,月" SelectedIndex="1"/>
<RadioButtons Items="低,中,高" SelectedIndex="1"/>
<AnnotatedScrollBar Minimum="0" Maximum="100" Value="40"/>
<FlipView Items="第一页,第二页,第三页" SelectedIndex="0"/>
<ViewSwitcher Items="主页,文件,设置" SelectedIndex="0"/>
<ColorSpectrum Hue="200" Saturation="0.6" Value="0.9"/>

<MasonryPanel Columns="2" RowSpacing="6">
  <Border Height="40"/><Border Height="60"/>
</MasonryPanel>
<VirtualizingStackPanel ItemHeight="20" ScrollOffset="40">
  <Border Height="20"/><Border Height="20"/>
</VirtualizingStackPanel>
<ItemsView ItemCount="12" ItemWidth="100" ItemHeight="80"
           ColumnSpacing="10" RowSpacing="10" SelectedIndex="0"/>
<SwipeControl StartActions="Pin,Mute" EndActions="Delete"/>
<ToggleSplitButton Text="Bold" IsChecked="True" Items="Normal,Italic" IsOpen="True"/>
<ParallaxView ScrollOffset="80" ParallaxFactor="0.4">
  <Border Height="320"/>
</ParallaxView>
<RefreshContainer PullThreshold="64" IndicatorHeight="40">
  <Border Height="200"/>
</RefreshContainer>
<Pivot Items="首页,文件,设置" SelectedIndex="1" IsLooping="True"/>
<Carousel Items="封面一,封面二,封面三" SelectedIndex="0" SideScalePercent="70"/>
<Accordion Items="常规,高级" ExpandedIndex="0">
  <Border Height="60"/><Border Height="80"/>
</Accordion>
<CommandPalette Items="打开文件,打开文件夹,保存" IsOpen="True" Query="打开" MaxVisible="5"/>
<KanbanBoard ColumnWidth="240" CardHeight="64" ShowCardCount="True"/>
<NotificationCenter MaxVisible="3" ItemWidth="320" ItemHeight="72"/>
<Wizard Steps="基本信息,校验,完成" CurrentIndex="0" StepHeaderHeight="56"/>
```

C++ 侧 `ItemsRepeater` 用回调绘制行：

```cpp
list.ItemTemplate = [](RenderContext& context, Int32 index, const UiRect& row)
{
    context.DrawText(StringView(ASL::String("行 ") + ASL::String(
        std::to_string(index).c_str())).View(), row.X + 8, row.Y + 4,
        Drawing::Color::White);
};
```

### 模态对话框示例

```xml
<ContentDialog Title="删除确认" IsOpen="True"
               PrimaryButtonText="删除" SecondaryButtonText="取消">
  <TextBlock Text="此操作不可撤销"/>
</ContentDialog>
```

### 模态对话框示例

```xml
<ContentDialog Title="删除确认" IsOpen="True"
               PrimaryButtonText="删除" SecondaryButtonText="取消">
  <TextBlock Text="此操作不可撤销"/>
</ContentDialog>
```

### 停靠布局示例

```xml
<DockingManager>
  <DockPane Title="左" DockPanel.Dock="Left"><Border/></DockPane>
  <DockPane Title="中"><Border/></DockPane>
</DockingManager>
```

### 停靠布局示例

```xml
<DockingManager>
  <DockPane Title="左" DockPanel.Dock="Left"><Border/></DockPane>
  <DockPane Title="中"><Border/></DockPane>
</DockingManager>
```

## 11. 测试 GUI 的常用手段

- 直接调用 `Measure` + `Arrange` 断言 `GetFinalRect()`。
- `UiSurface::Render` 后读 `surface.Frame()` 像素做视觉断言。
- 构造 `MouseButtonEventArgs` / `KeyEventArgs` 直接调用控件的 `OnMousePressed` / `OnKeyPressed`。
- 注意：`UiSurface` 接管的控件不能再 `AddChild` 到另一个 root，否则双重释放。
