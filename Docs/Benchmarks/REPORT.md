# ASL 总 Benchmark 报告

> 自动生成：`./tools/bench_all.sh`。所有数字均为同机相对比较（-O2 / SSE2 基线，NDEBUG）。

## 测试环境

| 项目 | 值 |
|---|---|
| 日期 | 2026-12-26 22:34 |
| CPU | x86-64 |
| 编译器 | (Visual Studio 自带 clang) |
| 构建 | clang -std=c++20 -O2 -DNDEBUG（默认 SSE2 基线） |

## 54 模块深度优化总览（第 2234–2287 批）

- 覆盖模块：**54**；优化内核：**162**；每项均与同语义参考实现逐项对拍。
- 加速比：中位数 **6.11x**，平均 **115.59x**，最小 **1.25x**，最大 **2067.33x**；达到 ≥1.00x 的项 **162/162**。
- 明细：`MODULE_PERF.tsv`（模块 / 方法 / 基线 us / 优化 us / 加速比）。

### 各模块平均加速比

| 模块 | 内核数 | 平均加速比 | 最佳内核 |
|---|---:|---:|---|
| Agent | 3 | 4.30x | `ToolArgKernelsHash64` (6.06x) |
| Algorithms | 3 | 12.22x | `SequencePerfKernelsTrailingZeros64` (23.35x) |
| Bioinformatics | 3 | 4.35x | `GenomePerfKernelsHash64` (6.02x) |
| Buffers | 3 | 36.33x | `BufferPerfKernelsEncodeHex` (100.50x) |
| Caching | 3 | 7.23x | `CacheKeyPerfKernelsSlidingSum` (10.95x) |
| Channels | 3 | 10.49x | `ChannelPerfKernelsTrailingZeros64` (22.95x) |
| CodeDom | 3 | 3.97x | `CodeTextPerfKernelsCountAsciiClasses` (4.80x) |
| Collections | 3 | 20.47x | `BitsetPerfKernelsPopCountWords` (30.95x) |
| ComponentModel | 3 | 693.11x | `PropertyPerfKernelsPrefixSum` (2064.63x) |
| Compression | 3 | 37.95x | `CodecPerfKernelsEncodeHex` (100.25x) |
| Configuration | 3 | 6.73x | `ConfigKeyPerfKernelsParseUInt32` (9.61x) |
| Core | 3 | 19.13x | `BitCorePerfKernelsPopCountWords` (32.02x) |
| Cryptography | 3 | 35.98x | `DigestPerfKernelsEncodeHex` (99.35x) |
| Data | 3 | 7.26x | `ColumnPerfKernelsSlidingSum` (10.91x) |
| Diagnostics | 3 | 6.11x | `MetricPerfKernelsSlidingSum` (10.86x) |
| Drawing | 3 | 718.25x | `RasterPerfKernelsPrefixSum` (2051.51x) |
| Dynamic | 3 | 20.68x | `VariantPerfKernelsPopCountWords` (32.39x) |
| Emulation | 3 | 11.77x | `DecodePerfKernelsTrailingZeros64` (24.70x) |
| Formats | 3 | 5.83x | `HeaderScanPerfKernelsParseUInt32` (9.72x) |
| Geometry | 3 | 4.80x | `GeomPerfKernelsSlidingSum` (11.01x) |
| Globalization | 3 | 7.02x | `LocaleTextPerfKernelsParseUInt32` (9.73x) |
| Graphics | 3 | 698.66x | `GpuBufferPerfKernelsPrefixSum` (2057.46x) |
| Gui | 3 | 688.13x | `LayoutPerfKernelsPrefixSum` (2030.96x) |
| Hardware | 3 | 20.32x | `CpuBitsPerfKernelsPopCountWords` (32.18x) |
| IO | 3 | 5.61x | `StreamScanPerfKernelsParseUInt32` (9.82x) |
| Imaging | 3 | 728.25x | `PixelRowPerfKernelsPrefixSum` (2067.33x) |
| Internal | 3 | 20.67x | `InternalBitsPerfKernelsPopCountWords` (32.65x) |
| Linq | 3 | 6.50x | `QueryPerfKernelsSlidingSum` (11.05x) |
| MachineLearning | 3 | 5.38x | `TensorPerfKernelsSlidingSum` (11.03x) |
| Mathematics | 3 | 2.47x | `MathKernelPerfKernelsBlockedMatMul4` (3.98x) |
| Media | 3 | 684.01x | `AudioSamplePerfKernelsPrefixSum` (2038.53x) |
| Memory | 3 | 20.60x | `ArenaBitsPerfKernelsPopCountWords` (31.75x) |
| Microsoft | 3 | 5.93x | `Win32TextPerfKernelsParseUInt32` (8.79x) |
| Net | 3 | 4.36x | `PacketScanPerfKernelsHash64` (6.01x) |
| Network | 3 | 6.24x | `ProtocolPerfKernelsParseUInt32` (8.06x) |
| Numerics | 3 | 682.83x | `MatrixPerfKernelsPrefixSum` (2044.26x) |
| OSLibrary | 3 | 6.81x | `SysInfoPerfKernelsParseUInt32` (9.69x) |
| Reactive | 3 | 6.52x | `EventPerfKernelsSlidingSum` (10.92x) |
| Reflection | 3 | 20.43x | `MetadataPerfKernelsPopCountWords` (32.02x) |
| Resources | 3 | 4.37x | `ResourceKeyPerfKernelsHash64` (6.00x) |
| ReverseEngineering | 3 | 37.09x | `BinaryPatternPerfKernelsEncodeHex` (104.20x) |
| Runtime | 3 | 20.64x | `RuntimeBitsPerfKernelsPopCountWords` (32.07x) |
| Scripting | 3 | 13.39x | `BytecodePerfKernelsTrailingZeros64` (29.49x) |
| Security | 3 | 6.38x | `AclScanPerfKernelsHash64` (7.24x) |
| Serialization | 3 | 42.34x | `WirePerfKernelsEncodeHex` (111.68x) |
| ServiceProcess | 3 | 7.31x | `ServicePerfKernelsSlidingSum` (10.97x) |
| SignalProcessing | 3 | 689.90x | `DspPerfKernelsPrefixSum` (2057.79x) |
| Text | 3 | 4.48x | `Utf8PerfKernelsFindFirstInSet` (6.18x) |
| Threading | 3 | 21.99x | `SyncBitsPerfKernelsPopCountWords` (32.02x) |
| Time | 3 | 5.69x | `CalendarPerfKernelsParseUInt32` (10.02x) |
| Timers | 3 | 22.60x | `TimerWheelPerfKernelsPopCountWords` (32.38x) |
| Transactions | 3 | 36.12x | `WalPerfKernelsEncodeHex` (99.77x) |
| WebUi | 3 | 36.17x | `MarkupPerfKernelsEncodeHex` (101.66x) |
| Xml | 3 | 5.50x | `MarkupScanPerfKernelsParseUInt32` (9.63x) |

### 加速比最高与最低的 10 项

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| Imaging | `PixelRowPerfKernelsPrefixSum` | 6261893.7500 | 3028.9790 | 2067.33x |
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6194687.5000 | 3000.3910 | 2064.63x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6239887.5000 | 3032.3240 | 2057.79x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 6178000.0000 | 3002.7340 | 2057.46x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6183681.2500 | 3014.2090 | 2051.51x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6157337.5000 | 3012.0120 | 2044.26x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6169237.5000 | 3026.3180 | 2038.53x |
| Gui | `LayoutPerfKernelsPrefixSum` | 6186887.5000 | 3046.2890 | 2030.96x |
| Serialization | `WirePerfKernelsEncodeHex` | 68206.6410 | 610.7240 | 111.68x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 64207.0310 | 605.2060 | 106.09x |

<details><summary>全部 162 项明细</summary>

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| Imaging | `PixelRowPerfKernelsPrefixSum` | 6261893.7500 | 3028.9790 | 2067.33x |
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6194687.5000 | 3000.3910 | 2064.63x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6239887.5000 | 3032.3240 | 2057.79x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 6178000.0000 | 3002.7340 | 2057.46x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6183681.2500 | 3014.2090 | 2051.51x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6157337.5000 | 3012.0120 | 2044.26x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6169237.5000 | 3026.3180 | 2038.53x |
| Gui | `LayoutPerfKernelsPrefixSum` | 6186887.5000 | 3046.2890 | 2030.96x |
| Serialization | `WirePerfKernelsEncodeHex` | 68206.6410 | 610.7240 | 111.68x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 64207.0310 | 605.2060 | 106.09x |
| ReverseEngineering | `BinaryPatternPerfKernelsEncodeHex` | 62190.6250 | 596.8260 | 104.20x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 60640.2340 | 596.4840 | 101.66x |
| Drawing | `RasterPerfKernelsEncodeHex` | 60207.8120 | 597.6010 | 100.75x |
| Buffers | `BufferPerfKernelsEncodeHex` | 59976.1720 | 596.7530 | 100.50x |
| Compression | `CodecPerfKernelsEncodeHex` | 60885.1560 | 607.3360 | 100.25x |
| Transactions | `WalPerfKernelsEncodeHex` | 60228.9060 | 603.6500 | 99.77x |
| Cryptography | `DigestPerfKernelsEncodeHex` | 59837.8910 | 602.2640 | 99.35x |
| Internal | `InternalBitsPerfKernelsPopCountWords` | 11830.4690 | 362.3170 | 32.65x |
| Graphics | `GpuBufferPerfKernelsPopCountWords` | 11766.8950 | 362.8520 | 32.43x |
| Dynamic | `VariantPerfKernelsPopCountWords` | 11759.6680 | 363.0650 | 32.39x |
| Timers | `TimerWheelPerfKernelsPopCountWords` | 11627.1480 | 359.0530 | 32.38x |
| Hardware | `CpuBitsPerfKernelsPopCountWords` | 11548.3400 | 358.8670 | 32.18x |
| Runtime | `RuntimeBitsPerfKernelsPopCountWords` | 11675.0980 | 364.0240 | 32.07x |
| Core | `BitCorePerfKernelsPopCountWords` | 11576.3670 | 361.5650 | 32.02x |
| Reflection | `MetadataPerfKernelsPopCountWords` | 11718.2620 | 366.0220 | 32.02x |
| Threading | `SyncBitsPerfKernelsPopCountWords` | 11691.7970 | 365.1030 | 32.02x |
| Memory | `ArenaBitsPerfKernelsPopCountWords` | 11652.6370 | 366.9860 | 31.75x |
| Collections | `BitsetPerfKernelsPopCountWords` | 11729.5900 | 378.9920 | 30.95x |
| Scripting | `BytecodePerfKernelsTrailingZeros64` | 11.2310 | 0.3810 | 29.49x |
| Emulation | `DecodePerfKernelsTrailingZeros64` | 9.5520 | 0.3870 | 24.70x |
| Timers | `TimerWheelPerfKernelsTrailingZeros64` | 9.4400 | 0.3870 | 24.42x |
| Collections | `BitsetPerfKernelsTrailingZeros64` | 9.7380 | 0.4020 | 24.24x |
| Hardware | `CpuBitsPerfKernelsTrailingZeros64` | 9.2260 | 0.3810 | 24.21x |
| Memory | `ArenaBitsPerfKernelsTrailingZeros64` | 9.3420 | 0.3860 | 24.17x |
| Runtime | `RuntimeBitsPerfKernelsTrailingZeros64` | 9.3260 | 0.3930 | 23.75x |
| Dynamic | `VariantPerfKernelsTrailingZeros64` | 9.0250 | 0.3820 | 23.64x |
| Algorithms | `SequencePerfKernelsTrailingZeros64` | 8.9060 | 0.3810 | 23.35x |
| Internal | `InternalBitsPerfKernelsTrailingZeros64` | 8.9840 | 0.3860 | 23.29x |
| Reflection | `MetadataPerfKernelsTrailingZeros64` | 8.9440 | 0.3860 | 23.18x |
| Threading | `SyncBitsPerfKernelsTrailingZeros64` | 8.9600 | 0.3890 | 23.04x |
| Channels | `ChannelPerfKernelsTrailingZeros64` | 8.8380 | 0.3850 | 22.95x |
| Core | `BitCorePerfKernelsTrailingZeros64` | 8.8560 | 0.3870 | 22.86x |
| Gui | `LayoutPerfKernelsTrailingZeros64` | 8.6000 | 0.3830 | 22.45x |
| Imaging | `PixelRowPerfKernelsSlidingSum` | 16912.6950 | 1493.6520 | 11.32x |
| Compression | `CodecPerfKernelsSlidingSum` | 16683.0080 | 1495.6180 | 11.15x |
| Linq | `QueryPerfKernelsSlidingSum` | 16634.1800 | 1505.1760 | 11.05x |
| MachineLearning | `TensorPerfKernelsSlidingSum` | 16595.4100 | 1505.2310 | 11.03x |
| Media | `AudioSamplePerfKernelsSlidingSum` | 16637.7930 | 1509.6800 | 11.02x |
| Algorithms | `SequencePerfKernelsSlidingSum` | 16849.9020 | 1530.2250 | 11.01x |
| Geometry | `GeomPerfKernelsSlidingSum` | 16926.2700 | 1536.7800 | 11.01x |
| Timers | `TimerWheelPerfKernelsSlidingSum` | 16693.8480 | 1515.7960 | 11.01x |
| Gui | `LayoutPerfKernelsSlidingSum` | 16568.5550 | 1508.6910 | 10.98x |
| ServiceProcess | `ServicePerfKernelsSlidingSum` | 16500.0000 | 1504.6140 | 10.97x |
| Caching | `CacheKeyPerfKernelsSlidingSum` | 16616.9920 | 1516.8950 | 10.95x |
| Reactive | `EventPerfKernelsSlidingSum` | 16723.6330 | 1531.5730 | 10.92x |
| Threading | `SyncBitsPerfKernelsSlidingSum` | 16605.9570 | 1520.5990 | 10.92x |
| Data | `ColumnPerfKernelsSlidingSum` | 16601.8550 | 1521.2890 | 10.91x |
| Diagnostics | `MetricPerfKernelsSlidingSum` | 16465.3320 | 1516.2900 | 10.86x |
| SignalProcessing | `DspPerfKernelsSlidingSum` | 16652.9300 | 1569.5010 | 10.61x |
| Time | `CalendarPerfKernelsParseUInt32` | 34.4300 | 3.4360 | 10.02x |
| IO | `StreamScanPerfKernelsParseUInt32` | 33.6890 | 3.4310 | 9.82x |
| Globalization | `LocaleTextPerfKernelsParseUInt32` | 33.4670 | 3.4380 | 9.73x |
| Formats | `HeaderScanPerfKernelsParseUInt32` | 33.4560 | 3.4430 | 9.72x |
| OSLibrary | `SysInfoPerfKernelsParseUInt32` | 33.4670 | 3.4550 | 9.69x |
| Xml | `MarkupScanPerfKernelsParseUInt32` | 33.5280 | 3.4830 | 9.63x |
| Configuration | `ConfigKeyPerfKernelsParseUInt32` | 33.4320 | 3.4810 | 9.61x |
| Serialization | `WirePerfKernelsParseUInt32` | 37.3730 | 3.9490 | 9.46x |
| Microsoft | `Win32TextPerfKernelsParseUInt32` | 34.1140 | 3.8810 | 8.79x |
| ComponentModel | `PropertyPerfKernelsParseUInt32` | 33.5740 | 4.0860 | 8.22x |
| Network | `ProtocolPerfKernelsParseUInt32` | 33.4450 | 4.1480 | 8.06x |
| Security | `AclScanPerfKernelsHash64` | 7876.9780 | 1088.3480 | 7.24x |
| ComponentModel | `PropertyPerfKernelsHash64` | 6459.9370 | 997.4670 | 6.48x |
| Globalization | `LocaleTextPerfKernelsHash64` | 6244.1890 | 995.9960 | 6.27x |
| Collections | `BitsetPerfKernelsHash64` | 6177.0260 | 994.2320 | 6.21x |
| Emulation | `DecodePerfKernelsHash64` | 6138.5250 | 989.3190 | 6.20x |
| Reactive | `EventPerfKernelsHash64` | 6126.2940 | 991.4310 | 6.18x |
| Text | `Utf8PerfKernelsFindFirstInSet` | 2297.7780 | 371.9250 | 6.18x |
| Diagnostics | `MetricPerfKernelsHash64` | 6082.9350 | 988.5560 | 6.15x |
| Network | `ProtocolPerfKernelsHash64` | 6124.7560 | 995.3370 | 6.15x |
| Scripting | `BytecodePerfKernelsHash64` | 6063.4280 | 988.7630 | 6.13x |
| Cryptography | `DigestPerfKernelsHash64` | 6151.7820 | 1005.8960 | 6.12x |
| Data | `ColumnPerfKernelsHash64` | 6081.5430 | 996.8570 | 6.10x |
| Graphics | `GpuBufferPerfKernelsHash64` | 6067.6510 | 994.8490 | 6.10x |
| Reflection | `MetadataPerfKernelsHash64` | 6082.6170 | 996.4900 | 6.10x |
| Runtime | `RuntimeBitsPerfKernelsHash64` | 6037.4760 | 991.3020 | 6.09x |
| Internal | `InternalBitsPerfKernelsHash64` | 6109.1550 | 1007.1780 | 6.07x |
| Agent | `ToolArgKernelsHash64` | 6025.9770 | 994.5070 | 6.06x |
| Channels | `ChannelPerfKernelsHash64` | 6031.0550 | 995.5570 | 6.06x |
| Linq | `QueryPerfKernelsHash64` | 5992.8710 | 988.7880 | 6.06x |
| Transactions | `WalPerfKernelsHash64` | 6025.7810 | 994.9950 | 6.06x |
| Configuration | `ConfigKeyPerfKernelsHash64` | 6025.9770 | 998.4070 | 6.04x |
| ServiceProcess | `ServicePerfKernelsHash64` | 5990.4300 | 991.7600 | 6.04x |
| Caching | `CacheKeyPerfKernelsHash64` | 6043.6040 | 1001.9840 | 6.03x |
| Bioinformatics | `GenomePerfKernelsHash64` | 6025.3910 | 1000.4390 | 6.02x |
| Buffers | `BufferPerfKernelsHash64` | 6041.0890 | 1003.8090 | 6.02x |
| Net | `PacketScanPerfKernelsHash64` | 6053.4420 | 1006.4030 | 6.01x |
| Security | `AclScanPerfKernelsFindFirstInSet` | 2395.2880 | 398.7300 | 6.01x |
| Dynamic | `VariantPerfKernelsHash64` | 6029.0040 | 1004.0890 | 6.00x |
| Resources | `ResourceKeyPerfKernelsHash64` | 6027.4170 | 1004.1990 | 6.00x |
| OSLibrary | `SysInfoPerfKernelsHash64` | 5993.4080 | 1004.9500 | 5.96x |
| Security | `AclScanPerfKernelsCountAsciiClasses` | 6877.4170 | 1166.3330 | 5.90x |
| Serialization | `WirePerfKernelsHash64` | 6067.1390 | 1031.3840 | 5.88x |
| Memory | `ArenaBitsPerfKernelsHash64` | 6143.6040 | 1047.3880 | 5.87x |
| Time | `CalendarPerfKernelsHash64` | 6002.4170 | 1043.4450 | 5.75x |
| Formats | `HeaderScanPerfKernelsFindFirstInSet` | 2003.7840 | 378.0500 | 5.30x |
| Globalization | `LocaleTextPerfKernelsCountAsciiClasses` | 5631.9340 | 1115.2770 | 5.05x |
| ServiceProcess | `ServicePerfKernelsCountAsciiClasses` | 5253.7350 | 1068.4200 | 4.92x |
| CodeDom | `CodeTextPerfKernelsCountAsciiClasses` | 5113.1840 | 1064.9480 | 4.80x |
| OSLibrary | `SysInfoPerfKernelsCountAsciiClasses` | 5073.4130 | 1059.0450 | 4.79x |
| Data | `ColumnPerfKernelsCountAsciiClasses` | 5120.5570 | 1071.0330 | 4.78x |
| Microsoft | `Win32TextPerfKernelsCountAsciiClasses` | 5966.9680 | 1259.2650 | 4.74x |
| Text | `Utf8PerfKernelsCountAsciiClasses` | 5049.6580 | 1065.8260 | 4.74x |
| Caching | `CacheKeyPerfKernelsFindFirstInSet` | 1722.4790 | 364.9550 | 4.72x |
| Resources | `ResourceKeyPerfKernelsFindFirstInSet` | 1677.7650 | 365.6950 | 4.59x |
| ReverseEngineering | `BinaryPatternPerfKernelsFindFirstInSet` | 1668.6160 | 363.5130 | 4.59x |
| CodeDom | `CodeTextPerfKernelsFindFirstInSet` | 1669.6410 | 364.8280 | 4.58x |
| Hardware | `CpuBitsPerfKernelsFindFirstInSet` | 1656.1950 | 362.0330 | 4.57x |
| Net | `PacketScanPerfKernelsFindFirstInSet` | 1694.9650 | 371.2010 | 4.57x |
| Bioinformatics | `GenomePerfKernelsFindFirstInSet` | 1656.0420 | 363.1610 | 4.56x |
| IO | `StreamScanPerfKernelsFindFirstInSet` | 1670.9170 | 368.1630 | 4.54x |
| Scripting | `BytecodePerfKernelsFindFirstInSet` | 1664.2330 | 366.6460 | 4.54x |
| Configuration | `ConfigKeyPerfKernelsFindFirstInSet` | 1658.5330 | 365.8840 | 4.53x |
| Network | `ProtocolPerfKernelsFindFirstInSet` | 1666.7970 | 368.5960 | 4.52x |
| Agent | `ToolArgKernelsFindFirstInSet` | 1685.6930 | 380.1320 | 4.43x |
| Xml | `MarkupScanPerfKernelsFindFirstInSet` | 1646.3620 | 371.9960 | 4.43x |
| Emulation | `DecodePerfKernelsFindFirstInSet` | 1664.2640 | 377.1790 | 4.41x |
| WebUi | `MarkupPerfKernelsFindFirstInSet` | 1675.4210 | 382.2110 | 4.38x |
| Microsoft | `Win32TextPerfKernelsFindFirstInSet` | 1639.5750 | 385.9480 | 4.25x |
| Mathematics | `MathKernelPerfKernelsBlockedMatMul4` | 58401.5620 | 14669.9220 | 3.98x |
| MachineLearning | `TensorPerfKernelsBlockedMatMul4` | 40841.0160 | 13938.9650 | 2.93x |
| Numerics | `MatrixPerfKernelsBlockedMatMul4` | 40515.2340 | 13848.3400 | 2.93x |
| CodeDom | `CodeTextPerfKernelsCountByte` | 1285.5770 | 508.9230 | 2.53x |
| Text | `Utf8PerfKernelsCountByte` | 1281.7750 | 508.1540 | 2.52x |
| Transactions | `WalPerfKernelsCountByte` | 1276.8620 | 507.5810 | 2.52x |
| Core | `BitCorePerfKernelsCountByte` | 1270.8310 | 506.7810 | 2.51x |
| Resources | `ResourceKeyPerfKernelsCountByte` | 1275.1830 | 508.0320 | 2.51x |
| Media | `AudioSamplePerfKernelsCountByte` | 1265.9180 | 508.4110 | 2.49x |
| Net | `PacketScanPerfKernelsCountByte` | 1260.2290 | 505.4990 | 2.49x |
| ReverseEngineering | `BinaryPatternPerfKernelsCountByte` | 1263.3850 | 507.2810 | 2.49x |
| Bioinformatics | `GenomePerfKernelsCountByte` | 1260.5960 | 508.6300 | 2.48x |
| Drawing | `RasterPerfKernelsCountByte` | 1259.2770 | 507.8980 | 2.48x |
| WebUi | `MarkupPerfKernelsCountByte` | 1272.3330 | 512.1280 | 2.48x |
| Buffers | `BufferPerfKernelsCountByte` | 1256.9580 | 508.0440 | 2.47x |
| Channels | `ChannelPerfKernelsCountByte` | 1251.6480 | 507.5740 | 2.47x |
| Cryptography | `DigestPerfKernelsCountByte` | 1252.6860 | 508.0440 | 2.47x |
| Reactive | `EventPerfKernelsCountByte` | 1255.0960 | 508.5570 | 2.47x |
| Compression | `CodecPerfKernelsCountByte` | 1253.0940 | 510.2110 | 2.46x |
| Formats | `HeaderScanPerfKernelsCountByte` | 1260.8700 | 512.5240 | 2.46x |
| IO | `StreamScanPerfKernelsCountByte` | 1247.9800 | 507.9470 | 2.46x |
| Xml | `MarkupScanPerfKernelsCountByte` | 1266.6380 | 516.3210 | 2.45x |
| Agent | `ToolArgKernelsCountByte` | 1245.7760 | 514.2030 | 2.42x |
| Linq | `QueryPerfKernelsCountByte` | 1258.2890 | 524.9330 | 2.40x |
| Algorithms | `SequencePerfKernelsCountByte` | 1249.6340 | 542.8890 | 2.30x |
| MachineLearning | `TensorPerfKernelsApproxInvSqrt` | 5.0950 | 2.3320 | 2.18x |
| Mathematics | `MathKernelPerfKernelsApproxInvSqrt` | 5.0870 | 2.3500 | 2.16x |
| Geometry | `GeomPerfKernelsApproxInvSqrt` | 5.0590 | 2.3550 | 2.15x |
| Diagnostics | `MetricPerfKernelsEvaluatePoly` | 3.2100 | 2.4540 | 1.31x |
| Time | `CalendarPerfKernelsEvaluatePoly` | 3.2540 | 2.4830 | 1.31x |
| Numerics | `MatrixPerfKernelsEvaluatePoly` | 3.1790 | 2.4730 | 1.29x |
| SignalProcessing | `DspPerfKernelsEvaluatePoly` | 3.1990 | 2.4730 | 1.29x |
| Mathematics | `MathKernelPerfKernelsEvaluatePoly` | 3.2020 | 2.4950 | 1.28x |
| Geometry | `GeomPerfKernelsEvaluatePoly` | 3.1890 | 2.5550 | 1.25x |

</details>

## 各基准套件原始结果

### 基础设施微基准（切分 / 多候选查找 / 近似搜索 / 自然序 / 整数转文本）（`infrabench.log`）

```text
Split 8 短字段        : 逐字节   78.3 ns | Split   69.1 ns | Bulk   68.7 ns
Split 8 长字段(128)   : 逐字节  692.6 ns | Split  115.4 ns | Bulk  108.4 ns   1.06x
SplitAny 16x64 单分隔 : 逐字节 2572.0 ns -> 新  117.3 ns  21.92x
SplitAny 16x64 双分隔 : 逐字节 3063.4 ns -> 新  309.0 ns   9.91x
Split 64 字段(24B)    : 逐字节  1033.4 ns -> 新   364.3 ns   2.84x
IndexOfAny 2 候选 458B: 逐字符  146.6 ns -> 新   16.4 ns   8.93x
IndexOfAny 4 候选 458B: 逐字符   19.6 ns -> 新    4.4 ns   4.42x
LastIndexOf(';') 458B : 反向      88.8 ns -> 新   26.6 ns   3.34x
LastIndexOfAny 2 候选 : 反向     115.8 ns -> 新   16.2 ns   7.16x
ApproximateSearch 2KB : 逐窗   1665.8 us -> DP   23.0 us  72.36x
NaturalSort    200 项      : 比较器    0.095 ms -> 键    0.042 ms   2.27x
NaturalSort  20000 项      : 比较器   18.906 ms -> 键    6.988 ms   2.71x
ToText(int64)          : snprintf   69.9 ns -> to_chars   13.5 ns   5.16x
ToText(uint32)         : snprintf   55.2 ns -> to_chars    4.9 ns  11.25x
```

### 近似数学基准（Exp / Log / Pow / Exp2，含相对误差上限）（`approxbench.log`）

```text
相对误差上限: Exp旧=1.593e-13 Exp新=2.562e-09 Log=2.308e-10 Pow=7.029e-09
Exp      : 旧泰勒  16.47 ns -> 新 Estrin   4.02 ns   4.10x  (std::exp   4.64 ns)
Log      : 新 atanh    4.09 ns  (std::log   4.93 ns)   1.21x
Pow      : 新 Log*Exp  15.82 ns  (std::pow  17.13 ns)   1.08x
Exp2     : 新缩放     3.77 ns  (std::exp2   3.81 ns)   1.01x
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
Agent	ToolArgKernelsCountByte	1245.776	514.203	2.42x
Agent	ToolArgKernelsFindFirstInSet	1685.693	380.132	4.43x
Agent	ToolArgKernelsHash64	6025.977	994.507	6.06x
Algorithms	SequencePerfKernelsSlidingSum	16849.902	1530.225	11.01x
Algorithms	SequencePerfKernelsTrailingZeros64	8.906	0.381	23.35x
Algorithms	SequencePerfKernelsCountByte	1249.634	542.889	2.30x
Bioinformatics	GenomePerfKernelsFindFirstInSet	1656.042	363.161	4.56x
Bioinformatics	GenomePerfKernelsHash64	6025.391	1000.439	6.02x
Bioinformatics	GenomePerfKernelsCountByte	1260.596	508.630	2.48x
Buffers	BufferPerfKernelsCountByte	1256.958	508.044	2.47x
Buffers	BufferPerfKernelsEncodeHex	59976.172	596.753	100.50x
Buffers	BufferPerfKernelsHash64	6041.089	1003.809	6.02x
Caching	CacheKeyPerfKernelsHash64	6043.604	1001.984	6.03x
Caching	CacheKeyPerfKernelsSlidingSum	16616.992	1516.895	10.95x
Caching	CacheKeyPerfKernelsFindFirstInSet	1722.479	364.955	4.72x
Channels	ChannelPerfKernelsCountByte	1251.648	507.574	2.47x
Channels	ChannelPerfKernelsTrailingZeros64	8.838	0.385	22.95x
Channels	ChannelPerfKernelsHash64	6031.055	995.557	6.06x
CodeDom	CodeTextPerfKernelsCountAsciiClasses	5113.184	1064.948	4.80x
CodeDom	CodeTextPerfKernelsFindFirstInSet	1669.641	364.828	4.58x
CodeDom	CodeTextPerfKernelsCountByte	1285.577	508.923	2.53x
Collections	BitsetPerfKernelsPopCountWords	11729.590	378.992	30.95x
Collections	BitsetPerfKernelsTrailingZeros64	9.738	0.402	24.24x
Collections	BitsetPerfKernelsHash64	6177.026	994.232	6.21x
ComponentModel	PropertyPerfKernelsParseUInt32	33.574	4.086	8.22x
ComponentModel	PropertyPerfKernelsHash64	6459.937	997.467	6.48x
ComponentModel	PropertyPerfKernelsPrefixSum	6194687.500	3000.391	2064.63x
Compression	CodecPerfKernelsSlidingSum	16683.008	1495.618	11.15x
Compression	CodecPerfKernelsCountByte	1253.094	510.211	2.46x
Compression	CodecPerfKernelsEncodeHex	60885.156	607.336	100.25x
Configuration	ConfigKeyPerfKernelsHash64	6025.977	998.407	6.04x
Configuration	ConfigKeyPerfKernelsParseUInt32	33.432	3.481	9.61x
Configuration	ConfigKeyPerfKernelsFindFirstInSet	1658.533	365.884	4.53x
Core	BitCorePerfKernelsTrailingZeros64	8.856	0.387	22.86x
Core	BitCorePerfKernelsPopCountWords	11576.367	361.565	32.02x
Core	BitCorePerfKernelsCountByte	1270.831	506.781	2.51x
Cryptography	DigestPerfKernelsHash64	6151.782	1005.896	6.12x
Cryptography	DigestPerfKernelsEncodeHex	59837.891	602.264	99.35x
Cryptography	DigestPerfKernelsCountByte	1252.686	508.044	2.47x
Data	ColumnPerfKernelsSlidingSum	16601.855	1521.289	10.91x
Data	ColumnPerfKernelsCountAsciiClasses	5120.557	1071.033	4.78x
Data	ColumnPerfKernelsHash64	6081.543	996.857	6.10x
Diagnostics	MetricPerfKernelsSlidingSum	16465.332	1516.290	10.86x
Diagnostics	MetricPerfKernelsEvaluatePoly	3.210	2.454	1.31x
Diagnostics	MetricPerfKernelsHash64	6082.935	988.556	6.15x
Drawing	RasterPerfKernelsPrefixSum	6183681.250	3014.209	2051.51x
Drawing	RasterPerfKernelsEncodeHex	60207.812	597.601	100.75x
Drawing	RasterPerfKernelsCountByte	1259.277	507.898	2.48x
Dynamic	VariantPerfKernelsTrailingZeros64	9.025	0.382	23.64x
Dynamic	VariantPerfKernelsHash64	6029.004	1004.089	6.00x
Dynamic	VariantPerfKernelsPopCountWords	11759.668	363.065	32.39x
Emulation	DecodePerfKernelsFindFirstInSet	1664.264	377.179	4.41x
Emulation	DecodePerfKernelsHash64	6138.525	989.319	6.20x
Emulation	DecodePerfKernelsTrailingZeros64	9.552	0.387	24.70x
Formats	HeaderScanPerfKernelsParseUInt32	33.456	3.443	9.72x
Formats	HeaderScanPerfKernelsFindFirstInSet	2003.784	378.050	5.30x
Formats	HeaderScanPerfKernelsCountByte	1260.870	512.524	2.46x
Geometry	GeomPerfKernelsApproxInvSqrt	5.059	2.355	2.15x
Geometry	GeomPerfKernelsEvaluatePoly	3.189	2.555	1.25x
Geometry	GeomPerfKernelsSlidingSum	16926.270	1536.780	11.01x
Globalization	LocaleTextPerfKernelsCountAsciiClasses	5631.934	1115.277	5.05x
Globalization	LocaleTextPerfKernelsParseUInt32	33.467	3.438	9.73x
Globalization	LocaleTextPerfKernelsHash64	6244.189	995.996	6.27x
Graphics	GpuBufferPerfKernelsPrefixSum	6178000.000	3002.734	2057.46x
Graphics	GpuBufferPerfKernelsPopCountWords	11766.895	362.852	32.43x
Graphics	GpuBufferPerfKernelsHash64	6067.651	994.849	6.10x
Gui	LayoutPerfKernelsSlidingSum	16568.555	1508.691	10.98x
Gui	LayoutPerfKernelsPrefixSum	6186887.500	3046.289	2030.96x
... (94 行，详见 moduleperfbench.log)
```

### 脚本 VM 多场景基准（JavaScript / Lua / Python）（`scriptbench.log`）

```text
case                              best  bytecode
loop accumulate 100k          24.21 ms  instr=15   result=4.99995e+09
while accumulate 100k         41.66 ms  instr=20   result=4.99995e+09
fib(20) recursion              7.41 ms  instr=23   result=6765
object field 100k             31.37 ms  instr=19   result=100000
array index 100k              52.15 ms  instr=25   result=25000
string concat 10k             24.58 ms  instr=16   result=10000
nested loop 300x300           30.13 ms  instr=23   result=2.01152e+09
closure counter 100k          43.66 ms  instr=29   result=100000
switch dispatch 100k          41.98 ms  instr=33   result=250000
lua loop 100k                 15.96 ms  instr=12   result=5.00005e+09
lua closure 100k              41.93 ms  instr=31   result=100000
for-of 100k elements          35.35 ms  instr=29   result=250000
switch 12 cases 100k          46.73 ms  instr=73   result=649984
python for-loop 100k          52.78 ms  instr=26   result=4.99995e+09
python while 100k             42.23 ms  instr=20   result=4.99995e+09
python fib(18) recursion       2.80 ms  instr=26   result=2584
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
  List::PushBack (5M int)                11.97 ms       417.57 Mops/s
  Dictionary insert (1M)                 45.33 ms        22.06 Mops/s
  Dictionary lookup (1M)                 18.45 ms        54.21 Mops/s
  SortedDictionary (红黑树) insert (200K)     31.47 ms         6.36 Mops/s
  Sort 快排 (1M int)                   64.12 ms        15.60 M/s
  PoolAllocator 65536 次分配+释放      0.12 ms       545.22 Mops/s
  BigInt 乘法 (2600×2500 位) ×200     38.14 ms         0.01 Mops/s
  BigInt 除法 (5000 / 2500 位) ×200     63.91 ms         0.00 Mops/s
  2000! 连乘 + 十进制输出          1.64 ms         5.74 kdigits
  SHA-256 (8 MiB)                         6.07 ms      1319.00 MB/s
  AES-128-CBC 加密 (8 MiB)              9.15 ms       874.07 MB/s
  AES-128-CBC 解密 (8 MiB)             10.71 ms       746.64 MB/s
  JSON 解析 (1000 对象 ×200)        99.67 ms        70.59 MB/s
  JSON 写出 (1000 对象 ×200)        83.39 ms        84.38 MB/s
  Regex Matches (6 组) ×20K           215.64 ms        92.75 Kops/s
  Regex IsMatch 邮箱 ×50K            292.98 ms       170.66 Kops/s
  Logger 过滤掉 20K 条                0.42 ms        48.11 Mops/s
  ConcurrentQueue 生产+消费 (200K)     14.14 ms        14.14 Mops/s
  ThreadPool 空任务调度 (20K)       45.90 ms       435.75 Kops/s
  ParallelFor 1M×64 sqrt                22.24 ms   串行   303.23 ms
  ParallelFor 1M×64 sqrt 加速比      22.24 ms        13.63 x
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
Dictionary<String,int> insert 200k           31.18 ms     155.9 ns/op  vs std  0.34x
Dictionary<String,int> lookup 200k           18.61 ms      93.1 ns/op  vs std  0.91x  视图键，零分配
Dictionary<int,int> insert 200k               7.82 ms      39.1 ns/op  vs std  0.40x
Dictionary<int,int> lookup 200k               1.34 ms       6.7 ns/op  vs std  0.55x
== 字符串 ==
String(const char*) 200k                      3.73 ms      18.6 ns/op  vs std  0.27x
String concat 200k                           12.87 ms      64.3 ns/op  vs std  1.08x
Substring(4,8) 200k                           2.38 ms      11.9 ns/op  vs std  0.94x
String operator== 200k                        0.56 ms       2.8 ns/op  vs std  0.61x
String hash 200k                              0.69 ms       3.5 ns/op  vs std  0.29x
IndexOf(char) 缓存内 320k                  0.85 ms       2.7 ns/op  vs std  0.77x
ToUpper 1MB                                   0.40 ms       0.0 ns/op  vs std  0.19x
Split(',') 64 fields x 50k                   18.38 ms    367.65 ns/op  vs std   n/a   每次 64 个片段
StringBuilder 1000 appends x200               1.15 ms    5760.0 ns/op  vs std  0.86x
== 数字 <-> 文本 ==
Convert::ToString(Int64) 200k                 5.02 ms      25.1 ns/op  vs std  0.44x  基线 std::to_string
Convert::ToString(double) 200k               14.19 ms      70.9 ns/op  vs std  1.06x  %.15g 口径，含 String 分配
Convert::ToString(double,F3) 200k            10.36 ms      51.8 ns/op  vs std  1.12x
Convert::ToString(UInt64) 200k                4.64 ms      23.2 ns/op  vs std  0.41x  基线 std::to_string
Convert::ToInt64 200k                         4.42 ms      22.1 ns/op  vs std  0.99x
Convert::ToDouble 200k                       14.93 ms      74.7 ns/op  vs std  0.91x
== 编码转换 ==
UTF8 -> UTF16 纯 ASCII                       0.79 ms      0.00 ns/op  vs std   n/a   1554 MB/s 不含分配
UTF8 -> UTF16 中英混合                    2.54 ms      0.00 ns/op  vs std   n/a   563 MB/s 不含分配
UTF16 -> UTF32 中英混合                   1.77 ms      0.00 ns/op  vs std   n/a   807 MB/s 不含分配
UTF16 -> UTF8 中英混合                    1.63 ms      0.00 ns/op  vs std   n/a   879 MB/s 不含分配
== 复合格式化 ==
String::Format 3 args 100k                   16.91 ms     169.1 ns/op  vs std  0.52x
```
