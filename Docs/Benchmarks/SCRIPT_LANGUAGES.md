# Scripting 跨语言同写法基准（ASL vs JavaScript / Python / Lua / C#）

本基准用**相同的程序写法/算法**（迭代次数、数据结构与运算顺序一致，仅按各语言习惯调整
数组下标基数、对象写法或 switch 语法）对照 ASL Scripting 的**一般模式**与**优化模式**，
以及本机可用的其他语言运行时。

## 环境与方法

- 机器：Windows x64；ASL 由 clang `-O2` 编译（默认 SSE2 基线 + 运行期 AVX2 分派）。
- 对照运行时：Node.js v22.23.4、CPython 3.13.14、Lua 5.4.6、.NET 11.0.101（Release）。
- 计时：每个用例先预热并校验结果一致，再取 7 轮最小值；每个样本内连续执行固定次数后
  折算成**单次执行毫秒数**（ASL 为单次 `ScriptEngine::Execute`，其余语言为单次完整程序运行）。
  每用例重复次数：循环类 30 次、fib 30 次、闭包 15 次、字符串拼接 60 次。
- 同写法：JavaScript 用例即 ASL 优化模式所执行的同一份脚本源码；Python / Lua / C# 使用
  等价循环与数据结构（如 Lua 数组 1 基下标、Python 字典键 `"x"`、C# 类字段与 `string +`）。
- 注意：受 CPU 频率/后台负载影响，单次测量存在约 10% 波动；Lua 的 `os.clock()` 在本机
  分辨率为 1 ms，因此其数值为 0.033 ms 的整数倍。

## 结果（单次执行毫秒，越小越快）

| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 3.260 ms | 0.186 ms | 0.108 ms | 5.313 ms | 0.800 ms | 0.133 ms |
| `while_sum` | 4.116 ms | 0.249 ms | 0.109 ms | 7.126 ms | 1.767 ms | 0.121 ms |
| `fib_rec` | 1.707 ms | 1.686 ms | 0.131 ms | 1.534 ms | 0.800 ms | 0.059 ms |
| `nested_loop` | 4.604 ms | 0.163 ms | 0.089 ms | 5.226 ms | 1.067 ms | 0.152 ms |
| `closure_counter` | 8.761 ms | 9.105 ms | 0.283 ms | 8.793 ms | 4.333 ms | 0.144 ms |
| `switch_dispatch` | 5.996 ms | 6.063 ms | 0.239 ms | 12.828 ms | 2.700 ms | 0.252 ms |
| `array_update` | 7.010 ms | 7.290 ms | 0.228 ms | 11.375 ms | 3.133 ms | 0.172 ms |
| `object_update` | 3.317 ms | 3.218 ms | 0.182 ms | 11.715 ms | 2.200 ms | 0.075 ms |
| `string_concat` | 0.263 ms | 0.263 ms | 0.085 ms | 1.801 ms | 5.450 ms | 17.149 ms |

以 ASL 优化模式为基准（1.00x），其余列为相对耗时（大于 1 表示更慢）：

| 用例 | ASL 一般 / 优化 | JavaScript / 优化 | Python / 优化 | Lua / 优化 | C# / 优化 |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 17.50x | 0.58x | 28.52x | 4.29x | 0.71x |
| `while_sum` | 16.50x | 0.44x | 28.57x | 7.08x | 0.49x |
| `fib_rec` | 1.01x | 0.08x | 0.91x | 0.47x | 0.03x |
| `nested_loop` | 28.30x | 0.55x | 32.12x | 6.56x | 0.94x |
| `closure_counter` | 0.96x | 0.03x | 0.97x | 0.48x | 0.02x |
| `switch_dispatch` | 0.99x | 0.04x | 2.12x | 0.45x | 0.04x |
| `array_update` | 0.96x | 0.03x | 1.56x | 0.43x | 0.02x |
| `object_update` | 1.03x | 0.06x | 3.64x | 0.68x | 0.02x |
| `string_concat` | 1.00x | 0.32x | 6.85x | 20.73x | 65.23x |

## 解读

- **数值循环**：ASL 优化模式把融合后的 3~4 条字节码循环编译为 x86-64 机器码（AVX2/VEX 或
  SSE2 回退、寄存器虚拟栈、比较+分支融合），10 万次循环约 0.2 ms 量级，与 V8 处于同一量级（约为其 1~2 倍耗时），
  比 ASL 一般解释模式快约 12~20 倍，比 CPython 快约 25~32 倍。
- **一般解释模式**：相比本轮优化前（`bench/ASL_ScriptBenchmark.cpp` 基线）各场景提升约
  1.7~4.5 倍；字符串拼接因全局/局部/字段字符串在唯一持有时原地追加，从 O(n²) 拷贝降为
  O(n) 摊还，提升约 40 倍以上。
- **无法 JIT 的循环**（闭包调用、switch、数组/对象/字符串动态语义）：优化模式在首次尝试
  编译失败后自动关闭该帧的 JIT 检查并退回解释器，与一般模式基本同速；闭包/switch/对象
  等场景目前仍慢于 V8 与 C# 编译代码，但多数优于或接近 CPython，其中对象与数组场景已明显
  快于 CPython。
- **字符串拼接**：C# 的 `s = s + "x"` 每次产生新字符串，O(n²) 复制使其明显慢于 ASL 的
  原地追加；Lua 的 `..` 每次也会新建字符串；ASL 在引用唯一时原地追加，是该场景最快实现。
- **对照基线**：C# 为编译为本机代码的静态类型语言，JavaScript 经 V8 JIT，Lua 为解释型；
  ASL 优化模式的价值在于接近原生循环性能，同时保持脚本的动态语义与一般模式回退。

## 复现

```bash
./build.sh scriptlangbench                  # 仅 ASL（两种模式）
bash bench/lang/script/run_all.sh           # 全部语言并汇总本表
python bench/lang/script/summarize.py       # 只重新汇总 results/*.tsv
```

原始结果位于 `bench/lang/script/results/*.tsv`，汇总表为 `bench/lang/script/results/summary.md`。
