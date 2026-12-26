# ASL 总 Benchmark 报告

> 自动生成：`./tools/bench_all.sh`。所有数字均为同机相对比较（-O2 / NDEBUG / 默认运行期 AVX2 自动分派 + SSE2 回退）。

> 跨语言对照（ASL vs C#/.NET 11 vs Python 3.13 与脚本 VM 对标 CPython）见 [LANGUAGES.md](LANGUAGES.md)。

## 测试环境

| 项目 | 值 |
|---|---|
| 日期 | 2026-12-27 02:16 |
| CPU | x86-64 |
| 编译器 | (Visual Studio 自带 clang) |
| 构建 | clang -std=c++20 -O2 -DNDEBUG（默认未加 -m 开关；运行期检测 CPU 支持后自动进入 AVX2 内核，否则 SSE2/标量回退） |

## 54 模块深度优化总览（第 2234–2287 批）

- 覆盖模块：**54**；优化内核：**162**；每项均与同语义参考实现逐项对拍。
- 加速比：中位数 **13.25x**，平均 **169.54x**，最小 **1.19x**，最大 **2531.35x**；达到 ≥1.00x 的项 **162/162**。
- 明细：`MODULE_PERF.tsv`（模块 / 方法 / 基线 ns / 优化 ns / 加速比）。

### 各模块平均加速比

| 模块 | 内核数 | 平均加速比 | 最佳内核 |
|---|---:|---:|---|
| Agent | 3 | 11.73x | `ToolArgKernelsCountByte` (18.98x) |
| Algorithms | 3 | 18.54x | `SequencePerfKernelsTrailingZeros64` (24.71x) |
| Bioinformatics | 3 | 14.74x | `GenomePerfKernelsHash64` (22.42x) |
| Buffers | 3 | 435.13x | `BufferPerfKernelsEncodeHex` (1274.97x) |
| Caching | 3 | 8.82x | `CacheKeyPerfKernelsHash64` (12.89x) |
| Channels | 3 | 17.73x | `ChannelPerfKernelsTrailingZeros64` (23.54x) |
| CodeDom | 3 | 9.95x | `CodeTextPerfKernelsCountByte` (15.46x) |
| Collections | 3 | 34.84x | `BitsetPerfKernelsPopCountWords` (59.81x) |
| ComponentModel | 3 | 760.75x | `PropertyPerfKernelsPrefixSum` (2257.13x) |
| Compression | 3 | 244.94x | `CodecPerfKernelsEncodeHex` (703.00x) |
| Configuration | 3 | 8.57x | `ConfigKeyPerfKernelsHash64` (13.56x) |
| Core | 3 | 34.43x | `BitCorePerfKernelsPopCountWords` (62.84x) |
| Cryptography | 3 | 256.51x | `DigestPerfKernelsEncodeHex` (736.51x) |
| Data | 3 | 11.87x | `ColumnPerfKernelsHash64` (12.93x) |
| Diagnostics | 3 | 8.16x | `MetricPerfKernelsSlidingSum` (12.10x) |
| Drawing | 3 | 1020.80x | `RasterPerfKernelsPrefixSum` (2166.24x) |
| Dynamic | 3 | 33.17x | `VariantPerfKernelsPopCountWords` (53.28x) |
| Emulation | 3 | 12.85x | `DecodePerfKernelsTrailingZeros64` (22.96x) |
| Formats | 3 | 10.41x | `HeaderScanPerfKernelsCountByte` (19.62x) |
| Geometry | 3 | 4.74x | `GeomPerfKernelsSlidingSum` (10.86x) |
| Globalization | 3 | 9.71x | `LocaleTextPerfKernelsCountAsciiClasses` (12.06x) |
| Graphics | 3 | 754.24x | `GpuBufferPerfKernelsPrefixSum` (2187.75x) |
| Gui | 3 | 740.62x | `LayoutPerfKernelsPrefixSum` (2193.57x) |
| Hardware | 3 | 26.62x | `CpuBitsPerfKernelsPopCountWords` (54.02x) |
| IO | 3 | 7.12x | `StreamScanPerfKernelsCountByte` (12.35x) |
| Imaging | 3 | 1109.72x | `PixelRowPerfKernelsPrefixSum` (2531.35x) |
| Internal | 3 | 27.31x | `InternalBitsPerfKernelsPopCountWords` (41.03x) |
| Linq | 3 | 11.68x | `QueryPerfKernelsCountByte` (12.02x) |
| MachineLearning | 3 | 5.76x | `TensorPerfKernelsSlidingSum` (12.11x) |
| Mathematics | 3 | 2.25x | `MathKernelPerfKernelsBlockedMatMul4` (3.01x) |
| Media | 3 | 724.42x | `AudioSamplePerfKernelsPrefixSum` (2134.98x) |
| Memory | 3 | 27.12x | `ArenaBitsPerfKernelsPopCountWords` (40.73x) |
| Microsoft | 3 | 7.83x | `Win32TextPerfKernelsCountAsciiClasses` (12.11x) |
| Net | 3 | 11.66x | `PacketScanPerfKernelsCountByte` (20.00x) |
| Network | 3 | 8.12x | `ProtocolPerfKernelsHash64` (14.03x) |
| Numerics | 3 | 663.15x | `MatrixPerfKernelsPrefixSum` (1984.87x) |
| OSLibrary | 3 | 10.56x | `SysInfoPerfKernelsHash64` (12.57x) |
| Reactive | 3 | 15.80x | `EventPerfKernelsCountByte` (19.05x) |
| Reflection | 3 | 30.00x | `MetadataPerfKernelsPopCountWords` (51.50x) |
| Resources | 3 | 12.70x | `ResourceKeyPerfKernelsCountByte` (20.33x) |
| ReverseEngineering | 3 | 256.75x | `BinaryPatternPerfKernelsEncodeHex` (746.81x) |
| Runtime | 3 | 30.39x | `RuntimeBitsPerfKernelsPopCountWords` (51.68x) |
| Scripting | 3 | 10.74x | `BytecodePerfKernelsTrailingZeros64` (15.10x) |
| Security | 3 | 9.89x | `AclScanPerfKernelsHash64` (15.56x) |
| Serialization | 3 | 226.99x | `WirePerfKernelsEncodeHex` (660.37x) |
| ServiceProcess | 3 | 11.96x | `ServicePerfKernelsCountAsciiClasses` (12.70x) |
| SignalProcessing | 3 | 690.92x | `DspPerfKernelsPrefixSum` (2060.48x) |
| Text | 3 | 11.68x | `Utf8PerfKernelsCountByte` (19.95x) |
| Threading | 3 | 30.41x | `SyncBitsPerfKernelsPopCountWords` (53.82x) |
| Time | 3 | 7.54x | `CalendarPerfKernelsHash64` (16.32x) |
| Timers | 3 | 25.20x | `TimerWheelPerfKernelsPopCountWords` (42.45x) |
| Transactions | 3 | 372.74x | `WalPerfKernelsEncodeHex` (1085.73x) |
| WebUi | 3 | 294.50x | `MarkupPerfKernelsEncodeHex` (858.20x) |
| Xml | 3 | 10.40x | `MarkupScanPerfKernelsCountByte` (19.07x) |

### 加速比最高与最低的 10 项

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| Imaging | `PixelRowPerfKernelsPrefixSum` | 7848968.7500 | 3100.7080 | 2531.35x |
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6943750.0000 | 3076.3670 | 2257.13x |
| Gui | `LayoutPerfKernelsPrefixSum` | 6612025.0000 | 3014.2820 | 2193.57x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 6829887.5000 | 3121.8750 | 2187.75x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6502518.7500 | 3001.7580 | 2166.24x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6814987.5000 | 3192.0650 | 2134.98x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6801456.2500 | 3300.9030 | 2060.48x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6193756.2500 | 3120.4830 | 1984.87x |
| Buffers | `BufferPerfKernelsEncodeHex` | 103382.8120 | 81.0870 | 1274.97x |
| Transactions | `WalPerfKernelsEncodeHex` | 59823.4380 | 55.0990 | 1085.73x |

<details><summary>全部 162 项明细</summary>

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| Imaging | `PixelRowPerfKernelsPrefixSum` | 7848968.7500 | 3100.7080 | 2531.35x |
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6943750.0000 | 3076.3670 | 2257.13x |
| Gui | `LayoutPerfKernelsPrefixSum` | 6612025.0000 | 3014.2820 | 2193.57x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 6829887.5000 | 3121.8750 | 2187.75x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6502518.7500 | 3001.7580 | 2166.24x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6814987.5000 | 3192.0650 | 2134.98x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6801456.2500 | 3300.9030 | 2060.48x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6193756.2500 | 3120.4830 | 1984.87x |
| Buffers | `BufferPerfKernelsEncodeHex` | 103382.8120 | 81.0870 | 1274.97x |
| Transactions | `WalPerfKernelsEncodeHex` | 59823.4380 | 55.0990 | 1085.73x |
| Drawing | `RasterPerfKernelsEncodeHex` | 69588.2810 | 79.4330 | 876.07x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 70312.5000 | 81.9310 | 858.20x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 61944.1410 | 80.0070 | 774.24x |
| ReverseEngineering | `BinaryPatternPerfKernelsEncodeHex` | 68335.5470 | 91.5040 | 746.81x |
| Cryptography | `DigestPerfKernelsEncodeHex` | 64079.2970 | 87.0040 | 736.51x |
| Compression | `CodecPerfKernelsEncodeHex` | 65069.9220 | 92.5610 | 703.00x |
| Serialization | `WirePerfKernelsEncodeHex` | 59623.4380 | 90.2880 | 660.37x |
| Core | `BitCorePerfKernelsPopCountWords` | 13803.8090 | 219.6560 | 62.84x |
| Graphics | `GpuBufferPerfKernelsPopCountWords` | 13747.3630 | 222.2080 | 61.87x |
| Collections | `BitsetPerfKernelsPopCountWords` | 17357.3240 | 290.2250 | 59.81x |
| Hardware | `CpuBitsPerfKernelsPopCountWords` | 11856.1520 | 219.4900 | 54.02x |
| Threading | `SyncBitsPerfKernelsPopCountWords` | 11636.2300 | 216.2220 | 53.82x |
| Dynamic | `VariantPerfKernelsPopCountWords` | 11675.0980 | 219.1100 | 53.28x |
| Runtime | `RuntimeBitsPerfKernelsPopCountWords` | 11378.8090 | 220.1600 | 51.68x |
| Reflection | `MetadataPerfKernelsPopCountWords` | 11666.6020 | 226.5400 | 51.50x |
| Timers | `TimerWheelPerfKernelsPopCountWords` | 11768.2620 | 277.2280 | 42.45x |
| Internal | `InternalBitsPerfKernelsPopCountWords` | 12573.7300 | 306.4190 | 41.03x |
| Memory | `ArenaBitsPerfKernelsPopCountWords` | 12062.9880 | 296.1700 | 40.73x |
| Collections | `BitsetPerfKernelsTrailingZeros64` | 13.7040 | 0.3900 | 35.18x |
| Dynamic | `VariantPerfKernelsTrailingZeros64` | 13.3590 | 0.4000 | 33.39x |
| Memory | `ArenaBitsPerfKernelsTrailingZeros64` | 10.4190 | 0.3990 | 26.14x |
| Runtime | `RuntimeBitsPerfKernelsTrailingZeros64` | 10.7410 | 0.4150 | 25.88x |
| Media | `AudioSamplePerfKernelsCountByte` | 1661.4560 | 66.3750 | 25.03x |
| Algorithms | `SequencePerfKernelsTrailingZeros64` | 9.8740 | 0.4000 | 24.71x |
| Threading | `SyncBitsPerfKernelsTrailingZeros64` | 9.4070 | 0.3840 | 24.47x |
| Reflection | `MetadataPerfKernelsTrailingZeros64` | 10.0420 | 0.4170 | 24.07x |
| Imaging | `PixelRowPerfKernelsSlidingSum` | 35713.2810 | 1515.1860 | 23.57x |
| Channels | `ChannelPerfKernelsTrailingZeros64` | 9.5730 | 0.4070 | 23.54x |
| Hardware | `CpuBitsPerfKernelsTrailingZeros64` | 9.2020 | 0.3920 | 23.50x |
| Internal | `InternalBitsPerfKernelsTrailingZeros64` | 9.6100 | 0.4130 | 23.26x |
| WebUi | `MarkupPerfKernelsCountByte` | 1515.4720 | 65.8180 | 23.03x |
| Emulation | `DecodePerfKernelsTrailingZeros64` | 8.7810 | 0.3820 | 22.96x |
| Bioinformatics | `GenomePerfKernelsHash64` | 10961.3280 | 488.8000 | 22.42x |
| Timers | `TimerWheelPerfKernelsTrailingZeros64` | 9.3790 | 0.4240 | 22.11x |
| Core | `BitCorePerfKernelsTrailingZeros64` | 9.4540 | 0.4360 | 21.70x |
| ReverseEngineering | `BinaryPatternPerfKernelsCountByte` | 1398.5050 | 66.2350 | 21.11x |
| Compression | `CodecPerfKernelsCountByte` | 1372.7290 | 67.1980 | 20.43x |
| Resources | `ResourceKeyPerfKernelsCountByte` | 1328.2650 | 65.3340 | 20.33x |
| Drawing | `RasterPerfKernelsCountByte` | 1313.8370 | 65.3900 | 20.09x |
| Net | `PacketScanPerfKernelsCountByte` | 1313.0070 | 65.6420 | 20.00x |
| Text | `Utf8PerfKernelsCountByte` | 1295.0200 | 64.8970 | 19.95x |
| Cryptography | `DigestPerfKernelsCountByte` | 1313.5310 | 66.3980 | 19.78x |
| Formats | `HeaderScanPerfKernelsCountByte` | 1272.8450 | 64.8740 | 19.62x |
| Bioinformatics | `GenomePerfKernelsCountByte` | 1276.8310 | 65.4530 | 19.51x |
| Transactions | `WalPerfKernelsCountByte` | 1255.8780 | 65.5090 | 19.17x |
| Xml | `MarkupScanPerfKernelsCountByte` | 1261.6460 | 66.1510 | 19.07x |
| Reactive | `EventPerfKernelsCountByte` | 1280.6340 | 67.2080 | 19.05x |
| Agent | `ToolArgKernelsCountByte` | 1310.5650 | 69.0650 | 18.98x |
| Core | `BitCorePerfKernelsCountByte` | 1299.0910 | 69.2960 | 18.75x |
| Algorithms | `SequencePerfKernelsCountByte` | 1286.2120 | 69.0980 | 18.61x |
| Reactive | `EventPerfKernelsHash64` | 8173.0470 | 453.2590 | 18.03x |
| Gui | `LayoutPerfKernelsTrailingZeros64` | 9.0810 | 0.5110 | 17.75x |
| Internal | `InternalBitsPerfKernelsHash64` | 8404.9320 | 476.4650 | 17.64x |
| Buffers | `BufferPerfKernelsCountByte` | 1461.6880 | 86.0070 | 17.00x |
| Time | `CalendarPerfKernelsHash64` | 8529.0040 | 522.6200 | 16.32x |
| Channels | `ChannelPerfKernelsHash64` | 7036.7190 | 451.2080 | 15.60x |
| Security | `AclScanPerfKernelsHash64` | 7375.4880 | 473.8910 | 15.56x |
| CodeDom | `CodeTextPerfKernelsCountByte` | 1237.7440 | 80.0410 | 15.46x |
| Scripting | `BytecodePerfKernelsTrailingZeros64` | 9.0220 | 0.5980 | 15.10x |
| Memory | `ArenaBitsPerfKernelsHash64` | 6673.6080 | 460.2720 | 14.50x |
| Reflection | `MetadataPerfKernelsHash64` | 7101.7580 | 492.0210 | 14.43x |
| ComponentModel | `PropertyPerfKernelsHash64` | 6937.6220 | 489.9410 | 14.16x |
| Channels | `ChannelPerfKernelsCountByte` | 1486.4320 | 105.8800 | 14.04x |
| Network | `ProtocolPerfKernelsHash64` | 6616.7970 | 471.4840 | 14.03x |
| Agent | `ToolArgKernelsHash64` | 6378.1250 | 459.1130 | 13.89x |
| Runtime | `RuntimeBitsPerfKernelsHash64` | 6311.4750 | 463.7740 | 13.61x |
| Configuration | `ConfigKeyPerfKernelsHash64` | 6246.9730 | 460.8170 | 13.56x |
| Buffers | `BufferPerfKernelsHash64` | 6151.6600 | 457.9410 | 13.43x |
| Resources | `ResourceKeyPerfKernelsHash64` | 6174.1210 | 462.7320 | 13.34x |
| Transactions | `WalPerfKernelsHash64` | 5989.9410 | 449.5420 | 13.32x |
| Emulation | `DecodePerfKernelsHash64` | 6048.7550 | 456.2330 | 13.26x |
| Media | `AudioSamplePerfKernelsSlidingSum` | 20053.7110 | 1514.0140 | 13.25x |
| Cryptography | `DigestPerfKernelsHash64` | 6309.9610 | 476.4920 | 13.24x |
| Scripting | `BytecodePerfKernelsHash64` | 6238.6720 | 471.3930 | 13.23x |
| Graphics | `GpuBufferPerfKernelsHash64` | 5990.9180 | 457.0310 | 13.11x |
| Threading | `SyncBitsPerfKernelsSlidingSum` | 20390.5270 | 1575.8300 | 12.94x |
| Data | `ColumnPerfKernelsHash64` | 6004.9800 | 464.5810 | 12.93x |
| Caching | `CacheKeyPerfKernelsHash64` | 6017.1880 | 466.6500 | 12.89x |
| Dynamic | `VariantPerfKernelsHash64` | 6041.1130 | 471.0330 | 12.83x |
| Text | `Utf8PerfKernelsCountAsciiClasses` | 5673.6820 | 442.5290 | 12.82x |
| ServiceProcess | `ServicePerfKernelsCountAsciiClasses` | 5557.6900 | 437.6830 | 12.70x |
| OSLibrary | `SysInfoPerfKernelsHash64` | 6263.0370 | 498.1380 | 12.57x |
| ServiceProcess | `ServicePerfKernelsHash64` | 6102.8320 | 487.0360 | 12.53x |
| Net | `PacketScanPerfKernelsHash64` | 6353.7840 | 507.5820 | 12.52x |
| Serialization | `WirePerfKernelsHash64` | 5990.8200 | 480.3630 | 12.47x |
| IO | `StreamScanPerfKernelsCountByte` | 1260.3210 | 102.0220 | 12.35x |
| Algorithms | `SequencePerfKernelsSlidingSum` | 19259.8630 | 1566.7420 | 12.29x |
| MachineLearning | `TensorPerfKernelsSlidingSum` | 19894.4340 | 1643.1640 | 12.11x |
| Microsoft | `Win32TextPerfKernelsCountAsciiClasses` | 6183.5940 | 510.5900 | 12.11x |
| Diagnostics | `MetricPerfKernelsSlidingSum` | 19006.2500 | 1570.8980 | 12.10x |
| Globalization | `LocaleTextPerfKernelsCountAsciiClasses` | 5179.0280 | 429.3820 | 12.06x |
| Linq | `QueryPerfKernelsCountByte` | 1286.9020 | 107.0450 | 12.02x |
| CodeDom | `CodeTextPerfKernelsCountAsciiClasses` | 5294.3600 | 444.3650 | 11.91x |
| Linq | `QueryPerfKernelsHash64` | 5996.9730 | 512.1030 | 11.71x |
| Security | `AclScanPerfKernelsCountAsciiClasses` | 5179.6880 | 443.9040 | 11.67x |
| Data | `ColumnPerfKernelsCountAsciiClasses` | 5233.7160 | 459.5470 | 11.39x |
| Compression | `CodecPerfKernelsSlidingSum` | 18051.0740 | 1585.6320 | 11.38x |
| OSLibrary | `SysInfoPerfKernelsCountAsciiClasses` | 5380.4690 | 475.7510 | 11.31x |
| Linq | `QueryPerfKernelsSlidingSum` | 16971.4840 | 1501.4650 | 11.30x |
| Data | `ColumnPerfKernelsSlidingSum` | 17448.9260 | 1545.4280 | 11.29x |
| Caching | `CacheKeyPerfKernelsSlidingSum` | 17093.3590 | 1535.1070 | 11.13x |
| Diagnostics | `MetricPerfKernelsHash64` | 5989.7460 | 539.5480 | 11.10x |
| SignalProcessing | `DspPerfKernelsSlidingSum` | 16877.8320 | 1523.6080 | 11.08x |
| Timers | `TimerWheelPerfKernelsSlidingSum` | 16849.0230 | 1525.3850 | 11.05x |
| ComponentModel | `PropertyPerfKernelsParseUInt32` | 39.4940 | 3.6030 | 10.96x |
| Geometry | `GeomPerfKernelsSlidingSum` | 16497.7540 | 1519.3360 | 10.86x |
| ServiceProcess | `ServicePerfKernelsSlidingSum` | 17017.1880 | 1598.6510 | 10.64x |
| Gui | `LayoutPerfKernelsSlidingSum` | 16906.5430 | 1602.9540 | 10.55x |
| Reactive | `EventPerfKernelsSlidingSum` | 21313.9650 | 2067.1630 | 10.31x |
| Configuration | `ConfigKeyPerfKernelsParseUInt32` | 35.9380 | 3.7170 | 9.67x |
| Collections | `BitsetPerfKernelsHash64` | 6433.4230 | 675.4210 | 9.53x |
| Xml | `MarkupScanPerfKernelsParseUInt32` | 32.6620 | 3.4950 | 9.35x |
| Formats | `HeaderScanPerfKernelsParseUInt32` | 32.1700 | 3.4570 | 9.31x |
| Microsoft | `Win32TextPerfKernelsParseUInt32` | 36.5590 | 3.9620 | 9.23x |
| Globalization | `LocaleTextPerfKernelsParseUInt32` | 32.3640 | 3.6080 | 8.97x |
| Serialization | `WirePerfKernelsParseUInt32` | 33.2350 | 4.0840 | 8.14x |
| Globalization | `LocaleTextPerfKernelsHash64` | 6010.2290 | 741.3020 | 8.11x |
| Network | `ProtocolPerfKernelsParseUInt32` | 32.5320 | 4.0340 | 8.06x |
| OSLibrary | `SysInfoPerfKernelsParseUInt32` | 33.2070 | 4.2550 | 7.80x |
| IO | `StreamScanPerfKernelsParseUInt32` | 33.5350 | 4.3500 | 7.71x |
| Time | `CalendarPerfKernelsParseUInt32` | 33.4870 | 6.8560 | 4.88x |
| Resources | `ResourceKeyPerfKernelsFindFirstInSet` | 490.6980 | 110.6080 | 4.44x |
| Scripting | `BytecodePerfKernelsFindFirstInSet` | 490.8510 | 126.4560 | 3.88x |
| MachineLearning | `TensorPerfKernelsBlockedMatMul4` | 43129.6880 | 14256.5430 | 3.03x |
| Mathematics | `MathKernelPerfKernelsBlockedMatMul4` | 42071.8750 | 13989.0620 | 3.01x |
| Numerics | `MatrixPerfKernelsBlockedMatMul4` | 43834.7660 | 14699.7070 | 2.98x |
| Xml | `MarkupScanPerfKernelsFindFirstInSet` | 602.1910 | 216.9480 | 2.78x |
| Mathematics | `MathKernelPerfKernelsApproxInvSqrt` | 6.2500 | 2.4550 | 2.55x |
| Configuration | `ConfigKeyPerfKernelsFindFirstInSet` | 569.4030 | 228.8250 | 2.49x |
| CodeDom | `CodeTextPerfKernelsFindFirstInSet` | 540.5940 | 217.8590 | 2.48x |
| Net | `PacketScanPerfKernelsFindFirstInSet` | 518.7870 | 212.0470 | 2.45x |
| Security | `AclScanPerfKernelsFindFirstInSet` | 528.0640 | 215.5030 | 2.45x |
| Caching | `CacheKeyPerfKernelsFindFirstInSet` | 518.9820 | 213.7600 | 2.43x |
| Emulation | `DecodePerfKernelsFindFirstInSet` | 495.8560 | 212.2860 | 2.34x |
| Agent | `ToolArgKernelsFindFirstInSet` | 499.0910 | 213.8000 | 2.33x |
| Hardware | `CpuBitsPerfKernelsFindFirstInSet` | 503.1070 | 216.3010 | 2.33x |
| ReverseEngineering | `BinaryPatternPerfKernelsFindFirstInSet` | 523.3890 | 224.8990 | 2.33x |
| Formats | `HeaderScanPerfKernelsFindFirstInSet` | 495.8190 | 214.2930 | 2.31x |
| Bioinformatics | `GenomePerfKernelsFindFirstInSet` | 495.1230 | 215.3260 | 2.30x |
| Network | `ProtocolPerfKernelsFindFirstInSet` | 513.2200 | 226.0890 | 2.27x |
| WebUi | `MarkupPerfKernelsFindFirstInSet` | 490.8690 | 215.9040 | 2.27x |
| Text | `Utf8PerfKernelsFindFirstInSet` | 491.5650 | 217.1940 | 2.26x |
| MachineLearning | `TensorPerfKernelsApproxInvSqrt` | 5.1260 | 2.3850 | 2.15x |
| Microsoft | `Win32TextPerfKernelsFindFirstInSet` | 499.9880 | 232.5150 | 2.15x |
| Geometry | `GeomPerfKernelsApproxInvSqrt` | 5.1210 | 2.4730 | 2.07x |
| Numerics | `MatrixPerfKernelsEvaluatePoly` | 3.9620 | 2.4900 | 1.59x |
| Time | `CalendarPerfKernelsEvaluatePoly` | 3.5350 | 2.4960 | 1.42x |
| IO | `StreamScanPerfKernelsFindFirstInSet` | 523.0410 | 401.9360 | 1.30x |
| Geometry | `GeomPerfKernelsEvaluatePoly` | 3.2350 | 2.5010 | 1.29x |
| Diagnostics | `MetricPerfKernelsEvaluatePoly` | 3.2760 | 2.5840 | 1.27x |
| Mathematics | `MathKernelPerfKernelsEvaluatePoly` | 3.2490 | 2.7320 | 1.19x |
| SignalProcessing | `DspPerfKernelsEvaluatePoly` | 3.4080 | 2.8730 | 1.19x |

</details>

## 各基准套件原始结果

### 基础设施微基准（切分 / 多候选查找 / 近似搜索 / 自然序 / 整数转文本）（`infrabench.log`）

```text
Split 8 短字段        : 逐字节   86.9 ns | Split   72.9 ns | Bulk   71.1 ns
Split 8 长字段(128)   : 逐字节  774.3 ns | Split  105.4 ns | Bulk   97.2 ns   1.08x
SplitAny 16x64 单分隔 : 逐字节 4160.7 ns -> 新  108.9 ns  38.20x
SplitAny 16x64 双分隔 : 逐字节 4440.5 ns -> 新  248.4 ns  17.88x
Split 64 字段(24B)    : 逐字节  1027.3 ns -> 新   341.7 ns   3.01x
IndexOfAny 2 候选 458B: 逐字符  149.8 ns -> 新   23.3 ns   6.42x
IndexOfAny 4 候选 458B: 逐字符   22.2 ns -> 新   10.1 ns   2.21x
LastIndexOf(';') 458B : 反向     112.2 ns -> 新   12.8 ns   8.80x
LastIndexOfAny 2 候选 : 反向     134.3 ns -> 新   27.4 ns   4.90x
ApproximateSearch 2KB : 逐窗   1652.7 us -> DP   23.0 us  71.83x
NaturalSort    200 项      : 比较器    0.096 ms -> 键    0.039 ms   2.47x
NaturalSort  20000 项      : 比较器   19.235 ms -> 键    7.042 ms   2.73x
ToText(int64)          : snprintf   74.3 ns -> to_chars    8.5 ns   8.74x
ToText(uint32)         : snprintf   56.3 ns -> to_chars    4.9 ns  11.47x
```

### 近似数学基准（Exp / Log / Pow / Exp2，含相对误差上限）（`approxbench.log`）

```text
相对误差上限: Exp旧=1.593e-13 Exp新=2.562e-09 Log=2.308e-10 Pow=7.029e-09
Exp      : 旧泰勒  18.65 ns -> 新 Estrin   4.00 ns   4.67x  (std::exp   4.77 ns)
Log      : 新 atanh    4.67 ns  (std::log   4.93 ns)   1.05x
Pow      : 新 Log*Exp  15.85 ns  (std::pow  24.73 ns)   1.56x
Exp2     : 新缩放     4.05 ns  (std::exp2   4.13 ns)   1.02x
```

### 54 模块性能内核 A/B 基准（原始 TSV）（`moduleperfbench.log`）

```text
Traceback (most recent call last):
  File "<stdin>", line 15, in <module>
BrokenPipeError: [Errno 32] Broken pipe
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:675:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats/Formats.h:203:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats\GerberLayer.h:259:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  259 |             ParseDigits(text, value);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:676:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression/Compression.h:26:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:127:35: warning: declaration of 'WindowSize' shadows template parameter [-Wmicrosoft-template-shadow]
  127 |         static constexpr SizeType WindowSize = 4096;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:47:24: note: template parameter is declared here
   47 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                        ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:129:35: warning: declaration of 'MinMatch' shadows template parameter [-Wmicrosoft-template-shadow]
  129 |         static constexpr SizeType MinMatch = 3;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:47:50: note: template parameter is declared here
   47 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                                                  ^
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:3841:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Diagnostics/LatencyHistogram.h:38:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   38 |             BucketOf(micros, bucket);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4117:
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
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4249:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/EnvFlag.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_ModulePerfBenchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4255:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/BoolParseLite.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
9 warnings generated.
module	method	baseline_ns	opt_ns	speedup
Agent	ToolArgKernelsCountByte	1310.565	69.065	18.98x
Agent	ToolArgKernelsFindFirstInSet	499.091	213.800	2.33x
Agent	ToolArgKernelsHash64	6378.125	459.113	13.89x
Algorithms	SequencePerfKernelsSlidingSum	19259.863	1566.742	12.29x
Algorithms	SequencePerfKernelsTrailingZeros64	9.874	0.400	24.71x
Algorithms	SequencePerfKernelsCountByte	1286.212	69.098	18.61x
Bioinformatics	GenomePerfKernelsFindFirstInSet	495.123	215.326	2.30x
Bioinformatics	GenomePerfKernelsHash64	10961.328	488.800	22.42x
Bioinformatics	GenomePerfKernelsCountByte	1276.831	65.453	19.51x
Buffers	BufferPerfKernelsCountByte	1461.688	86.007	17.00x
Buffers	BufferPerfKernelsEncodeHex	103382.812	81.087	1274.97x
Buffers	BufferPerfKernelsHash64	6151.660	457.941	13.43x
Caching	CacheKeyPerfKernelsHash64	6017.188	466.650	12.89x
Caching	CacheKeyPerfKernelsSlidingSum	17093.359	1535.107	11.13x
Caching	CacheKeyPerfKernelsFindFirstInSet	518.982	213.760	2.43x
Channels	ChannelPerfKernelsCountByte	1486.432	105.880	14.04x
Channels	ChannelPerfKernelsTrailingZeros64	9.573	0.407	23.54x
Channels	ChannelPerfKernelsHash64	7036.719	451.208	15.60x
CodeDom	CodeTextPerfKernelsCountAsciiClasses	5294.360	444.365	11.91x
CodeDom	CodeTextPerfKernelsFindFirstInSet	540.594	217.859	2.48x
CodeDom	CodeTextPerfKernelsCountByte	1237.744	80.041	15.46x
Collections	BitsetPerfKernelsPopCountWords	17357.324	290.225	59.81x
Collections	BitsetPerfKernelsTrailingZeros64	13.704	0.390	35.18x
Collections	BitsetPerfKernelsHash64	6433.423	675.421	9.53x
ComponentModel	PropertyPerfKernelsParseUInt32	39.494	3.603	10.96x
ComponentModel	PropertyPerfKernelsHash64	6937.622	489.941	14.16x
ComponentModel	PropertyPerfKernelsPrefixSum	6943750.000	3076.367	2257.13x
Compression	CodecPerfKernelsSlidingSum	18051.074	1585.632	11.38x
Compression	CodecPerfKernelsCountByte	1372.729	67.198	20.43x
Compression	CodecPerfKernelsEncodeHex	65069.922	92.561	703.00x
Configuration	ConfigKeyPerfKernelsHash64	6246.973	460.817	13.56x
Configuration	ConfigKeyPerfKernelsParseUInt32	35.938	3.717	9.67x
Configuration	ConfigKeyPerfKernelsFindFirstInSet	569.403	228.825	2.49x
Core	BitCorePerfKernelsTrailingZeros64	9.454	0.436	21.70x
Core	BitCorePerfKernelsPopCountWords	13803.809	219.656	62.84x
Core	BitCorePerfKernelsCountByte	1299.091	69.296	18.75x
Cryptography	DigestPerfKernelsHash64	6309.961	476.492	13.24x
Cryptography	DigestPerfKernelsEncodeHex	64079.297	87.004	736.51x
Cryptography	DigestPerfKernelsCountByte	1313.531	66.398	19.78x
Data	ColumnPerfKernelsSlidingSum	17448.926	1545.428	11.29x
Data	ColumnPerfKernelsCountAsciiClasses	5233.716	459.547	11.39x
Data	ColumnPerfKernelsHash64	6004.980	464.581	12.93x
Diagnostics	MetricPerfKernelsSlidingSum	19006.250	1570.898	12.10x
Diagnostics	MetricPerfKernelsEvaluatePoly	3.276	2.584	1.27x
Diagnostics	MetricPerfKernelsHash64	5989.746	539.548	11.10x
Drawing	RasterPerfKernelsPrefixSum	6502518.750	3001.758	2166.24x
Drawing	RasterPerfKernelsEncodeHex	69588.281	79.433	876.07x
Drawing	RasterPerfKernelsCountByte	1313.837	65.390	20.09x
Dynamic	VariantPerfKernelsTrailingZeros64	13.359	0.400	33.39x
Dynamic	VariantPerfKernelsHash64	6041.113	471.033	12.83x
Dynamic	VariantPerfKernelsPopCountWords	11675.098	219.110	53.28x
Emulation	DecodePerfKernelsFindFirstInSet	495.856	212.286	2.34x
Emulation	DecodePerfKernelsHash64	6048.755	456.233	13.26x
Emulation	DecodePerfKernelsTrailingZeros64	8.781	0.382	22.96x
Formats	HeaderScanPerfKernelsParseUInt32	32.170	3.457	9.31x
Formats	HeaderScanPerfKernelsFindFirstInSet	495.819	214.293	2.31x
Formats	HeaderScanPerfKernelsCountByte	1272.845	64.874	19.62x
Geometry	GeomPerfKernelsApproxInvSqrt	5.121	2.473	2.07x
Geometry	GeomPerfKernelsEvaluatePoly	3.235	2.501	1.29x
Geometry	GeomPerfKernelsSlidingSum	16497.754	1519.336	10.86x
Globalization	LocaleTextPerfKernelsCountAsciiClasses	5179.028	429.382	12.06x
Globalization	LocaleTextPerfKernelsParseUInt32	32.364	3.608	8.97x
Globalization	LocaleTextPerfKernelsHash64	6010.229	741.302	8.11x
Graphics	GpuBufferPerfKernelsPrefixSum	6829887.500	3121.875	2187.75x
Graphics	GpuBufferPerfKernelsPopCountWords	13747.363	222.208	61.87x
Graphics	GpuBufferPerfKernelsHash64	5990.918	457.031	13.11x
Gui	LayoutPerfKernelsSlidingSum	16906.543	1602.954	10.55x
Gui	LayoutPerfKernelsPrefixSum	6612025.000	3014.282	2193.57x
... (94 行，详见 moduleperfbench.log)
```

### 脚本 VM 多场景基准（JavaScript / Lua / Python）（`scriptbench.log`）

```text
case                              best  bytecode
loop accumulate 100k          10.52 ms  instr=15   result=4.99995e+09
while accumulate 100k         20.37 ms  instr=20   result=4.99995e+09
fib(20) recursion              4.55 ms  instr=23   result=6765
object field 100k             16.94 ms  instr=19   result=100000
array index 100k              39.20 ms  instr=25   result=25000
string concat 10k             23.52 ms  instr=16   result=10000
nested loop 300x300           11.96 ms  instr=23   result=2.01152e+09
closure counter 100k          32.18 ms  instr=29   result=100000
switch dispatch 100k          32.31 ms  instr=33   result=250000
lua loop 100k                  9.02 ms  instr=12   result=5.00005e+09
lua closure 100k              31.68 ms  instr=31   result=100000
for-of 100k elements          23.26 ms  instr=29   result=250000
switch 12 cases 100k          32.10 ms  instr=73   result=649984
python for-loop 100k          40.25 ms  instr=26   result=4.99995e+09
python while 100k             21.71 ms  instr=20   result=4.99995e+09
python fib(18) recursion       1.72 ms  instr=26   result=2584
```

### 综合性能冒烟基准（`bench.log`）

```text
Traceback (most recent call last):
  File "<stdin>", line 15, in <module>
BrokenPipeError: [Errno 32] Broken pipe
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:675:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats/Formats.h:203:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Formats\GerberLayer.h:259:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
  259 |             ParseDigits(text, value);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:676:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression/Compression.h:26:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:127:35: warning: declaration of 'WindowSize' shadows template parameter [-Wmicrosoft-template-shadow]
  127 |         static constexpr SizeType WindowSize = 4096;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:47:24: note: template parameter is declared here
   47 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                        ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:129:35: warning: declaration of 'MinMatch' shadows template parameter [-Wmicrosoft-template-shadow]
  129 |         static constexpr SizeType MinMatch = 3;
      |                                   ^
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Compression\Lzss.h:47:50: note: template parameter is declared here
   47 |     template <SizeType WindowSize = 64, SizeType MinMatch = 3>
      |                                                  ^
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:3841:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Diagnostics/LatencyHistogram.h:38:13: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   38 |             BucketOf(micros, bucket);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4117:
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
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4249:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/EnvFlag.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench/ASL_Benchmark.cpp:9:
In file included from D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL/ASL.h:4255:
D:/DeepSeek Harness Workspace/AISlopLibrary/bench\../ASL\Configuration/BoolParseLite.h:41:33: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   41 |             bool value = false; Parse(text, value); return value;
      |                                 ^~~~~~~~~~~~~~~~~~
9 warnings generated.
ASL benchmark
CPU: Intel(R) Core(TM) i9-14900HX
AES-NI=1 SHA-NI=1 AVX2=1
============================================================
  List::PushBack (5M int)                12.00 ms       416.58 Mops/s
  Dictionary insert (1M)                 40.52 ms        24.68 Mops/s
  Dictionary lookup (1M)                 24.73 ms        40.44 Mops/s
  SortedDictionary (红黑树) insert (200K)     32.08 ms         6.24 Mops/s
  Sort 快排 (1M int)                   61.96 ms        16.14 M/s
  PoolAllocator 65536 次分配+释放      0.12 ms       533.68 Mops/s
  BigInt 乘法 (2600×2500 位) ×200     37.14 ms         0.01 Mops/s
  BigInt 除法 (5000 / 2500 位) ×200     67.46 ms         0.00 Mops/s
  2000! 连乘 + 十进制输出          1.67 ms         5.74 kdigits
  SHA-256 (8 MiB)                         6.13 ms      1304.12 MB/s
  AES-128-CBC 加密 (8 MiB)              9.40 ms       850.71 MB/s
  AES-128-CBC 解密 (8 MiB)             11.45 ms       698.62 MB/s
  JSON 解析 (1000 对象 ×200)       110.08 ms        63.92 MB/s
  JSON 写出 (1000 对象 ×200)        73.21 ms        96.12 MB/s
  Regex Matches (6 组) ×20K           215.88 ms        92.64 Kops/s
  Regex IsMatch 邮箱 ×50K            230.16 ms       217.24 Kops/s
  Logger 过滤掉 20K 条                0.41 ms        48.77 Mops/s
  ConcurrentQueue 生产+消费 (200K)     13.05 ms        15.33 Mops/s
  ThreadPool 空任务调度 (20K)       29.79 ms       671.47 Kops/s
  ParallelFor 1M×64 sqrt                25.61 ms   串行   297.26 ms
  ParallelFor 1M×64 sqrt 加速比      25.61 ms        11.61 x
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
Dictionary<String,int> insert 200k           22.53 ms     112.7 ns/op  vs std  0.28x
Dictionary<String,int> lookup 200k           18.15 ms      90.7 ns/op  vs std  0.80x  视图键，零分配
Dictionary<int,int> insert 200k               8.23 ms      41.2 ns/op  vs std  0.37x
Dictionary<int,int> lookup 200k               1.41 ms       7.0 ns/op  vs std  0.56x
== 字符串 ==
String(const char*) 200k                      4.48 ms      22.4 ns/op  vs std  0.34x
String concat 200k                            5.31 ms      26.6 ns/op  vs std  0.43x
Substring(4,8) 200k                           2.42 ms      12.1 ns/op  vs std  0.95x
String operator== 200k                        0.57 ms       2.8 ns/op  vs std  0.65x
String hash 200k                              0.71 ms       3.6 ns/op  vs std  0.28x
IndexOf(char) 缓存内 320k                  1.17 ms       3.6 ns/op  vs std  1.04x
ToUpper 1MB                                   0.42 ms       0.0 ns/op  vs std  0.17x
Split(',') 64 fields x 50k                   15.63 ms    312.70 ns/op  vs std   n/a   每次 64 个片段
StringBuilder 1000 appends x200               1.13 ms    5653.5 ns/op  vs std  0.83x
== 数字 <-> 文本 ==
Convert::ToString(Int64) 200k                 4.83 ms      24.1 ns/op  vs std  0.41x  基线 std::to_string
Convert::ToString(double) 200k               14.19 ms      70.9 ns/op  vs std  1.06x  %.15g 口径，含 String 分配
Convert::ToString(double,F3) 200k            10.52 ms      52.6 ns/op  vs std  0.92x
Convert::ToString(UInt64) 200k                4.69 ms      23.5 ns/op  vs std  0.40x  基线 std::to_string
Convert::ToInt64 200k                         4.55 ms      22.7 ns/op  vs std  0.92x
Convert::ToDouble 200k                       14.52 ms      72.6 ns/op  vs std  0.96x
== 编码转换 ==
UTF8 -> UTF16 纯 ASCII                       1.20 ms      0.00 ns/op  vs std   n/a   1029 MB/s 不含分配
UTF8 -> UTF16 中英混合                    2.47 ms      0.00 ns/op  vs std   n/a   579 MB/s 不含分配
UTF16 -> UTF32 中英混合                   1.64 ms      0.00 ns/op  vs std   n/a   874 MB/s 不含分配
UTF16 -> UTF8 中英混合                    1.71 ms      0.00 ns/op  vs std   n/a   837 MB/s 不含分配
== 复合格式化 ==
String::Format 3 args 100k                   15.98 ms     159.8 ns/op  vs std  0.52x
```
