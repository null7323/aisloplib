# ASL（AISlopLibrary）文档

ASL（AISlopLibrary）是一套 **C++20 header-only** 基础库：54 个分域目录、
`ASL/`、`Extension/` 与 `Bridge/` 合计 2477 个头文件（`ASL/` 2290 个，`ASL/Formats` 含 538 个头，覆盖 184 种独立格式与聚合头），
覆盖容器、文本、并发、IO、网络、图形、GUI、脚本 VM、动态值查询、多语言代码生成、数值与机器学习。
核心类型与方法（`BasicString`/视图/`StringBuilder` 的 1/2/4 字节字符全宽度、`MemoryExtensions`、`BitsetCount`、`Encoding`、`SimdLite`、矩阵内核及 54 个模块内核）均提供 AVX2 32 字节内核；默认可移植构建在支持 AVX2 的 CPU 上运行期自动分派，不支持时退回 SSE2/标量。
它不依赖 GC、不引入运行时反射框架，接口风格在 C++ 习惯与 .NET/Boost 命名之间取平衡。

许可证：**MITNC-1.0（MIT + No Claude License）**：排除 Anthropic、Claude 及相关主体；其他主体可依 MIT 条款使用、修改、分发（含联网检索用途）。详见仓库根目录 `LICENSE`。


## WebUI 演示

`Docs/webui/index.html` 是零依赖单页交互界面，可浏览模块与常用 API、预览 GUI 控件行为、演练 Agent 工具链。
它是文档演示而非 C++ 运行时；真实实现请查看 `ASL/`、`Extension/` 与 `Examples/` 源码。

## 快速开始

```cpp
#include "ASL/Core/Core.h"
#include "ASL/Collections/Collections.h"
#include "ASL/Text/Text.h"

int main()
{
    ASL::Collections::List<ASL::Int32> values{3, 1, 2};
    values.Sort();
    ASL::String text = ASL::String("count=") +
                       ASL::String(std::to_string(values.Count()).c_str());
    return text.IsEmpty() ? 1 : 0;
}
```

编译（任意 C++20 编译器）：

```bash
clang++ -std=c++20 -I<repo> main.cpp -o app
```

仓库自带 `build.sh` 使用 Visual Studio 附带的 clang，详见 [BuildAndTest.md](BuildAndTest.md)。

## Web 浏览

`Docs/web/` 是零依赖静态站点：直接用浏览器打开 `Docs/web/index.html` 即可，
支持侧栏、全文搜索（Ctrl+K）、深浅色切换与移动端布局。

文档目录结构与重建命令见 [INDEX.md](INDEX.md)。修改 `Docs/*.md` 或源码 XML 注释后重新生成：

```bash
python tools/ApiDocGen.py        # 刷新 Docs/api/*.md
python tools/SymbolDocSite.py    # 刷新 Docs/web/symbols/ 逐符号网页
python Docs/build_site.py        # 生成 Docs/web 静态站点
```

## 文档导航

| 文档 | 内容 |
|---|---|
| [Architecture.md](Architecture.md) | 分层、所有权、错误处理、平台抽象 |
| [INDEX.md](INDEX.md) | 文档目录结构、阅读路径、逐符号约定与重建命令 |
| [Modules.md](Modules.md) | 60 个 API 模块的职责与头文件数 |
| [逐符号目录](web/symbols/index.html) | 每个类型/方法/字段独立网页：语义、参数、示例与预期结果 |
| [Gui.md](Gui.md) | 控件、布局、XAML、主题、绑定、输入、渲染 |
| [Scripting.md](Scripting.md) | JS/TS/Lua/Python/Brainfuck 前端、字节码 VM、WASM、宿主互操作 |
| [Net.md](Net.md) | 网络库与第 2288–2347 批 60 个协议/地址/HTTP/安全/传输工具 |
| [WebUi.md](WebUi.md) | 用 ASL 编写 WebUI 程序：HTML 生成、控件、路由与 HTTP 桥接 |
| [Extensions.md](Extensions.md) | Extension 扩展层与 Agent↔Scripting/Text/Formats 联动 |
| [Bridge.md](Bridge.md) | Bridge 跨语言桥接层（Python/.NET/Node/Lua/Rust/Go/Java 与稳定 C ABI） |
| [BuildAndTest.md](BuildAndTest.md) | 构建模式、测试筛选、验证基线、已知失败 |
| [Conventions.md](Conventions.md) | 设计约定与代码规范 |
| [ApiCheatsheet.md](ApiCheatsheet.md) | 常用模块的最小可用示例 |
| [ApiReference.md](ApiReference.md) | 全量 API 参考（每个类型/函数/方法/字段/枚举值） |
| [Changelog.md](Changelog.md) | 近期功能、修复与验证摘要 |
| [Benchmarks/LANGUAGES.md](Benchmarks/LANGUAGES.md) | 跨语言基准（ASL vs C#/.NET 11 vs Python 3.13）与脚本 VM 对照 |
| [Benchmarks/SCRIPT_LANGUAGES.md](Benchmarks/SCRIPT_LANGUAGES.md) | 脚本引擎跨语言同写法基准（ASL 一般/优化 vs JavaScript/Python/Lua/C#） |

## 目录结构

```
ASL/                头文件（按分域目录组织）
Examples/           可运行示例源码（输出物不纳入版本库）
Docs/               本目录（含 Web 静态站点）
build.sh            单命令构建/检查/基准入口
```
