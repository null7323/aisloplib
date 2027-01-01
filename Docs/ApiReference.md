# ASL API 参考

> 自动生成：由本地文档工具读取头文件。每个类型、方法、函数与公开字段
> 均从源码 XML 注释提取摘要、参数、返回值与说明。

| 指标 | 数量 |
|---|---:|
| 模块 | 71 |
| 头文件 | 2487 |
| 符号总数 | 101148 |
| 已文档化 | 101148 |
| 覆盖率 | 100.00% |

## 模块索引

| 模块 | 头文件 | 类型 | 方法 | 字段 | 符号 | 覆盖率 |
|---|---:|---:|---:|---:|---:|---:|
| [ASL.h](api-ASL.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Agent](api-Agent.md) | 28 | 48 | 202 | 83 | 339 | 100.00% |
| [Algorithms](api-Algorithms.md) | 243 | 558 | 2357 | 219 | 3153 | 100.00% |
| [Batches](api-Batches.md) | 50 | 5500 | 36700 | 1400 | 43600 | 100.00% |
| [Bioinformatics](api-Bioinformatics.md) | 7 | 18 | 61 | 30 | 131 | 100.00% |
| [Bridge.h](api-Bridge.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Buffers](api-Buffers.md) | 33 | 72 | 595 | 19 | 692 | 100.00% |
| [Caching](api-Caching.md) | 7 | 31 | 150 | 17 | 206 | 100.00% |
| [Channels](api-Channels.md) | 4 | 15 | 63 | 18 | 100 | 100.00% |
| [Cli](api-Cli.md) | 1 | 1 | 15 | 0 | 16 | 100.00% |
| [CodeDom](api-CodeDom.md) | 52 | 179 | 537 | 243 | 1011 | 100.00% |
| [Collections](api-Collections.md) | 124 | 400 | 2576 | 77 | 3058 | 100.00% |
| [ComponentModel](api-ComponentModel.md) | 7 | 41 | 182 | 16 | 239 | 100.00% |
| [Compression](api-Compression.md) | 21 | 67 | 325 | 58 | 460 | 100.00% |
| [Configuration](api-Configuration.md) | 13 | 39 | 206 | 28 | 293 | 100.00% |
| [Core](api-Core.md) | 32 | 191 | 909 | 74 | 1397 | 100.00% |
| [Cryptography](api-Cryptography.md) | 73 | 184 | 797 | 152 | 1185 | 100.00% |
| [Data](api-Data.md) | 51 | 132 | 813 | 70 | 1093 | 100.00% |
| [Decimal.h](api-Decimal.h.md) | 1 | 21 | 231 | 55 | 311 | 100.00% |
| [Diagnostics](api-Diagnostics.md) | 50 | 146 | 686 | 141 | 1045 | 100.00% |
| [DotNet](api-DotNet.md) | 1 | 10 | 12 | 3 | 25 | 100.00% |
| [Drawing](api-Drawing.md) | 27 | 65 | 498 | 100 | 732 | 100.00% |
| [Dynamic](api-Dynamic.md) | 11 | 30 | 154 | 11 | 208 | 100.00% |
| [Emulation](api-Emulation.md) | 35 | 102 | 448 | 290 | 1069 | 100.00% |
| [Extension.h](api-Extension.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Formats](api-Formats.md) | 546 | 1338 | 2360 | 3379 | 7358 | 100.00% |
| [Generators](api-Generators.md) | 1 | 4 | 4 | 0 | 8 | 100.00% |
| [Geometry](api-Geometry.md) | 11 | 19 | 61 | 23 | 103 | 100.00% |
| [Globalization](api-Globalization.md) | 18 | 43 | 200 | 105 | 380 | 100.00% |
| [Go](api-Go.md) | 1 | 2 | 2 | 0 | 4 | 100.00% |
| [Graphics](api-Graphics.md) | 44 | 544 | 1761 | 1080 | 3573 | 100.00% |
| [Gui](api-Gui.md) | 67 | 378 | 3091 | 1266 | 4897 | 100.00% |
| [Hardware](api-Hardware.md) | 11 | 31 | 115 | 31 | 198 | 100.00% |
| [IO](api-IO.md) | 88 | 252 | 1236 | 144 | 1754 | 100.00% |
| [Imaging](api-Imaging.md) | 30 | 74 | 316 | 189 | 627 | 100.00% |
| [Internal](api-Internal.md) | 2 | 1 | 4 | 0 | 5 | 100.00% |
| [Java](api-Java.md) | 1 | 11 | 32 | 2 | 45 | 100.00% |
| [Linq](api-Linq.md) | 5 | 22 | 186 | 11 | 244 | 100.00% |
| [Lua](api-Lua.md) | 1 | 4 | 46 | 0 | 59 | 100.00% |
| [MachineLearning](api-MachineLearning.md) | 30 | 83 | 291 | 106 | 511 | 100.00% |
| [Mathematics](api-Mathematics.md) | 93 | 386 | 2152 | 655 | 3247 | 100.00% |
| [Media](api-Media.md) | 5 | 18 | 80 | 19 | 125 | 100.00% |
| [Memory](api-Memory.md) | 15 | 94 | 448 | 106 | 648 | 100.00% |
| [Microsoft](api-Microsoft.md) | 2 | 4 | 39 | 0 | 50 | 100.00% |
| [Net](api-Net.md) | 107 | 453 | 1904 | 611 | 3430 | 100.00% |
| [Network](api-Network.md) | 11 | 30 | 194 | 46 | 313 | 100.00% |
| [Node](api-Node.md) | 1 | 6 | 35 | 4 | 49 | 100.00% |
| [Numerics](api-Numerics.md) | 18 | 70 | 563 | 69 | 712 | 100.00% |
| [OSLibrary](api-OSLibrary.md) | 31 | 103 | 495 | 217 | 1051 | 100.00% |
| [Python](api-Python.md) | 1 | 8 | 79 | 7 | 94 | 100.00% |
| [Reactive](api-Reactive.md) | 5 | 49 | 178 | 20 | 247 | 100.00% |
| [Reflection](api-Reflection.md) | 11 | 36 | 337 | 47 | 508 | 100.00% |
| [Resources](api-Resources.md) | 3 | 7 | 50 | 1 | 58 | 100.00% |
| [ReverseEngineering](api-ReverseEngineering.md) | 11 | 47 | 77 | 168 | 418 | 100.00% |
| [Runtime](api-Runtime.md) | 58 | 131 | 822 | 18 | 1023 | 100.00% |
| [Rust](api-Rust.md) | 1 | 5 | 6 | 0 | 11 | 100.00% |
| [Scripting](api-Scripting.md) | 57 | 176 | 919 | 343 | 1668 | 100.00% |
| [Security](api-Security.md) | 11 | 42 | 284 | 17 | 401 | 100.00% |
| [Serialization](api-Serialization.md) | 70 | 119 | 724 | 56 | 931 | 100.00% |
| [ServiceProcess](api-ServiceProcess.md) | 3 | 12 | 39 | 12 | 86 | 100.00% |
| [SignalProcessing](api-SignalProcessing.md) | 16 | 55 | 169 | 192 | 451 | 100.00% |
| [String.h](api-String.h.md) | 1 | 50 | 340 | 2 | 392 | 100.00% |
| [Tests](api-Tests.md) | 1 | 1 | 3 | 2 | 6 | 100.00% |
| [Text](api-Text.md) | 131 | 304 | 1289 | 221 | 1937 | 100.00% |
| [Threading](api-Threading.md) | 25 | 122 | 721 | 68 | 916 | 100.00% |
| [Time](api-Time.md) | 21 | 52 | 537 | 88 | 695 | 100.00% |
| [Timers](api-Timers.md) | 6 | 19 | 73 | 16 | 114 | 100.00% |
| [Transactions](api-Transactions.md) | 5 | 38 | 159 | 16 | 257 | 100.00% |
| [Utility](api-Utility.md) | 21 | 41 | 243 | 36 | 344 | 100.00% |
| [WebUi](api-WebUi.md) | 5 | 14 | 121 | 14 | 149 | 100.00% |
| [Xml](api-Xml.md) | 11 | 75 | 441 | 50 | 688 | 100.00% |

## 重新生成

```bash
python tools/ApiDocGen.py
python Docs/build_site.py
```
