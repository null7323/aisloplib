# 变更摘要

本页按时间与主题汇总近期功能、修复与验证结果；完整历史只保留在本地工作记录中。

## 2027-01-03（基础库批次 13：String 侧 Resize 收尾 + Formats 写入器去临时串，plist 快 1.24 倍）

### 一、String 侧「先扩容再整段覆盖」收尾（批次 12 的延续）

- `StringBuilder::Insert` 的慢路径改成 `ResizeUninitialized`：新增区间紧接着会被 memmove（尾段
  右移）+ memcpy（插入段）完整覆盖，先填零纯属浪费（模板拼接/日志装配是热路径）。
- `Encoding` 再收 6 处：UTF-16BE / UTF-32BE / ASCII 编码缓冲、`GetBytes` 的两条定宽分支、
  以及 UTF-8 数组反向编码缓冲。
- 正则 `TryMatchAt`（**每次尝试匹配都会执行**）的 `captures` 与 `loopPositions` 改成
  `ResizeUninitialized`（随后立刻用 `InvalidIndex` 全量写值）。
- `Protobuf` 的负载缓冲 2 处、`CodeDom` 的文本缓冲 1 处、正则编译期缓冲 1 处。

实测：`GetString(Utf16Be)` 1MB 1.752 → 1.430 ms（**1.23x**）、`Utf32Be` 0.431 → 0.376 ms（1.15x）、
ASCII 1.03x；正则匹配路径与改动前持平（差异在噪声内，属于「只省一次填充」的量级）。

### 二、Formats 写入器：干掉「为一个常量造一个临时 String」

Formats 是全库审计命中最多（4,837 条）的模块，最大的浪费形态是
**`output.Append(String("<key>"))`**——为追加一个常量而构造临时 `String`（strlen、可能的堆分配、
引用计数与析构），而 `Append(const CharT*)` 对字面量的 `strlen` 能被编译器直接折叠掉。

- **脚本化精确替换 343 处**（正则只匹配「参数就是纯字符串字面量」的形态，转义序列原样保留；
  `Append(String(buffer))` 这类运行期字符串不动），覆盖 50 个格式头：
  Vcd 21、SitemapXml 15、Pls 13、TmxMap 13、Xspf 12、SystemdUnit 10、PropertyList 23 …
- **`PropertyList::WriteXmlValue` 手工重写**：
  - 缩进不再每次造临时 `String indent`（深度超过 SSO 容量时还要分配），改为
    `AppendIndent` 直接往目标缓冲推 `'\t'`；
  - 整数/浮点从 `std::snprintf` + `String(buffer)` 改成 `std::to_chars`（省掉格式串解析与通用
    printf 内核），浮点仍是 17 位一般格式保证往返无损，`nan/inf/指数` 判定合并成一次扫描。
- **实测（3 万节点、数组+字典混排的 plist，A/B 同进程对拍）**：`WriteXml`
  1.197 ms → 0.964 ms（**1.24x**）；`WriteBinary` 持平（1.63/1.67 ms，噪声内）。

**验证**：`ASL/Formats/Formats.h` 全头语法检查通过；定向「Text/Serialization/CodeDom/IO/
Globalization」与全量测试见提交记录（Formats 各格式都有往返测试，Output 逐字节不变的回归由它们守住）。

## 2027-01-03（基础库批次 12：新增「未初始化扩容」并批量接入，编码转换与读文件快 1.3~3 倍）

一条贯穿全库的浪费：**大量路径先用 `Resize(n)` 开好空间，紧接着把整段覆盖写**。
`List::Resize` 对算术类型会零初始化、`String::Resize` 会整段填充，于是每次都要先写一遍
再被覆盖一遍。批量文本/字节缓冲越大，这一遍越贵。

- **新增 `List<T>::ResizeUninitialized(count)`**：只扩容并改元素个数，不初始化（`static_assert`
  限定平凡可拷贝类型，并在注释里写清「返回后该区间是未初始化垃圾，调用方必须先写满」的契约，
  同时说明为什么缩小是安全的——平凡析构无需逐个销毁）。
- **新增 `String::ResizeUninitialized(newLength)`**：同上，仍会落好结尾空字符保证 `CStr()` 安全。
- **接入点（全部是「先按上界扩容、再整段覆盖」的路径）**：编码转换 4 处（UTF-8 ↔ UTF-16 / UTF-32）；
  文本映射 4 处（`AsciiLowerTable`、`HexEncodeTable`、`DecimalPairTable`、`AsciiTransform`）；
  IO 读路径 7 处（`File::ReadAllBytes`、`BinaryReader::ReadBytes`/`ReadString`、
  `BufferedStream::FillReadBuffer`、`TextReader` 分块填充、`MemoryStream` 两个构造函数）；
  反序列化/压缩 4 处（`Utf8JsonReader` 密集转义缓冲、`Utf8JsonWriter` Base64 缓冲、`Json` 字符串缓冲、
  `Lzf` 解压输出）；网络 2 处（`Udp::ReceiveFrom`、`DnsClient`）。
- **`MemoryStream::Write`** 改成「末尾追加 → 未初始化扩容；越过末尾写 → 保留清零」，
  保证 .NET 的「定位到末尾之后写、中间补 0」语义不变。
- **实测（同机、A/B 同进程对拍、11 轮最小值）**：1MB ASCII 的 UTF-16 → UTF-8
  0.722 → 0.238 ms（**3.0x**）；UTF-8 → UTF-16 0.641 → 0.570 ms（1.13x）；
  `File::ReadAllBytes` 64MB 23.88 → 18.67 ms（**1.28x**，2.81 → 3.59 GB/s）；
  `AsciiTransform::ToUpper` 1MB 0.035 → 0.025 ms（1.40x）；
  隔离测量「零填充 + 加宽」vs「仅加宽」：1MB 1.58x、256KB 1.87x、4MB 1.67x（10.5 → 17.6 GB/s）。
- **一个反直觉结论（省掉重复劳动）**：`MemoryOperations::FillRange` 对 2/4/8 字节 POD 本来就是
  编译器自动向量化的逐元素赋值，手写 AVX2 广播内核实测**更慢**（16~1K 元素 0.51~0.94x，
  只有 ≥64K 才 1.03~1.13x），因此没有引入。
- **验证**：定向「IO/Serialization/Text/Globalization/Network/Compression/Json」1,698 checks
  （含 6 项既有临时目录环境差异）；全量与文档门禁见提交记录。

## 2027-01-02（主库三类定向优化：Graphics 帧性能 + 网络 HttpHeaders 单缓冲 + 字符串热路径）

### 一、Graphics 帧性能（新基准 `bench/ASL_GraphicsFrameBenchmark.cpp`，ms/帧 与等效 FPS）

* `Dithering::ApplyPalette` 720p：Floyd–Steinberg **464 → 18~21 ms/帧**（约 23x，46~55 FPS）；
  Bayer8 **465 → 9.7 ms/帧**（约 48x，103 FPS）；最近色 510 → 4.9 ms/帧（约 100x）。
  手段：调色板拆 SoA + 5-5-5 颜色缓存（命中才免 256 色扫描）+ 误差扩散由整幅图
  `width*height*3` 浮点缓冲（1080p 约 25MB）改为 3 行滚动缓冲 + Bayer 8×8 阈值预计算 +
  最近邻去 early-break 便于自动向量化。
* `MedianCut::Quantize` 720p→256 色：**85 → 15.2 ms/帧**（5.6x，65 FPS）；320×180→64：
  25 → 3.5 ms/帧（7x）。手段：两遍 16 位 LSD 基数排序替代 2M 元素 `std::sort`、
  中位切分每刀用 256 桶稳定计数排序替代比较排序、`LargestChannel` 单次扫描三通道、
  `MapPixels` SoA/Int32 距离/直接写索引。
* `Bitmap::RotateFlip` 1080p 180°：**7.7~9.0 → 3.25 ms/帧**（2.8x）。去除整幅 Clone
  （省 8MB 拷贝）、按类型特化循环去掉逐像素 switch、翻转/镜像走整行 memcpy 与反向拷贝。
* 修复真实缺陷：`Graphics/Bvh.h` 局部变量 `near/far` 会被 Windows SDK 宏展开，
  先包含 Drawing 相关头再包含 `FrustumBatch.h` 时编译失败；更名为 nearDistance/farDistance。

### 二、网络延迟场景内存占用（`HttpHeaders` 单缓冲）

* `HttpHeaders` 由 `List<pair<String,String>>`（每头 80 字节 + 2 个堆 String）改为
  「连续字符块 + 16 字节槽位表」：16 个常见 HTTP 头实测 **696B vs 1440B（0.48x）**，
  整集合一次分配。`Entries()` 保持原返回类型（惰性生成兼容），新增视图 API
  `AddView/SetView/TryGetView/ContainsView/ForEach` 实现零临时字符串遍历与查找。
* `HttpClient` 响应头解析改为 `SubView` + `TrimAsciiView` 直入 `AddView`（每头少 2 次
  临时 String）；请求头写出与 `WebClient` 默认头复制改走 `ForEach`/`SetView`。
* `bench/ASL_NetMemoryBenchmark.cpp` 扩到 8 项（新加入 HttpHeaders 16 头内存对比）。

### 三、计算密集常用 API

* `String::Trim/TrimStart/TrimEnd` 首尾无空白快路径直接拷贝自身：27 字节 Trim
  **24.55 → 14.57 ns**（1.68x）。
* `BasicString::Append(ViewType / const CharT* / const BasicString&)` 与
  `BasicStringBuilder::Append` 强制内联并跳过中间转发层：StringBuilder 14B 追加
  **9.13 → 6.26 ns/次**（1.46x，对 std::string 差距由 1.92x 收窄到 1.32x）。
* 复核：`Dictionary<String,int>` 200k 查找 98.6ns vs `std::unordered_map` 155.9ns
  （0.63x 已优，既有 7/8 负载策略正确；Reserve 2 倍容量反而退化到 172ns）。
* 既有 SSE2 4-float 抖动布局实测比 3-float AoS 慢（搬运量 +1/3），未采用。

## 2027-01-02（Bridge 第四轮小范围扩充：10 批 80 类型）

* 新增 `Bridge/Batches/B0241_B0250.h`（B0241..B0250，每批 8 类型，合计 80 类型），
  8 个全新运行时治理原型：`CallTracer`（调用耗时统计）、`HandleArena`（批量不透明句柄）、
  `JsonPathWriter`（点分路径 JSON 构建）、`CapabilityToken`（能力令牌签发/校验/撤销）、
  `ArgCoercer`（宽松强转与溢出防护）、`ResultEnvelope`（统一结果封套）、
  `RuntimeMetrics`（零分配计数）、`BindingManifest`（稳定清单与 FNV-1a 指纹）。
* 与前 16 个原型完全独立，零 `ASL/Scripting` 依赖、不直接抛异常；
  生成器 `Bridge/Tools/gen_round4.py` 与原型库 `expansion_archetypes_bridge4.py`。
* 独立测试 `Bridge/Tests` 250 批、5554 checks、0 失败；四项文档门禁全过。

## 2027-01-02（网络库性能与内存优化 + 全库 ThrowHelper 收敛 + 内容扩充）

### 一、全库裸 throw 收敛到 ThrowHelper（noinline 冷路径）

* 新增零依赖核心头 `ASL/Runtime/ThrowHelper.h`（泛型 `Throw<T>`，不反向包含
  String.h，容器层可安全包含）；Exceptions.h 中完整类改名 `ThrowHelpers` 并继承核心，
  专用抛出方法（ThrowInvalidOperation 等）全部保留，668 处既有调用点同步迁移。
* 全库（ASL + Extension + Bridge + tests）替换约 **354 处裸 `throw`** 为
  `Runtime::ThrowHelper::Throw<Ex>(...)`；剩余的裸 throw 仅存在于
  ThrowHelper 自身实现、异常类定义文件与 Bridge 绑定生成器的字符串模板中。
* 顺带修复既有问题：`Bridge/Core/BridgeDynamicLibrary.h` 的 Win32 声明与
  Windows SDK 冲突（Bridge.h 与 Extension.h 同翻译单元包含时编译失败）——
  声明改为与 SDK 完全同签名（HMODULE = HINSTANCE__*、FARPROC）并以
  `_APISETLIBLOADER_` 守卫，两种包含顺序均验证零错误。

### 二、网络库内存占用优化（等价功能、以分配与搬运字节计）

* `HttpClient`：响应正文组装改 `std::move`（256KB 响应少一次全量拷贝，4.50x）；
  Content-Length 已知时一次 `Reserve`（1.24x）；流式路径复用块缓冲（2.16x）；
  keep-alive 残留交还改批量 `PushRange`（8KB 残留 32.78x）；
  头解析改零分配 `ParseContentLength`（3.49x，去掉为 strtoull 临时构造的 std::string）。
* `WebClient`：`DownloadString` 改内容视图直转（2.75x，搬运字节减半）；
  `TextToBytes` 改整段 memcpy。
* `DnsCache`：新增移动版 `Put` 与零拷贝 `TryGetRef`（3.39x）。
* 新增 `bench/ASL_NetMemoryBenchmark.cpp`（7 项，ns/op + bytes/op 双指标）。

### 三、网络库内容扩充（10 个新模块）

* `Net/Resilience/`：`CircuitBreaker`、`RetryPolicy`、`RequestThrottle`、
  `HealthMonitor`、`EndpointSelector`、`ConnectionPool<T>`（与既有轻量策略类互补的
  运行时组件）；
* `Net/Tracing/`：`TracingContext`（W3C traceparent）、`CorrelationId`（X-Request-Id）；
* 顶层：`GrpcFrame`（长度前缀帧 + 17 状态码）、`SseEventParser`（与 SseWriter 对称的
  增量解析器）。
* 全部纳入 `Net.h` 与 `ASL.h` 聚合；新增 `TestNetResilience` /
  `TestNetTracingProtocols` 两组测试。

## 2027-01-02（Bridge / Extension 第三轮扩充 + 核心深度优化）

### 一、第三轮扩充（全新原型族，独立命名空间与测试）

* Bridge `B0201..B0240`：40 批 × 8 类型 = 320 个桥接治理类型（8 个全新原型：
  `AbiTypeMap`、`JsonFrameCodec`、`CallbackProxy`、`LifetimeGuard`、
  `VersionNegotiator`、`StructLayout`、`ErrorCatalog`、`MarshalBudget`），
  合并为 4 个分组头，零 `ASL/Scripting` 依赖。
* Extension `B0301..B0340`：40 批 × 20 类型 = 800 个工程结构类型（20 个全新原型：
  `BloomFilterLite`、`CountMinSketch`、`CuckooFilter`、`ConsistentHashRing`、
  `FenwickTree`、`SegmentTree`、`SparseTable`、`TriePrefix`、`RadixSortLite`、
  `BoundedHeap`、`IntervalMerger`、`BitMatrix`、`RingBuffer`、`WatermarkTracker`、
  `HeavyHitters`、`HyperLogLogLite`、`LruCacheLite`、`BatchedCommit`、
  `SkipListLite`、`TimeWheel`），合并为 4 个分组头，不重复主库与前两轮内容。
* 生成器 `Bridge/Tools/gen_round3.py` 与原型库 `expansion_archetypes_{bridge3,extension3}.py`
  使用文本模板替换（规避 f-string 花括号转义）；`MANIFEST.md` 与测试目录同步更新。

### 二、Bridge 核心深度优化（全部改为等价朴素基线对照）

* `BridgeValue`：对象键增加平行 32 位 FNV-1a 哈希索引（`Set`/`FindView` 先整数筛选），
  `FromJson(Object)` 改 `reserve` + 直接 `emplace_back` 消除 O(n²)，
  `AppendJsonQuoted` 直写字符指针，`WriteJsonTo` 消除逐元素首项分支，
  `DecodeBase64` 一次预留 + 直写槽位，`Object()` 修正为真实 Object 类型；
  `EncodeBase64` 实测块写更慢，保留逐字符内联路径。
* `BridgeRegistry`：函数名平行 64 位哈希索引，`Register`/`Unregister`/`FindEntry` 同步维护。
* `BridgeHandleTable`：空闲槽改为槽位内链式指针（去掉第二个 vector），
  平凡类型释放跳过对象重写。
* 基准 `Bridge/Benchmarks/BridgeBench.cpp` 重写为 11 项等价朴素基线：
  `Validate` 1.62x、`ToJsonText` 15.65x、`Base64 decode` 7.21x、`FindPath` 12.78x、
  `Equals` 23.74x、`Registry 128-name lookup` 4.19x、
  `HandleTable 1024-slot random get` 113.74x，全部 ≥ 1.00x。

### 三、Extension 新原型优化与真实 bug 修复

* 基准中暴露并修复 `LruCacheLite` 空闲节点栈弹出方向错误（`freeCount_++` 越界）
  与 `SkipListLite` 插入后继指针错误；`StructLayout` 增加重叠字段拒绝，
  `MarshalBudget` 补齐剩余预算初始化。
* `LruCacheLite` 增加开放寻址哈希索引，单次运行耗时 140.7 → 58.6 ns/op；
  小容量（≤40）下线性 vector LRU 因缓存局部性仍更快，如实保留 0.43x。
* `Extension/Benchmarks/ExtBench.cpp` 扩展至 14 项并修正 `PercentileTracker` 公平基线：
  `DedupWindow` 25.44x、`BloomFilterLite` 19.88x、`TopK` 3.63x、
  `SlidingMax` 2.61x、`FenwickTree` 1.67x、`BitPacker` 1.28x、`RadixSortLite` 1.01x。

### 四、验证与文档门禁

* `Bridge/Tests` 240 批、5204 checks、0 失败（含真实 CPython 3.13 / Lua 5.4 双向互操作）；
* `Extension/Tests` 340 批、12940 checks、0 失败；两套测试与主库完全隔离；
* 四项文档门禁全过：`XmlDoc.py check`（147237 块，0 无效）、
  `XmlDocQuality.py check --max 0`（0 占位）、`ApiDocGen.py --check --max-undocumented=0`
  （2495 头 / 110426 符号 100%）、`SymbolDocSite.py --check`（新增 10241 个符号页，缺失 0）。

## 2027-01-02（基础库批次 11：查清大块拷贝为何更快 + str/wcs 家族向量化，快 2~4.7 倍）

### 一、大块 memcpy 为什么更快（结论 + 证据）

先给结论：**CRT 在大块上快，不是因为它比我们更会写循环，而是因为它按尺寸切换了「手段」**。
同机（i9-14900HX）实测，五个实现逐字节对拍（纳秒，越低越好，192MB 池扫掠、9 轮取最小值）：

| 尺寸 | memcpy | rep movsb | AVX2 循环 | AVX2 非临时 |
|---|---|---|---|---|
| 4KB | 143.9 | 146.6 | 129.2 | — |
| 64KB | 1013.2 | **1018.6** | 1104.6 | 1521.4 |
| 256KB | 4067.4 | **4069.6** | 4195.2 | 6178.0 |
| 1MB | 18940 | **19011** | 22006 | 23340 |
| 2MB | **49984** | 75089 | 74728 | — |
| 4MB | 125466 | 164700 | 161351 | **118039** |
| 64MB | **3753008** | 5642617 | 5859183 | 3957391 |

- **4KB~1MB：CRT 走的是 `rep movsb`（ERMSB 快速字符串引擎）。** 我们自己写的
  `rep movsb` 在这个区间与 CRT 逐尺寸重合（差 0~1%），而 AVX2 循环落后 3~16%。
  快速字符串引擎一次指令完成、无循环开销、按页流式推进，且不占 L1 的读写端口。
- **≥2MB：CRT 切到 AVX2 非临时存储（`vmovntdq`）。** 证据是 2MB 处 CRT 突然比
  `rep movsb` 与 AVX2 普通存储快 1.5 倍，而这个差距正好等于「去掉目标端
  read-for-ownership」省下的三分之一内存流量；我们的非临时存储实现在 4MB 反超 CRT
  4%、在 64MB 与 CRT 相差 5% 以内。
- **为什么非临时存储只在巨大尺寸才划算**：普通存储写入未驻留的缓存行要先把它读进来
  （RFO），一行的实际流量变成「读源 + 读目标 + 写目标」。非临时存储直接写内存，省掉
  「读目标」，但代价是目标不再驻留缓存——小于 L3 时后续读会全部落空，所以 1MB 处
  我们自己的非临时版本反而只有 CRT 的 0.73 倍。
- **我们能不能超过它**：不能稳定超过。要追上就得做同样的事（快速字符串 + 非临时存储），
  实测最优也只有 0.94~1.04 倍，而且非临时存储对「写完马上读」的调用方是灾难。
  **因此大块继续交给 CRT，这不是保守，而是实测结论**（本批次没有改动这条路径）。

### 二、str / wcs 家族：CRT 仍是 8 字节标量，向量化后快 2~4.7 倍

UCRT 的 x64 实现就在本机源码里（`Windows Kits\10\Source\…\ucrt\string\amd64\strlen.asm`）：
**先按 8 字节对齐，然后用 `0x7efefefe…` 的「has zero byte」技巧一次看 8 字节，尾部逐字节**；
`strcmp.asm` 同理，还多一个跨页保护判断。也就是说它从来没有用过 SSE/AVX。

- **新增 `Memory::Detail::StringLength<CharT>`**：AVX2 32 字节步进（`vpcmpeqb/w/d` +
  `vpmovmskb` + `tzcnt`），1/2/4 字节字符（`char` / `char16_t` / `wchar_t` / `char32_t`）
  共用同一内核；越界安全用 glibc 手法——先把指针向下对齐到 32 字节，用对齐加载把首块
  多出来的字节按掩码丢掉，因此永远不会跨页读到未映射内存。
- **新增 `StringCompare<CharT>`（等价 strcmp/wcscmp）** 与 `FirstDifferentByte` +
  `CompareCharacters<CharT>`（等价 strncmp/wcsncmp/memcmp 的有界版本）。后者按「字节」定位
  第一个差异（首字节差异必然落在首个不同字符内部，与字节序无关），再换算成字符下标比较
  字符值，因此三种字符宽度共用同一套块内核；阶梯与 CRT 同构，只是块宽从 8 字节放大到
  32 字节：≥32 走 32 字节块循环 + 一块尾部重叠，16~31 / 8~15 / 4~7 / 2~3 各用头尾两块覆盖，
  所有读取都落在 [0, bytes) 内。
- **接入点**：`CharTraits<CharT>::Length`（含 `CharTraits<char>` 特化）、
  `CharTraits<CharT>::Compare` 的 1/2/4 字节全部三条分支（原来 1 字节走 CRT `memcmp`、
  2/4 字节是自己写的标量循环）、`Convert` 的 15 处 `strlen`、`Path` 的 5 处、
  `IPAddress` 的 2 处。
- **实测（64 个不同起点轮转，避免常量折叠与完美预测，9 轮取最小值）**：
  - `StringLength(char)` 对比 `strlen`：2 字节 1.31x、8 字节 1.84x、32 字节 2.09x、
    128 字节 **3.28x**、256 字节 **4.25x**、1KB 4.05x、16KB 2.21x、256KB 2.26x；
  - `StringLength(wchar_t)` 对比 `wcslen`：8 字符 2.50x、16 字符 3.30x、128 字符 1.90x、
    1K 字符 1.09x；
  - `StringCompare(char)` 对比 `strcmp`：8 字节 1.81x、64 字节 2.20x、1KB 2.11x、256KB 1.48x；
  - `CompareCharacters(char)` 对比 `memcmp`：16 字节 2.36x、24 字节 1.96x、48 字节 1.69x、
    64 字节 1.85x、128 字节 1.64x、256 字节 1.52x、1KB 1.05x、4KB 1.32x（全区间不再落后）；
  - `CompareCharacters(wchar_t)` 对比 `wmemcmp`：16~32 字符 1.5x、128 字符 **2.5x**、1K 字符 2.17x。
- **正确性**：长度 0~400 × 16 种错位起点、`char`/`char16`/`char32`/`wchar_t` 四种字符宽度、
  有界比较按「差异位置 × 方向」全矩阵（0~64 字节 × 每个位置 × 两侧）逐项核对，全部一致
  （`bad=0`）。过程中修掉一个真实 bug：标量阶梯用位下标当字节下标，导致 2~15 字节且差异
  出现在第 2 个字节之后时定位错误（已被上面的矩阵用例守住）。
- **一个测量陷阱（已写进注释）**：用「常量 1 字节追加」做 A/B 会得到 4 倍差异的假结论——
  clang 会把该循环识别成 memset 惯用法，头文件体积变化会让它时灵时不灵。
  换成「内容随迭代变化」后再测，追加/增长/C 串构造三项与改动前完全持平或更快
  （预留容量 1.00x、几何增长 1.28x、C 串构造 1.02x）。

**验证**：定向「String/Memory/Convert/Path/Globalization/Xml/Net/Dictionary」10,223 checks 全过；
全量 `build.sh test` 与门禁见下一条提交记录。

## 2027-01-02（基础库批次 10：容器与字符串扩容走 realloc 原地扩展，几何增长快 2~20 倍）

批次的出发点是最朴素的一条：**容器扩容时把已有元素整段搬一遍是纯粹的浪费**。
只要分配器底层就是 `malloc`，`realloc` 就能尝试原地扩展，省掉搬移与一次分配/释放。

- **`Memory::AlignedMemory::Reallocate` + `FreeAllocator::Reallocate`**：`max_align_t` 以内的
  对齐走 `std::realloc`，over-aligned 类型返回 `nullptr`（它们走 `operator new(align_val_t)`，
  与 `realloc` 不兼容），容器据此自动退回搬移路径。
- **`AllocatorTraits::IsReallocatable`**：用 `requires { A::Reallocatable; }` 探测，
  默认 `false`。对象池 / 竞技场 / 栈式分配器把内存切成了自有块，`realloc` 会破坏它们的记账，
  必须保持不可用——这一条是安全边界，不是优化开关。
- **`List::Reallocate` / `Stack::Reallocate`**：在「平凡可重定位 + 分配器可 realloc」时
  直接原地扩容（栈的元素天然从首地址连续存放，语义完全成立）；环形缓冲（`Queue` /
  `CircularArray`）不适用，未接入。
- **`BasicString` 堆缓冲统一改走 `malloc` / `free` / `realloc`**：
  `EnsureCapacity` 在已落到堆上时用 `realloc` 原地扩展，堆缓冲的 5 处分配与 2 处释放
  一并统一（分配失败仍抛 `std::bad_alloc`，与原 `new CharT[]` 语义一致）。
- **实测（同机、几何增长、取 7 轮最小值）**：
  - `List<unsigned>` 逐次 `Add` 对比 `std::vector::push_back`：1 万次 **4.0x**、
    10 万次 **20.2x**、100 万次 2.13x、400 万次 2.14x（大块时 `realloc` 也常要搬，
    但省掉了一次分配释放）；`Stack` 同区间 12.6x / 15.1x / 2.04x / 2.07x。
  - `String::Append` 连续追加对比 `std::string::append`：1 字节 **1.51x**、
    10 字节 **2.52x**、100 字节 **1.42x**；`StringBuilder` 10 字节 1.91x。
- **验证**：定向「String/List/Stack/Memory/Queue/Pool」与全量 `build.sh test` 全绿
  （既有 7 项环境差异不变），`build.sh check` 通过。

## 2027-01-02（基础库批次 9：内存原语按实测重划分档 + 定长模板，33~112B 快 1.1~1.8 倍）

先回答「有 AVX2 能否用自研实现替换 memcpy/memmove/memset」：**不能整体替换，只能按区间替换**。
这批次用同一口径（同机、线程绑定、热缓存、运行期尺寸不得常量传播、30 万次 × 21 轮取最小值）
逐字节扫了 1B~1MB，结论是把批次 7/8 的分档整个推翻重做：

- **大块（≥128B 拷贝、≥65B 填充）：CRT 全胜，自研一律撤掉。** 手写 SSE2/AVX2 存储循环
  只有 `memset` 的 0.87~0.94 倍；非临时存储（`_mm256_stream_si256` + 预对齐 + `sfence`）
  在 4KB~1MB 是 0.59~0.75 倍——CRT 的非临时存储与预取策略比手写的更贴合本机缓存层次。
  **批次 8 的 `FillBytesAvx2`（65B~2KB）实测是 0.50~0.74 倍，属于性能回归，本次撤回**；
  即使加 `-mavx2` 让它内联也只有 0.87~0.91 倍（`memset` 在中段走 `rep stosb`，追不上）。
- **中段（33~112B 拷贝、33~64B 填充/搬移）：自研块内核反超 1.1~1.8 倍。**
  CRT 在这个区间正卡在「内联阶梯」与「libcall」之间，尺寸分档与边界处理占主导。
  实测拷贝 33B 1.46x、40B 1.45x、48B 1.41x、64B 1.36x、80B 1.26x、96B 1.08x、112B 1.15x；
  填充 33B **1.79x**、40B 1.74x、48B 1.68x、56B 1.53x、64B 1.53x；
  搬移（不相交）48B 1.18x、64B 1.23x。
- **≤32B：CRT 略胜或持平（0.82~1.01x）。** `clang` 会把小尺寸 `memcpy`/`memset`
  直接展开成内联阶梯，既无函数调用也无跳转表，比手写 switch 快——因此这一段交回编译器，
  批次 7 那个带跳转表的 `CopySmallBytes` switch 已删除。
- **新增 `Memory::Detail::CopyFixed<N>` / `FillFixed<N>`（编译期定长）**：
  `if constexpr` 把长度展开成 1~N/16 条存取，没有尺寸分派、没有跳转表、没有函数调用。
  实测相对运行期尺寸的 `std::memcpy`：8B 1.02x、48B 1.16x、96B 1.23x、128B 1.24x；
  9~15 字节这种「头尾各一条 8 字节存储」的档位尤其划算。
- **接入点**：`MemoryOperations` 的 6 个区间原语在 `count == 1` 时走 `CopyFixed<sizeof(T)>`
  （长度天然是编译期常量），零填充单元素走 `FillFixed<sizeof(T)>`；其余仍走
  `CopyBytes` / `MoveBytes` / `FillBytes` 的运行期分档。
- **门禁写法**：分档判断统一成一条无符号回绕比较（`bytes - 33u <= 79u`），
  避免在热路径上多一次比较——这条改掉后 128B~4KB 的包装开销从 5~6% 降到 0~1%。
- **正确性**：新增对拍（0~4096 字节全长度 × 源/目的 4×4 错位、0~512 字节三种重叠关系
  前移/后移/不相交、33 个定长档位）全部 `bad=0`；`build.sh check` 语法检查通过，
  XML 文档 `invalid=0`、ApiDocGen 100%。
- **验证**：全量 `build.sh test` **115,007 checks / 7 项既有环境差异**（注册表 1 + 临时目录 IO 6）；
  定向「Memory/List/String/Dictionary/GZip」5,720 checks 全过。

## 2027-01-02（基础库批次 8：填充走内联 SSE2 + AVX2，48B~2KB 快 1.3~1.5 倍）

> **已被批次 9 修正**：本批次里的 `FillBytesAvx2` 在默认构建实测为 `memset` 的 0.50~0.74 倍
> （当初的探针用了 `-mavx2` 编译，掩盖了 `target("avx2")` 独立函数 + `vzeroupper` 的调用开销，
> 且尺寸在探针里被常量传播）。批次 9 已撤回该内核，把填充与拷贝的分档改为
> 「33~112B 内联块内核、其余交回 CRT」，并给出统一口径的实测表。

继小块拷贝之后，把 `memset` 等价路径也拆成三段（本机支持 AVX2，中间区间用 AVX2 补齐）：

- **`Memory::Detail::FillSmallBytes`（≤ 64 字节，内联 SSE2）**：一次 `_mm_set1_epi8` 广播 +
  1~4 条 16 字节存储；8/4/2/1 字节用同值乘法拼出标量模式（`0x0101… * value`）。
- **`Memory::Detail::FillBytesAvx2`（65B~2KB，`ASL_AVX2_TARGET`）**：32 字节存储循环 +
  尾部重叠覆盖。默认构建（无 `-mavx2`）下它是 `target("avx2")` 独立函数，
  经 `ASL::Detail::RuntimeHasAvx2()` 运行期分派；`-mavx2` 构建时直接内联。
- **`Memory::Detail::FillBytes` 统一入口**：≤64B 内联、≤2KB 走 AVX2（可用时）、
  其余交回 CRT（大块 `memset` 会用非临时存储，自己写反而更慢）。
- **接入点**：`FillRange` 的零填充与字节填充分支（`List::Resize`、容器扩容初始化、
  缓冲区清零都走这里）。
- **实测（同机、20 万次、7 轮最小值，相对 `std::memset`）**：48B 1.43x、64B 1.31x、
  128B 1.28x、256B **1.49x**、512B 1.26x、1KB **1.52x**；8~32B 持平（1.0x 上下），
  4KB 持平（CRT 非临时存储生效）。
- **正确性**：新增逐尺寸与逐填充值对拍（0~2048 字节 × 多个填充值全绿，`bad=0`）。
- **验证**：全量 `build.sh test` **115,007 checks / 7 项既有环境差异**；
  定向「Memory/List/String/Dictionary/GZip/RSA」5,720 checks 全过（含默认构建的运行时 AVX2 分派）。

## 2027-01-02（基础库批次 7：小块 memcpy/memmove 内联 SSE2）

先回答「memcpy/memmove 现在是怎么实现的」：`MemoryOperations` 的平凡路径全部委托给
**CRT 的 `std::memcpy` / `std::memmove` / `std::memset`**（Windows 上是按 CPU 特性分派、
大块走非临时存储的实现）。这在大块上已经接近最优，但**小块有固定开销**：8~64 字节的拷贝
是容器里最常见的形态，CRT 仍要走「尺寸分档 + 特性分派」的阶梯。

- **新增 `Memory::Detail::CopySmallBytes`**（内联 SSE2 直线展开）：按精确尺寸展开成 1~4 条
  `movdqu`（16/24/32/40/48/56/64），其余尺寸走「16 字节块循环 + 尾部重叠覆盖」，
  8/4/2/1 字节走标量存取。所有分支都只在 `[0, bytes)` 内读写，不越界、不读脏页尾。
- **新增 `Detail::CopyBytes` / `Detail::MoveBytes` 统一入口**：≤ 64 字节走内联实现，
  其余交回 CRT；`MoveBytes` 只在两段**完全不相交**时才走块拷贝，重叠情形交给 `memmove`
  保序（块拷贝内部先写头再读尾，重叠 1 字节就会读到自己写坏的数据）。
- **`ConstructCopyRange` / `ConstructMoveRange` / `CopyAssignRange` / `MoveAssignRange`
  / `ShiftRange*` 共 6 处**接入统一入口：`List` / `String` / 哈希表的搬移与拷贝全部受益。
- **实测（同机、20 万次、7 轮取最小值，相对 `std::memcpy`）**：8B **2.2x**、16B 1.3x、
  24B 1.1x、32B 1.1x、48B **2.7x**、64B 1.6x；96 字节以上 CRT 反超（非临时存储 + 更长展开），
  因此 64 字节是切分点。
- **正确性**：新增逐尺寸对拍（0~64 字节逐个与 `memcpy` 比字节、`MoveBytes` 覆盖
  −64~+64 全部重叠偏移与 memmove 比字节、4KB 大块走 CRT 路径）全绿；
  曾在这版踩到两个坑并修掉：①「头 16 + 尾 16」的重叠技巧只对 ≤32 字节成立（33~63 会漏中间），
  ② 重叠搬移必须整段交给 memmove。
- **验证**：全量 `build.sh test` **115,007 checks / 7 项既有环境差异**（注册表 1 + 临时目录 6）；
  定向跑「GZip/ZLib/RSA/X509/Memory/List/String/Dictionary」5,765 checks 全过。

## 2027-01-02（基础库批次 6：按类型分工的哈希 `TableHash<T>`）

把「一种哈希打天下」拆成按类型/按用途分工的三层，直接吃掉了 `Dictionary<int,int>` 的
小表查找劣势（这正是之前唯一明显慢于 STL 的容器场景）：

- **`TableHash<T>`（新增，哈希表专用）**：算术/枚举键走**乘法-移位**（Fibonacci）——
  一次 64 位乘法取乘积高半（`(value * φ) >> 32`），低位散布质量等价于整段混合后的高位，
  因此只需 1 乘 + 1 移；连续键、`2^k` 步长的键、负数（符号扩展后同样被打散）都不聚簇。
  浮点先经 `Hash<T>` 规范化（`-0.0`/NaN）再乘法-移位；**其它类型（字符串、自定义）通过
  继承 `Hash<T>` 自动回退**，连字符串键的视图重载（异构查找）也一并继承。
- **`Dictionary` / `HashSet` 默认哈希器改为 `TableHash`**，显式传第三个模板参数仍可自定义。
- **分层约定（写进三处注释）**：`Hash<T>` 保持「通用确定性哈希」，满足 Bloom / Cuckoo /
  HyperLogLog 的位级独立要求；`TableHash<T>` 只服务「低位掩码取桶」的哈希表；
  统计型草图需要更强混合时自己再叠 `Mix64`（HLL 已如此）。
- **实测（同轮对照 `std::unordered_map`）**：`Dictionary<int,int>` 查找
  **1M×200k 键 1.16x → 0.51x**、**1M×10k 键 2.35x → 0.68x**（由慢于 STL 变为快于 STL）；
  `SortedDictionary<int,int>` 查找 1.26x → 1.05x（同轮口径）。
- **其它已在用同一思路、无需改动的地方**：`Memory::MemoryOperations` 对平凡可拷贝/可析构
  类型走 `memcpy/memmove`（5 处 `if constexpr`）；`List::IndexOf` 对算术类型交给
  `std::find` 的向量化特化；`List::Reverse` 对平凡类型走 `std::reverse`；
  `RedBlackTree::Find` 在 `Key` 可三路比较时用 `<=>`。
- **验证**：全量 `build.sh test` **115,007 checks / 7 项既有环境差异**（注册表 1 + 临时目录 6），
  无新增失败。

## 2027-01-01（基础库批次 4：哈希分层、预取分档、红黑树三路比较）

- **哈希分层**（`Hash.h` + `Sketches.h`）：把 `Hash<T>` 的标量混合器从 splitmix64 两轮
  （约 11 拍串行依赖）降为「一次乘法 + 一次异或右移」（约 5 拍）——哈希表只需要低位散布均匀；
  同时把「位级独立」的责任挪回**需要它的地方**：HyperLogLog 的 `Add` 现在自己再走一次
  `Implementation::Mix64`，基数估计质量与原实现持平（1 万 / 2 万基数误差仍在 ±10% 内）。
  两处都写了分层约定注释，避免后人再把强混合塞回通用哈希。
- **开放寻址表预取分档**（`OpenAddressTable::FindByKey`）：容量 ≤ 8K 槽时跳过两条 `prefetch`
  （小表本来就在 L2 内，预取只剩指令开销）。
- **红黑树查找**（`RedBlackTree::Find`）：每个节点只取一次键引用（原来两次比较各取一次），
  并在「比较器是 `std::less<Key>` 且 `Key` 支持三路比较」时用 `<=>` 一次定序，
  每层比较次数减半。`SortedDictionary<int,int>` 查找 **1.52x → 1.26x**。
- **hotbench（常驻门禁）复测**：`Dictionary<int,int>` 查找 **0.46x**、插入 0.43x；
  `Dictionary<String,int>` 查找 1.14x、插入 0.42x；`String(const char*)` 0.20x、
  子串 0.70x、`String concat` 0.97x。
- **已知且已解释的取舍**：L1 常驻的**小表 int 键**查找仍慢于 `std::unordered_map`
  （约 2.4x）——后者对 int 用恒等哈希（零延迟），我们保留乘法+异或的质量保证；
  绝对成本 4.5 ns，且表一旦超过 L2（真实场景）就反超（hotbench 200k 键 0.46x）。
- **验证**：全量 `build.sh test` **114,976 checks**，8 项既有环境差异；定向跑
  「概率草图 / 哈希 / Dictionary」2,392 checks 全过。

## 2027-01-01（基础库批次 3：`List::Reverse` 对齐 STL、哈希实验结论、容器对照数据）

- **`List::Reverse`（含区间版）1.21x → 1.00x**：平凡可拷贝类型改走 `std::reverse`
  （指针交换，每对元素 3 次标量读写），非平凡类型仍保留原来的移动语义交换。
- **哈希混合器实验（结论：不能降质量）**：为压缩 `Dictionary<int,int>` 查找延迟，试过把
  `Hash<T>::HashScalar` 从 splitmix64 两轮混合砍成「一次乘法 + 一次异或右移」——小表查找
  确实快了 26%（6.4 → 4.7 ns），但**概率草图（HyperLogLog）的基数估计立刻失真**
  （它依赖哈希最高位前导零的均匀性，轻量混合器的长零串分布不合格），测试直接红。
  已回退，并在 `Hash.h` 留下结论注释，避免后人重复这个坑。
- **本轮新测的容器/字符串对照（ASL / STL，<1 表示 ASL 更快）**：`Queue` 入队出队 0.22x、
  `Stack` 入栈出栈 0.57x、`List::AddRange` 0.57x、`List::Reverse` 1.00x、
  `String::StartsWith` 1.00x、`String::LastIndexOf` 1.00x、`List::Sort` 0.81x、
  `HashSet` 插入 0.42x、`String::Trim` 0.31x、`String::Split` 0.74x、
  `String::IndexOf(子串)` 0.53x、`Dictionary` 复制+删除 0.30x。
- **仍高于 STL、需要专项 profiling 的两项**（已记录，不在本批硬改）：
  `Dictionary<int,int>` 小表查找 2.35x（受 2 的幂表布局与预取策略影响）、
  `SortedDictionary<int,int>` 查找 1.52x（红黑树节点布局与比较器间接层）。
- **验证**：全量 `build.sh test` **114,976 checks**，8 项既有环境差异，无新增失败。

## 2027-01-01（基础库批次 2：`String::Replace` 2.7x、`List::IndexOf` 与 STL 持平）

用一条「同口径对照 STL」的探针逐项扫主库常用操作，抓出两处真实慢于 STL 的实现并修掉：

- **`String::Replace`（全部替换）2.78x → 1.07x**：原实现对**每个字符位置**都调用一次
  `Traits::Compare`（等于每位一次 memcmp），改写阶段也是逐字符写。现在：
  ① 先比首字符，命中才做剩余整段比较（比较次数从 O(n) 降到 O(命中数)）；
  ② 改写阶段按「两处匹配之间的原文整段 memcpy + 一次替换串 memcpy」搬运；
  ③ 替换前后**等长**时（`"the"→"THE"` 这类最常见形态）跳过「先数一遍」的预扫描。
- **`List::IndexOf`（标量/枚举）3.25x → 1.06x**：手写的「命中即返回」循环带数据相关分支，
  无法向量化；改为对标量类型调用 `std::find`（标准库有 SSE2/AVX2 特化），
  1M 个 int 的查找 0.30 ms → 0.084 ms。
- **同轮对照里已经优于 STL 的项目**（无需改动）：`String::IndexOf(子串)` 0.53x、
  `String::Trim` 0.31x、`String::Split` 0.74x、`Dictionary` 复制+删除 0.30x、
  `List::PushBack` 0.47x、`List::Sort` 0.81x、`HashSet` 插入 0.42x、`String::Append` 0.71x、
  `SortedDictionary` 插入 0.95x、`String::CompareTo` 1.03~1.05x（memcmp 口径，持平）。
- **验证**：全量 `build.sh test` **114,976 checks**，8 项失败与上一轮完全一致（既有环境差异）。

## 2027-01-01（主库深度优化：字符串模式搜索 370x、Split 精确预留、整数格式化、AVX2 Reverse）

以 `bench/ASL_DeepOptBenchmark.cpp`（19 项常用函数 vs std 基线）与 `./build.sh hotbench` 做 profiling 定位，逐项优化并以改前/改后同基准验证：

- **`String::IndexOf(pattern)` / `LastIndexOf(pattern)` 锚点改为末字符 + SIMD**：旧实现以首字符为锚点，前缀重复模式（如 `"xxxxQ"` 匹配长串 x）在每个位置都触发整段比较。改为先用 `FindCharacter` 的 AVX2/SSE2 内核查末字符，命中后只比前 `n-1` 个字符（长度 2 时直接单字节比较）；`BasicStringView::IndexOf` 同步修改。4KB 文本搜索 5 字节模式：**32,057 → 86 ns/op（约 373x 提速）**，较 `std::string::find` 快约 20x；`LastIndexOf` 同类改造 13~25 ns（较 `std::string::rfind` 快 20~38x）。
- **`String::Split(char)` 两遍扫描 + 精确预留 + `EmplaceBack`**：先标量计数分隔符，再 `Reserve(count)` 并直接用 `EmplaceBack(ptr, len)` 在列表槽位构造片段（省去临时 String 与 SSO 内联缓冲搬移）。64 字段切分 1,122 → 542~617 ns（约 1.9x），与 `std::string` 构造基线持平或更快（0.88~1.08x）。
- **`Convert::ToString(Int64/UInt64)` 32 位分块十进制**：`FormatUnsignedDecimal` 由“每 2 位一次 64 位除法”改为 4 位一组：超 32 位部分先做 64 位 `/10000`，再降到 32 位域做 32 位 magic 乘法，查两位数字表；12 位典型值 21.9 → 19.7 ns（约 1.1x，较 `std::to_string` 约 1.2x）。
- **`MemoryExtensions::Reverse` AVX2 内核**：新增 `Detail::ReverseAvx2`（1/2/4/8 字节元素双端 32 字节块对换，配 lane 内 pshufb / permutevar8x32 / permute4x64），运行期 `RuntimeHasAvx2()` 分派，64 字节以上启用，不足走标量回退。
- **验证**：随机对拍 20 万组 IndexOf/LastIndexOf、5 万组 Split、6 千组 Reverse、20 万组整数格式化全部 0 差异；全量 release 114,812 checks 仅 7 项既有环境失败（1 注册表 + 6 临时目录 IO）；定向 debug String/MemoryExtensions/Convert 441 checks 全过；四项文档门禁全过。

## 2027-01-01（Bridge 核心深度优化：Validate 线性化 + 直出 JSON 序列化）

- **`BridgeValue::Validate` 由 O(n²) 降为 O(n)**：原实现对每个节点整体调用 `EstimateBytes()`（全树递归），改为单遍预算遍历 `ValidateBudget`（就地扣减字节配额、超限立即短路），口径与旧实现逐字节一致。深树（64×8×32）校验 58.1µs → 9.5µs（约 6.1x）。
- **`ToJsonText` 直出序列化**：不再构建中间 `JsonValue` 树，直接用转义宽度表把九种值写入 `StringBuilder`（数值格式与 `JsonValue::AppendNumber` 逐字节一致，含 %.17g 浮点与 NaN→null）；深树序列化 930µs → 38µs（约 24.5x）。
- **Base64**：解码改 256 项查表、编码 StringBuilder 预留容量（编码 2.6 ns/byte，较十进制拼接基线 5.3x）。
- **`FindPath` 零分配**：路径段用 `SubView` 视图比较，新增 `FindView` 键视图查找，去除每段 `SubString` 分配（4 段查找 76 ns，较手写逐段查找基线 12.7x）。
- **`BridgeHandleTable` 空闲槽栈**：Create/Release 均摊 O(1)（原来 Create 全表线性扫描），create/get/release 24.2 → 16.4 ns/op。
- **基准**：新增 `Bridge/Benchmarks/`（独立构建，8 个用例与朴素基线对比）；`Bridge/Tests` 3924 项检查全过。

## 2027-01-01（Extension 第二轮 100 批次扩充 + 深度优化基准）

- **新增 100 批次 × 20 个类型级别**（`ASL::Extension::B0201..B0300`，共 2000 个类型）：20 类工程原型 —— 聚批、指纹去重窗口、分位数直方图、漏桶、加权轮询、环形日志、Delta+ZigZag 变长编码、定宽位打包、游程编码、Top-K 堆、流式方差、EWMA 平滑、分桶直方图、指纹计数、租约、周期配额、优先级去重、双缓冲、分块、哈希树；全部与主库（.NET BCL 对齐 + 性能内核）及既有 Extension 模块不重叠。
- **深度优化**：DedupWindow 由 O(窗口) 线性扫描改为 FNV-1a 64 位指纹线性探测索引（环形淘汰联动）；MovingVariance 由 Welford 依赖链改为 sum/sumSq 无依赖累加；SlidingMax 双端队列去 erase(begin())；BitPacker/DeltaEncoder/RLE 增加输出容量预留；PercentileTracker 负值合并进无符号比较。
- **基准**（`Extension/Benchmarks/`，release，Windows x64，3 轮取稳态）：DedupWindow 1M 查询 7~10 ns/op，**25~36x 快于 std::unordered_set**；SlidingMax 1M×w64 **3.8~5.0x** 快于朴素 O(n·w)；TopK 1M 推入（k=100）**3.9~4.1x** 快于 nth_element；MovingVariance 1M **1.8~2.0x** 快于两遍法；Delta/BitPacker/RLE 与手写内联基线持平（0.77~0.94x，基线无限额校验）。
- **独立测试**：`Extension/Tests` 300 个批次测试、9900 项检查全过；XML 133,344 块非法 0、占位注释 0、2487 头、101,148 符号 100% 已文档化。

## 2027-01-01（Bridge 跨语言桥接层 + 200 批次 Extension/Bridge 扩充）

- **新增 `Bridge/` 顶层目录**（与 `ASL/`、`Extension/` 并列），不依赖 `ASL::Scripting` 主库虚拟机：提供 `BridgeValue` 九种中立类型、`BridgeLimits` 资源校验、`BridgeError`/`BridgeStatus`、代际不透明句柄表 `BridgeHandleTable<T>`、动态库加载器、函数注册表与异常屏障、强类型编组器，以及稳定 C ABI（`ASLBridge_CallJson` 等）。
- **多语言桥接**：CPython 稳定 ABI 动态加载（GIL 守卫、双向 PyObject↔BridgeValue 编组、`bridge_call`/`bridge_list` 宿主函数导出）、Lua 5.4 C API 动态加载与 C 闭包导出、.NET hostfxr/NativeAOT、Node N-API、JNI；P/Invoke、JNA、ctypes、Rust extern "C"、Go cgo、Node/Lua 绑定源码生成器与接口清单生成器。
- **200 批次扩充**：每批次 15 个类型级别（Bridge 8 + Extension 7），共 3000 个类型；按批次命名空间隔离，完成后每 10 批合并为一个分组头（两侧各 20 个分组头），并附类型清单 `MANIFEST.md`。
- **独立测试**：`Bridge/Tests/` 与 `Extension/Tests/` 各自独立构建，不触碰主库 `tests/ASL_Tests.cpp` 与根 `build.sh`；Bridge 3924 项、Extension 3800 项检查全过（含真实 CPython 3.13 与 Lua 5.4 双向互操作）。
- **文档门禁**：四工具纳入 `Bridge/`；XML 106,044 块非法 0、占位注释 0、2477 头、83,148 符号 100% 已文档化。

## 2027-01-01（基础库批次 1：数字↔文本解析/格式化的除法与全串扫描）

- **整数解析去掉逐位除法**（`Convert::ParseIntegerCore`）：原来的溢出判定是
  `magnitude > (MAX - digit) / 10`，每位数字一次 64 位除法（20+ 周期）；改成与预先算好的
  `DecimalLimit = MAX / 10`、`DecimalLastDigit = MAX % 10` 比较（两位比较、无除法）。
  19 位以内的十进制数在 64 位累积里本来就不可能溢出，这条判定只在边界上才真正起作用。
- **double 解析省掉一次全串扫描**（`ToDoubleCore` / `TryToDoubleCore`）：形式检查
  （拒绝 `0x10`、`inf` 这类 strtod 接受但 .NET 不接受的写法）原来在**每次**解析前都跑一遍；
  现在快路径（`std::from_chars`，只接受数字或 `.` 开头的写法）先走，形式检查只在慢路径
  （`strtod` 兜底）里跑。快路径不可能误收这类写法，语义不变。
- **实测**（`build.sh hotbench`，同机多轮取范围）：`Convert::ToDouble` 1.16x → **0.94~1.02x**，
  `Convert::ToString(double)` 1.10x → **1.02~1.06x**，`Convert::ToInt64` 1.08~1.16x（噪声区间内，
  指令数已减少一次除法）。
- **说明**：本机同时在跑其它 Agent（Extension / Bridge）的任务，hotbench 单项的批间抖动可达
  ±15%，因此上述数字按多轮范围记录，判断以「指令数 / 除法 / 分配次数」的结构性变化为准。
- **验证**：全量 `build.sh test` **114,976 checks**，8 项既有环境差异（注册表 1、临时目录 IO 6、
  .NET 日期格式差分 1），与上一轮完全相同。

## 2027-01-01（JIT 第六批：字符串追加循环惯用法 + switch 整数比较链）

- **循环惯用法识别（字符串追加）**：`let s = ''; for (...) { s = s + '字面量'; }` 这种三格区域
  （`JumpIfLocalCompareFalse` / `AddGlobalConst` / `IncLocalJump`）以前完全无法 JIT（字面量不是
  数值常量，`mapChunkConstant` 直接拒绝），只能逐轮解释执行。现在把它当成**循环惯用法**编译：
  原生代码把「剩余轮数」换算成整数（`CVTTSD2SI`），按 `StepLimit/4` 保守截断后调用一次
  `AslScriptJitAppendRepeat`，由 `ScriptStringBuffer::AppendRepeated` 用 `Reserve` + 256 字节中继块
  **一次铺满**，再把计数器推进到上限、落到循环出口。语义与逐轮拼接完全一致（含浮点比较的
  NaN/非整数回退、步数预算、`break` 不存在的前提由三格形态保证）。
- **写时复制**：入口守卫用 `ScriptRuntime::UniqueStringBuffer` 取「唯一持有」的缓冲——被别名共享
  时先克隆一份（`s = s + 'x'` 之外还有 `t = s` 的场景），克隆后原地追加不影响其它持有者。
- **switch 整数比较链**：整数安全槽上的 `SwitchJump` 由「每个 case 一条 `ucomisd` + 两条条件跳转」
  改为「一次 `CVTTSD2SI` + 每个 case 一条 `cmp` + 一条 `je`」，分支数与比较开销各减半。
- **实测**（同机同轮 `run_all.sh`，ASL 优化 vs Node 22）：`string_concat` **0.141 → 0.002 ms**
  （相对 V8 由 5.7x 慢变成 **16.3x 快**，原生循环进入次数 1 次完成全部 1 万轮）；`switch_dispatch`
  0.160 → 0.150 ms（对 V8 2.4x）；其余用例不变：`for_sum` 0.91x、`while_sum` 0.89x、
  `array_update` 0.96x（已与 V8 持平或更快），`fib_rec` 0.49x / `nested_loop` 0.68x /
  `object_update` 0.57x（V8 用 int32 投机，差距 1.5~2x）。
- **验证**：`Batch_ScriptJit` 新增「JIT 字符串追加循环」小节（单字节/多字节字面量、局部累加器、
  写时复制别名、每轮内容变化的回退用例），`ASL_TEST_ONLY=Script` **1,430 checks 全过**；
  原「字符串拼接不支持 JIT」用例改为断言已编译。

## 2027-01-01（脚本堆：可开关的标记-清除 + 空闲槽复用 + 压缩）

- **从「只追加」到可回收**：`ScriptRuntime` 的数组 / 对象 / 函数 / 闭包环境四个句柄池原本只
  `push_back`、永不回收，长时间跑脚本时内存随分配次数单调增长。现在支持**按需开启**的
  标记-清除：`ScriptEngine::SetGarbageCollectorEnabled(true, threshold)`（默认关闭，
  关闭时行为与旧版逐字节一致，VM 主循环只多一次布尔判断）。
- **安全点选在指令边界**：`DispatchLoop` 每条指令前检查 `GcPending()`，此处操作数栈就是
  全部活跃根，不会在构造中途（`DUP2` 与写回之间）回收半成品；JIT 原生代码内部没有安全点，
  因此原生循环期间不会触发回收。
- **根集合**：固定根（`PinValue`，宿主持有句柄时使用）、全局槽与名字键控全局值、额外根
  （`AddGcRoot`）、以及虚拟机注册的根访问器——操作数栈、栈顶缓存、**各调用帧的闭包环境**
  （提升出去的局部环境只被帧直接引用，不标记就会被复用，闭包随后读到不相干的单元）。
  嵌套执行（脚本 → 宿主回调 → 脚本）时，内层虚拟机的访问器把外层访问器**串成根链**，
  外层暂停中的操作数栈与帧环境同样被标记。
- **压缩（非移动）**：句柄不重编号，JIT 缓存的 `ArrayItems`/`FieldValues`/`CaptureCells`
  原生指针与宿主持有的 `ScriptValue` 才继续有效；压缩体现在三处——空闲槽进链复用、
  **尾部空槽裁剪**（`TrimPoolTail`，跨四池共享预算）、池缓冲与存活数组元素缓冲的 `shrink_to_fit`
  （只在余量超过 2 倍 + 8 时收缩，避免每轮全量重分配）。
- **回归修复**（本轮自查发现）：清扫把「上一轮已释放、尚未复用」的空槽再次当成垃圾推入空闲链，
  空闲链因此出现重复下标；尾部裁剪后这些下标变成越界，下一次分配即 `arrays[handle]` 越界写
  （ASAN 定位到 `AllocateArraySlot`）。修法是给四个池各配一张与池平行的**空闲位图**：清扫只
  回收「未标记且未释放」的槽，分配时校验空闲链下标（越界或已复用即跳过），裁剪不必再线性
  搜索空闲链。
- **收益**（同机同轮、中位数、阈值 4096）：数组 / 对象 churn 20 万次分配，关闭 GC 时池涨到
  **200,005 槽**，开启后稳定在 **4,103 槽**（四池总容量 4.2k~5.4k）；耗时 **0.93~1.0x（数组）
  / 0.74~0.88x（对象、闭包）**——回收开销被「工作集不膨胀」的缓存收益抵消，闭包 churn 反而更快。
  关闭 GC 时分配路径只多一次 `gcEnabled` 判断，`scriptbench` 解释器基准与上一版逐项对照在 ±5% 内。
- **验证**：新增 7 组 GC 回归（开关与显式回收、churn 有界、自引用环、闭包捕获存活、
  帧提升环境存活、固定根、嵌套执行下的外层栈存活、GC 下循环 JIT 正确），
  `ASL_TEST_ONLY=Script` **1,409 checks 全过**；全量 114,955 checks（8 项为既有环境/基线差异：
  注册表、临时目录、.NET 日期格式差分）。

## 2027-01-01（JIT 第五批：对象字段值常驻寄存器 + 写回屏障）

- **字段值常驻 XMM**（`ScriptJitBlock::ResidentFields` + `AddFieldGlobalConst`）：循环内
  `o.x = o.x + 1` 由「读载荷 → 加 → 写载荷」三条访存压成**一条寄存器加法**——原生入口
  把 `FieldValues[i]` 指向的载荷装进 XMM0/XMM1（槽寄存器占用 XMM3..5，互不冲突），
  循环体内只做 `addsd`，出口由**写回屏障**统一刷回对象内存。
- **写回屏障覆盖全部退出路径**：正常退出、预算让出（`ExitIp=-1`）、deopt 都经过 `epilogue`，
  在回写槽快照之前先把常驻字段写回，因此解释器接手时看到的一定是最新值。
- **别名安全**：编译期拒绝「同一 (全局槽, 键) 出现两次」的循环；运行期入口守卫再校验各绑定
  解析出的字段地址**两两不同**（`o.x` 与 `p.x` 指向同一对象、同一对象同一字段），
  不满足即 deopt 回解释器，避免两次累加各自写回同一格而丢掉一次。
- **性能**：`object_update` 优化模式 **0.301 → 0.090 ms（3.3x）**，相对 V8 由 6.8x 收窄到
  **2.0x**（0.090 vs 0.044 ms），比一般解释模式快 28.4x、比 CPython 快 109x。
- **验证**：新增 4 组回归（双字段累加、同字段重复、`o`/`p` 别名、字段被改成字符串后降级），
  `ASL_TEST_ONLY=Script` **1,379 checks 全过**；全量 114,925 checks（8 项为既有环境/基线差异：
  注册表、临时目录、.NET 日期格式差分）。

## 2026-12-31（JIT 第四批：OSR 语义澄清 + 直线体循环步数合并）

- **OSR（on-stack replacement）语义**：本 JIT 的热点循环切换本身就是 OSR——回边计数达到
  `SetJitHotThreshold` 后在**当前执行点**编译，把局部/全局槽快照进 `ScriptJitCallFrame::Slots`、
  原生循环从循环头继续执行，`ExitIp` 回写后解释器从退出点接着跑；不丢失当前迭代的副作用，
  也不需要重建解释器栈。退出路径分三类：正常退出（条件不成立/`break`）、预算让出
  （`ExitIp = -1`，回循环头继续）、入口守卫失败（回退解释器并累计 deopt）。
- **直线体循环的步数合并**（激进记账）：新增「区域是否直线体」判定——所有分支要么跳出循环、
  要么是唯一的回边时，每轮必然执行完整区域；此时取消「每条指令一次 `add r9,1`」，
  改为**回边处一次 `add r9, regionLength`**。`for/while/嵌套` 这类 3~5 条指令的循环因此
  每轮少 2~4 条加法；含内部跳转的区域（`switch` 派发）与内联闭包体仍按实际指令数记账，
  步数预算语义不变（`ASL_TEST_ONLY=Script` 预算边界用例仍通过）。
- **验证**：`ASL_TEST_ONLY=Script` **1,367 checks 全过**；跨语言对照基准见下节。

## 2026-12-31（基础库优化第二批：平凡性区分的拷贝审计、哈希表预取、对象形状缓存、数组下标融合）

- **逐元素拷贝的平凡性区分**：`tools/AuditHotPaths.py` 现在按形参类型把 `copy-loop` 分成
  两类——`copy-loop-pod`（459 处，形参是指向算术标量的指针，可安全改 `Memory::Copy`）与
  `copy-loop-review`（903 处，形参含 `String`/`ScriptValue`/`StringView`/智能指针等非平凡
  类型，`memcpy` 会漏析构或重复释放引用计数，必须保留逐元素构造/析构语义）。审计结论：
  **1,362 处逐元素拷贝里有 66% 属于非平凡类型，不能机械化替换**。
- **`Dictionary` 查找预取**（`OpenAddressTable::FindByKey` + `Detail::PrefetchRead`）：
  命中理想槽的概率最高，因此在读元数据（指纹）之前就把「元素槽 + 元数据」两个缓存行
  的访存请求都发出去，把原本串行的两次随机访问并行化。`hotbench` 的
  `Dictionary<String,int> lookup 200k` 由 **vs std 1.30x 降到 0.80~0.93x（三轮）**，
  即由慢于 `std::unordered_map` 转为快于它。
- **对象字段形状缓存**（`ScriptObject::FindById`）：每个对象缓存「最近一次命中的
  (字段 id, 下标)」，`GetFieldById` / `SetFieldById` / `FindFieldById`（含 JIT 入口守卫）
  在同一形状上的重复访问由 O(字段数) 降为 O(1)；删除字段时置失效。同一改动顺带把
  `globals.NameOf(id)` 从「每次访问都算」挪到「仅在名字回退分支才算」。
- **JIT：数组下标融合**（`ScriptJit` 的 `ModLocalConst + Dup2 + IndexUpdateAdd`）：
  下标在寄存器里以整数形式直接交给元素写回，省掉一次 `CVTTSD2SI + CVTSI2SD` 往返
  （4+4 周期）；新增「区域跳转目标表」，只在被融合的中间指令不是跳转目标时融合。
  `array_update` 优化模式 **0.477 → 0.184 ms（2.6x）**，比 V8 由 3.5x 收窄到 1.4x。
- **验证**：`ASL_TEST_ONLY=Script` 1,367 checks 全过；全量 **114,944 checks / 7 项既有环境失败**。

## 2026-12-31（基础库大规模优化：热点审计工具 + 三角窗递推）

- **热点审计工具**：新增 `tools/AuditHotPaths.py`，按**函数粒度**扫描 `ASL/` 全部 2,420 个头，统计 8 类可优化模式（`size-loop` 循环条件重算长度、`copy-loop` 逐元素拷贝、`fill-loop` 逐元素填充、`scalar-math` 循环内 `sqrt/pow/exp/log/sin/cos`、`mod-const` 非常量幂取模、`push-noloop` 循环内追加且无 `reserve`、`temp-string` 循环内字符串临时量、`at-loop` 循环内 `.at()`），输出 `tools/_hotpath_audit.tsv`（13,872 条、含模块/文件/函数/行号/片段）作为后续优化批次队列。当前分布：`push-noloop` 5,454、`size-loop` 4,026、`temp-string` 2,499、`copy-loop` 1,361、`scalar-math` 285、`mod-const` 123、`fill-loop` 122、`at-loop` 2。
- **三角窗递推（`Windows::Create` / `SpectralAnalysis::PeriodicWindow`）**：Hann / Hamming / Blackman / Blackman-Harris / FlatTop 由「每样本 1~4 次 `std::cos`」改为「一次 `cos/sin` 求相位步长 + 旋转递推 + 切比雪夫多项式导出各阶谐波」（`Windows::FillTrigWindow`），并新增 `Windows::IsTrigWindow`；Bartlett / Kaiser / Gaussian / Rectangular 走原路径不变。
- **性能**（4096 点窗 × 200 次，含 5 种窗的类型分布校验）：Hann 3.75→1.77 ms（**2.1x**）、Hamming 4.01→1.59 ms（**2.5x**）、Blackman 7.47→1.87 ms（**4.0x**）、Blackman-Harris 10.47→2.11 ms（**5.0x**）、FlatTop 14.11→2.30 ms（**6.1x**）；与闭式 cos 公式的最大偏差 6.6e-14~2.4e-13（远小于 1e-10 的验收线）。
- **验证**：新增窗函数回归（对称/周期两种归一化 × 5 种窗逐点对拍闭式公式，容差 1e-10），全量 **114,944 checks / 7 项既有环境失败**（IO 临时目录与注册表）；文档门禁见提交说明。

## 2026-12-31（Scripting JIT 第二批：整数取模/跳转表、数组与对象字段内联、数值函数整函数 JIT、闭包调用内联）

- **指令集扩展**：`X64Assembler` 新增 `Cvttsd2si`（`F2 0F 2C`）、`Cvtsi2sd`（`F2 0F 2A`）与无符号 `Div`（`F7 /6`），供循环 JIT 在原生代码里做整数取模。
- **整数取模（`ModLocalConst` / `ModLocalToLocal`）**：新增「整数安全槽」分析——槽在循环内只被保值指令（自增、加减乘整数常量、对整数安全槽取整数模）写入时，入口守卫一次「非负整数」即可保证整段循环成立；原生代码走 `CVTTSD2SI` + 按位与（2 的幂除数，绕开 20+ 周期的整数 `DIV`）或 `DIV`，非整数/负数场景由守卫失败自动回退解释器。新增 `ScriptJitBlock::IntegerSlots`。
- **跳转表（`SwitchJump`）**：把 case 常量内联进 JIT 常量池，生成比较链直接分支（`UCOMISD` + 条件跳转，NaN 语义与解释器一致），switch 派发循环整段进原生代码。
- **数组元素读写（`GetLocal/GetGlobal` + `ModLocalConst` + `Dup2` + `IndexUpdateAdd`）**：识别该 4 指令窗口后登记「数组绑定」，入口守卫校验「是 Array、长度 ≥ 除数、前「除数」个元素都是 Number」，于是循环内下标必然落在 `[0, 除数)`，原生代码省略边界与类型检查，直接按 `ScriptValue` 载荷偏移读写元素（`ScriptJitCallFrame::ArrayItems`）。新增 `ScriptJitBlock::Arrays`。
- **对象字段读改写（`AddFieldGlobalConst`）**：入口守卫把对象句柄解析成字段值地址（`ScriptJitCallFrame::FieldValues`），原生代码只读写载荷 8 字节，不改变类型标签。新增 `ScriptJitBlock::Fields`。
- **数值函数整函数 JIT（`ScriptJitFunctionCompiler` / `ScriptJitFunctionBlock`）**：把「纯数值函数」（形参 ≤ 4、无闭包捕获、局部槽先写后读、只有数值常量/算术/比较/条件跳转/`return` 与 `GetGlobal`+`Call` 形式的本函数自递归）整体编译为原生函数：局部槽与操作数栈落在原生栈帧、常量池与步数/递归深度通过 `ScriptJitFunctionFrame` 传递、递归深度与步数预算在入口/出口检查并以返回码交回解释器报错。`VirtualMachine::TryNativeFunctionCall` 在 `Call` 路径按「廉价预筛 → 缓存查找/编译 → 自递归全局守卫 → 全数值实参」接入，非纯数值函数（含闭包）自动回退解释器。
- **零参闭包调用内联（`CallGlobalZero`）**：`ScriptJitCompiler::InlineBodySupported` 判定「只读写捕获单元的直线数值体」（`GetCapture`/`SetCapture(Discard)`/常量/四则/`Dup`/`Pop`/`return`，无跳转、无局部槽），`Compile` 增加 `InlineTarget` 候选参数把该函数体整段内联进循环原生代码；捕获单元地址经 `ScriptJitCallFrame::CaptureCells` 传入，入口守卫校验「被调仍是同一个函数体、常量位模式一致、环境单元都是 Number」，任一不满足即回退解释器。`ScriptRuntime::EnvironmentSlots` 提供单元数组访问。
- **缓存**：`ScriptJitCache` 新增 `FindOrCompileFunction`（指针同一性快路径 + 结构校验 + 失败结果记忆）与循环块的内联绑定校验 `InlineMatches`；统计增加 `CompiledFunctions`/`FunctionInvocations`。
- **性能**（同机同轮 `./build.sh scriptlangbench`，优化模式，10 万次/相应规模）：`closure_counter` 6.62→0.335 ms（**19.7x**）、`switch_dispatch` 3.97→0.278 ms（**14.3x**）、`array_update` 5.60→0.466 ms（**12.0x**）、`object_update` 2.35→0.305 ms（**7.7x**）、`fib_rec` 1.287→0.167 ms（**7.7x**）；数值循环（for/while/嵌套）与字符串拼接保持不变。相对 V8 的弱项从 13~32 倍收窄到 **1.4~3.5 倍**，9 个用例全部进入 4 倍以内。
- **验证**：`Batch_ScriptJit` 新增/更新 7 组用例（数组下标、switch+取模、对象字段、非 2 的幂取模、闭包计数内联、被调替换后的守卫回退、fib 整函数 JIT 与缓存复用），`ASL_TEST_ONLY=Script` **1,367 checks 全过**；`Build_Script` 门禁通过。

## 2026-12-31（Scripting 深度优化：22 条融合指令、解释器热路径与跨语言同写法基准）

- **编译期融合**：`Instruction` 增加第三操作数 `C`；`Optimizer` 新增 18 个融合 pass（局部/全局常量与双局部算术写回、`CalcLocalConst`/`CalcLocalLocal`、`LocalBinaryStore`/`GlobalBinaryStore`、比较+跳转融合、`IncLocalJump`、`AddLocalConstJump`/`AddGlobalConstJump`、`Dup2` 公共子表达式复用、对象字段 `o.x = o.x + c`、数组 `a[i] = a[i] + c` 的 `Dup2`+`IndexUpdateAdd`、零参调用 `CallGlobalZero`/`CallLocalZero`、`for...of`/Python range 边界 `JumpIfIndexBeyondLength`），每 pass 后立即压缩并重映射跳转；`BytecodeVerifier`/`ChunkCompactor`/`BytecodeMetrics`/`HotPathPlanner`/`Disassembler` 与 JIT 全部同步支持。
- **解释器**：步数预算寄存器批量化；`frames.reserve(128)`、帧原地构造并缓存字节码/常量池指针；冷路径 `Step` 改为 `ASL_NOINLINE`；`ReadGlobalRef`/`WriteGlobalRef` 消除全局槽复制；局部/全局/对象字段字符串在唯一持有时原地追加（字符串拼接 O(n²)→O(n)）；热直通路径覆盖数值比较、`Div`/`Neg`、`ModLocalConst`/`ModLocalToLocal`、`SwitchJump`、字段/下标/捕获/调用返回与所有新融合指令，数组读写与对象字段数值更新内联。
- **优化模式**：JIT 支持全部数值循环新融合指令（修复临时寄存器释放与缓存比较 `C`）；循环提示表 `Hints` + 帧内缓存与失败/禁用循环清除，使不可 JIT 脚本在优化模式下与一般模式基本同速；`CallGlobalZero`/`CallLocalZero` 配合 `Frame::ReturnKind/ReturnSlot` 定向交付返回值，`ResolveJitChunk` 增加最近块缓存。
- **跨语言基准**：新增 `bench/ASL_ScriptLangBenchmark.cpp`、`bench/lang/script/{javascript,python,lua,csharp}/` 与 `run_all.sh`/`summarize.py`，9 个用例（for/while/fib/嵌套/闭包/switch/数组/对象/字符串拼接）在 ASL 一般、ASL 优化、Node 22、CPython 3.13、Lua 5.4、.NET 11 上同写法对照；结果见 `Docs/Benchmarks/SCRIPT_LANGUAGES.md`。ASL 优化模式数值循环约 0.2 ms/10 万次（比一般模式快 12~20 倍、比 CPython 快 25~32 倍），ASL 一般模式相比优化前各场景提升约 1.7~4.5 倍、字符串拼接提升约 40 倍以上。
- **验证**：新增 `TestScriptFusionOptimizations` 覆盖融合指令双模式语义、字符串别名、字段/数组字符串回退、零参脚本/宿主调用与预算边界；全量 debug/release **114,656~114,658 checks**，仅 7 项既有环境失败；四项文档门禁全过（XML 69,665 块非法 0、占位注释 0、2,420 头、56,917 符号 100% 已文档化、逐符号网页缺失 0）。

## 2026-12-30（Scripting JIT 进一步优化：AVX2/VEX 路径 + 寄存器虚拟栈 + 比较分支融合）

- **AVX2 / VEX 指令路径**：`X64Assembler` 新增 `Vmovsd`（内存装载/写回）、`Vmovapd`、`Vaddsd`/`Vsubsd`/`Vmulsd`/`Vdivsd`、`Vucomisd`、`Vxorpd` 的 3 操作数 VEX 编码，以及 SSE2 的算术/比较/异或内存源重载；`ScriptJitCompiler` 通过 `Avx2Available()`（`Detail::RuntimeHasAvx2()`）在编译时选择 AVX2 VEX 或 SSE2 编码，新增 `ScriptJitStatistics::Avx2CompiledLoops` 与 `ScriptJitBlock::UsesAvx2`。
- **寄存器虚拟栈**：热点循环的 3 个最热局部/全局槽固定在 XMM3..XMM5，其余槽与常量以内存操作数直接参与算术/比较；操作数栈由临时寄存器池（XMM0..XMM2 等）承载，不再把中间值写入原生栈槽；槽覆盖前自动物化仍在栈上的旧值引用，正确处理 `i++`、复合赋值与多槽依赖。
- **比较 + 分支融合**：`CompareLocalConst` / 栈比较指令与紧随的 `JumpIfFalse` 合并为直接条件分支，不物化布尔值；NaN 下的 `< <= > >= == !=` 语义逐条按 `UCOMISD` 标志位处理；分支边界要求栈深度为空（Keep 短路形式回退解释器），大幅减少循环内指令数与临时寄存器压力。
- **性能**（Windows x64 release，AVX2 路径；括号为 SSE2 路径）：`for` 10 万 4.44→0.19 ms（0.20，约 23x）、`while` 10 万 8.49→0.32 ms（0.43，约 26x）、嵌套 300×300 4.61→0.21 ms（0.21，约 22x）、Lua `for` 3.59→0.16 ms（0.21，约 22x）、Python `while` 8.66→0.33 ms（0.48，约 26x）；相比上一轮优化路径再快约 1.9–4.4 倍。
- **正确性与验证**：`-DASL_DISABLE_AVX2` 构建的 SSE2 路径与 AVX2 路径均通过扩展差分测试（含 `i++`、复合赋值、5 槽依赖、`5 < i` 常量在左、`!==`、`Neg`、嵌套 `if/else`）和 3000 个步数边界的预算对照（0 差异）；新增 AVX VEX 执行测试与 2 个模式用例，`TestX64SseInstructions` + `TestScriptJitExecutionModes` 共 280 项检查全过；全量 debug/release 114,468 checks / 7 项既有环境失败；四项文档门禁全过（XML 69,597 块非法 0、占位注释 0、2,420 头、56,888 符号 100% 已文档化、逐符号网页缺失 0）。

## 2026-12-30（一般脚本 / 优化双模式：插装 + 热点数值循环 x86-64 JIT）

- **执行模式**：`ScriptEngine` 新增 `SetExecutionMode(ScriptExecutionMode::General | Optimized)` 与 `ExecutionMode()`；默认 `General` 保持纯解释执行 + 静态优化。`Optimized` 启用回边插装、数值类型特化与热点循环机器码 JIT，支持 `SetJitHotThreshold`、`SetJitMaxDeopts`、`JitStatistics()`、`ResetJitCache()`；`VirtualMachine::Execute/Invoke` 增加可选 `ScriptJitCache*` 参数，`ScriptRuntime` 增加 `AdvanceSteps` 用于批量步数记账。
- **ScriptJit**（`ASL/Scripting/ScriptJit.h`）：`ScriptJitCompiler` 对数值循环做栈深度/类型数据流分析与可支持性校验，用 `X64Assembler` 生成原生代码（SSE2 标量双精度），`ScriptJitBlock` 持有 `JitCode`、常量池与槽清单，`ScriptJitCache` 按「区域字节码 + 引用常量位模式」校验复用并统计 `CompiledLoops`/`NativeInvocations`/`NativeDeopts`/`NativeYields`/`UnsupportedLoops` 等。
- **取消对 windows.h 的依赖**：`OSLibrary/ExecutableMemory.h` 的 Windows 分支改为直接声明 5 个 kernel32 入口，不再包含 `windows.h`，避免 JIT 头较早包含时与后引入的 `winsock2.h` 发生顺序冲突（与 SDK 一致的声明在之后包含 `<windows.h>` 时仍为兼容重声明）；`OSLibrary/Windows/Memory.h` 继续提供 `VirtualMemory::FlushInstructionCache`。
- **X64Assembler SSE2**：新增 `X64XmmRegister` 及 `Movsd`（寄存器/内存装载存储）、`Addsd`、`Subsd`、`Mulsd`、`Divsd`、`Ucomisd`、`Xorpd`，供 JIT 数值循环与后续优化使用。
- **语义与预算保障**：入口 Number 守卫失败自动回退解释器并计 deopt（超过上限禁用该循环 JIT）；原生代码逐指令累计步数、回边检查预算并在临近 `SetMaxSteps` 时让出，保证无限循环仍被预算终止；`break`/`continue`/`if`/`do-while` 等受支持控制流可编译，字符串/数组/取模/调用等自动回退；同时开启热点采样时 JIT 让位以保持采样报告完整。
- **性能**：Windows x64 release 同源实测 `for` 10 万 3.57→0.84 ms（4.2x）、`while` 10 万 6.95→0.83 ms（8.4x）、嵌套 300×300 4.39→0.67 ms（6.5x）、Lua `for` 3.22→0.30 ms（10.7x）、Python `while` 6.73→0.75 ms（9.0x）；回退路径保持原语义与性能。新增 `TestX64SseInstructions`、`TestScriptJitExecutionModes` 共 228 项检查全过；全量 debug/release 114,416 checks / 7 项既有环境失败；四项文档门禁全过（XML 69,567 块非法 0、占位注释 0、2,420 头、56,864 符号 100% 已文档化、逐符号网页缺失 0）。

## 2026-12-30（可执行内存与 x86-64 JIT 基础设施）

- **OSLibrary 新增 `ExecutableMemory` / `ExecutableBuffer`**（`ASL/OSLibrary/ExecutableMemory.h`）：W^X 可执行内存分配（初始可读写不可执行，`MakeExecutable` 切可执行只读并刷新指令缓存，`MakeWritable` 切回可写）、带边界检查的 `Write`、RAII 持有与移动语义；Windows 走 `VirtualAlloc`/`VirtualProtect`/`FlushInstructionCache`（`VirtualMemory` 新增 `FlushInstructionCache`），POSIX 走 `mmap`/`mprotect` 与 `__builtin___clear_cache`，关闭平台绑定时退化为安全空实现。宏 `ASL_EXECUTABLE_MEMORY_AVAILABLE` 标示可用性。
- **Scripting 新增 `X64Assembler`**（`ASL/Scripting/X64Assembler.h`）：轻量 x86-64 发射器，支持寄存器/内存操作数的 MOV、整数算术与位运算、比较、`IMUL`、一元运算、移位、`LEA`、`PUSH/POP`、寄存器/绝对地址 `CALL/JMP`、`RET`、标签与前向/后向 rel32 跳转、16 种条件码；编码错误统一置 `Failed()`，未解析标签由 `HasUnboundLabels()` 报告。`X64Abi` 提供 Windows x64 / System V 参数寄存器与影子空间常量。
- **Scripting 新增 `JitCode`**（`ASL/Scripting/JitCode.h`）：`FromAssembler` / `FromBytes` 将机器码复制进 W^X 页并定型，`Entry<Fn>()` 转函数指针，`Contains`/`Size`/`Code`/`EntryPoint` 查询；不可拷贝、可移动；非 x86-64 或关闭平台绑定时 `ASL_JIT_EXECUTION_AVAILABLE == 0` 并安全返回无效对象。
- **接入与验证**：`ASL.h` 在平台层之后包含 `OSLibrary/ExecutableMemory.h` 与 `Scripting/JitCode.h`（避免 `windows.h` 早于 Winsock 引入）；新增 `TestJitExecution` 298 项断言全过（W^X 改写往返、错误状态、各宽度算术与 8 位 REX 区分、索引/位移/特殊基址、16 种条件码对照、C++ 辅助函数与跨 JIT 调用）。四项文档门禁全过（XML 69,444 块非法 0、占位注释 0、2,419 头、56,774 符号 100% 已文档化、逐符号网页缺失 0）。

## 2026-12-30（ASL/Net 小头合并 + 网络库安全加固）

- **小头合并**：把 `ASL/Net` 下 91 个单类小头（60 个第 2288–2347 批工具类 + 31 个既有小工具类）合并为 6 个分主题头：`NetAddressTools.h`（19 类）、`NetUrlTools.h`（18 类）、`NetHttpTools.h`（26 类）、`NetSecurityTools.h`（7 类）、`NetTransportTools.h`（8 类）、`NetAppProtocolTools.h`（14 类）。删除 91 个旧头，`ASL/Net` 头文件 186 → 101，全库 2501 → 2416。`ASL.h`、`Net.h`、测试与基准引用同步更新；`Ipv6AddressParse`/`MacAddressParse` 的十六进制解析改为内联，消除地址组对 URL 组的反向依赖。
- **安全加固（HTTP 解析/写出）**：`HttpRequestParser` 严格校验方法名与头名 token、头值禁止控制字符、`Content-Length` 仅接受纯十进制（防 `+5`/空白/溢出）、拒绝 `Transfer-Encoding` 与 `Content-Length` 共存（请求走私）及未支持的 Transfer-Encoding、校验 HTTP 版本格式；`HttpResponseWriter::TryWrite` 在原因短语、版本或响应头含 CR/LF/NUL 时拒绝写出（响应拆分防护）；`WebResponse::SetHeader`/`AddHeader` 拒绝非法头名与含 CR/LF/NUL 的值；`WebCookie::ToHeader` 校验 Cookie 名 token 并阻止 Path/Domain/SameSite 属性注入；`ServeStatic` 拒绝路径段中的 NUL/控制字符（`%00` 截断）。
- **边界修复**：`HttpRangeMerge::ParseRange` 增加位数与 UInt64 溢出校验；`HttpDateParseLite::ParseImfFixdate` 校验每月天数/闰年/星期一致/时间数字格式；`MqttVarintCodec::Decode` 拒绝非最短编码与第 4 字节续位溢出；`AuthBasicCodec::Decode` 校验规范 Base64 填充位置与填充位；`HttpAcceptParse::ParseMediaRange` 支持 `q=0` 并限制 qvalue 最多 3 位小数。
- **新增 `NetSecurityAudit`**（`NetSecurityTools.h`）：`IsToken`、`HasHeaderInjection`、`DetectRequestSmuggling`（位掩码）、`IsOpenRedirectTarget`、`IsSsrfAddress`、`IsSuspiciousIpLiteral`、`IsDangerousUrlScheme`、`HasPathTraversal`、`IsSafeFilename`、`ConstantTimeEquals`、`AuditSetCookie` 共 11 个审计方法。
- **验证**：新增 `TestNetSecurityHardening` 103 项检查全过；60 批网络测试 398 项全过；全量 debug/release **113,890 checks**，仅 7 项既有环境失败（1 注册表 + 6 临时目录 IO，跳过既有 `TestGraphicsUi`）；四项文档门禁全过（XML 69,238 块非法 0、占位注释 0、2,416 头、56,610 符号 100%% 已文档化、逐符号网页缺失 0）。

## 2026-12-29（网络库大规模扩充：60 批、301 个方法）

- **工作目录迁移**：原 `D:/DeepSeek Harness Workspace/AISlopLibrary` 已迁移至 `D:/Agent Workspace/ASL`，仓库与 `origin/main` 完整保留，基准报告中的绝对路径已同步切换。
- **第 2288–2347 批（每批独立提交推送）**：新增 60 个 `ASL/Net` 静态工具类、301 个方法，全部带完整 XML 文档并加入 `ASL/Net/Net.h`、`ASL/ASL.h`。覆盖 IPv4/IPv6 地址与子网、CIDR 与端口范围、MAC 与字节序、URI/查询串/百分号编解码、HTTP 头/状态/协商/缓存/重试/Range/Multipart/Cookie/Trailer/日期/认证/媒体类型、Basic/Bearer/TLS/证书指纹/安全响应头/同源策略、长度前缀与行帧/WebSocket、连接池/令牌桶/滑动窗口/熔断/负载均衡、DNS/MQTT/STUN/RTP/SNTP/SMTP/SSH/Git Smart HTTP/代理/SOCKS5/PROXY v2。详见 [Docs/Net.md](Net.md)。
- **命名与文档修复**：新增 `UrlPathCombine` 避免与 `Net.h` 中既有 `UrlPathJoin` 类重名（原 API 不变）；修复 4 处 XML 注释中的尖括号。
- **验证**：60 个新头均通过单头自包含检查；398 项新增回归断言在 debug/release 全过。跳过既有的 `TestGraphicsUi`（新环境下图形设备相关段错误，与网络扩充无关）后，全量 debug/release 均 **113,839 checks**、7 项既有环境失败（1 项 Windows 注册表、6 项临时目录 IO），新增轮次 0 失败；四项文档门禁全过（XML 69,217 块非法 0、占位注释 0、2,501 头、56,595 符号 100% 已文档化、逐符号网页缺失 0）。

## 2026-12-27（WebUi 功能与性能升级）

- **HTML 生成加速**：`Html::Escape` / `EscapeTo` 改为 AVX2 32 字节、SSE2 16 字节单次位掩码扫描（无特殊字符整块拷贝、混合文本按位图逐项转义），并新增 `AppendAttribute` / `AppendAttributes` / `AppendTagStart` / `AppendTagEnd` / `TextElement` / `Element`/`VoidElement` 预拼属性重载与 `IsSafeName` 安全校验；全部元素拼接改为 `StringBuilder` 直写，消除临时 `List<HtmlAttribute>` 与中间字符串。
- **流式构建与模板**：新增 `HtmlBuilder`（`Begin`/`Attr`/`EndBegin`/`Open`/`Close`/`Void`/`Text`/`Raw`/`ToStringMove`）与 `HtmlTemplate`（`{{name}}` 自动转义、`{{{name}}}` 原始片段，支持列表、零拷贝视图列表与字典三种输入）。
- **控件补齐**：保留原 7 个控件签名并全部重写为直写路径，新增 `PasswordBox` / `NumberBox` / `EmailBox` / `HiddenInput` / `TextArea` / `Radio` / `Label` / `Link` / `Image` / `Div` / `Span` / `Heading` / `Paragraph` / `List` / `Alert` / `Card` / `Nav` / `Script` / `Style` / `Break` / `HorizontalRule` 及 `Page` 自定义样式重载；所有属性名与动态属性值统一转义，修掉 `Link`/`Label`/`Button`/`Alert` 属性拼接的注入隐患。
- **WebApp 路由与便捷设施**：精确路由改为 `Dictionary` O(1) 查找（保留 405 语义）；新增 `{name}` 路径参数与 `GetWithParams`/`RouteWithParams`、结尾 `*` 通配符、`Get`/`Post`/`Put`/`Delete`/`Patch`/`Head` 链式注册；新增前置/后置中间件 `Use`/`UseAfter`、默认响应头、自定义 404/405 处理器、`WebCookie`/`SetCookie`/`CookieValue`、`WebJson::Escape`/`Quote`/`Object`/`Array`（SIMD 转义）、`ServeStatic` 静态目录（MIME 推断 + 路径穿越防护）、`WebResponse::File`/`Bytes`/`Text`/`Css`/`JavaScript`/`NoContent`/`Created`/`Error` 工厂与 `MimeType`；`ParseQuery` 优化单遍解析，新增直接按键取值的 `QueryValue`。
- **基准与验证**：新增 `bench/ASL_WebUiBenchmark.cpp`（`./build.sh webuibench`，已并入 `bench_all.sh`）：10 项中 9 项快于旧实现（无特殊字符转义 18.94x、500 路由查找 5.09x、短串转义 5.32x、表格 3.79x、JSON 转义 2.25x 等），模板渲染 0.67x（动态解析 vs 手写静态标记，如实保留）。新增 `TestWebUiEnhancements` 61 项回归检查；三条 AVX2 路径（运行期分派/`ASL_DISABLE_AVX2`/`-mavx2`）探针全过；全量 debug/release **113,638 checks**，仅 6 项既有 IO 临时目录失败；文档门禁 XML 68,795 块非法 0、占位注释 0、2,441 头、56,174 符号 100% 已文档化。详见 [Docs/WebUi.md](WebUi.md) 与 [Benchmarks/REPORT.md](Benchmarks/REPORT.md)。

## 2026-12-27

### 去除冗余头文件/重复实现 + 定点优化弱于参考的热点 + 跨语言（C#/Python）基准

- **去冗余**：删除全部 221 个仅做 `#include` 转发的兼容头（ASL.h、各模块汇总头、测试与 Extension 引用同步改指目标头，ASL.vcxproj / filters 清理对应项）；53 个模块 `*PerfKernels.h` 中重复复制的内核实现（如 `CountByte` 重复 21 份、`Hash64` 重复 30 份）抽成单一共享实现头 `ASL/Core/PerfKernelCommon.h`（13 个内核族各一份，带完整 XML 文档），各模块头保留公开类与方法签名只留薄包装，`tools/gen_module_perf.py` 同步改为生成薄包装；`Sha384` 与 `Sha512` 重复的 80 项轮常数合并为共享 `Detail::Sha512RoundConstants()`。`ASL/` 头文件 2531 → **2311**（含新增共享头），库总头数 2661 → **2441**。
- **StringBuilder 定点优化**（对标 STL / C# StringBuilder）：
  - 新增字面量数组重载 `Append(const CharT (&literal)[N])`，长度在编译期确定，免运行时 `strlen`；
  - `Append(Int64/UInt64)` 共用 `FormatDecimal` 两位查表内核，负号与数字合并成一次写入；
  - `Append(double)` 由 `snprintf("%.17g")` 改为 `std::to_chars(general, 17)`（逐点输出对拍一致，含 ±0、±Inf、NaN、次正规、边界指数），50k 次 `Append(double)` **57.5 → 15.1 ms（3.8x）**，比同口径 `snprintf` 快约 4 倍；
  - 跨语言基准中 `StringBuilder 12 fields` 达 **131.9 ns/op**（C# 184.4 ns、Python 1553 ns），`1000 appends` **2013.5 ns**（C# 10002 ns）。与 `std::string` 对拍：`12 字段` 0.59x、`1000 追加` 0.74x、追加+`ToString` 拷贝 0.72x、追加+移动 0.65x、`Join 64` 0.76x，全部快于参考实现。
- **Dictionary 自适应负载因子**：`OpenAddressTable` 按槽位尺寸选择负载上界（`sizeof(Element) >= 24` 取 7/8，小槽保持 5/8）。大槽（`String` 键）7/8 让 200k 元素容量由 524288 降至 262144、工作集减半；小槽（`int` 键）保持探测最短路径。热基准：`Dictionary<String,int>` insert 对 std 0.23–0.24x、lookup 0.85x（由慢于 std 11% 转为快于 std 15%），`Dictionary<int,int>` lookup 7.1 ns（对 std 0.40x）。
- **Scripting VM 优化**（对标 CPython / 原解释器）：`Step` 强制内联进 `DispatchLoop` 并在循环内加入紧凑的热指令直通 switch（`Constant`/局部槽/全局槽/`IncLocal`/数值算术与比较/`Jump`/`JumpIfFalse`/`Pop`/`Dup`），冷指令与非数值回退原 `Step`；数值算术直接读写栈顶两槽，`IncLocal` 数值路径不走 `runtime.Add`，`GetGlobalSlot`/`SetGlobalSlot` 强制内联。`scriptbench`（`bench_all.sh` 刷新）中 JS `loop` **2.35x**、`while` **2.08x**、`fib(20)` **1.67x**、Lua 循环 **1.79x**、Python `while` **1.93x**、`for` **1.37x**；Lua 数值循环约 **3.01 ms/100k**（快于 CPython 3.40 ms），JavaScript 循环 **3.51 ms** 与 CPython 基本持平。
- **验证**：模块内核 335 项检查在「运行期 AVX2 / `ASL_DISABLE_AVX2` / `-mavx2`」三条路径全过；新增 `TestPerfCleanRegression` 覆盖字面量/浮点对拍/VM 直通与非数值回退/字典负载因子；全量 debug 与 release 均 **113,577 checks**、仅 6 项既有环境 IO/临时目录失败（新增失败 0）；1,635 个 `MODULE_HEADERS` 全部自包含语法检查 0 失败；四项文档门禁全过（XML 68,679 块非法 0、占位注释 0、2,441 头、56,062 符号 100% 已文档化、逐符号网页 56,062 页缺失 0，过时网页已清理）。

- **新增跨语言对照基准**：`bench/ASL_LangBenchmark.cpp`（`./build.sh langbench`）、`bench/lang/csharp`（.NET 11，Release）、`bench/lang/python/lang_bench.py`（CPython 3.13）与 `bench/lang/run_all.sh`，结果与脚本 VM 对照整理在 [Docs/Benchmarks/LANGUAGES.md](Benchmarks/LANGUAGES.md)。跨语言结论：ASL 在 17 项对照中 12 项最快（字符串构建、格式化、切分、查找、Join、小整数解析等），剩余慢于 C# 的项集中在字符串字典查找、整数小键插入与需堆分配的 `String concat`（报告中如实列出未粉饰）。

## 2026-12-26

### AVX2 全类型/全方法深度优化（默认可移植构建运行期自动分派）

- **运行期 AVX2 设施**：`ASL/Core/Types.h` 新增 `ASL_HAS_RUNTIME_AVX2` / `ASL_AVX2_TARGET` / `Detail::RuntimeHasAvx2()`（CPUID 最大叶、AVX/OSXSAVE、XCR0 的 XMM/YMM 状态与叶 7 AVX2 位检查，结果缓存）。默认构建仍不传 `-mavx2`：clang/GCC x86 上 AVX2 内核以函数级 `target("avx2")` 生成，调用点仅在 CPU/OS 支持时进入，否则退回 SSE2/标量；`ASL_SIMD=avx2` 仍可全量编译期内联，新增 `ASL_DISABLE_AVX2` 用于回退路径验证；MSVC 保持 `-mavx2` 编译期路径。
- **String 全宽度覆盖**：`FindCharacter` / `FindLastCharacter` / `FindAnyCharacter` / `FindLastAnyCharacter` / `LowerUpperAscii` / `Split`（单分隔符与多分隔符）对 1/2/4 字节字符（`char` / `char16_t` / `char32_t` / `wchar_t`）全部新增 AVX2 32 字节路径并向 SSE2/标量回退；短输入仍走 SSE2，避免运行期分支与调用开销。
- **MemoryExtensions 全部 SIMD 方法**：`IndexOf` / `LastIndexOf` / `IndexOfAny` / `LastIndexOfAny` 扩展至 1/2/4 字节整数宽度；`Count` / `IndexOfAnyExcept` / `CommonPrefixLength` / `CommonSuffixLength` / `SequenceEqual` / `SequenceCompareTo` / `StartsWith` / `EndsWith` / `Replace` 全部新增 AVX2 内核（32 字节比较、前缀/后缀公共长度、blend 替换）与运行期分派。
- **BitsetCount / Encoding / SimdLite / 矩阵内核**：`BitsetCount` 的 `Count` 改为 64 位字 + AVX2 半字节查表（`SimdCountByte` / `SimdIndexOfByte` / `SimdCountEq` / `SimdEqual` / `SimdXorFold` 均加 AVX2）；`Encoding` 6 个 ASCII 扫描/扩宽/压缩函数加入 AVX2 32 字节路径（新增 `NarrowAsciiFromUtf16Avx2`）；`SimdLite` 11 个 F32/F64 内核（Add/Mul/Scale/Axpy/Dot/Sum/Min/Max/Sqrt/AddF64/DotF64）全部 AVX2 8 路/4 路；`LinearAlgebraKernels` 的 `SimdMultiply` / `SimdMultiplyF64` / `MultiplyAxpy` 加运行期 AVX2 分派。
- **54 个模块内核（162 方法）**：升级 `tools/gen_module_perf.py` 生成器并重新生成全部内核头、测试与基准：`CountByte` 32/64 字节比较 + 掩码位计数（约 18–20x）、`FindFirstInSet` 双半字节 LUT 成员判定（1.9–2.1x，4096B 约 245 ns）、`EncodeHex` AVX2 nibble shuffle（664–733x）、`Hash64` 4 路 64 位向量混合（约 13.4x）、`PopCountWords` 半字节查表（约 54x）、`CountAsciiClasses` 32 字节分类（约 12x）、`BlockedMatMul4` 4 路矩阵分块（约 3x）；`SlidingSum` / `PrefixSum` / `ParseUInt32` 等串行依赖或 ≤10 位解析的内核实测 AVX2 反而慢于标量，保留更快的标量/SSE2 实现。
- **验证**：新增模块内核 335 项检查在「运行期 AVX2 / `ASL_DISABLE_AVX2` / `-mavx2`」三条路径全部通过；String/MemoryExtensions 三套路径探针通过；全量 debug/release 93,553 checks，仅 6 项既有 IO 临时目录失败；`./build.sh check` 全部模块头自包含通过。修复 `ASL/Memory/ArenaBitsPerfKernels.h` 与 `ASL/Compression/IntegerCodecs.h` 的隐式依赖，使 `ASL/Dynamic/Dynamic.h`、`Simple8b.h` 可独立包含。
- **总 Benchmark**：`Docs/Benchmarks/REPORT.md` 刷新（默认构建自动 AVX2）：54 模块 162 内核加速比中位数 **13.28x**（原 6.11x）、平均 **153.10x**、最小 **1.22x**、最大 **2118.55x**，162/162 ≥1.00x。基础设施：`SplitAny` 单/双分隔符 38.75x / 19.04x、`Split` 64 字段 3.34x、`LastIndexOf` 6.61x、`IndexOfAny` 5.79x / 2.17x、`LastIndexOfAny` 4.04x；近似数学 `Exp` 4.31 ns（std 5.01 ns）、`Log` 4.43 ns（std 5.19 ns）、`Pow` 1.08x。文档门禁：XML 68,662 块 / 非法 0、2,661 头、56,046 符号 100% 已文档化、逐符号网页 56,046 页缺失 0。


### 第 2234–2287 批：54 个模块逐模块深度性能优化与总 Benchmark 报告
- 每一批次针对一个顶层模块的真实热路径，新增一组硬件/算法感知内核（共 54 组、162 个方法，无 `*Fast` 后缀），覆盖 13 类优化手法：8 字节 SWAR 零字节检测计数、256 位候选位图扫描、16 项查表十六进制编码、8 字节块 64 位雪崩哈希、O(n) 滑动窗口累加、SWAR 位计数、De Bruijn 尾部零计数、Estrin 树形多项式、零分配整数解析、指数折半倒数平方根、O(n) 运行前缀和、4×4 寄存器分块矩阵乘、单遍 SSE2 ASCII 分类统计。
- 每项均配独立同语义参考实现逐项对拍；`bench/ASL_ModulePerfBenchmark.cpp` 与 `./build.sh moduleperfbench` 输出 A/B 基准 TSV；`./tools/bench_all.sh` 汇总 6 套基准生成 [总 Benchmark 报告](Benchmarks/REPORT.md)：54 模块 / 162 内核，加速比中位数 6.11x、平均 115.59x、最高 2067.33x，162/162 项达到 ≥1.00x（首轮报告后按弱项复测修正，见下节）。
- 同步修复 `ScriptEngine.h` 独立包含时的 `String.h` / `Collections::List` 包含顺序问题；四项文档门禁全过（2661 头、56,009 符号 100% 已文档化、逐符号网页无缺失）。

### 按 Benchmark 结果补齐弱项（同机复测）
- **近似数学**：`ExpApprox::Exp` / `Exp2` 改为 magic-number 就近取整（无分支）+ 7 阶 Estrin + 指数位域直接加法缩放；`Exp` 16.2 → 4.0 ns（对旧泰勒 4.1x，快于 `std::exp`），`Exp2` 8.4 → 3.8 ns（与 `std::exp2` 持平），`Pow` 1.0 → 1.1x，`Log` 保持 1.2–3.3x 优于 `std::log`；相对误差上限不变（`Exp` 2.56e-9 / `Log` 2.31e-10 / `Pow` 7.03e-9）。
- **String 存储与热路径**：`BasicString` 用 union 把容量字段与内联缓冲合并（对象仍 40 字节，`InlineCapacity` 15 → 23，16 位/32 位字符同步扩到 11/5）；`Append` / `PushBack` 热路径拆出慢路径并强制内联；`ViewType` 构造改走指针+长度快路径；拷贝构造按长度一次分配。hotbench：`String(const char*)` 13.4 → 4.1 ms，`String hash` 2.72 → 0.69 ms，`Dictionary<String,int>` 插入 81.0 → 27.4 ms、查询 27.3 → 22.0 ms，`StringBuilder` 1000 次追加 1.34x → 0.86x（由慢 34% 转为快 14%），`Substring(4,8)` 1.21x → 0.94x，`Convert::ToString` Int64/UInt64 2.4x、double 1.5x、double(F3) 2.3x（与原始 `to_chars` 误差 ≤12%）。
- **短字符串哈希 `HashBytes`**：≤32 字节改走重叠字读取 + 三路乘法混合 + `Mix64`（不再逐字节 FNV/Murmur 尾 switch），17 字节键哈希 13.6 → 3.5 ns（对 `std::hash` 0.30x）。
- **切分 `Split`**：回退双遍计数的负优化（长字段 111 → 225 ns 的回退已消除），改为仅对长文本按 64 字节/字段轻量预留：短字段 79.8 → 69.8 ns，8×128B 长字段 696 → 109 ns（6.4x），64 字段 1065 → 378 ns（2.82x）。
- **54 模块内核弱项**：修正基准量的 DSE/LICM 误差（自适应纳秒计时 + 外部链接输出缓冲）；`FindFirstInSet` 改 SSE2 16 字节多候选扫描（0.27x → 3.7–4.6x），`CountAsciiClasses` 改 SSE2 64 字节 4 路合并位计数（0.54x → 2.9–4.7x），`BlockedMatMul4` 改 SSE2 双通道 4×4（2.6–2.9x），`TrailingZeros64` De Bruijn 在真实输入下 22–26x；把已被编译器自动向量化到持平的 `ScaleClamp` 内核替换为 O(n) 前缀和（对比 O(n²) 参考实现），模块基准由 151/162 ≥1.0x 提升到 162/162、最小 1.25x、中位数 6.11x。
- 验证：全量 debug/release 93,542 checks，仅既有环境 IO/临时目录失败（新增轮次 0 失败）；四项文档门禁全过（2661 头、56,010 符号 100% 已文档化、逐符号网页 56,010 页无缺失）。

### 第 2233 批：新增 Python 3 子集脚本语言前端
- 新增 `ASL/Scripting/PythonCompiler.h`：缩进块词法（Indent / Dedent / 空行与 `#` 注释 / 反斜杠续行）、`def` 与词法闭包、`if/elif/else`、`while`、`for ... in ...`、`break/continue/return/pass`、赋值与 12 种增强赋值、列表与具名字典字面量、f 字符串、数值进制字面量、完整运算符优先级，直接发射与 JavaScript / Lua 共用的字节码并由 `ScriptOptimizer` 优化。
- `ScriptLanguage::Python` 接入 `ScriptEngine::Compile`、`ScriptModuleCache`（`py:` 键前缀）、`ScriptRepl`（`:language py`）、`Scripting.h`；标准库补齐 Python 别名 `int/float/bool/sorted/list/dict/round/pow` 与 `NativeBool`。
- 64 项回归检查全过；逐符号文档与网页同步。

## 2026-12-25

### 第 2073-2152 批：八十轮基础设施硬件/近似内核优化
- 不新增任何 `*Fast` 头或类型，向 16 个模块的 80 个既有基础设施类并入 400 个硬件感知或允许精度损失的快速内核方法：SWAR 64 位位运算、近似对数/指数/倒数平方根/欧氏范数、SSE2 字节扫描与比较、无分支选择、查表数字、哈希混合、位段打包、近似相似度/有界编辑距离、前缀差分扫描、Q16.16 定点、轻量伪随机、ASCII 统计、LEB128 变长编解码、Welford 在线统计、逐位校验和与近似量化。
- 每轮均配比独立参考实现或容差区间的回归测试；所有内核与标准实现在基准与回归中逐项校验。

### 第 2153-2232 批：八十轮大批次扩充
- 20 个主题 × 4 个变体共 80 个多方法工具头与 320 个方法：Text（词元切分）、Algorithms（位游程、序列算法）、Serialization（多进制、JSON 片段、CSV、变长编码）、Cryptography（指纹）、Data（列统计）、IO（路径）、Net（HTTP 头部）、Imaging/Geometry/Mathematics/Runtime/Diagnostics/Configuration/Buffers/Scripting/Formats 等。
- 同步接入 `ASL/ASL.h`、`build.sh`、8 个批次测试文件与逐符号网页；全量 debug/release 回归与四项文档门禁通过。

### 基础设施深度优化（硬件 SIMD + 算法 + 近似方法，基于基准）
- **字符串切分**：`BasicStringView::Split` / `SplitBulk` 从“每段一次 `Traits::Find`”改为单遍 16/32 字节 SSE2/AVX2 块扫描 + 位图取分隔符，选项分派到泛型 lambda 特化（无选项路径每段直接 `PushBack`）；`SplitAny` 对不超过 8 个分隔符用多候选 `cmpeq` 按位或一次定位全部命中（超过 8 个仍走 256 位位图）。infrabench：Split 8 短字段 85.7 → 76.5 ns（消除了原先比逐字节基线更慢的回退），8×128B 长字段 768.4 → 118.7 ns（6.47x），64×24B 字段 1164.2 → 399.9 ns（2.91x）；SplitAny 双分隔符 2864.3 → 262.2 ns（10.92x），单分隔符 18.13x。
- **多候选 / 反向查找**：新增 `Detail::FindAnyCharacter` / `FindLastAnyCharacter`（1 字节字符且候选不超过 8 个时走 SSE2/AVX2 多候选比较或 SWAR），接入 `BasicString::IndexOfAny` / `LastIndexOfAny` 与 `MemoryExtensions::IndexOfAny` / `LastIndexOfAny`；`CharTraits::FindLast` 与 `MemoryExtensions::LastIndexOf` 接入 8 字节 SWAR 反向内核。infrabench：IndexOfAny 2/4 候选 10.42x / 6.29x，LastIndexOf(char) 4.54x，LastIndexOfAny 12.59x。同时修复 SWAR 零字节检测（`(x - 0x0101…) & ~x`）在目标字节后紧跟异或结果为 0x01 的字节（如 `"BC"` 查 `'B'`）时的借位误报，统一换为精确的 `~((x & 0x7F…) + 0x7F…) | x)` 形式。
- **近似搜索 `ApproximateSearch`**：逐结束位置枚举窗口重算 Levenshtein（O(n·m²·(m+k))）改为 semi-global 行 DP（首行全 0 表示任意起点免费，O(n·m) 时间、O(m) 空间，模式不超过 256 字节时使用栈上行缓冲），报告集合与旧实现逐项一致；infrabench 2KB 文本 / 8 字节模式 / k=2：1666.8 us → 18.7 us（89.0x）。
- **近似数学 `ExpApprox`**：`Exp` 由 12 项逐项泰勒（每项一次除法）改为 |r| ≤ ln2/2 就近归约 + 7 阶 Estrin 多项式（误差上限约 2.6e-9），12.0~16.6 ns → 6.1~6.4 ns（约 1.9~2.7x）；新增 `Exp2`、`Log`（位提取 + atanh 级数，误差约 2.3e-10，4.78 ns，快于 `std::log` 1.21x）与 `Pow`（`Log`×`Exp`，误差约 7.0e-9，16.65 ns，与 `std::pow` 14.99 ns 同量级）。
- **基准与验证**：扩展 `bench/ASL_InfraBenchmark.cpp`（切分、多候选/反向查找、近似搜索对拍与耗时），新增 `bench/ASL_ApproxBenchmark.cpp` 与 `./build.sh approxbench` 模式。全量 debug 与 release 回归均 92,453 checks、12 个既有环境相关 IO/临时目录失败（字符串 .NET 差分 5760 条全过），新增回归用例 1,339 checks 全过；文档门禁全过：2,526 头、54,854 符号 100% 已文档化、逐符号网页 54,854 页无缺失。

## 2026-12-24

### Fast 后缀清理、模块头合并与基础设施优化
- 移除全部 193 个 `*Fast.h` 与 380 个以 `Fast` 结尾的类名：独立 Fast 头内容整体并入模块汇总头，同名原类直接合并方法（`UnionFind`、`Crc32`、`ZobristHash`、`CodeBuilder`、`Lzf`、`Lzss`、`GolombRice`、`Crc16`、`Crc8`、`CookieParse`、`TabExpand` 等 11 处，同签名替换、其余重载追加，嵌套类型/常量一并保留）；存在跨模块同名或命名冲突的改为唯一 `*Ops` 名称（如 `SortOps`、`JoinOps`、`JsonPointerOps`、`QueryStringOps`、`HexDumpOps`、`ModularArithmeticOps` 等）。
- 基础设施优化：`String` 查找新增 8 字节 SWAR 反向扫描内核 `FindLastCharacter`，`LastIndexOf` 字符/子串改为反向定位首字节 + 候选确认，单字符模式走专用快路径；`Searching::KmpSearch` 对 ≤256 字节模式使用栈上失败函数表，避免每次搜索堆分配。
- 全量 debug/release 回归 91,120 checks（仅既有环境 IO 失败）；文档 2,526 头、54,849 符号 100% 已文档化；逐符号网页重建并清理过时页面。

### 第 2052-2071 批：二十轮大批次扩充
新增 20 个多方法工具头文件与配套测试，覆盖 Text（`CodePointOps`、`SlugifySuite`）、Algorithms（`MedianSuite`、`MatrixSuite`）、Collections（`RingQueueOps`）、Net（`HttpStatusText`、`MimeTypeTable`）、Serialization（`JsonPathTok`、`BinaryPacking`）、Data（`RankTransform`、`TableJoinOps`）、IO（`PathGlobOps`、`TextLineOps`）、Runtime（`VersionRange`、`DurationFormatLite`）、Diagnostics（`LogRedaction`）、Cryptography（`Base58CheckLite`）、Mathematics（`BigModOps`）、CodeDom（`CSharpAttributeParse`）、Scripting（`OpcodeFoldLite`）。
同步接入 `ASL/ASL.h`、`build.sh`、`tests/Batches/Batch_2052_2071.inl` 与逐符号网页。

### 全模块性能改造与已有测试批次压缩
- 对全部 54 个模块逐一审计并实施性能优化：提升循环条件中只读 `Length()`/`Count()`/`size()` 到循环外（按作用域去重，共 1,327 处），为 `String`/`List` 输出与局部容器补充 `Reserve`/`reserve` 预分配（244 处），并对 Caching、Channels、Drawing、Geometry、ReverseEngineering、ServiceProcess 等模块做定点优化（消除轮询取模除法、复用环形缓冲容量、BMP 输出一次预分配、服务枚举结果预分配等）。
- 本地测试批次压缩：914 个逐轮 `.inl` 合并为 10 个批次文件（`tests/Batches/`）并归档为 `tests/RoundBatchesArchive.tar.gz`，全部 914 个测试函数与注册保持不变。
- 全量 debug/release 回归均 91,010 checks、12 个既有环境相关失败；文档门禁与逐符号网页重建同步完成。

### 第 2002-2051 批：五十轮容器格式、协议编解码与工具扩充
新增 50 个多方法解析/编解码/工具头与配套测试：
- Formats：`AppleDoubleHeader`、`BplistHeader`、`DebControlParse`、`FatMachOHeader`、`LhaHeader`、`MachoLoadCommand`、`NesRomHeader`、`PeResourceDirectory`、`UdfVolumeDescriptor`、`ZipLocalFileHeader`
- Text：`CamelCaseSplit`、`LineWrapGreedy`、`TabExpand`、`AsciiArtBar`、`ReadableDuration`、`SqlLikeMatch`、`UnicodeEscapeDecode`
- Net：`AcceptLanguageParse`、`Ipv6CompressLite`、`HttpViaParse`、`SmtpReplyParse`、`UrlUserInfoSplit`
- Serialization：`MsgPackHeadDecode`、`JsonPointerEscape`、`Utf32Codec`、`Base45Codec`、`TlvLengthCodec`
- Data：`CrossTabCount`、`ZScoreNorm`、`ChiSquareStats`、`MovingStats`、`SparseVectorOps`
- IO：`AtomicTempPath`、`FileSizeFormat`、`DirectoryDepth`、`PathRelativeTo`
- Runtime：`CpuTimeFormat`、`RetryPolicyLite`、`ParsedArgsLite`
- Diagnostics：`LogTemplateHash`、`LatencyHistogram`
- Cryptography：`MurmurFinalizerLite`、`SipRoundLite`、`HmacXorPad`
- CodeDom：`CppIncludeGraph`、`MacroArgSplit`、`DocTagExtract`；Scripting：`StackFrameLite`、`OpcodeDispatchTable`；Algorithms：`TopKSelection`
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

### 第 1952-2001 批：五十轮性能内核与算法优化
围绕 Text、Algorithms、Collections、Serialization、Data、Net、IO、Runtime、Diagnostics、Cryptography、CodeDom、Formats 新增 50 个多方法性能内核头文件与配套测试：
- Text：`CharClassKernels`、`LineSliceKernels`、`Utf8ValidateKernels`、`WordScanKernels`、`QuoteScanKernels`、`NumberFormatKernels`、`EscapeScanKernels`、`ColumnLayoutKernels`
- Algorithms：`KadaneKernels`、`TwoPointerKernels`、`PrefixHashKernels`、`HeapSelectKernels`、`BitTrickKernels`、`RotateKernels`、`RunLengthKernels`、`IntervalKernels`、`GridScanKernels`、`PartitionKernels`
- Collections：`FlatSetKernels`、`DenseQueueKernels`、`BlockBitsetKernels`、`SmallMapKernels`、`PriorityRingKernels`、`IndexPoolKernels`
- Serialization：`VarintStreamKernels`、`HexStreamKernels`、`CrcTableKernels`、`JsonTokenKernels`
- Data：`ColumnScanKernels`、`BucketStatsKernels`、`MatrixTransposeKernels`、`RowCodecsKernels`
- Net：`HeaderMapKernels`、`UrlDecodeKernels`、`IpPrefixKernels`、`PortListKernels`
- IO：`PathSplitKernels`、`LineFeedKernels`、`WildcardKernels`、`BufferViewKernels`
- Runtime：`ClockMathKernels`、`SpinBackoffKernels`、`BitsetPackKernels`
- Diagnostics：`TallyKernels`、`RollingMetricKernels`
- Cryptography：`DigestMixKernels`、`Base64StreamKernels`、`XorFoldKernels`
- CodeDom：`IdentifierScanKernels`；Formats：`MagicScanKernels`
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

### 第 1902-1951 批：五十轮格式、文本、协议与编码扩充
新增 50 个多方法解析/编解码/工具头与配套测试：
- Formats：`SquashFsHeader`、`CramfsSuperblock`、`Jffs2Node`、`Lz4BlockHeader`、`ZstdBlockHeader`、`Bzip2StreamHeader`、`XzStreamHeader`、`GzipHeaderParse`、`RpmLeadHeader`、`WimHeader`、`VhdFooter`、`Qcow2Header`、`VmdkHeader`、`Iso9660Pvd`、`Ext4FsSuperblock`、`BtrfsSuperblock`、`NtfsVolumeHeader`、`GptPartitionHeader`
- Text：`TextJustify`、`ReadingTime`、`LineDiffStat`、`Utf16Surrogate`、`Utf8Boundary`、`WordCensor`
- Net：`CookieList`、`HttpRangeHeader`、`ContentDisposition`、`HttpDateEpoch`、`UrlPathNormalize`
- Serialization：`BitWriterLite`、`QuotedPrintableCodec`、`Utf16LeCodec`、`XmlEscapeCodec`、`CsvWriterLite`
- Data：`GroupIndices`、`OutlierFilter`、`OneHotEncoder`、`ReservoirSampleKernels`
- IO：`NumberedLines`、`TempNameGen`、`PathListSplitter`
- Runtime：`TimeZoneOffsetParse`、`TickConverter`、`RangeListParse`
- Diagnostics：`SampleSummary`、`DurationBuckets`；Cryptography：`XteaBlock`、`ModularArithmetic`
- CodeDom：`PreprocessorDirective`；Scripting：`BytecodeWord`
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

### 第 1852-1901 批：五十轮性能优化内核套件
围绕 Text、Algorithms、Collections、Serialization、Data、Net、IO、Runtime、Diagnostics、Cryptography、CodeDom、Formats 新增 50 个多方法性能内核头文件与配套测试：
- Text：`WhitespaceKernels`、`AsciiCaseKernels`、`Utf8ScanKernels`、`LineScanKernels`、`HexKernels`、`NumberScanKernels`
- Algorithms：`ArrayStatsKernels`、`SortKernels`、`BinarySearchKernels`、`BitKernels`、`SlidingStatsKernels`、`MatrixKernels`、`DistanceKernels`、`PrefixKernels`、`CompressionKernels`、`RangeKernels`、`SequenceKernels`、`HeapKernels`
- Collections：`BitsetKernels`、`RingBufferKernels`、`IntMapKernels`、`ByteHistogramKernels`、`RangeSetKernels`
- Serialization：`VarintKernels`、`Base64Kernels`、`ChecksumKernels`、`JsonEscapeKernels`
- Data：`MatrixStatsKernels`、`TableFilterKernels`、`BinKernels`、`VectorOpsKernels`
- Net：`Ipv4Kernels`、`HttpHeaderKernels`、`UrlScanKernels`、`MacKernels`
- IO：`PathScanKernels`、`LineEndingKernels`、`PathMatchKernels`、`StreamScanKernels`
- Runtime：`VersionKernels`、`TimeFormatKernels`、`BitfieldKernels`
- Diagnostics：`StopwatchKernels`、`LogFormatKernels`、`HistogramKernels`
- Cryptography：`HashMixKernels`、`Base32Kernels`、`XorStreamKernels`
- CodeDom：`TokenScanKernels`；Formats：`HeaderReadKernels`
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

## 2026-12-23

### 第 1752-1851 批：五十批序列与堆排序内核 + 五十批棋谱、构建与媒体容器解析

性能侧这一轮转向"序列改写"：极值定位、区间重叠与合并、去重/压缩、索引收集与散播、
块反转与旋转、模式填充与跨步拷贝、交织/解交织、就地前缀和与差分、滑窗统计与 EMA、
选择与部分排序、堆操作、二分边界族、向量范数与相似度；全部零分配、可用 SIMD 自动向量化。
格式侧补上棋谱（PGN/FEN/SAN）、生物信息文本（VCF/Stockholm/PHYLIP/Clustal/taxonomy）、
各类锁文件与构建描述（go.sum、Cargo/Gemfile/Pipfile/composer/pnpm 锁、.ninja_log、Makefile、
meson、Bazel）、文本与图像容器（RTF/DjVu/CHM/PSD/XCF/DDS/KTX2/PKM/ASTC/HEIF/AVIF/JXL）、
音频容器（CAF/AIFF/AU/IT/Matroska），以及密钥与地址编码（PEM/OpenSSH/PGP/JWK/LDIF/iCal、
Hashids/Sqids、比特币/Monero/Stellar、UUIDv7/Timeflake/ShortUUID）。

- `Algorithms`（50）：`ArgMinMaxFast`、`MinMaxAbsFast`、`RangeOverlapFast`、`IntervalMergeInPlace`、
  `SortedDedupFast`、`StableCompactFast`、`GatherIndicesFast`、`ScatterIndicesFast`、
  `ReverseBlocksFast`、`BlockSwapFast`、`PatternFillFast`、`RepeatBlockFast`、`CopyStridedFast`、
  `Interleave2Fast`、`Deinterleave2Fast`、`PrefixSumInPlace`、`SuffixMaxInPlace`、`PrefixMinInPlace`、
  `RunningMaxScan`、`WindowSumFast`、`WindowVarianceFast`、`EmaFast`、`Median3Fast`、`Median5Fast`、
  `PartialSortFast`、`InsertionSortRange`、`SiftUpFast`、`SiftDownArrayFast`、`BuildHeapFast`、
  `MergeIntoBuffer`、`BinarySearchLastFast`、`LowerBoundExFast`、`UpperBoundExFast`、`EqualRangeFast`、
  `CountInRangeFast`、`RangeAddFast`、`DifferenceInPlace`、`CumProdFast`、`DotProductBlocks`、
  `NormL1Fast`、`NormL2Fast`、`CosineSimilarityFast`、`JaccardBitsFast`、`HammingSetFast`、
  `QuantileRankFast`、`WeightedSumFast`、`AffineBlocks`、`ClampBlocksFast`、`SignCopyFast`、
  `AbsDiffBlocksFast`。
- `Formats`（50）：`PgnMoveText`、`FenPosition`、`SanMoveParse`、`VcfHeader`、`StockholmAlignment`、
  `PhylipDistance`、`ClustalAlignment`、`NcbiTaxonLineage`、`GoSumFile`、`CargoLockFile`、
  `GemfileLock`、`PackageLockJson`、`PipfileLock`、`ComposerLock`、`PnpmLockYaml`、`NinjaLogEntry`、
  `MakefileTarget`、`MesonBuildOption`、`BazelWorkspace`、`RtfHeader`、`DjvuHeader`、`ChmHeader`、
  `PsdHeader`、`XcfHeader`、`DdsHeader`、`Ktx2Header`、`PkmHeader`、`AstcHeader`、`HeifBoxHeader`、
  `AvifConfig`、`JxlHeader`、`CafInfoChunk`、`AiffHeader`、`AuSampleFormat`、`ItModule`、
  `MatroskaEbml`、`PemLabelParse`、`OpenSshKey`、`PgpArmorBody`、`JwkKey`、`LdifChangeRecord`、
  `IcalProperty`、`HashidsDecode`、`SqidsCodec`、`BitcoinAddressCodec`、`MoneroAddressCodec`、
  `StellarAddressCodec`、`UuidV7Extract`、`TimeflakeParse`、`ShortUuidParse`。

验证：定向套件 2137 项检查全通过；全量 89497 项检查、6 项环境基线失败（IO 临时目录）；
XmlDoc 65865 块 0 非法；ApiDoc 53441 个公开符号 100% 文档化；站点重建完成。

### 第 1652-1751 批：五十批性能内核 + 五十批编码、图形与协议解析

性能侧这一轮聚焦"位与字节原语 → 校验和 → 像素与色彩 → 采样与窗函数 → 声道与动态处理"，
把图像、音频两条数据通路的常用算子补成可直接调用的零分配函数；格式侧转向
金融与地理编码（ISIN/CUSIP/SEDOL/LEI/MIC/FIGI/BIC、ICD-10/LOINC、geohash/Plus Code/WKT/Shapefile）、
字体与归档、网络协议（BGP/OSPF/VRRP/ICMPv6/PTP）、数据库与消息中间件（MySQL/PostgreSQL/memcached/
MQTT/AMQP/STOMP/QUIC）、科研数据（FITS/NetCDF/HDF5/PDB/mmCIF/GFF3/SAM/Newick）与 Web 元数据。

- `Algorithms`（50）：位与字节原语 `HammingDistanceFast`、`ReverseBitsFast`、`SwapEndianBlocks`、
  `BitSpreadFast`、`BitGatherFast`、`SwapNibblesFast`、`BitPlaneExtract`、`BitPlaneInsert`；
  整数取整 `NextPowerOfTwoFast`、`AlignUpFast`、`AlignDownFast`、`ModPow2Fast`；
  定点与编码 `MulShiftFast`、`FixedPointMulFast`、`BcdEncodeFast`、`BcdDecodeFast`；
  校验和 `Fletcher16Fast`、`Fletcher32Fast`、`Adler32CombineFast`、`XorChecksumFast`；
  像素与色彩 `Rgb565ToRgb888`、`Rgb888ToRgb565`、`RgbaPremultiplyFast`、`AlphaBlendFast`、
  `YuvToRgbFast`、`RgbToYuvFast`、`LumaFast`、`ContrastStretch`、`ThresholdFast`、`HistogramCdfFast`；
  图像算子 `BoxBlurRowFast`、`SobelMagnitudeFast`、`BilinearSampleFast`、`NearestSampleFast`、
  `WrapIndexFast`、`ClampIndexFast`、`ReflectIndexFast`；音频分析 `WindowHammingFast`、`WindowHannFast`、
  `GoertzelFast`、`DftMagFast`；重采样与声道 `ResampleLinearFast`、`DownsampleAverageFast`、
  `UpsampleLinearFast`、`MixdownMonoFast`、`InterleaveChannelsFast`、`DeinterleaveChannelsFast`；
  动态处理 `SoftClipFast`、`DitherFast`、`DbToLinearFast`。
- `Formats`（50）：金融与编码 `SwiftMt103`、`Iso20022Header`、`IsinCode`、`CusipCode`、`SedolCode`、
  `LeiCode`、`MicCode`、`FigiCode`、`BicCode`、`Icd10Code`、`LoincCode`；地理 `GeohashCode`、
  `OpenLocationCode`、`WktGeometry`、`ShapefileHeader`、`GeoTiffTag`、`EsriPrjText`；
  字体与归档 `Woff2Header`、`OpenTypeTable`、`ArjHeader`；网络协议 `BgpAttributePath`、`OspfHeader`、
  `VrrpHeader`、`Icmpv6Header`、`PtpTimestamp`、`RadiusAttributeValue`；数据库与中间件 `MysqlPacket`、
  `PostgresStartup`、`MemcachedFrame`、`OciManifest`、`DockerManifestList`、`MqttTopicMatch`、
  `AmqpProtocolHeader`、`StompFrame`、`QuicVarintCodec`；科研数据 `FitsCardImage`、`NetcdfHeader`、
  `Hdf5Signature`、`PdbHeader`、`CifHeader`、`Gff3Record`、`SamHeader`、`NewickTree`；
  Web 元数据 `NcxToc`、`IiifManifest`、`HtmlMetaTags`、`SitemapUrlSet`、`JsonFeedDoc`、`SvgViewBox`、
  `CpeMatch`。

验证：定向套件 2119 项检查全通过；全量 88091 项检查、6 项环境基线失败（IO 临时目录）；
XmlDoc 65046 块 0 非法；ApiDoc 52676 个公开符号 100% 文档化；站点重建完成。

### 第 1552-1651 批：五十批性能内核 + 五十批格式与标识符解析

本轮先把性能侧补齐到"位运算 → 随机数/哈希 → 音频度量 → 矩阵/几何 → 文本"五条链路，
再将格式侧扩展到音频/图像/视频容器、乐谱与字幕、引文与元数据、HTTP 头、以及各类地址与标识符。
新增 100 个头文件（性能 47 个 `Algorithms` + 3 个 `Text`，格式 50 个 `Formats`），
全部 header-only、零分配、缓冲由调用方提供，每个公开符号都带完整 XML 文档。

- `Algorithms`（47）：批量绝对值/取负、符号掩码与符号位打包（`AbsArrayFast`、`NegateArrayFast`、
  `SignMaskBuild`、`CountSignChanges`、`CompressSignsFast`）；半字节打包解包与位交错/解交错
  （`NibblePackFast`、`NibbleUnpackFast`、`BitInterleaveFast`、`BitDeinterleaveFast`）；
  Morton 编解码、格雷码编解码、批量循环移位、奇偶折叠（`MortonEncodeFast`、`MortonDecodeFast`、
  `GrayEncodeFast`、`GrayDecodeFast`、`BitRotateBlocks`、`ParityFoldFast`）；伪随机与混合函数
  （`XorShiftFast`、`PcgNextFast`、`XoshiroNextFast`、`Murmur3MixFast`、`SipRoundFast`、
  `RollingHashFast`、`ZobristHashFast`）；图像/音频度量（`SumOfSquaresDiff`、`MeanAbsoluteDiff`、
  `RmsFast`、`PeakDetectFast`、`ZeroCrossingCount`、`EnvelopeFollowFast`）；音频处理
  （`QuantizeFast`、`LinearToDbFast`、`StereoMixFast`、`FadeGainFast`）；矩阵批处理
  （`MatrixTraceFast`、`MatrixAddFast`、`MatrixScaleFast`、`MatrixRowSumFast`、`MatrixColSumFast`、
  `MatrixNormFast`、`MatrixTransposeInPlace`）；几何与插值（`DistanceSqFast`、`BoundingBoxScan`、
  `TriangleAreaFast`、`PerpendicularDistance`、`BezierEvalFast`、`LerpBlocks`、`SmoothstepBlocks`、
  `EaseInOutFast`）。
- `Text`（3）：`WordCountFast`（空白分词计数与最长词）、`SentenceSplitFast`（终止符驱动的句子区间）、
  `HexDumpTextFast`（偏移 + 大写十六进制 + 换行，容量不足按整行截断）。后者与 `Serialization`
  域的同名工具语义不同，故以 `Text` 前缀区分，避免聚合头下二义。
- `Formats`（50）：音频容器头 `MpegAudioFrame`、`OpusHeadParser`、`SpeexHeader`、`AmrHeader`、
  `VocHeader`；图像头 `SgiImageParser`、`XbmImage`、`RadianceHdr`、`FarbfeldImageParser`、
  `DpxHeader`、`OpenExrHeader`、`Jbig2Header`、`Jp2Codestream`；视频/容器 `AviHeader`、`OgvPage`；
  乐谱与字幕 `TtmlSubtitles`、`MusicXmlScore`、`AbcNotation`、`ChordProFile`、`TcxActivity`、`FitFile`；
  书目与元数据 `MarcRecord`、`ModsXml`、`DublinCoreXml`、`RisCitation`、`EndNoteEnw`、`CslJson`、
  `ComicInfoXml`；HTTP 与 MIME `MultipartFormData`、`MimeEncodedWord`、`SetCookieHeader`、
  `WwwAuthenticateHeader`、`LinkHeader`、`AcceptHeader`、`UserAgentParse`；地址与标识符 `CidrRange`、
  `NanoidGen`、`UlidGen`、`KsuidParse`、`Bech32Address`、`EthereumAddress`、`TorOnionAddress`、
  `Ed2kLink`、`GopherUrl`、`XmppJid`、`LdapDn`、`SpdxLicense`、`CycloneDxJson`、`PurlSpec`、`CpeName`。

验证：定向套件 2058 项检查全通过；全量 86732 项检查、6 项环境基线失败（IO 临时目录）；
XmlDoc 64241 块 0 非法；ApiDoc 51921 个公开符号 100% 文档化；站点重建完成。

### 第 1532-1551 批：十批检索/索引结构 + 十批音频与结构化文本

在上一轮基础上继续加密两类能力：检索类补齐插值/指数/斐波那契/跳跃/哨兵等不同访问模式，
并补上并查集、树状数组、线段树与单调队列这四个常用索引结构（全部使用调用方缓冲，零分配）；
格式侧补 WavPack / Monkey's Audio / S3M / XM 的容器头与 ID3v1 尾标签，
以及 JSON-LD、微数据、SRT 时间轴、YAML、TOML 的只读扫描。

- `Algorithms`（10）：`TernarySearchLite`（三分收缩，谷/峰两种极值）、`InterpolationSearchLite`（按值比例定位）、
  `ExponentialSearchFast`（倍增框定 + 二分，含下界）、`FibonacciSearchLite`（加减法划分）、
  `JumpSearchLite`（√n 跳跃）、`SentinelLinearSearch`（哨兵槽免边界判断）、
  `UnionFindFast`（路径减半 + 按秩合并）、`FenwickTreeLite`（点更新 / 前缀和 / 前缀下界）、
  `SegmentTreeLite`（迭代式区间最小值）、`MinQueueFast`（单调队列滑窗最小/最大）。
- `Formats`（10）：`WavPackHeader`、`MonkeyAudioHeader`、`S3mModule`、`XmModule`、`Id3v1Tag`、
  `JsonLdItem`（@graph / 数组 / 单对象三种入口）、`MicrodataItem`（itemscope/itemprop 抽取）、
  `SrtTimes`（cue 分块 + 毫秒时间戳换算）、`YamlDump`（缩进键值与列表项）、`TomlTable`（表头与键值，引号内 # 不截断）。

### 第 1432-1531 批：五十批性能内核 + 五十批格式解析

性能批次继续把热点循环拆成可预测的常数因子改进，全部零分配、缓冲由调用方提供；
格式批次补齐文本协议、媒体容器与可执行文件头的只读解析，统一返回布尔结果并可选错误说明。

- `Algorithms`（41）：`SumUInt64Fast`（四路展开求和）、`MinMaxPairScan`（1.5n 次比较的极值）、
  `CountLessThanFast`（无分支计数）、`LowerBoundBranchless` / `UpperBoundBranchless`（无分支二分）、
  `BinarySearchLite`（三路比较 + 插入点）、`CopyOverlapFast`（重叠方向判定）、
  `CompareBlocksFast`（无符号字节字典序）、`HashBlocksFast`（分块混合 + splitmix 收尾）、
  `XorBlocksFast` / `AddBlocksFast` / `MulAddBlocksFast`（按块异或、加减饱和、AXPY）、
  `SumSquaresFast`（平方和/绝对值和/内积）、`VarianceOnePassFast`（Welford）、
  `CrossCorrelationFast`（归一化互相关与最佳滞后）、`MovingSumFast`（滑动窗口和/均值）、
  `MovingAverageFixed`（整数滑动平均与移位平滑）、`PrefixXorScan` / `SuffixSumScan`（前缀异或、后缀和）、
  `ArgMinScan` / `ArgMaxScan`（首/末极值下标）、`TopKSelect`（有界收集）、
  `MedianOfMediansLite`（线性选主元）、`QuickSelectLite`（三路快速选择）、
  `InsertionSortSmall` / `ShellSortGaps` / `CombSortLite` / `BinaryInsertionSort`（小数组排序族）、
  `MergeSortedInPlace`（二分 + 旋转原地归并）、`CountingSortBytes`（字节计数排序）、
  `RadixSortU32Lite`（基 256 基数排序）、`BucketHistogram`（高比特分桶与分位桶）、
  `StablePartitionLite`（两遍稳定划分）、`ThreeWayPartition` / `DutchFlagSort`（三值分组）、
  `HeapifyFast` / `SiftDownRange` / `KthSmallestHeap`（O(n) 建堆、区间下沉、定长堆选择）、
  `GcdBulkFast`（二进制 GCD 批量归约）、`SparseIndexOfFast`（非零下标与就地压缩）、
  `FloatUlpCompare`（ULP 距离与相邻值）。
- `Text`（9）：`ReverseWordsFast`（整体+单词双翻转）、`TrimWhitespaceFast`（边界而非拷贝）、
  `TabExpandFast`（按制表位展开）、`EscapeCountFast`（先数后写）、`Utf8ValidatorFast`（拒绝过长编码/代理区）、
  `Utf8LengthFast`（首字节判长与安全截断）、`BracketDepthScan`（配对与最大深度）、
  `IndentProfileScan`（缩进宽度画像）、`CaseFoldHashFast`（大小写不敏感哈希）。
- `Formats`（50）：`CssStylesheetMini`、`IcalendarRrule`、`VcardContact`、`AssSubtitles`、`WebvttSubtitles`、
  `PlaylistM3u`、`PlsTrackList`、`AsxPlaylist`、`RssAtomFeed`、`OpmlOutlineParser`、`HumansTxt`、`AdsTxt`、
  `NetscapeCookies`、`WarcHeaderRecord`、`HarArchive`、`HlsPlaylist`、`OpenGraphTags`、`Id3v2Tag`、
  `VorbisComment`、`GltfJson`、`ColladaXml`、`X3dScene`；二进制侧补 `PcapGlobalHeader`、`PcapngBlock`、
  `ElfHeader`、`MachOHeader`、`TarHeader`、`CpioHeaderParser`、`Zip64Extra`、`GzipHeader`、`XzHeader`、
  `ZstdFrameHeader`、`Lz4FrameHeader`、`BrotliStreamHeader`、`IsoBmffBox`、`WavRiffChunk`、`AiffChunk`、
  `AuFileHeader`、`MidiFileHeader`、`ModTrackerHeader`、`FlacMetadataBlock`、`DicomHeader`、`PnmHeader`、
  `BmpFileHeader`、`TgaFileHeader`、`IcoHeader`、`WebpChunk`、`JpegMarkerSegment`、`GifHeader`、`PropertiesFile`。

验证：`ASL_TEST_ONLY='Round14,Round15'` 定向套件通过；`build.sh check` 头文件自包含与文档闸口全部通过。

### 第 1232-1281 批：五十批性能优化（查表内核 / 位运算 / 批量路径）
本轮集中做性能：每个模块只做一件事，但都给出可预测的常数因子改进。

- `Algorithms`：`IsqrtLite`（逐位开方，无浮点）、`PopCountTable`（256 项查表）、
  `ClzCtzFast`（半字二分计数）、`Log2FloorFast`（无除法 floor/ceil(log2)）、
  `DivModBatch`（固定除数批量商余 + 对齐）、`ModeCountFast`（计数数组众数）、
  `MatrixTransposeBlocked`（16x16 分块转置）、`FibonacciFast`（快速倍增，含模乘倍增）、
  `ModInverseFast`（迭代扩展欧几里得）、`SieveWheelFast`（6k±1 轮式筛）、
  `PrefixProductMod`（模前缀积与 O(1) 区间积）、`RotateArrayFast`（三次反转旋转）。
- `Text`：`AsciiLowerTable`（256 项小写表）、`WhitespaceMaskScan`（4x64 位空白掩码）、
  `HexEncodeTable`（半字节直映射）、`DecimalPairTable`（两位一组整数格式化）、
  `SpaceCollapseScan`（就地空白折叠）、`DelimiterScan`（零拷贝切分偏移）、
  `NewlineCountScan`（单遍行数与 CR/LF/CRLF 统计）。
- `Buffers`：`CopySmallFast`（1/2/4/8 字节定长复制分派）、`FillPatternFast`（周期模式填充）、
  `CompareBytesFast`（字宽公共前缀 + 首差异定位）、`ZeroRegionsFast`（多区间清零与合并）。
- `Collections`：`BitCountWordsFast`（SWAR 位计数与前缀和）、`NextSetBitFast`（字跳过置位查找）、
  `SiftHoleFast`（堆挖洞式调整）、`BinarySearchBounds`（下界/上界二分）、
  `InsertionSortLite`（二分定位插入排序）、`SmallMapLinear`（无分配线性探测映射）。
- `Cryptography`：`XorBytesFast`（8 字节字异或与掩码循环）、`Crc32Combine`（GF(2) 矩阵幂拼接）、
  `CtCompareBytes`（常量时间比较与掩码选择）。
- `Net`：`HeaderNameLookup`（长度分派的常见头名识别）、`HttpMethodClassify`（方法安全/幂等/有体分类）、
  `UrlSchemeScan`（方案/主机/路径/查询单遍定位）。
- `Serialization`：`Utf8SequenceLength`（首字节长度判定与序列校验）、
  `VarintSizeTable`（LEB128 长度上界与批量编解码）。
- `IO`：`PathSegmentScan`（段偏移 + `..` 折叠 + 深度）、`ExtensionLookup`（扩展名分类）。
- `Mathematics`：`KahanSum`（Neumaier 补偿求和）、`DotProductFast`（4 路展开点积与余弦）、
  `MatVecRowFast`（行主序矩阵乘向量）、`SqrtApproxFast`（魔数初值 + 牛顿）、
  `SinCosTableLookup`（256 项表 + 线性插值）、`ExpApproxFast`（拆分整数部分 + 泰勒）。
- `Diagnostics`：`HistogramBucketIndex`（2 的幂分桶与分位定位）、`EwmaFast`（无状态 EWMA）。
- `Runtime`：`ClockTickConvert`（整数 muldiv 防溢出换算）、`ByteOrderDetect`（运行期字节序探测与转换）。
- `Compression`：`VarintBulkEncode`（容量预检的整批 varint 编解码）。

### 第 1282-1331 批：五十批格式 / 协议 / 工程文件扩充
- 生物与订阅：`GenBankFlat`、`SwissProtFlat`、`AtomFeed`、`Rss20Feed`、`EpubOpf`。
- 图形与制造：`SvgPathData`、`DxfLite`、`Gcode`、`ProtoTextFormat`。
- 包与工程：`RpmHeader`、`LnkShortcut`、`DicomTag`、`ManifestJar`、`CmakeLists`、
  `PkgConfigFile`、`HclLite`、`DockerfileInstr`、`GitAttributes`、`KnownHosts`、
  `NpmPackageJson`、`MavenPom`、`SlnProject`、`VcxprojFile`。
- 音视频：`OggOpus`、`Mp4BoxTree`、`AdtsAac`、`WebpImage`、`JxlCodestream`、`AvifContainer`。
- 压缩与归档：`ZstdFrame`、`XzStream`、`Bzip2Header`、`LzmaAlone`、`SevenZipHeader`、
  `RarHeader`、`CabHeader`、`TarPax`、`Zip64`。
- 文件系统与文档：`Iso9660`、`SquashFsSuper`、`Ext4Superblock`、`NtfsBootSector`、
  `FatBootSector`、`GptHeader`、`MbrPartition`、`PdfXref`、`WasmModuleHeader`、
  `JsonWebKey`、`JsoncStrip`。

新增文件全部接入 `ASL/ASL.h`、`build.sh` 的 MODULE_HEADERS 清单与测试套件；
同时把 `Collections/Collections.h`、`Algorithms/Algorithms.h` 中未加编译器分支的 `__builtin_*` 改为 `BitOperations` 可移植调用（MSVC `/W4` 构建恢复），并修掉 `Collections/Collections.h` 与 `Compression/Compression.h` 中的自包含
`#include`（以主文件方式做语法检查时会重复定义）。

### 第 1332-1381 批：五十批性能优化（算术内核 / 位图 / 扫描器）
- `Algorithms`：`SqrtRemFast`（取根同时给出余数）、`TrailingOnesScan`（尾部 1 计数与掩码）、
  `BitReverseTable`（查表位反转）、`MulDivWide`（32 位肢拼 128 位 muldiv）、`SaturatingMath`
  （饱和加减乘）、`RangeMinQueryLite`（稀疏表 RMQ，缓冲由调用方提供）、`PrefixMaxScan`、
  `TwoPassPartition`（稳定二分区）、`NthElementLite`（三路划分快速选择）、
  `RunLengthCountFast`（游程统计）、`SlidingMaxDeque`（单调队列滑窗最值）。
- `Text`：`AsciiDigitTable`（解析含溢出检查）、`CharFrequencyScan`（256 桶频次）、
  `WordBoundaryScan`、`LineStartsScan`（行首表 + 二分定位）、`QuoteScanFast`（转义感知）、
  `CommonPrefixScan`、`SuffixMatchScan`。
- `Buffers`：`ByteSwapBlocks`、`ExpandBitsFast`、`PackBitsFast`、`MemRotateBlocks`。
- `Collections`：`BitSetUnionFast`（字级并/交/差）、`RankIndexFast`（rank/select 块索引）、
  `HeapPushPopFast`（替换根 / 压入即弹出）、`DedupAdjacentFast`、`RangeAccumulateFast`
  （差分数组）、`CircularShiftLite`（环形跨度）。
- `Cryptography`：`Fnv1a64Fast`、`Mix64`（splitmix64 雪崩）、`Crc16CcittFast`、`Crc8TableFast`。
- `Net`：`HttpDateParseFast`（IMF-fixdate 定长解析）、`QueryKeyScan`（键值零拷贝定位）、
  `HostHeaderScan`（IPv6 方括号与端口）、`StatusLineSplit`。
- `Serialization`：`VarintZigZagFast`、`HexParseFast`、`Utf8EncodeTable`、`Base64DecodeTable`。
- `IO`：`PathCompareFast`（分隔符/大小写归一）、`FileNameHashFast`。
- `Mathematics`：`PolyEvalFast`（Horner 与导数）、`MatrixRowMaxFast`、`NormalizeVectorFast`、
  `ClampArrayFast`。
- `Diagnostics`：`SampleDownFast`（保端点降采样）、`PercentileFromSorted`（线性插值分位）。
- `Runtime`：`IdHashFast`。`Compression`：`DeltaZigZagBulk`（差值 + zigzag + varint）。

### 第 1382-1431 批：五十批格式 / 协议 / 构建与文本扩充
- 订阅与清单：`JsonFeed`、`DashManifest`、`WebAppManifest`、`NuspecManifest`、
  `JwtClaims`（Base64URL 解码 + 声明读取）。
- 构建与工程：`GoModFile`、`GradleDependencies`、`BazelBuildFile`、`NinjaBuildFile`、
  `MesonBuildFile`、`HtaccessRules`、`SqlMigrationName`。
- 安全与 URI：`SecurityTxt`、`SpfRecord`、`DmarcRecord`、`SshPublicKey`、`PgpArmor`、
  `OidRegistry`、`TelUri`、`GeoUri`、`MagnetLink`、`DataUri`。
- 时间与文本：`YamlFrontMatter`、`LatexCommand`、`KeepChangelog`、`ConventionalCommit`、
  `CronNextRun`、`Iso8601Period`、`Rfc3339Time`、`SmpteTimecode`、`MidiTempo`、
  `CsvColumnType`、`CborDiagnostic`。
- 音视频与容器：`SbvSubtitles`、`ApngChunks`、`Av1Sequence`、`Vp9Frame`、`H264Nal`、
  `MatroskaVint`、`IffChunk`、`CafChunk`、`OggVorbis`、`FlacFrame`。
- Markdown：`MarkdownTable`、`MarkdownTaskList`、`MarkdownHeadingTree`、`MarkdownLinkRef`、
  `MarkdownCodeFence`、`MarkdownFootnote`、`MarkdownBlockQuote`。

新增文件全部接入 `ASL/ASL.h`、`build.sh` 的 MODULE_HEADERS 清单与测试套件。

## 2026-12-22

### 第 1188-1231 批：既有模块性能优化与 Bug 修复 + 三十批扩充
既有模块性能优化与 Bug 修复（第 1188-1201 批）：
- 第 1188 批 `Text/WordFrequency`：词频统计由 O(n²) 线性查表改为开放寻址哈希计数，TopK 改用 partial_sort。
- 第 1189 批 `Data/MostFrequent`：众数统计由 O(n²) 双重扫描改为排序归并 O(n log n)，并列取较小值。
- 第 1190 批 `Algorithms/Search`：修复 Rabin-Karp 首窗口哈希命中未逐字符确认导致的碰撞误报。
- 第 1191 批 `Text/DisplayWidth`：显示宽度计算增加 ASCII 快路径，避免逐字节 UTF-8 解码。
- 第 1192 批 `Collections/IntValueIndex`：整数键索引由线性查找改为开放寻址哈希（期望 O(1)），保持插入顺序。
- 第 1193 批 `Collections/RangeCompressor`：修复相邻判断中 `Int64` 加一溢出的未定义行为。
- 第 1194 批 `Collections/MergeAdjacentRanges`：修复 `Int32` 区间右端加一溢出导致的漏归并。
- 第 1195 批 `CodeDom/UsingDirectiveSort`：去除 256 行固定缓冲上限，改用动态数组避免超长输入截断。
- 第 1196 批 `Text/LineReverse`：去除 256 行固定缓冲上限，改为零分配反向扫描。
- 第 1197 批 `Net/UrlQueryHasKey`：修复空键匹配尾部空片段的问题。
- 第 1198 批 `Text/BracketBalance`：补全注释忽略逻辑，并用动态栈移除 256 层深度限制。
- 第 1199 批 `Net/ContentTypeParse`：修复参数键与等号间含空白时被跳过，以及重复 charset 拼接的问题。
- 第 1200 批 `Formats/KvLine`：修复键名含 NUL 时未拒绝的问题。
- 第 1201 批 `Serialization/CsvLineSplit`：未闭合引号返回失败并清零输出计数。

新增 30 个独立工具头与配套测试（第 1202-1231 批）：
- `Algorithms`：`GcdLcm`（最大公约数与最小公倍数）、`IntPower`（整数幂与溢出检测）、`RangeSum`（前缀和构建与区间求和）、`IsPrime`（试除法素性判定）
- `CodeDom`：`StripLineComment`（剥离行尾注释）、`CamelToSnake`（驼峰转 snake_case）
- `Collections`：`BitsetRangeOps`（位图区间置位/清零/计数）、`RingIndex`（环形下标推进）、`BinaryHeapOps`（二叉堆下沉与建堆）
- `Cryptography`：`RotateBits`（整数位循环旋转）、`ParityCheck`（奇偶校验位计算）
- `Data`：`RowMean`（矩阵行均值）、`ColumnMinMax`（矩阵列极值）
- `Diagnostics`：`LogLevelParse`（日志级别名称解析）、`MetricDelta`（计数器样本增量计算）
- `Formats`：`CsvRecordCount`（CSV 记录数统计）、`SemverBump`（SemVer 版本号递增）
- `IO`：`PathNormalizeSlashes`（路径分隔符归一化）、`FileNameOnly`（路径末段文件名提取）
- `Net`：`HttpFieldSplit`（HTTP 头字段拆分）、`UrlPercentDecode`（URL 百分号解码）
- `Runtime`：`DurationParseLite`（时长文本解析为毫秒）、`ByteSwapLite`（字节序翻转工具）
- `Serialization`：`UInt32BigEndian`（32 位大端读写）、`HexDecodeBytes`（十六进制文本解码为字节）
- `Text`：`StripAffix`（前后缀剥离）、`AlternatingCase`（交替大小写转换）、`PadLeft`（左侧填充到指定宽度）、`CountChar`（指定字符出现次数统计）、`EscapeBackslash`（反斜杠双写转义）
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

## 2026-12-21

### 第 1138-1187 批：五十批已有模块扩充与文档同步
清理本地历史 `.inl` 测试文件并新增 50 个独立工具头与配套测试（第 1138-1187 批），覆盖：
- `Algorithms`：`SortedInsertPosition`（有序数组插入位置）、`MaxSubarraySum`（最大子数组和）、`MinMaxPair`（一次遍历极值）、`MovingAverage`（定长滑动窗口均值）、`UniqueInPlace`（有序数组原地去重）、`NextPermutation`（下一个字典序排列）
- `CodeDom`：`BraceBalanceCheck`（源码花括号平衡校验）、`IdentifierValidate`（C 标识符合法性校验）
- `Collections`：`BitsetCount`（位图置位计数）、`RingShiftBytes`（字节数组循环移位）、`WindowRanges`（定长窗口区间划分）、`ConsecutiveGroups`（连续递增分组计数）、`PartitionIndex`（偶奇稳定分区）、`ByteHistogram`（字节频次直方图）
- `Cryptography`：`LuhnCheck`（Luhn 校验位验证）、`HexNibbleDecode`（十六进制半字节解码）、`Mix32`（32 位雪崩混合函数）、`Crc16`（CRC-16/CCITT-FALSE 校验）
- `Data`：`RowSum`（矩阵行和）、`ColumnMean`（矩阵列均值）、`DeterministicShuffle`（确定性 Fisher-Yates 洗牌）
- `Diagnostics`：`LogLevelName`（日志级别名称）、`PercentileRank`（有序样本百分位排名）、`RateFromCounts`（计数速率换算）
- `Formats`：`EnvLineParse`（.env 键值行解析）、`HostsLineParse`（hosts 映射行解析）
- `IO`：`PathExtension`（路径扩展名提取）、`StripTrailingSlash`（去除末尾路径分隔符）、`FileExtIs`（扩展名大小写不敏感匹配）、`PathIsAbsoluteLite`（绝对路径判定）
- `Net`：`UrlQueryHasKey`（查询串键存在检测）、`HttpVersionParse`（HTTP 版本解析）、`Ipv6BracketStrip`（IPv6 方括号剥离）、`HostPortSplit`（主机端口拆分）
- `Runtime`：`VersionCompareLite`（点分版本号比较）、`FormatMillis`（毫秒时长文本格式化）、`LeapYearCheck`（闰年与月份天数）
- `Scripting`：`RegisterNameFormat`（寄存器名格式化与解析）、`IntLiteralParse`（整数字面量解析）
- `Serialization`：`CsvLineSplit`（CSV 单行引号感知分割）、`UInt16BigEndian`（16 位大端字节读写）、`BoolTextParse`（布尔文本解析）、`LengthPrefixedString`（16 位长度前缀字符串编解码）
- `Text`：`AsciiWordCount`（ASCII 单词计数）、`CollapseWhitespace`（连续空白折叠）、`LineReverse`（行顺序反转）、`EllipsisMiddle`（中间省略截断）、`KebabCase`（kebab-case 命名转换）、`SwapCase`（ASCII 大小写互换）、`ContainsIgnoreCase`（忽略大小写子串包含）
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

### 第 1078-1137 批：六十批已有模块扩充与文档同步
新增 60 个独立工具头与配套测试（第 1078-1137 批），覆盖：
- `Algorithms`：`RotateRight`（区间右旋）、`MergeSorted`（有序区间归并）、`KthSmallest`（第 K 小元素）、`LongestRun`（最长连续等值段）、`CombinationNext`（等势组合位掩码递增）、`PrefixXor`（前缀异或）、`PalindromeCount`（回文子串计数）
- `CodeDom`：`UsingDirectiveSort`（using 指令排序）、`NamespaceDepth`（命名空间大括号深度）、`VerbatimStringEscape`（C# 逐字字符串转义）
- `Collections`：`FreeSlotBitset`（位图空闲槽分配）、`RoundRobinSelector`（轮询游标）、`SlidingWindowMin`（滑动窗口最小值）、`MergeAdjacentRanges`（相邻区间归并）、`PriorityBucketQueue`（优先级桶计数队列）、`FlattenIndex`（二维下标扁平化）
- `Cryptography`：`Fnv1a32`（FNV-1a 32 位哈希）、`Crc8`（CRC-8/SMBus 校验）、`XorFold32`（32 位字异或折叠校验）、`XorMaskApply`（循环密钥异或掩码）
- `Data`：`ColumnFilter`（定界行指定列提取）、`HistogramBins`（等宽直方图分桶）、`MostFrequent`（众数统计）、`RowMaskApply`（行掩码筛选）、`TableColumnCount`（表格最大列数检测）
- `Diagnostics`：`LogSampler`（周期日志采样）、`MetricSummary`（无符号样本概要统计）、`TraceIdFormat`（链路追踪 ID 格式化）、`SeverityThreshold`（日志级别阈值判定）
- `Formats`：`IniSectionParse`（INI 节头解析）、`KeyEqualsValue`（键值对行解析）
- `IO`：`PathDepth`（路径层级深度）、`ParentSegment`（父路径提取）、`LineEndingNormalize`（换行风格归一化）、`FileNameStem`（文件名主干提取）、`ByteSizeAlign`（字节对齐向上取整）
- `Net`：`ContentTypeParse`（Content-Type 头解析）、`UrlPortNormalize`（URL 默认端口归一化）、`Ipv4CidrMatch`（IPv4 CIDR 匹配）、`HttpRequestLine`（HTTP 请求行解析）、`CookieParse`（Cookie 首对解析）、`HttpStatusClass`（HTTP 状态码类别）
- `Runtime`：`TokenBucket`（令牌桶限流）、`SequenceId`（单调序列 ID）、`BackoffDelay`（指数退避延时）、`HexTimestamp`（十六进制时间戳格式化）
- `Scripting`：`ScriptConstantPool`（脚本常量池去重注册）
- `Serialization`：`ZigZagCodec`（ZigZag 有符号变长编码映射）、`HexDumpLine`（单行十六进制转储）、`TlvEncode`（单字节长度 TLV 编解码）、`CsvFieldEscape`（CSV 字段转义）、`VarintDecode`（无符号 LEB128 解码）
- `Text`：`AsciiCaseFold`（ASCII 大小写折叠）、`IndentBlock`（多行文本块缩进）、`LineColumnMap`（字节偏移到行列定位）、`PunctuationStrip`（ASCII 标点剔除）、`RunLengthEncode`（游程长度编码）、`QuoteAwareSplit`（引号感知首次分割）、`SnakeToCamel`（下划线命名转驼峰命名）、`SubsequenceMatch`（子序列匹配）
同步接入 `ASL/ASL.h`、`build.sh`、`Docs/Modules.md` 与逐符号网页。

### MITNC-1.0 许可定稿与第 1038–1077 批四十批扩充
- 将 `LICENSE` 更新为官方 **MIT + NO CLAUDE License (MITNC-1.0, SPDX: LicenseRef-MITNC-1.0)**：保留 MIT 使用/修改/分发/商用许可，排除 Anthropic 及其关联方、员工、Claude/Claude Code/ClaudeBot 等产品与自动化系统；独立第三方（含联网检索等其他非排除用途）不受限制。
- 新增第 1038–1077 批共 40 个头文件与测试，覆盖 Text、Algorithms、Net、Serialization、Data、Collections、IO、Runtime、Diagnostics、Cryptography、CodeDom、Scripting、Formats 十三个模块。
- `ASL/` 头文件总数调整为 1609（含 `Extension/` 共 1739）。

### CSV 分隔符检测
新增 `ASL/Formats/CsvDelimiterDetect.h`（CSV 分隔符检测），配套 `tests/Round1077.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 执行步数预算
新增 `ASL/Scripting/ExecutionBudget.h`（执行步数预算），配套 `tests/Round1076.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 文件头注释格式化
新增 `ASL/CodeDom/CommentHeaderFormat.h`（文件头注释格式化），配套 `tests/Round1075.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### #line 指令格式化
新增 `ASL/CodeDom/LineNumberDirective.h`（#line 指令格式化），配套 `tests/Round1074.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Jenkins one-at-a-time 哈希
新增 `ASL/Cryptography/JenkinsOneAtATime.h`（Jenkins one-at-a-time 哈希），配套 `tests/Round1073.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### DJB2 哈希
新增 `ASL/Cryptography/Djb2Hash.h`（DJB2 哈希），配套 `tests/Round1072.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 标签过滤
新增 `ASL/Diagnostics/TagFilter.h`（标签过滤），配套 `tests/Round1071.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 计数快照增量
新增 `ASL/Diagnostics/CounterSnapshot.h`（计数快照增量），配套 `tests/Round1070.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 哈希种子组合
新增 `ASL/Runtime/StringHashCombine.h`（哈希种子组合），配套 `tests/Round1069.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节序名称工具
新增 `ASL/Runtime/ByteOrderText.h`（字节序名称工具），配套 `tests/Round1068.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 行前缀添加
新增 `ASL/IO/LinePrefix.h`（行前缀添加），配套 `tests/Round1067.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 小写扩展名提取
新增 `ASL/IO/FileExtensionLower.h`（小写扩展名提取），配套 `tests/Round1066.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 路径分段
新增 `ASL/IO/PathSegments.h`（路径分段），配套 `tests/Round1065.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 整数键值索引
新增 `ASL/Collections/IntValueIndex.h`（整数键值索引），配套 `tests/Round1064.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定容整数栈
新增 `ASL/Collections/BoundedStack.h`（定容整数栈），配套 `tests/Round1063.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 固定范围桶计数
新增 `ASL/Collections/BucketCounter.h`（固定范围桶计数），配套 `tests/Round1062.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 整数范围压缩
新增 `ASL/Collections/RangeCompressor.h`（整数范围压缩），配套 `tests/Round1061.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 表格行去重
新增 `ASL/Data/TableDedup.h`（表格行去重），配套 `tests/Round1060.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 数据集切分
新增 `ASL/Data/DatasetSplit.h`（数据集切分），配套 `tests/Round1059.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 行掩码筛选
新增 `ASL/Data/MaskRows.h`（行掩码筛选），配套 `tests/Round1058.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 表格转置
新增 `ASL/Data/TableTranspose.h`（表格转置），配套 `tests/Round1057.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 引号字符串列表
新增 `ASL/Serialization/QuotedStringList.h`（引号字符串列表），配套 `tests/Round1056.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### UTF-8 码点写入
新增 `ASL/Serialization/Utf8CodePointWriter.h`（UTF-8 码点写入），配套 `tests/Round1055.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 十六进制整数文本
新增 `ASL/Serialization/HexInt.h`（十六进制整数文本），配套 `tests/Round1054.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Int32 数组小端编解码
新增 `ASL/Serialization/IntArrayCodec.h`（Int32 数组小端编解码），配套 `tests/Round1053.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 主机名标签校验
新增 `ASL/Net/HostLabelValidate.h`（主机名标签校验），配套 `tests/Round1052.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### X-Forwarded-For 提取
新增 `ASL/Net/HttpForwardedFor.h`（X-Forwarded-For 提取），配套 `tests/Round1051.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Bearer 头部工具
新增 `ASL/Net/HttpBearer.h`（Bearer 头部工具），配套 `tests/Round1050.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Cache-Control 解析
新增 `ASL/Net/HttpCacheControl.h`（Cache-Control 解析），配套 `tests/Round1049.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### URL 主机提取
新增 `ASL/Net/UrlHostExtract.h`（URL 主机提取），配套 `tests/Round1048.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 局部峰值定位
新增 `ASL/Algorithms/PeakElement.h`（局部峰值定位），配套 `tests/Round1047.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 单次交易最大利润
新增 `ASL/Algorithms/StockProfit.h`（单次交易最大利润），配套 `tests/Round1046.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 重复值检测
新增 `ASL/Algorithms/DuplicateDetect.h`（重复值检测），配套 `tests/Round1045.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 缺失整数查找
新增 `ASL/Algorithms/AbsentValue.h`（缺失整数查找），配套 `tests/Round1044.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 唯一奇数次元素
新增 `ASL/Algorithms/SingleNumber.h`（唯一奇数次元素），配套 `tests/Round1043.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### ROT13 变换
新增 `ASL/Text/CaesarRot13.h`（ROT13 变换），配套 `tests/Round1042.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 括号配对检查
新增 `ASL/Text/BracketBalance.h`（括号配对检查），配套 `tests/Round1041.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 词序反转
新增 `ASL/Text/ReverseWords.h`（词序反转），配套 `tests/Round1040.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 首字母缩写提取
新增 `ASL/Text/AcronymFormat.h`（首字母缩写提取），配套 `tests/Round1039.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 标题大小写转换
新增 `ASL/Text/TitleCase.h`（标题大小写转换），配套 `tests/Round1038.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 全部历史 Fast 头合并、第 998–1037 批四十批扩充与 MITNC 许可
- 将全部 187 个 `*Fast.h` 按模块合并进对应汇总头（Algorithms/Buffers/CodeDom/Collections/Compression/Configuration/Cryptography/Data/Diagnostics/Dynamic/Formats/IO/Memory/Net/Runtime/Scripting/Serialization/Text），新增 `CodeDom/CodeDom.h`、`Configuration/Configuration.h`、`Dynamic/Dynamic.h` 三个模块汇总头，删除独立 Fast 头；测试包含与构建清单同步，类名保持兼容。
- 新增第 998–1037 批共 40 个头文件与测试，覆盖 Text、Algorithms、Net、Serialization、Data、Collections、IO、Runtime、Diagnostics、Cryptography、CodeDom、Scripting、Formats 十三个模块。
- 许可证更新为 **MITNC License（MIT Non-Commercial License）**，仓库根目录新增 `LICENSE`。
- `ASL/` 头文件总数调整为 1569（含 `Extension/` 共 1699）。

### 键值行解析与格式化
新增 `ASL/Formats/KvLine.h`（键值行解析与格式化），配套 `tests/Round1037.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 调试断点行集合
新增 `ASL/Scripting/BreakpointSet.h`（调试断点行集合），配套 `tests/Round1036.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字符串字面量转义
新增 `ASL/CodeDom/StringLiteral.h`（字符串字面量转义），配套 `tests/Round1035.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 文档注释折行
新增 `ASL/CodeDom/DocCommentWrap.h`（文档注释折行），配套 `tests/Round1034.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### SDBM 哈希
新增 `ASL/Cryptography/SdbmHash.h`（SDBM 哈希），配套 `tests/Round1033.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Crockford Base32
新增 `ASL/Cryptography/Base32Crockford.h`（Crockford Base32），配套 `tests/Round1032.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 状态计数汇总
新增 `ASL/Diagnostics/StatusSummary.h`（状态计数汇总），配套 `tests/Round1031.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 日志级别解析与判断
新增 `ASL/Diagnostics/LogSeverity.h`（日志级别解析与判断），配套 `tests/Round1030.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 指数退避延迟
新增 `ASL/Runtime/Backoff.h`（指数退避延迟），配套 `tests/Round1029.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 时长可读格式化
新增 `ASL/Runtime/TimeSpanText.h`（时长可读格式化），配套 `tests/Round1028.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 行尾风格检测
新增 `ASL/IO/LineEndingStyle.h`（行尾风格检测），配套 `tests/Round1027.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 路径公共根提取
新增 `ASL/IO/PathCommonRoot.h`（路径公共根提取），配套 `tests/Round1026.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 分块行累加器
新增 `ASL/IO/LineAccumulator.h`（分块行累加器），配套 `tests/Round1025.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 平方根分块区间和
新增 `ASL/Collections/BlockRangeSum.h`（平方根分块区间和），配套 `tests/Round1024.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 有序整数集合
新增 `ASL/Collections/SmallOrderedSet.h`（有序整数集合），配套 `tests/Round1023.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 环形滑动均值
新增 `ASL/Collections/RingAverage.h`（环形滑动均值），配套 `tests/Round1022.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定容整数索引池
新增 `ASL/Collections/FreeIndexPool.h`（定容整数索引池），配套 `tests/Round1021.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 整数列统计摘要
新增 `ASL/Data/ColumnStats.h`（整数列统计摘要），配套 `tests/Round1020.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 分页窗口计算
新增 `ASL/Data/RowWindow.h`（分页窗口计算），配套 `tests/Round1019.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 文本脱敏掩码
新增 `ASL/Data/MaskText.h`（文本脱敏掩码），配套 `tests/Round1018.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 百分位与中位数统计
新增 `ASL/Data/RankStats.h`（百分位与中位数统计），配套 `tests/Round1017.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 位标志名称编解码
新增 `ASL/Serialization/BitFlagText.h`（位标志名称编解码），配套 `tests/Round1016.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Base64 折行编解码
新增 `ASL/Serialization/Base64LineWrap.h`（Base64 折行编解码），配套 `tests/Round1015.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### JSON 字符串反转义
新增 `ASL/Serialization/JsonUnescape.h`（JSON 字符串反转义），配套 `tests/Round1014.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Base62 大整数编码
新增 `ASL/Serialization/Base62.h`（Base62 大整数编码），配套 `tests/Round1013.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Accept-Language 协商
新增 `ASL/Net/HttpLanguage.h`（Accept-Language 协商），配套 `tests/Round1012.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### ETag 解析格式化与比较
新增 `ASL/Net/HttpETag.h`（ETag 解析格式化与比较），配套 `tests/Round1011.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 查询串构造器
新增 `ASL/Net/QueryStringBuilder.h`（查询串构造器），配套 `tests/Round1010.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 主机名通配匹配
新增 `ASL/Net/HostnameMatch.h`（主机名通配匹配），配套 `tests/Round1009.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTTP 方法表
新增 `ASL/Net/HttpMethodTable.h`（HTTP 方法表），配套 `tests/Round1008.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 模乘与模幂
新增 `ASL/Algorithms/ModularExponent.h`（模乘与模幂），配套 `tests/Round1007.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 子集和位图 DP
新增 `ASL/Algorithms/SubsetSumBits.h`（子集和位图 DP），配套 `tests/Round1006.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 差分数组区间加
新增 `ASL/Algorithms/DifferenceArray.h`（差分数组区间加），配套 `tests/Round1005.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 三数之和小干阈值计数
新增 `ASL/Algorithms/ThreeSumCount.h`（三数之和小干阈值计数），配套 `tests/Round1004.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 最大连续子数组乘积
新增 `ASL/Algorithms/MaxProductSubarray.h`（最大连续子数组乘积），配套 `tests/Round1003.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 词频统计与 Top-K
新增 `ASL/Text/WordFrequency.h`（词频统计与 Top-K），配套 `tests/Round1002.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 句首大写转换
新增 `ASL/Text/SentenceCase.h`（句首大写转换），配套 `tests/Round1001.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 成对引号括号剥离
新增 `ASL/Text/TrimQuotes.h`（成对引号括号剥离），配套 `tests/Round1000.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 十六进制颜色解析格式化
新增 `ASL/Text/HexColor.h`（十六进制颜色解析格式化），配套 `tests/Round999.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 英文序数词格式化
新增 `ASL/Text/OrdinalFormat.h`（英文序数词格式化），配套 `tests/Round998.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### URL 路径合并与点段消除
新增 `ASL/Net/UrlPathJoinFast.h`（URL 路径合并与点段消除），配套 `tests/Round997.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 切片说明解析与归一化
新增 `ASL/Data/SliceSpecFast.h`（切片说明解析与归一化），配套 `tests/Round996.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTTP Basic 认证头编解码
新增 `ASL/Net/BasicAuthFast.h`（HTTP Basic 认证头编解码），配套 `tests/Round995.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字符集名称规范化
新增 `ASL/Text/CharsetNameFast.h`（字符集名称规范化），配套 `tests/Round994.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTML 标签剥离
新增 `ASL/Text/HtmlTagStripFast.h`（HTML 标签剥离），配套 `tests/Round993.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 位反转与字节序列位反转
新增 `ASL/Algorithms/BitReverseFast.h`（位反转与字节序列位反转），配套 `tests/Round992.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 媒体类型与参数解析
新增 `ASL/Net/MediaTypeFast.h`（媒体类型与参数解析），配套 `tests/Round991.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### C/C++ 关键字识别
新增 `ASL/CodeDom/KeywordFast.h`（C/C++ 关键字识别），配套 `tests/Round990.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 空白折叠与词数统计
新增 `ASL/Text/SqueezeSpacesFast.h`（空白折叠与词数统计），配套 `tests/Round989.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定宽字段解析与格式化
新增 `ASL/Data/FixedWidthFast.h`（定宽字段解析与格式化），配套 `tests/Round988.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 点分版本解析与比较
新增 `ASL/Runtime/DottedVersionFast.h`（点分版本解析与比较），配套 `tests/Round987.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 文件名净化与保留名规避
新增 `ASL/IO/FileNameSanitizeFast.h`（文件名净化与保留名规避），配套 `tests/Round986.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Z 函数与线性搜索
新增 `ASL/Algorithms/ZFunctionFast.h`（Z 函数与线性搜索），配套 `tests/Round985.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### KMP 前缀函数与匹配
新增 `ASL/Algorithms/PrefixFunctionFast.h`（KMP 前缀函数与匹配），配套 `tests/Round984.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### POSIX shell 参数引用
新增 `ASL/Text/ShellQuoteFast.h`（POSIX shell 参数引用），配套 `tests/Round983.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 查表 Base64 / 常量时间 / TextRank 合并回原实现
- 删除 `ASL/Cryptography/Base64Fast.h`，查表编解码与 `StringView`/`List<Byte>` 重载全部并入 `Cryptography::Base64`；解码非法字符时统一清空输出。
- 删除 `ASL/Cryptography/ConstantTimeFast.h`，`IsZero`/`XorInto`/`SelectBytes`/`Zeroize` 并入 `Cryptography::ConstantTime`，原有比较与掩码接口保持不变。
- 删除 `ASL/Text/TextRankFast.h`，倒排索引剪枝版 `RankSentences`、`Profile`、`BuildProfile` 与 `LastComparedPairs/LastCandidatePairs` 并入 `Text::TextRank`；`tests/Round801/804/854` 改为直接测原实现。
- `ASL/` 头文件由 1693 调整为 1690；本轮 973–982 新增 10 个头后为 1700（含 `Extension/` 1830）。
- 另删除 `ASL/Text/HexFast.h`，查表编解码、严格文本解码与 `StringView` 重载并入 `Cryptography::Hex`；删除 `ASL/Serialization/JsonStringFast.h`，转义宽度表、`EscapedLength`/`AppendEscaped`/`Escape` 并入 `JsonValue` 并用于 `AppendQuoted`；`tests/Round827/814` 改为测原实现。
- 第 983–997 批新增 15 个头后，`ASL/` 为 1713（含 `Extension/` 1843）。

### 单调栈下一个更大/更小元素
新增 `ASL/Algorithms/NextGreaterFast.h`（单调栈下一个更大/更小元素），配套 `tests/Round982.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 最长连续游程统计
新增 `ASL/Algorithms/LongestRunFast.h`（最长连续游程统计），配套 `tests/Round981.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 电子表格单元格地址解析格式化
新增 `ASL/Data/CellAddressFast.h`（电子表格单元格地址解析格式化），配套 `tests/Round980.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### UTF-8 安全截断与码点计数
新增 `ASL/Text/Utf8TruncateFast.h`（UTF-8 安全截断与码点计数），配套 `tests/Round979.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 头文件保护宏生成与识别
新增 `ASL/CodeDom/IncludeGuardFast.h`（头文件保护宏生成与识别），配套 `tests/Round978.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 端口范围列表校验与判定
新增 `ASL/Net/PortRangeFast.h`（端口范围列表校验与判定），配套 `tests/Round977.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 指数滑动平均计量器
新增 `ASL/Diagnostics/EmaMeterFast.h`（指数滑动平均计量器），配套 `tests/Round976.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### host:port 文本解析与格式化
新增 `ASL/Net/HostPortFast.h`（host:port 文本解析与格式化），配套 `tests/Round975.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Base36 大整数编码
新增 `ASL/Text/Base36Fast.h`（Base36 大整数编码），配套 `tests/Round974.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定长块空闲链表分配器
新增 `ASL/Memory/FreeListFast.h`（定长块空闲链表分配器），配套 `tests/Round973.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 分层配置有序合并
新增 `ASL/Configuration/SettingMergeFast.h`（分层配置有序合并），配套 `tests/Round972.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### ANSI 转义序列剥离
新增 `ASL/Text/AnsiStripFast.h`（ANSI 转义序列剥离），配套 `tests/Round971.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 滑动窗口吞吐统计
新增 `ASL/Diagnostics/ThroughputStatsFast.h`（滑动窗口吞吐统计），配套 `tests/Round970.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 长度前缀二进制记录
新增 `ASL/Serialization/BinaryRecordFast.h`（长度前缀二进制记录），配套 `tests/Round969.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 规范 Huffman 码表构建
新增 `ASL/Compression/HuffmanTableFast.h`（规范 Huffman 码表构建），配套 `tests/Round968.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 行级 LCS 差异快速路径
新增 `ASL/Text/LineDiffFast.h`（行级 LCS 差异快速路径），配套 `tests/Round967.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定时器截止时刻小顶堆
新增 `ASL/Collections/DeadlineQueueFast.h`（定时器截止时刻小顶堆），配套 `tests/Round966.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 整数键 LRU 索引
新增 `ASL/Collections/LruIndexFast.h`（整数键 LRU 索引），配套 `tests/Round965.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 子序列判定计数与 LIS
新增 `ASL/Algorithms/SubsequenceFast.h`（子序列判定计数与 LIS），配套 `tests/Round964.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 两有序数组中位数与第 k 小
新增 `ASL/Algorithms/MedianOfTwoSortedFast.h`（两有序数组中位数与第 k 小），配套 `tests/Round963.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 整数矩阵乘法基础运算
新增 `ASL/Algorithms/MatrixMultiplyFast.h`（整数矩阵乘法基础运算），配套 `tests/Round962.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 原地堆排序快速路径
新增 `ASL/Algorithms/HeapSortFast.h`（原地堆排序快速路径），配套 `tests/Round961.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 双调序列二分搜索
新增 `ASL/Algorithms/BitonicSearchFast.h`（双调序列二分搜索），配套 `tests/Round960.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### k 路有序数组归并
新增 `ASL/Algorithms/MergeKFast.h`（k 路有序数组归并），配套 `tests/Round959.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 二维整数凸包快速路径
新增 `ASL/Algorithms/ConvexHullFast.h`（二维整数凸包快速路径），配套 `tests/Round958.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### URL 安全无填充 Base64
新增 `ASL/Net/Base64UrlFast.h`（URL 安全无填充 Base64），配套 `tests/Round957.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTTP chunked 分块帧编解码
新增 `ASL/Net/ChunkedFrameFast.h`（HTTP chunked 分块帧编解码），配套 `tests/Round956.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTTP 状态行解析与生成
新增 `ASL/Net/StatusLineFast.h`（HTTP 状态行解析与生成），配套 `tests/Round955.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTTP 头名大小写不敏感表
新增 `ASL/Net/HeaderTableFast.h`（HTTP 头名大小写不敏感表），配套 `tests/Round954.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 路径树词法层级与祖先关系
新增 `ASL/IO/PathTreeFast.h`（路径树词法层级与祖先关系），配套 `tests/Round953.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节量可读格式互转
新增 `ASL/IO/ByteSizeFormatFast.h`（字节量可读格式互转），配套 `tests/Round952.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### SPSC 无锁环形队列
新增 `ASL/Runtime/LockFreeRingFast.h`（SPSC 无锁环形队列），配套 `tests/Round951.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### GUID 文本解析与格式化
新增 `ASL/Runtime/GuidTextFast.h`（GUID 文本解析与格式化），配套 `tests/Round950.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Snowflake 风格 ID 打包与拆解
新增 `ASL/Runtime/IdDecodeFast.h`（Snowflake 风格 ID 打包与拆解），配套 `tests/Round949.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### #region/#endregion 指令扫描
新增 `ASL/CodeDom/CodeRegionFast.h`（#region/#endregion 指令扫描），配套 `tests/Round948.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 增量生成文件指纹表
新增 `ASL/CodeDom/GeneratedFileMapFast.h`（增量生成文件指纹表），配套 `tests/Round947.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 表达式括号平衡与深度
新增 `ASL/CodeDom/ExpressionDepthFast.h`（表达式括号平衡与深度），配套 `tests/Round946.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 编译器诊断格式化与解析
新增 `ASL/CodeDom/DiagnosticFormatFast.h`（编译器诊断格式化与解析），配套 `tests/Round945.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 代码片段精确预留拼接
新增 `ASL/CodeDom/CodeBuilderFast.h`（代码片段精确预留拼接），配套 `tests/Round944.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 缩进作用域栈
新增 `ASL/CodeDom/IndentStackFast.h`（缩进作用域栈），配套 `tests/Round943.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 多语言标识符转义
新增 `ASL/CodeDom/EscapeIdentifierFast.h`（多语言标识符转义），配套 `tests/Round942.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 点分命名空间词法工具
新增 `ASL/CodeDom/CodeNamespaceFast.h`（点分命名空间词法工具），配套 `tests/Round941.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 泛型类型名格式与元数解析
新增 `ASL/CodeDom/TypeRefFormatFast.h`（泛型类型名格式与元数解析），配套 `tests/Round940.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 生成代码空白行整理
新增 `ASL/CodeDom/BlankLineFast.h`（生成代码空白行整理），配套 `tests/Round939.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定长缓冲代码输出器
新增 `ASL/CodeDom/EmitterBufferFast.h`（定长缓冲代码输出器），配套 `tests/Round938.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 动态标量三路比较
新增 `ASL/Dynamic/VariantCompareFast.h`（动态标量三路比较），配套 `tests/Round937.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 动态标量哈希混合
新增 `ASL/Dynamic/VariantHashFast.h`（动态标量哈希混合），配套 `tests/Round936.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 有序键值表交并差归并
新增 `ASL/Dynamic/VariantMergeFast.h`（有序键值表交并差归并），配套 `tests/Round935.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 动态数值饱和转换与溢出检查
新增 `ASL/Dynamic/NumericCoerceFast.h`（动态数值饱和转换与溢出检查），配套 `tests/Round934.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 动态对象键表快速路径
新增 `ASL/Dynamic/VariantKeyFast.h`（动态对象键表快速路径），配套 `tests/Round933.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 指令起点偏移表
新增 `ASL/Scripting/InstructionOffsetFast.h`（指令起点偏移表），配套 `tests/Round932.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 调试行号映射表
新增 `ASL/Scripting/DebugLineMapFast.h`（调试行号映射表），配套 `tests/Round931.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 事件循环就绪队列
新增 `ASL/Scripting/ReadyQueueFast.h`（事件循环就绪队列），配套 `tests/Round930.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节码栈深度静态校验
新增 `ASL/Scripting/BytecodeVerifyFast.h`（字节码栈深度静态校验），配套 `tests/Round929.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 脚本名称字符串驻留
新增 `ASL/Scripting/StringInternFast.h`（脚本名称字符串驻留），配套 `tests/Round928.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 虚拟机操作数字压缩与流
新增 `ASL/Scripting/ScriptOperandFast.h`（虚拟机操作数字压缩与流），配套 `tests/Round927.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 前向跳转回填表快速路径
新增 `ASL/Scripting/JumpPatchFast.h`（前向跳转回填表快速路径），配套 `tests/Round926.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 虚拟机寄存器槽与脏位图
新增 `ASL/Scripting/RegisterSlotFast.h`（虚拟机寄存器槽与脏位图），配套 `tests/Round925.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 固定容量调用栈帧
新增 `ASL/Scripting/StackFrameFast.h`（固定容量调用栈帧），配套 `tests/Round924.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节码宽度表遍历快速路径
新增 `ASL/Scripting/BytecodeWalkFast.h`（字节码宽度表遍历快速路径），配套 `tests/Round923.inl` 对拍测试；接入聚合头、构建清单与模块文档。

## 2026-12-20

### 词法路径规范化与组成提取
新增 `ASL/IO/PathNormalizeFast.h`（词法路径规范化与组成提取），配套 `tests/Round922.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 魔数文件类型识别
新增 `ASL/Formats/FileSignatureFast.h`（魔数文件类型识别），配套 `tests/Round921.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 环境变量占位符展开
新增 `ASL/Configuration/EnvExpandFast.h`（环境变量占位符展开），配套 `tests/Round920.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### LEB128 变长整数编解码
新增 `ASL/Serialization/Leb128Fast.h`（LEB128 变长整数编解码），配套 `tests/Round919.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### JSON Pointer 转义与分段
新增 `ASL/Serialization/JsonPointerFast.h`（JSON Pointer 转义与分段），配套 `tests/Round918.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 严格 JSON 语法校验
新增 `ASL/Serialization/JsonValidateFast.h`（严格 JSON 语法校验），配套 `tests/Round917.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 源码行起始表与行列定位
新增 `ASL/CodeDom/SourceLineTableFast.h`（源码行起始表与行列定位），配套 `tests/Round916.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### C/C++ 注释剥离与计数
新增 `ASL/CodeDom/CommentStripFast.h`（C/C++ 注释剥离与计数），配套 `tests/Round915.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 布尔文本解析与格式化
新增 `ASL/Data/BoolParseFast.h`（布尔文本解析与格式化），配套 `tests/Round914.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定点十进制解析格式化与缩放
新增 `ASL/Data/ScaledDecimalFast.h`（定点十进制解析格式化与缩放），配套 `tests/Round913.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 表格行索引稳定排序与排名
新增 `ASL/Data/TableSortFast.h`（表格行索引稳定排序与排名），配套 `tests/Round912.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### HTTP 状态码分类与解析
新增 `ASL/Net/HttpStatusFast.h`（HTTP 状态码分类与解析），配套 `tests/Round911.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 查询串解析与百分号解码
新增 `ASL/Net/QueryStringFast.h`（查询串解析与百分号解码），配套 `tests/Round910.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### IPv6 文本解析与前缀比较
新增 `ASL/Net/Ipv6TextFast.h`（IPv6 文本解析与前缀比较），配套 `tests/Round909.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### FNV-1a 32/64 位哈希快速路径
新增 `ASL/Cryptography/FnvHashFast.h`（FNV-1a 32/64 位哈希快速路径），配套 `tests/Round908.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### CRC-8/SMBUS 查表路径
新增 `ASL/Cryptography/Crc8Fast.h`（CRC-8/SMBUS 查表路径），配套 `tests/Round907.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### CRC-16/CCITT-FALSE 查表路径
新增 `ASL/Cryptography/Crc16Fast.h`（CRC-16/CCITT-FALSE 查表路径），配套 `tests/Round906.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 频率表归一化快速路径
新增 `ASL/Compression/FrequencyNormalizeFast.h`（频率表归一化快速路径），配套 `tests/Round905.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定宽位打包与解包快速路径
新增 `ASL/Compression/BitPackingWidthFast.h`（定宽位打包与解包快速路径），配套 `tests/Round904.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### ZigZag 映射与差分编码
新增 `ASL/Compression/ZigZagFast.h`（ZigZag 映射与差分编码），配套 `tests/Round903.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字典序排列推进快速路径
新增 `ASL/Algorithms/NextPermutationFast.h`（字典序排列推进快速路径），配套 `tests/Round902.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 矩阵转置旋转与翻转
新增 `ASL/Algorithms/TransposeFast.h`（矩阵转置旋转与翻转），配套 `tests/Round901.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 归并逆序对计数快速路径
新增 `ASL/Algorithms/InversionCountFast.h`（归并逆序对计数快速路径），配套 `tests/Round900.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 小整数键稳定计数排序
新增 `ASL/Algorithms/CountingSortFast.h`（小整数键稳定计数排序），配套 `tests/Round899.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 有序数组双指针配对求和
新增 `ASL/Algorithms/PairSumFast.h`（有序数组双指针配对求和），配套 `tests/Round898.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 数组原地旋转快速路径
新增 `ASL/Algorithms/RotateFast.h`（数组原地旋转快速路径），配套 `tests/Round897.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 变位词判定与滑动窗口计数
新增 `ASL/Algorithms/AnagramFast.h`（变位词判定与滑动窗口计数），配套 `tests/Round896.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 多数元素投票与确认快速路径
新增 `ASL/Algorithms/MajorityFast.h`（多数元素投票与确认快速路径），配套 `tests/Round895.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 最大最小连续子段和快速路径
新增 `ASL/Algorithms/KadaneFast.h`（最大最小连续子段和快速路径），配套 `tests/Round894.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 单调与旋转序列定位快速路径
新增 `ASL/Algorithms/MonotonicSearchFast.h`（单调与旋转序列定位快速路径），配套 `tests/Round893.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 游程编码与解码快速路径
新增 `ASL/Compression/RunLengthFast.h`（游程编码与解码快速路径），配套 `tests/Round892.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 固定容量有序样本中位数跟踪
新增 `ASL/Collections/MedianTrackerFast.h`（固定容量有序样本中位数跟踪），配套 `tests/Round891.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 有序数组二分定位与原地增删
新增 `ASL/Collections/SortedArrayOpsFast.h`（有序数组二分定位与原地增删），配套 `tests/Round890.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 位向量区间操作与置位扫描
新增 `ASL/Collections/BitSetScanFast.h`（位向量区间操作与置位扫描），配套 `tests/Round889.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Fenwick 顺序统计快速路径
新增 `ASL/Collections/OrderStatisticFast.h`（Fenwick 顺序统计快速路径），配套 `tests/Round888.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 定点位向量 Rank/Select 快速路径
新增 `ASL/Collections/StaticBitVectorFast.h`（定点位向量 Rank/Select 快速路径），配套 `tests/Round887.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 周期缓冲填充与最小周期计算
新增 `ASL/Buffers/BufferRepeatFast.h`（周期缓冲填充与最小周期计算），配套 `tests/Round886.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节序翻转快速路径
新增 `ASL/Buffers/ByteSwapFast.h`（字节序翻转快速路径），配套 `tests/Round885.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节缓冲差异与重叠长度快速路径
新增 `ASL/Buffers/BufferDiffFast.h`（字节缓冲差异与重叠长度快速路径），配套 `tests/Round884.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字节模式查找与批量变换快速路径
新增 `ASL/Buffers/BytePatternFast.h`（字节模式查找与批量变换快速路径），配套 `tests/Round883.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 字符串视图连接快速路径
新增 `ASL/Text/JoinFast.h`（字符串视图连接快速路径），配套 `tests/Round882.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### Unicode BOM 识别与剥离
新增 `ASL/Text/BomFast.h`（Unicode BOM 识别与剥离），配套 `tests/Round881.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 子串批量替换与删除快速路径
新增 `ASL/Text/ReplaceAllFast.h`（子串批量替换与删除快速路径），配套 `tests/Round880.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 文本词行与出现次数度量
新增 `ASL/Text/WordMetricsFast.h`（文本词行与出现次数度量），配套 `tests/Round879.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### ASCII 大小写变换快速路径
新增 `ASL/Text/AsciiTransformFast.h`（ASCII 大小写变换快速路径），配套 `tests/Round878.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### shell 通配符匹配快速路径
新增 `ASL/Text/GlobMatchFast.h`（shell 通配符匹配快速路径），配套 `tests/Round877.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### UTF-8 码位定位与按码位切片
新增 `ASL/Text/Utf8PositionFast.h`（UTF-8 码位定位与按码位切片），配套 `tests/Round876.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### XML 转义与实体还原快速路径
新增 `ASL/Text/XmlEscapeFast.h`（XML 转义与实体还原快速路径），配套 `tests/Round875.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 前后缀判定与公共首尾快速路径
新增 `ASL/Text/AffixFast.h`（前后缀判定与公共首尾快速路径），配套 `tests/Round874.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### ASCII 字节频率统计快速路径
新增 `ASL/Text/CharFrequencyFast.h`（ASCII 字节频率统计快速路径），配套 `tests/Round873.inl` 对拍测试；接入聚合头、构建清单与模块文档。

### 性能优化 50 批（Round 823–872）

集中为既有模块补齐零分配/查表/批量路径与对拍测试，全部逐批提交推送：

- **Text（10）**：`TrimSetFast`、`SplitAnyFast`、`Utf8ValidatorFast`、`Utf16AsciiFast`、`HexFast`、`WordWrapFast`、`LineScanFast`、`EscapeHtmlFast`、`PaddingFast`、`TokenScanFast`
- **Collections/Memory/Buffers（9）**：`RingBufferFast`、`BinaryHeapFast`、`BitSetIterFast`、`HashIndexFast`、`BitFieldFast`、`IntervalMergeFast`、`ArenaFast`、`BlockPoolFast`、`ByteWriterFast`、`ByteReaderFast`
- **Algorithms（8）**：`PrefixSumFast`、`SlidingWindowFast`、`SortedSetOpsFast`、`PartitionFast`、`EditDistanceFast`、`LcsFast`、`HistogramFast`、`TopKFast`、`SieveFast`
- **Compression/Cryptography（8）**：`LzssFast`、`DeltaVarintFast`、`BitStreamFast`、`MtfFast`、`Adler32Fast`、`GolombRiceFast`、`Crc32Fast`、`Crc64Fast`、`ConstantTimeFast`
- **Net/Data/CodeDom/Dynamic/Serialization/Configuration（10）**：`UrlCodecFast`、`CookieParseFast`、`Ipv4ParseFast`、`CsvEscapeFast`、`DecimalFormatFast`、`TableColumnFast`、`CodeIdentifierFast`、`IndentWriterFast`、`DynamicPathFast`、`JsonNumberFast`、`HexDumpFast`、`IniScanFast`

期间修复：Adler-32 展开公式、CRC-64/XZ 需八字节切片（64 位余数四字节切片丢失高 32 位）、WordWrap 长词硬切丢字符、MTF 空串测试视图、CodeIdentifier 下划线分词、若干测试构造与期望修正。

验收：50 个新头自包含编译；XML `blocks=58575 invalid=0`、占位注释 0；API 1 723 头 46 717 符号 100% 文档化；逐符号网页重新生成覆盖全部符号。

### Rice 编码快速路径
- 新增 ASL/Compression/GolombRiceFast.h：商一元码+余数定宽 LSB 位流、EstimateK 启发式、严格解码失败不改输出；已知 0x06 位模式与随机/极值往返（Round872，2872 checks）。

### 半开区间归并快速路径
- 新增 ASL/Collections/IntervalMergeFast.h：已排序单遍合并（可配置相接合并）、SortAndMerge、CoveredLength 与容量不足失败保持计数；与朴素排序合并随机对拍（Round871，约 750 checks）。

### 数值列统计快速路径
- 新增 ASL/Data/TableColumnFast.h：两遍 Min/Max/Sum/Mean/总体方差与 Sum/Mean 便捷函数，空列确定零值；与朴素统计随机对拍（Round870，约 4000 checks）。

### 跨字位域提取与写入
- 新增 ASL/Collections/BitFieldFast.h：1..64 位任意偏移跨字 TryExtract/TryDeposit 与 GetBit/SetBit，越界/非法宽度不改存储；与逐位模型随机对拍（Round869，约 13000 checks）。

### 奇数位素数筛
- 新增 ASL/Algorithms/SieveFast.h：奇数标记表从 p*p 按 2p 步长筛并收集 2+奇数、试除 IsPrime；已知 π(10000)=1229 与 0..2000 全量试除对拍（Round868，约 1200 checks）。

### INI 配置快速扫描
- 新增 ASL/Configuration/IniScanFast.h：BOM/CRLF 分行、节跟踪、注释跳过、首等号拆分与行号错误、TryGet 首匹配；解析与错误边界对拍（Round867，约 40 checks）。

### 轻量词法扫描游标
- 新增 ASL/Text/TokenScanFast.h：零拷贝识别标识符/数字（小数与指数）/引号转义字符串/单字符运算符，未闭合归 Unknown；逐 token 类别与文本对拍（Round866，约 50 checks）。

### 文本与数字填充快速路径
- 新增 ASL/Text/PaddingFast.h：左/右/居中单次预留填充（奇数余量右倾）、有符号整数零填充（符号计宽、INT64_MIN 安全）；边界精确输出对拍（Round865，约 26 checks）。

### 十六进制转储快速路径
- 新增 ASL/Serialization/HexDumpFast.h：查表写十六进制、每 8 字节分组、ASCII 可打印柱与缺列对齐、自定义宽度/偏移；标准与多行精确输出对拍（Round864，约 20 checks）。

### JSON 数字严格解析与整数格式化
- 新增 ASL/Serialization/JsonNumberFast.h：手工 JSON 数字文法校验与尾数/指数计算、严格 ParseInt64、AppendInt64 栈逆序取位；与 JsonValue/strtod 对拍（Round863，约 500 checks）。

### 预编译动态值路径
- 新增 ASL/Dynamic/DynamicPathFast.h：路径预编译为键/下标段、零字符串分配 TryGet、语法错误定位；与 DynamicCoercion::FindPath 在嵌套对象/数组/缺失/越界/语法错误上对拍（Round862，约 80 checks）。

### 缩进感知代码写出器
- 新增 ASL/CodeDom/IndentWriterFast.h：缩进层级栈、每行自动缩进、空行/Raw 不缩进、Clear 与自定义缩进单元；嵌套块精确保真对拍（Round861，约 20 checks）。

### 代码标识符快速转换与净化
- 新增 ASL/CodeDom/CodeIdentifierFast.h：ASCII 标识符分类、驼峰/缩写转 snake_case、分隔词转 PascalCase 与非法字符 Sanitize（保证合法标识符）；已知用例与全 ASCII 净化对拍（Round860，约 400 checks）。

### 整数千分位分组快速路径
- 新增 ASL/Data/DecimalFormatFast.h：栈上逆序取位、首组长度计算与一次预留写分组；含负数/INT64_MIN/u64 上限与自定义分隔符，与朴素分组随机对拍（Round859，约 800 checks）。

### RFC 4180 CSV 字段转义快速路径
- 新增 ASL/Data/CsvEscapeFast.h：NeedsQuotes 单遍判定、AppendField 引号翻倍批量写、AppendRow 自定义分隔/引号/行尾；与朴素转义对拍（Round858，约 90 checks）。

### IPv4 严格解析与格式化
- 新增 ASL/Net/Ipv4ParseFast.h：单遍四段严格解析（拒前导零/空白/越界）、主机序 UInt32 与无 snprintf 格式化、AppendNormalized 失败不改输出；与朴素解析随机对拍（Round857，约 700 checks）。

### Cookie 请求头零拷贝解析
- 新增 ASL/Net/CookieParseFast.h：分号切分、OWS 修剪、首等号拆分、TryGet 首匹配与失败保持输出；引号值/值含等号/重复名/末段无分号边界对拍（Round856，73 checks）。

### URL 百分号编解码快速路径
- 新增 ASL/Net/UrlCodecFast.h：unreserved 位图、表单空格/+ 保留斜杠模式、严格 %XX 解码失败不改输出；与 HttpQueryScan 组件编解码对拍并全字节往返（Round855，约 90 checks）。

### 常数时间字节工具
- 新增 ASL/Cryptography/ConstantTimeFast.h：无早退 Equals/IsZero、XorInto、掩码 SelectBytes 与 volatile Zeroize；长度差异与首尾字节差异对拍（Round854，约 110 checks）。

### CRC-64/XZ 切片八字节表快速路径
- 新增 ASL/Cryptography/Crc64Fast.h：ECMA-182 反射多项式 8×256 切片表、UInt64 流式 Init/Update/Finalize；与 Crc::Compute(Crc64Xz) 随机长度对拍（Round853，约 60 checks）。

### CRC-32/CRC-32C 切片四字节表快速路径
- 新增 ASL/Cryptography/Crc32Fast.h：IEEE/Castagnoli 4×256 切片表四字节推进、流式 Init/Update/Finalize 与字符串重载；已知向量并与 Crc::Compute 随机长度对拍（Round852，约 90 checks）。

### Adler-32 展开快速路径
- 新增 ASL/Compression/Adler32Fast.h：16 字节展开延迟取模的 Adler-32、增量 seed 与 zlib 等价 Combine；与 Checksums::Adler32 跨 5552 块随机对拍（Round851，51 checks）。

### 字节 Move-To-Front 变换
- 新增 ASL/Compression/MtfFast.h：256 项反向位置表 O(1) 定位编码与顺序表解码；与朴素线性查找参考实现随机对拍（Round850，约 160 checks）。

### LSB 优先位流读写器
- 新增 ASL/Compression/BitStreamFast.h：BitWriterFast 64 位位累加器批量写/对齐/取字节、BitReaderFast 位窗口读取/剩余位数/越界不推进；已知位序与随机混合位宽对拍（Round849，3663 checks）。

### 增量 ZigZag varint 序列
- 新增 ASL/Compression/DeltaVarintFast.h：首值+相邻差值 ZigZag LEB128 编码、增量 Append、严格解码失败保持输出；随机/极值/压缩收益对拍（Round848，约 300 checks）。

### LZSS 滑动窗口压缩
- 新增 ASL/Compression/LzssFast.h：4 KB 窗口、3 字节哈希索引、3..18 字节匹配与字节对齐令牌；随机/重复往返与损坏令牌拒绝（Round847，约 250 checks）。

### Top-K 堆筛选快速路径
- 新增 ASL/Algorithms/TopKFast.h：容量 k 的堆筛选 O(n log k)、Largest 降序与 Smallest 升序输出；与 std::sort 切片随机对拍（Round846，16981 checks）。

### 字节直方图快速路径
- 新增 ASL/Algorithms/HistogramFast.h：256 项单遍计数、前缀累计、众数/区间计数/不同值数/香农熵；与朴素计数全字节对拍（Round845，约 11000 checks）。

### 位并行 LCS 长度
- 新增 ASL/Algorithms/LcsFast.h：字节字母表位图 + 多字 borrow 减法状态更新，O(m*n/64) 求最长公共子序列长度；与两行 DP 对拍并覆盖 63/64/65 字边界（Round844，约 300 checks）。

### 编辑距离与阈值带查询
- 新增 ASL/Algorithms/EditDistanceFast.h：双行滚动 Levenshtein 与 O(k*min) 阈值带剪枝、行最小值早停；与朴素 DP 随机对拍（Round843，约 250 checks）。

### 三路划分与快速选择
- 新增 ASL/Algorithms/PartitionFast.h：荷兰国旗三路划分、三数取中主元 quickselect 与小分区插入排序；与 std::nth_element/std::sort 对拍（Round842，约 4000 checks）。

### 有序数组去重与集合运算
- 新增 ASL/Algorithms/SortedSetOpsFast.h：原地去重与单遍双指针归并/并/交/差，零额外分配；与 std::unique/std::merge/std::set_* 随机对拍（Round841，约 1000 checks）。

### 定长滑动窗口统计
- 新增 ASL/Algorithms/SlidingWindowFast.h：单调队列 O(n) 求窗口最大/最小，增量法求窗口和；与 O(n*w) 朴素扫描随机对拍（Round840，约 6000 checks）。

### 前缀和快速路径
- 新增 ASL/Algorithms/PrefixSumFast.h：包含/排除式前缀和、原位包含式、O(1) 区间和，模板适配有/无符号整数；与朴素嵌套求和对拍（Round839，约 700 checks）。

### UInt64→UInt32 开放寻址哈希索引
- 新增 ASL/Collections/HashIndexFast.h：splitmix64 混合、线性探测、墓碑与 0.7 装载率重哈希、Insert/Set/Find/Erase/Reserve；与 unordered_map 4000 步随机对拍（Round838，约 18100 checks）。

### 固定大小块池
- 新增 ASL/Memory/BlockPoolFast.h：外部存储切分、块内嵌空闲索引链表、O(1) Acquire/Release、归属与对齐校验、Reset；随机/边界与隔离对拍（Round837，约 130 checks）。

### 线性竞技场分配器
- 新增 ASL/Memory/ArenaFast.h：外部缓冲绑定、任意 2 的幂对齐 bump 分配、Mark/Rewind/Reset、容量与乘法溢出检查；对齐与边界对拍（Round836，32 checks）。

### 位图置位/清零位检索快速路径
- 新增 ASL/Collections/BitSetIterFast.h：整字跳过 + 尾零计数定位 NextSet/NextClear/PrevSet、区间 CountRange 与限量 CollectSet；与 BitArray 逐位对拍（Round835，约 3000 checks）。

### 连续数组二叉堆快速路径
- 新增 ASL/Collections/BinaryHeapFast.h：O(n) 原地堆化、无分配 Push/Pop、Top、IsHeap 与原地堆排序；与 std::priority_queue/std::make_heap/std::sort 对拍（Round834，约 5000 checks）。

### 2 的幂容量环形缓冲
- 新增 ASL/Collections/RingBufferFast.h：位掩码取模、外部存储绑定与容量校验、批量写入/消费与回绕连续视图；与 deque 模型 2000 步随机对拍（Round833，约 10096 checks）。

### 定宽整数顺序读取快速路径
- 新增 ASL/Buffers/ByteReaderFast.h：单游标顺序读取大小端 U8–U64、切片、Skip 与 Remaining，截断失败不推进游标不修改输出；往返与边界对拍（Round832，约 70 checks）。

### 定宽整数字节写出快速路径
- 新增 ASL/Buffers/ByteWriterFast.h：U8/U16/U32/U64 大小端追加、零填充、字节追加与原位补写（越界不改缓冲）；字节级精确对拍（Round831，52 checks）。

### HTML 转义快速路径
- 新增 ASL/Text/EscapeHtmlFast.h：256 项转义宽度表、精确长度预留、安全区段批量拷贝、IsSafe 与 AppendEscaped；与朴素映射对拍（Round830，约 300 checks）。

### 零拷贝行游标
- 新增 ASL/Text/LineScanFast.h：统一 LF/CRLF/CR 行尾零拷贝扫描、末尾换行不补空行、Count/Collect/LineAt 与行号推进；与朴素切分对拍（Round829，184 checks）。

### 贪心单词换行快速路径
- 新增 ASL/Text/WordWrapFast.h：单遍扫描回退覆盖行尾空白、硬断行/CRLF 保留、长词可选硬切、精确预留与行数统计；与朴素参考实现对拍（Round828，114 checks）。

### 十六进制查表编解码
- 新增 ASL/Text/HexFast.h：512 字节大小写双字符表、256 项半字节表、批量编码与严格/可跳空白解码；全字节及随机对拍（Round827，442 checks）。

### UTF-16/UTF-8 纯 ASCII 快速转换
- 新增 ASL/Text/Utf16AsciiFast.h：ASCII 快速判定/前缀/非 ASCII 计数、零失败副作用追加转换与往返；含 NUL 单元与随机 ASCII 对拍（Round826，约 200 checks）。

### UTF-8 严格校验快速路径
- 新增 ASL/Text/Utf8ValidatorFast.h：8 字节 ASCII 字块跳读、RFC 3629 严格解码（拒绝 overlong/代理区/超范围）、FindInvalid 与 NextCodepoint；与 Utf8Scan 对拍（Round825，253 checks）。

### 多分隔符零拷贝分词游标
- 新增 ASL/Text/SplitAnyFast.h：256 项分隔符位图、游标式 Next/Count/Collect、去空段与限量；与 StringView::SplitAny 对拍（Round824，约 500 checks）。

### 任意字符集合裁剪快速路径
- 新增 ASL/Text/TrimSetFast.h：256 项字符集合位图、零拷贝视图/原地收缩、IsAllInSet 与 CountOutside；与朴素集合裁剪对拍（Round823，约 250 checks）。

### 文档大幅优化：逐符号独立网页与目录整理

- 新增 `tools/SymbolDocSite.py`：为 46 315 个公共符号（5 799 类型 / 27 959 方法 / 9 138 字段 / 别名 / 枚举值）各生成一张独立网页，覆盖详细语义、参数表、返回与约束、C++ 示例与预期结果、同作用域成员导航。
- 新增 `Docs/web/symbols/index.html` 可筛选符号总目录（模块/类别/关键字 + Ctrl+K）与 `symbol-index.js` / `catalog.json` 检索数据；站点主导航与首页统计接入 46 315 独立网页。
- 整理 `Docs/`：新增 `Docs/INDEX.md`（目录结构、阅读路径、逐符号约定、重建命令）；刷新 `README.md`/`Modules.md`/`build_site.py` 的计数与链接；100% 覆盖时自动隐藏空的待补文档页；修正首页卡片 URL。
- 同步 12 个性能批次（Round 811–822）的 API 文档与站点：TrimFast、SortFast、WhitespaceSplitFast、JsonStringFast、NumberParseFast、PackBitsFast、LineEndingNormalizeFast、BinarySearchLite、CsvScanFast、BitBlitFast、VarintFast、CharClassFast。
- 闸口：XML blocks=58172 invalid=0、占位注释 0、API 46 315 符号 100% 文档化、逐符号网页 46 315/46 315 完整；debug 606301 checks / release 606295 checks 无新增非环境失败。

### ASCII 字符类别位图与批量扫描
- 新增 ASL/Text/CharClassFast.h：256 项 UInt16 类别位图（9 类 ASCII 属性）与 HasAll/CountWith/FindFirstWith/FindFirstWithout 批量扫描；与 CharTraits 全字节对拍（Round822，3328 checks）。

### LEB128 varint 快速编解码
- 新增 ASL/Serialization/VarintFast.h：精确长度、一次预留追加、严格 10 字节溢出校验、TryDecode/TryDecodeAll 与 ZigZag；与 ProtoWriter/ProtoReader 对拍（Round821，477 checks）。

### 字对齐批量位运算快速路径
- 新增 ASL/Collections/BitBlitFast.h：UInt64 字对齐 And/Or/Xor/AndNot、任意区间 SetRange、PopCount/FindFirstSet 与尾字掩码保护；与 BitArray 逐位对拍（Round820，26511 checks）。

### RFC 4180 CSV 零拷贝扫描
- 新增 ASL/Data/CsvScanFast.h：零拷贝流式字段视图、BOM/空行/引号内换行/双写引号与 UnescapeQuoted；与 CsvReader 默认方言逐字段对拍（Round819，127 checks）。

### 有序数组二分与指数搜索快速路径
- 新增 ASL/Algorithms/BinarySearchLite.h：LowerBound/UpperBound/EqualRange/Contains/Rank/GallopingLowerBound，无递归与 galloping 前端扩张；与 STL 对拍（Round818，1709 checks）。

### 行尾归一化快速路径
- 新增 ASL/Text/LineEndingNormalizeFast.h：CRLF/CR → LF 单遍精确预留、安全区段批量拷贝、原地压缩与行尾分类统计；与朴素实现对拍（Round817，465 checks）。

### PackBits 行程编码快速路径
- 新增 ASL/Compression/PackBitsFast.h：单次预留容量、字面段批量拷贝、EncodeInto/DecodeInto/DecodedLength/EncodedBound；与朴素参考实现对拍（Round816，468 checks）。

### 十进制/十六进制整数查表解析
- 新增 ASL/Text/NumberParseFast.h：256 项数字表、逐位溢出检测、TryParseUInt64/Int64/Int32/Hex64 与 ParseInt64Or；与 LexicalCast/strtoull 严格对拍（Round815，668 checks）。

### JSON 字符串转义查表快速路径
- 新增 ASL/Serialization/JsonStringFast.h：256 项转义宽度表、精确长度预计算与一次 Reserve、安全区段批量拷贝；与 JsonValue::ToText 全字节对拍（Round814，383 checks）。

### ASCII 空白分词零拷贝游标
- 新增 ASL/Text/WhitespaceSplitFast.h：256 项空白查表、游标式单遍分词、Count/Collect/EqualsTokens/SkipWhitespace；与 StringView::SplitAny 对拍（Round813，68 checks）。

### 连续数组内省排序快速路径
- 新增 ASL/Collections/SortFast.h：小分区插入排序 + 三点取中 Hoare 分区 + 堆排序兜底、尾递归消除、零分配；与 std::sort / List::Sort 对拍（Round812，7142 checks）。

### ASCII 空白裁剪查表
- 新增 ASL/Text/TrimFast.h：256 项空白查表、零分配视图裁剪、原地收缩与 IsBlank；与 CharTraits<char>::IsWhiteSpace 语义严格对齐（Round811，570 checks）。

## 2026-12-19

### ASCII 大小写折叠查表
- 新增 ASL/Text/CaseFoldFast.h：256 项小写/大写查表、原地转换、\n  不敏感比较与子串查找（Round810，37 checks）。

### 带缓存的 Porter 词干提取
- 新增 ASL/Text/PorterStemmerFast.h：与 PorterStemmer 结果一致的词干缓存、\n  非 ASCII 原样返回与命中统计（Round809，51 checks）。

### URL 查询串零拷贝解析
- 新增 ASL/Net/HttpQueryScan.h：参数切分/TryGet、组件编解码（+↔空格、%XX）、\n  非法 % 保留（Round808，41 checks）。

### GapBuffer 批量编辑
- 新增 ASL/Collections/GapBufferBatch.h：定位插入/区间删除/替换、跨 gap 查找、\n  与逐元素模拟对拍（Round807，109 checks）。

### JSON 只读扫描
- 新增 ASL/Serialization/JsonScan.h：跳过值、整体校验、字符串解码（含代理对）、\n  数组计数与深度上限（Round806，58 checks）。

### HTTP 头部零拷贝扫描
- 新增 ASL/Net/HttpHeaderScan.h：行解析、字段查找、Content-Length、\n  逗号 token 匹配与 LF-only 支持（Round805，43 checks）。

### TextRank 倒排剪枝加速
- 新增 ASL/Text/TextRankFast.h：句对候选剪枝、与 TextRank 分数逐项一致、\n  比较对数统计（Round804，23 checks）。

### 行号索引
- 新增 ASL/Text/LineIndex.h：LF/CRLF/CR 行首索引、二分定位与列号、\n  行视图（Round803，40 checks）。

### LZF 解压快速路径
- 新增 ASL/Compression/LzfFast.h：字面量整段 memcpy、已知长度预分配、\n  零分配 DecompressInto 与损坏数据保护（Round802，36 checks）。

### Base64 查表快速编解码
- 新增 ASL/Cryptography/Base64Fast.h：256 项解码表 + 3 字节分组编码，\n  与 Cryptography::Base64 逐字节对拍（Round801，54 checks）。

### UTF-8 快速扫描
- 新增 ASL/Text/Utf8Scan.h：一次线性扫描完成严格验证、码点统计、\n  码点下标换算与编码往返（Round800，55 checks）。

### BMH 子串搜索
- 新增 ASL/Text/BoyerMooreSearch.h：坏字符跳转表、尾部优先比较、\n  全部匹配/重叠计数与比较次数统计（Round799，41 checks）。

### WebAssembly 段布局解析
- 新增 ASL/Emulation/Wasm/WasmSectionParser.h：8 字节头校验、LEB128 负载长度、段目录/偏移/长度、重复与顺序规则（data-count 豁免）。

### CHIP-8 指令反汇编
- 新增 ASL/Emulation/Chip8Disassembler.h：35 条标准指令解码、DW 未知回退、带地址格式化、内存读取与区间反汇编。

### Markdown API 文档生成
- 新增 ASL/CodeDom/MarkdownDocEmitter.h：模块/类型/字段表格/方法签名与 Returns、单元格转义、校验失败保持输出。

### Mermaid 流程图与类图生成
- 新增 ASL/CodeDom/MermaidEmitter.h：flowchart 节点/标签转义/实虚线边、classDiagram 成员/空类/四种关系与引用校验。

### OpenAPI 3.0 YAML 生成
- 新增 ASL/CodeDom/OpenApiEmitter.h：info/paths 归组、operationId/summary、参数位置与必填校验、响应 schema 与数组 items、YAML 标量引用。

### GraphQL SDL 代码生成
- 新增 ASL/CodeDom/GraphQlEmitter.h：type/input 定义、字段参数与默认值、非空/列表映射、枚举导出与标识符校验。

### JSON Schema 生成
- 新增 ASL/CodeDom/JsonSchemaEmitter.h：2020-12 schema 输出、数组 items、日期/字节 format、数值与长度/模式约束、required 列表。

### C 头文件代码生成
- 新增 ASL/CodeDom/CHeaderEmitter.h：include guard、stdint/stdbool 包含、结构体/枚举/注释、packed 包装与类型映射。

### Java POJO 代码生成
- 新增 ASL/CodeDom/JavaEmitter.h：package/List 导入、私有字段、无参构造、getter/is-getter/setter 与类型映射。

### Python dataclass 代码生成
- 新增 ASL/CodeDom/PythonEmitter.h：固定 typing 导入头、@dataclass/基类/文档串、Optional 默认值与行尾注释。

### Rust 结构体/枚举代码生成
- 新增 ASL/CodeDom/RustEmitter.h：结构体/枚举 derive、文档注释、Option 包装、类型映射及失败保持输出。

### Go 结构体代码生成
- 新增 ASL/CodeDom/GoEmitter.h：package/import/注释/字段/json 标签与 omitempty、类型映射及失败保持输出。

### 动态值路径访问与标量强转
- 新增 ASL/Dynamic/DynamicCoercion.h：点键/下标路径查找、整数/浮点/布尔/文本强转、列表转换与回退值接口。

### Variant 格式化、解析、比较与哈希
- 新增 ASL/Dynamic/VariantFormat.h：文本格式化/引号转义、整数/实数/布尔解析、全序比较与 FNV-1a 哈希。

### Variant 与 JSON 标量互转
- 新增 ASL/Dynamic/VariantJson.h：Variant↔JsonValue/JSON 文本标量映射、严格容器拒绝与整型/浮点读取。

### 动态值上下文模板渲染
- 新增 ASL/Dynamic/DynamicTemplate.h：点路径占位符替换、值文本规则、缺失策略与 HTML 转义。

### 动态值结构差异与补丁
- 新增 ASL/Dynamic/DynamicDiff.h：对象/数组递归差异、路径化增删改补丁回放、根值变化与差异格式化。

### 动态值查询管道
- 新增 ASL/Dynamic/DynamicQuery.h：JSON 数组过滤/计数/投影/求和/稳定排序/去重/分组与嵌套路径解析。

### 命名脚本会话
- 新增 ASL/Scripting/ScriptSession.h：命名模块常驻内存、跨模块执行与函数调用、覆盖/移除/重置与规模描述。

### 寄存器 VM 程序分析与窥孔优化
- 新增 ASL/Scripting/RegisterOptimizer.h：寄存器/跳转校验、可达性与基本块分析、Nop/自拷贝/跳转下一条删除、跳转链穿透与格式输出。

### 脚本值文本格式化
- 新增 ASL/Scripting/ScriptValueFormatter.h：缩进/紧凑输出、对象键排序、深度上限、循环引用标记与函数占位。

### 字节码模块差异比较
- 新增 ASL/Scripting/BytecodeDiff.h：块/指令/常量/名字规模统计、操作码直方图增量、逐块内容差异与格式文本。

### 脚本批处理运行器
- 新增 ASL/Scripting/ScriptBatchRunner.h：混合语言批执行、值/输出采集、共享/隔离引擎、遇错停止与汇总报告。

### 脚本微基准测试
- 新增 ASL/Scripting/ScriptBenchmark.h：预热+多轮迭代计时、min/mean/median/max 统计、步数上限与套件格式。

### 脚本断言运行器
- 新增 ASL/Scripting/ScriptAssert.h：assert/assertEq/fail 宿主函数、真值规则、失败汇总与报告格式化。

### 脚本模板渲染
- 新增 ASL/Scripting/ScriptTemplate.h：可配置定界符的表达式插值、HTML 转义、严格模式与原子错误语义。

### 脚本模块编译缓存
- 新增 ASL/Scripting/ScriptModuleCache.h：源码+语言键的 LRU 编译缓存、失败编译缓存、命中/淘汰统计与稳定键哈希。

### 脚本交互式求值会话
- 新增 ASL/Scripting/ScriptRepl.h：逐行求值/值格式化、历史记录、冒号命令与 JS/TS/Lua 语言切换。

### 脚本诊断格式化
- 新增 ASL/Scripting/ScriptDiagnosticFormatter.h：三行源码摘录/紧凑格式、条数截断与摘要、模块诊断重载。

### 脚本源码行列索引
- 新增 ASL/Scripting/ScriptSourceMap.h：LF/CRLF/CR 行索引、偏移↔行列、行切片与摘录/脱字符。

## 2026-12-18

### Tiled TMX 地图
- 新增 ASL/Formats/TmxMap.h：map/tileset/layer/objectgroup/object、CSV 图块数据与写出往返；
  属性缺失/地图尺寸/图层数据长度错误报错且不修改输出（Round768，22 checks）。

### FEN 棋局位置
- 新增 ASL/Formats/ChessFen.h：棋子摆放、走棋方、易位/过路兵、回合计数校验与写出往返；
  字段数/摆放/走棋方/易位错误报错且不修改输出（Round767，20 checks）。

### Android DEX 文件头
- 新增 ASL/Formats/DexHeader.h：112 字节头、字符串表、ULEB128、Adler-32 与写出往返；
  魔数/版本/字节序/偏移越界报错且不修改输出（Round766，18 checks）。

### Java .class 文件
- 新增 ASL/Formats/JavaClass.h：魔数/版本、常量池（含 Long/Double 双槽）、字段/方法/属性与写出往返；
  魔数/标签/截断/尾随字节报错且不修改输出（Round765，22 checks）。

### Gerber RS-274X 光绘文件
- 新增 ASL/Formats/GerberLayer.h：FS/MO/AD 扩展命令、G04 注释、D01/D02/D03 操作与光圈切换；
  缺 M02/未闭合扩展命令/非法 D 码报错且不修改输出（Round764，22 checks）。

### SPICE 电路网表
- 新增 ASL/Formats/SpiceNetlist.h：标题、元件行、.model/.subckt/.ends 指令、注释与写出往返；
  续行/缺标题/非法元件/unmatched .ends 报错且不修改输出（Round763，20 checks）。

### OpenStreetMap XML
- 新增 ASL/Formats/OsmXml.h：node/way/relation、tag/nd/member、属性实体反转义与写出往返；
  未闭合标签/缺 id/非法坐标报错且不修改输出（Round762，22 checks）。

### ESRI Shapefile
- 新增 ASL/Formats/Shapefile.h：100 字节头、Point/PolyLine/Polygon 记录、外接矩形与写出往返；
  文件码/版本/长度/记录越界错误报错且不修改输出（Round761，18 checks）。

### SWIFT MT940 对账单
- 新增 ASL/Formats/Mt940.h：:20:/:25:/:28C:/:60F:/:61:/:86:/:62F: 字段解析、金额校验与写出往返；
  非法行/余额/交易明细错误报错且不修改输出（Round760，24 checks）。

### NetFlow v5 导出包
- 新增 ASL/Formats/NetflowV5.h：24 字节头、48 字节流记录、地址/计数/端口字段与写出往返；
  版本/计数/长度/地址错误报错且不修改输出（Round759，20 checks）。

### TCP 段
- 新增 ASL/Formats/TcpSegment.h：20–60 字节头、选项、负载、IPv4 伪首部校验和计算与验证；
  头部/数据偏移/选项对齐错误报错且不修改输出（Round758，18 checks）。

### BGP-4 消息
- 新增 ASL/Formats/BgpMessage.h：16 字节标记与长度、OPEN/UPDATE/NOTIFICATION/KEEPALIVE 与路径属性；
  标记/长度/版本/属性越界报错且不修改输出（Round757，22 checks）。

### Diameter 消息
- 新增 ASL/Formats/DiameterMessage.h：20 字节头、24 位长度/命令码、AVP 与 vendor 标志、4 字节填充；
  版本/长度/AVP 越界错误报错且不修改输出（Round756，18 checks）。

### DHCPv4 报文
- 新增 ASL/Formats/Dhcpv4Message.h：236 字节固定头、magic cookie、TLV 选项与地址字段往返；
  截断/魔数/选项越界错误报错且不修改输出（Round755，18 checks）。

### TFTP 报文
- 新增 ASL/Formats/TftpMessage.h：RRQ/WRQ 文件与模式、选项键值、DATA/ACK/ERROR 与写出往返；
  截断/非法模式/空选项错误报错且不修改输出（Round754，18 checks）。

### ARP 报文
- 新增 ASL/Formats/ArpPacket.h：28 字节封装、硬件/协议地址、IPv4 文本转换与写出往返；
  格式/截断/地址非法错误报错且不修改输出（Round753，14 checks）。

### 以太网帧与 MAC 地址
- 新增 ASL/Formats/EthernetFrame.h：14 字节头、802.1Q VLAN 标签、MAC 地址解析/格式化与写出往返；
  截断/地址非法错误报错且不修改输出（Round752，18 checks）。

### ICMPv4 报文
- 新增 ASL/Formats/IcmpMessage.h：Echo 标识/序号、非回显 rest-of-header、校验和计算验证；
  头部/校验和错误报错且不修改输出（Round751，14 checks）。

### ZIP 存储归档
- 新增 ASL/Formats/ZipStore.h：本地文件头、中央目录、EOCD、CRC-32 校验与归档注释；
  EOCD/中央目录/CRC/路径错误报错且不修改输出（Round750，17 checks）。

### PNG 块容器
- 新增 ASL/Formats/PngChunks.h：8 字节签名、块长度/类型/数据、CRC-32 计算校验与 IHDR 宽高读取；
  签名/CRC/IHDR/IEND 错误报错且不修改输出（Round749，16 checks）。

### JPEG 标记段
- 新增 ASL/Formats/JpegSegments.h：SOI/段长度/负载、SOS 扫描数据字节填充与重启标记、EOI；
  SOI/EOI/长度错误报错且不修改输出（Round748，16 checks）。

### TIFF / EXIF IFD
- 新增 ASL/Formats/ExifTiff.h：II/MM 字节序、IFD 条目、内联/外置数据与整型读取、写出往返；
  字节序/魔数/类型/越界报错且不修改输出（Round747，22 checks）。

### SQLite 3 数据库文件头
- 新增 ASL/Formats/SqliteHeader.h：100 字节头、页大小/编码/计数器校验、varint 解码与写出；
  魔数/页大小/字段错误报错且不修改输出（Round746，16 checks）。

### COFF 目标文件
- 新增 ASL/Formats/CoffObject.h：文件头、节表、符号表、长名称字符串表与写出往返；
  头部/节/符号越界报错且不修改输出（Round745，14 checks）。

### Windows PE/COFF 可执行文件头
- 新增 ASL/Formats/PeHeader.h：MZ/PE 签名、COFF 头、PE32/PE32+ 可选头、节表与原始数据往返；
  DOS/PE 签名/偏移/节越界报错且不修改输出（Round744，20 checks）。

### Adobe Font Metrics 字体度量
- 新增 ASL/Formats/AfmMetrics.h：字体级度量、字符度量列表、字距对与规范写出；
  缺少起止标记/字符度量缺名报错且不修改输出（Round743，20 checks）。

### BDF 位图字体
- 新增 ASL/Formats/BdfFont.h：FONT/SIZE/FONTBOUNDINGBOX、属性块、字形 BBX 与位图行、写出往返；
  位图行数/非法十六进制行/缺失头尾报错且不修改输出（Round742，18 checks）。

### ZSoft PCX 图像
- 新增 ASL/Formats/PcxImage.h：128 字节头、RLE 编解码、尾部 256 色调色板与写出往返；
  头/尺寸/截断错误报错且不修改输出（Round741，12 checks）。

### ICO / CUR 图标容器
- 新增 ASL/Formats/IcoFile.h：ICONDIR 头、16 字节目录项、ICO/CUR 类型与多图像负载往返；
  头/负载越界报错且不修改输出（Round740，20 checks）。

### RIFF WAVE 音频
- 新增 ASL/Formats/WavAudio.h：RIFF/WAVE、fmt/data 块、PCM 参数与字节对齐校验、写出往返；
  非法头/缺块/格式错误报错且不修改输出（Round739，14 checks）。

### SemVer 版本范围匹配
- 新增 ASL/Formats/SemverRange.h：版本解析/比较、|| 与组、比较符、^/~、通配与连字符区间；
  版本格式/范围语法非法返回 false（Round738，18 checks）。

### RIFF / RIFX 通用块容器
- 新增 ASL/Formats/RiffChunk.h：RIFF/RIFX 字节序、LIST 递归、偶数字节填充与写出往返；
  魔数/块越界/填充截断报错且不修改输出（Round737，16 checks）。

### Windows BMP 图像
- 新增 ASL/Formats/BmpImage.h：BM 魔数、BITMAPINFOHEADER、4 字节行对齐与 8/24/32 位读写；
  魔数/尺寸/调色板错误报错且不修改输出（Round736，14 checks）。

### GIF87a/89a 图像与 LZW
- 新增 ASL/Formats/GifImage.h：逻辑屏幕、全局/局部色表、扩展子块、多帧与 LZW 编解码；
  魔数/码流/像素数错误报错且不修改输出（Round735，18 checks）。

### Truevision TGA 图像
- 新增 ASL/Formats/TgaImage.h：18 字节头、颜色表、原始与 RLE 像素编解码、写出往返；
  图像类型/尺寸/截断错误报错且不修改输出（Round734，14 checks）。

### Mach-O / Fat 二进制
- 新增 ASL/Formats/MachOFile.h：薄 64/32 位头、LC_SEGMENT_64/LC_SYMTAB/LC_UUID、Fat 多切片；
  魔数/加载命令/切片越界报错且不修改输出（Round733，16 checks）。

### QOI 无损图像编解码
- 新增 ASL/Formats/QoiImage.h：qoif 头、64 项索引与 RGB/RGBA/DIFF/LUMA/RUN 编解码；
  魔数/尾标/像素数错误报错且不修改输出（Round732，14 checks）。

### Windows .reg 注册表导出
- 新增 ASL/Formats/RegFile.h：版本头、键段、默认/字符串/DWORD/QWORD/HEX 值与续行；
  头/路径/赋值错误报错且不修改输出（Round731，18 checks）。

### IPv4 数据包
- 新增 ASL/Formats/Ipv4Packet.h：版本/IHL/总长度、校验和计算与验证、选项/负载与写出；
  校验和不匹配/非法地址报错且不修改输出（Round730，16 checks）。

### DNS 线格式报文
- 新增 ASL/Formats/DnsMessage.h：12 字节头、名称压缩指针、A/AAAA/CNAME/MX/TXT 记录与写出；
  指针环/截断/非法 RDATA 报错且不修改输出（Round729，24 checks）。

### STUN 消息
- 新增 ASL/Formats/StunMessage.h：20 字节头、magic cookie、4 字节对齐 TLV 属性与写出往返；
  长度/cookie/事务标识错误报错且不修改输出（Round728，16 checks）。

### RFC 5322 电子邮件消息
- 新增 ASL/Formats/EmlMessage.h：头字段折叠展开、正文、大小写不敏感取值与 CRLF 写出；
  缺冒号/悬空续行/非法名字报错且不修改输出（Round727，16 checks）。

### RFC 5545 RRULE 重复规则
- 新增 ASL/Formats/Rrule.h：频率/步长/COUNT/UNTIL/BYDAY/BYMONTH/BYMONTHDAY 解析写出与日期匹配；
  未知部件/冲突结束条件/非法步长报错且不修改输出（Round726，26 checks）。

### LDAP 搜索过滤器
- 新增 ASL/Formats/LdapFilter.h：RFC 4515 复合/比较/存在/子串/可扩展匹配与写出往返；
  括号不匹配/空复合/缺属性报错且不修改输出（Round725，24 checks）。

### MQTT 3.1.1 控制报文
- 新增 ASL/Formats/MqttPacket.h：可变剩余长度、CONNECT/CONNACK/PUBLISH/SUBSCRIBE/PING、写出往返；
  非法类型/标志/长度报错且不修改输出（Round724，20 checks）。

### SoundFont 2 音色库
- 新增 ASL/Formats/Sf2SoundFont.h：INFO/sdta/pdta LIST、phdr/shdr 固定记录与 RIFF 写出往返；
  魔数/块溢出/记录长度错误报错且不修改输出（Round723，22 checks）。

### Khronos Texture 1 容器
- 新增 ASL/Formats/KtxTexture.h：64 字节头、键值对元数据、mip 级 4 字节对齐与写出往返；
  标识/尺寸/截断/尾随字节报错且不修改输出（Round722，18 checks）。

### Sun Raster 图像
- 新增 ASL/Formats/SunRaster.h：32 字节大端头、调色板、PackBits RLE 编解码与写出往返；
  魔数/深度/行宽/截断错误报错且不修改输出（Round721，24 checks）。

### Sun/NeXT AU 音频容器
- 新增 ASL/Formats/AuSound.h：.snd 头、编码/采样率/声道、注释对齐、未知长度与写出往返；
  魔数/偏移/参数错误报错且不修改输出（Round720，24 checks）。

### UBJSON 通用二进制 JSON
- 新增 ASL/Formats/Ubjson.h：全标量标记、动态与优化容器、H 大长度、二进制写出往返；
  非法标记/截断/尾随字节报错且不修改输出（Round719，30 checks）。

### TSV 表格
- 新增 ASL/Formats/Tsv.h：表头、引号字段、转义/换行/制表符、列数一致校验与规范写出；\n  未闭合引号/列数不一致/空表报错且不修改输出（Round718，22 checks）。

### Org-mode 大纲
- 新增 ASL/Formats/OrgMode.h：标题层级、TODO/标签解析、正文与 preamble、规范写出；\n  空标题/非法层级报错且不修改输出（Round717，22 checks）。

### SFZ 采样器配置
- 新增 ASL/Formats/Sfz.h：global/group/region 段、opcode、引号值、注释与写出；\n  段外 opcode/空段名/缺等号报错且不修改输出（Round716，20 checks）。

### PHYLIP 顺序比对
- 新增 ASL/Formats/Phylip.h：taxa/sites 头、跨行序列、字符集校验与规范写出；\n  头部/长度/字符错误报错且不修改输出（Round715，18 checks）。

### BED 基因组区间
- 新增 ASL/Formats/Bed.h：3–12 列、坐标/链校验、track/browser 忽略、规范写出；\n  列数/区间/链方向错误报错且不修改输出（Round714，22 checks）。

### FITS 头卡
- 新增 ASL/Formats/FitsHeader.h：80 字符卡、字符串/注释、END 与 2880 字节块写出；\n  长度/缺 END/关键字超长报错且不修改输出（Round713，20 checks）。

### DWARF 行号表
- 新增 ASL/ReverseEngineering/DwarfLineTable.h：v2/v3/v4 头部、特殊/标准/扩展\n  操作码执行、end_sequence 复位与文件/目录表（Round712，44 checks）。

### 内联小缓冲
- 新增 ASL/Memory/SmallBuffer.h：内联容量 + 按需升级堆、Resize 清零、Append、\n  Reserve 不缩容与移动语义（Round711，54 checks）。

### TypeScript 接口生成器
- 新增 ASL/CodeDom/TypeScriptEmitter.h：export interface、readonly/可选字段、\n  注释与类型映射、标识符校验（Round710，32 checks）。

### COFF 目标文件解析
- 新增 ASL/ReverseEngineering/CoffSymbols.h：文件头/节表/符号表/字符串表、\n  长名字间接寻址、辅助符号跳过与越界校验（Round709，44 checks）。

### JSON-RPC 2.0 分派器
- 新增 ASL/Net/JsonRpcDispatcher.h：方法表、单条/批量请求、通知跳过与\n  -32700/-32600/-32601/-32602 错误码（Round708，36 checks）。

### SSE 写出器
- 新增 ASL/Net/SseWriter.h：id/event/retry/data 字段顺序、多行 data、CRLF 归一、\n  注释心跳与换行校验（Round707，34 checks）。

### HTTP 中间件管道
- 新增 ASL/Net/HttpMiddleware.h：洋葱执行顺序、短路、后置响应头、路径前缀与\n  默认 404（Round706，25 checks）。

### HTTP 路由表
- 新增 ASL/Net/HttpRouter.h：字面/参数/通配段匹配、查询串剥离、方法通配与\n  字面优先（Round705，63 checks）。

### 二进制字符串提取
- 新增 ASL/ReverseEngineering/StringExtractor.h：ASCII/UTF-16LE 扫描、最小长度、\n  空格裁剪与偏移归并（Round704，34 checks）。

### proto3 schema 生成器
- 新增 ASL/CodeDom/ProtoSchemaGenerator.h：message/service/RPC 渲染、repeated 与\n  三种 stream 方向、字段编号与重名校验（Round703，36 checks）。

### SQL DDL 生成器
- 新增 ASL/CodeDom/SqlDdlGenerator.h：CREATE TABLE、单列/复合主键、外键、\n  IF NOT EXISTS、MySQL 反引号与类型映射（Round702，51 checks）。

### C# 模型类生成器
- 新增 ASL/CodeDom/CSharpEmitter.h：using/命名空间/文档注释/自动属性/可空标注/\n  ToString 生成与标识符校验（Round701，44 checks）。

### Forth 解释器
- 新增 ASL/Scripting/ForthInterpreter.h：数据栈+字典+线程化代码、if/else/then、\n  begin/until、35 个内建词、递归与步数保护（Round700，77 checks）。

### Scheme 解释器
- 新增 ASL/Scripting/SchemeInterpreter.h：S 表达式解析、词法作用域闭包、quote/if/\n  define/set!/lambda/let/cond 特殊形式与 35 个内建函数、步数与深度双保护（Round699，125 checks）。

### 寄存器虚拟机
- 新增 ASL/Scripting/RegisterMachine.h：三地址指令集、32 个 64 位寄存器与 64K 内存单元、\n  标签汇编/反汇编往返、除零与越界/步数保护（Round698，74 checks）。

## 2026-12-17

### Makefile
- 新增 ASL/Formats/Makefile.h：变量赋值、目标/依赖、Tab 配方与续行解析写出；\n  无目标配方/空变量名报错且不修改输出（Round697，22 checks）。

### .gitignore 规则
- 新增 ASL/Formats/GitIgnore.h：glob/否定/目录限定/转义、后序优先路径匹配与写出；\n  空规则报错且不修改输出（Round696，26 checks）。

### sitemap.xml 站点地图
- 新增 ASL/Formats/SitemapXml.h：urlset/url、loc/lastmod/changefreq/priority、实体转义与写出；\n  缺 urlset/loc/未闭合标签报错且不修改输出（Round695，22 checks）。

### sudoers 配置
- 新增 ASL/Formats/Sudoers.h：Defaults/授权规则、反斜杠续行、注释与写出；\n  非法规则/悬空续行报错且不修改输出（Round694，19 checks）。

### Apache HTTP 配置
- 新增 ASL/Formats/ApacheConfig.h：全局指令、单层 Section 块、引号参数与规范缩进写出；\n  未闭合/错配/嵌套标签报错且不修改输出（Round693，22 checks）。

### logrotate 配置
- 新增 ASL/Formats/LogrotateConf.h：全局指令、路径块、内联块、注释与缩进写出；\n  缺花括号/空路径/缺参数报错且不修改输出（Round692，22 checks）。

### sysctl.conf 配置
- 新增 ASL/Formats/SysctlConf.h：等号/空格语法、注释、CRLF 与规范写出；\n  缺值/空键报错且不修改输出（Round691，18 checks）。

### EditorConfig
- 新增 ASL/Formats/EditorConfig.h：root/glob 段、大小写规范化、注释与写出往返；\n  缺括号/缺等号/段外键报错且不修改输出（Round690，22 checks）。

### X12 EDI 交换文件
- 新增 ASL/Formats/X12Edi.h：ISA/IEA 封装、段与元素解析、组件原样保留与规范写出；\n  缺封装/非法段标识报错且不修改输出（Round689，20 checks）。

### FIX 协议消息
- 新增 ASL/Formats/FixProtocol.h：SOH/| 分隔、tag=value、10 校验和验证与重算；\n  非法标签/校验和不匹配报错且不修改输出（Round688，24 checks）。

### PDB 蛋白质坐标
- 新增 ASL/Formats/Pdb.h：TITLE/ATOM/HETATM 固定列、坐标与 B 因子、规范写出；\n  列不足/数值非法/无原子报错且不修改输出（Round687，30 checks）。

### AIFF 音频容器
- 新增 ASL/Formats/Aiff.h：FORM/COMM/SSND、80 位扩展采样率、奇数块填充与写出往返；\n  魔数/长度/参数错误报错且不修改输出（Round686，26 checks）。

### Graphviz DOT 图描述
- 新增 ASL/Formats/GraphvizDot.h：有向/无向图、默认属性、边链、子图嵌套与规范缩进写出；\n  缺括号/非法箭头/缺属性报错且不修改输出（Round685，34 checks）。

### RDF Turtle
- 新增 ASL/Formats/Turtle.h：前缀、IRI、字面量/@lang/^^type 与 ;/, 三元组缩写；\n  缺句点/前缀/宾语报错且不修改输出（Round684，28 checks）。

### LDIF 目录交换格式
- 新增 ASL/Formats/Ldif.h：dn/属性/Base64 标记、续行折叠与多条目写出；\n  缺 dn/缺冒号/非法续行报错且不修改输出（Round683，28 checks）。

### NFS exports 导出表
- 新增 ASL/Formats/Exports.h：导出路径、多客户端规格、括号选项校验、注释与写出往返；\n  缺客户端/非法规格报错且不修改输出（Round682，20 checks）。

### resolv.conf 读写
- 新增 ASL/Formats/ResolvConf.h：指令参数、注释、CRLF 与规范写出；\n  缺参数/非法条目报错且不修改输出（Round681，18 checks）。

### GFF3 基因组注释
- 新增 ASL/Formats/Gff3.h：元信息、9 列特征、坐标/链/相位校验与写出往返；\n  非法版本/列数/坐标报错且不修改输出（Round680，26 checks）。

### VCF 变异文件
- 新增 ASL/Formats/Vcf.h：元信息、#CHROM 表头、Tab 字段与样本列、写出往返；\n  缺表头/列数/位置非法报错且不修改输出（Round679，22 checks）。

### Clustal 多序列比对
- 新增 ASL/Formats/Clustal.h：分块比对解析、Id 顺序保持、60 列规范写出；\n  缺头/长度不一致/非法行报错且不修改输出（Round678，24 checks）。

### Newick 系统发育树
- 新增 ASL/Formats/Newick.h：嵌套子树、枝长、单引号标签与规范写出；\n  缺分号/非法枝长/括号错误报错且不修改输出（Round677，27 checks）。

### fstab 挂载表
- 新增 ASL/Formats/Fstab.h：6 列解析、注释、CRLF、默认选项写出与字段校验；\n  字段数/数值非法报错且不修改输出（Round676，28 checks）。

### hosts 主机映射
- 新增 ASL/Formats/HostsFile.h：IP/多别名、# 注释、CRLF 与规范写出；\n  缺主机名/非法条目报错且不修改输出（Round675，20 checks）。

### VMware VMX 配置
- 新增 ASL/Formats/Vmx.h：键值、引号与转义、重复键、注释解析与规范写出；\n  缺等号/空键/未闭合引号报错且不修改输出（Round674，34 checks）。

### crontab 计划任务
- 新增 ASL/Formats/Crontab.h：5 字段/特殊 @ 条目、引号命令、注释解析与写出；\n  字段缺失/非法时间域报错且不修改输出（Round673，32 checks）。

### Git 配置
- 新增 ASL/Formats/GitConfig.h：section/subsection、键值与引号/转义、注释；\n  缺括号/缺等号/空键/非法转义报错且不修改输出（Round672，35 checks）。

### OpenSSH 配置
- 新增 ASL/Formats/SshConfig.h：全局项、Host/Match 块、引号值与 # 注释；\n  缺值/非法块写出报错且不修改输出（Round671，38 checks）。

### EDN 数据格式
- 新增 ASL/Formats/Edn.h：标量/关键字/字符串转义、vector/list/map/set 嵌套解析；\n  注释与 #_ 丢弃、规范写出、未闭合/奇数映射/非法转义报错不改输出（Round670，40 checks）。

### PGN 棋谱
- 新增 ASL/Formats/Pgn.h：标签对转义、走法记号、{} 注释、; 行注释与写出；\n  未闭合/缺引号/多余分隔符报错且不修改输出（Round669，38 checks）。

### SGF 棋谱树
- 新增 ASL/Formats/Sgf.h：节点属性、多值、嵌套变化、转义与集合写出；\n  缺失括号/空树/属性无值报错且不修改输出（Round668，40 checks）。

### Nginx 配置
- 新增 ASL/Formats/NginxConfig.h：指令/嵌套块、注释与引号参数、规范缩进写出；\n  未闭合块/缺失分号/空指令报错且不修改输出（Round667，36 checks）。

### systemd unit 配置
- 新增 ASL/Formats/SystemdUnit.h：section、键值、反斜杠续行、引号与转义；\n  注释/CRLF/重复键/悬空续行校验且不修改输出（Round666，36 checks）。

### XDG Desktop Entry
- 新增 ASL/Formats/DesktopEntry.h：分组、本地化键、转义值、注释与必填键校验；\n  CRLF 与写出往返，错误不改输出（Round665，38 checks）。

### DNS zone 文件
- 新增 ASL/Formats/DnsZone.h：/、SOA/A/AAAA/CNAME/MX/NS/TXT 记录与注释；\n  非法指令/类型/缺失值报错且不修改输出（Round664，38 checks）。

### WARC 网络归档
- 新增 ASL/Formats/Warc.h：版本行、头字段、Content-Length 负载与多记录分隔；\n  长度不符/缺失字段/截断内容报错且不修改输出（Round663，38 checks）。

### BibTeX 文献库
- 新增 ASL/Formats/Bibtex.h：条目/字段、嵌套括号、引号与数字值、@string 宏展开；\n  注释忽略与未闭合/缺失分隔符错误不改输出（Round662，40 checks）。

### FASTA 生物序列
- 新增 ASL/Formats/Fasta.h：多行序列拼接、注释忽略、60 列折行与写出往返；\n  无效字符/缺失头部/空记录报错且不修改输出（Round661，34 checks）。

### FASTQ 测序 reads
- 新增 ASL/Formats/Fastq.h：四行记录、多行序列/质量拼接、CRLF 与写出往返；\n  质量长度/缺失分隔符/空记录报错且不修改输出（Round660，36 checks）。

### Unix ar 归档
- 新增 ASL/Formats/ArArchive.h：60 字节成员头、十进制元数据、偶数填充与短文件名；\n  非法魔数/字段/填充报错且不修改输出（Round659，42 checks）。

### CPIO newc 归档
- 新增 ASL/Formats/Cpio.h：070701 头、成员元数据、4 字节对齐与 TRAILER；\n  截断/非法头/缺失结束记录报错且不修改输出（Round658，42 checks）。

### HLS M3U8 播放列表
- 新增 ASL/Formats/M3u8.h：master/media 列表、EXTINF/STREAM-INF 属性、写出往返；\n  缺失头/非法时长/混用列表报错且不修改输出（Round657，42 checks）。

### Apple ICNS 图标容器
- 新增 ASL/Formats/Icns.h：icns 魔数、块类型与大端长度、字节往返；\n  截断/超长/尾随数据/非法类型报错且不修改输出（Round656，36 checks）。

### NMEA 0183 语句
- 新增 ASL/Formats/Nmea.h：语句头、字段拆分、XOR 校验和、CRLF 多行与写出往返；\n  前缀/校验和/头部错误不修改输出（Round655，40 checks）。

### VCD 波形转储
- 新增 `ASL/Formats/Vcd.h`：$date/$version/$timescale/$scope/$var 声明、标量与向量变化、
  时间戳与写出往返；未终止声明/非法位宽/错误变化报错且不修改输出（Round654，57 checks）。

### Weka ARFF 数据集
- 新增 `ASL/Formats/Arff.h`：@RELATION/@ATTRIBUTE/@DATA、名义/数值/日期/字符串属性、
  稠密与稀疏行、缺失值与 CRLF/注释；非法属性或数据报错且不修改输出（Round653，55 checks）。

### basE91 编码
- 新增 `ASL/Formats/Base91.h`：标准 91 字符字母表编解码、空/单字节/全 256 字节往返、
  已知向量与非法字符报错且不修改输出（Round652，37 checks）。

### RFC 5424 syslog
- 新增 `ASL/Formats/Syslog.h`：PRI/版本/头部字段/结构化数据/消息解析与写出、NILVALUE、
  转义与多 SD 元素；优先级/版本/字段空白/未闭合 SD 报错且不修改输出（Round651，37 checks）。

### Netpbm P1-P6 图像
- 新增 `ASL/Formats/Netpbm.h`：PBM/PGM/PPM 的 ASCII 与二进制解析/写出、注释与位打包、
  像素范围与截断/尾随数据校验；失败不修改输出（Round650，42 checks）。

### HL7 v2 管道消息
- 新增 `ASL/Formats/Hl7.h`：段/字段解析（空字段保留、MSH 编码字符特例）、CR/LF/CRLF
  行分隔、写出往返、分量切分与 \F\/\S\/\T\/\R\/\E\ 转义编解码；
  非法段名/缺少分隔符报错且不修改输出（Round649，38 checks）。

### S-expression
- 新增 `ASL/Formats/Sexpr.h`：原子/字符串/嵌套列表解析与规范写出、行注释、字符串转义、
  括号与转义错误校验；失败不修改输出（Round648，32 checks）。

### Wavefront MTL 材质库
- 新增 `ASL/Formats/MtlMaterial.h`：newmtl 与 Ka/Kd/Ks/Ns/d/illum/贴图解析、未知指令
  忽略、材质重名与缺失字段报错、规范写出（Round647，37 checks）。

### PLY 网格
- 新增 `ASL/Formats/PlyMesh.h`：PLY ASCII 顶点/面解析与写出、头部元素/属性声明、
  注释忽略、索引越界与尾部多余内容校验；失败不修改输出（Round646，35 checks）。

### Motorola S-record
- 新增 `ASL/Formats/Srec.h`：S0-S9 记录解析/写出、地址宽度表、校验和、地址越界与
  数据约束；非法前缀/类型/长度/校验和报错且不修改输出（Round645，32 checks）。

### Intel HEX 固件记录
- 新增 `ASL/Formats/IntelHex.h`：记录解析/写出、校验和、扩展地址与 EOF 约束；
  非法十六进制/长度/校验和/EOF 位置报错且不修改输出（Round644，34 checks）。

### Base85 编码
- 新增 `ASL/Formats/Base85.h`：Adobe Ascii85（z 缩写、`<~ ~>`、部分末组）与 Z85
  （RFC 32 字符表、4/5 倍数长度）；非法字符/z 错位/溢出报错且不修改输出（Round643，38 checks）。

### Base58 编码
- 新增 `ASL/Formats/Base58.h`：默认 Bitcoin 字母表与自定义 58 字符字母表、前导零
  保留、二进制往返、字母表合法性校验；非法字符报错且不修改输出（Round642，31 checks）。

### Base32 编码
- 新增 `ASL/Formats/Base32.h`：RFC 4648 编解码、可选填充、无填充/小写/空白宽容解码、
  二进制安全与尾随位校验；非法字符/填充/长度报错且不修改输出（Round641，40 checks）。

### LRC 歌词
- 新增 `ASL/Formats/Lrc.h`：元数据标签（ti/ar/al/by/offset）、[mm:ss.xx|xxx] 多时间标签
  展开与无小数时间、规范写出；非法时间/偏移报错且不修改输出（Round640，31 checks）。

### KML 地理标记
- 新增 `ASL/Formats/Kml.h`：Document/Placemark/Point/LineString/Polygon 轻量解析与写出，
  坐标串（经度,纬度[,海拔]）、闭合多边形与点数校验、XML 实体与命名空间前缀；
  非法结构/坐标报错且不修改输出（Round639，39 checks）。

### XSPF 播放列表
- 新增 `ASL/Formats/Xspf.h`：playlist/trackList/track 的 location/title/creator/duration
  解析，支持 XML 声明、注释、CDATA、命名空间前缀与实体解码；结构错误/非法时长/
  缺 location 报错，失败不改输出（Round638，44 checks）。

### PLS 播放列表
- 新增 `ASL/Formats/Pls.h`：`[playlist]` 解析（大小写不敏感、BOM/CRLF、注释）、
  `NumberOfEntries` 一致性校验、重复键与缺失 FileN 报错、规范写出；
  失败不修改输出（Round637，44 checks）。

### SARIF 2.1.0 静态分析结果
- 新增 `ASL/Formats/Sarif.h`：runs/tool.driver/results 解析、级别白名单
  （none/note/warning/error，缺省 warning）、消息必填、位置（uri/startLine/
  startColumn/endLine）、计数与规范写出（$schema/version/runs）；
  结构非法均报错且不修改输出（Round636，71 checks）。

### JUnit XML 测试报告
- 新增 `ASL/Formats/JUnitXml.h`：testsuites/testsuite 两种根、通过/失败/错误/跳过
  四态、message 与失败详情、计数推导与写出、单套件根兼容；XML 损坏或根元素不符
  均报错且不修改输出（Round635，56 checks）。

### Wizard 步骤向导
- 新增 `ASL/Gui/GuiWizard.h`：步骤列表（标题/描述/可前进标记）、前进后退与
  完成/取消回调、首末步边界、键盘（Left/PageUp、Right/PageDown/Enter、Escape）、
  底部三按钮命中、步骤圆点与内容区渲染；XAML 注册 `Wizard` 与
  `Steps`/`CurrentIndex`/`StepHeaderHeight`（Round634，84 checks）。

### WKT 几何文本
- 新增 `ASL/Formats/Wkt.h`：7 种几何（复用 `GeoGeometry`）、Z/M/ZM 维度标记、
  `SRID=` 前缀、`EMPTY` 空几何、MULTIPOINT 两种写法、大小写不敏感类型名、
  规范大写写出（%.15g）；缺括号/坐标维数不足/非数字/尾部多余等均报错且不修改输出
  （Round633，90 checks）。

### RDF N-Triples
- 新增 `ASL/Formats/Ntriples.h`：IRI / 空白节点 / 字面量（`@lang`、`^^<datatype>`）、
  `\"`/`\\`/`\n`/`\r`/`\t` 与 `\uXXXX`/`\UXXXXXXXX` 转义（含码点合法性）、
  注释与空行忽略、带行号的错误、规范写出；失败不修改输出（Round632，65 checks）。

### Valve VDF / KeyValues
- 新增 `ASL/Formats/Vdf.h`：键值对与嵌套容器、双引号与裸 token、`\"`/`\\`/`\n`/
  `\t` 转义、`//` 与 `/* */` 注释、`Find`/`GetValue` 便捷查找、Tab 缩进写出；
  缺值、缺 `}`、多余 `}`、字符串/块注释未闭合均报错且不修改输出
  （Round631，57 checks）。

### netstring 编码
- 新增 `ASL/Formats/Netstring.h`：`<长度>:<负载>,` 编解码、二进制安全、
  前导零长度、连续解码（DecodeAll）与带偏移的单条读取；缺长度/冒号/逗号、
  长度越界、尾部多余数据均报错且不修改输出（Round630，61 checks）。

### pcapng 抓包文件
- 新增 `ASL/Formats/PcapNg.h`：SHB/IDB/EPB 三种块、大小端自动识别（写出固定小端）、
  接口 if_name/if_tsresol 选项、包时间戳与原始长度、未知块跳过、
  `TimestampSeconds` 换算；块长度不一致、截断、魔数错误均不修改输出
  （Round629，52 checks）。

### JSON Lines
- 新增 `ASL/Formats/Jsonl.h`：逐行解析任意 JSON 值、空行与 `#` 注释可配置跳过、
  单行长度上限、错误文本带 1 基行号、写出为一行一个紧凑 JSON；任一行非法时
  整体失败且不修改输出（Round628，52 checks）。

### LZF 块压缩
- 新增 `ASL/Compression/Lzf.h`：liblzf 兼容流格式（<32 为文字段，否则为
  长度码 + 距离的回引用）、13 位窗口与 264 字节最长匹配、16 位哈希贪心匹配、
  解压严格校验截断/越界回引用/期望长度（Round627，43 checks）。

### XBEL 书签
- 新增 `ASL/Formats/Xbel.h`：bookmark/folder/separator 三类节点、href/id/
  added/modified/folded 属性、title/desc 子元素、文件夹递归嵌套、未知元素忽略、
  递归节点计数与书签计数、缩进写出；根元素不符或 XML 损坏均不修改输出
  （Round626，53 checks）。

### OPML 大纲
- 新增 `ASL/Formats/Opml.h`：head（title/dateCreated/dateModified/ownerName/
  ownerEmail）、outline 递归嵌套与 text/title/type/xmlUrl/htmlUrl 属性、
  属性名大小写不敏感（xmlurl 亦可）、递归计数与缩进写出；根元素/body 缺失与
  XML 损坏均报错且不修改输出（Round625，53 checks）。

### GPX 轨迹文件
- 新增 `ASL/Formats/Gpx.h`：wpt/rte/trk（多 trkseg）解析、lat/lon/ele/time/name/
  cmt/desc 保真、命名空间按本地名匹配（支持 gpx: 前缀）、坐标与海拔合法性校验、
  metadata/name、写出固定 GPX 1.1 与 %.15g 数值；错误均不修改输出
  （Round624，88 checks）。

### GeoJSON 读写
- 新增 `ASL/Formats/GeoJson.h`：FeatureCollection / 单个 Feature / 裸几何三种顶层、
  7 种几何（含递归 GeometryCollection）、properties 与坐标原样保留、数字 id
  文本化、坐标点计数、经纬度包围盒；结构错误均返回 false 且不修改输出
  （Round623，102 checks）。

### EDIFACT 交换文件
- 新增 `ASL/Formats/Edifact.h`：UNA 服务字符串建议（6 个服务字符）、段/元素/组件
  三级拆分、释放字符还原（`??`、`?+`、`?:`、`?'`）、空组件保留、CR/LF 忽略、
  自定义分隔符读写；未终止段、空标签、UNA 不完整、空文档均报错且不修改输出
  （Round622，86 checks）。

### GEDCOM 族谱文本
- 新增 `ASL/Formats/Gedcom.h`：层级记录树（0 = 记录）、`@XREF@` 标识、
  CONC/CONT 值续接、`@@` 转义往返、按 Xref/标签查找、`FindChild`/`ChildValue`/
  `CountChildren`；层级跳跃、行格式、标签字符、未闭合 Xref 均报错且不修改输出
  （Round621，88 checks）。

### QIF 账目读写
- 新增 `ASL/Formats/Qif.h`：`!Type:` 类型行与 `^` 结束的记录、D/T/P/M/L/N/C/A
  字段、未知字段按原字母保留并可往返、CRLF 与末尾缺 `^` 容错；
  `TryParseAmount`（千位逗号、括号负数、正负号、最多两位小数）与
  `TryParseDate`（MM/DD/YYYY、M/D/YY、YYYY-MM-DD、可选 DD/MM/YYYY，含闰年校验）
  （Round620，94 checks）。

### uuencode / begin-base64
- 新增 `ASL/Formats/Uuencode.h`：经典 6 位编码（行首字节数 + 32、6 位值 + 32）、
  `begin`/`` ` ``/`end` 结构、八进制权限与含空格文件名、行宽钳制、
  `begin-base64` 变体（60 列 Base64 + `====`）；越界字符、截断、缺 begin/`====`
  返回 false 且不修改输出（Round619，62 checks）。

### NotificationCenter 通知中心
- 新增 `ASL/Gui/GuiNotificationCenter.h`：按 Id 去重更新并重置计时、`Update(nowMs)`
  按毫秒过期（0 为常驻）、MaxVisible 上限制与最旧淘汰、四角堆叠布局、
  点击 "x" 关闭/点击卡片激活、方向键与 Home/End/Enter/Delete/Escape、
  级别强调色；XAML 注册 `NotificationCenter` 与 `MaxVisible`/`ItemWidth`/`ItemHeight`
  （Round618，96 checks）。

### yEnc 编解码
- 新增 `ASL/Formats/YEnc.h`：`=ybegin`/`=ypart`/`=yend` 头尾解析、关键字符
  （NUL/LF/CR/`=`）转义解码、列宽换行、分段 part/total 与 pcrc32/crc32 校验、
  头部前后的无关文本容忍；校验失败或 size 不符时返回 false 且不修改输出
  （Round617，82 checks）。

### KanbanBoard 看板
- 新增 `ASL/Gui/GuiKanbanBoard.h`：多列卡片数据结构、按 Id 查找、选中钳制与
  方向键/Home/End/Page 导航、Enter 激活、跨列与同列移动（同列下移自动补偿）、
  列头计数、强调色条与选中边框绘制；XAML 注册 `KanbanBoard` 与
  `ColumnWidth`/`CardHeight`/`ShowCardCount`（Round616，145 checks）。

### PEM / ASCII armor 解析与生成
- 新增 `ASL/Cryptography/Pem.h`：多块解析（允许 BEGIN 之前的前导文本）、RFC 1421
  头部读写、`Proc-Type`/`DEK-Info` 加密判定、PGP `=CRC` 校验行与 CRC-24、
  Base64 行宽/CRLF/校验行生成、标签合法性校验；失败时不修改输出（Round615，78 checks）。

### Mbox 邮件夹拆分与合并
- 新增 `ASL/Formats/Mbox.h`：按行首 `From ` 分隔、头部折行合并、正文 `>From `
  还原一层、CRLF 归一化；`Join` 重新转义并以 CRLF 连接；解析失败不修改输出
  （Round614，43 checks）。

### CUE 表解析与生成
- 新增 `ASL/Formats/CueSheet.h`：全局/轨道字段、引号值、INDEX/PREGAP/FLAGS、
  mm:ss:ff ↔ 帧换算、未知命令忽略与非法命令拒绝、ToString 往返（Round613，71 checks）。

### CommandPalette 命令面板
- 新增 `ASL/Gui/GuiWinUICommandPalette.h`：实时过滤（标题/副标题、大小写不敏感）、
  选中钳制、Open/Close 回调、字符输入/退格、上下/Home/End/Page/滚轮、Enter
  触发、点击行触发；XAML 注册 `Items`/`IsOpen`/`Placeholder`/`Query`/`MaxVisible`/
  `PanelWidth`（Round612，87 checks）。

### TextRank 句子排序与关键词抽取
- 新增 `ASL/Text/TextRank.h`：中英句子切分、ASCII/CJK 切词与英文停用词、
  对数长度相似度、句子 PageRank 排序与窗口共现图关键词（Round611，51 checks）。

### HTTP Archive（HAR）
- 新增 `ASL/Formats/HarFile.h`：HAR 1.2 请求/响应/头部/查询/POST/内容/分段
  时间解析与生成，基于 `JsonValue` 往返；非法结构拒绝且不修改输出（Round610，55 checks）。

### robots.txt 解析与访问判定
- 新增 `ASL/Formats/RobotsTxt.h`：分组与多代理、注释/畸形行忽略、最长匹配
  且同长 Allow 优先、`*` 通配与 `$` 锚定、User-agent 前缀匹配与 `*` 回退、
  Sitemap 与 Crawl-delay（Round609，53 checks）。

### .netrc 解析与生成
- 新增 `ASL/Formats/Netrc.h`：machine/default 记录、login/password/account、
  `macdef` 多行宏、行首注释与空行、default 回退查找、`ToString` 往返。
- Round608 共 4 小节 45 checks。

### JSON5 解析与序列化
- 新增 `ASL/Formats/Json5.h`：注释、无引号键、单引号、尾随逗号、十六进制、
  `Infinity`/`NaN`、`\xHH`/`\uHHHH`（代理对）与续行；`Json5Options` 可收紧为
  严格 JSON，错误信息带行列号；`Serialize` 支持无引号键/单引号/缩进/尾随逗号。
- Round607 共 5 小节 72 checks。

### 文档整理
- `PROGRESS.md` 去重并补齐第 599–606 批索引；修复 Round603 未使用返回值告警。

## 2026-12-15

### WebUi 库模块
- 新增 `ASL/WebUi` 模块：`Html.h`（转义/元素/文档）、`Controls.h`（表单与表格控件）、
  `WebApp.h`（路由、WebResponse、查询串解析与 HttpResponseMessage 桥接）。
- 新增 `Docs/WebUi.md` 并接入文档站；模块数更新为 54。

### 交互 WebUI 与文档导航
- 新增 `Docs/webui/`：零依赖单页 WebUI，包含模块浏览、API 速览、GUI 控件交互示意、
  Agent 工具选择与工具链 JSON 演练；支持深浅色与全局搜索。
- 修复文档站侧栏“扩展”重复项；导航统一增加 WebUI 演示入口；
  首页简介与能力卡片补充 Agent/WebUI 描述。

### 工具链编排
- 新增 `Extension/Agent/ToolChain.h`：顺序执行工具链，用前序结果渲染后续参数，
  注册 `run_chain` Agent 工具；支持 alias/stepN 变量、maxSteps 上限、
  失败时返回 failedStep 与部分结果。
- `Docs/Extensions.md` 补充工具链定义与结果格式。

### 工具弹性包装
- 新增 `Extension/Agent/ToolResilience.h`：用 `Extension/Utility/RetryPolicy` 与
  `LruCache` 包装已注册工具，提供重试、成功结果缓存、统计与可读失败文本；
  包装工具继承源 schema，可参与 ToolPrompt 生成。
- `Docs/Extensions.md` 补充 ToolResilience 用法与生命周期说明。

### 工具提示词与错误可见性
- 新增 `Extension/Agent/ToolPrompt.h`：从 `ToolRegistry` 的 schema 一次遍历生成
  Markdown / 紧凑签名 / JSON / 名称列表，并提供 `RenderPrompt` 接入 `PromptBuilder`
  的 `{{tools}}` 模板变量。
- 修复 `UtilityTools` 静默失败：未知脱敏类型、非法模板变量、非法 JSON 文档
  现在返回明确的错误文本。
- `Docs/Extensions.md` 补充 ToolPrompt 与工具错误约定。

### 脚本定义工具与执行期重入修复
- 修复 `ToolRegistry::TryExecute` 持有处理器引用调用的问题：处理器内注册/注销工具
  会使存储重新分配，改为先复制处理器再调用。
- `ScriptBridge` 新增 `defineTool` 脚本宿主函数与 `DefineTool` C++ 接口：
  用脚本注册 Agent 工具（参数数组 JSON、工具体、语言可选），支持工具体内重入定义。
- `ScriptTool::ParseLanguage` 先去首尾空白再判断语言；去除多余捕获。
- `Docs/Extensions.md` 新增 `defineTool` 与生命周期/重入说明。

### Extension/Agent 联动层
- 新增 `Extension/Agent/ScriptBridge.h`：脚本内 `callTool` / `hasTool` / `listTools`，
  宿主侧 `RunScript` 将脚本返回值转为 JSON；回调不捕获桥自身，桥析构后仍可用。
- 新增 `Extension/Agent/ScriptTool.h`：`run_script` Agent 工具，支持 js/ts/lua/bf，
  注入并恢复全局 `args`，返回标准 `{ok,value}` / `{ok,error}` JSON。
- 新增 `Extension/Agent/UtilityTools.h`：`slugify`、`mask_secret`、`render_template`、
  `json_diff` 四类适配器，联动 Extension/Text 与 Extension/Formats。
- 文档新增 `Docs/Extensions.md` 并在 Web 站点加入“扩展”页面。

### Extension/Agent 联动层
  宿主侧 `RunScript` 将脚本返回值转为 JSON；回调不捕获桥自身，桥析构后仍可用。
  注入并恢复全局 `args`，返回标准 `{ok,value}` / `{ok,error}` JSON。
  `json_diff` 四类适配器，联动 Extension/Text 与 Extension/Formats。

### 窗口状态控制与输入注入优化
- `Keyboard::TypeText` 改为把整串字符的按下/释放事件合并为一次 `SendInput`，
  减少系统调用与逐字符注入的延迟。
- `Windowing` 新增 `Minimize` / `Maximize` / `Restore`、`IsMinimized` /
  `IsMaximized`、`SetTopmost`、`SetTitle`。
- 文档结构与 API 参考不再依赖未发布的本地工具路径。

### 窗口状态控制与输入注入优化
  减少系统调用与逐字符注入的延迟。
  `IsMaximized`、`SetTopmost`、`SetTitle`。

### 窗口管理增强与窗口类名修复
- 修复 `OSLibrary/Windows/Windowing.h` 读取窗口类名恒为空的问题
  （`GetClassNameW(hwnd, nullptr, 0)` 不返回长度，改为固定缓冲读取）。
- `Windowing` 新增 `SetBounds` / `Move` / `Resize`，支持移动与调整窗口矩形；
  非 Windows 平台保持安全空实现。

### ContentDialog 隐藏按钮修复与文本命中优化
- 修复 `ContentDialog` 隐藏主/次按钮时按钮槽位与 Enter 结果错位：
  可见槽位与语义下标双向映射，Enter 触发首个可见按钮。
- `SelectableTextBlock::CharOffsetX` / `IndexAtX` 统一为单遍字符宽度累加，
  命中检查由 O(n²) 降为 O(n)。

### OSLibrary 桌面自动化能力
- 新增 `Windows/InputDevices.h`：虚拟键与鼠标按钮枚举、键盘状态与边沿追踪、
  Unicode 文本注入、组合键、鼠标移动/点击/双击/滚轮/拖拽。
- 新增 `Windows/Windowing.h`：前台窗口、标题/类名查找、顶层窗口枚举、
  矩形与可见性查询、显示/隐藏与 WM_CLOSE 请求。

### 模态对话框与停靠布局
- 新增 `ContentDialog`：模态遮罩、标题、内容、三按钮、`DialogResult`、
  `Show`/`Hide`、Enter/Escape/Tab 与 XAML 映射。
- 新增 `DockingManager` / `DockPane`：四边停靠 + 中央区、边缘尺寸与显隐、
  可拖动分隔条、激活窗格与关闭通知。
- 新增 `SelectableTextBlock`：只读文本拖选高亮、Ctrl+C 复制通知、Escape 清空。

### 其余 GUI 控件补全
- 新增 `PipsPager`、`TwoPaneView`、`DropDownButton`、`ItemsRepeater`（虚拟化）、
  `TeachingTip`，并接入 XAML 工厂与属性映射。
- 修复 `TabControl` 键盘与鼠标在禁用标签上的选中问题。

### 工程与文档
- 仓库统一命名为 **AISlopLibrary**；测试、探针、Legacy 与示例输出仅保留本地。
- 文档扩充为 Markdown + 零依赖 Web 站点，支持全文搜索、深浅色、代码复制与上下页导航。
- API 参考由头文件注释生成，公共符号文档覆盖率 100%。
