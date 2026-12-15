# 近期变更摘要

完整逐批记录（含验证数字、根因分析）见仓库根目录 `PROGRESS.md`。

## 第 598 批（2026-12-15）
- 修 bug：`ContentDialog` 隐藏主/次按钮时，可见按钮槽位与键盘 Enter 结果错位；
  现在按可见序列映射，Enter 触发首个可见按钮。
- 优化：`SelectableTextBlock::CharOffsetX` / `IndexAtX` 改为单遍累加，避免 O(n²)。
- 扩充：`OSLibrary/Windows/Windowing.h` 提供前台窗口、标题/类名、矩形、
  枚举、显示/隐藏与请求关闭；非 Windows 平台安全空实现。
- Round598 覆盖隐藏按钮、字符命中一致性、窗口查询安全（3 小节）。

## 第 598 批（2026-12-15）
- 修 bug：`ContentDialog` 隐藏主/次按钮时，可见按钮槽位与键盘 Enter 结果错位；
  现在按可见序列映射，Enter 触发首个可见按钮。
- 优化：`SelectableTextBlock::CharOffsetX` / `IndexAtX` 改为单遍累加，避免 O(n²)。
- 扩充：`OSLibrary/Windows/Windowing.h` 提供前台窗口、标题/类名、矩形、
  枚举、显示/隐藏与请求关闭；非 Windows 平台安全空实现。
- Round598 覆盖隐藏按钮、字符命中一致性、窗口查询安全（3 小节）。

## 第 597 批（2026-12-15）
- 仓库名称统一为 **AISlopLibrary**（跟踪文件全量替换）。
- 新增 `ContentDialog`：模态遮罩、三按钮、结果枚举、Show/Hide、键盘快捷与 XAML 映射。
- Round597 覆盖显示/结果、按钮与关闭通知、遮罩渲染、XAML（4 小节）。

## 第 597 批（2026-12-15）
- 仓库名称统一为 **AISlopLibrary**（跟踪文件全量替换）。
- 新增 `ContentDialog`：模态遮罩、三按钮、结果枚举、Show/Hide、键盘快捷与 XAML 映射。
- Round597 覆盖显示/结果、按钮与关闭通知、遮罩渲染、XAML（4 小节）。

## 第 596 批（2026-12-15）
- OSLibrary 新增 `Windows/InputDevices.h`：虚拟键/鼠标按钮枚举、`KeyboardState`、
  `KeyStateTracker`（边沿检测）、`Keyboard`（Tap/Chord/TypeText）、
  `Mouse`（位置/点击/双击/滚轮/拖拽）；非 Windows 平台为安全空实现。
- GUI 新增 `SelectableTextBlock`：拖选高亮、Ctrl+C 复制通知、Escape 清空、XAML 接入。
- Round596 覆盖键映射/状态追踪、光标位置、拖选复制与 XAML（4 小节）。

## 第 596 批（2026-12-15）
- OSLibrary 新增 `Windows/InputDevices.h`：虚拟键/鼠标按钮枚举、`KeyboardState`、
  `KeyStateTracker`（边沿检测）、`Keyboard`（Tap/Chord/TypeText）、
  `Mouse`（位置/点击/双击/滚轮/拖拽）；非 Windows 平台为安全空实现。
- GUI 新增 `SelectableTextBlock`：拖选高亮、Ctrl+C 复制通知、Escape 清空、XAML 接入。
- Round596 覆盖键映射/状态追踪、光标位置、拖选复制与 XAML（4 小节）。

## 第 595 批（2026-12-15）
- 新增 `DockingManager` / `DockPane`：四边停靠 + 中央内容，边缘尺寸/显隐、
  分隔条拖动、激活窗格、关闭通知；XAML 依 `DockPanel.Dock` 映射边。
- Round595 覆盖布局尺寸、拖动/激活、关闭与渲染、XAML（4 小节）。

## 第 595 批（2026-12-15）
- 新增 `DockingManager` / `DockPane`：四边停靠 + 中央内容，边缘尺寸/显隐、
  分隔条拖动、激活窗格、关闭通知；XAML 依 `DockPanel.Dock` 映射边。
- Round595 覆盖布局尺寸、拖动/激活、关闭与渲染、XAML（4 小节）。

## 第 594 批（2026-12-15）
- 新增 `ASL/Formats/MimeMultipart.h`：multipart 解析/生成（boundary 提取、
  前言/分段/结尾、头部折行与大小写不敏感查找、CRLF 归一化、Build 往返）；
- Round594 覆盖 boundary、分段解析、折行与边界片段、非法输入、Build 往返（46 checks）。

## 第 593 批（2026-12-15）
- 新增 `Accordion`：多段折叠面板（单展开/多展开、子元素按段折叠、
  点击标题与上下键/空格切换、焦点框、`ExpandedChanged` 回调）；
- XAML 注册 `Accordion` 与 `Items`/`ExpandedIndex`/`HeaderHeight`/`IsSingleExpand`；
- Round593 覆盖段布局/可见性、互斥展开、点击键盘、渲染与 XAML（75 checks）。

## 第 592 批（2026-12-15）
- 新增 `ASL/Formats/TorrentFile.h`：.torrent 元信息解析/生成（announce、
  announce-list、comment、created by、creation date、单/多文件 info、
  分块哈希、私有位、info 字典导出）；
- Round592 覆盖单/多文件解析、Encode 往返与 info 字典、非法输入（63 checks）。

## 第 591 批（2026-12-15）
- 新增 `ASL/Formats/QrCode.h`：QR 版本 1–4 字节模式编码（L/M/Q/H、
  Reed-Solomon 多块交错、8 种掩码罚分选优、BCH 格式信息、ASCII 导出）；
- Round591 覆盖格式信息已知值/容量、功能图案、纠错级边界与确定性（88 checks）。

## 第 590 批（2026-12-15）
- 新增 `Carousel`：封面流轮播（居中项 + 两侧缩放变暗项、循环/钳制、
  箭头/侧项点击、滚轮与方向键、`ItemRenderer` 自绘回调）；
- XAML 注册 `Carousel` 并扩展 `Items`/`SelectedIndex`/`ItemWidth`/`ItemHeight`/
  `Spacing`/`IsLooping`，新增 `SideScalePercent`/`ShowArrows`；
- Round590 覆盖矩形与循环偏移、选择翻页、渲染层次与 XAML（72 checks）。

## 第 589 批（2026-12-15）
- 新增 `Pivot`：页签条按文本自适应宽度、超出后水平滚动；选中指示条、
  点击/左右键/Home/End/Page/滚轮，内容区由 `ContentRenderer` 回调绘制；
- XAML 注册 `Pivot` 并扩展 `Items`/`SelectedIndex`，新增 `HeaderHeight`/
  `ItemPadding`/`IsLooping`；
- Round589 覆盖宽度布局、选择与滚动、鼠标/键盘、渲染与 XAML（63 checks）。

## 第 588 批（2026-12-15）
- 新增 `RefreshContainer`：下拉刷新容器（拖动进度、阈值触发、刷新中下移、
  Ctrl+R 发起、`RefreshRequested`/`RefreshingChanged` 回调）；
- XAML 注册 `RefreshContainer` 与 `PullThreshold`/`IndicatorHeight`/
  `MaxPullDistance`/`IsRefreshing`；
- Round588 覆盖拖动进度、阈值回弹、刷新状态、键盘与渲染（54 checks）。

## 第 587 批（2026-12-15）
- 新增 `ASL/Formats/Semver.h`：SemVer 2.0 解析/序列化、优先级比较（预发布
  分段规则、构建元数据忽略）、递增与范围匹配（`^`/`~`/比较符/通配/`||`）；
- Round587 覆盖解析边界、规范比较序列、递增与范围（82 checks）。

## 第 586 批（2026-12-15）
- 新增 `ASL/Formats/PdfWriter.h`：最小 PDF 1.4 生成器（多页、Helvetica 文本、
  直线/矩形、正确的 xref/trailer/startxref），含文本转义与定点数格式化；
- Round586 覆盖空文档、文本/转义/行距、图形与多页、xref 自洽、Clear（58 checks）。

## 第 585 批（2026-12-15）
- 新增 `ASL/Algorithms/LevenshteinAutomaton.h`：基于状态位图与 ε 闭包的
  编辑距离自动机，支持整串距离/匹配、近似子串包含与邻域枚举；
- Round585 覆盖整串匹配、阈值边界、近似包含、枚举与退化情形（50 checks）。

## 第 584 批（2026-12-15）
- 新增 `ASL/Algorithms/SuffixTree.h`：压缩后缀树（逐后缀插入 + 边分裂），
  支持子串查找、出现次数（含后缀终止于内部节点的情形）、最长重复子串、
  不同子串计数与重建/清空；
- Round584 覆盖构建规模、查找与计数、最长重复/不同子串、重建（50 checks）。

## 第 583 批（2026-12-15）
- 新增 `ASL/Formats/Markdown.h`：Markdown 子集解析（标题、段落合并、
  无序/有序列表、引用、围栏代码、分隔线；行内粗体/斜体/代码/链接），
  输出 HTML 或纯文本，含 HTML 转义与 CRLF 处理；
- Round583 覆盖转义/行内、块级三段与纯文本降级（35 checks）。

## 第 582 批（2026-12-15）
- 新增 `ASL/Formats/Barcode.h`：EAN-13 / EAN-8 / UPC-A / Code 128（B 子集）
  一维条码编码，输出 `'0'/'1'` 模块串；
  含校验位计算、`ExpandRuns`/`Compact` 游程工具与 Code 128 完整码表；
- Round582 覆盖校验位、保护符结构、码表完整性（107 项）、游程工具与
  制式分派（177 checks）。

## 第 581 批（2026-12-15）
- 新增 `ParallaxView`：按 `ScrollOffset × ParallaxFactor` 反向平移内容，
  位移受 `MaxOffset` 钳制；支持水平/垂直模式、滚轮与方向键/Page/Home/End；
- XAML 注册 `ParallaxView` 及 `ScrollOffset`/`ParallaxFactor`/`MaxOffset`/
  `IsHorizontal` 属性；
- Round581 覆盖布局/位移、水平模式与比例钳制、滚动与键盘、命中测试/
  渲染/XAML（60 checks）。

## 第 580 批（2026-12-15）
- 新增 `ToggleSplitButton`：左侧主体切换 `IsChecked`、右侧箭头展开命令菜单；
  菜单项悬浮/选中/触发，键盘 Space/Enter/Down/Up/Escape；
- XAML 注册 `ToggleSplitButton`，并扩展 `IsOpen`/`IsChecked`/`Items`/`Text`
  同名处理器；
- Round580 覆盖布局、切换与菜单、键盘、渲染与 XAML（37 checks）。

## 第 579 批（2026-12-15）
- 新增 `SwipeControl`：左右滑动露出操作按钮，按位移阈值展开；点击操作触发
  `ActionInvoked` 并自动收起；键盘左右/Escape/Enter；
- XAML 注册 `SwipeControl` 与 `StartActions`/`EndActions` 逗号列表；
- Round579 覆盖操作区布局、拖动/回调、键盘、渲染与 XAML（39 checks）。

## 第 578 批（2026-12-15）
- 新增 `ItemsView`：虚拟化 2D 网格，固定单元格大小，只绘制可视行；
  支持选中、鼠标点击、方向键/Page/Home/End 与滚轮；
- XAML 注册 `ItemsView`，并扩展 `ItemCount`/`ItemWidth`/`ItemHeight`/
  `ColumnSpacing`/`RowSpacing`/`SelectedIndex` 同名处理器；
- Round578 覆盖列/行/内容高度、滚动钳制、选中、渲染与 XAML（45 checks）。

## 第 577 批（2026-12-15）
- 新增 `ASL/Gui/GuiWinUILayout.h`：`MasonryPanel` 瀑布流（按最短列放置、
  固定/自动列数）与 `VirtualizingStackPanel` 固定行高虚拟化面板；
- XAML 注册两个面板与 `Columns`/`MinColumnWidth`/`ColumnSpacing`/`RowSpacing`/
  `ItemHeight`/`ScrollOffset` 属性，并合并既有同名属性处理器避免覆盖；
- Round577 覆盖列宽、最短列放置、视口测量、滚动/键盘与 XAML（47 checks）。

## 第 576 批（2026-12-15）
- 新增 `Extension/Algorithms/SubarrayClassics.h`：最大乘积连续子数组
  （`MaximumProduct`）、最长湍流子数组（`LongestTurbulentLength`）、
  环形数组最大子段和（`MaximumSumCircular`）；
- 空输入/单元素/全负/零值边界均覆盖，接入 `ASL.h` 与模块头清单；
- Round576 共 3 小节 17 checks。

## 第 575 批（2026-12-15）
- 新增 `ASL/Gui/GuiWinUIColor.h`：`ColorSpectrum` 颜色光谱（饱和度/明度色板 +
  色相条、鼠标取色、方向键/Page/Home/End 调色、HSV/ARGB 互转）；
- XAML 注册 `ColorSpectrum` 与 `Hue`/`Saturation`/`Value` 属性；
- Round575 覆盖转换、布局、鼠标/键盘、渲染取样与 XAML（59 checks）。

## 第 574 批（2026-12-15）
- API 文档扫描范围从 `ASL/` 扩展到 `Extension/`（1 424 个头文件、41 960 个符号），
  两棵目录统一纳入 100% 覆盖率闸口；
- 修复 `ApiDocGen` 三类误判：lambda/初始化列表内的 `;` 提前结束声明、
  私有嵌套类型与字段被计入公开 API、外层 private 类未屏蔽内层 struct；
- 补齐 Extension 的 JSONPath、Tokenizer、LfuCache、Gorilla、认证挑战等
  119 个公开符号的 XML 注释。

## 第 573 批（2026-12-15）
- 新增 `Extension/Algorithms/FlowShopScheduling.h`：两机流水作业的 Johnson 规则
  （`JohnsonOrder`）、任意顺序的 makespan 计算与 `OptimalPlan` 便捷入口；
- 负加工时间按 0、容量/空输入/越界下标均显式拒绝；
- 接入 `ASL.h` 与 `build.sh` 模块头清单，Round573 覆盖 31 checks。

## 第 572 批（2026-12-15）
- 新增 `ASL/Gui/GuiWinUIFlip.h`：`FlipView`（轮播、导航按钮、圆点、循环、
  滚轮/键盘）与 `ViewSwitcher`（返回按钮、等宽视图项、选中下划线、Backspace）；
- XAML 注册两个工厂与 `Items`/`SelectedIndex` 属性；
- Round572 覆盖布局、切页/返回回调、禁用态、渲染与 XAML（82 checks）。

## 第 571 批（2026-12-15）
- 新增 `ASL/Algorithms/SequenceAlgorithms.h`：最大子段和（Kadane 返回区间）、
  基于 LCS 的编辑脚本（Keep/Insert/Delete）、最短公共超序列、最长回文子序列
  （长度与具体解）、最长双调子序列长度、最小覆盖窗口；
- 接入 `Algorithms.h`、`ASL.h` 与 `build.sh` 模块头清单；
- Round571 覆盖 6 组算法与边界输入（55 checks）。

## 第 570 批（2026-12-15）
- 新增 `SelectorBar`（等宽分段选择、指示条、键盘/鼠标）、`RadioButtons`
  （单选组、圆环与选中圆点）、`AnnotatedScrollBar`（值映射、注释刻度、
  轨道点击/滚轮/键盘）；
- XAML 注册三个工厂、`Items`/`SelectedIndex`/`Value`/`Minimum`/`Maximum` 属性；
- Round570 覆盖布局、选中回调、禁用态、渲染取样与 XAML 接入（106 checks）。

## 第 569 批（2026-12-15）
- API 文档覆盖率达到 **100%**：42 429 个公共符号全部带 XML 注释，
  未文档化清单归零，`build.sh` 的覆盖率闸口收紧为 `--max-undocumented=0`；
- 修复 `ApiDocGen` 的 6 类解析缺陷：声明中段文档块、多行 `requires` 约束、
  `requires` 表达式块、`__declspec` 修饰、单行内联函数体、`extern "C"` 块；
- 补齐 D3D11 输入布局/反射/诊断字段、JPEG 哈夫曼表、ODE Butcher 表、
  小波滤波器系数、Vulkan 命令列表、脚本 Math/JSON 内建函数等缺失文档。

## 第 568 批（2026-12-15）
- 新增 `CommandBar`：主要命令 + 溢出菜单，鼠标/键盘执行，禁用项跳过；
- XAML 注册 `CommandBar` 与 `Items` 标签列表。

## 第 567 批（2026-12-15）
- 新增 `TabView`：可关闭标签条、加号请求、选中项调整、键盘左右/Home/End/Delete；
- XAML 注册 `TabView`、`Items` 与 `SelectedIndex`。

## 第 566 批（2026-12-15）
- 新增 `InfoBadge`（圆点/数字/`99+`）与 `NumberBox`（钳制/步进/环绕/小数位/
  后缀，按钮、方向键、PageUp/PageDown、Home/End 与滚轮）；
- XAML 工厂与 `Value/Minimum/Maximum/Step/DecimalPlaces/Suffix/IsWrap` 等属性。

## 第 565 批（2026-12-15）
- 新增 `tools/ApiDocStub.py`：为未文档化符号自动补写结构化 XML 注释
  （摘要 + 参数 + 返回值），逐文件即时解析保证行号一致，跳过多行宏续行；
- 653 个头文件、8 143 个符号完成补写，API 文档覆盖率从 80.41% 提升到 99.65%；
- 剩余 148 条为解析歧义的边缘声明，保留在待补清单并给出结构化说明。

## 第 564 批（2026-12-15）
- 新增 `tools/ApiDocGen.py`：扫描 1 300 个头文件的 XML 注释，为每个类型、
  方法、自由函数、公开字段与枚举值生成 API 条目；
- 生成 `Docs/ApiReference.md`、`Docs/api/<模块>.md`（53 页）与
  `Docs/api/undocumented.md`（待补注释清单），覆盖率 80.41%；
- `Docs/build_site.py` 支持 API 页自动发现、侧栏分组与搜索索引。

## 第 563 批（2026-12-15）
- 新增 5 个 WinUI 风格控件：`PipsPager`、`TwoPaneView`、`DropDownButton`、
  `ItemsRepeater`（虚拟化）、`TeachingTip`；XAML 工厂与属性同步。
- Docs/Gui.md、Changelog 与 Web 站点同步更新。

## 第 561 批（2026-12-14）
- **XCL → ASL 全库更名**：1 354 个文件改路径，命名空间/宏/包含卫哨/脚本/文档同步。
- 修复误伤 `EXCLUSIVE`（含子串 `XCL`）；ReedSolomon 测试向量重算。
- `SplitView` / `NavigationView` 补回键盘焦点轮廓。
- 历史向量例外：MLP 魔数 `ASLMLP01`；DSA 消息按原始字节保留；X.509 CN 后缀断言。

## 第 560 批
- `ControlBinding` 支持目标析构通知，`BindText` 自动传入 `&target.Destroying`。
- `NavigationView` Up/Down/Home/End、Escape/Right；`SplitView` Escape/Enter。
- 修复 `NavigationView::AddItem` 默认选中落到分组标题的缺陷。

## 第 559 批
- `ObservableValue` / `RelayCommand` 新增 `Destroying`；`Binding` / `CommandBinding`
  跟踪存活状态，只对存活对象退订。
- `Ui::Navigation` 构造器。

## 第 558 批
- 共享尺寸组列/行隔离；`SharedSizeProbeWidth/Height` 可配。
- `Ui::Table` / `Scroll` / `Split`。
- **修复绑定析构顺序 UAF**（release 退出码 127 的根因）。

## 第 557 批
- `Grid.SharedSizeGroup`（跨网格共享列宽/行高）与 `UiSurface` 预扫描。
- `NavigationView` 分组标题、页脚、折叠与双向绑定。

## 第 556 批
- `TextBox.TextAlignment`（左/中/右）与统一的 `TextStartX()`。
- `SplitView.IsPaneOpen` 双向绑定；`NavigationView` 初版。

## 第 555 批
- `SplitView`：Inline/Overlay/Compact 模式、左右停靠、独立裁剪渲染。

## 第 554 批
- 修复 3 处「注释说覆盖、实现用 `Insert`」的注册表缺陷。
- `BindFunction` 返回类型包装与 `vector` 参数支持。
- `RelativePanel` 中心对齐。

## 第 539–553 批
- 字节码常量折叠、WASM 统计/内存/全局、互操作深比较。
- 图标按钮与主题、ListView 键盘导航与列排序、字符串视图查找。
- 进程筛选汇总、描述列表读写、模块级字节码度量、位集查找、slug 校验。
