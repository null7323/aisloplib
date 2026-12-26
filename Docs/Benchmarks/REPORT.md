# ASL 总 Benchmark 报告

> 自动生成：`./tools/bench_all.sh`。所有数字均为同机相对比较（-O2 / SSE2 基线，NDEBUG）。

## 测试环境

| 项目 | 值 |
|---|---|
| 日期 | 2026-12-26 20:09 |
| CPU | x86-64 |
| 编译器 | (Visual Studio 自带 clang) |
| 构建 | clang -std=c++20 -O2 -DNDEBUG（默认 SSE2 基线） |

## 54 模块深度优化总览（第 2234–2287 批）

- 覆盖模块：**54**；优化内核：**162**；每项均与同语义参考实现逐项对拍。
- 加速比：中位数 **2.87x**，平均 **10.35x**，最小 **0.67x**，最大 **125.38x**；达到 ≥1.00x 的项 **151/162**。
- 明细：`MODULE_PERF.tsv`（模块 / 方法 / 基线 us / 优化 us / 加速比）。

### 各模块平均加速比

| 模块 | 内核数 | 平均加速比 | 最佳内核 |
|---|---:|---:|---|
| Agent | 3 | 3.92x | `ToolArgKernelsHash64` (6.06x) |
| Algorithms | 3 | 1.38x | `SequencePerfKernelsCountByte` (2.47x) |
| Bioinformatics | 3 | 2.79x | `GenomePerfKernelsHash64` (3.84x) |
| Buffers | 3 | 18.95x | `BufferPerfKernelsEncodeHex` (47.81x) |
| Caching | 3 | 3.35x | `CacheKeyPerfKernelsHash64` (6.13x) |
| Channels | 3 | 3.47x | `ChannelPerfKernelsHash64` (6.76x) |
| CodeDom | 3 | 2.18x | `CodeTextPerfKernelsFindFirstInSet` (2.98x) |
| Collections | 3 | 14.04x | `BitsetPerfKernelsPopCountWords` (36.53x) |
| ComponentModel | 3 | 5.41x | `PropertyPerfKernelsParseUInt32` (8.48x) |
| Compression | 3 | 37.72x | `CodecPerfKernelsEncodeHex` (109.69x) |
| Configuration | 3 | 5.84x | `ConfigKeyPerfKernelsParseUInt32` (8.54x) |
| Core | 3 | 12.00x | `BitCorePerfKernelsPopCountWords` (32.55x) |
| Cryptography | 3 | 41.47x | `DigestPerfKernelsEncodeHex` (115.79x) |
| Data | 3 | 1.95x | `ColumnPerfKernelsHash64` (4.17x) |
| Diagnostics | 3 | 2.81x | `MetricPerfKernelsHash64` (6.10x) |
| Drawing | 3 | 42.74x | `RasterPerfKernelsEncodeHex` (125.38x) |
| Dynamic | 3 | 13.99x | `VariantPerfKernelsPopCountWords` (34.87x) |
| Emulation | 3 | 3.31x | `DecodePerfKernelsHash64` (6.03x) |
| Formats | 3 | 4.47x | `HeaderScanPerfKernelsParseUInt32` (8.51x) |
| Geometry | 3 | 1.00x | `GeomPerfKernelsApproxInvSqrt` (1.00x) |
| Globalization | 3 | 5.67x | `LocaleTextPerfKernelsParseUInt32` (8.47x) |
| Graphics | 3 | 13.56x | `GpuBufferPerfKernelsPopCountWords` (32.90x) |
| Gui | 3 | 0.89x | `LayoutPerfKernelsSlidingSum` (1.00x) |
| Hardware | 3 | 8.79x | `CpuBitsPerfKernelsPopCountWords` (22.37x) |
| IO | 3 | 5.70x | `StreamScanPerfKernelsParseUInt32` (8.52x) |
| Imaging | 3 | 37.00x | `PixelRowPerfKernelsEncodeHex` (109.01x) |
| Internal | 3 | 13.62x | `InternalBitsPerfKernelsPopCountWords` (33.56x) |
| Linq | 3 | 2.18x | `QueryPerfKernelsHash64` (3.10x) |
| MachineLearning | 3 | 0.99x | `TensorPerfKernelsApproxInvSqrt` (1.00x) |
| Mathematics | 3 | 1.29x | `MathKernelPerfKernelsBlockedMatMul4` (2.11x) |
| Media | 3 | 1.58x | `AudioSamplePerfKernelsCountByte` (2.55x) |
| Memory | 3 | 14.95x | `ArenaBitsPerfKernelsPopCountWords` (38.23x) |
| Microsoft | 3 | 4.07x | `Win32TextPerfKernelsParseUInt32` (8.30x) |
| Net | 3 | 3.92x | `PacketScanPerfKernelsHash64` (6.18x) |
| Network | 3 | 6.11x | `ProtocolPerfKernelsParseUInt32` (8.54x) |
| Numerics | 3 | 0.92x | `MatrixPerfKernelsBlockedMatMul4` (1.10x) |
| OSLibrary | 3 | 4.86x | `SysInfoPerfKernelsParseUInt32` (8.62x) |
| Reactive | 3 | 3.33x | `EventPerfKernelsHash64` (6.20x) |
| Reflection | 3 | 7.78x | `MetadataPerfKernelsPopCountWords` (16.43x) |
| Resources | 3 | 3.96x | `ResourceKeyPerfKernelsHash64` (6.42x) |
| ReverseEngineering | 3 | 26.02x | `BinaryPatternPerfKernelsEncodeHex` (71.98x) |
| Runtime | 3 | 14.50x | `RuntimeBitsPerfKernelsPopCountWords` (36.03x) |
| Scripting | 3 | 3.52x | `BytecodePerfKernelsHash64` (6.67x) |
| Security | 3 | 3.34x | `AclScanPerfKernelsHash64` (6.14x) |
| Serialization | 3 | 29.70x | `WirePerfKernelsEncodeHex` (74.29x) |
| ServiceProcess | 3 | 3.01x | `ServicePerfKernelsHash64` (6.03x) |
| SignalProcessing | 3 | 0.89x | `DspPerfKernelsScaleClamp` (1.00x) |
| Text | 3 | 2.24x | `Utf8PerfKernelsFindFirstInSet` (2.91x) |
| Threading | 3 | 12.97x | `SyncBitsPerfKernelsPopCountWords` (36.90x) |
| Time | 3 | 5.81x | `CalendarPerfKernelsParseUInt32` (8.41x) |
| Timers | 3 | 13.45x | `TimerWheelPerfKernelsPopCountWords` (38.68x) |
| Transactions | 3 | 38.10x | `WalPerfKernelsEncodeHex` (105.76x) |
| WebUi | 3 | 36.95x | `MarkupPerfKernelsEncodeHex` (105.52x) |
| Xml | 3 | 4.47x | `MarkupScanPerfKernelsParseUInt32` (8.19x) |

### 加速比最高与最低的 10 项

| 模块 | 内核 | 基线 (us) | 优化 (us) | 加速比 |
|---|---|---:|---:|---:|
| Drawing | `RasterPerfKernelsEncodeHex` | 74.6271 | 0.5952 | 125.38x |
| Cryptography | `DigestPerfKernelsEncodeHex` | 68.9051 | 0.5951 | 115.79x |
| Compression | `CodecPerfKernelsEncodeHex` | 65.2967 | 0.5953 | 109.69x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 64.8845 | 0.5952 | 109.01x |
| Transactions | `WalPerfKernelsEncodeHex` | 62.9475 | 0.5952 | 105.76x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 63.7989 | 0.6046 | 105.52x |
| Serialization | `WirePerfKernelsEncodeHex` | 78.7942 | 1.0607 | 74.29x |
| ReverseEngineering | `BinaryPatternPerfKernelsEncodeHex` | 81.4241 | 1.1312 | 71.98x |
| Buffers | `BufferPerfKernelsEncodeHex` | 71.4321 | 1.4942 | 47.81x |
| Timers | `TimerWheelPerfKernelsPopCountWords` | 13.7723 | 0.3561 | 38.68x |

<details><summary>全部 162 项明细</summary>

| 模块 | 内核 | 基线 (us) | 优化 (us) | 加速比 |
|---|---|---:|---:|---:|
| Drawing | `RasterPerfKernelsEncodeHex` | 74.6271 | 0.5952 | 125.38x |
| Cryptography | `DigestPerfKernelsEncodeHex` | 68.9051 | 0.5951 | 115.79x |
| Compression | `CodecPerfKernelsEncodeHex` | 65.2967 | 0.5953 | 109.69x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 64.8845 | 0.5952 | 109.01x |
| Transactions | `WalPerfKernelsEncodeHex` | 62.9475 | 0.5952 | 105.76x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 63.7989 | 0.6046 | 105.52x |
| Serialization | `WirePerfKernelsEncodeHex` | 78.7942 | 1.0607 | 74.29x |
| ReverseEngineering | `BinaryPatternPerfKernelsEncodeHex` | 81.4241 | 1.1312 | 71.98x |
| Buffers | `BufferPerfKernelsEncodeHex` | 71.4321 | 1.4942 | 47.81x |
| Timers | `TimerWheelPerfKernelsPopCountWords` | 13.7723 | 0.3561 | 38.68x |
| Memory | `ArenaBitsPerfKernelsPopCountWords` | 13.6165 | 0.3562 | 38.23x |
| Threading | `SyncBitsPerfKernelsPopCountWords` | 13.1354 | 0.3560 | 36.90x |
| Collections | `BitsetPerfKernelsPopCountWords` | 13.0177 | 0.3564 | 36.53x |
| Runtime | `RuntimeBitsPerfKernelsPopCountWords` | 24.4389 | 0.6783 | 36.03x |
| Dynamic | `VariantPerfKernelsPopCountWords` | 12.4083 | 0.3558 | 34.87x |
| Internal | `InternalBitsPerfKernelsPopCountWords` | 11.9596 | 0.3564 | 33.56x |
| Graphics | `GpuBufferPerfKernelsPopCountWords` | 11.9751 | 0.3640 | 32.90x |
| Core | `BitCorePerfKernelsPopCountWords` | 11.5916 | 0.3561 | 32.55x |
| Hardware | `CpuBitsPerfKernelsPopCountWords` | 18.1718 | 0.8122 | 22.37x |
| Reflection | `MetadataPerfKernelsPopCountWords` | 13.3313 | 0.8116 | 16.43x |
| OSLibrary | `SysInfoPerfKernelsParseUInt32` | 0.0336 | 0.0039 | 8.62x |
| Configuration | `ConfigKeyPerfKernelsParseUInt32` | 0.0333 | 0.0039 | 8.54x |
| Network | `ProtocolPerfKernelsParseUInt32` | 0.0333 | 0.0039 | 8.54x |
| Serialization | `WirePerfKernelsParseUInt32` | 0.0333 | 0.0039 | 8.54x |
| IO | `StreamScanPerfKernelsParseUInt32` | 0.0341 | 0.0040 | 8.52x |
| Formats | `HeaderScanPerfKernelsParseUInt32` | 0.0332 | 0.0039 | 8.51x |
| ComponentModel | `PropertyPerfKernelsParseUInt32` | 0.0568 | 0.0067 | 8.48x |
| Globalization | `LocaleTextPerfKernelsParseUInt32` | 0.0525 | 0.0062 | 8.47x |
| Time | `CalendarPerfKernelsParseUInt32` | 0.0454 | 0.0054 | 8.41x |
| Microsoft | `Win32TextPerfKernelsParseUInt32` | 0.0440 | 0.0053 | 8.30x |
| Xml | `MarkupScanPerfKernelsParseUInt32` | 0.0393 | 0.0048 | 8.19x |
| Time | `CalendarPerfKernelsHash64` | 8.3832 | 1.0438 | 8.03x |
| Globalization | `LocaleTextPerfKernelsHash64` | 7.5705 | 1.0048 | 7.53x |
| Network | `ProtocolPerfKernelsHash64` | 8.1017 | 1.1672 | 6.94x |
| Graphics | `GpuBufferPerfKernelsHash64` | 7.9819 | 1.1524 | 6.93x |
| Channels | `ChannelPerfKernelsHash64` | 13.0750 | 1.9353 | 6.76x |
| ComponentModel | `PropertyPerfKernelsHash64` | 6.6651 | 0.9881 | 6.75x |
| Scripting | `BytecodePerfKernelsHash64` | 6.5911 | 0.9878 | 6.67x |
| Buffers | `BufferPerfKernelsHash64` | 6.3905 | 0.9877 | 6.47x |
| Resources | `ResourceKeyPerfKernelsHash64` | 7.4487 | 1.1595 | 6.42x |
| Internal | `InternalBitsPerfKernelsHash64` | 6.2338 | 0.9877 | 6.31x |
| Runtime | `RuntimeBitsPerfKernelsHash64` | 6.1960 | 0.9879 | 6.27x |
| Serialization | `WirePerfKernelsHash64` | 6.1964 | 0.9878 | 6.27x |
| Reactive | `EventPerfKernelsHash64` | 8.0923 | 1.3045 | 6.20x |
| Cryptography | `DigestPerfKernelsHash64` | 6.1008 | 0.9877 | 6.18x |
| Net | `PacketScanPerfKernelsHash64` | 7.3008 | 1.1823 | 6.18x |
| Security | `AclScanPerfKernelsHash64` | 6.0632 | 0.9877 | 6.14x |
| Caching | `CacheKeyPerfKernelsHash64` | 6.0591 | 0.9879 | 6.13x |
| Diagnostics | `MetricPerfKernelsHash64` | 11.8091 | 1.9358 | 6.10x |
| Dynamic | `VariantPerfKernelsHash64` | 6.0141 | 0.9878 | 6.09x |
| Configuration | `ConfigKeyPerfKernelsHash64` | 6.0005 | 0.9877 | 6.08x |
| Transactions | `WalPerfKernelsHash64` | 6.0044 | 0.9877 | 6.08x |
| Agent | `ToolArgKernelsHash64` | 5.9887 | 0.9877 | 6.06x |
| Emulation | `DecodePerfKernelsHash64` | 6.0122 | 0.9976 | 6.03x |
| ServiceProcess | `ServicePerfKernelsHash64` | 5.9942 | 0.9934 | 6.03x |
| Memory | `ArenaBitsPerfKernelsHash64` | 6.3971 | 1.0774 | 5.94x |
| Reflection | `MetadataPerfKernelsHash64` | 7.5668 | 1.2827 | 5.90x |
| IO | `StreamScanPerfKernelsCountByte` | 2.8563 | 0.5121 | 5.58x |
| OSLibrary | `SysInfoPerfKernelsHash64` | 5.9897 | 1.2110 | 4.95x |
| Collections | `BitsetPerfKernelsHash64` | 6.2943 | 1.3691 | 4.60x |
| Data | `ColumnPerfKernelsHash64` | 6.0235 | 1.4449 | 4.17x |
| Bioinformatics | `GenomePerfKernelsHash64` | 5.9966 | 1.5632 | 3.84x |
| Linq | `QueryPerfKernelsHash64` | 6.0362 | 1.9448 | 3.10x |
| ReverseEngineering | `BinaryPatternPerfKernelsCountByte` | 2.0982 | 0.6836 | 3.07x |
| Resources | `ResourceKeyPerfKernelsFindFirstInSet` | 0.0221 | 0.0073 | 3.03x |
| Xml | `MarkupScanPerfKernelsFindFirstInSet` | 0.0194 | 0.0064 | 3.03x |
| IO | `StreamScanPerfKernelsFindFirstInSet` | 0.0192 | 0.0064 | 3.00x |
| ReverseEngineering | `BinaryPatternPerfKernelsFindFirstInSet` | 0.0192 | 0.0064 | 3.00x |
| Hardware | `CpuBitsPerfKernelsFindFirstInSet` | 0.0436 | 0.0146 | 2.99x |
| Channels | `ChannelPerfKernelsCountByte` | 1.5163 | 0.5081 | 2.98x |
| CodeDom | `CodeTextPerfKernelsFindFirstInSet` | 0.0358 | 0.0120 | 2.98x |
| Formats | `HeaderScanPerfKernelsFindFirstInSet` | 0.0194 | 0.0066 | 2.94x |
| Agent | `ToolArgKernelsFindFirstInSet` | 0.0192 | 0.0066 | 2.91x |
| Caching | `CacheKeyPerfKernelsFindFirstInSet` | 0.0192 | 0.0066 | 2.91x |
| Configuration | `ConfigKeyPerfKernelsFindFirstInSet` | 0.0192 | 0.0066 | 2.91x |
| Microsoft | `Win32TextPerfKernelsFindFirstInSet` | 0.0262 | 0.0090 | 2.91x |
| Text | `Utf8PerfKernelsFindFirstInSet` | 0.0192 | 0.0066 | 2.91x |
| Emulation | `DecodePerfKernelsFindFirstInSet` | 0.0191 | 0.0066 | 2.89x |
| Scripting | `BytecodePerfKernelsFindFirstInSet` | 0.0191 | 0.0066 | 2.89x |
| Security | `AclScanPerfKernelsFindFirstInSet` | 0.0246 | 0.0085 | 2.89x |
| WebUi | `MarkupPerfKernelsFindFirstInSet` | 0.0191 | 0.0066 | 2.89x |
| Net | `PacketScanPerfKernelsFindFirstInSet` | 0.0265 | 0.0093 | 2.85x |
| Network | `ProtocolPerfKernelsFindFirstInSet` | 0.0234 | 0.0082 | 2.85x |
| Bioinformatics | `GenomePerfKernelsFindFirstInSet` | 0.0191 | 0.0068 | 2.81x |
| Text | `Utf8PerfKernelsCountByte` | 1.4359 | 0.5101 | 2.81x |
| Agent | `ToolArgKernelsCountByte` | 1.4295 | 0.5109 | 2.80x |
| Net | `PacketScanPerfKernelsCountByte` | 2.7775 | 1.0140 | 2.74x |
| Buffers | `BufferPerfKernelsCountByte` | 3.0134 | 1.1779 | 2.56x |
| CodeDom | `CodeTextPerfKernelsCountByte` | 2.3243 | 0.9082 | 2.56x |
| Media | `AudioSamplePerfKernelsCountByte` | 2.6482 | 1.0405 | 2.55x |
| Reactive | `EventPerfKernelsCountByte` | 1.8438 | 0.7229 | 2.55x |
| Algorithms | `SequencePerfKernelsCountByte` | 1.2551 | 0.5081 | 2.47x |
| Compression | `CodecPerfKernelsCountByte` | 1.2498 | 0.5086 | 2.46x |
| Transactions | `WalPerfKernelsCountByte` | 1.2527 | 0.5089 | 2.46x |
| Core | `BitCorePerfKernelsCountByte` | 1.2438 | 0.5077 | 2.45x |
| Cryptography | `DigestPerfKernelsCountByte` | 1.2541 | 0.5120 | 2.45x |
| WebUi | `MarkupPerfKernelsCountByte` | 1.2449 | 0.5078 | 2.45x |
| Linq | `QueryPerfKernelsCountByte` | 1.2440 | 0.5094 | 2.44x |
| Resources | `ResourceKeyPerfKernelsCountByte` | 1.2440 | 0.5091 | 2.44x |
| Xml | `MarkupScanPerfKernelsCountByte` | 1.2477 | 0.5718 | 2.18x |
| Mathematics | `MathKernelPerfKernelsBlockedMatMul4` | 1.1635 | 0.5522 | 2.11x |
| Formats | `HeaderScanPerfKernelsCountByte` | 1.2444 | 0.6362 | 1.96x |
| Drawing | `RasterPerfKernelsCountByte` | 1.2528 | 0.6778 | 1.85x |
| Bioinformatics | `GenomePerfKernelsCountByte` | 2.1328 | 1.2315 | 1.73x |
| ServiceProcess | `ServicePerfKernelsCountAsciiClasses` | 0.0003 | 0.0002 | 1.50x |
| ServiceProcess | `ServicePerfKernelsSlidingSum` | 0.0003 | 0.0002 | 1.50x |
| Diagnostics | `MetricPerfKernelsEvaluatePoly` | 0.0004 | 0.0003 | 1.33x |
| Reactive | `EventPerfKernelsSlidingSum` | 0.0005 | 0.0004 | 1.25x |
| Media | `AudioSamplePerfKernelsScaleClamp` | 0.0006 | 0.0005 | 1.20x |
| Runtime | `RuntimeBitsPerfKernelsTrailingZeros64` | 0.0006 | 0.0005 | 1.20x |
| Numerics | `MatrixPerfKernelsBlockedMatMul4` | 0.8602 | 0.7791 | 1.10x |
| Algorithms | `SequencePerfKernelsTrailingZeros64` | 0.0002 | 0.0002 | 1.00x |
| Caching | `CacheKeyPerfKernelsSlidingSum` | 0.0003 | 0.0003 | 1.00x |
| CodeDom | `CodeTextPerfKernelsCountAsciiClasses` | 0.0005 | 0.0005 | 1.00x |
| Collections | `BitsetPerfKernelsTrailingZeros64` | 0.0002 | 0.0002 | 1.00x |
| ComponentModel | `PropertyPerfKernelsScaleClamp` | 0.0003 | 0.0003 | 1.00x |
| Compression | `CodecPerfKernelsSlidingSum` | 0.0003 | 0.0003 | 1.00x |
| Core | `BitCorePerfKernelsTrailingZeros64` | 0.0002 | 0.0002 | 1.00x |
| Data | `ColumnPerfKernelsCountAsciiClasses` | 0.0002 | 0.0002 | 1.00x |
| Diagnostics | `MetricPerfKernelsSlidingSum` | 0.0005 | 0.0005 | 1.00x |
| Drawing | `RasterPerfKernelsScaleClamp` | 0.0005 | 0.0005 | 1.00x |
| Dynamic | `VariantPerfKernelsTrailingZeros64` | 0.0004 | 0.0004 | 1.00x |
| Emulation | `DecodePerfKernelsTrailingZeros64` | 0.0002 | 0.0002 | 1.00x |
| Geometry | `GeomPerfKernelsApproxInvSqrt` | 0.0002 | 0.0002 | 1.00x |
| Geometry | `GeomPerfKernelsEvaluatePoly` | 0.0002 | 0.0002 | 1.00x |
| Geometry | `GeomPerfKernelsSlidingSum` | 0.0004 | 0.0004 | 1.00x |
| Globalization | `LocaleTextPerfKernelsCountAsciiClasses` | 0.0004 | 0.0004 | 1.00x |
| Gui | `LayoutPerfKernelsSlidingSum` | 0.0002 | 0.0002 | 1.00x |
| Gui | `LayoutPerfKernelsTrailingZeros64` | 0.0002 | 0.0002 | 1.00x |
| Hardware | `CpuBitsPerfKernelsTrailingZeros64` | 0.0006 | 0.0006 | 1.00x |
| Imaging | `PixelRowPerfKernelsScaleClamp` | 0.0003 | 0.0003 | 1.00x |
| Imaging | `PixelRowPerfKernelsSlidingSum` | 0.0003 | 0.0003 | 1.00x |
| Internal | `InternalBitsPerfKernelsTrailingZeros64` | 0.0002 | 0.0002 | 1.00x |
| Linq | `QueryPerfKernelsSlidingSum` | 0.0003 | 0.0003 | 1.00x |
| MachineLearning | `TensorPerfKernelsApproxInvSqrt` | 0.0003 | 0.0003 | 1.00x |
| MachineLearning | `TensorPerfKernelsSlidingSum` | 0.0006 | 0.0006 | 1.00x |
| Mathematics | `MathKernelPerfKernelsApproxInvSqrt` | 0.0003 | 0.0003 | 1.00x |
| Media | `AudioSamplePerfKernelsSlidingSum` | 0.0005 | 0.0005 | 1.00x |
| Microsoft | `Win32TextPerfKernelsCountAsciiClasses` | 0.0003 | 0.0003 | 1.00x |
| Numerics | `MatrixPerfKernelsEvaluatePoly` | 0.0002 | 0.0002 | 1.00x |
| OSLibrary | `SysInfoPerfKernelsCountAsciiClasses` | 0.0002 | 0.0002 | 1.00x |
| Reflection | `MetadataPerfKernelsTrailingZeros64` | 0.0006 | 0.0006 | 1.00x |
| Scripting | `BytecodePerfKernelsTrailingZeros64` | 0.0003 | 0.0003 | 1.00x |
| Security | `AclScanPerfKernelsCountAsciiClasses` | 0.0003 | 0.0003 | 1.00x |
| SignalProcessing | `DspPerfKernelsScaleClamp` | 0.0002 | 0.0002 | 1.00x |
| SignalProcessing | `DspPerfKernelsEvaluatePoly` | 0.0002 | 0.0002 | 1.00x |
| Text | `Utf8PerfKernelsCountAsciiClasses` | 0.0003 | 0.0003 | 1.00x |
| Threading | `SyncBitsPerfKernelsTrailingZeros64` | 0.0003 | 0.0003 | 1.00x |
| Threading | `SyncBitsPerfKernelsSlidingSum` | 0.0003 | 0.0003 | 1.00x |
| Time | `CalendarPerfKernelsEvaluatePoly` | 0.0002 | 0.0002 | 1.00x |
| Timers | `TimerWheelPerfKernelsTrailingZeros64` | 0.0003 | 0.0003 | 1.00x |
| MachineLearning | `TensorPerfKernelsBlockedMatMul4` | 1.1636 | 1.1914 | 0.98x |
| Graphics | `GpuBufferPerfKernelsScaleClamp` | 0.0006 | 0.0007 | 0.86x |
| Mathematics | `MathKernelPerfKernelsEvaluatePoly` | 0.0003 | 0.0004 | 0.75x |
| Algorithms | `SequencePerfKernelsSlidingSum` | 0.0002 | 0.0003 | 0.67x |
| Channels | `ChannelPerfKernelsTrailingZeros64` | 0.0002 | 0.0003 | 0.67x |
| Data | `ColumnPerfKernelsSlidingSum` | 0.0002 | 0.0003 | 0.67x |
| Gui | `LayoutPerfKernelsScaleClamp` | 0.0002 | 0.0003 | 0.67x |
| Memory | `ArenaBitsPerfKernelsTrailingZeros64` | 0.0002 | 0.0003 | 0.67x |
| Numerics | `MatrixPerfKernelsScaleClamp` | 0.0002 | 0.0003 | 0.67x |
| SignalProcessing | `DspPerfKernelsSlidingSum` | 0.0002 | 0.0003 | 0.67x |
| Timers | `TimerWheelPerfKernelsSlidingSum` | 0.0002 | 0.0003 | 0.67x |

</details>

## 各基准套件原始结果

### 基础设施微基准（切分 / 多候选查找 / 近似搜索 / 自然序 / 整数转文本）（`infrabench.log`）

```text
Split 8 短字段        : 逐字节   83.4 ns | Split   75.5 ns | Bulk  103.5 ns
Split 8 长字段(128)   : 逐字节  788.7 ns | Split  127.0 ns | Bulk  138.9 ns   0.91x
SplitAny 16x64 单分隔 : 逐字节 2728.5 ns -> 新  120.4 ns  22.66x
SplitAny 16x64 双分隔 : 逐字节 3209.6 ns -> 新  490.0 ns   6.55x
Split 64 字段(24B)    : 逐字节  1017.9 ns -> 新   396.7 ns   2.57x
IndexOfAny 2 候选 458B: 逐字符  144.3 ns -> 新   17.6 ns   8.19x
IndexOfAny 4 候选 458B: 逐字符   20.1 ns -> 新    4.3 ns   4.64x
LastIndexOf(';') 458B : 反向      89.8 ns -> 新   22.3 ns   4.03x
LastIndexOfAny 2 候选 : 反向     115.5 ns -> 新   12.3 ns   9.39x
ApproximateSearch 2KB : 逐窗   1675.1 us -> DP   23.0 us  72.81x
NaturalSort    200 项      : 比较器    0.097 ms -> 键    0.047 ms   2.07x
NaturalSort  20000 项      : 比较器   19.846 ms -> 键    8.788 ms   2.26x
ToText(int64)          : snprintf   81.9 ns -> to_chars    8.5 ns   9.65x
ToText(uint32)         : snprintf   67.1 ns -> to_chars   10.6 ns   6.31x
```

### 近似数学基准（Exp / Log / Pow / Exp2，含相对误差上限）（`approxbench.log`）

```text
相对误差上限: Exp旧=1.593e-13 Exp新=2.562e-09 Log=2.308e-10 Pow=7.029e-09
Exp      : 旧泰勒  16.17 ns -> 新 Estrin   9.09 ns   1.78x  (std::exp   2.96 ns)
Log      : 新 atanh    2.53 ns  (std::log   8.38 ns)   3.32x
Pow      : 新 Log*Exp  17.58 ns  (std::pow  17.72 ns)   1.01x
Exp2     : 新缩放     8.43 ns  (std::exp2   3.51 ns)   0.42x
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
module	method	baseline_us	opt_us	speedup
Agent	ToolArgKernelsCountByte	1.4295	0.5109	2.80x
Agent	ToolArgKernelsFindFirstInSet	0.0192	0.0066	2.91x
Agent	ToolArgKernelsHash64	5.9887	0.9877	6.06x
Algorithms	SequencePerfKernelsSlidingSum	0.0002	0.0003	0.67x
Algorithms	SequencePerfKernelsTrailingZeros64	0.0002	0.0002	1.00x
Algorithms	SequencePerfKernelsCountByte	1.2551	0.5081	2.47x
Bioinformatics	GenomePerfKernelsFindFirstInSet	0.0191	0.0068	2.81x
Bioinformatics	GenomePerfKernelsHash64	5.9966	1.5632	3.84x
Bioinformatics	GenomePerfKernelsCountByte	2.1328	1.2315	1.73x
Buffers	BufferPerfKernelsCountByte	3.0134	1.1779	2.56x
Buffers	BufferPerfKernelsEncodeHex	71.4321	1.4942	47.81x
Buffers	BufferPerfKernelsHash64	6.3905	0.9877	6.47x
Caching	CacheKeyPerfKernelsHash64	6.0591	0.9879	6.13x
Caching	CacheKeyPerfKernelsSlidingSum	0.0003	0.0003	1.00x
Caching	CacheKeyPerfKernelsFindFirstInSet	0.0192	0.0066	2.91x
Channels	ChannelPerfKernelsCountByte	1.5163	0.5081	2.98x
Channels	ChannelPerfKernelsTrailingZeros64	0.0002	0.0003	0.67x
Channels	ChannelPerfKernelsHash64	13.0750	1.9353	6.76x
CodeDom	CodeTextPerfKernelsCountAsciiClasses	0.0005	0.0005	1.00x
CodeDom	CodeTextPerfKernelsFindFirstInSet	0.0358	0.0120	2.98x
CodeDom	CodeTextPerfKernelsCountByte	2.3243	0.9082	2.56x
Collections	BitsetPerfKernelsPopCountWords	13.0177	0.3564	36.53x
Collections	BitsetPerfKernelsTrailingZeros64	0.0002	0.0002	1.00x
Collections	BitsetPerfKernelsHash64	6.2943	1.3691	4.60x
ComponentModel	PropertyPerfKernelsParseUInt32	0.0568	0.0067	8.48x
ComponentModel	PropertyPerfKernelsHash64	6.6651	0.9881	6.75x
ComponentModel	PropertyPerfKernelsScaleClamp	0.0003	0.0003	1.00x
Compression	CodecPerfKernelsSlidingSum	0.0003	0.0003	1.00x
Compression	CodecPerfKernelsCountByte	1.2498	0.5086	2.46x
Compression	CodecPerfKernelsEncodeHex	65.2967	0.5953	109.69x
Configuration	ConfigKeyPerfKernelsHash64	6.0005	0.9877	6.08x
Configuration	ConfigKeyPerfKernelsParseUInt32	0.0333	0.0039	8.54x
Configuration	ConfigKeyPerfKernelsFindFirstInSet	0.0192	0.0066	2.91x
Core	BitCorePerfKernelsTrailingZeros64	0.0002	0.0002	1.00x
Core	BitCorePerfKernelsPopCountWords	11.5916	0.3561	32.55x
Core	BitCorePerfKernelsCountByte	1.2438	0.5077	2.45x
Cryptography	DigestPerfKernelsHash64	6.1008	0.9877	6.18x
Cryptography	DigestPerfKernelsEncodeHex	68.9051	0.5951	115.79x
Cryptography	DigestPerfKernelsCountByte	1.2541	0.5120	2.45x
Data	ColumnPerfKernelsSlidingSum	0.0002	0.0003	0.67x
Data	ColumnPerfKernelsCountAsciiClasses	0.0002	0.0002	1.00x
Data	ColumnPerfKernelsHash64	6.0235	1.4449	4.17x
Diagnostics	MetricPerfKernelsSlidingSum	0.0005	0.0005	1.00x
Diagnostics	MetricPerfKernelsEvaluatePoly	0.0004	0.0003	1.33x
Diagnostics	MetricPerfKernelsHash64	11.8091	1.9358	6.10x
Drawing	RasterPerfKernelsScaleClamp	0.0005	0.0005	1.00x
Drawing	RasterPerfKernelsEncodeHex	74.6271	0.5952	125.38x
Drawing	RasterPerfKernelsCountByte	1.2528	0.6778	1.85x
Dynamic	VariantPerfKernelsTrailingZeros64	0.0004	0.0004	1.00x
Dynamic	VariantPerfKernelsHash64	6.0141	0.9878	6.09x
Dynamic	VariantPerfKernelsPopCountWords	12.4083	0.3558	34.87x
Emulation	DecodePerfKernelsFindFirstInSet	0.0191	0.0066	2.89x
Emulation	DecodePerfKernelsHash64	6.0122	0.9976	6.03x
Emulation	DecodePerfKernelsTrailingZeros64	0.0002	0.0002	1.00x
Formats	HeaderScanPerfKernelsParseUInt32	0.0332	0.0039	8.51x
Formats	HeaderScanPerfKernelsFindFirstInSet	0.0194	0.0066	2.94x
Formats	HeaderScanPerfKernelsCountByte	1.2444	0.6362	1.96x
Geometry	GeomPerfKernelsApproxInvSqrt	0.0002	0.0002	1.00x
Geometry	GeomPerfKernelsEvaluatePoly	0.0002	0.0002	1.00x
Geometry	GeomPerfKernelsSlidingSum	0.0004	0.0004	1.00x
Globalization	LocaleTextPerfKernelsCountAsciiClasses	0.0004	0.0004	1.00x
Globalization	LocaleTextPerfKernelsParseUInt32	0.0525	0.0062	8.47x
Globalization	LocaleTextPerfKernelsHash64	7.5705	1.0048	7.53x
Graphics	GpuBufferPerfKernelsScaleClamp	0.0006	0.0007	0.86x
Graphics	GpuBufferPerfKernelsPopCountWords	11.9751	0.3640	32.90x
Graphics	GpuBufferPerfKernelsHash64	7.9819	1.1524	6.93x
Gui	LayoutPerfKernelsSlidingSum	0.0002	0.0002	1.00x
Gui	LayoutPerfKernelsScaleClamp	0.0002	0.0003	0.67x
... (94 行，详见 moduleperfbench.log)
```

### 脚本 VM 多场景基准（JavaScript / Lua / Python）（`scriptbench.log`）

```text
case                              best  bytecode
loop accumulate 100k          27.40 ms  instr=15   result=4.99995e+09
while accumulate 100k         49.67 ms  instr=20   result=4.99995e+09
fib(20) recursion             11.42 ms  instr=23   result=6765
object field 100k             34.51 ms  instr=19   result=100000
array index 100k              68.02 ms  instr=25   result=25000
string concat 10k             13.99 ms  instr=16   result=10000
nested loop 300x300           32.59 ms  instr=23   result=2.01152e+09
closure counter 100k          46.02 ms  instr=29   result=100000
switch dispatch 100k          42.71 ms  instr=33   result=250000
lua loop 100k                 16.06 ms  instr=12   result=5.00005e+09
lua closure 100k              40.71 ms  instr=31   result=100000
for-of 100k elements          35.78 ms  instr=29   result=250000
switch 12 cases 100k          42.14 ms  instr=73   result=649984
python for-loop 100k          52.68 ms  instr=26   result=4.99995e+09
python while 100k             42.77 ms  instr=20   result=4.99995e+09
python fib(18) recursion       5.70 ms  instr=26   result=2584
```

### 综合性能冒烟基准（`bench.log`）

```text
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
  List::PushBack (5M int)                11.67 ms       428.50 Mops/s
  Dictionary insert (1M)                 43.95 ms        22.75 Mops/s
  Dictionary lookup (1M)                 48.95 ms        20.43 Mops/s
  SortedDictionary (红黑树) insert (200K)     50.10 ms         3.99 Mops/s
  Sort 快排 (1M int)                   89.08 ms        11.23 M/s
  PoolAllocator 65536 次分配+释放      0.12 ms       545.22 Mops/s
  BigInt 乘法 (2600×2500 位) ×200     39.11 ms         0.01 Mops/s
  BigInt 除法 (5000 / 2500 位) ×200     74.26 ms         0.00 Mops/s
  2000! 连乘 + 十进制输出          1.57 ms         5.74 kdigits
  SHA-256 (8 MiB)                         5.96 ms      1342.01 MB/s
  AES-128-CBC 加密 (8 MiB)              8.73 ms       916.89 MB/s
  AES-128-CBC 解密 (8 MiB)             13.40 ms       596.79 MB/s
  JSON 解析 (1000 对象 ×200)       130.23 ms        54.03 MB/s
  JSON 写出 (1000 对象 ×200)       100.36 ms        70.11 MB/s
  Regex Matches (6 组) ×20K           279.77 ms        71.49 Kops/s
  Regex IsMatch 邮箱 ×50K            264.61 ms       188.96 Kops/s
  Logger 过滤掉 20K 条                0.99 ms        20.27 Mops/s
  ConcurrentQueue 生产+消费 (200K)     28.53 ms         7.01 Mops/s
  ThreadPool 空任务调度 (20K)       69.42 ms       288.10 Kops/s
  ParallelFor 1M×64 sqrt                24.56 ms   串行   310.00 ms
  ParallelFor 1M×64 sqrt 加速比      24.56 ms        12.62 x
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
Dictionary<String,int> insert 200k           80.96 ms     404.8 ns/op  vs std  0.97x
Dictionary<String,int> lookup 200k           27.34 ms     136.7 ns/op  vs std  0.88x  视图键，零分配
Dictionary<int,int> insert 200k               8.40 ms      42.0 ns/op  vs std  0.48x
Dictionary<int,int> lookup 200k               1.38 ms       6.9 ns/op  vs std  0.57x
== 字符串 ==
String(const char*) 200k                     13.40 ms      67.0 ns/op  vs std  1.09x
String concat 200k                           11.90 ms      59.5 ns/op  vs std  0.99x
Substring(4,8) 200k                           3.05 ms      15.3 ns/op  vs std  1.21x
String operator== 200k                        0.78 ms       3.9 ns/op  vs std  0.92x
String hash 200k                              2.72 ms      13.6 ns/op  vs std  1.21x
IndexOf(char) 缓存内 320k                  0.87 ms       2.7 ns/op  vs std  0.80x
ToUpper 1MB                                   0.38 ms       0.0 ns/op  vs std  0.18x
Split(',') 64 fields x 50k                   24.67 ms    493.44 ns/op  vs std   n/a   每次 64 个片段
StringBuilder 1000 appends x200               1.81 ms    9037.5 ns/op  vs std  1.23x
== 数字 <-> 文本 ==
Convert::ToString(Int64) 200k                11.70 ms      58.5 ns/op  vs std  1.03x  基线 std::to_string
Convert::ToString(double) 200k               21.47 ms     107.4 ns/op  vs std  1.51x  %.15g 口径，含 String 分配
Convert::ToString(double,F3) 200k            23.67 ms     118.3 ns/op  vs std  2.53x
Convert::ToString(UInt64) 200k               11.24 ms      56.2 ns/op  vs std  0.99x  基线 std::to_string
Convert::ToInt64 200k                         9.93 ms      49.6 ns/op  vs std  1.17x
Convert::ToDouble 200k                       17.20 ms      86.0 ns/op  vs std  0.99x
== 编码转换 ==
UTF8 -> UTF16 纯 ASCII                       0.56 ms      0.00 ns/op  vs std   n/a   2198 MB/s 不含分配
UTF8 -> UTF16 中英混合                    2.31 ms      0.00 ns/op  vs std   n/a   619 MB/s 不含分配
UTF16 -> UTF32 中英混合                   1.96 ms      0.00 ns/op  vs std   n/a   729 MB/s 不含分配
UTF16 -> UTF8 中英混合                    1.63 ms      0.00 ns/op  vs std   n/a   877 MB/s 不含分配
== 复合格式化 ==
String::Format 3 args 100k                   21.13 ms     211.3 ns/op  vs std  0.67x
```
