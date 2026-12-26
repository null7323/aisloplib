# 跨语言 Benchmark（ASL C++ vs C#/.NET 11 vs CPython 3.13）

> 由 `bench/lang/run_all.sh` 生成：同一台机器（Intel Core i9-14900HX，Windows）上分别运行
> `./build.sh langbench`（ASL C++20，clang -O2 -DNDEBUG）、`dotnet run -c Release`（.NET 11）
> 与 `python bench/lang/python/lang_bench.py`（CPython 3.13）。
> 每项均为多轮取最小值的单次操作耗时，数值越小越好；**加粗**表示该行最快。

## 1. 字符串 / 容器 / 转换 / 解析

| 工作负载（单位 ns/op，除非注明） | ASL | C# (.NET 11) | Python 3.13 | ASL 相对 C# | ASL 相对 Python |
|---|---:|---:|---:|---:|---:|
| StringBuilder 1000 appends ×200 | **2013.5** | 10002.5 | 32876.5 | 4.97x 快 | 16.3x 快 |
| StringBuilder 12 fields ×100k | **131.9** | 184.4 | 1553.2 | 1.40x 快 | 11.8x 快 |
| StringBuilder 1000× "abcd" ×1000 | **1432.5** | 2384.1 | — | 1.66x 快 | — |
| Int64.ToString 200k | **7.6** | 18.8 | 91.3 | 2.47x 快 | 12.0x 快 |
| Double.ToString（G15/repr）200k | **42.5** | 189.7 | 256.9 | 4.46x 快 | 6.05x 快 |
| Split(',') 64 fields ×50k | **231.6** | 1121.0 | 2544.1 | 4.84x 快 | 11.0x 快 |
| Dictionary<string,int> insert 200k | 41.4 | **38.3** | 131.8 | 1.08x 慢 | 3.18x 快 |
| Dictionary<string,int> lookup 200k | 69.6 | **45.3** | 86.2 | 1.54x 慢 | 1.24x 快 |
| Dictionary<int,int> insert 200k | 15.2 | **4.9** | 83.2 | 3.10x 慢 | 5.47x 快 |
| Dictionary<int,int> lookup 200k | **5.4** | 6.1 | 56.2 | 1.13x 快 | 10.4x 快 |
| String concat 200k | 29.7 | **14.6** | 73.9 | 2.03x 慢 | 2.49x 快 |
| Substring(4,8) 200k | 8.0 | **6.8** | 78.3 | 1.18x 慢 | 9.79x 快 |
| ToUpper 1MB（整次 ms） | **0.346 ms** | 0.405 ms | 0.744 ms | 1.17x 快 | 2.15x 快 |
| IndexOf(char) 320k | 4.2 | **4.0** | 52.6 | 1.05x 慢 | 12.5x 快 |
| String.Join 64 parts ×1000 | **266.5** | 337.1 | 668.1 | 1.26x 快 | 2.51x 快 |
| Int64.Parse 200k | 17.3 | **16.7** | 109.7 | 1.04x 慢 | 6.34x 快 |
| Double.Parse 200k | 66.3 | **65.0** | 114.4 | 1.02x 慢 | 1.73x 快 |

说明：

- ASL 是值语义字符串（`String` 自持缓冲 + 23 字符 SSO），C# `string` 为不可变引用、`StringBuilder` 为 UTF-16 对象，
  Python 的字符串同样不可变且带 GIL/对象开销；ASL 与 C# 的差距集中在需要**堆分配**的 `String concat`
  （C# 走 gen0 bump 分配器）与依赖哈希槽内存布局的字符串字典查找上。
- `Dictionary<string,int>` 与 `Dictionary<int,int>` 使用同一开放寻址实现，但按槽位大小自适应负载因子：
  大槽（`sizeof(Element) >= 24`，如 `String` 键 48 字节）取 7/8 使 200k 元素容量从 524288 降到 262144，
  工作集减半；小槽（`int` 键 8 字节）保持 5/8 以压低探测次数。
- 解析与格式化已与 .NET 11 持平或略优：`Int64.ToString`/`Double.ToString` 用 `to_chars` 与两位查表，
  `Int64.Parse`/`Double.Parse` 走零拷贝 `from_chars` 快路径。

## 2. Scripting VM vs CPython 3.13

`./build.sh scriptbench` 每项取 3 次执行的最小总耗时；CPython 数据来自同一基准的 `loop accumulate 100k` / `fib(20) recursion`。

| 场景 | ASL 脚本 VM（ms/次） | CPython 3.13（ms/次） | 相对 CPython |
|---|---:|---:|---|
| JavaScript `for` 累加 100k | 3.51 | 3.40 | 1.03x（与 CPython 基本持平） |
| Python `for i in range(100k)` 累加 | 13.42 | 3.40 | 慢 3.95x（指令数多于 CPython 专用字节码） |
| JavaScript `fib(20)` 递归 | 1.52 | 1.07 | 慢 1.42x |
| Lua 数值 `for` 100k | 3.01 | 3.40 | 1.13x 快于 CPython |

本轮对 VM 的优化（所有语言共享）：

- `VirtualMachine::Step` 强制内联进 `DispatchLoop`（原来每条指令一次跨函数调用）；
- 在 `DispatchLoop` 内加入紧凑的**热指令直通开关**（`Constant` / `GetLocal` / `SetLocal` / `GetGlobal` /
  `SetGlobal` / `IncLocal` / 数值 `Add` / `Sub` / `Mul` / `Mod` / `CompareLocalConst` / `Jump` / `JumpIfFalse` /
  `Pop` / `Dup`），冷指令仍回落 `Step`，错误消息与语义不变；
- 数值运算快路径直接读写栈顶两槽，省去两次 `ScriptValue` 弹出/拷贝与类型分派；
- `IncLocal` 数值快路径直接 `AsNumber() + delta`，不再走 `runtime.Add`；
- `ScriptGlobals::GetGlobalSlot` / `SetGlobalSlot` 强制内联。

优化前后（同一 `scriptbench`，取 3 次执行总耗时）：

| 场景 | 优化前 ms | 优化后 ms | 提速 |
|---|---:|---:|---:|
| JS `loop accumulate 100k` | 24.69 | 10.52 | 2.35x |
| JS `while accumulate 100k` | 42.42 | 20.37 | 2.08x |
| JS `fib(20)` | 7.59 | 4.55 | 1.67x |
| Lua `loop 100k` | 16.13 | 9.02 | 1.79x |
| Python `for-loop 100k` | 55.17 | 40.25 | 1.37x |
| Python `while 100k` | 41.83 | 21.71 | 1.93x |

（1M 迭代隔离探针中 JS 循环 86.5 → 35.2 ms（2.46x）、Python for 182.8 → 115.7 ms（1.58x）、Lua 59.0 → 29.7 ms（1.99x）；
`scriptbench` 数字含每项 3 次重复执行与 Rounds 预热，绝对值随机器负载略有波动。）

## 3. 代码位置

- C#：`bench/lang/csharp/Program.cs`（`LangBench.csproj`，.NET 11，Release）
- Python：`bench/lang/python/lang_bench.py`
- ASL：`bench/ASL_LangBenchmark.cpp`（`./build.sh langbench`）
- 一键运行：`bash bench/lang/run_all.sh`，结果写入 `bench/lang/results/{asl,csharp,python}_result.txt`
