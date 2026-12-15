# ASL（AISlopLibrary）文档

ASL（AISlopLibrary）是一套 **C++20 header-only** 基础库：53 个分域模块、
1 322 个头文件，
覆盖容器、文本、并发、IO、网络、图形、GUI、脚本 VM、数值与机器学习。
它不依赖 GC、不引入运行时反射框架，接口风格在 C++ 习惯与 .NET/Boost 命名之间取平衡。

仓库地址：<https://github.com/null7323/aisloplib.git>

仓库地址：<https://github.com/null7323/aisloplib.git>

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

修改 `Docs/*.md` 后重新生成：

```bash
python tools/ApiDocGen.py    # 从源码 XML 注释生成 Docs/api/*.md
python Docs/build_site.py    # 生成 Docs/web 静态站点
```

## 文档导航

| 文档 | 内容 |
|---|---|
| [Architecture.md](Architecture.md) | 分层、所有权、错误处理、平台抽象 |
| [Modules.md](Modules.md) | 53 个模块的职责与头文件数 |
| [Gui.md](Gui.md) | 控件、布局、XAML、主题、绑定、输入、渲染 |
| [Scripting.md](Scripting.md) | JS/TS/Lua/Brainfuck 前端、字节码 VM、WASM、宿主互操作 |
| [BuildAndTest.md](BuildAndTest.md) | 构建模式、测试筛选、验证基线、已知失败 |
| [Conventions.md](Conventions.md) | 设计约定与代码规范 |
| [ApiCheatsheet.md](ApiCheatsheet.md) | 常用模块的最小可用示例 |
| [ApiReference.md](ApiReference.md) | 全量 API 参考（每个类型/函数/方法/字段/枚举值） |
| [Changelog.md](Changelog.md) | 近期批次变更摘要 |

## 目录结构

```
ASL/                头文件（按分域目录组织）
bench/              基准程序（每个文件一个场景）
tests/              测试：ASL_Tests.cpp + Round*.inl
tools/              构建/检查辅助脚本
Examples/           可运行示例与截图
Docs/               本目录
build.sh            单命令构建/检查/基准入口
PROGRESS.md         逐批工作记录与验证数字
```
