# ASL API 参考

> 自动生成：由本地文档工具读取头文件。每个类型、方法、函数与公开字段
> 均从源码 XML 注释提取摘要、参数、返回值与说明。

| 指标 | 数量 |
|---|---:|
| 模块 | 60 |
| 头文件 | 1823 |
| 符号总数 | 47448 |
| 已文档化 | 47448 |
| 覆盖率 | 100.00% |

## 模块索引

| 模块 | 头文件 | 类型 | 方法 | 字段 | 符号 | 覆盖率 |
|---|---:|---:|---:|---:|---:|---:|
| [ASL.h](api-ASL.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Agent](api-Agent.md) | 27 | 47 | 198 | 83 | 334 | 100.00% |
| [Algorithms](api-Algorithms.md) | 197 | 269 | 1145 | 206 | 1639 | 100.00% |
| [Bioinformatics](api-Bioinformatics.md) | 6 | 17 | 57 | 30 | 126 | 100.00% |
| [Buffers](api-Buffers.md) | 32 | 58 | 506 | 17 | 587 | 100.00% |
| [Caching](api-Caching.md) | 6 | 30 | 146 | 17 | 201 | 100.00% |
| [Channels](api-Channels.md) | 3 | 14 | 59 | 18 | 95 | 100.00% |
| [Cli](api-Cli.md) | 1 | 1 | 15 | 0 | 16 | 100.00% |
| [CodeDom](api-CodeDom.md) | 47 | 158 | 449 | 239 | 898 | 100.00% |
| [Collections](api-Collections.md) | 125 | 351 | 2338 | 73 | 2767 | 100.00% |
| [ComponentModel](api-ComponentModel.md) | 6 | 40 | 178 | 16 | 234 | 100.00% |
| [Compression](api-Compression.md) | 38 | 67 | 313 | 58 | 448 | 100.00% |
| [Configuration](api-Configuration.md) | 10 | 34 | 182 | 28 | 264 | 100.00% |
| [Core](api-Core.md) | 28 | 166 | 752 | 54 | 1171 | 100.00% |
| [Cryptography](api-Cryptography.md) | 46 | 151 | 615 | 148 | 966 | 100.00% |
| [Data](api-Data.md) | 16 | 85 | 629 | 59 | 851 | 100.00% |
| [Decimal.h](api-Decimal.h.md) | 1 | 21 | 231 | 55 | 311 | 100.00% |
| [Diagnostics](api-Diagnostics.md) | 21 | 109 | 521 | 134 | 827 | 100.00% |
| [Drawing](api-Drawing.md) | 26 | 64 | 494 | 100 | 727 | 100.00% |
| [Dynamic](api-Dynamic.md) | 15 | 29 | 150 | 11 | 203 | 100.00% |
| [Emulation](api-Emulation.md) | 34 | 101 | 444 | 290 | 1064 | 100.00% |
| [Extension.h](api-Extension.h.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Formats](api-Formats.md) | 194 | 635 | 1119 | 1649 | 3674 | 100.00% |
| [Geometry](api-Geometry.md) | 6 | 14 | 37 | 23 | 74 | 100.00% |
| [Globalization](api-Globalization.md) | 17 | 42 | 196 | 105 | 375 | 100.00% |
| [Graphics](api-Graphics.md) | 64 | 543 | 1757 | 1080 | 3568 | 100.00% |
| [Gui](api-Gui.md) | 66 | 377 | 3087 | 1266 | 4892 | 100.00% |
| [Hardware](api-Hardware.md) | 20 | 30 | 111 | 31 | 193 | 100.00% |
| [IO](api-IO.md) | 50 | 205 | 1059 | 139 | 1516 | 100.00% |
| [Imaging](api-Imaging.md) | 25 | 69 | 292 | 189 | 598 | 100.00% |
| [Internal](api-Internal.md) | 1 | 0 | 0 | 0 | 0 | 100.00% |
| [Linq](api-Linq.md) | 4 | 21 | 182 | 11 | 239 | 100.00% |
| [MachineLearning](api-MachineLearning.md) | 29 | 82 | 287 | 106 | 506 | 100.00% |
| [Mathematics](api-Mathematics.md) | 100 | 366 | 2031 | 652 | 3103 | 100.00% |
| [Media](api-Media.md) | 4 | 17 | 76 | 19 | 120 | 100.00% |
| [Memory](api-Memory.md) | 16 | 92 | 434 | 106 | 632 | 100.00% |
| [Microsoft](api-Microsoft.md) | 1 | 3 | 35 | 0 | 45 | 100.00% |
| [Net](api-Net.md) | 97 | 327 | 1287 | 584 | 2634 | 100.00% |
| [Network](api-Network.md) | 10 | 29 | 190 | 46 | 308 | 100.00% |
| [Numerics](api-Numerics.md) | 52 | 69 | 548 | 69 | 696 | 100.00% |
| [OSLibrary](api-OSLibrary.md) | 29 | 100 | 458 | 217 | 1011 | 100.00% |
| [Reactive](api-Reactive.md) | 4 | 48 | 174 | 20 | 242 | 100.00% |
| [Reflection](api-Reflection.md) | 10 | 35 | 333 | 47 | 503 | 100.00% |
| [Resources](api-Resources.md) | 2 | 6 | 46 | 1 | 53 | 100.00% |
| [ReverseEngineering](api-ReverseEngineering.md) | 10 | 46 | 73 | 168 | 413 | 100.00% |
| [Runtime](api-Runtime.md) | 27 | 94 | 653 | 16 | 815 | 100.00% |
| [Scripting](api-Scripting.md) | 49 | 135 | 647 | 238 | 1168 | 100.00% |
| [Security](api-Security.md) | 10 | 41 | 280 | 17 | 396 | 100.00% |
| [Serialization](api-Serialization.md) | 22 | 62 | 457 | 56 | 607 | 100.00% |
| [ServiceProcess](api-ServiceProcess.md) | 2 | 11 | 35 | 12 | 81 | 100.00% |
| [SignalProcessing](api-SignalProcessing.md) | 15 | 54 | 163 | 192 | 444 | 100.00% |
| [String.h](api-String.h.md) | 1 | 50 | 327 | 2 | 379 | 100.00% |
| [Text](api-Text.md) | 103 | 206 | 901 | 208 | 1438 | 100.00% |
| [Threading](api-Threading.md) | 32 | 121 | 717 | 68 | 911 | 100.00% |
| [Time](api-Time.md) | 20 | 51 | 508 | 88 | 665 | 100.00% |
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
