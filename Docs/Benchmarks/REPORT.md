# ASL 总 Benchmark 报告

> 自动生成：`./tools/bench_all.sh`。所有数字均为同机相对比较（-O2 / NDEBUG / 默认运行期 AVX2 自动分派 + SSE2 回退）。

## 测试环境

| 项目 | 值 |
|---|---|
| 日期 | 2026-12-27 22:31 |
| CPU | x86-64 |
| 编译器 | (Visual Studio 自带 clang) |
| 构建 | clang -std=c++20 -O2 -DNDEBUG（默认未加 -m 开关；运行期检测 CPU 支持后自动进入 AVX2 内核，否则 SSE2/标量回退） |

## 54 模块深度优化总览（第 2234–2287 批）

- 覆盖模块：**54**；优化内核：**162**；每项均与同语义参考实现逐项对拍。
- 加速比：中位数 **13.25x**，平均 **158.97x**，最小 **1.05x**，最大 **2088.98x**；达到 ≥1.00x 的项 **162/162**。
- 明细：`MODULE_PERF.tsv`（模块 / 方法 / 基线 ns / 优化 ns / 加速比）。

### 各模块平均加速比

| 模块 | 内核数 | 平均加速比 | 最佳内核 |
|---|---:|---:|---|
| Agent | 3 | 11.42x | `ToolArgKernelsCountByte` (18.41x) |
| Algorithms | 3 | 19.10x | `SequencePerfKernelsTrailingZeros64` (27.56x) |
| Bioinformatics | 3 | 11.68x | `GenomePerfKernelsCountByte` (19.36x) |
| Buffers | 3 | 278.13x | `BufferPerfKernelsEncodeHex` (802.93x) |
| Caching | 3 | 8.73x | `CacheKeyPerfKernelsHash64` (12.86x) |
| Channels | 3 | 18.94x | `ChannelPerfKernelsTrailingZeros64` (24.42x) |
| CodeDom | 3 | 11.29x | `CodeTextPerfKernelsCountByte` (19.31x) |
| Collections | 3 | 30.05x | `BitsetPerfKernelsPopCountWords` (53.88x) |
| ComponentModel | 3 | 687.76x | `PropertyPerfKernelsPrefixSum` (2040.43x) |
| Compression | 3 | 269.53x | `CodecPerfKernelsEncodeHex` (779.07x) |
| Configuration | 3 | 8.63x | `ConfigKeyPerfKernelsHash64` (14.23x) |
| Core | 3 | 32.04x | `BitCorePerfKernelsPopCountWords` (53.02x) |
| Cryptography | 3 | 269.01x | `DigestPerfKernelsEncodeHex` (775.74x) |
| Data | 3 | 11.53x | `ColumnPerfKernelsHash64` (12.79x) |
| Diagnostics | 3 | 8.55x | `MetricPerfKernelsHash64` (13.28x) |
| Drawing | 3 | 947.94x | `RasterPerfKernelsPrefixSum` (2057.69x) |
| Dynamic | 3 | 30.45x | `VariantPerfKernelsPopCountWords` (55.53x) |
| Emulation | 3 | 13.13x | `DecodePerfKernelsTrailingZeros64` (23.42x) |
| Formats | 3 | 10.39x | `HeaderScanPerfKernelsCountByte` (19.67x) |
| Geometry | 3 | 4.75x | `GeomPerfKernelsSlidingSum` (10.80x) |
| Globalization | 3 | 11.28x | `LocaleTextPerfKernelsHash64` (13.22x) |
| Graphics | 3 | 704.30x | `GpuBufferPerfKernelsPrefixSum` (2045.08x) |
| Gui | 3 | 707.53x | `LayoutPerfKernelsPrefixSum` (2088.98x) |
| Hardware | 3 | 26.26x | `CpuBitsPerfKernelsPopCountWords` (53.80x) |
| IO | 3 | 10.23x | `StreamScanPerfKernelsCountByte` (19.37x) |
| Imaging | 3 | 931.34x | `PixelRowPerfKernelsPrefixSum` (2038.30x) |
| Internal | 3 | 30.75x | `InternalBitsPerfKernelsPopCountWords` (54.87x) |
| Linq | 3 | 14.54x | `QueryPerfKernelsCountByte` (19.18x) |
| MachineLearning | 3 | 5.28x | `TensorPerfKernelsSlidingSum` (10.75x) |
| Mathematics | 3 | 2.12x | `MathKernelPerfKernelsBlockedMatMul4` (2.91x) |
| Media | 3 | 691.30x | `AudioSamplePerfKernelsPrefixSum` (2043.02x) |
| Memory | 3 | 30.40x | `ArenaBitsPerfKernelsPopCountWords` (53.50x) |
| Microsoft | 3 | 7.71x | `Win32TextPerfKernelsCountAsciiClasses` (11.86x) |
| Net | 3 | 11.42x | `PacketScanPerfKernelsCountByte` (19.69x) |
| Network | 3 | 7.89x | `ProtocolPerfKernelsHash64` (13.19x) |
| Numerics | 3 | 681.40x | `MatrixPerfKernelsPrefixSum` (2040.30x) |
| OSLibrary | 3 | 11.27x | `SysInfoPerfKernelsHash64` (13.09x) |
| Reactive | 3 | 14.76x | `EventPerfKernelsCountByte` (20.19x) |
| Reflection | 3 | 30.87x | `MetadataPerfKernelsPopCountWords` (55.61x) |
| Resources | 3 | 11.74x | `ResourceKeyPerfKernelsCountByte` (19.40x) |
| ReverseEngineering | 3 | 270.47x | `BinaryPatternPerfKernelsEncodeHex` (789.61x) |
| Runtime | 3 | 30.33x | `RuntimeBitsPerfKernelsPopCountWords` (55.79x) |
| Scripting | 3 | 12.78x | `BytecodePerfKernelsTrailingZeros64` (22.90x) |
| Security | 3 | 9.14x | `AclScanPerfKernelsHash64` (13.21x) |
| Serialization | 3 | 292.98x | `WirePerfKernelsEncodeHex` (856.08x) |
| ServiceProcess | 3 | 11.87x | `ServicePerfKernelsHash64` (13.13x) |
| SignalProcessing | 3 | 700.51x | `DspPerfKernelsPrefixSum` (2088.02x) |
| Text | 3 | 11.28x | `Utf8PerfKernelsCountByte` (19.53x) |
| Threading | 3 | 29.21x | `SyncBitsPerfKernelsPopCountWords` (53.51x) |
| Time | 3 | 7.63x | `CalendarPerfKernelsHash64` (13.48x) |
| Timers | 3 | 29.55x | `TimerWheelPerfKernelsPopCountWords` (54.22x) |
| Transactions | 3 | 261.56x | `WalPerfKernelsEncodeHex` (752.08x) |
| WebUi | 3 | 282.07x | `MarkupPerfKernelsEncodeHex` (824.78x) |
| Xml | 3 | 9.76x | `MarkupScanPerfKernelsCountByte` (17.96x) |

### 加速比最高与最低的 10 项

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| Gui | `LayoutPerfKernelsPrefixSum` | 6264293.7500 | 2998.7300 | 2088.98x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6416700.0000 | 3073.0960 | 2088.02x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6347606.2500 | 3084.8140 | 2057.69x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 6218806.2500 | 3040.8690 | 2045.08x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6204587.5000 | 3036.9630 | 2043.02x |
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6220575.0000 | 3048.6570 | 2040.43x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6210500.0000 | 3043.9210 | 2040.30x |
| Imaging | `PixelRowPerfKernelsPrefixSum` | 6161981.2500 | 3023.0960 | 2038.30x |
| Serialization | `WirePerfKernelsEncodeHex` | 68502.3440 | 80.0180 | 856.08x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 67267.5780 | 81.5590 | 824.78x |

<details><summary>全部 162 项明细</summary>

| 模块 | 内核 | 基线 (ns) | 优化 (ns) | 加速比 |
|---|---|---:|---:|---:|
| Gui | `LayoutPerfKernelsPrefixSum` | 6264293.7500 | 2998.7300 | 2088.98x |
| SignalProcessing | `DspPerfKernelsPrefixSum` | 6416700.0000 | 3073.0960 | 2088.02x |
| Drawing | `RasterPerfKernelsPrefixSum` | 6347606.2500 | 3084.8140 | 2057.69x |
| Graphics | `GpuBufferPerfKernelsPrefixSum` | 6218806.2500 | 3040.8690 | 2045.08x |
| Media | `AudioSamplePerfKernelsPrefixSum` | 6204587.5000 | 3036.9630 | 2043.02x |
| ComponentModel | `PropertyPerfKernelsPrefixSum` | 6220575.0000 | 3048.6570 | 2040.43x |
| Numerics | `MatrixPerfKernelsPrefixSum` | 6210500.0000 | 3043.9210 | 2040.30x |
| Imaging | `PixelRowPerfKernelsPrefixSum` | 6161981.2500 | 3023.0960 | 2038.30x |
| Serialization | `WirePerfKernelsEncodeHex` | 68502.3440 | 80.0180 | 856.08x |
| WebUi | `MarkupPerfKernelsEncodeHex` | 67267.5780 | 81.5590 | 824.78x |
| Buffers | `BufferPerfKernelsEncodeHex` | 64790.2340 | 80.6920 | 802.93x |
| ReverseEngineering | `BinaryPatternPerfKernelsEncodeHex` | 63719.1410 | 80.6960 | 789.61x |
| Compression | `CodecPerfKernelsEncodeHex` | 64493.7500 | 82.7830 | 779.07x |
| Cryptography | `DigestPerfKernelsEncodeHex` | 64441.0160 | 83.0700 | 775.74x |
| Drawing | `RasterPerfKernelsEncodeHex` | 64674.6090 | 84.2840 | 767.34x |
| Transactions | `WalPerfKernelsEncodeHex` | 60249.2190 | 80.1100 | 752.08x |
| Imaging | `PixelRowPerfKernelsEncodeHex` | 61397.2660 | 82.4860 | 744.33x |
| Runtime | `RuntimeBitsPerfKernelsPopCountWords` | 12071.5820 | 216.3880 | 55.79x |
| Reflection | `MetadataPerfKernelsPopCountWords` | 11954.4920 | 214.9810 | 55.61x |
| Dynamic | `VariantPerfKernelsPopCountWords` | 12182.9100 | 219.3790 | 55.53x |
| Internal | `InternalBitsPerfKernelsPopCountWords` | 11911.1330 | 217.0850 | 54.87x |
| Graphics | `GpuBufferPerfKernelsPopCountWords` | 11990.5270 | 218.6740 | 54.83x |
| Timers | `TimerWheelPerfKernelsPopCountWords` | 11689.6480 | 215.6140 | 54.22x |
| Collections | `BitsetPerfKernelsPopCountWords` | 11838.0860 | 219.6930 | 53.88x |
| Hardware | `CpuBitsPerfKernelsPopCountWords` | 11589.1600 | 215.4100 | 53.80x |
| Threading | `SyncBitsPerfKernelsPopCountWords` | 11666.2110 | 218.0370 | 53.51x |
| Memory | `ArenaBitsPerfKernelsPopCountWords` | 11727.4410 | 219.1930 | 53.50x |
| Core | `BitCorePerfKernelsPopCountWords` | 11731.0550 | 221.2390 | 53.02x |
| Algorithms | `SequencePerfKernelsTrailingZeros64` | 10.5710 | 0.3840 | 27.56x |
| Channels | `ChannelPerfKernelsTrailingZeros64` | 9.9140 | 0.4060 | 24.42x |
| Memory | `ArenaBitsPerfKernelsTrailingZeros64` | 9.4260 | 0.3880 | 24.28x |
| Internal | `InternalBitsPerfKernelsTrailingZeros64` | 9.1760 | 0.3830 | 23.94x |
| Core | `BitCorePerfKernelsTrailingZeros64` | 9.2620 | 0.3880 | 23.89x |
| Collections | `BitsetPerfKernelsTrailingZeros64` | 9.2580 | 0.3940 | 23.48x |
| Emulation | `DecodePerfKernelsTrailingZeros64` | 9.1240 | 0.3900 | 23.42x |
| Dynamic | `VariantPerfKernelsTrailingZeros64` | 9.5250 | 0.4100 | 23.26x |
| Reflection | `MetadataPerfKernelsTrailingZeros64` | 8.9380 | 0.3840 | 23.25x |
| Threading | `SyncBitsPerfKernelsTrailingZeros64` | 9.0150 | 0.3900 | 23.09x |
| Scripting | `BytecodePerfKernelsTrailingZeros64` | 8.8040 | 0.3840 | 22.90x |
| Hardware | `CpuBitsPerfKernelsTrailingZeros64` | 8.7040 | 0.3840 | 22.66x |
| Timers | `TimerWheelPerfKernelsTrailingZeros64` | 8.7760 | 0.3880 | 22.64x |
| Gui | `LayoutPerfKernelsTrailingZeros64` | 9.4340 | 0.4180 | 22.55x |
| Runtime | `RuntimeBitsPerfKernelsTrailingZeros64` | 8.4880 | 0.3970 | 21.39x |
| Reactive | `EventPerfKernelsCountByte` | 1316.6380 | 65.2110 | 20.19x |
| Buffers | `BufferPerfKernelsCountByte` | 1317.6030 | 66.6370 | 19.77x |
| Net | `PacketScanPerfKernelsCountByte` | 1313.2140 | 66.6950 | 19.69x |
| Formats | `HeaderScanPerfKernelsCountByte` | 1283.0930 | 65.2200 | 19.67x |
| Media | `AudioSamplePerfKernelsCountByte` | 1275.9580 | 64.9330 | 19.65x |
| Text | `Utf8PerfKernelsCountByte` | 1277.7650 | 65.4320 | 19.53x |
| ReverseEngineering | `BinaryPatternPerfKernelsCountByte` | 1278.8700 | 65.7880 | 19.44x |
| Resources | `ResourceKeyPerfKernelsCountByte` | 1268.8960 | 65.3980 | 19.40x |
| IO | `StreamScanPerfKernelsCountByte` | 1251.7030 | 64.6120 | 19.37x |
| Bioinformatics | `GenomePerfKernelsCountByte` | 1261.6270 | 65.1730 | 19.36x |
| Transactions | `WalPerfKernelsCountByte` | 1286.3340 | 66.5160 | 19.34x |
| CodeDom | `CodeTextPerfKernelsCountByte` | 1269.2440 | 65.7360 | 19.31x |
| Core | `BitCorePerfKernelsCountByte` | 1286.6150 | 66.9430 | 19.22x |
| Algorithms | `SequencePerfKernelsCountByte` | 1272.1130 | 66.2310 | 19.21x |
| Linq | `QueryPerfKernelsCountByte` | 1276.5810 | 66.5620 | 19.18x |
| Compression | `CodecPerfKernelsCountByte` | 1270.8980 | 66.3950 | 19.14x |
| WebUi | `MarkupPerfKernelsCountByte` | 1257.7450 | 65.7650 | 19.12x |
| Channels | `ChannelPerfKernelsCountByte` | 1274.9210 | 67.5040 | 18.89x |
| Drawing | `RasterPerfKernelsCountByte` | 1281.0000 | 68.1400 | 18.80x |
| Agent | `ToolArgKernelsCountByte` | 1263.4090 | 68.6200 | 18.41x |
| Xml | `MarkupScanPerfKernelsCountByte` | 1302.4290 | 72.5210 | 17.96x |
| Cryptography | `DigestPerfKernelsCountByte` | 1275.6770 | 71.5670 | 17.82x |
| Configuration | `ConfigKeyPerfKernelsHash64` | 6460.4000 | 454.1320 | 14.23x |
| Runtime | `RuntimeBitsPerfKernelsHash64` | 6257.9830 | 453.6130 | 13.80x |
| Reflection | `MetadataPerfKernelsHash64` | 6289.8680 | 457.9210 | 13.74x |
| Emulation | `DecodePerfKernelsHash64` | 6231.2260 | 456.2870 | 13.66x |
| Serialization | `WirePerfKernelsHash64` | 6106.6890 | 450.7690 | 13.55x |
| Agent | `ToolArgKernelsHash64` | 6126.8800 | 453.6000 | 13.51x |
| Channels | `ChannelPerfKernelsHash64` | 6122.2410 | 453.6500 | 13.50x |
| Resources | `ResourceKeyPerfKernelsHash64` | 6149.2920 | 455.3630 | 13.50x |
| Time | `CalendarPerfKernelsHash64` | 6064.0380 | 449.8900 | 13.48x |
| ComponentModel | `PropertyPerfKernelsHash64` | 6118.7500 | 454.6750 | 13.46x |
| Cryptography | `DigestPerfKernelsHash64` | 6259.0580 | 464.8930 | 13.46x |
| Internal | `InternalBitsPerfKernelsHash64` | 6110.8890 | 454.1750 | 13.45x |
| Memory | `ArenaBitsPerfKernelsHash64` | 6063.6230 | 452.0970 | 13.41x |
| Bioinformatics | `GenomePerfKernelsHash64` | 6098.4380 | 456.8950 | 13.35x |
| Diagnostics | `MetricPerfKernelsHash64` | 6036.8900 | 454.5040 | 13.28x |
| Transactions | `WalPerfKernelsHash64` | 6103.1740 | 459.8080 | 13.27x |
| Globalization | `LocaleTextPerfKernelsHash64` | 6081.4210 | 460.1260 | 13.22x |
| Security | `AclScanPerfKernelsHash64` | 6102.7340 | 461.9770 | 13.21x |
| Network | `ProtocolPerfKernelsHash64` | 6053.6380 | 458.8700 | 13.19x |
| Reactive | `EventPerfKernelsHash64` | 6000.3660 | 456.4410 | 13.15x |
| ServiceProcess | `ServicePerfKernelsHash64` | 6068.0660 | 462.0500 | 13.13x |
| OSLibrary | `SysInfoPerfKernelsHash64` | 6082.4710 | 464.6180 | 13.09x |
| Linq | `QueryPerfKernelsHash64` | 6029.6880 | 461.0570 | 13.08x |
| Scripting | `BytecodePerfKernelsHash64` | 6009.4730 | 459.4560 | 13.08x |
| Graphics | `GpuBufferPerfKernelsHash64` | 6038.0370 | 465.0070 | 12.98x |
| Caching | `CacheKeyPerfKernelsHash64` | 6016.0160 | 467.7340 | 12.86x |
| Collections | `BitsetPerfKernelsHash64` | 6068.3590 | 473.9610 | 12.80x |
| Data | `ColumnPerfKernelsHash64` | 6059.8630 | 473.9730 | 12.79x |
| Dynamic | `VariantPerfKernelsHash64` | 6107.0310 | 486.0700 | 12.56x |
| CodeDom | `CodeTextPerfKernelsCountAsciiClasses` | 5245.8500 | 428.2700 | 12.25x |
| Net | `PacketScanPerfKernelsHash64` | 6130.9570 | 500.2870 | 12.25x |
| SignalProcessing | `DspPerfKernelsSlidingSum` | 18468.9450 | 1518.8900 | 12.16x |
| Text | `Utf8PerfKernelsCountAsciiClasses` | 5289.6970 | 439.2970 | 12.04x |
| Security | `AclScanPerfKernelsCountAsciiClasses` | 5233.0080 | 439.1530 | 11.92x |
| Globalization | `LocaleTextPerfKernelsCountAsciiClasses` | 5167.4800 | 433.8360 | 11.91x |
| Microsoft | `Win32TextPerfKernelsCountAsciiClasses` | 5125.7080 | 432.1440 | 11.86x |
| ServiceProcess | `ServicePerfKernelsCountAsciiClasses` | 5143.7260 | 435.4950 | 11.81x |
| Timers | `TimerWheelPerfKernelsSlidingSum` | 17675.0980 | 1500.6470 | 11.78x |
| OSLibrary | `SysInfoPerfKernelsCountAsciiClasses` | 5132.9590 | 435.9220 | 11.77x |
| Buffers | `BufferPerfKernelsHash64` | 6033.2760 | 516.4920 | 11.68x |
| Imaging | `PixelRowPerfKernelsSlidingSum` | 17168.0660 | 1508.5510 | 11.38x |
| Linq | `QueryPerfKernelsSlidingSum` | 17079.5900 | 1502.8810 | 11.36x |
| Media | `AudioSamplePerfKernelsSlidingSum` | 17116.3090 | 1525.4390 | 11.22x |
| Diagnostics | `MetricPerfKernelsSlidingSum` | 16643.8480 | 1502.9850 | 11.07x |
| Gui | `LayoutPerfKernelsSlidingSum` | 16865.6250 | 1526.8550 | 11.05x |
| Threading | `SyncBitsPerfKernelsSlidingSum` | 16699.8050 | 1515.3630 | 11.02x |
| Data | `ColumnPerfKernelsSlidingSum` | 16709.8630 | 1523.7060 | 10.97x |
| Reactive | `EventPerfKernelsSlidingSum` | 16991.8950 | 1555.2610 | 10.93x |
| Caching | `CacheKeyPerfKernelsSlidingSum` | 16622.7540 | 1521.6190 | 10.92x |
| Data | `ColumnPerfKernelsCountAsciiClasses` | 5081.3230 | 468.8900 | 10.84x |
| Geometry | `GeomPerfKernelsSlidingSum` | 16669.3360 | 1542.9570 | 10.80x |
| MachineLearning | `TensorPerfKernelsSlidingSum` | 16699.9020 | 1553.6930 | 10.75x |
| ServiceProcess | `ServicePerfKernelsSlidingSum` | 16719.2380 | 1564.8380 | 10.68x |
| Algorithms | `SequencePerfKernelsSlidingSum` | 16930.2730 | 1606.3050 | 10.54x |
| Compression | `CodecPerfKernelsSlidingSum` | 16747.3630 | 1615.6430 | 10.37x |
| Configuration | `ConfigKeyPerfKernelsParseUInt32` | 33.1370 | 3.5080 | 9.44x |
| ComponentModel | `PropertyPerfKernelsParseUInt32` | 33.5110 | 3.5750 | 9.38x |
| Serialization | `WirePerfKernelsParseUInt32` | 32.3530 | 3.4760 | 9.31x |
| Formats | `HeaderScanPerfKernelsParseUInt32` | 32.1880 | 3.4970 | 9.20x |
| Xml | `MarkupScanPerfKernelsParseUInt32` | 32.6440 | 3.6090 | 9.05x |
| IO | `StreamScanPerfKernelsParseUInt32` | 32.4850 | 3.6050 | 9.01x |
| OSLibrary | `SysInfoPerfKernelsParseUInt32` | 32.2320 | 3.5970 | 8.96x |
| Microsoft | `Win32TextPerfKernelsParseUInt32` | 32.0710 | 3.5850 | 8.95x |
| Globalization | `LocaleTextPerfKernelsParseUInt32` | 32.1400 | 3.6850 | 8.72x |
| Network | `ProtocolPerfKernelsParseUInt32` | 32.0720 | 3.9260 | 8.17x |
| Time | `CalendarPerfKernelsParseUInt32` | 32.1690 | 3.9690 | 8.10x |
| MachineLearning | `TensorPerfKernelsBlockedMatMul4` | 40518.3590 | 13862.4020 | 2.92x |
| Mathematics | `MathKernelPerfKernelsBlockedMatMul4` | 40708.2030 | 13999.1210 | 2.91x |
| Numerics | `MatrixPerfKernelsBlockedMatMul4` | 40967.5780 | 14346.9730 | 2.86x |
| Caching | `CacheKeyPerfKernelsFindFirstInSet` | 514.4780 | 212.7610 | 2.42x |
| ReverseEngineering | `BinaryPatternPerfKernelsFindFirstInSet` | 504.5590 | 213.6640 | 2.36x |
| Agent | `ToolArgKernelsFindFirstInSet` | 502.0390 | 213.2420 | 2.35x |
| Scripting | `BytecodePerfKernelsFindFirstInSet` | 500.4580 | 212.5690 | 2.35x |
| Bioinformatics | `GenomePerfKernelsFindFirstInSet` | 498.6450 | 212.7400 | 2.34x |
| Hardware | `CpuBitsPerfKernelsFindFirstInSet` | 490.9060 | 210.2740 | 2.33x |
| Emulation | `DecodePerfKernelsFindFirstInSet` | 495.4770 | 213.2550 | 2.32x |
| WebUi | `MarkupPerfKernelsFindFirstInSet` | 494.8000 | 213.3150 | 2.32x |
| Formats | `HeaderScanPerfKernelsFindFirstInSet` | 491.6320 | 212.8490 | 2.31x |
| IO | `StreamScanPerfKernelsFindFirstInSet` | 490.2950 | 212.4800 | 2.31x |
| Microsoft | `Win32TextPerfKernelsFindFirstInSet` | 496.4290 | 215.0710 | 2.31x |
| Net | `PacketScanPerfKernelsFindFirstInSet` | 491.9190 | 213.3580 | 2.31x |
| Network | `ProtocolPerfKernelsFindFirstInSet` | 494.5920 | 213.9920 | 2.31x |
| Resources | `ResourceKeyPerfKernelsFindFirstInSet` | 498.6210 | 215.8950 | 2.31x |
| CodeDom | `CodeTextPerfKernelsFindFirstInSet` | 490.1790 | 213.0450 | 2.30x |
| Security | `AclScanPerfKernelsFindFirstInSet` | 493.4630 | 214.9930 | 2.30x |
| Text | `Utf8PerfKernelsFindFirstInSet` | 490.1730 | 216.5740 | 2.26x |
| Xml | `MarkupScanPerfKernelsFindFirstInSet` | 490.2650 | 216.8460 | 2.26x |
| Configuration | `ConfigKeyPerfKernelsFindFirstInSet` | 523.9010 | 236.1710 | 2.22x |
| MachineLearning | `TensorPerfKernelsApproxInvSqrt` | 5.0950 | 2.3490 | 2.17x |
| Mathematics | `MathKernelPerfKernelsApproxInvSqrt` | 5.1150 | 2.3600 | 2.17x |
| Geometry | `GeomPerfKernelsApproxInvSqrt` | 5.0890 | 2.3890 | 2.13x |
| SignalProcessing | `DspPerfKernelsEvaluatePoly` | 3.3180 | 2.4740 | 1.34x |
| Diagnostics | `MetricPerfKernelsEvaluatePoly` | 3.2400 | 2.4640 | 1.31x |
| Geometry | `GeomPerfKernelsEvaluatePoly` | 3.2360 | 2.4730 | 1.31x |
| Time | `CalendarPerfKernelsEvaluatePoly` | 3.2370 | 2.4880 | 1.30x |
| Mathematics | `MathKernelPerfKernelsEvaluatePoly` | 3.2020 | 2.4770 | 1.29x |
| Numerics | `MatrixPerfKernelsEvaluatePoly` | 3.2600 | 3.1050 | 1.05x |

</details>

## 各基准套件原始结果

### 基础设施微基准（切分 / 多候选查找 / 近似搜索 / 自然序 / 整数转文本）（`infrabench.log`）

```text
Split 8 短字段        : 逐字节   78.6 ns | Split   69.2 ns | Bulk   68.5 ns
Split 8 长字段(128)   : 逐字节  640.9 ns | Split   97.0 ns | Bulk  107.9 ns   0.90x
SplitAny 16x64 单分隔 : 逐字节 4104.7 ns -> 新  133.9 ns  30.66x
SplitAny 16x64 双分隔 : 逐字节 4391.3 ns -> 新  247.6 ns  17.74x
Split 64 字段(24B)    : 逐字节  1029.3 ns -> 新   310.1 ns   3.32x
IndexOfAny 2 候选 458B: 逐字符  141.4 ns -> 新   23.9 ns   5.91x
IndexOfAny 4 候选 458B: 逐字符   32.5 ns -> 新   20.0 ns   1.63x
LastIndexOf(';') 458B : 反向     104.2 ns -> 新    7.5 ns  13.83x
LastIndexOfAny 2 候选 : 反向     125.0 ns -> 新   23.4 ns   5.34x
ApproximateSearch 2KB : 逐窗   1667.7 us -> DP   23.0 us  72.40x
NaturalSort    200 项      : 比较器    0.095 ms -> 键    0.038 ms   2.45x
NaturalSort  20000 项      : 比较器   19.509 ms -> 键    6.755 ms   2.89x
ToText(int64)          : snprintf   80.6 ns -> to_chars    8.9 ns   9.04x
ToText(uint32)         : snprintf   58.4 ns -> to_chars    5.8 ns  10.14x
```

### 近似数学基准（Exp / Log / Pow / Exp2，含相对误差上限）（`approxbench.log`）

```text
相对误差上限: Exp旧=1.593e-13 Exp新=2.562e-09 Log=2.308e-10 Pow=7.029e-09
Exp      : 旧泰勒  16.31 ns -> 新 Estrin   4.01 ns   4.07x  (std::exp   4.82 ns)
Log      : 新 atanh    4.08 ns  (std::log   4.87 ns)   1.19x
Pow      : 新 Log*Exp  16.30 ns  (std::pow  17.69 ns)   1.09x
Exp2     : 新缩放     3.88 ns  (std::exp2   3.83 ns)   0.99x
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
Agent	ToolArgKernelsCountByte	1263.409	68.620	18.41x
Agent	ToolArgKernelsFindFirstInSet	502.039	213.242	2.35x
Agent	ToolArgKernelsHash64	6126.880	453.600	13.51x
Algorithms	SequencePerfKernelsSlidingSum	16930.273	1606.305	10.54x
Algorithms	SequencePerfKernelsTrailingZeros64	10.571	0.384	27.56x
Algorithms	SequencePerfKernelsCountByte	1272.113	66.231	19.21x
Bioinformatics	GenomePerfKernelsFindFirstInSet	498.645	212.740	2.34x
Bioinformatics	GenomePerfKernelsHash64	6098.438	456.895	13.35x
Bioinformatics	GenomePerfKernelsCountByte	1261.627	65.173	19.36x
Buffers	BufferPerfKernelsCountByte	1317.603	66.637	19.77x
Buffers	BufferPerfKernelsEncodeHex	64790.234	80.692	802.93x
Buffers	BufferPerfKernelsHash64	6033.276	516.492	11.68x
Caching	CacheKeyPerfKernelsHash64	6016.016	467.734	12.86x
Caching	CacheKeyPerfKernelsSlidingSum	16622.754	1521.619	10.92x
Caching	CacheKeyPerfKernelsFindFirstInSet	514.478	212.761	2.42x
Channels	ChannelPerfKernelsCountByte	1274.921	67.504	18.89x
Channels	ChannelPerfKernelsTrailingZeros64	9.914	0.406	24.42x
Channels	ChannelPerfKernelsHash64	6122.241	453.650	13.50x
CodeDom	CodeTextPerfKernelsCountAsciiClasses	5245.850	428.270	12.25x
CodeDom	CodeTextPerfKernelsFindFirstInSet	490.179	213.045	2.30x
CodeDom	CodeTextPerfKernelsCountByte	1269.244	65.736	19.31x
Collections	BitsetPerfKernelsPopCountWords	11838.086	219.693	53.88x
Collections	BitsetPerfKernelsTrailingZeros64	9.258	0.394	23.48x
Collections	BitsetPerfKernelsHash64	6068.359	473.961	12.80x
ComponentModel	PropertyPerfKernelsParseUInt32	33.511	3.575	9.38x
ComponentModel	PropertyPerfKernelsHash64	6118.750	454.675	13.46x
ComponentModel	PropertyPerfKernelsPrefixSum	6220575.000	3048.657	2040.43x
Compression	CodecPerfKernelsSlidingSum	16747.363	1615.643	10.37x
Compression	CodecPerfKernelsCountByte	1270.898	66.395	19.14x
Compression	CodecPerfKernelsEncodeHex	64493.750	82.783	779.07x
Configuration	ConfigKeyPerfKernelsHash64	6460.400	454.132	14.23x
Configuration	ConfigKeyPerfKernelsParseUInt32	33.137	3.508	9.44x
Configuration	ConfigKeyPerfKernelsFindFirstInSet	523.901	236.171	2.22x
Core	BitCorePerfKernelsTrailingZeros64	9.262	0.388	23.89x
Core	BitCorePerfKernelsPopCountWords	11731.055	221.239	53.02x
Core	BitCorePerfKernelsCountByte	1286.615	66.943	19.22x
Cryptography	DigestPerfKernelsHash64	6259.058	464.893	13.46x
Cryptography	DigestPerfKernelsEncodeHex	64441.016	83.070	775.74x
Cryptography	DigestPerfKernelsCountByte	1275.677	71.567	17.82x
Data	ColumnPerfKernelsSlidingSum	16709.863	1523.706	10.97x
Data	ColumnPerfKernelsCountAsciiClasses	5081.323	468.890	10.84x
Data	ColumnPerfKernelsHash64	6059.863	473.973	12.79x
Diagnostics	MetricPerfKernelsSlidingSum	16643.848	1502.985	11.07x
Diagnostics	MetricPerfKernelsEvaluatePoly	3.240	2.464	1.31x
Diagnostics	MetricPerfKernelsHash64	6036.890	454.504	13.28x
Drawing	RasterPerfKernelsPrefixSum	6347606.250	3084.814	2057.69x
Drawing	RasterPerfKernelsEncodeHex	64674.609	84.284	767.34x
Drawing	RasterPerfKernelsCountByte	1281.000	68.140	18.80x
Dynamic	VariantPerfKernelsTrailingZeros64	9.525	0.410	23.26x
Dynamic	VariantPerfKernelsHash64	6107.031	486.070	12.56x
Dynamic	VariantPerfKernelsPopCountWords	12182.910	219.379	55.53x
Emulation	DecodePerfKernelsFindFirstInSet	495.477	213.255	2.32x
Emulation	DecodePerfKernelsHash64	6231.226	456.287	13.66x
Emulation	DecodePerfKernelsTrailingZeros64	9.124	0.390	23.42x
Formats	HeaderScanPerfKernelsParseUInt32	32.188	3.497	9.20x
Formats	HeaderScanPerfKernelsFindFirstInSet	491.632	212.849	2.31x
Formats	HeaderScanPerfKernelsCountByte	1283.093	65.220	19.67x
Geometry	GeomPerfKernelsApproxInvSqrt	5.089	2.389	2.13x
Geometry	GeomPerfKernelsEvaluatePoly	3.236	2.473	1.31x
Geometry	GeomPerfKernelsSlidingSum	16669.336	1542.957	10.80x
Globalization	LocaleTextPerfKernelsCountAsciiClasses	5167.480	433.836	11.91x
Globalization	LocaleTextPerfKernelsParseUInt32	32.140	3.685	8.72x
Globalization	LocaleTextPerfKernelsHash64	6081.421	460.126	13.22x
Graphics	GpuBufferPerfKernelsPrefixSum	6218806.250	3040.869	2045.08x
Graphics	GpuBufferPerfKernelsPopCountWords	11990.527	218.674	54.83x
Graphics	GpuBufferPerfKernelsHash64	6038.037	465.007	12.98x
Gui	LayoutPerfKernelsSlidingSum	16865.625	1526.855	11.05x
Gui	LayoutPerfKernelsPrefixSum	6264293.750	2998.730	2088.98x
... (94 行，详见 moduleperfbench.log)
```

### 脚本 VM 多场景基准（JavaScript / Lua / Python）（`scriptbench.log`）

```text
case                              best  bytecode
loop accumulate 100k          11.20 ms  instr=15   result=4.99995e+09
while accumulate 100k         23.54 ms  instr=20   result=4.99995e+09
fib(20) recursion              4.60 ms  instr=23   result=6765
object field 100k             20.62 ms  instr=19   result=100000
array index 100k              36.27 ms  instr=25   result=25000
string concat 10k             22.90 ms  instr=16   result=10000
nested loop 300x300           12.02 ms  instr=23   result=2.01152e+09
closure counter 100k          34.32 ms  instr=29   result=100000
switch dispatch 100k          29.22 ms  instr=33   result=250000
lua loop 100k                  8.85 ms  instr=12   result=5.00005e+09
lua closure 100k              28.96 ms  instr=31   result=100000
for-of 100k elements          20.81 ms  instr=29   result=250000
switch 12 cases 100k          27.61 ms  instr=73   result=649984
python for-loop 100k          34.26 ms  instr=26   result=4.99995e+09
python while 100k             19.29 ms  instr=20   result=4.99995e+09
python fib(18) recursion       1.73 ms  instr=26   result=2584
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
  List::PushBack (5M int)                11.71 ms       427.07 Mops/s
  Dictionary insert (1M)                 40.36 ms        24.78 Mops/s
  Dictionary lookup (1M)                 21.81 ms        45.85 Mops/s
  SortedDictionary (红黑树) insert (200K)     31.53 ms         6.34 Mops/s
  Sort 快排 (1M int)                   72.70 ms        13.76 M/s
  PoolAllocator 65536 次分配+释放      0.11 ms       572.87 Mops/s
  BigInt 乘法 (2600×2500 位) ×200     37.55 ms         0.01 Mops/s
  BigInt 除法 (5000 / 2500 位) ×200     60.61 ms         0.00 Mops/s
  2000! 连乘 + 十进制输出          1.57 ms         5.74 kdigits
  SHA-256 (8 MiB)                         6.00 ms      1334.25 MB/s
  AES-128-CBC 加密 (8 MiB)              8.18 ms       978.10 MB/s
  AES-128-CBC 解密 (8 MiB)             10.84 ms       738.05 MB/s
  JSON 解析 (1000 对象 ×200)       115.26 ms        61.05 MB/s
  JSON 写出 (1000 对象 ×200)        82.22 ms        85.58 MB/s
  Regex Matches (6 组) ×20K           194.58 ms       102.79 Kops/s
  Regex IsMatch 邮箱 ×50K            257.04 ms       194.52 Kops/s
  Logger 过滤掉 20K 条                0.63 ms        31.53 Mops/s
  ConcurrentQueue 生产+消费 (200K)     12.31 ms        16.25 Mops/s
  ThreadPool 空任务调度 (20K)       26.37 ms       758.50 Kops/s
  ParallelFor 1M×64 sqrt                25.14 ms   串行   339.21 ms
  ParallelFor 1M×64 sqrt 加速比      25.14 ms        13.49 x
============================================================
```

### 高频路径扫描（含 std 基线）（`hotbench.log`）

```text
ASL 高频路径扫描（越小越好；vs std > 1.20x 表示需要关注）
== 哈希容器 ==
Dictionary<String,int> insert 200k           20.91 ms     104.6 ns/op  vs std  0.30x
Dictionary<String,int> lookup 200k           21.16 ms     105.8 ns/op  vs std  0.75x  视图键，零分配
Dictionary<int,int> insert 200k               8.12 ms      40.6 ns/op  vs std  0.39x
Dictionary<int,int> lookup 200k               1.34 ms       6.7 ns/op  vs std  0.54x
== 字符串 ==
String(const char*) 200k                      3.48 ms      17.4 ns/op  vs std  0.27x
String concat 200k                           11.87 ms      59.3 ns/op  vs std  0.98x
Substring(4,8) 200k                           2.40 ms      12.0 ns/op  vs std  0.95x
String operator== 200k                        0.55 ms       2.7 ns/op  vs std  0.60x
String hash 200k                              0.80 ms       4.0 ns/op  vs std  0.29x
IndexOf(char) 缓存内 320k                  1.17 ms       3.7 ns/op  vs std  1.06x
ToUpper 1MB                                   0.43 ms       0.0 ns/op  vs std  0.18x
Split(',') 64 fields x 50k                   15.55 ms    311.01 ns/op  vs std   n/a   每次 64 个片段
StringBuilder 1000 appends x200               1.16 ms    5797.0 ns/op  vs std  0.87x
== 数字 <-> 文本 ==
Convert::ToString(Int64) 200k                 5.16 ms      25.8 ns/op  vs std  0.45x  基线 std::to_string
Convert::ToString(double) 200k               14.12 ms      70.6 ns/op  vs std  1.06x  %.15g 口径，含 String 分配
Convert::ToString(double,F3) 200k            10.37 ms      51.9 ns/op  vs std  1.04x
Convert::ToString(UInt64) 200k                4.81 ms      24.0 ns/op  vs std  0.41x  基线 std::to_string
Convert::ToInt64 200k                         4.47 ms      22.3 ns/op  vs std  1.01x
Convert::ToDouble 200k                       13.97 ms      69.8 ns/op  vs std  1.05x
== 编码转换 ==
UTF8 -> UTF16 纯 ASCII                       1.16 ms      0.00 ns/op  vs std   n/a   1065 MB/s 不含分配
UTF8 -> UTF16 中英混合                    2.46 ms      0.00 ns/op  vs std   n/a   581 MB/s 不含分配
UTF16 -> UTF32 中英混合                   1.64 ms      0.00 ns/op  vs std   n/a   874 MB/s 不含分配
UTF16 -> UTF8 中英混合                    1.65 ms      0.00 ns/op  vs std   n/a   866 MB/s 不含分配
== 复合格式化 ==
String::Format 3 args 100k                   19.27 ms     192.7 ns/op  vs std  0.62x
```

### WebUi 标记生成/转义/路由/模板 A/B 基准（`webuibench.log`）

```text
module	method	baseline_ns	opt_ns	speedup
WebUi	EscapeNoSpecial2K	3756.934	198.311	18.94x
WebUi	EscapeMixed2K	4617.480	3058.032	1.51x
WebUi	EscapeShort	77.846	14.628	5.32x
WebUi	Attributes2	245.264	128.818	1.90x
WebUi	Table10x20	29927.734	7886.230	3.79x
WebUi	Form20Controls	8988.770	5053.320	1.78x
WebUi	Template3Vars	171.356	255.550	0.67x
WebUi	RouteLookup500	1721.191	338.330	5.09x
WebUi	QueryValue64Fields	3658.887	862.750	4.24x
WebUi	JsonEscape1K	2239.722	994.995	2.25x
```
