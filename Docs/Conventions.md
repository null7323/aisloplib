# 设计约定与代码规范

## 1. 硬约束

1. **不引入 GC**：对象生命周期由 RAII、`UniquePointer`、容器值语义管理。
2. **不伪造接口**：不为“看起来像 .NET/Boost”而添加未使用的成员；
   兼容性 API 必须至少有一个真实调用方或测试。
3. **不额外增加 `SharedPointer` 开销**：共享所有权只在确实需要时使用；
   热路径优先裸引用/值语义。
4. **字符串统一**：`BasicString<char>` = `U8String`；`String` 为其别名。
   跨 API 传递用 `StringView`（只读、不拥有）。
5. **header-only**：所有实现必须在头文件内 `inline`，不得产生多个 TU 重复定义。

## 2. 头文件规范

- 每个头可独立编译（不依赖调用方的包含顺序）。
- 包含卫哨：`ASL_<MODULE>_<FILE>_H`。
- 仅包含需要的下层头；分域汇总头（`ASL/Gui/Gui.h` 等）只给使用者用。
- 引入 `<windows.h>` 必须在末尾 `#undef` 污染宏（`min`/`max`/`GetMessage` 等）。
- 新增模块要同时更新：`ASL/ASL.h`、`build.sh` 的 `MODULE_HEADERS`、测试。

## 3. 命名

| 类别 | 风格 | 示例 |
|---|---|---|
| 命名空间 | PascalCase | `ASL::Gui` |
| 类型 / 枚举 | PascalCase | `TabControl`、`ScriptLanguage` |
| 函数 / 方法 | PascalCase | `AddChild`、`MeasureOverride` |
| 成员字段 | PascalCase | `IsPaneOpen`、`PaneLength` |
| 局部变量 | camelCase | `childIndex`、`paneWidth` |
| 宏 | `ASL_` 前缀 + 大写 | `ASL_THROW`、`ASL_ENABLE_DRAWING` |
| 文件名 | PascalCase | `GuiContainers.h`、`NeuralNetwork.h` |

## 4. 注释与文档

- 公共 API 使用 `/// <summary>` + `<param>` / `<returns>`，说明**行为**而非复述签名。
- 复杂算法在文件头写明：输入约束、复杂度、失败条件。
- 修复缺陷时在代码旁写明**根因**（例如「Insert 不覆盖已有键」），避免回归。
- 每批变更同步到 `PROGRESS.md`，包含验证数字与新增用例数。

## 5. 布局与渲染

- `Measure` 只计算期望尺寸，不修改子元素位置；`Arrange` 才定位。
- 布局与绘制使用同一套字体度量（`GuiFontMetrics`），否则光标/选区会漂移。
- 覆写 `RenderSelfAndChildren` 的容器必须自行处理：裁剪、可见性、焦点轮廓、透明度。
- 子元素所有权归父容器；`RemoveChildAt` 必须同步维护容器的索引表（如 `TabControl::tabs`）。

## 6. 事件与生命周期

- 订阅必须保存 `Token`，并在析构时退订。
- 若被订阅对象可能先于订阅者销毁，订阅者必须订阅 `Destroying` 并把存活标记置 false；
  析构时只对仍存活的对象退订。
- 新增控件若要参与 Tab 遍历，覆写 `IsFocusable()`；键盘处理放 `OnKeyPressed`。

## 7. 错误与诊断

- 可恢复错误返回 `bool` + 输出参数；不要用异常表达业务失败。
- `ASL_THROW` 仅用于违反前置条件等编程错误。
- 诊断文本保留上下文（文件、行号、行列、键名），不要只返回 "failed"。

## 8. 测试

- 每个修复/特性至少一个 `CHECK_SECTION`，名字包含批次号。
- 断言要针对**可观察行为**（矩形、像素、返回值、状态变化），不要断言实现细节。
- 像素断言选稳定位置（边角、纯色块中心），避开字体抗锯齿边缘。
