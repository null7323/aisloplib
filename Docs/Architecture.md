# 架构与设计

## 1. 分层

```
Core / Memory / Collections / Text        基础设施
        ↓
IO / Net / Threading / Time / Serialization
        ↓
Drawing / Imaging / Graphics
        ↓
Gui                                       控件、布局、XAML、主题
        ↓
Scripting                                 VM、语言前端、宿主绑定
```

- 上层可以依赖下层；反向依赖通过接口或回调解耦。
- 例如 GUI 只依赖 `IGuiRenderBackend`，D3D11/D3D12/OpenGL/Vulkan/软件后端都可替换。
- `ASL/ASL.h` 聚合全部模块，适合示例；库代码应包含分域汇总头（如 `ASL/Core/Core.h`），
  可把前端时间从约 12 秒降到 2 秒量级。

## 2. 所有权与生命周期

| 场景 | 约定 |
|---|---|
| 容器元素 | 值语义，`List<T>` 拥有元素 |
| 多态对象 | `Memory::UniquePointer<T>` 独占；`SharedPointer<T>` 仅在共享所有权确有需要时使用 |
| GUI 子元素 | 父容器通过 `AddChild` 接管所有权；`RemoveChildAt` 交还裸指针 |
| 事件订阅 | `DelegateList` 返回 `Token`；订阅方负责退订 |
| 跨对象回调 | 被订阅对象析构时触发 `Destroying`，订阅方据此避免悬垂回调 |

GUI 的绑定类（`Binding`、`ControlBinding`、`CommandBinding`、`XamlBinding`）都已接入
`Destroying` 机制：源/目标先销毁时只做安全退订，不会 UAF。

## 3. 错误处理

- 可恢复错误：返回 `bool` + 输出参数，或返回 `Result<T>`（按模块）。
- 编程错误：`ASL_THROW` / 断言（`Debug::Assert`），可通过宏关闭异常。
- IO/网络错误保留系统错误码，`ErrorCode` 可转文本。
- 脚本执行错误通过 `ScriptResult::Error` 返回，不抛异常。

## 4. 平台抽象

- `ASL/OSLibrary/Windows`：注册表、服务、进程、证书、版本信息。
- `ASL/Graphics`：D3D11/12、OpenGL、Vulkan、Metal 后端。
- 平台绑定可整体关闭：`-DASL_ENABLE_PLATFORM_BINDINGS=0`；
  也可单独关闭 `ASL_ENABLE_DRAWING=0`、`ASL_ENABLE_MEDIA=0`。
- 引入 `<windows.h>` 的头必须在末尾 `#undef` 污染宏，`build.sh check` 会执行
  头文件卫生与模块头自包含校验。

## 5. 并发模型

- `Threading` 提供线程池、任务、锁、原子与并发容器。
- 定时与调度在 `Timers`，时区/日历在 `Time`。
- GUI 不是线程安全的：所有控件操作都应在 UI 线程；后台结果通过事件队列回投。

## 6. 序列化与兼容

- `Serialization` 提供二进制/文本框架；`Formats` 负责 180+ 种文本/二进制格式
- `Scripting` 工具链：源码行列索引/诊断格式化、REPL、模块 LRU 编译缓存、模板插值、断言与基准运行器、批处理会话、字节码差异、值格式化与寄存器 VM 窥孔优化
- `Dynamic` 工具箱：类型化查询管道、结构差异补丁、上下文模板、Variant 与 JSON 互转/格式化/比较哈希、路径访问与标量强转
- `CodeDom` 多语言生成：Go / Rust / Python / Java / C 头文件，JSON Schema、GraphQL SDL、OpenAPI YAML、Mermaid 图表与 Markdown 文档
  （JSON/XML/CSV/归档/音视频/图像/字体/可执行文件/数据库/网络报文/系统配置/生物与天文数据等）。
- 格式模块统一采用「值语义结构体 + `Parse(...)` + `Write(...)`」模式：
  `String* error` 给出可读错误，解析失败绝不修改输出；二进制数据使用大端或小端
  显式编码而不依赖主机字节序；写出侧重算校验和/填充并保持往返一致。
- 二进制格式带魔数与版本号；升级时保留旧读取路径。
- 机器学习模型序列化使用 `ASLMLP01` 魔数，读写两侧同步升级。

## 7. 测试与验证

- 测试按主题拆分在本地 `tests/` 目录（不随仓库发布），用 `CHECK_SECTION` / `CHECK` 组织。
- 提交前至少跑：`./build.sh check`、`release`、`debug`。
- 全量基线：约 55 万项检查；12 项既有 IO 临时目录失败是环境相关，非回归。
