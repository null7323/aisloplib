# Bridge 跨语言桥接层

`Bridge/` 与 `ASL/`、`Extension/` 并列，是 ASL 面向 Python、.NET、Node.js、Lua、Rust、Go、Java 等
主流语言的**独立桥接层**。它不依赖 `ASL::Scripting` 主库虚拟机，也不修改 `ASL/` 本体；跨 ABI 只传递
状态码、不透明句柄与 UTF-8 JSON 文本，C++ 异常绝不穿越边界。

## 目录结构

| 目录 | 职责 |
|---|---|
| `Bridge/Core/` | `BridgeValue` 九种中立类型、错误状态与映射、代际句柄表、动态库加载、函数注册表、编组器、稳定 C ABI |
| `Bridge/Python/` | CPython 稳定 ABI 动态加载、GIL 守卫、双向值编组、`bridge_call`/`bridge_list` 宿主函数导出 |
| `Bridge/Lua/` | Lua 5.4 C API 动态加载、栈编组、C 闭包宿主函数导出 |
| `Bridge/DotNet/` | hostfxr 加载、NativeAOT 导出调用、C# P/Invoke 绑定生成 |
| `Bridge/Node/` | Node-API（N-API）动态符号表、JS 值编组、插件导出 |
| `Bridge/Java/` | JNI 动态加载、静态方法调用、JNA 接口生成 |
| `Bridge/Rust/` `Bridge/Go/` | ABI 类型映射、cdylib/cgo 调用与绑定源码生成 |
| `Bridge/Generators/` | Python ctypes / Node / Lua 绑定源码与接口清单生成 |
| `Bridge/Batches/` | 200 批次桥接扩充（每批 8 个类型，合并为 20 个分组头） |
| `Bridge/Tests/` | 完全独立的测试与构建脚本 |

## 核心概念

1. **中立值 `BridgeValue`**：`Null / Boolean / Integer / Float / String / Bytes / Array / Object / Handle`
   九种形态，深拷贝语义，带递归深度、元素数与估算字节数校验（`BridgeLimits`）。
   `ToJsonText()` / `FromJsonText()` 与 ASL JSON 双向互转，二进制载荷用规范 Base64。
2. **不透明句柄 `BridgeHandle`**：低 48 位槽号 + 高 16 位代际；`BridgeHandleTable<T>` 释放后立即递增
   代际，过期句柄稳定返回 `BridgeStatus::InvalidHandle`，避免外部语言重复释放导致悬垂指针。
3. **函数注册表 `BridgeRegistry`**：以名字登记 C++ 函数（参数个数、类型与资源上限校验），
   所有 `std::exception` 与非标准异常在屏障内转为 `BridgeStatus::RuntimeError`。
   `InvokeJson` 提供统一的 JSON 数组入参 / JSON 返回值入口。
4. **稳定 C ABI（`Bridge/Core/BridgeCAbi.h`）**：`ASLBridge_RuntimeCreate` / `RuntimeDestroy` /
   `Register` / `CallJson` / `LastError` / `FreeString` / `Count` / `Version`。
   任何 C++ 异常都不会越过 `extern "C"` 边界。
5. **动态加载**：各运行时通过 `BridgeDynamicLibrary`（Windows `LoadLibraryA` / POSIX `dlopen`）
   在运行期解析函数指针，无需编译期安装对应语言的开发头文件；环境变量
   `ASL_BRIDGE_PYTHON_DLL`、`ASL_BRIDGE_LUA_DLL`、`ASL_BRIDGE_DOTNET_HOSTFXR`、`ASL_BRIDGE_JVM_DLL`
   可指定目标动态库路径。

## Python 双向桥接示例

```cpp
#include "Bridge/Bridge.h"
using namespace ASL;
using namespace ASL::Bridge;

BridgeRegistry registry;
BridgeError error;
registry.Register(
    BridgeFunctionDescriptor(String("add"), 2, 2, BridgeValueKind::Integer, String("sum")),
    [](const BridgeValue* args, SizeType)
    {
        return BridgeValue::Integer(args[0].AsInteger() + args[1].AsInteger());
    }, error);

Python::PythonRuntime py;
if (py.Initialize(error))
{
    py.InstallHostModule(registry, error);
    py.Exec(String("import json\n"
                   "def add2(a, b): return a + b\n"
                   "result = json.loads(bridge_call('add', '[17, 25]'))\n"), error);

    BridgeValue out;
    py.Eval(String("result"), out, error);          // out == 42
    BridgeValue args = BridgeValue::Array();
    args.Push(10); args.Push(32);
    py.Call(String("__main__"), String("add2"),
            args.AsArray().data(), 2, out, error);  // out == 42
}
```

`bridge_call(name, args_json)` 与 `bridge_list()` 由 `PyCFunction_NewEx` 在 `__main__` 中注册，
Python 脚本无需加载任何扩展 DLL 即可调用已登记的 ASL 函数；出现异常时通过
`PyErr_SetString` 转换为 Python `RuntimeError`。

## 多语言支持矩阵

| 语言 | 调用方式 | 绑定生成 |
|---|---|---|
| Python | CPython C API 动态加载（双向）+ `ctypes` C ABI | `Generators::PythonBindingEmitter` |
| .NET / C# | hostfxr / NativeAOT 导出 + C ABI | `DotNet::CSharpBindingEmitter` |
| Node.js | N-API 动态符号 + 插件导出 + C ABI | `Generators::NodeBindingEmitter` |
| Lua | Lua 5.4 C API 栈编组 + C 闭包导出 | `Generators::LuaBindingEmitter` |
| Java | JNI 动态加载 + C ABI | `Java::JavaBindingEmitter` |
| Rust | cdylib 导出 + C ABI | `Rust::RustBindingEmitter` |
| Go | cgo + C ABI | `Go::GoBindingEmitter` |

## 批次扩充（四轮，共 250 批 Bridge / 340 批 Extension）

* 第一轮 `Bridge/Batches/B0001_B0010.h` ... `B0191_B0200.h`：200 批 × 8 类型 = 1600 个桥接类型；
  `Extension/Batches/` 对应 200 批 × 7 类型 = 1400 个扩展类型。
* 第二轮 `Extension/Batches/B0201_B0210.h` ... `B0291_B0300.h`：100 批 × 20 类型 = 2000 个扩展类型。
* 第三轮 `Bridge/Batches/B0201_B0210.h` ... `B0231_B0240.h`：40 批 × 8 类型 = 320 个桥接治理类型
  （`AbiTypeMap`、`JsonFrameCodec`、`CallbackProxy`、`LifetimeGuard`、
  `VersionNegotiator`、`StructLayout`、`ErrorCatalog`、`MarshalBudget`）；
  `Extension/Batches/B0301_B0310.h` ... `B0331_B0340.h`：40 批 × 20 类型 = 800 个工程结构类型
  （布隆/计数草图/布谷鸟过滤、一致性哈希、树状数组/线段树/稀疏表、前缀树、
  基数排序、有界堆、区间合并、位矩阵、环形缓冲、水位线、频繁项、HLL、
  LRU、批次提交、跳表、时间轮）。
* 第四轮 `Bridge/Batches/B0241_B0250.h`（小范围）：10 批 × 8 类型 = 80 个桥接运行时治理类型
  （`CallTracer`、`HandleArena`、`JsonPathWriter`、`CapabilityToken`、`ArgCoercer`、
  `ResultEnvelope`、`RuntimeMetrics`、`BindingManifest`），与前三轮 16 个原型完全独立。
* 每个批次使用独立命名空间 `ASL::Bridge::B<nnnn>` / `ASL::Extension::B<nnnn>`，
  避免与主库及并行开发冲突；由 `Bridge/Tools/gen_round3.py` 等生成器维护，
  具体类型清单见 `Bridge/Batches/MANIFEST.md` 与 `Extension/Batches/MANIFEST.md`。

## 核心深度优化

`BridgeValue` 对象键采用平行 32 位 FNV-1a 哈希索引、`FromJson(Object)` 直接预留追加、
`DecodeBase64` 预留直写、`WriteJsonTo` 直出 `StringBuilder`；`BridgeRegistry` 函数名
平行哈希筛选；`BridgeHandleTable` 空闲槽内链式复用。以等价朴素实现为基线的
`Bridge/Benchmarks/BridgeBench.cpp` 11 项用例全部 ≥ 1.00x，其中 `ToJsonText` 15.65x、
`Equals` 23.74x、`FindPath` 12.78x、`HandleTable 1024-slot random get` 113.74x。

## 独立测试

```bash
cd Bridge/Tests && ./build.sh release    # 5554 项检查（含真实 CPython / Lua 5.4 双向互操作）
cd Extension/Tests && ./build.sh release # 12940 项检查（340 批次类型）
```

两套测试均不引用主库 `tests/ASL_Tests.cpp`，也不修改根 `build.sh`，可安全并行运行。
