# ASL 总 Benchmark 报告

> 自动生成：`./tools/bench_all.sh`。所有数字均为同机相对比较（-O2 / NDEBUG / 默认运行期 AVX2 自动分派 + SSE2 回退）。

## 测试环境

| 项目 | 值 |
|---|---|
| 日期 | 2026-12-26 23:34 |
| CPU | x86-64 |
| 编译器 | (Visual Studio 自带 clang) |
| 构建 | clang -std=c++20 -O2 -DNDEBUG（默认未加 -m 开关；运行期检测 CPU 支持后自动进入 AVX2 内核，否则 SSE2/标量回退） |

## 54 模块深度优化总览（第 2234–2287 批）

- 覆盖模块：**54**；优化内核：**162**；每项均与同语义参考实现逐项对拍。
- 加速比：中位数 **13.28x**，平均 **153.10x**，最小 **1.22x**，最大 **2118.55x**；达到 ≥1.00x 的项 **162/162**。
- 明细：`MODULE_PERF.tsv`（模块 / 方法 / 基线 ns / 优化 ns / 加速比）。

### 各模块平均加速比

| 模块 | 内核数 | 平均加速比 | 最佳内核 |
|---|---:|---:|---|
| Agent | 3 | 12.25x | `ToolArgKernelsCountByte` (19.53x) |
| Algorithms | 3 | 17.86x | `SequencePerfKernelsTrailingZeros64` (22.63x) |
| Bioinformatics | 3 | 11.62x | `GenomePerfKernelsCountByte` (19.74x) |
| Buffers | 3 | 261.32x | `BufferPerfKernelsEncodeHex` (750.62x) |
| Caching | 3 | 8.87x | `CacheKeyPerfKernelsHash64` (13.38x) |
| Channels | 3 | 19.35x | `ChannelPerfKernelsTrailingZeros64` (24.51x) |
| CodeDom | 3 | 11.89x | `CodeTextPerfKernelsCountByte` (21.45x) |
| Collections | 3 | 30.41x | `BitsetPerfKernelsPopCountWords` (53.80x) |
| ComponentModel | 3 | 713.67x | `PropertyPerfKernelsPrefixSum` (2118.55x) |
| Compression | 3 | 241.42x | `CodecPerfKernelsEncodeHex` (694.03x) |
| Configuration | 3 | 8.39x | `ConfigKeyPerfKernelsHash64` (13.28x) |
| Core | 3 | 28.64x | `BitCorePerfKernelsPopCountWords` (46.30x) |
| Cryptography | 3 | 246.84x | `DigestPerfKernelsEncodeHex` (707.63x) |
| Data | 3 | 11.03x | `ColumnPerfKernelsCountAsciiClasses` (11.31x) |
| Diagnostics | 3 | 8.88x | `MetricPerfKernelsHash64` (13.53x) |
| Drawing | 3 | 910.07x | `RasterPerfKernelsPrefixSum` (2018.21x) |
| Dynamic | 3 | 29.64x | `VariantPerfKernelsPopCountWords` (51.10x) |
| Emulation | 3 | 13.07x | `DecodePerfKernelsTrailingZeros64` (23.45x) |
| Formats | 3 | 10.57x | `HeaderScanPerfKernelsCountByte` (19.75x) |
| Geometry | 3 | 4.81x | `GeomPerfKernelsSlidingSum` (10.73x) |
| Globalization | 3 | 11.68x | `LocaleTextPerfKernelsHash64` (12.95x) |
| Graphics | 3 | 702.13x | `GpuBufferPerfKernelsPrefixSum` (2039.10x) |
| Gui | 3 | 678.21x | `LayoutPerfKernelsPrefixSum` (2001.33x) |
| Hardware | 3 | 24.77x | `CpuBitsPerfKernelsPopCountWords` (47.99x) |
| IO | 3 | 10.44x | `StreamScanPerfKernelsCountByte` (19.44x) |
| Imaging | 3 | 855.33x | `PixelRowPerfKernelsPrefixSum` (1823.87x) |
| Internal | 3 | 28.61x | `InternalBitsPerfKernelsPopCountWords` (50.85x) |
| Linq | 3 | 14.02x | `QueryPerfKernelsCountByte` (17.95x) |
| MachineLearning | 3 | 5.37x | `TensorPerfKernelsSlidingSum` (10.99x) |
| Mathematics | 3 | 2.05x | `MathKernelPerfKernelsBlockedMatMul4` (2.78x) |
| Media | 3 | 694.84x | `AudioSamplePerfKernelsPrefixSum` (2053.78x) |
| Memory | 3 | 29.80x | `ArenaBitsPerfKernelsPopCountWords` (52.72x) |
| Microsoft | 3 | 7.33x | `Win32TextPerfKernelsCountAsciiClasses` (10.78x) |
| Net | 3 | 11.35x | `PacketScanPerfKernelsCountByte` (18.74x) |
| Network | 3 | 9.07x | `ProtocolPerfKernelsHash64` (12.86x) |
| Numerics | 3 | 677.73x | `MatrixPerfKernelsPrefixSum` (2029.09x) |
| OSLibrary | 3 | 12.12x | `SysInfoPerfKernelsHash64` (13.88x) |
| Reactive | 3 | 14.56x | `EventPerfKernelsCountByte` (18.02x) |
| Reflection | 3 | 28.57x | `MetadataPerfKernelsPopCountWords` (49.79x) |
| Resources | 3 | 12.12x | `ResourceKeyPerfKernelsCountByte` (21.26x) |
| ReverseEngineering | 3 | 255.89x | `BinaryPatternPerfKernelsEncodeHex` (746.90x) |
| Runtime | 3 | 29.51x | `RuntimeBitsPerfKernelsPopCountWords` (50.93x) |
| Scripting | 3 | 13.16x | `BytecodePerfKernelsTrailingZeros64` (24.32x) |
| Security | 3 | 9.42x | `AclScanPerfKernelsHash64` (13.31x) |
| Serialization | 3 | 227.33x | `WirePerfKernelsEncodeHex` (660.21x) |
| ServiceProcess | 3 | 12.55x | `ServicePerfKernelsHash64` (14.11x) |
| SignalProcessing | 3 | 666.29x | `DspPerfKernelsPrefixSum` (1985.73x) |
| Text | 3 | 10.72x | `Utf8PerfKernelsCountByte` (18.67x) |
| Threading | 3 | 29.34x | `SyncBitsPerfKernelsPopCountWords` (53.11x) |
| Time | 3 | 8.04x | `CalendarPerfKernelsHash64` (12.76x) |
| Timers | 3 | 31.34x | `TimerWheelPerfKernelsPopCountWords` (60.35x) |
| Transactions | 3 | 258.28x | `WalPerfKernelsEncodeHex` (740.64x) |
| WebUi | 3 | 274.35x | `MarkupPerfKernelsEncodeHex` (801.37x) |
| Xml | 3 | 10.33x | `MarkupScanPerfKernelsCountByte` (19.67x) |

### 加速比最高与最低的 10 项

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6379456.2500 | 3011.2300 | 2118.55x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6503618.7500 | 3166.6500 | 2053.78x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 7457512.5000 | 3657.2510 | 2039.10x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6540787.5000 | 3223.5110 | 2029.09x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6469737.5000 | 3205.6880 | 2018.21x |
| Gui | `LayoutPerfKernelsPrefixSum` | 6338287.5000 | 3167.0410 | 2001.33x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6200812.5000 | 3122.6810 | 1985.73x |
| Imaging | `PixelRowPerfKernelsPrefixSum` | 6350743.7500 | 3482.0070 | 1823.87x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 67907.0310 | 84.7390 | 801.37x |
| Buffers | `BufferPerfKernelsEncodeHex` | 67942.1880 | 90.5150 | 750.62x |

<details><summary>全部 162 项明细</summary>

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6379456.2500 | 3011.2300 | 2118.55x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6503618.7500 | 3166.6500 | 2053.78x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 7457512.5000 | 3657.2510 | 2039.10x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6540787.5000 | 3223.5110 | 2029.09x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6469737.5000 | 3205.6880 | 2018.21x |
| Gui | `LayoutPerfKernelsPrefixSum` | 6338287.5000 | 3167.0410 | 2001.33x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6200812.5000 | 3122.6810 | 1985.73x |
| Imaging | `PixelRowPerfKernelsPrefixSum` | 6350743.7500 | 3482.0070 | 1823.87x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 67907.0310 | 84.7390 | 801.37x |
| Buffers | `BufferPerfKernelsEncodeHex` | 67942.1880 | 90.5150 | 750.62x |
| ReverseEngineering | `BinaryPatternPerfKernelsEncodeHex` | 75197.2660 | 100.6800 | 746.90x |
| Transactions | `WalPerfKernelsEncodeHex` | 66567.9690 | 89.8780 | 740.64x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 68082.4220 | 93.1430 | 730.94x |
| Cryptography | `DigestPerfKernelsEncodeHex` | 60893.7500 | 86.0530 | 707.63x |
| Compression | `CodecPerfKernelsEncodeHex` | 59206.2500 | 85.3080 | 694.03x |
| Drawing | `RasterPerfKernelsEncodeHex` | 61662.8910 | 88.9870 | 692.94x |
| Serialization | `WirePerfKernelsEncodeHex` | 62924.2190 | 95.3100 | 660.21x |
| Timers | `TimerWheelPerfKernelsPopCountWords` | 13315.2340 | 220.6360 | 60.35x |
| Graphics | `GpuBufferPerfKernelsPopCountWords` | 13439.8440 | 248.8890 | 54.00x |
| Collections | `BitsetPerfKernelsPopCountWords` | 11858.3980 | 220.4190 | 53.80x |
| Threading | `SyncBitsPerfKernelsPopCountWords` | 11945.6050 | 224.9190 | 53.11x |
| Memory | `ArenaBitsPerfKernelsPopCountWords` | 12015.9180 | 227.9390 | 52.72x |
| Dynamic | `VariantPerfKernelsPopCountWords` | 11749.8050 | 229.9260 | 51.10x |
| Runtime | `RuntimeBitsPerfKernelsPopCountWords` | 12237.5980 | 240.2880 | 50.93x |
| Internal | `InternalBitsPerfKernelsPopCountWords` | 11591.8950 | 227.9680 | 50.85x |
| Reflection | `MetadataPerfKernelsPopCountWords` | 11716.6990 | 235.3300 | 49.79x |
| Hardware | `CpuBitsPerfKernelsPopCountWords` | 11597.6560 | 241.6660 | 47.99x |
| Core | `BitCorePerfKernelsPopCountWords` | 13492.2850 | 291.4310 | 46.30x |
| Collections | `BitsetPerfKernelsTrailingZeros64` | 10.0020 | 0.3920 | 25.50x |
| Channels | `ChannelPerfKernelsTrailingZeros64` | 9.8430 | 0.4020 | 24.51x |
| Runtime | `RuntimeBitsPerfKernelsTrailingZeros64` | 9.4910 | 0.3880 | 24.46x |
| Threading | `SyncBitsPerfKernelsTrailingZeros64` | 9.8810 | 0.4050 | 24.41x |
| Scripting | `BytecodePerfKernelsTrailingZeros64` | 9.9820 | 0.4100 | 24.32x |
| Dynamic | `VariantPerfKernelsTrailingZeros64` | 9.9030 | 0.4110 | 24.11x |
| Hardware | `CpuBitsPerfKernelsTrailingZeros64` | 10.0100 | 0.4180 | 23.95x |
| Emulation | `DecodePerfKernelsTrailingZeros64` | 9.4190 | 0.4020 | 23.45x |
| Memory | `ArenaBitsPerfKernelsTrailingZeros64` | 9.3880 | 0.4040 | 23.23x |
| Reflection | `MetadataPerfKernelsTrailingZeros64` | 9.3840 | 0.4040 | 23.23x |
| Algorithms | `SequencePerfKernelsTrailingZeros64` | 8.7670 | 0.3870 | 22.63x |
| Timers | `TimerWheelPerfKernelsTrailingZeros64` | 9.8250 | 0.4360 | 22.55x |
| Gui | `LayoutPerfKernelsTrailingZeros64` | 8.9790 | 0.3980 | 22.54x |
| Internal | `InternalBitsPerfKernelsTrailingZeros64` | 10.5580 | 0.4690 | 22.53x |
| Core | `BitCorePerfKernelsTrailingZeros64` | 10.7300 | 0.4780 | 22.45x |
| CodeDom | `CodeTextPerfKernelsCountByte` | 1419.4150 | 66.1620 | 21.45x |
| Resources | `ResourceKeyPerfKernelsCountByte` | 1419.2380 | 66.7660 | 21.26x |
| Algorithms | `SequencePerfKernelsCountByte` | 1323.1320 | 64.6520 | 20.47x |
| Transactions | `WalPerfKernelsCountByte` | 1376.8920 | 69.3180 | 19.86x |
| Media | `AudioSamplePerfKernelsCountByte` | 1416.5950 | 71.5900 | 19.79x |
| Buffers | `BufferPerfKernelsCountByte` | 1295.4900 | 65.5160 | 19.77x |
| Formats | `HeaderScanPerfKernelsCountByte` | 1463.2080 | 74.0680 | 19.75x |
| Bioinformatics | `GenomePerfKernelsCountByte` | 1319.9580 | 66.8560 | 19.74x |
| Xml | `MarkupScanPerfKernelsCountByte` | 1350.2750 | 68.6580 | 19.67x |
| Channels | `ChannelPerfKernelsCountByte` | 1299.9630 | 66.2180 | 19.63x |
| Agent | `ToolArgKernelsCountByte` | 1302.1120 | 66.6610 | 19.53x |
| IO | `StreamScanPerfKernelsCountByte` | 1362.0360 | 70.0780 | 19.44x |
| Compression | `CodecPerfKernelsCountByte` | 1265.5820 | 65.7750 | 19.24x |
| WebUi | `MarkupPerfKernelsCountByte` | 1329.2420 | 69.0910 | 19.24x |
| Drawing | `RasterPerfKernelsCountByte` | 1421.4050 | 74.6170 | 19.05x |
| Net | `PacketScanPerfKernelsCountByte` | 1426.8130 | 76.1380 | 18.74x |
| Text | `Utf8PerfKernelsCountByte` | 1376.2080 | 73.6940 | 18.67x |
| ReverseEngineering | `BinaryPatternPerfKernelsCountByte` | 1335.4980 | 72.5030 | 18.42x |
| Cryptography | `DigestPerfKernelsCountByte` | 1324.8290 | 72.7560 | 18.21x |
| Reactive | `EventPerfKernelsCountByte` | 1350.6040 | 74.9550 | 18.02x |
| Linq | `QueryPerfKernelsCountByte` | 1340.5400 | 74.7010 | 17.95x |
| Core | `BitCorePerfKernelsCountByte` | 1608.1480 | 93.6370 | 17.17x |
| Cryptography | `DigestPerfKernelsHash64` | 6965.1370 | 474.1030 | 14.69x |
| Transactions | `WalPerfKernelsHash64` | 6460.9380 | 450.4580 | 14.34x |
| ComponentModel | `PropertyPerfKernelsHash64` | 6379.4680 | 451.9170 | 14.12x |
| ServiceProcess | `ServicePerfKernelsHash64` | 6752.0510 | 478.4790 | 14.11x |
| Channels | `ChannelPerfKernelsHash64` | 6285.5220 | 451.9410 | 13.91x |
| OSLibrary | `SysInfoPerfKernelsHash64` | 6297.7050 | 453.7900 | 13.88x |
| Linq | `QueryPerfKernelsHash64` | 6386.2790 | 464.1050 | 13.76x |
| Reactive | `EventPerfKernelsHash64` | 6630.1270 | 482.1040 | 13.75x |
| Dynamic | `VariantPerfKernelsHash64` | 6306.4210 | 460.0460 | 13.71x |
| Buffers | `BufferPerfKernelsHash64` | 6190.0390 | 456.4180 | 13.56x |
| Diagnostics | `MetricPerfKernelsHash64` | 6248.2420 | 461.6580 | 13.53x |
| Emulation | `DecodePerfKernelsHash64` | 6322.0950 | 467.7630 | 13.52x |
| Memory | `ArenaBitsPerfKernelsHash64` | 6975.0980 | 518.7190 | 13.45x |
| Caching | `CacheKeyPerfKernelsHash64` | 6056.5920 | 452.6610 | 13.38x |
| Security | `AclScanPerfKernelsHash64` | 6111.7190 | 459.0210 | 13.31x |
| Configuration | `ConfigKeyPerfKernelsHash64` | 6060.0100 | 456.4790 | 13.28x |
| Graphics | `GpuBufferPerfKernelsHash64` | 6212.7690 | 467.9870 | 13.28x |
| Net | `PacketScanPerfKernelsHash64` | 6361.3040 | 481.3660 | 13.22x |
| Runtime | `RuntimeBitsPerfKernelsHash64` | 6100.7080 | 463.7880 | 13.15x |
| Resources | `ResourceKeyPerfKernelsHash64` | 6220.7030 | 476.5400 | 13.05x |
| Agent | `ToolArgKernelsHash64` | 6144.5560 | 473.4700 | 12.98x |
| Scripting | `BytecodePerfKernelsHash64` | 6389.9170 | 492.7050 | 12.97x |
| Globalization | `LocaleTextPerfKernelsHash64` | 6380.4440 | 492.7730 | 12.95x |
| Network | `ProtocolPerfKernelsHash64` | 6019.0430 | 468.0790 | 12.86x |
| Bioinformatics | `GenomePerfKernelsHash64` | 6316.3330 | 494.3740 | 12.78x |
| Time | `CalendarPerfKernelsHash64` | 6718.7990 | 526.3790 | 12.76x |
| Reflection | `MetadataPerfKernelsHash64` | 6201.6110 | 488.3300 | 12.70x |
| Globalization | `LocaleTextPerfKernelsCountAsciiClasses` | 6040.9670 | 477.0200 | 12.66x |
| Security | `AclScanPerfKernelsCountAsciiClasses` | 5718.4570 | 454.1930 | 12.59x |
| Internal | `InternalBitsPerfKernelsHash64` | 6086.4500 | 489.3660 | 12.44x |
| ServiceProcess | `ServicePerfKernelsCountAsciiClasses` | 5741.4060 | 465.1980 | 12.34x |
| Serialization | `WirePerfKernelsHash64` | 6301.5620 | 518.7820 | 12.15x |
| Network | `ProtocolPerfKernelsParseUInt32` | 43.6720 | 3.6110 | 12.10x |
| Collections | `BitsetPerfKernelsHash64` | 6132.4220 | 514.4780 | 11.92x |
| Reactive | `EventPerfKernelsSlidingSum` | 19072.2660 | 1600.6350 | 11.92x |
| Diagnostics | `MetricPerfKernelsSlidingSum` | 19196.5820 | 1613.6110 | 11.90x |
| SignalProcessing | `DspPerfKernelsSlidingSum` | 19431.5430 | 1640.4660 | 11.85x |
| OSLibrary | `SysInfoPerfKernelsCountAsciiClasses` | 5187.0360 | 453.2210 | 11.44x |
| CodeDom | `CodeTextPerfKernelsCountAsciiClasses` | 5205.3470 | 458.5020 | 11.35x |
| Text | `Utf8PerfKernelsCountAsciiClasses` | 5319.6290 | 469.8490 | 11.32x |
| Data | `ColumnPerfKernelsCountAsciiClasses` | 5225.5860 | 462.2040 | 11.31x |
| Caching | `CacheKeyPerfKernelsSlidingSum` | 17390.3320 | 1539.6610 | 11.29x |
| ServiceProcess | `ServicePerfKernelsSlidingSum` | 17087.2070 | 1524.6340 | 11.21x |
| Imaging | `PixelRowPerfKernelsSlidingSum` | 17804.4920 | 1590.5760 | 11.19x |
| Timers | `TimerWheelPerfKernelsSlidingSum` | 17328.1250 | 1559.5830 | 11.11x |
| OSLibrary | `SysInfoPerfKernelsParseUInt32` | 39.6770 | 3.5960 | 11.03x |
| Compression | `CodecPerfKernelsSlidingSum` | 16730.2730 | 1520.3250 | 11.00x |
| MachineLearning | `TensorPerfKernelsSlidingSum` | 18412.1090 | 1674.9450 | 10.99x |
| Media | `AudioSamplePerfKernelsSlidingSum` | 18077.3440 | 1653.1130 | 10.94x |
| Data | `ColumnPerfKernelsHash64` | 6262.5240 | 574.2310 | 10.91x |
| Data | `ColumnPerfKernelsSlidingSum` | 17251.5620 | 1586.0900 | 10.88x |
| Microsoft | `Win32TextPerfKernelsCountAsciiClasses` | 5384.6440 | 499.6830 | 10.78x |
| Gui | `LayoutPerfKernelsSlidingSum` | 17729.1020 | 1649.5240 | 10.75x |
| Geometry | `GeomPerfKernelsSlidingSum` | 18702.4410 | 1743.5360 | 10.73x |
| Threading | `SyncBitsPerfKernelsSlidingSum` | 16823.8280 | 1603.2290 | 10.49x |
| Algorithms | `SequencePerfKernelsSlidingSum` | 16673.3400 | 1592.2970 | 10.47x |
| Linq | `QueryPerfKernelsSlidingSum` | 17407.6170 | 1680.7620 | 10.36x |
| Time | `CalendarPerfKernelsParseUInt32` | 36.2440 | 3.6350 | 9.97x |
| Formats | `HeaderScanPerfKernelsParseUInt32` | 35.7590 | 3.6850 | 9.70x |
| IO | `StreamScanPerfKernelsParseUInt32` | 33.9230 | 3.5250 | 9.62x |
| Serialization | `WirePerfKernelsParseUInt32` | 37.4280 | 3.8900 | 9.62x |
| Configuration | `ConfigKeyPerfKernelsParseUInt32` | 33.5620 | 3.5200 | 9.54x |
| Globalization | `LocaleTextPerfKernelsParseUInt32` | 39.4150 | 4.1740 | 9.44x |
| Xml | `MarkupScanPerfKernelsParseUInt32` | 34.9930 | 3.7330 | 9.37x |
| Microsoft | `Win32TextPerfKernelsParseUInt32` | 36.8880 | 4.1380 | 8.92x |
| ComponentModel | `PropertyPerfKernelsParseUInt32` | 34.7890 | 4.1700 | 8.34x |
| Agent | `ToolArgKernelsFindFirstInSet` | 496.7960 | 116.9050 | 4.25x |
| MachineLearning | `TensorPerfKernelsBlockedMatMul4` | 46032.4220 | 15430.8590 | 2.98x |
| CodeDom | `CodeTextPerfKernelsFindFirstInSet` | 637.3780 | 223.0150 | 2.86x |
| Mathematics | `MathKernelPerfKernelsBlockedMatMul4` | 43703.1250 | 15748.8280 | 2.78x |
| Numerics | `MatrixPerfKernelsBlockedMatMul4` | 44386.7190 | 15953.0270 | 2.78x |
| Geometry | `GeomPerfKernelsApproxInvSqrt` | 6.3290 | 2.5810 | 2.45x |
| WebUi | `MarkupPerfKernelsFindFirstInSet` | 515.6010 | 210.6200 | 2.45x |
| Hardware | `CpuBitsPerfKernelsFindFirstInSet` | 532.2270 | 224.2600 | 2.37x |
| Security | `AclScanPerfKernelsFindFirstInSet` | 508.6910 | 216.4220 | 2.35x |
| Bioinformatics | `GenomePerfKernelsFindFirstInSet` | 515.3380 | 220.1320 | 2.34x |
| Configuration | `ConfigKeyPerfKernelsFindFirstInSet` | 509.7410 | 218.1500 | 2.34x |
| ReverseEngineering | `BinaryPatternPerfKernelsFindFirstInSet` | 503.1860 | 214.9220 | 2.34x |
| Microsoft | `Win32TextPerfKernelsFindFirstInSet` | 530.1570 | 233.0110 | 2.28x |
| Formats | `HeaderScanPerfKernelsFindFirstInSet` | 517.7000 | 229.1630 | 2.26x |
| Emulation | `DecodePerfKernelsFindFirstInSet` | 530.5850 | 235.5910 | 2.25x |
| IO | `StreamScanPerfKernelsFindFirstInSet` | 518.7680 | 230.3730 | 2.25x |
| Network | `ProtocolPerfKernelsFindFirstInSet` | 508.3500 | 225.5310 | 2.25x |
| Scripting | `BytecodePerfKernelsFindFirstInSet` | 507.5990 | 233.1560 | 2.18x |
| Text | `Utf8PerfKernelsFindFirstInSet` | 490.6680 | 226.6620 | 2.16x |
| MachineLearning | `TensorPerfKernelsApproxInvSqrt` | 5.2690 | 2.4480 | 2.15x |
| Mathematics | `MathKernelPerfKernelsApproxInvSqrt` | 5.3580 | 2.5520 | 2.10x |
| Net | `PacketScanPerfKernelsFindFirstInSet` | 504.5100 | 241.1180 | 2.09x |
| Resources | `ResourceKeyPerfKernelsFindFirstInSet` | 502.4410 | 244.7680 | 2.05x |
| Xml | `MarkupScanPerfKernelsFindFirstInSet` | 497.3630 | 256.8660 | 1.94x |
| Caching | `CacheKeyPerfKernelsFindFirstInSet` | 490.5640 | 253.7860 | 1.93x |
| Time | `CalendarPerfKernelsEvaluatePoly` | 3.5420 | 2.5280 | 1.40x |
| Numerics | `MatrixPerfKernelsEvaluatePoly` | 3.2920 | 2.5120 | 1.31x |
| SignalProcessing | `DspPerfKernelsEvaluatePoly` | 3.4400 | 2.6720 | 1.29x |
| Geometry | `GeomPerfKernelsEvaluatePoly` | 3.3680 | 2.6660 | 1.26x |
| Mathematics | `MathKernelPerfKernelsEvaluatePoly` | 3.4240 | 2.7100 | 1.26x |
| Diagnostics | `MetricPerfKernelsEvaluatePoly` | 3.2180 | 2.6470 | 1.22x |

</details>

## 各基准套件原始结果

### 基础设施微基准（切分 / 多候选查找 / 近似搜索 / 自然序 / 整数转文本）（`infrabench.log`）

```text
Split 8 短字段        : 逐字节   81.9 ns | Split   69.4 ns | Bulk   76.8 ns
Split 8 长字段(128)   : 逐字节  673.0 ns | Split   96.4 ns | Bulk   97.6 ns   0.99x
SplitAny 16x64 单分隔 : 逐字节 4009.4 ns -> 新  103.5 ns  38.75x
SplitAny 16x64 双分隔 : 逐字节 4624.1 ns -> 新  242.8 ns  19.04x
Split 64 字段(24B)    : 逐字节  1053.2 ns -> 新   315.5 ns   3.34x
IndexOfAny 2 候选 458B: 逐字符  146.2 ns -> 新   25.2 ns   5.79x
IndexOfAny 4 候选 458B: 逐字符   20.1 ns -> 新    9.2 ns   2.17x
LastIndexOf(';') 458B : 反向      89.6 ns -> 新   13.6 ns   6.61x
LastIndexOfAny 2 候选 : 反向     114.1 ns -> 新   28.3 ns   4.04x
ApproximateSearch 2KB : 逐窗   1649.1 us -> DP   23.1 us  71.54x
NaturalSort    200 项      : 比较器    0.092 ms -> 键    0.039 ms   2.36x
NaturalSort  20000 项      : 比较器   18.533 ms -> 键    6.881 ms   2.69x
ToText(int64)          : snprintf   69.4 ns -> to_chars    8.5 ns   8.21x
ToText(uint32)         : snprintf   54.1 ns -> to_chars    4.9 ns  11.01x
```

### 近似数学基准（Exp / Log / Pow / Exp2，含相对误差上限）（`approxbench.log`）

```text
相对误差上限: Exp旧=1.593e-13 Exp新=2.562e-09 Log=2.308e-10 Pow=7.029e-09
Exp      : 旧泰勒  16.57 ns -> 新 Estrin   4.31 ns   3.85x  (std::exp   5.01 ns)
Log      : 新 atanh    4.43 ns  (std::log   5.19 ns)   1.17x
Pow      : 新 Log*Exp  16.09 ns  (std::pow  17.44 ns)   1.08x
Exp2     : 新缩放     4.06 ns  (std::exp2   3.89 ns)   0.96x
```

### 54 模块性能内核 A/B 基准（原始 TSV）（`moduleperfbench.log`）

```text
Traceback (most recent call last):
  File "<stdin>", line 15, in <module>
BrokenPipeError: [Errno 32] Broken pipe
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:700:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats/Formats.h:203:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats\GerberLayer.h:259:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  259 |             ParseDigits(text, value);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:701:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression/Compression.h:27:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:126:35: warning: declaration of 'WindowSize' shadows template parameter [-Wmicrosoft-template-shadow]
  126 |         static constexpr SizeType WindowSize = 4096;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:46:24: note: template parameter is declared here
   46 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                        ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:128:35: warning: declaration of 'MinMatch' shadows template parameter [-Wmicrosoft-template-shadow]
  128 |         static constexpr SizeType MinMatch = 3;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:46:50: note: template parameter is declared here
   46 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                                                  ^
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4002:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Diagnostics/LatencyHistogram.h:38:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   38 |             BucketOf(micros, bucket);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4278:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Cryptography/FnvFingerprint.h:20:31: warning: implicit conversion from 'unsigned long long' to 'UInt32' (aka 'unsigned int') changes value from 14695981039346656037 to 2216829733 [-Wconstant-conversion]
   20 |                 UInt32 hash = 0xCBF29CE484222325ull;
      |                        ~~~~   ^~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Cryptography/FnvFingerprint.h:33:47: warning: implicit conversion from 'unsigned long long' to 'UInt32' (aka 'unsigned int') changes value from 14695981039346656037 to 2216829733 [-Wconstant-conversion]
   33 |                 if (data == nullptr) { return 0xCBF29CE484222325ull; }
      |                                        ~~~~~~ ^~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Cryptography/FnvFingerprint.h:34:31: warning: implicit conversion from 'unsigned long long' to 'UInt32' (aka 'unsigned int') changes value from 14695981039346656037 to 2216829733 [-Wconstant-conversion]
   34 |                 UInt32 hash = 0xCBF29CE484222325ull;
      |                        ~~~~   ^~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4410:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/EnvFlag.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4416:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/BoolParseLite.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
9 warnings generated.
module	method	baseline_ns	opt_ns	speedup
Agent	ToolArgKernelsCountByte	1302.112	66.661	19.53x
Agent	ToolArgKernelsFindFirstInSet	496.796	116.905	4.25x
Agent	ToolArgKernelsHash64	6144.556	473.470	12.98x
Algorithms	SequencePerfKernelsSlidingSum	16673.340	1592.297	10.47x
Algorithms	SequencePerfKernelsTrailingZeros64	8.767	0.387	22.63x
Algorithms	SequencePerfKernelsCountByte	1323.132	64.652	20.47x
Bioinformatics	GenomePerfKernelsFindFirstInSet	515.338	220.132	2.34x
Bioinformatics	GenomePerfKernelsHash64	6316.333	494.374	12.78x
Bioinformatics	GenomePerfKernelsCountByte	1319.958	66.856	19.74x
Buffers	BufferPerfKernelsCountByte	1295.490	65.516	19.77x
Buffers	BufferPerfKernelsEncodeHex	67942.188	90.515	750.62x
Buffers	BufferPerfKernelsHash64	6190.039	456.418	13.56x
Caching	CacheKeyPerfKernelsHash64	6056.592	452.661	13.38x
Caching	CacheKeyPerfKernelsSlidingSum	17390.332	1539.661	11.29x
Caching	CacheKeyPerfKernelsFindFirstInSet	490.564	253.786	1.93x
Channels	ChannelPerfKernelsCountByte	1299.963	66.218	19.63x
Channels	ChannelPerfKernelsTrailingZeros64	9.843	0.402	24.51x
Channels	ChannelPerfKernelsHash64	6285.522	451.941	13.91x
CodeDom	CodeTextPerfKernelsCountAsciiClasses	5205.347	458.502	11.35x
CodeDom	CodeTextPerfKernelsFindFirstInSet	637.378	223.015	2.86x
CodeDom	CodeTextPerfKernelsCountByte	1419.415	66.162	21.45x
Collections	BitsetPerfKernelsPopCountWords	11858.398	220.419	53.80x
Collections	BitsetPerfKernelsTrailingZeros64	10.002	0.392	25.50x
Collections	BitsetPerfKernelsHash64	6132.422	514.478	11.92x
ComponentModel	PropertyPerfKernelsParseUInt32	34.789	4.170	8.34x
ComponentModel	PropertyPerfKernelsHash64	6379.468	451.917	14.12x
ComponentModel	PropertyPerfKernelsPrefixSum	6379456.250	3011.230	2118.55x
Compression	CodecPerfKernelsSlidingSum	16730.273	1520.325	11.00x
Compression	CodecPerfKernelsCountByte	1265.582	65.775	19.24x
Compression	CodecPerfKernelsEncodeHex	59206.250	85.308	694.03x
Configuration	ConfigKeyPerfKernelsHash64	6060.010	456.479	13.28x
Configuration	ConfigKeyPerfKernelsParseUInt32	33.562	3.520	9.54x
Configuration	ConfigKeyPerfKernelsFindFirstInSet	509.741	218.150	2.34x
Core	BitCorePerfKernelsTrailingZeros64	10.730	0.478	22.45x
Core	BitCorePerfKernelsPopCountWords	13492.285	291.431	46.30x
Core	BitCorePerfKernelsCountByte	1608.148	93.637	17.17x
Cryptography	DigestPerfKernelsHash64	6965.137	474.103	14.69x
Cryptography	DigestPerfKernelsEncodeHex	60893.750	86.053	707.63x
Cryptography	DigestPerfKernelsCountByte	1324.829	72.756	18.21x
Data	ColumnPerfKernelsSlidingSum	17251.562	1586.090	10.88x
Data	ColumnPerfKernelsCountAsciiClasses	5225.586	462.204	11.31x
Data	ColumnPerfKernelsHash64	6262.524	574.231	10.91x
Diagnostics	MetricPerfKernelsSlidingSum	19196.582	1613.611	11.90x
Diagnostics	MetricPerfKernelsEvaluatePoly	3.218	2.647	1.22x
Diagnostics	MetricPerfKernelsHash64	6248.242	461.658	13.53x
Drawing	RasterPerfKernelsPrefixSum	6469737.500	3205.688	2018.21x
Drawing	RasterPerfKernelsEncodeHex	61662.891	88.987	692.94x
Drawing	RasterPerfKernelsCountByte	1421.405	74.617	19.05x
Dynamic	VariantPerfKernelsTrailingZeros64	9.903	0.411	24.11x
Dynamic	VariantPerfKernelsHash64	6306.421	460.046	13.71x
Dynamic	VariantPerfKernelsPopCountWords	11749.805	229.926	51.10x
Emulation	DecodePerfKernelsFindFirstInSet	530.585	235.591	2.25x
Emulation	DecodePerfKernelsHash64	6322.095	467.763	13.52x
Emulation	DecodePerfKernelsTrailingZeros64	9.419	0.402	23.45x
Formats	HeaderScanPerfKernelsParseUInt32	35.759	3.685	9.70x
Formats	HeaderScanPerfKernelsFindFirstInSet	517.700	229.163	2.26x
Formats	HeaderScanPerfKernelsCountByte	1463.208	74.068	19.75x
Geometry	GeomPerfKernelsApproxInvSqrt	6.329	2.581	2.45x
Geometry	GeomPerfKernelsEvaluatePoly	3.368	2.666	1.26x
Geometry	GeomPerfKernelsSlidingSum	18702.441	1743.536	10.73x
Globalization	LocaleTextPerfKernelsCountAsciiClasses	6040.967	477.020	12.66x
Globalization	LocaleTextPerfKernelsParseUInt32	39.415	4.174	9.44x
Globalization	LocaleTextPerfKernelsHash64	6380.444	492.773	12.95x
Graphics	GpuBufferPerfKernelsPrefixSum	7457512.500	3657.251	2039.10x
Graphics	GpuBufferPerfKernelsPopCountWords	13439.844	248.889	54.00x
Graphics	GpuBufferPerfKernelsHash64	6212.769	467.987	13.28x
Gui	LayoutPerfKernelsSlidingSum	17729.102	1649.524	10.75x
Gui	LayoutPerfKernelsPrefixSum	6338287.500	3167.041	2001.33x
... (94 行，详见 moduleperfbench.log)
```

### 脚本 VM 多场景基准（JavaScript / Lua / Python）（`scriptbench.log`）

```text
case                              best  bytecode
loop accumulate 100k          24.69 ms  instr=15   result=4.99995e+09
while accumulate 100k         42.42 ms  instr=20   result=4.99995e+09
fib(20) recursion              7.59 ms  instr=23   result=6765
object field 100k             31.91 ms  instr=19   result=100000
array index 100k              49.88 ms  instr=25   result=25000
string concat 10k             24.38 ms  instr=16   result=10000
nested loop 300x300           28.12 ms  instr=23   result=2.01152e+09
closure counter 100k          42.83 ms  instr=29   result=100000
switch dispatch 100k          40.67 ms  instr=33   result=250000
lua loop 100k                 16.13 ms  instr=12   result=5.00005e+09
lua closure 100k              49.32 ms  instr=31   result=100000
for-of 100k elements          36.50 ms  instr=29   result=250000
switch 12 cases 100k          48.37 ms  instr=73   result=649984
python for-loop 100k          55.17 ms  instr=26   result=4.99995e+09
python while 100k             41.83 ms  instr=20   result=4.99995e+09
python fib(18) recursion       3.00 ms  instr=26   result=2584
```

### 综合性能冒烟基准（`bench.log`）

```text
Traceback (most recent call last):
  File "<stdin>", line 15, in <module>
BrokenPipeError: [Errno 32] Broken pipe
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:700:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats/Formats.h:203:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats\GerberLayer.h:259:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  259 |             ParseDigits(text, value);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:701:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression/Compression.h:27:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:126:35: warning: declaration of 'WindowSize' shadows template parameter [-Wmicrosoft-template-shadow]
  126 |         static constexpr SizeType WindowSize = 4096;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:46:24: note: template parameter is declared here
   46 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                        ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:128:35: warning: declaration of 'MinMatch' shadows template parameter [-Wmicrosoft-template-shadow]
  128 |         static constexpr SizeType MinMatch = 3;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:46:50: note: template parameter is declared here
   46 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                                                  ^
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4002:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Diagnostics/LatencyHistogram.h:38:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   38 |             BucketOf(micros, bucket);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4278:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Cryptography/FnvFingerprint.h:20:31: warning: implicit conversion from 'unsigned long long' to 'UInt32' (aka 'unsigned int') changes value from 14695981039346656037 to 2216829733 [-Wconstant-conversion]
   20 |                 UInt32 hash = 0xCBF29CE484222325ull;
      |                        ~~~~   ^~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Cryptography/FnvFingerprint.h:33:47: warning: implicit conversion from 'unsigned long long' to 'UInt32' (aka 'unsigned int') changes value from 14695981039346656037 to 2216829733 [-Wconstant-conversion]
   33 |                 if (data == nullptr) { return 0xCBF29CE484222325ull; }
      |                                        ~~~~~~ ^~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Cryptography/FnvFingerprint.h:34:31: warning: implicit conversion from 'unsigned long long' to 'UInt32' (aka 'unsigned int') changes value from 14695981039346656037 to 2216829733 [-Wconstant-conversion]
   34 |                 UInt32 hash = 0xCBF29CE484222325ull;
      |                        ~~~~   ^~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4410:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/EnvFlag.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4416:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/BoolParseLite.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
9 warnings generated.
ASL benchmark
CPU: Intel(R) Core(TM) i9-14900HX
AES-NI=1 SHA-NI=1 AVX2=1
============================================================
  List::PushBack (5M int)                11.60 ms       431.16 Mops/s
  Dictionary insert (1M)                 38.24 ms        26.15 Mops/s
  Dictionary lookup (1M)                 16.72 ms        59.80 Mops/s
  SortedDictionary (红黑树) insert (200K)     29.32 ms         6.82 Mops/s
  Sort 快排 (1M int)                   61.64 ms        16.22 M/s
  PoolAllocator 65536 次分配+释放      0.12 ms       544.77 Mops/s
  BigInt 乘法 (2600×2500 位) ×200     36.88 ms         0.01 Mops/s
  BigInt 除法 (5000 / 2500 位) ×200     60.32 ms         0.00 Mops/s
  2000! 连乘 + 十进制输出          1.57 ms         5.74 kdigits
  SHA-256 (8 MiB)                         7.10 ms      1127.38 MB/s
  AES-128-CBC 加密 (8 MiB)              8.76 ms       912.97 MB/s
  AES-128-CBC 解密 (8 MiB)             12.00 ms       666.82 MB/s
  JSON 解析 (1000 对象 ×200)       113.67 ms        61.90 MB/s
  JSON 写出 (1000 对象 ×200)        78.96 ms        89.11 MB/s
  Regex Matches (6 组) ×20K           242.82 ms        82.36 Kops/s
  Regex IsMatch 邮箱 ×50K            270.48 ms       184.86 Kops/s
  Logger 过滤掉 20K 条                0.50 ms        40.16 Mops/s
  ConcurrentQueue 生产+消费 (200K)     12.22 ms        16.37 Mops/s
  ThreadPool 空任务调度 (20K)       26.96 ms       741.71 Kops/s
  ParallelFor 1M×64 sqrt                25.69 ms   串行   319.34 ms
  ParallelFor 1M×64 sqrt 加速比      25.69 ms        12.43 x
============================================================
```

### 高频路径扫描（含 std 基线）（`hotbench.log`）

```text
D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_HotSweepBenchmark.cpp:692:17: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  692 |                 Text::Utf8Codec::ConvertUtf8ToUtf16(source, wide);
      |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_HotSweepBenchmark.cpp:709:17: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  709 |                 Text::Utf8Codec::ConvertUtf8ToUtf16(source, wide);
      |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_HotSweepBenchmark.cpp:720:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  720 |             Text::Utf8Codec::ConvertUtf8ToUtf16(
      |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  721 |                 Collections::Span<const char>(reinterpret_cast<const char*>(bytes.Data()),
      |                 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  722 |                                               bytes.Count()),
      |                                               ~~~~~~~~~~~~~~~
  723 |                 wide);
      |                 ~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_HotSweepBenchmark.cpp:730:17: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  730 |                 Text::Utf8Codec::ConvertUtf16ToUtf32(source, codePoints);
      |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_HotSweepBenchmark.cpp:741:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  741 |             Text::Utf8Codec::ConvertUtf8ToUtf16(
      |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  742 |                 Collections::Span<const char>(reinterpret_cast<const char*>(bytes.Data()),
      |                 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  743 |                                               bytes.Count()),
      |                                               ~~~~~~~~~~~~~~~
  744 |                 wide);
      |                 ~~~~~
D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_HotSweepBenchmark.cpp:751:17: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  751 |                 Text::Utf8Codec::ConvertUtf16ToUtf8(source, narrow);
      |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
6 warnings generated.
ASL 高频路径扫描（越小越好；vs std > 1.20x 表示需要关注）
== 哈希容器 ==
Dictionary<String,int> insert 200k           25.70 ms     128.5 ns/op  vs std  0.37x
Dictionary<String,int> lookup 200k           20.72 ms     103.6 ns/op  vs std  1.11x  视图键，零分配
Dictionary<int,int> insert 200k               8.25 ms      41.3 ns/op  vs std  0.43x
Dictionary<int,int> lookup 200k               1.35 ms       6.8 ns/op  vs std  0.55x
== 字符串 ==
String(const char*) 200k                      3.46 ms      17.3 ns/op  vs std  0.27x
String concat 200k                           11.73 ms      58.6 ns/op  vs std  0.98x
Substring(4,8) 200k                           2.40 ms      12.0 ns/op  vs std  0.94x
String operator== 200k                        0.55 ms       2.8 ns/op  vs std  0.58x
String hash 200k                              0.70 ms       3.5 ns/op  vs std  0.30x
IndexOf(char) 缓存内 320k                  1.17 ms       3.6 ns/op  vs std  1.05x
ToUpper 1MB                                   0.39 ms       0.0 ns/op  vs std  0.16x
Split(',') 64 fields x 50k                   16.24 ms    324.86 ns/op  vs std   n/a   每次 64 个片段
StringBuilder 1000 appends x200               1.14 ms    5711.5 ns/op  vs std  0.85x
== 数字 <-> 文本 ==
Convert::ToString(Int64) 200k                 4.83 ms      24.1 ns/op  vs std  0.43x  基线 std::to_string
Convert::ToString(double) 200k               13.84 ms      69.2 ns/op  vs std  1.07x  %.15g 口径，含 String 分配
Convert::ToString(double,F3) 200k            10.19 ms      50.9 ns/op  vs std  1.06x
Convert::ToString(UInt64) 200k                4.74 ms      23.7 ns/op  vs std  0.42x  基线 std::to_string
Convert::ToInt64 200k                         4.46 ms      22.3 ns/op  vs std  0.93x
Convert::ToDouble 200k                       13.47 ms      67.4 ns/op  vs std  0.98x
== 编码转换 ==
UTF8 -> UTF16 纯 ASCII                       1.30 ms      0.00 ns/op  vs std   n/a   949 MB/s 不含分配
UTF8 -> UTF16 中英混合                    2.45 ms      0.00 ns/op  vs std   n/a   583 MB/s 不含分配
UTF16 -> UTF32 中英混合                   1.62 ms      0.00 ns/op  vs std   n/a   883 MB/s 不含分配
UTF16 -> UTF8 中英混合                    1.65 ms      0.00 ns/op  vs std   n/a   869 MB/s 不含分配
== 复合格式化 ==
String::Format 3 args 100k                   16.08 ms     160.8 ns/op  vs std  0.51x
```
