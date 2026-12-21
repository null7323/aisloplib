#pragma once

// ============================================================================
//  ASL/ASL.h
//  eXtension Class Library —— 汇总头
//
//  一次包含全部模块（编译期开销较大，生产代码建议按需只包含子模块）。
//
//  模块划分
//  --------------------------------------------------------------------------
//    Core          基础类型、NumericLimits / BitOperations / Endianness / Alignment、
//                  类型特性、接口契约（IComparable / IEquatable / IComparer /
//                  IEqualityComparer / IProgress）、
//                  Tuple / ValueTuple / TypeCode / PlatformID / ConsoleKeyInfo /
//                  AppContext、Index / Range、Half、
//                  Math（数学门面：取整/三角/容差比较/溢出检测/数论）、
//                  StringComparison / StringComparer、Version、
//                  通用工具、哈希、CPU 特性探测、
//                  Delegate / DelegateList（类型擦除可调用体与多播事件）、EnumFlags
//                  + CallableTraits / TypeToken / EnumArray（枚举键零开销定长数组）
//    Memory        内存分配器（池 / 增长池 / 竞技场 / 栈式 / 通用 / 对齐）与指针；
//                  分配器是类型策略，容器只写类型参数、不持有实例
//    Collections    List / Deque / LinkedList / SortedDictionary / SortedSet / SortedList /
//                   Dictionary / HashSet / FrozenDictionary / FrozenSet /
//                  PriorityQueue / Queue / Stack / BitArray / Array / Span
//                  + Collections::Concurrent（ConcurrentDictionary / Stack / Bag /
//                    BlockingCollection / ConcurrentQueue）
//                  + Collections::ObjectModel（ReadOnly / Observable / Keyed）
//                  + Collections::Specialized（BitVector32 / NameValueCollection 等）
//                  + Collections::Immutable（ImmutableArray / ImmutableList /
//                    ImmutableStack / ImmutableQueue / ImmutableDictionary /
//                    ImmutableHashSet：只读快照 + 写时复制）
//    Algorithms    排序（Sort = PDQsort，默认是 Rust 参考实现形式，
//                  ASL_SORT_USE_RUST_PDQ=0 切回哨兵分区版本；
//                  StableSort = TimSort，ASL_SORT_USE_MERGE_SORT=1 切回旧归并）、
//                  堆排 / 基数排序、查找、批量算法
//                  + SuffixArray / SparseTable（静态区间 RMQ）/ Monotonic
//                    （滑动窗口最值、下一个更大元素、LIS、直方图最大矩形；
//                     主接口接受调用方 Span 缓冲，零分配）
//                  （数学侧：BigInt / BigFloat / 128 位定宽整数——clang/gcc 走原生
//                    __int128，MSVC 走可移植结构体，统一由 ToString / TryParse /
//                    DivRem / HashOf 等自由函数访问）
//    String        自持可变字符串 BasicString（值语义 + SSO，不持有共享指针）
//                  + BasicStringView（非拥有只读视图，函数参数一律收它）
//                  + StringBuilder
//    Text          Surrogates / Utf8Codec（UTF-8/16/32 编解码）、Encoding 门面、
//                  正则表达式、RomanNumeral（罗马数字 ↔ 整数）
//                  + UnicodeRanges / Rune / Utf8
//                  + Encodings::Web（HtmlEncoder / JavaScriptEncoder / UrlEncoder）
//                  + EncodingSniffer（BOM / UTF-16 零字节 / UTF-8 校验三级嗅探，
//                    统一转 UTF-8）、LineEndings（LF/CRLF/CR 检测与归一化）
//                  + CharWidth / DisplayWidth（终端显示列宽：CJK / Emoji 记 2 列、
//                    组合符号记 0 列；按列截断 / 补齐 / 切片，TextWrapper 复用）
//                  + AnsiText（ANSI 转义剥离、保留 SGR 的按列截断与可见宽度）
//                  + GraphemeClusters（UAX #29 常用子集：ZWJ Emoji / 国旗 /
//                    组合符号 / Hangul 按簇切分与宽度，修正按码点高估）
//    Mathematics   BigInt / FixedBigInt<Bits>、BigFloat / FixedBigFloat<Bits>、
//                  FloatTraits / IntegerTraits / Constants、Fourier（DFT / 基 2
//                  FFT / Bluestein 任意长度 / 实数 FFT / 窗函数 / FFT 卷积）、
//                  Matrix（行列式 / 逆 / 解方程 / 秩）、Numerical（数值微分 /
//                  积分 / ODE / 求根）、Statistics（描述统计 / 流式累加器）、
//                  Distributions（正态 / 指数 / 均匀）、
//                  SpecialFunctions（Gamma/Beta/erf/正态分位数/不完全 gamma·beta）、
//                  Interpolation（分段线性 / Newton 差商 / 自然三次样条 / 最小二乘）、
//                  Optimization（黄金分割 / 梯度下降 / Nelder-Mead）、
//                  NumberTheory（模幂 / Miller-Rabin / 筛 / CRT / 组合计数）、
//                  StatisticalInference（相关矩阵 / t 检验 / 卡方 / KS / Bootstrap）、
//                  Sketches（Bloom / Count-Min / HyperLogLog）、IntervalSet、
//                  StreamingStatistics（EMA / 窗口 / Welford / P²）、
//                  DdSketch（相对误差有界的流式分位数草图，可合并）、
//                  ConsistentHashRing / Sampling（蓄水池 / 加权 / TopK / alias）、
//                  WeightedGraph（BFS/DFS/Dijkstra/拓扑序/MST）、
//                  MatrixDecomposition（LU / Cholesky / QR / Jacobi 特征值）、
//                  SparseLinearSystems（CSR + CG / Jacobi / Gauss-Seidel）、
//                  ComputationalGeometry（凸包 / 相交 / 面积 / 最近点对）、
//                  AutoDiff（反向模式自动微分，与 Dual 前向模式互补）、
//                  Spline（Bezier de Casteljau / Catmull-Rom）、
//                  GeoSpatial（GeoPoint / GeoDistance / GeoVincenty /
//                  GeoBearing / GeoBBox / GeoHash / GeoMercator / GeoFormat）、
//                  Polynomial（四则/除法/导数积分/Durand-Kerner 全根）、
//                  GraphAdvanced（Dinic 最大流最小割 / 二分图匹配 / SCC）、
//                  Series（求和 / Aitken / Richardson / Euler 变换 / Lentz 连分数）、
//                  TimeSeries（SMA / 指数平滑 / Holt-Winters / ACF / 季节指数）、
//                  GraphShortestPaths（Bellman-Ford / Floyd-Warshall / A*）、
//                  Combinatorics（排列/组合/子集/笛卡尔积/Stirling/Bell/划分）、
//                  ScalarTraits（标量能力查询与概念）、Dual（前向自动微分）、
//                  MarkovChain（行随机校验 / 平稳分布 / 期望命中时间）、
//                  SpecialMatrices（Toeplitz / Circulant / Vandermonde / Hilbert）
//
//                  泛型约定：上述数值算法统一经 ScalarTraits<T> 取零元/一元/
//                  绝对值/开方/机器精度/不可达哨兵，所以同一份代码可以跑在
//                  float/double/long double、int/long long、BigInt、BigFloat、
//                  Rational<T>、Decimal、Dual<T> 上。需要"除以主元"的算法
//                  由 DivisionScalar 约束（整数环走 Bareiss/交叉相乘消元），
//                  需要"不可达"哨兵的算法由 InfiniteScalar 约束（BigInt /
//                  BigFloat / Rational 没有无穷，会在编译期被拒绝而不是
//                  拿零冒充）。SpecialFunctions 与 StatisticalInference 的
//                  超越函数部分仍固定 Float64（需要 std::erf/exp/log 语义）。
//                  （数学函数本身在 ASL::Math，不属于 Mathematics 命名空间）
//    Decimal       System.Decimal（96 位尾数 + scale 0..28）与
//                  System.Numerics.Decimal32/64/128（IEEE 754-2019 BID，
//                  P=7/16/34，支持 ±0 / ±Infinity / NaN / FMA / 次正规数）
//    其他基础类型  MathF（float 数学门面）/ HashCode / ArraySegment<T> /
//                  RuntimeInformation / DateTimeOffset
//    新增（上轮）  SHA-3 / SHAKE、ChaCha20Poly1305、Crc32C、
//                  OrderedDictionary<TKey,TValue>（.NET 9 泛型版）
//    新增（本轮）  Guid 精确格式（D/N/B/P/X）/ 大小端字节数组 / TryWriteBytes /
//                  TryFormat、Convert 的 Hex 与 Base64 全套重载（含 InsertLineBreaks）、
//                  Version.MajorRevision/MinorRevision、Random 的 Span 重载、
//                  List 的区间 Reverse/Sort/BinarySearch/FindLast*、Span 排序查找；
//                  Boost 风格：CircularBuffer、StaticVector/SmallVector、
//                  Rational<T>、StringAlgorithms（Boost.StringAlgo）、Endian（Boost.Endian）、
//                  Hashing::HashRange（Boost.ContainerHash）
//    新增（本轮3） OneTimePassword（HOTP RFC 4226 / TOTP RFC 6238 + otpauth URI）、
//                  Snappy（块格式 + 帧格式 + CRC32C）、Punycode（RFC 3492）、
//                  GeoSpatial（Geohash / Haversine / Vincenty / 包围盒 /
//                  Web Mercator / DMS）、Protobuf（wire format + DOM）、
//                  BsonDocument（BSON 1.1 ↔ JsonValue/JsonNode + ObjectId）、
//                  MqttCodec（MQTT 3.1.1 报文）、DnsMessage / DnsClient
//                  （RFC 1035 线上协议 + 指针压缩 + UDP/TCP 查询）、
//                  Jwt（JWS：HS256/HS512/RS256/PS256/ES256 + 声明校验）
//    新增（本轮2） BitOperations::Crc32C（.NET 10，4 种宽度）/ BitLength /
//                  ResetLowestSetBit、Math/MathF::Hypot / Exp10、
//                  List::EnsureCapacity / CopyTo 重载 / AsReadOnly 自由函数、
//                  MemoryExtensions 的 InRange 系列与 Replace、
//                  Guid::GetHashCode、DateOnly/TimeOnly 格式串与 TryFormat；
//                  Boost 风格第二批：DynamicBitset、FlatSet/FlatMap、
//                  LexicalCast、Interval<T>
//    Globalization CultureInfo / NumberFormatInfo / DateTimeFormatInfo /
//                  TextInfo / CompareInfo（NumericOrdering）/ RegionInfo / ISOWeek /
//                  Calendar / GregorianCalendar
//                  + Punycode（RFC 3492 单标签编解码；域名级转换用 IdnMapping）
//    Numerics      Complex / Vector2-4 / Quaternion / Matrix3x2 / Matrix4x4 /
//                  Plane / BitOperations
//    Cryptography  Hex / Base64 / Base32、CRC32 / MD5 / SHA-1 / SHA-256 /
//                  SHA-512、SHA-3 / SHAKE、HMAC / PBKDF2（泛型 + Rfc2898DeriveBytes）、
//                  AES / AES-GCM / ChaCha20、ChaCha20Poly1305、Crc32C、
//                  RSA、ECDSA（P-256）、DSA、DES/3DES、AES 密钥包装（RFC 3394/5649）、随机数、
//                  CryptographicOperations
//                  + ECDH（P-256 密钥协商，含公钥校验与 HKDF 派生）
//                  + IncrementalHash（分块喂数据；MD5/SHA-1/SHA-256/SHA-512 及其 HMAC）
//                  + CryptoStream（ChaCha20 增量流式加解密，架在 Stream 上）
//                  + BLAKE2b（RFC 7693，可变摘要长度 + 密钥模式）与
//                    Argon2d/i/id（RFC 9106，PHC 编解码 + 恒定时间校验）
//                  + OneTimePassword（HOTP / TOTP / OtpSecret / OtpAuthUri）
//                  + Sha384（FIPS 180-4，补齐 SHA-2 家族）+ Hkdf（RFC 5869）
//                  + Encoding85（Ascii85 / Z85）+ Base45（RFC 9285）+ Blake3（官方向量 +
//                    XOF / KeyedHash / DeriveKey）+ Ed25519（RFC 8032 签名/验签）
//    Reflection    类型描述符、注册表、ASL_REFLECT_* 登记宏、字段级 FieldCodec
//                  + Activator（显式登记工厂 + 按类型名创建实例）
//    Serialization JSON 值模型 / 解析器 / 写出器 / 反射桥 / JsonConverter
//                  + Utf8JsonWriter（流式写 JSON，不建 DOM，可写内存或 Stream）
//                  + Protobuf（wire format 编解码 + ProtoMessage DOM + packed）
//                  + JsonDocument（DOM）/ JsonNamingPolicy / JsonSerializer /
//                    JsonDocumentOptions（.NET 10 的 AllowDuplicateProperties）
//                  + Json::JsonNode（可变 DOM：JsonObject / JsonArray / JsonPrimitive）
//    Runtime       Exception 体系（ThrowHelper 不内联抛出）、Environment、Console、
//                  Math、Convert、Guid、Random、Nullable、GC 兼容层、SIMD
//                  （Vector128 / Vector256 / 批量算法）
//                  + InteropServices（NativeMemory / MemoryMarshal / Marshal）
//                  + CompilerServices（Unsafe / RuntimeHelpers / StrongBox）
//                  + Serialization（SerializationInfo / ISerializable /
//                    StreamingContext / ObjectManager）
//    Linq          Where / Select / OrderBy / Sum / First ... 序列操作
//                  + GroupBy / Join / Zip / Chunk / CountBy / AggregateBy / Index
//    Diagnostics   Debug / Trace / Activity / StackTrace / Stopwatch /
//                  Process（含 stdout / stderr / stdin 重定向与 Process::Run）
//                  + EventLog（Windows 事件日志）
//                  + Logging（级别 / sink / 轮转 / 异步 / 工厂）
//                  + Metrics（Meter / Counter / Histogram / MeterListener）
//                  + PrometheusExporter / PrometheusCollector
//                    （# HELP / # TYPE、标签转义、_total、histogram 桶与文本导出）
//                  + Tracing（EventSource / EventListener / EventCounter）
//                  + CodeAnalysis（MaybeNull / NotNullWhen 等可空性标注）
//                  + HexDump（hexdump 文本格式）
//                  + BenchmarkRunner（分批微基准：预热/中位数/P95/吞吐）
//    Network       Socket / TCP / UDP / 地址 / DNS、EndPoint / DnsEndPoint
//                  + DnsMessage / DnsClient（RFC 1035 报文编解码与查询）
//    Net           Uri（RFC 3986 解析、合并、百分号编码）/ UriBuilder
//                  + Net::Web（WebUtility / HttpStatusCode / Cookie / IPNetwork）
//                  + IPNetwork 扩展（CIDR：掩码 / 容量 / 包含 / 切分 / 区间反推）、
//                    MimeTypes（扩展名 ↔ MIME）、HttpRetryAfter（Retry-After 解析）、
//                    HttpDate（三种 HTTP-date 解析与 IMF-fixdate 生成）、
//                    HttpCachePolicy（freshness / ETag 弱比较 / 条件请求 304）、
//                    ContentNegotiation（Accept 系列 q 值 / specificity / 406）、
//                    RangeRequests（206 区间与 Content-Range 决策）、
//                    ForwardedHeaders（可信代理链解析，防 XFF 伪造）、
//                    CorsPolicy（Origin 白名单 / 预检 / Vary 与凭据冲突）、
//                    SecurityHeaders（CSP / HSTS / 安全响应头策略）、
//                    ConditionalRequests（If-Match / If-None-Match / 304 与 412）
//                  + Net::Http（HTTP/1.1 客户端：请求/响应/重定向/chunked，
//                    支持 http 与 https；https 走 Tls13Client；
//                    Headers 提供 10 种强类型头部值）
//                  + Net::WebClient（DownloadString/Data/File、UploadString/Data/File，
//                    非 2xx 抛 WebException）
//                  + Net::NetworkInformation（NetworkInterface / OperationalStatus）
//                  + Net::Sockets（Socket / TcpClient / TcpListener / UdpClient /
//                    NetworkStream / SocketException）
//                  + Net::Mail（MailAddress / MailMessage / SmtpClient）
//                  + Net::WebSockets（ClientWebSocket，RFC 6455 客户端：握手 / 掩码 /
//                    分片 / ping-pong / close）
//                  + Net::Mqtt（MQTT 3.1.1 全部 14 种控制报文的编解码）
//                  + Agent（OpenAI / Grok / Anthropic / Gemini 统一薄封装，
//                    支持 baseUrl 覆盖与代理，便于环回测试）
//                  + HttpClient 代理（http 绝对 URI / https CONNECT 隧道）
//                  + Net::Html（容错 HTML 分词器 / 树 / 实体解码 / 文本抽取）
//                  + Net::Security::Jwt（JWS 紧凑序列化：HS256/384/512、RS256、PS256、ES256）
//    IO            路径 / 文件 / 目录 / FileInfo / DirectoryInfo / DriveInfo / 流
//                  + AtomicFile / TempFile（同目录临时文件 + 刷盘 + 原子替换）、
//                    FileLock（LockFileEx / flock 跨进程锁）、
//                    TempDirectory（RAII 临时目录树）
//                  + PathTemplate（路径段模板：{id} / {path*} 反向匹配与填充）
//                  + IO::Enumeration（文件枚举）/ IO::Pipes（管道）
//                  + IO::Pipelines（Pipe 缓冲）/ IO::Compression（DEFLATE/gzip/zlib/ZIP/
//                    Snappy 块格式与帧格式）
//                  + IO::MemoryMappedFiles（MemoryMappedFile / ViewAccessor / ViewStream）
//                  + IO::Hashing（Crc32 / Crc32C / Crc64 / XxHash32 /
//                    XxHash64 / XxHash3 / XxHash128 + 统一基类）
//                  + IO::IsolatedStorage（IsolatedStorageFile 沙箱目录）
//                  + 文本读写（TextReader / TextWriter / StreamReader / StreamWriter，
//                    字符串类型是模板参数：ASL::String / std::string / std::wstring …）
//                  + FileSystemWatcher（ReadDirectoryChangesW，事件队列 + WaitForChange）
//    Time          TimeSpan / DateTime / DateOnly
//                  + TimeProvider（可替换的时间源）与 FakeTimeProvider（手动推进，
//                    定时器按到期顺序触发，用来确定性地测时间相关逻辑）
//                  + BusinessCalendar（周末规则 / 节假日 / 工作日加减与计数）
//    Reactive      IObservable / IObserver / Subject / BehaviorSubject /
//                  Subscription（RAII 退订）+ Select / Where / Take / FromList
//                  + Operators（Skip / Distinct / Scan / Count / First / Last /
//                    Buffer / Merge / Zip / CombineLatest / Concat / Catch /
//                    Finally / ToVector，全部同步执行、不引入调度器）
//    Threading     线程 / 同步原语 / 任务 / 并发队列 / 线程池 / Parallel /
//                  原子操作 / 取消 / Lock / CountdownEvent / Barrier /
//                  TaskCompletionSource / ValueTask / WhenAll / WhenAny /
//                  Deadline（单调时钟时间预算：Slice / Capped / ThrowIfExpired）
//                  Tasks::Dataflow（BufferBlock / ActionBlock / TransformBlock）/
//                  RateLimiting（并发/令牌桶/固定窗口/滑动窗口）
//                  + 协程异步（co_await Task<T> / AsyncTask<T> / AsyncEnumerable<T> /
//                    AsyncDisposable / SelectAsync / WhereAsync / ToListAsync，
//                    对应 IAsyncEnumerable / IAsyncDisposable）
//    Buffers       ArrayPool / MemoryPool / ArrayPoolBufferWriter
//                  （三者都带分配器模板参数，默认 Memory::DefaultAllocator<T>）
//                  + ReadOnlySequence<T> / SequenceReader<T>（多段只读序列，
//                    跨段读取不需要拼接拷贝）+ SequenceBuilder
//                  + Binary::BinaryPrimitives、Text::Utf8Formatter / Utf8Parser /
//                    Base64 / Base64Url
//                  + MemoryExtensions（Span 上的 IndexOf / SequenceEqual /
//                    ToUpperInvariant / Trim 等）
//    Channels      Channel<T>（有界/无界、四种满策略、异步读写）
//    Timers        Timer / SystemTimer / PeriodicTimer / TimerQueue
//    Caching       MemoryCache（绝对/滑动过期、容量淘汰、ChangeToken）
//                  + ObjectPool（无锁固定容量对象池 + 策略 + Provider）
//    Formats       Tar（USTAR / PAX / GNU 长名）
//    ComponentModel PropertyChanged / Progress / BackgroundWorker
//                  + DataAnnotations（Required / StringLength / Range /
//                    RegularExpression / Compare / Validator）
//    Resources     ResourceManager / ResourceSet（culture 回退链、JSON 载入）
//    Xml           XmlReader / XmlDocument / XmlWriter / XPath
//                  + Xml::Linq（XDocument）/ Xml::Resolvers
//                  + Xml::Schema（XmlSchemaSet / 校验：XSD 1.0 子集）
//                  + Xml::Serialization（XmlSerializer<T>，契约驱动）
//    Data          DataTable / DataColumn / DataRow / DataView / DataSet /
//                  DataRelation / DataTableReader（表达式筛选 + 行状态机）
//                  + SqlTypes（可空值：SqlInt32 / SqlString / 三值逻辑）
//                  + Data::Common（DbConnection / DbCommand / DbDataReader /
//                    DbParameter / DbTransaction / DbProviderFactory 契约）
//    Linq          ... + Linq::Expressions（表达式树 + 解释执行 Compile）
//    Formats       Tar + Cbor（RFC 8949）/ Asn1（DER，别名到 Cryptography::Asn1）
//                  + Nrbf（BinaryFormatter 的 NRBF 解码，System.Formats.Nrbf）
//                  + Toml（TOML 1.0 解析器）+ Bson（BSON 1.1 ↔ JsonValue）
//                  + Yaml（YAML 1.2 工程子集 → JsonValue）
//    Transactions  Transaction / TransactionScope / CommittableTransaction
//                  （环境事务、两阶段提交、回滚钩子）
//    Reflection::Emit  ILGenerator（134 条 OpCode 编码）+ AssemblyBuilder
//                  （程序集模型 → ILAsm 文本，交给 ilasm 汇编）
//    Runtime::Loader   AssemblyLoadContext / AssemblyName / PeImage
//                  （读托管 PE 的 CLI 头与元数据流，不执行 IL）
//    Xml           ... + Xml::Xsl（XSLT 1.0 子集：模板 / apply-templates /
//                  call-template / apply-imports / for-each / if / choose /
//                  value-of / sort / variable / key / include / import）
//    Security      Security::Principal（Generic / Windows 身份与模拟）
//                  + Security::AccessControl（ACL：SecurityIdentifier /
//                    FileSystemAccessRule / FileSecurity）
//                  + Security::Claims（Claim / ClaimsIdentity / ClaimsPrincipal）
//                  + Srp6a（RFC 5054，模板哈希；附录 B 向量复现）
//                  + Security::Cryptography::X509Certificates（X509Certificate2）
//    Net::Security SslStream（TLS 1.2：RSA 密钥交换 + AES-128-GCM，客户端/服务端）
//    Net::Security Tls13Client（TLS 1.3：X25519 + RSA-PSS 验签 + AES-128-GCM 客户端）
//    Configuration Configuration / ConfigurationManager（app.config）
//    CodeDom       CodeCompileUnit → C# 源码生成（CSharpCodeProvider）
//                  + CompilerParameters / CompilerResults / CompilerError 契约
//                  + DiagnosticParser（解析 GCC/Clang/MSVC 输出为结构化诊断）
//    ServiceProcess ServiceController（Windows 服务查询/启动/停止/枚举）
//    Microsoft     Microsoft::Win32::Registry（注册表，Windows + 宏开关）
//    MachineLearning MlDataView / 预处理 / 线性与逻辑回归 / KMeans / KNN /
//                  朴素贝叶斯 / CART / PCA / 评估指标与交叉验证
//                  + 核 SVM（四种核 + SMO）、Pegasos 线性 SVM
//                  + 随机森林 / AdaBoost / 梯度提升回归
//                  + z-score / LOF / 孤立森林异常检测
//                  + 方差阈值 / ANOVA F / Pearson 相关特征选择
//    Graphics      ASL::Graphics::OpenGL —— GL 4.6 Core 自研加载器 +
//                  DSA RAII 包装（GlBuffer/GlShader/GlProgram/GlTexture/
//                  GlFramebuffer；ASL_ENABLE_OPENGL 门控）
//    Gui           ASL::Gui —— WPF 风格软件渲染 GUI 引擎：可视树 /
//                  Measure-Arrange 两趟布局 / StackPanel / Grid（像素·星号·
//                  自动）/ Border / TextBlock / Button / CheckBox / TextBox、
//                  命中测试 + 父链冒泡路由（捕获与焦点）、内嵌 5x7 字体、
//                  渲染到 Imaging::Image<UInt32>（依赖 Drawing 开关）
//    Graphics      ASL::Graphics —— GPU 图形抽象 + WPF 风格 UI：
//                  Format / Topology / BlendMode / AdapterInfo 等后端中立类型、
//                  IGraphicsDevice / IBuffer / ITexture / IShader / IPipeline /
//                  ICommandList / ISwapChain 抽象 + 侵入式 Ref<T>、
//                  Ui 层（UiElement 两趟布局 / StackPanel / Grid / Border /
//                  TextBlock / Button / CheckBox / TextBox / Slider / ProgressBar /
//                  ScrollViewer / Image（PNG 纹理）/ TabControl /
//                  SDF 圆角 + 字形图集的批处理渲染器 / 窗口宿主）。
//                  四个后端按需包含（不进本汇总头）：
//                    Direct3D11/D3D11Backend.h  完整（离屏 + 交换链 + 回读）
//                    Direct3D12/D3D12Backend.h  完整（描述符堆 + PSO + 回读）
//                    Direct3D9/D3D9Backend.h    完整离屏 + 交换链（SM3）
//                    OpenGL/OpenGLBackend.h     完整离屏（自写装载器，非系统 1.1）
//                    Vulkan/VulkanBackend.h     设备/资源/清除/回读（无管线）
//    OSLibrary     ASL::OSLibrary::Windows —— Win32 API 薄封装：
//                  句柄 RAII（CloseHandle / FindClose / RegCloseKey / FreeLibrary）、
//                  错误码 → 文本 + Win32Exception + HRESULT 换算、
//                  系统信息（真实版本 / 内存 / 屏幕 / 目录 / 性能计数）、
//                  虚拟内存（保留 / 提交 / 保护 / 查询 / VirtualBuffer）、
//                  驱动器与卷、进程枚举与控制、进程令牌（提权 / 完整性级别 / SID）、
//                  跨进程命名 Event / Mutex / Semaphore、命名管道、
//                  控制台屏幕缓冲区（颜色 / 光标 / 标题 / VT）、剪贴板、
//                  已知文件夹 / ShellExecute / 回收站、MessageBox
//                  —— 公开接口不出现任何 Win32 类型；包含本头之后
//                  min / max / small / interface / ERROR / 1 等通用名宏，
//                  以及 CreateFile → CreateFileA/W 这类 243 个 ANSI/WIDE
//                  映射宏都会被清理干净（后者在每个 windows.h 引入点
//                  立即执行，保证 ASL 的声明不随 TU 的 UNICODE 设置改名）
// ============================================================================

// ---- 宏卫生：进入库之前先撤掉最危险的通用名宏 ----------------------------
// 用户 TU 若已经包含过 <windows.h>，库内那些 #include <windows.h> 会因
// include guard 变成空操作，min/max 宏会一路生效到聚合头末尾的清理处，
// 期间 std::numeric_limits<>::min() / std::min 这类限定名会被静默改写。
// 这里提前撤掉；完整清单见 Internal/WindowsAnsiMapping.h。
#if defined(min)
    #undef min
#endif
#if defined(max)
    #undef max
#endif

// ---- Core ----
#include "Core/Types.h"
#include "Core/Traits.h"
#include "Core/Interfaces.h"
#include "Core/Tuple.h"
#include "Core/SystemTypes.h"
#include "Core/IndexRange.h"
#include "Core/Math.h"
#include "Core/MathF.h"
#include "Core/Utility.h"
#include "Core/Hash.h"
#include "Core/HashCode.h"
#include "Core/CpuFeatures.h"
#include "Core/Expected.h"
#include "Core/Delegate.h"
#include "Core/EnumFlags.h"
#include "Core/CallableTraits.h"
#include "Core/TypeToken.h"
#include "Core/EnumArray.h"
#include "Core/StringInterner.h"

// ---- Memory ----
#include "Memory/Memory.h"
#include "Memory/SlabPool.h"
#include "Memory/BuddyAllocator.h"
#include "Memory/Allocator.h"
#include "Memory/ConcurrentAllocators.h"
#include "Memory/AllocationDiagnostics.h"
#include "Memory/Pointer.h"

// ---- Collections ----
#include "Collections/Collections.h"
#include "Collections/RoaringBitmap.h"

// ---- Algorithms ----
#include "Algorithms/Algorithm.h"
#include "Algorithms/GraphAlgorithms.h"
#include "Algorithms/SequenceAlgorithms.h"
#include "Algorithms/Sort.h"
#include "Algorithms/SuffixArray.h"
#include "Algorithms/SparseTable.h"
#include "Algorithms/RadixSort.h"
#include "Algorithms/Search.h"
#include "Algorithms/ZAlgorithm.h"
#include "Algorithms/Manacher.h"
#include "Algorithms/Octree.h"
#include "Collections/BPlusTree.h"
#include "Mathematics/LagrangeInterpolation.h"
#include "Memory/IntrusivePtr.h"
#include "Data/SqlParser.h"
#include "Algorithms/ApproximateSearch.h"
#include "Algorithms/Monotonic.h"
#include "Algorithms/MerkleTree.h"

// ---- 第 111 轮：持久化线段树 / 平方根分解 / 笛卡尔树 / BM / 保序哈希 ----
#include "Collections/PersistentSegmentTree.h"
#include "Collections/SqrtDecomposition.h"
#include "Collections/LinkedHashMap.h"
#include "Algorithms/CartesianTree.h"
#include "Mathematics/BerlekampMassey.h"

// ---- 第 112 轮：可持久化并查集 / 小波矩阵 / 二维稀疏表 / 二维树状数组 ----
#include "Collections/PersistentUnionFind.h"
#include "Collections/WaveletMatrix.h"
#include "Collections/SparseTable2D.h"
#include "Collections/Fenwick2D.h"
// 回文树（Eertree）依赖 String，随 Text 区域一起在下方包含。

// ---- 第 113 轮：李超树 / 莫队 / 二进制字典树 / 滚动哈希 ----
#include "Algorithms/LiChaoTree.h"
#include "Algorithms/MoAlgorithm.h"
#include "Algorithms/BinaryTrie.h"
// 滚动哈希（RollingHash）依赖 String，随 Text 区域一起在下方包含。

// ---- 第 114 轮：度量空间索引（BK 树 / VP 树 / 覆盖树） ----
#include "Algorithms/MetricIndex.h"

// ---- 第 115 轮：最值栈 / 最值队列 / 左偏堆 / Morton 码 / 希尔伯特曲线 ----
#include "Collections/MinMaxStack.h"
#include "Collections/MinMaxQueue.h"
#include "Collections/LeftistHeap.h"
#include "Algorithms/ZOrderMorton.h"
#include "Algorithms/HilbertCurve.h"

// ---- 第 116 轮：罗宾汉哈希 / 区间并集 / 不相交稀疏表 ----
#include "Collections/RobinHoodHash.h"
#include "Algorithms/IntervalUnion.h"
#include "Algorithms/DisjointSparseTable.h"

// ---- 第 129 轮：基数堆 / 配对堆 / CountSketch / Sparkline ----
#include "Collections/RadixHeap.h"
#include "Collections/PairingHeap.h"
#include "Mathematics/CountSketch.h"
// Sparkline 依赖 String，随 Text 区域一起在下方包含。

// ---- 第 130 轮：d 叉堆 / EWAH 位图 / 斜堆 / 桶队列 ----
#include "Collections/DaryHeap.h"
#include "Collections/EwahBitmap.h"
#include "Collections/SkewHeap.h"
#include "Collections/BucketQueue.h"

// ---- 第 131 轮：硬件建模工具集（缓存 / 分支预测 / 页表 / 寄存器位域） ----
#include "Hardware/Hardware.h"

// ---- 第 132 轮附加：格雷码 / 凸包优化 / 持久化栈 ----
#include "Algorithms/GrayCode.h"
#include "Algorithms/ConvexHullTrick.h"
#include "Collections/PersistentStack.h"

// ---- 第 145 轮：流水线 / ECC / 地址交织 + Lyndon / 连分数 / 二维位图 ----
#include "Hardware/PipelineSimulator.h"
#include "Hardware/EccSimulator.h"
#include "Hardware/MemoryInterleave.h"
#include "Algorithms/LyndonFactorization.h"
#include "Algorithms/ContinuedFraction.h"
#include "Collections/BitSet2D.h"

// ---- 第 146 轮：本机接口（TSC / 拓扑）+ 虚拟硬件设备 ----
#include "Hardware/TscClock.h"
#include "Hardware/CpuTopology.h"
#include "Hardware/VirtualI2c.h"
#include "Hardware/VirtualUart.h"
#include "Hardware/VirtualTimer.h"
#include "Hardware/VirtualGpio.h"

// ---- 第 147 轮：RV32IM 指令集模拟（稀疏内存 / 编码器 / 解释器） ----
#include "Emulation/Emulation.h"

// ---- String / Text ----
#include "String.h"
// 第 101 轮：最小代价指派（匈牙利）与后缀自动机（都依赖 String，须在其后）
#include "Algorithms/AssignmentProblem.h"
#include "Algorithms/SuffixAutomaton.h"
// 第 102 轮：精确覆盖（DLX / Algorithm X）与数值积分。
#include "Algorithms/ExactCover.h"
#include "Mathematics/Quadrature.h"
// 第 102 轮：非线性最小二乘（Levenberg-Marquardt）与鲁棒拟合、模型选择。
#include "Mathematics/NonlinearLeastSquares.h"
// 第 103 轮：小波变换与克里金/高斯过程。
#include "SignalProcessing/WaveletTransform.h"
#include "Mathematics/Kriging.h"
#include "Mathematics/SparseEigen.h"
#include "Collections/Succinct.h"
#include "SignalProcessing/PeakAnalysis.h"
// 以下三个头依赖 String/Runtime 或 Span，放在 String.h 之后避免循环包含。
#include "Memory/AlignedBuffer.h"
#include "Memory/MemoryView.h"
#include "Memory/AddressRange.h"
#include "Core/NativeHandle.h"
#include "Core/BitField.h"
#include "Core/StringComparison.h"
#include "Core/Version.h"
#include "Text/Text.h"
#include "Text/Eertree.h"
#include "Text/RollingHash.h"
#include "Text/Sparkline.h"
#include "Text/TextLayout.h"
// 第 101 轮：Unicode 规范化（NFC/NFD/NFKC/NFKD）
#include "Text/Normalization.h"
#include "Text/PorterStemmer.h"

// ---- Mathematics ----
#include "Mathematics/Integer.h"
#include "Mathematics/Float.h"
#include "Core/Half.h"
#include "Mathematics/BigInt.h"
#include "Mathematics/BigFloat.h"
#include "Mathematics/Fourier.h"
#include "Mathematics/Int128.h"
#include "Mathematics/Rational.h"
#include "Mathematics/Interval.h"
#include "Mathematics/HyperLogLogSketch.h"
#include "Mathematics/ScalarTraits.h"
#include "Mathematics/Matrix.h"
#include "Mathematics/Numerical.h"
#include "Mathematics/Statistics.h"
#include "Mathematics/Distributions.h"
// 数学学科补充：概率草图 / 区间集 / 流式统计 / 图算法 / 哈希环 / 概率抽样
// （均由 Extension 上移，命名空间统一 ASL::Mathematics）
#include "Mathematics/Sketches.h"
#include "Mathematics/IntervalSet.h"
#include "Mathematics/StreamingStatistics.h"
#include "Mathematics/DdSketch.h"
#include "Mathematics/GraphAlgorithms.h"
#include "Mathematics/ConsistentHash.h"
#include "Mathematics/Sampling.h"
// 数学学科补充：特殊函数 / 插值 / 优化 / 数论 / 统计推断
#include "Mathematics/SpecialFunctions.h"
#include "Mathematics/Interpolation.h"
#include "Mathematics/Optimization.h"
#include "Mathematics/NumberTheory.h"
#include "Mathematics/StatisticalInference.h"
// 数学学科补充：矩阵分解 / 稀疏迭代求解 / 计算几何
#include "Mathematics/MatrixDecomposition.h"
#include "Mathematics/SparseLinearSystems.h"
#include "Mathematics/ComputationalGeometry.h"
// 数学学科补充：多项式 / 高级图算法 / 级数与连分数
#include "Mathematics/Polynomial.h"
#include "Mathematics/Dual.h"
#include "Mathematics/MarkovChain.h"
#include "Mathematics/SpecialMatrices.h"
#include "Mathematics/GraphAdvanced.h"
#include "Mathematics/Series.h"
// 数学学科补充：时间序列 / 最短路 / 组合枚举
#include "Mathematics/TimeSeries.h"
#include "Mathematics/GraphShortestPaths.h"
#include "Mathematics/Combinatorics.h"
#include "Mathematics/ImpartialGames.h"
#include "Mathematics/MatrixProfile.h"
#include "Mathematics/AutoDiff.h"
#include "Mathematics/Spline.h"
#include "Mathematics/GeoSpatial.h"
// 第 101 轮：矩阵函数（expm / logm / sqrtm）与卡尔曼滤波
#include "Mathematics/MatrixFunctions.h"
#include "Mathematics/KalmanFilter.h"
#include "Decimal.h"

// ---- SignalProcessing（窗函数 / FIR·IIR / 重采样 / DCT·STFT·Haar） ----------
#include "SignalProcessing/SignalProcessing.h"
// 第 101 轮：频谱估计（Welch / 周期图）与高阶 IIR 设计
#include "SignalProcessing/SpectralAnalysis.h"
#include "SignalProcessing/DigitalFilters.h"

// ---- Bioinformatics（FASTA·FASTQ / 序列比对 / 翻译） ------------------------
#include "Bioinformatics/Bioinformatics.h"
#include "Bioinformatics/SequenceAlgorithms.h"

// ---- Scripting（运行时编译执行 JavaScript / TypeScript / Lua） --------------
#include "Scripting/Scripting.h"

// ---- Globalization ----
#include "Globalization/Globalization.h"
#include "Globalization/Punycode.h"
#include "Net/Html/HtmlParser.h"

// ---- Numerics ----
#include "Numerics/Numerics.h"
#include "Numerics/Statistics.h"

// ---- Cryptography ----
#include "Cryptography/Encoding.h"
#include "Cryptography/Base45.h"
#include "Cryptography/Hash.h"
#include "Cryptography/Random.h"
#include "Cryptography/Symmetric.h"
#include "Cryptography/ConstantTime.h"
#include "Cryptography/KeyWrap.h"
#include "Cryptography/Rsa.h"
#include "Cryptography/Ecdsa.h"
#include "Cryptography/Dsa.h"
#include "Cryptography/Ecdh.h"
#include "Cryptography/IncrementalHash.h"
#include "Cryptography/CryptoStream.h"
#include "Cryptography/Operations.h"
#include "Cryptography/Sha3.h"
#include "Cryptography/ChaCha20Poly1305.h"
#include "Cryptography/Pbkdf2.h"
#include "Cryptography/Poly1305.h"
#include "Cryptography/Blake2.h"
#include "Cryptography/Argon2.h"
#include "Cryptography/OneTimePassword.h"
#include "Cryptography/Sha384.h"
#include "Cryptography/Hkdf.h"
#include "Cryptography/Encoding85.h"
#include "Cryptography/Blake3.h"
#include "Cryptography/Ed25519.h"
#include "Cryptography/X509Verify.h"

// ---- Reflection ----
#include "Reflection/Reflection.h"
#include "Reflection/Activator.h"

// ---- Serialization ----
#include "Serialization/Serialization.h"

// ---- Runtime ----
#include "Runtime/Runtime.h"
#include "Runtime/AtomicSnowflakeId.h"

// ---- Linq ----
#include "Linq/Enumerable.h"
#include "Linq/EnumerableExtensions.h"
#include "Linq/EnumerableMore.h"

// ---- Diagnostics ----
#include "Diagnostics/Diagnostics.h"
#include "Diagnostics/Benchmark.h"

// ---- Resources ---------------------------------------------------------------
#include "Resources/ResourceManager.h"
#include "Resources/ResourceBundle.h"

// ---- Network ----
#include "Network/Network.h"
#include "Network/AdapterInfo.h"
#include "Network/DnsClient.h"
#include "Net/Uri.h"
#include "Net/MimeTypes.h"
#include "Net/UriBuilder.h"
#include "Net/Web.h"
#include "Net/DnsCache.h"
#include "Net/Http/Http.h"
#include "Net/NetworkInformation/NetworkInformation.h"
#include "Net/Sockets/Sockets.h"
#include "Net/Mail/Mail.h"
#include "Net/WebSockets/WebSockets.h"
#include "Net/WebClient.h"
#include "Net/Security/SslStream.h"
#include "Net/Security/Tls13Client.h"
#include "Net/Security/Jwt.h"
#include "Agent/Agent.h"
#include "Net/Mqtt/MqttCodec.h"

// ---- IO ----
#include "IO/IO.h"
#include "IO/TextReader.h"
#include "IO/FileSystemWatcher.h"

// ---- Time ----
#include "Time/TimeSpan.h"
#include "Time/Iso8601Duration.h"
#include "Time/DateTime.h"
#include "Time/DateTimeFormat.h"
#include "Time/DateOnly.h"
#include "Time/BusinessCalendar.h"
#include "Time/TimeOnly.h"
#include "Time/DateTimeOffset.h"
#include "Time/TimeIntervalIndex.h"
#include "Time/TimeProvider.h"

// ---- Threading ----
#include "Threading/Deadline.h"
#include "Threading/Threading.h"

// ---- Buffers ----
#include "Buffers/Buffers.h"
#include "Buffers/MemoryExtensions.h"

// ---- Channels ----
#include "Channels/Channels.h"
#include "Channels/ChannelPipeline.h"

// ---- Caching ----
#include "Caching/Caching.h"
#include "Caching/CacheStrategies.h"
#include "Reactive/Reactive.h"
#include "Reactive/TimeOperators.h"

// ---- Formats ----
#include "Formats/Formats.h"
#include "Compression/Compression.h"

// ---- ComponentModel ----
#include "ComponentModel/ComponentModel.h"
#include "ComponentModel/ChangeTracking.h"
#include "ComponentModel/DataAnnotations.h"
#include "ComponentModel/TypeDescriptor.h"

// ---- Timers ----
#include "Timers/Timers.h"
#include "Timers/RetryPolicy.h"

// ---- WebUi ----
#include "WebUi/WebUi.h"

// ---- Xml ----
#include "Xml/Xml.h"

// ---- Dynamic ----------------------------------------------------------------
#include "Dynamic/ExpandoObject.h"
#include "Dynamic/DynamicDispatch.h"

// ---- Data（System.Data） ----------------------------------------------------
#include "Data/Data.h"
#include "Data/QueryBuilder.h"

// ---- MachineLearning（统计机器学习：核 SVM / 集成 / 异常检测 / 特征选择） ----
#include "MachineLearning/MachineLearning.h"

// ---- Configuration（System.Configuration） ----------------------------------
#include "ServiceProcess/ServiceController.h"
#include "ServiceProcess/ServiceMonitor.h"
#include "Configuration/ConfigurationManager.h"
#include "Configuration/PolicyEvaluator.h"
#include "Configuration/FeatureToggle.h"
#include "Configuration/ConfigurationBuilder.h"

// ---- CodeDom（System.CodeDom.Compiler） -------------------------------------
#include "CodeDom/Compiler.h"
#include "CodeDom/DiagnosticParser.h"
#include "CodeDom/CodeBuilder.h"

// ---- Transactions（System.Transactions） ------------------------------------
#include "Transactions/Transactions.h"
#include "Transactions/TransactionProtocols.h"

// ---- Reflection::Emit（System.Reflection.Emit 的 IL 部分） -------------------
// 第 101 轮：iCalendar（RFC 5545，含 RRULE 递推）
#include "Formats/ICalendar.h"
// 第 101 轮：逻辑时钟与 CRDT（复制基础件）
#include "Transactions/Replication.h"
#include "Reflection/Emit/ILGenerator.h"
#include "Reflection/Emit/AssemblyBuilder.h"

// ---- Runtime::Loader（System.Runtime.Loader） -------------------------------
#include "Runtime/Loader/AssemblyLoadContext.h"

// ---- Linq::Expressions ------------------------------------------------------
#include "Linq/Expressions/Expression.h"

// ---- Security（System.Security.Principal） ----------------------------------
#include "Security/Security.h"
#include "Security/SecretSharing.h"
#include "Security/Srp.h"

// ---- Microsoft.Win32 --------------------------------------------------------
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
#include "Microsoft/Win32/Registry.h"
#endif

// ---- 平台绑定模块（由 ASL_ENABLE_* 宏控制；关闭后头文件内容为空） -------------
#if ASL_ENABLE_OPENGL
#include "Graphics/OpenGL/GlContext.h"
#endif
#if ASL_ENABLE_DRAWING
#include "Drawing/Drawing.h"
// Imaging 与 Drawing 共用同一个开关：这是"算"（滤波/形态学/连通域/匹配）
// 与"画/存"（Graphics/编解码）的分工，像素以 0xAARRGGBB 互通。
#include "Imaging/Imaging.h"
#include "Imaging/PngCodec.h"
// Gui 依赖 Drawing::Color 与 Imaging::Image 做软件渲染（同一开关）
#include "Gui/Gui.h"
#endif
#if ASL_ENABLE_MEDIA
#include "Media/Media.h"
#include "Media/AudioCapture.h"
#include "Media/WaveResampler.h"
#endif

// ---- Graphics（ASL::Graphics：后端中立抽象 + WPF 风格 UI） --------------------
// 这里只引入"零 SDK 依赖"的部分：类型、设备接口、元素树/控件/渲染器。
// 三个后端（D3D11 / OpenGL / Vulkan）会拉进 d3d11.h 或自写 ABI，属于重量级
// 且平台相关的依赖，按需显式包含：
//     #include "ASL/Graphics/Direct3D11/D3D11Backend.h"
//     #include "ASL/Graphics/OpenGL/OpenGLBackend.h"
//     #include "ASL/Graphics/Vulkan/VulkanBackend.h"
//     #include "ASL/Graphics/Ui/UiWindow.h"      // 窗口宿主（D3D11）
#if ASL_ENABLE_GRAPHICS
#include "Graphics/Graphics.h"
#endif

// ---- OSLibrary（ASL::OSLibrary::Windows） -----------------------------------
// 放在最后：这里执行的是「通用名宏」清理（min / max / small / 1 / 0 …）。
// 库内较老的模块直接使用 1 / 0，越晚执行影响到的库内代码越少。
// 另一档「ANSI/WIDE 映射宏」不在这里：它必须紧跟每个 #include <windows.h>
// （见 Internal/WindowsAnsiMapping.h），否则 ASL 的声明在那之前就被改写了。
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
#include "OSLibrary/Windows/WindowsApi.h"
#endif

// ---- 第 104 轮：空间索引 / 三角剖分 / 等值面 / 稳健统计 / SAT / 网络流 / ODE ----
// 放在文件最末尾：这批头都依赖 String、Collections::List、Mathematics::Matrix 等
// 已经就绪的公共设施，提前包含会触发既有的循环包含（AlignedBuffer.h 与
// EncodingDetection.h 在 ASL.h 中间位置被包含时，其依赖尚未展开完毕）。
#include "Algorithms/SpatialIndex.h"
#include "Mathematics/Triangulation.h"
#include "Imaging/IsoSurface.h"
#include "SignalProcessing/AdaptiveAnalysis.h"
#include "Mathematics/RobustStatistics.h"
#include "Mathematics/SatSolving.h"
#include "Mathematics/NetworkFlow.h"
#include "Mathematics/OdeSolver.h"
#include "ReverseEngineering/ReverseEngineering.h"

// ---- 第 158 轮：归并排序树 / 顺序统计树 / 二维线段树 / 持久化 Trie ----
#include "Algorithms/MergeSortTree.h"
#include "Algorithms/OrderStatisticTree.h"
#include "Algorithms/SegmentTree2D.h"
#include "Collections/PersistentTrie.h"
#include "Collections/PersistentVector.h"

// ---- 第 159 轮：插值 / 切比雪夫 / URI / WebSocket 帧 ----
#include "Algorithms/PolynomialInterpolation.h"
#include "Algorithms/ChebyshevPolynomial.h"
#include "Text/UriParser.h"
#include "Net/WebSocketFrame.h"
#include "Net/Socks5.h"
#include "Net/Stun.h"
#include "Net/QuicPacket.h"
#include "Net/Http3Frame.h"
#include "Net/QpackStatic.h"
#include "Net/TurnMessage.h"
#include "Net/ProxyProtocol.h"
#include "Net/RedisResp.h"
#include "Net/DigestAuth.h"
#include "Net/ImapParser.h"
#include "Net/Pop3Parser.h"
#include "Net/NtpPacket.h"
#include "Net/Syslog.h"
#include "Net/MemcachedText.h"
#include "Net/RadiusPacket.h"
#include "Net/DhcpPacket.h"
#include "Net/IcmpPacket.h"
#include "Net/TftpPacket.h"
#include "Net/SnmpMessage.h"
#include "Net/RtpPacket.h"
#include "Net/RtcpPacket.h"
#include "Net/CoapMessage.h"
#include "Net/IrcMessage.h"
#include "Net/SipMessage.h"
#include "Net/ModbusFrame.h"
#include "Net/Icmpv6Packet.h"

// ---- 第 160 轮：Morton / Ball 树 / Dinic / 可回滚并查集 ----
#include "Algorithms/MortonCode.h"
#include "Algorithms/BallTree.h"
#include "Algorithms/DinicMaxFlow.h"
#include "Collections/RollbackUnionFind.h"

// ---- 第 161 轮：rank/select 位向量 / Elias-Fano / Gamma / LZSS ----
#include "Collections/RankSelectBitvector.h"
#include "Compression/EliasFano.h"
#include "Compression/IntegerCodecs.h"
#include "Compression/Lzss.h"

// ---- 第 162 轮：BWT / MTF / 差分 / 随机访问列表 ----
#include "Algorithms/BurrowsWheeler.h"
#include "Algorithms/MoveToFront.h"
#include "Compression/DeltaEncoding.h"
#include "Collections/RandomAccessList.h"
// ---- 第 163 轮：CISC（x86 解码/微码/EFLAGS/记分板）----
#include "Emulation/Cisc/X86Decoder.h"
#include "Emulation/Cisc/MicrocodeRom.h"
#include "Emulation/Cisc/Eflags.h"
#include "Emulation/Cisc/Scoreboard.h"
// ---- 第 164 轮：RISC 补充 ----
#include "Emulation/Risc/MipsDecoder.h"
#include "Emulation/Risc/ThumbDecoder.h"
#include "Emulation/Risc/RvcDecoder.h"
#include "Emulation/Risc/DependencyScheduler.h"
// ---- 第 165 轮：堆/区间/定点数 ----
#include "Collections/FibonacciHeap.h"
#include "Collections/MinMaxHeap.h"
#include "Collections/IntervalMap.h"
#include "Mathematics/FixedPointDecimal.h"

// ---- 第 166 批：TOML / JSONPath / Brainfuck / Pratt ----
#include "Text/TomlLite.h"
#include "Serialization/JsonPathLite.h"
#include "Scripting/BrainfuckInterpreter.h"
#include "Text/PrattParser.h"
// ---- 第 167 批：WebAssembly 最小工具链 ----
#include "Emulation/Wasm/Leb128.h"
#include "Emulation/Wasm/WasmModule.h"
#include "Emulation/Wasm/WasmValidator.h"
#include "Emulation/Wasm/WasmInterpreter.h"
#include "Emulation/Wasm/WasmMvpInterpreter.h"

// ---- 第 346 批：CHIP-8 虚拟机 ----
#include "Emulation/Chip8.h"

// ---- 第 168 批：并发/同步 ----
#include "Threading/CountDownLatch.h"
#include "Threading/CyclicBarrier.h"
#include "Collections/BoundedQueue.h"
#include "Threading/HazardPointer.h"
// ---- 第 169 批：编码/压缩 ----
#include "Compression/RleEncoding.h"
#include "Compression/LzwCompression.h"
#include "Text/Base58.h"
#include "Text/Utf16Codec.h"
// ---- 第 170 批：几何 ----
#include "Geometry/PolygonClipping.h"
#include "Geometry/SatCollision.h"
#include "Geometry/BezierCurve.h"
#include "Geometry/ConvexPointContainment.h"
#include "Geometry/HexGrid.h"
#include "Geometry/MinimumEnclosingBall.h"
// ---- 第 171 批：格式化 ----
#include "Text/SprintfFormat.h"
#include "Time/DurationFormat.h"
#include "Text/PluralRules.h"
#include "Text/MustacheTemplate.h"
// ---- 第 172 批：网络 ----
#include "Net/CidrBlock.h"
#include "Net/MacAddress.h"
#include "Net/MacAddressBits.h"
#include "Net/RttEstimator.h"
#include "Net/CongestionControlAimd.h"

// ---- 第 173 批：字符串索引 + 图算法 ----
#include "Algorithms/TernarySearchTree.h"
#include "Algorithms/DoubleArrayTrie.h"
#include "Algorithms/LinearBasis.h"
#include "Algorithms/TreeIsomorphism.h"
#include "Algorithms/FastWalshHadamard.h"
#include "Algorithms/MedianStream.h"
#include "Algorithms/MinimumArborescence.h"
#include "Algorithms/MaximumIndependentSet.h"
#include "Algorithms/EulerianPath.h"
#include "Algorithms/TravelingSalesman.h"
#include "Algorithms/MinimumMeanCycle.h"
#include "Algorithms/DifferenceConstraints.h"
#include "Algorithms/RadixTree.h"
#include "Algorithms/StronglyConnectedComponents.h"
#include "Algorithms/MaximalClique.h"
#include "Algorithms/BipartiteMatching.h"
#include "Algorithms/GlobalMinCut.h"
#include "Algorithms/GomoryHuTree.h"
// ---- 第 174 批：数值优化 ----
#include "Mathematics/GoldenSectionSearch.h"
#include "Mathematics/BrentMinimizer.h"
#include "Mathematics/SecantMethod.h"
#include "Mathematics/MullerMethod.h"
#include "Mathematics/NelderMead.h"
#include "Mathematics/ConjugateGradient.h"
#include "Mathematics/SimplexLinearProgram.h"
#include "Mathematics/GaussNewtonFit.h"

// ---- 第 175 批：堆与高级排序 ----
#include "Collections/BinomialHeap.h"
#include "Algorithms/RadixSortLsd.h"
#include "Algorithms/TimSortLite.h"
#include "Algorithms/IntroSortLite.h"
#include "Algorithms/AdaptiveHeapSort.h"
#include "Algorithms/TreapMap.h"
// ---- 第 176 批：编码与古典密码 ----
#include "Text/Base32Encoding.h"
#include "Text/BaseEncoding.h"
#include "Text/Base91.h"
#include "Text/MorseCode.h"
#include "Text/BraillePattern.h"
#include "Text/CaesarCipher.h"
#include "Collections/CuckooFilterLite.h"
// ---- 第 177 批：概率与哈希 ----
#include "Algorithms/ReservoirSampling.h"
#include "Algorithms/ConsistentHashing.h"
#include "Algorithms/RendezvousHashing.h"
#include "Collections/LruCacheTtl.h"
#include "Algorithms/MinHash.h"
#include "Algorithms/HyperLogLogLite.h"

// ---- 第 178 批：树与索引 ----
#include "Algorithms/AvlTreeOrderedSet.h"
#include "Algorithms/BTreeMap.h"
#include "Text/RopeText.h"
#include "Text/PieceTable.h"
#include "Collections/LsmMemTable.h"
#include "Algorithms/FractalTreeIndex.h"
// ---- 第 179 批：文本处理 ----
#include "Text/TextProcessing.h"
// ---- 第 180 批：日历算术 ----
#include "Time/CalendarArithmetic.h"
// ---- 第 181 批：小型线性代数 ----
#include "Mathematics/LinearAlgebraLite.h"
// ---- 第 182 批：结构化文本 ----
#include "Text/StructuredFormats.h"

// ---- 第 183 批：并发/限流/弹性 ----
#include "Threading/WorkStealingPool.h"
#include "Threading/FuturePromiseLite.h"
#include "Threading/ChannelMpmc.h"
#include "Net/RateLimiting.h"
#include "Threading/ResiliencePatterns.h"
#include "Threading/SequenceLock.h"
// ---- 第 184 批：校验与哈希 ----
#include "Security/ChecksumAlgorithms.h"
// ---- 第 185 批：颜色科学与光栅化 ----
#include "Graphics/ColorScience.h"
#include "Graphics/Rasterization.h"

// ---- 第 186 批：区间调度 / 排序网络 / 迷宫 / 划分计数 ----
#include "../Extension/Algorithms/IntervalScheduling.h"
#include "../Extension/Algorithms/BitonicSort.h"
#include "../Extension/Algorithms/MazeGenerator.h"
#include "Mathematics/PartitionNumbers.h"

// ---- 第 187 批：骑士巡游 / 生命游戏 / 井字棋 ----
#include "../Extension/Algorithms/KnightTour.h"
#include "../Extension/Algorithms/GameOfLife.h"
#include "../Extension/Algorithms/TicTacToeSolver.h"

// ---- 第 188 批：8 数码 / 装箱 / 排列编号 ----
#include "../Extension/Algorithms/SlidingPuzzle.h"
#include "../Extension/Algorithms/BinPacking.h"
#include "Mathematics/PermutationRank.h"

// ---- 第 189 批：硬币数论 / 无偏博弈 / 折线简化 ----
#include "Mathematics/CoinProblem.h"
#include "../Extension/Algorithms/ImpartialGames.h"
#include "../Extension/Algorithms/PolylineSimplification.h"

// ---- 第 190 批：水壶问题 / 约瑟夫环 / 鸡蛋掉落 / 矩阵链 ----
#include "../Extension/Algorithms/WaterJug.h"
#include "Mathematics/Josephus.h"
#include "../Extension/Algorithms/EggDropping.h"
#include "../Extension/Algorithms/MatrixChain.h"

// ---- 第 191 批：子数组极值 / 作业调度 / 跳跃游戏 ----
#include "../Extension/Algorithms/MaxSubarray.h"
#include "../Extension/Algorithms/SubarrayClassics.h"
#include "../Extension/Algorithms/JobSequencing.h"
#include "../Extension/Algorithms/FlowShopScheduling.h"
#include "../Extension/Algorithms/JumpGame.h"

// ---- 第 192 批：股票交易 / 多数元素 / 加油站 ----
#include "../Extension/Algorithms/StockTrading.h"
#include "../Extension/Algorithms/MajorityElement.h"
#include "../Extension/Algorithms/GasStation.h"

// ---- 第 193 批：接雨水 / 分发糖果 / 任务调度 ----
#include "../Extension/Algorithms/RainWater.h"
#include "../Extension/Algorithms/CandyDistribution.h"
#include "../Extension/Algorithms/TaskScheduling.h"

// ---- 第 194 批：经典字符串与矩形算法 ----
#include "../Extension/Algorithms/StringClassics.h"
#include "../Extension/Algorithms/RectangleClassics.h"
#include "../Extension/Algorithms/ConsecutiveSequence.h"

// ---- 第 195-199 轮：图/DP/贪心/栈链表/位运算 ----
#include "../Extension/Algorithms/TopologicalSortClassics.h"
#include "../Extension/Algorithms/GridSearchClassics.h"
#include "../Extension/Algorithms/DpClassicsII.h"
#include "../Extension/Algorithms/GreedyIntervalClassics.h"
#include "../Extension/Algorithms/StackListClassics.h"
#include "../Extension/Algorithms/BitClassics.h"

// ---- 第 200-202 批：二叉树 / 矩阵 DP / 字符串 DP ----
#include "../Extension/Algorithms/BinaryTreeClassics.h"
#include "../Extension/Algorithms/MatrixDpClassics.h"
#include "../Extension/Algorithms/StringDpClassics.h"

// ---- 第 203-207 轮：双指针 / 单调栈 / 哈希前缀和 / 二分 / 数学 ----
#include "../Extension/Algorithms/ArrayTwoPointer.h"
#include "../Extension/Algorithms/MonotonicStackClassics.h"
#include "../Extension/Algorithms/HashPrefixClassics.h"
#include "../Extension/Algorithms/BinarySearchClassics.h"
#include "../Extension/Algorithms/MathClassics.h"

// ---- 通用能力收敛：单模式匹配 / Trie 与键值容器 ----
#include "Algorithms/StringMatching.h"
#include "Algorithms/TrieAndKeyValue.h"

// ---- 第 213-214 轮：树状数组补充 / 非比较排序 / 优先队列 ----
#include "Collections/FenwickTree.h"
#include "Algorithms/LinearSorts.h"
#include "Collections/PriorityQueue.h"

// ---- 第 217 轮：并查集经典题（Extension） ----
#include "../Extension/Algorithms/UnionFindClassics.h"

// ---- 第 236 轮：Zobrist / 树上倍增 / 矩阵区间 / 栈贪心 ----
#include "Algorithms/ZobristHash.h"
#include "Algorithms/BinaryLifting.h"
#include "../Extension/Algorithms/MatrixAndIntervalClassics.h"
#include "../Extension/Algorithms/StackGreedyClassics.h"

// ---- 第 237 轮：树链剖分 / 滑动窗口进阶 / 博弈 ----
#include "Algorithms/HeavyLightDecomposition.h"
#include "../Extension/Algorithms/SlidingWindowClassicsII.h"
#include "../Extension/Algorithms/GameTheoryClassics.h"

// ---- 第 265 轮：C 风格预处理器（CodeDom） ----
#include "CodeDom/Preprocessor.h"

// ---- 第 266 轮：SIMD 内核（Numerics/HPC） ----
#include "Numerics/SimdLite.h"

// ---- 第 267 轮：BVH 包围盒层次（Graphics） ----
#include "Graphics/Bvh.h"

// ---- 第 268 轮：稠密矩阵内核（Numerics/HPC） ----
#include "Numerics/MatrixKernels.h"

// ---- 第 270 轮：网格连通经典题（Extension） ----
#include "../Extension/Algorithms/GridComponentClassics.h"

// ---- 第 271 轮：代码格式化 / 卷积内核 / 区间扫描经典题 ----
#include "CodeDom/CodeFormatter.h"
#include "Numerics/Convolution.h"
#include "../Extension/Algorithms/IntervalSweepClassics.h"

// ---- 第 272 轮：表达式编译器 / CSR 稀疏内核 / 视锥剔除 / 数组扫描题 ----
#include "CodeDom/ExpressionCompiler.h"
#include "Numerics/SparseKernels.h"
#include "Graphics/Frustum.h"
#include "../Extension/Algorithms/ArraySweepClassics.h"

// ---- 第 273 轮：射线求交 / 前缀和 / 字节码度量 / 字符串贪心题 ----
#include "Graphics/RayIntersection.h"
#include "Numerics/PrefixScan.h"
#include "Scripting/BytecodeMetrics.h"
#include "../Extension/Algorithms/StringGreedyClassics.h"

// ---- 第 274 轮：多项式内核 / 视锥+BVH 层次剔除 / 有序矩阵搜索 ----
#include "Numerics/Polynomial.h"
#include "../Extension/Algorithms/MatrixSearchClassics.h"

// ---- 第 218 轮：一维线段树（区间加 / 区间赋值） ----
#include "Algorithms/SegmentTree.h"

// ---- 第 334 批：区间取 min/max 线段树 ----
#include "Algorithms/SegmentTreeBeats.h"

// ---- 第 221-223 轮：工业底座（服务容器 / 命令栈 / 模块宿主） ----
#include "ComponentModel/ServiceProvider.h"
#include "ComponentModel/CommandStack.h"
#include "Runtime/ModuleHost.h"

// ---- 第 224-226 轮：代码生成底座（词法 / 生成 / 依赖分析） ----
#include "CodeDom/Lexer.h"
#include "CodeDom/SourceGenerator.h"
#include "CodeDom/IncludeAnalyzer.h"

// ---- 第 227-229 轮：动态值 / 零分配脚本绑定 / 增量代码生成 ----
#include "Dynamic/Variant.h"
#include "Scripting/HostBindings.h"
#include "CodeDom/IncrementalGenerator.h"

// ---- 第 230-232 轮：GPU 计算底座（描述符 / 着色器生成 / 工作负载规划） ----
#include "Graphics/Compute/ComputeAbstractions.h"
#include "Graphics/Compute/WorkloadPlanner.h"
#include "CodeDom/ComputeShaderGenerator.h"

// ---- 第 238-240 轮：GPU 参数链路（布局 / 打包 / 派发策略） ----
#include "Graphics/Compute/ParameterLayout.h"
#include "Graphics/Compute/ArgumentBuffer.h"
#include "Graphics/Compute/DispatchPolicy.h"

// ---- 第 241-244 轮：GPU 执行规划（归约/结构体镜像/内核图/别名） ----
#include "Graphics/Compute/ReductionPlan.h"
#include "CodeDom/ParameterStructGenerator.h"
#include "Graphics/Compute/KernelGraph.h"
#include "Graphics/Compute/ResourceAliasing.h"

// ---- 第 245-249 轮：GPU 管线与性能建模 ----
#include "Graphics/Compute/PipelineState.h"
#include "Graphics/Compute/BindGroupLayout.h"
#include "Graphics/Compute/HeapSuballocator.h"
#include "Graphics/Compute/FrameGraph.h"
#include "Graphics/Compute/RooflineModel.h"

// ---- 第 250-252 轮：纹理布局 / 变体表 / 屏障规划 ----
#include "Graphics/Compute/TextureLayout.h"
#include "Graphics/Compute/ShaderPermutation.h"
#include "Graphics/Compute/BarrierPlanner.h"

// ---- 第 253-258 轮：描述符/上传环/栅栏/时间戳/着色器结构/内核目录 ----
#include "Graphics/Compute/DescriptorPool.h"
#include "Graphics/Compute/UploadRing.h"
#include "Graphics/Compute/FenceTracker.h"
#include "Graphics/Compute/TimestampProfiler.h"
#include "CodeDom/StructuredBufferGenerator.h"
#include "Graphics/Compute/ComputeKernelCatalog.h"

// ---- 第 259-264 轮：缓冲视图/子资源/间接命令/合并模型/诊断/队列调度 ----
#include "Graphics/Compute/BufferView.h"
#include "Graphics/Compute/SubresourceRange.h"
#include "Graphics/Compute/IndirectCommandLayout.h"
#include "Graphics/Compute/MemoryCoalescingModel.h"
#include "CodeDom/ShaderDiagnostic.h"
#include "Graphics/Compute/QueueScheduler.h"

// ---- 第 275-278 轮：图像滤波 / 量化 / SoA 变换 / 批量剔除 ----
#include "Numerics/ImageFilters.h"
#include "Numerics/QuantizeKernels.h"
#include "Numerics/SoaTransforms.h"
#include "Graphics/FrustumBatch.h"

// ---- 第 279-282 轮：矩阵乘 / 向量距离 / 位压缩 / 归一化 ----
#include "Numerics/MatrixMultiplyKernels.h"
#include "Numerics/VectorDistanceKernels.h"
#include "Numerics/BitPackKernels.h"
#include "Numerics/NormalizationKernels.h"

// ---- 第 283-286 轮：FFT / 顶点变换 / 插值 / 批量碰撞 ----
#include "Numerics/FftKernels.h"
#include "Graphics/VertexTransformKernels.h"
#include "Numerics/InterpolationKernels.h"
#include "Graphics/CollisionKernels.h"

// ---- 第 287-289 轮：FFT 卷积 / 窗函数 / 频谱分析 ----
#include "Numerics/FftConvolution.h"
#include "Numerics/WindowKernels.h"
#include "Numerics/SpectrumKernels.h"

// ---- 第 290-295 轮：实数 FFT / 音高 / 重采样 / 信号统计 / DCT / 直方图 ----
#include "Numerics/RealFft.h"
#include "Numerics/PitchKernels.h"
#include "Numerics/ResampleKernels.h"
#include "Numerics/SignalStatsKernels.h"
#include "Numerics/DctKernels.h"
#include "Numerics/HistogramKernels.h"

// ---- 第 296-300 轮：梅尔滤波器组 / MFCC / 重叠保留卷积 / 噪声 / 特征缩放 ----
#include "Numerics/MelFilterBank.h"
#include "Numerics/MfccKernels.h"
#include "Numerics/BlockConvolution.h"
#include "Numerics/NoiseKernels.h"
#include "Numerics/FeatureScaler.h"

// ---- 第 301-305 轮：积分图/自适应阈值/连通域/边缘/形态学 ----
#include "Numerics/IntegralImage.h"
#include "Numerics/AdaptiveThreshold.h"
#include "Numerics/ConnectedComponents.h"
#include "Numerics/EdgeKernels.h"
#include "Numerics/MorphologyKernels.h"

// ---- 第 308 轮：Canny 双阈值 + 滞后连接 ----
#include "Numerics/CannyKernels.h"

// ---- 第 311 轮：字节码压缩 / 三地址 IR / 三维模板 / 三角网格 ----
#include "Scripting/ChunkCompactor.h"
#include "CodeDom/IrBuilder.h"
#include "Numerics/Stencil.h"
#include "Graphics/TriangleMesh.h"

// ---- 第 312 轮：矩阵转置 / 三角形 BVH 射线 / IR 校验 ----
#include "Numerics/TransposeKernels.h"
#include "CodeDom/IrVerifier.h"

// ---- 第 313 轮：CSR 转置 / 网格拓扑 ----
#include "Graphics/MeshTopology.h"

// ---- 第 315 轮：静态类型迷你语言 / GUI 标记与运行时 ----
#include "Scripting/TypedScript.h"
#include "CodeDom/UiMarkup.h"
#include "Gui/UiRuntime.h"

// ---- 第 317 轮：可扩展渲染图编译 / 符号计算 ----
#include "Graphics/Compute/RenderGraphCompiler.h"
#include "Mathematics/Symbolic.h"

// ---- 第 320 批：动态森林 / 离线动态连通性 / 图着色 ----
#include "Algorithms/LinkCutTree.h"
#include "Algorithms/DynamicConnectivity.h"
#include "Algorithms/GraphColoring.h"

// ---- 第 321 批：Protobuf 线格式 / Bencode / Thrift 二进制协议 ----
#include "Formats/ProtobufWire.h"
#include "Formats/Bencode.h"
#include "Formats/ThriftBinary.h"

// ---- 第 322 批：梯度优化器 / 字节 BPE / token 采样 ----
#include "MachineLearning/GradientOptimizers.h"
#include "MachineLearning/BytePairEncoder.h"
#include "MachineLearning/TokenSampler.h"

// ---- 第 323 批：NTT 多项式 / K 短路 / 最大团 ----
#include "Mathematics/ModularPolynomial.h"
#include "Algorithms/KShortestPaths.h"
#include "Algorithms/MaximumClique.h"

// ---- 第 324-325 批：损失函数/分词/调度 + 割点桥/费用流/重心分解 ----
#include "MachineLearning/LossFunctions.h"
#include "MachineLearning/WordPieceTokenizer.h"
#include "MachineLearning/LearningRateSchedulers.h"
#include "Algorithms/ArticulationAndBridges.h"
#include "Algorithms/MinCostMaxFlow.h"
#include "Algorithms/CentroidDecomposition.h"

// ---- 第 326 批：求根 / 数论函数 / 反向自动微分 ----
#include "Numerics/RootFinding.h"
#include "Mathematics/NumberTheoryFunctions.h"
#include "Numerics/ReverseAutodiff.h"

// ---- 第 329 批：GUI 代码生成（HTML）+ 脚本驱动 UI 动作 ----
#include "Gui/UiHtmlGenerator.h"
#include "Gui/UiScriptBinding.h"

// ---- 第 330 批：类 Electron 的轻量应用宿主 ----
#include "Gui/WebAppHost.h"

// ---- 第 331 批：VM 改造 + 本机/虚拟机互操作 ----
#include "Scripting/NativeInterop.h"

// ---- 第 333 批：寄存器分配 / 伙伴分配器 / 六边形网格 ----
#include "Scripting/RegisterAllocator.h"

// ---- 第 701-703 批：C# / SQL DDL / proto3 代码生成 ----
#include "CodeDom/CSharpEmitter.h"
#include "CodeDom/SqlDdlGenerator.h"
#include "CodeDom/ProtoSchemaGenerator.h"

// ---- 第 704-712 批：字符串提取 / 路由 / 中间件 / SSE / JSON-RPC / COFF / DWARF / TS / SmallBuffer ----
#include "ReverseEngineering/StringExtractor.h"
#include "Net/HttpRouter.h"
#include "Net/HttpMiddleware.h"
#include "Net/SseWriter.h"
#include "Net/JsonRpcDispatcher.h"
#include "ReverseEngineering/CoffSymbols.h"
#include "ReverseEngineering/DwarfLineTable.h"
#include "CodeDom/TypeScriptEmitter.h"
#include "Memory/SmallBuffer.h"

// ---- 第 799-802 批：搜索 / UTF-8 / Base64 / LZF 快速路径（性能优化） ----
#include "Text/BoyerMooreSearch.h"
#include "Text/Utf8Scan.h"
#include "Compression/LzfFast.h"

// ---- 第 803-806 批：行号索引 / TextRank 加速 / HTTP 头扫描 / JSON 只读扫描 ----
#include "Text/LineIndex.h"
#include "Net/HttpHeaderScan.h"
#include "Serialization/JsonScan.h"

// ---- 第 807-810 批：GapBuffer 批量编辑 / 查询串扫描 / 词干缓存 / ASCII 折叠 ----
#include "Collections/GapBufferBatch.h"
#include "Net/HttpQueryScan.h"
#include "Text/PorterStemmerFast.h"
#include "Text/CaseFoldFast.h"

// ---- 第 811 批：ASCII 空白裁剪查表 ----
#include "Text/TrimFast.h"

// ---- 第 812 批：连续数组内省排序快速路径 ----
#include "Collections/SortFast.h"

// ---- 第 813 批：ASCII 空白分词零拷贝游标 ----
#include "Text/WhitespaceSplitFast.h"

// ---- 第 814 批：JSON 字符串转义查表快速路径 ----

// ---- 第 815 批：十进制/十六进制整数查表解析 ----
#include "Text/NumberParseFast.h"

// ---- 第 816 批：PackBits 行程编码快速路径 ----
#include "Compression/PackBitsFast.h"

// ---- 第 817 批：行尾归一化快速路径 ----
#include "Text/LineEndingNormalizeFast.h"

// ---- 第 818 批：有序数组二分与指数搜索快速路径 ----
#include "Algorithms/BinarySearchFast.h"

// ---- 第 819 批：RFC 4180 CSV 零拷贝扫描 ----
#include "Data/CsvScanFast.h"

// ---- 第 820 批：字对齐批量位运算快速路径 ----
#include "Collections/BitBlitFast.h"

// ---- 第 821 批：LEB128 varint 快速编解码 ----
#include "Serialization/VarintFast.h"

// ---- 第 822 批：ASCII 字符类别位图与批量扫描 ----
#include "Text/CharClassFast.h"

// ---- 第 823 批：任意字符集合裁剪快速路径 ----
#include "Text/TrimSetFast.h"

// ---- 第 824 批：多分隔符零拷贝分词游标 ----
#include "Text/SplitAnyFast.h"

// ---- 第 825 批：UTF-8 严格校验快速路径 ----
#include "Text/Utf8ValidateFast.h"

// ---- 第 826 批：UTF-16/UTF-8 纯 ASCII 快速转换 ----
#include "Text/Utf16AsciiFast.h"

// ---- 第 827 批：十六进制查表编解码 ----

// ---- 第 828 批：贪心单词换行快速路径 ----
#include "Text/WordWrapFast.h"

// ---- 第 829 批：零拷贝行游标 ----
#include "Text/LineScanFast.h"

// ---- 第 830 批：HTML 转义快速路径 ----
#include "Text/EscapeHtmlFast.h"

// ---- 第 831 批：定宽整数字节写出快速路径 ----
#include "Buffers/ByteWriterFast.h"

// ---- 第 832 批：定宽整数顺序读取快速路径 ----
#include "Buffers/ByteReaderFast.h"

// ---- 第 833 批：2 的幂容量环形缓冲 ----
#include "Collections/RingBufferFast.h"

// ---- 第 834 批：连续数组二叉堆快速路径 ----
#include "Collections/BinaryHeapFast.h"

// ---- 第 835 批：位图置位/清零位检索快速路径 ----
#include "Collections/BitSetIterFast.h"

// ---- 第 836 批：线性竞技场分配器 ----
#include "Memory/ArenaFast.h"

// ---- 第 837 批：固定大小块池 ----
#include "Memory/BlockPoolFast.h"

// ---- 第 838 批：UInt64→UInt32 开放寻址哈希索引 ----
#include "Collections/HashIndexFast.h"

// ---- 第 839 批：前缀和快速路径 ----
#include "Algorithms/PrefixSumFast.h"

// ---- 第 840 批：定长滑动窗口统计 ----
#include "Algorithms/SlidingWindowFast.h"

// ---- 第 841 批：有序数组去重与集合运算 ----
#include "Algorithms/SortedSetOpsFast.h"

// ---- 第 842 批：三路划分与快速选择 ----
#include "Algorithms/PartitionFast.h"

// ---- 第 843 批：编辑距离与阈值带查询 ----
#include "Algorithms/EditDistanceFast.h"

// ---- 第 844 批：位并行 LCS 长度 ----
#include "Algorithms/LcsFast.h"

// ---- 第 845 批：字节直方图快速路径 ----
#include "Algorithms/HistogramFast.h"

// ---- 第 846 批：Top-K 堆筛选快速路径 ----
#include "Algorithms/TopKFast.h"

// ---- 第 847 批：LZSS 滑动窗口压缩 ----
#include "Compression/LzssFast.h"

// ---- 第 848 批：增量 ZigZag varint 序列 ----
#include "Compression/DeltaVarintFast.h"

// ---- 第 849 批：LSB 优先位流读写器 ----
#include "Compression/BitStreamFast.h"

// ---- 第 850 批：字节 Move-To-Front 变换 ----
#include "Compression/MtfFast.h"

// ---- 第 851 批：Adler-32 展开快速路径 ----
#include "Compression/Adler32Fast.h"

// ---- 第 852 批：CRC-32/CRC-32C 切片四字节表快速路径 ----
#include "Cryptography/Crc32Fast.h"

// ---- 第 853 批：CRC-64/XZ 切片八字节表快速路径 ----
#include "Cryptography/Crc64Fast.h"

// ---- 第 854 批：常数时间字节工具 ----

// ---- 第 855 批：URL 百分号编解码快速路径 ----
#include "Net/UrlCodecFast.h"

// ---- 第 856 批：Cookie 请求头零拷贝解析 ----
#include "Net/CookieParseFast.h"

// ---- 第 857 批：IPv4 严格解析与格式化 ----
#include "Net/Ipv4ParseFast.h"

// ---- 第 858 批：RFC 4180 CSV 字段转义快速路径 ----
#include "Data/CsvEscapeFast.h"

// ---- 第 859 批：整数千分位分组快速路径 ----
#include "Data/DecimalFormatFast.h"

// ---- 第 860 批：代码标识符快速转换与净化 ----
#include "CodeDom/CodeIdentifierFast.h"

// ---- 第 861 批：缩进感知代码写出器 ----
#include "CodeDom/IndentWriterFast.h"

// ---- 第 862 批：预编译动态值路径 ----
#include "Dynamic/DynamicPathFast.h"

// ---- 第 863 批：JSON 数字严格解析与整数格式化 ----
#include "Serialization/JsonNumberFast.h"

// ---- 第 864 批：十六进制转储快速路径 ----
#include "Serialization/HexDumpFast.h"

// ---- 第 865 批：文本与数字填充快速路径 ----
#include "Text/PaddingFast.h"

// ---- 第 866 批：轻量词法扫描游标 ----
#include "Text/TokenScanFast.h"

// ---- 第 867 批：INI 配置快速扫描 ----
#include "Configuration/IniScanFast.h"

// ---- 第 868 批：奇数位素数筛 ----
#include "Algorithms/SieveFast.h"

// ---- 第 869 批：跨字位域提取与写入 ----
#include "Collections/BitFieldFast.h"

// ---- 第 870 批：数值列统计快速路径 ----
#include "Data/TableColumnFast.h"

// ---- 第 871 批：半开区间归并快速路径 ----
#include "Collections/IntervalMergeFast.h"

// ---- 第 872 批：Rice 编码快速路径 ----
#include "Compression/GolombRiceFast.h"

// ---- 第 873 批：ASCII 字节频率统计快速路径 ----
#include "Text/CharFrequencyFast.h"

// ---- 第 874 批：前后缀判定与公共首尾快速路径 ----
#include "Text/AffixFast.h"

// ---- 第 875 批：XML 转义与实体还原快速路径 ----
#include "Text/XmlEscapeFast.h"

// ---- 第 876 批：UTF-8 码位定位与按码位切片 ----
#include "Text/Utf8PositionFast.h"

// ---- 第 877 批：shell 通配符匹配快速路径 ----
#include "Text/GlobMatchFast.h"

// ---- 第 878 批：ASCII 大小写变换快速路径 ----
#include "Text/AsciiTransformFast.h"

// ---- 第 879 批：文本词行与出现次数度量 ----
#include "Text/WordMetricsFast.h"

// ---- 第 880 批：子串批量替换与删除快速路径 ----
#include "Text/ReplaceAllFast.h"

// ---- 第 881 批：Unicode BOM 识别与剥离 ----
#include "Text/BomFast.h"

// ---- 第 882 批：字符串视图连接快速路径 ----
#include "Text/JoinFast.h"

// ---- 第 883 批：字节模式查找与批量变换快速路径 ----
#include "Buffers/BytePatternFast.h"

// ---- 第 884 批：字节缓冲差异与重叠长度快速路径 ----
#include "Buffers/BufferDiffFast.h"

// ---- 第 885 批：字节序翻转快速路径 ----
#include "Buffers/ByteSwapFast.h"

// ---- 第 886 批：周期缓冲填充与最小周期计算 ----
#include "Buffers/BufferRepeatFast.h"

// ---- 第 887 批：定点位向量 Rank/Select 快速路径 ----
#include "Collections/StaticBitVectorFast.h"

// ---- 第 888 批：Fenwick 顺序统计快速路径 ----
#include "Collections/OrderStatisticFast.h"

// ---- 第 889 批：位向量区间操作与置位扫描 ----
#include "Collections/BitSetScanFast.h"

// ---- 第 890 批：有序数组二分定位与原地增删 ----
#include "Collections/SortedArrayOpsFast.h"

// ---- 第 891 批：固定容量有序样本中位数跟踪 ----
#include "Collections/MedianTrackerFast.h"

// ---- 第 892 批：游程编码与解码快速路径 ----
#include "Compression/RunLengthFast.h"

// ---- 第 893 批：单调与旋转序列定位快速路径 ----
#include "Algorithms/MonotonicSearchFast.h"

// ---- 第 894 批：最大最小连续子段和快速路径 ----
#include "Algorithms/KadaneFast.h"

// ---- 第 895 批：多数元素投票与确认快速路径 ----
#include "Algorithms/MajorityFast.h"

// ---- 第 896 批：变位词判定与滑动窗口计数 ----
#include "Algorithms/AnagramFast.h"

// ---- 第 897 批：数组原地旋转快速路径 ----
#include "Algorithms/RotateFast.h"

// ---- 第 898 批：有序数组双指针配对求和 ----
#include "Algorithms/PairSumFast.h"

// ---- 第 899 批：小整数键稳定计数排序 ----
#include "Algorithms/CountingSortFast.h"

// ---- 第 900 批：归并逆序对计数快速路径 ----
#include "Algorithms/InversionCountFast.h"

// ---- 第 901 批：矩阵转置旋转与翻转 ----
#include "Algorithms/TransposeFast.h"

// ---- 第 902 批：字典序排列推进快速路径 ----
#include "Algorithms/NextPermutationFast.h"

// ---- 第 903 批：ZigZag 映射与差分编码 ----
#include "Compression/ZigZagFast.h"

// ---- 第 904 批：定宽位打包与解包快速路径 ----
#include "Compression/BitPackingWidthFast.h"

// ---- 第 905 批：频率表归一化快速路径 ----
#include "Compression/FrequencyNormalizeFast.h"

// ---- 第 906 批：CRC-16/CCITT-FALSE 查表路径 ----
#include "Cryptography/Crc16Fast.h"

// ---- 第 907 批：CRC-8/SMBUS 查表路径 ----
#include "Cryptography/Crc8Fast.h"

// ---- 第 908 批：FNV-1a 32/64 位哈希快速路径 ----
#include "Cryptography/FnvHashFast.h"

// ---- 第 909 批：IPv6 文本解析与前缀比较 ----
#include "Net/Ipv6TextFast.h"

// ---- 第 910 批：查询串解析与百分号解码 ----
#include "Net/QueryStringFast.h"

// ---- 第 911 批：HTTP 状态码分类与解析 ----
#include "Net/HttpStatusFast.h"

// ---- 第 912 批：表格行索引稳定排序与排名 ----
#include "Data/TableSortFast.h"

// ---- 第 913 批：定点十进制解析格式化与缩放 ----
#include "Data/ScaledDecimalFast.h"

// ---- 第 914 批：布尔文本解析与格式化 ----
#include "Data/BoolParseFast.h"

// ---- 第 915 批：C/C++ 注释剥离与计数 ----
#include "CodeDom/CommentStripFast.h"

// ---- 第 916 批：源码行起始表与行列定位 ----
#include "CodeDom/SourceLineTableFast.h"

// ---- 第 917 批：严格 JSON 语法校验 ----
#include "Serialization/JsonValidateFast.h"

// ---- 第 918 批：JSON Pointer 转义与分段 ----
#include "Serialization/JsonPointerFast.h"

// ---- 第 919 批：LEB128 变长整数编解码 ----
#include "Serialization/Leb128Fast.h"

// ---- 第 920 批：环境变量占位符展开 ----
#include "Configuration/EnvExpandFast.h"

// ---- 第 921 批：魔数文件类型识别 ----
#include "Formats/FileSignatureFast.h"

// ---- 第 922 批：词法路径规范化与组成提取 ----
#include "IO/PathNormalizeFast.h"

// ---- 第 923 批：字节码宽度表遍历快速路径 ----
#include "Scripting/BytecodeWalkFast.h"

// ---- 第 924 批：固定容量调用栈帧 ----
#include "Scripting/StackFrameFast.h"

// ---- 第 925 批：虚拟机寄存器槽与脏位图 ----
#include "Scripting/RegisterSlotFast.h"

// ---- 第 926 批：前向跳转回填表快速路径 ----
#include "Scripting/JumpPatchFast.h"

// ---- 第 927 批：虚拟机操作数字压缩与流 ----
#include "Scripting/ScriptOperandFast.h"

// ---- 第 928 批：脚本名称字符串驻留 ----
#include "Scripting/StringInternFast.h"

// ---- 第 929 批：字节码栈深度静态校验 ----
#include "Scripting/BytecodeVerifyFast.h"

// ---- 第 930 批：事件循环就绪队列 ----
#include "Scripting/ReadyQueueFast.h"

// ---- 第 931 批：调试行号映射表 ----
#include "Scripting/DebugLineMapFast.h"

// ---- 第 932 批：指令起点偏移表 ----
#include "Scripting/InstructionOffsetFast.h"

// ---- 第 933 批：动态对象键表快速路径 ----
#include "Dynamic/VariantKeyFast.h"

// ---- 第 934 批：动态数值饱和转换与溢出检查 ----
#include "Dynamic/NumericCoerceFast.h"

// ---- 第 935 批：有序键值表交并差归并 ----
#include "Dynamic/VariantMergeFast.h"

// ---- 第 936 批：动态标量哈希混合 ----
#include "Dynamic/VariantHashFast.h"

// ---- 第 937 批：动态标量三路比较 ----
#include "Dynamic/VariantCompareFast.h"

// ---- 第 938 批：定长缓冲代码输出器 ----
#include "CodeDom/EmitterBufferFast.h"

// ---- 第 939 批：生成代码空白行整理 ----
#include "CodeDom/BlankLineFast.h"

// ---- 第 940 批：泛型类型名格式与元数解析 ----
#include "CodeDom/TypeRefFormatFast.h"

// ---- 第 941 批：点分命名空间词法工具 ----
#include "CodeDom/CodeNamespaceFast.h"

// ---- 第 942 批：多语言标识符转义 ----
#include "CodeDom/EscapeIdentifierFast.h"

// ---- 第 943 批：缩进作用域栈 ----
#include "CodeDom/IndentStackFast.h"

// ---- 第 944 批：代码片段精确预留拼接 ----
#include "CodeDom/CodeBuilderFast.h"

// ---- 第 945 批：编译器诊断格式化与解析 ----
#include "CodeDom/DiagnosticFormatFast.h"

// ---- 第 946 批：表达式括号平衡与深度 ----
#include "CodeDom/ExpressionDepthFast.h"

// ---- 第 947 批：增量生成文件指纹表 ----
#include "CodeDom/GeneratedFileMapFast.h"

// ---- 第 948 批：#region/#endregion 指令扫描 ----
#include "CodeDom/CodeRegionFast.h"

// ---- 第 949 批：Snowflake 风格 ID 打包与拆解 ----
#include "Runtime/IdDecodeFast.h"

// ---- 第 950 批：GUID 文本解析与格式化 ----
#include "Runtime/GuidTextFast.h"

// ---- 第 951 批：SPSC 无锁环形队列 ----
#include "Runtime/LockFreeRingFast.h"

// ---- 第 952 批：字节量可读格式互转 ----
#include "IO/ByteSizeFormatFast.h"

// ---- 第 953 批：路径树词法层级与祖先关系 ----
#include "IO/PathTreeFast.h"

// ---- 第 954 批：HTTP 头名大小写不敏感表 ----
#include "Net/HeaderTableFast.h"

// ---- 第 955 批：HTTP 状态行解析与生成 ----
#include "Net/StatusLineFast.h"

// ---- 第 956 批：HTTP chunked 分块帧编解码 ----
#include "Net/ChunkedFrameFast.h"

// ---- 第 957 批：URL 安全无填充 Base64 ----
#include "Net/Base64UrlFast.h"

// ---- 第 958 批：二维整数凸包快速路径 ----
#include "Algorithms/ConvexHullFast.h"

// ---- 第 959 批：k 路有序数组归并 ----
#include "Algorithms/MergeKFast.h"

// ---- 第 960 批：双调序列二分搜索 ----
#include "Algorithms/BitonicSearchFast.h"

// ---- 第 961 批：原地堆排序快速路径 ----
#include "Algorithms/HeapSortFast.h"

// ---- 第 962 批：整数矩阵乘法基础运算 ----
#include "Algorithms/MatrixMultiplyFast.h"

// ---- 第 963 批：两有序数组中位数与第 k 小 ----
#include "Algorithms/MedianOfTwoSortedFast.h"

// ---- 第 964 批：子序列判定计数与 LIS ----
#include "Algorithms/SubsequenceFast.h"

// ---- 第 965 批：整数键 LRU 索引 ----
#include "Collections/LruIndexFast.h"

// ---- 第 966 批：定时器截止时刻小顶堆 ----
#include "Collections/DeadlineQueueFast.h"

// ---- 第 967 批：行级 LCS 差异快速路径 ----
#include "Text/LineDiffFast.h"

// ---- 第 968 批：规范 Huffman 码表构建 ----
#include "Compression/HuffmanTableFast.h"

// ---- 第 969 批：长度前缀二进制记录 ----
#include "Serialization/BinaryRecordFast.h"

// ---- 第 970 批：滑动窗口吞吐统计 ----
#include "Diagnostics/ThroughputStatsFast.h"

// ---- 第 971 批：ANSI 转义序列剥离 ----
#include "Text/AnsiStripFast.h"

// ---- 第 972 批：分层配置有序合并 ----
#include "Configuration/SettingMergeFast.h"

// ---- 第 973 批：定长块空闲链表分配器 ----
#include "Memory/FreeListFast.h"

// ---- 第 974 批：Base36 大整数编码 ----
#include "Text/Base36Fast.h"

// ---- 第 975 批：host:port 文本解析与格式化 ----
#include "Net/HostPortFast.h"

// ---- 第 976 批：指数滑动平均计量器 ----
#include "Diagnostics/EmaMeterFast.h"

// ---- 第 977 批：端口范围列表校验与判定 ----
#include "Net/PortRangeFast.h"

// ---- 第 978 批：头文件保护宏生成与识别 ----
#include "CodeDom/IncludeGuardFast.h"

// ---- 第 979 批：UTF-8 安全截断与码点计数 ----
#include "Text/Utf8TruncateFast.h"

// ---- 第 980 批：电子表格单元格地址解析格式化 ----
#include "Data/CellAddressFast.h"

// ---- 第 981 批：最长连续游程统计 ----
#include "Algorithms/LongestRunFast.h"

// ---- 第 982 批：单调栈下一个更大/更小元素 ----
#include "Algorithms/NextGreaterFast.h"

// ---- 第 983 批：POSIX shell 参数引用 ----
#include "Text/ShellQuoteFast.h"

// ---- 第 984 批：KMP 前缀函数与匹配 ----
#include "Algorithms/PrefixFunctionFast.h"

// ---- 第 985 批：Z 函数与线性搜索 ----
#include "Algorithms/ZFunctionFast.h"

// ---- 第 986 批：文件名净化与保留名规避 ----
#include "IO/FileNameSanitizeFast.h"

// ---- 第 987 批：点分版本解析与比较 ----
#include "Runtime/DottedVersionFast.h"

// ---- 第 988 批：定宽字段解析与格式化 ----
#include "Data/FixedWidthFast.h"

// ---- 第 989 批：空白折叠与词数统计 ----
#include "Text/SqueezeSpacesFast.h"

// ---- 第 990 批：C/C++ 关键字识别 ----
#include "CodeDom/KeywordFast.h"

// ---- 第 991 批：媒体类型与参数解析 ----
#include "Net/MediaTypeFast.h"

// ---- 第 992 批：位反转与字节序列位反转 ----
#include "Algorithms/BitReverseFast.h"

// ---- 第 993 批：HTML 标签剥离 ----
#include "Text/HtmlTagStripFast.h"

// ---- 第 994 批：字符集名称规范化 ----
#include "Text/CharsetNameFast.h"

// ---- 第 995 批：HTTP Basic 认证头编解码 ----
#include "Net/BasicAuthFast.h"

// ---- 第 996 批：切片说明解析与归一化 ----
#include "Data/SliceSpecFast.h"

// ---- 第 997 批：URL 路径合并与点段消除 ----
#include "Net/UrlPathJoinFast.h"
