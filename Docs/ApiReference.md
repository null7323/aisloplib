# ASL API 参考

> 自动生成：由本地文档工具读取头文件。每个类型、方法、函数与公开字段
> 均从源码 XML 注释提取摘要、参数、返回值与说明。

| 指标 | 数量 |
|---|---:|
| 模块 | 60 |
| 头文件 | 2606 |
| 符号总数 | 55734 |
| 已文档化 | 55734 |
| 覆盖率 | 100.00% |

## 模块索引

| 模块 | 头文件 | 类型 | 方法 | 字段 | 符号 | 覆盖率 |
|---|---:|---:|---:|---:|---:|---:|
| [ASL.h](api-ASL.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Agent](api-Agent.md) | 27 | 47 | 198 | 83 | 334 | 100.00% |
| [Algorithms](api-Algorithms.md) | 303 | 557 | 2353 | 219 | 3148 | 100.00% |
| [Bioinformatics](api-Bioinformatics.md) | 6 | 17 | 57 | 30 | 126 | 100.00% |
| [Buffers](api-Buffers.md) | 32 | 71 | 586 | 19 | 682 | 100.00% |
| [Caching](api-Caching.md) | 6 | 30 | 146 | 17 | 201 | 100.00% |
| [Channels](api-Channels.md) | 3 | 14 | 59 | 18 | 95 | 100.00% |
| [Cli](api-Cli.md) | 1 | 1 | 15 | 0 | 16 | 100.00% |
| [CodeDom](api-CodeDom.md) | 51 | 178 | 533 | 243 | 1006 | 100.00% |
| [Collections](api-Collections.md) | 149 | 399 | 2566 | 77 | 3047 | 100.00% |
| [ComponentModel](api-ComponentModel.md) | 6 | 40 | 178 | 16 | 234 | 100.00% |
| [Compression](api-Compression.md) | 27 | 66 | 321 | 58 | 455 | 100.00% |
| [Configuration](api-Configuration.md) | 12 | 38 | 202 | 28 | 288 | 100.00% |
| [Core](api-Core.md) | 28 | 166 | 752 | 54 | 1171 | 100.00% |
| [Cryptography](api-Cryptography.md) | 72 | 183 | 792 | 152 | 1179 | 100.00% |
| [Data](api-Data.md) | 50 | 131 | 809 | 70 | 1088 | 100.00% |
| [Decimal.h](api-Decimal.h.md) | 1 | 21 | 231 | 55 | 311 | 100.00% |
| [Diagnostics](api-Diagnostics.md) | 49 | 145 | 682 | 141 | 1040 | 100.00% |
| [Drawing](api-Drawing.md) | 26 | 64 | 494 | 100 | 727 | 100.00% |
| [Dynamic](api-Dynamic.md) | 10 | 29 | 150 | 11 | 203 | 100.00% |
| [Emulation](api-Emulation.md) | 34 | 101 | 444 | 290 | 1064 | 100.00% |
| [Extension.h](api-Extension.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Formats](api-Formats.md) | 545 | 1337 | 2356 | 3379 | 7353 | 100.00% |
| [Geometry](api-Geometry.md) | 10 | 18 | 57 | 23 | 98 | 100.00% |
| [Globalization](api-Globalization.md) | 17 | 42 | 196 | 105 | 375 | 100.00% |
| [Graphics](api-Graphics.md) | 64 | 543 | 1757 | 1080 | 3568 | 100.00% |
| [Gui](api-Gui.md) | 66 | 377 | 3087 | 1266 | 4892 | 100.00% |
| [Hardware](api-Hardware.md) | 20 | 30 | 111 | 31 | 193 | 100.00% |
| [IO](api-IO.md) | 87 | 251 | 1232 | 144 | 1749 | 100.00% |
| [Imaging](api-Imaging.md) | 29 | 73 | 312 | 189 | 622 | 100.00% |
| [Internal](api-Internal.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Linq](api-Linq.md) | 4 | 21 | 182 | 11 | 239 | 100.00% |
| [MachineLearning](api-MachineLearning.md) | 29 | 82 | 287 | 106 | 506 | 100.00% |
| [Mathematics](api-Mathematics.md) | 111 | 385 | 2148 | 655 | 3242 | 100.00% |
| [Media](api-Media.md) | 4 | 17 | 76 | 19 | 120 | 100.00% |
| [Memory](api-Memory.md) | 14 | 93 | 444 | 106 | 643 | 100.00% |
| [Microsoft](api-Microsoft.md) | 1 | 3 | 35 | 0 | 45 | 100.00% |
| [Net](api-Net.md) | 139 | 391 | 1525 | 611 | 2989 | 100.00% |
| [Network](api-Network.md) | 10 | 29 | 190 | 46 | 308 | 100.00% |
| [Numerics](api-Numerics.md) | 52 | 69 | 548 | 69 | 696 | 100.00% |
| [OSLibrary](api-OSLibrary.md) | 29 | 100 | 458 | 217 | 1011 | 100.00% |
| [Reactive](api-Reactive.md) | 4 | 48 | 174 | 20 | 242 | 100.00% |
| [Reflection](api-Reflection.md) | 10 | 35 | 333 | 47 | 503 | 100.00% |
| [Resources](api-Resources.md) | 2 | 6 | 46 | 1 | 53 | 100.00% |
| [ReverseEngineering](api-ReverseEngineering.md) | 10 | 46 | 73 | 168 | 413 | 100.00% |
| [Runtime](api-Runtime.md) | 57 | 130 | 818 | 18 | 1018 | 100.00% |
| [Scripting](api-Scripting.md) | 52 | 148 | 731 | 238 | 1265 | 100.00% |
| [Security](api-Security.md) | 10 | 41 | 280 | 17 | 396 | 100.00% |
| [Serialization](api-Serialization.md) | 69 | 118 | 720 | 56 | 926 | 100.00% |
| [ServiceProcess](api-ServiceProcess.md) | 2 | 11 | 35 | 12 | 81 | 100.00% |
| [SignalProcessing](api-SignalProcessing.md) | 15 | 54 | 163 | 192 | 444 | 100.00% |
| [String.h](api-String.h.md) | 1 | 50 | 330 | 2 | 382 | 100.00% |
| [Text](api-Text.md) | 151 | 303 | 1279 | 221 | 1926 | 100.00% |
| [Threading](api-Threading.md) | 32 | 121 | 717 | 68 | 911 | 100.00% |
| [Time](api-Time.md) | 20 | 51 | 533 | 88 | 690 | 100.00% |
| [Timers](api-Timers.md) | 5 | 18 | 69 | 16 | 109 | 100.00% |
| [Transactions](api-Transactions.md) | 4 | 37 | 155 | 16 | 252 | 100.00% |
| [Utility](api-Utility.md) | 21 | 41 | 243 | 36 | 344 | 100.00% |
| [WebUi](api-WebUi.md) | 4 | 6 | 21 | 5 | 32 | 100.00% |
| [Xml](api-Xml.md) | 10 | 74 | 437 | 50 | 683 | 100.00% |

## 重新生成

```bash
python tools/ApiDocGen.py
python Docs/build_site.py
```
