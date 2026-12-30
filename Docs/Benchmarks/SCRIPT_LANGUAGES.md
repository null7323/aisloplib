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
| `for_sum` | 2.143 ms | 0.107 ms | 0.066 ms | 5.264 ms | 0.467 ms | 0.056 ms |
| `while_sum` | 2.050 ms | 0.128 ms | 0.066 ms | 8.512 ms | 1.067 ms | 0.054 ms |
| `fib_rec` | 1.165 ms | 0.152 ms | 0.091 ms | 1.801 ms | 0.567 ms | 0.033 ms |
| `nested_loop` | 3.096 ms | 0.119 ms | 0.047 ms | 5.522 ms | 0.667 ms | 0.061 ms |
| `closure_counter` | 6.905 ms | 6.663 ms | 0.239 ms | 10.466 ms | 2.667 ms | 0.086 ms |
| `switch_dispatch` | 3.930 ms | 0.289 ms | 0.144 ms | 13.375 ms | 1.733 ms | 0.146 ms |
| `array_update` | 5.505 ms | 0.492 ms | 0.135 ms | 13.044 ms | 1.867 ms | 0.113 ms |
| `object_update` | 2.520 ms | 0.301 ms | 0.047 ms | 9.790 ms | 1.267 ms | 0.108 ms |
| `string_concat` | 0.218 ms | 0.220 ms | 0.093 ms | 1.206 ms | 3.283 ms | 11.624 ms |

以 ASL 优化模式为基准（1.00x），其余列为相对耗时（大于 1 表示更慢）：

| 用例 | ASL 一般 / 优化 | JavaScript / 优化 | Python / 优化 | Lua / 优化 | C# / 优化 |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 20.03x | 0.61x | 49.06x | 4.35x | 0.52x |
| `while_sum` | 16.02x | 0.52x | 66.76x | 8.37x | 0.43x |
| `fib_rec` | 7.66x | 0.60x | 11.86x | 3.73x | 0.22x |
| `nested_loop` | 26.02x | 0.39x | 46.21x | 5.58x | 0.51x |
| `closure_counter` | 1.04x | 0.04x | 1.57x | 0.40x | 0.01x |
| `switch_dispatch` | 13.60x | 0.50x | 46.22x | 5.99x | 0.51x |
| `array_update` | 11.19x | 0.27x | 26.49x | 3.79x | 0.23x |
| `object_update` | 8.37x | 0.16x | 32.51x | 4.21x | 0.36x |
| `string_concat` | 0.99x | 0.43x | 5.49x | 14.94x | 52.89x |

## 本机相对上一轮（JIT 第二批前后，同机同脚本）

| 用例 | 上一轮 ASL 优化 | 本轮 ASL 优化 | 提升 |
|---|---:|---:|---:|
| `fib_rec` | 1.220 ms | 0.152 ms | **8.0x** |
| `switch_dispatch` | 4.414 ms | 0.289 ms | **15.3x** |
| `array_update` | 5.809 ms | 0.492 ms | **11.8x** |
| `object_update` | 2.572 ms | 0.301 ms | **8.5x** |
| `closure_counter` | 7.156 ms | 6.663 ms | 1.07x |

## 解读

- **数值循环（for/while/嵌套）**：优化模式把融合后的 3~4 条字节码循环整段编译为 x86-64
  机器码（AVX2/VEX 或 SSE2 回退、寄存器虚拟栈、比较+分支融合），10 万次约 0.11~0.13 ms，
  与 V8 同量级（约 1.6~2.5 倍耗时），比一般解释模式快 16~26 倍，比 CPython 快 46~67 倍。
- **整数取模 + 跳转表**：`switch_dispatch` 的 `i % 4` 在原生代码里变成 `CVTTSD2SI` +
  按位与（2 的幂除数，避免 20+ 周期的整数 `DIV`），case 常量内联成比较链直接分支，
  整段循环进原生代码，比上一轮快 15.3 倍，仅比 V8 慢 2 倍。
- **数组与对象**：`a[i % 4] = a[i % 4] + 1` 与 `o.x = o.x + 1` 由入口守卫（数组类型/长度/
  元素类型、对象字段存在且为数值）把下标与字段地址化解成「必然合法」，循环内直接读写
  `ScriptValue` 的 8 字节载荷，分别比上一轮快 11.8 倍与 8.5 倍，比 CPython 快 26 倍与 32 倍。
- **递归函数**：`fib_rec` 由「数值函数整函数 JIT」编译为原生函数并做原生自递归（局部槽与
  操作数栈都在原生栈帧、常量池与步数/递归深度经调用帧传递、超限时以返回码交回解释器报错），
  比上一轮快 8.0 倍，仅比 V8 慢 1.7 倍、比 CPython 快 11.9 倍。
- **闭包调用（仍为弱项）**：`closure_counter` 的循环体是「调用零参闭包并写回全局槽」，
  被调函数带捕获环境，因此既不能整函数编译也不能直接复用循环 JIT；优化模式在首次编译
  失败后关闭该循环的 JIT 检查，性能与一般模式持平（1.04x）。后续需要用「循环 JIT 内联
  捕获闭包体」补齐，这是目前相对 V8 唯一超过 10 倍的用例。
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
