# 构建与测试

## 1. 工具链

- 任意 C++20 编译器即可使用本库（header-only）。
- 仓库脚本默认使用 **Visual Studio 自带 clang**（clang.exe + MSVC 头文件 + lld-link），
  不依赖 CMake；正式工程可用 `CMakeLists.txt`。

## 2. build.sh 模式

```bash
./build.sh              # 编译并运行测试（Release，-O2）
./build.sh debug        # -O0 -g
./build.sh release      # 显式 Release
./build.sh only         # 只编译测试，不运行
./build.sh check        # 只做语法检查（最快反馈）
./build.sh pch          # 生成预编译头后编译测试（多 TU 工程适用）
./build.sh bench        # 性能冒烟
./build.sh hotbench     # 高频路径扫描（带 std 基线）
./build.sh scriptbench  # 脚本 VM 场景基准
./build.sh langbench   # 跨语言对照基准（ASL C++；配套 C#/Python 见 Docs/Benchmarks/LANGUAGES.md）
./build.sh scriptlangbench # 脚本引擎跨语言同写法基准（仅 ASL 双模式；全部语言用 bench/lang/script/run_all.sh）
./build.sh stringbench  # String/SSO/Builder 基准
./build.sh listbench    # List 前向区间构造
./build.sh emitbench    # ILGenerator 去重基准
./build.sh infrabench   # 基础设施微基准（切分 / 多候选查找 / 近似搜索 / 自然序 / 数字转文本）
./build.sh approxbench  # 近似数学基准（Exp / Log / Pow / Exp2 对拍与测速）
./build.sh moduleperfbench # 54 模块逐模块性能内核 A/B 基准（TSV 输出）
./tools/bench_all.sh    # 运行全部基准套件并生成 Docs/Benchmarks/REPORT.md
bash bench/lang/run_all.sh # 运行 ASL / C# / Python 三方对照基准
./build.sh rgbench      # RenderGraphCompiler 冷暖编译
./build.sh matrixautobench
./build.sh sortbench
./build.sh latest       # 用 clang -std=c++2c 编译并运行
```

## 3. 环境变量

| 变量 | 作用 |
|---|---|
| `ASL_TEST_ONLY=245,246` | 只跑名字含 245 或 246 的用例（子串匹配、逗号分隔） |
| `ASL_TEST_SKIP=Net` | 跳过名字含 Net 的用例 |
| `ASL_TEST_TIMING=1` | 打印最慢的 12 个小节 |
| `ASL_SIMD=avx2` / `native` | 编译期强制加 `-mavx2` / `-march=native`（全部 AVX2 内核内联展开；产物可移植性自负） |
| `ASL_DISABLE_AVX2=1` | 强制关闭 AVX2（含运行期分派），用于验证 SSE2/标量回退路径 |
| `ASL_ENABLE_PLATFORM_BINDINGS=0` | 关闭全部平台绑定模块 |
| `ASL_ENABLE_DRAWING=0` / `ASL_ENABLE_MEDIA=0` | 单独关闭绘图/媒体 |

> 注意：历史变量前缀 `XCL_*` 已随全库更名改为 `ASL_*`；旧脚本请同步修改。
>
> **AVX2 运行期分派**：默认构建仍是 x86-64 可移植基线（不传 `-mavx2`），但
> `ASL/Core/Types.h` 在 clang/GCC x86 目标上启用 `ASL_HAS_RUNTIME_AVX2`：头文件中的
> AVX2 32 字节内核以 `__attribute__((target("avx2")))` 单独生成，调用点用
> `Detail::RuntimeHasAvx2()`（CPUID + XCR0 检查，结果缓存）判断，只有当前 CPU 与
> 操作系统都支持 AVX2 时才执行；不支持时自动退回 SSE2 16 字节或标量。同一份可执行文件
> 可在老机器上安全运行，在新机器上自动获得 AVX2 路径；`ASL_SIMD=avx2` 则让全部内核
> 编译期内联，`ASL_DISABLE_AVX2=1` 用于测试回退路径。MSVC 不支持函数级 target 属性，
> 保持「-mavx2 编译才启用」的编译期路径。

## 4. 测试组织

- `tests/ASL_Tests.cpp`：测试主体 + 公共 CHECK 宏 + 环境变量解析。
- `tests/Round*.inl`：按主题拆分的用例，函数名 `TestRoundNNN`。
- `CHECK_SECTION("...")` / `CHECK(expr)` / `CHECK_STRING` / `CHECK_BYTES`。
- 按主题编写的好处：定位回归与审阅覆盖范围更直接。

## 5. 提交前验证基线

| 项目 | 期望 |
|---|---|
| `./build.sh check` | 模块头自包含通过（其中 MODULE_HEADERS 已同步删除转发头，1,635 项）；XML 块 68,679 / `invalid=0` |
| `./build.sh release` | 114,656 项检查（含 60 批网络扩充 398 项、安全加固 103 项、JIT 基础设施 298 项、AVX2/SSE2 与执行模式 280 项、融合优化 190 项）、7 项既有环境失败（1 注册表 + 6 临时目录 IO）、新增轮次零失败；新环境下 `TestGraphicsUi` 存在既有图形设备段错误，可用 `ASL_TEST_SKIP=GraphicsUi` 跳过 |
| `./build.sh debug` | 114,658 checks / 7 项既有环境失败 |

6 项 IO 失败来自测试环境对临时目录/隔离存储的删除限制，**非回归**；
判断回归时只看非 IO 失败是否增加。

## 6. 新增用例的最小步骤

1. 在 `tests/` 新建 `RoundNNN.inl`，写 `static void TestRoundNNN()`。
2. 在 `tests/ASL_Tests.cpp` 中 `#include "RoundNNN.inl"` 并 `RunTest("TestRoundNNN", ...)`。
3. 本地用 `ASL_TEST_ONLY=RoundNNN ./build.sh debug` 快速迭代。
4. 全量运行 release/debug，确认非 IO 失败仍为 0。

## 7. 头文件卫生

- 每个模块头必须能独立编译（`check` 会验证 638 个）。
- 引入 `<windows.h>` 的头必须在末尾清理污染宏，否则 hygiene 检查失败。
- 新增模块要同时接入 `ASL/ASL.h` 与 `build.sh` 的 `MODULE_HEADERS` 清单。
