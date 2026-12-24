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

// ---- 第 803-806 批：行号索引 / TextRank 加速 / HTTP 头扫描 / JSON 只读扫描 ----
#include "Text/LineIndex.h"
#include "Net/HttpHeaderScan.h"
#include "Serialization/JsonScan.h"

// ---- 第 807-810 批：GapBuffer 批量编辑 / 查询串扫描 / 词干缓存 / ASCII 折叠 ----
#include "Collections/GapBufferBatch.h"
#include "Net/HttpQueryScan.h"

// ---- 第 811 批：ASCII 空白裁剪查表 ----

// ---- 第 812 批：连续数组内省排序快速路径 ----

// ---- 第 813 批：ASCII 空白分词零拷贝游标 ----

// ---- 第 814 批：JSON 字符串转义查表快速路径 ----

// ---- 第 815 批：十进制/十六进制整数查表解析 ----

// ---- 第 816 批：PackBits 行程编码快速路径 ----

// ---- 第 817 批：行尾归一化快速路径 ----

// ---- 第 818 批：有序数组二分与指数搜索快速路径 ----

// ---- 第 819 批：RFC 4180 CSV 零拷贝扫描 ----

// ---- 第 820 批：字对齐批量位运算快速路径 ----

// ---- 第 821 批：LEB128 varint 快速编解码 ----

// ---- 第 822 批：ASCII 字符类别位图与批量扫描 ----

// ---- 第 823 批：任意字符集合裁剪快速路径 ----

// ---- 第 824 批：多分隔符零拷贝分词游标 ----

// ---- 第 825 批：UTF-8 严格校验快速路径 ----

// ---- 第 826 批：UTF-16/UTF-8 纯 ASCII 快速转换 ----

// ---- 第 827 批：十六进制查表编解码 ----

// ---- 第 828 批：贪心单词换行快速路径 ----

// ---- 第 829 批：零拷贝行游标 ----

// ---- 第 830 批：HTML 转义快速路径 ----

// ---- 第 831 批：定宽整数字节写出快速路径 ----

// ---- 第 832 批：定宽整数顺序读取快速路径 ----

// ---- 第 833 批：2 的幂容量环形缓冲 ----

// ---- 第 834 批：连续数组二叉堆快速路径 ----

// ---- 第 835 批：位图置位/清零位检索快速路径 ----

// ---- 第 836 批：线性竞技场分配器 ----

// ---- 第 837 批：固定大小块池 ----

// ---- 第 838 批：UInt64→UInt32 开放寻址哈希索引 ----

// ---- 第 839 批：前缀和快速路径 ----

// ---- 第 840 批：定长滑动窗口统计 ----

// ---- 第 841 批：有序数组去重与集合运算 ----

// ---- 第 842 批：三路划分与快速选择 ----

// ---- 第 843 批：编辑距离与阈值带查询 ----

// ---- 第 844 批：位并行 LCS 长度 ----

// ---- 第 845 批：字节直方图快速路径 ----

// ---- 第 846 批：Top-K 堆筛选快速路径 ----

// ---- 第 847 批：LZSS 滑动窗口压缩 ----

// ---- 第 848 批：增量 ZigZag varint 序列 ----

// ---- 第 849 批：LSB 优先位流读写器 ----

// ---- 第 850 批：字节 Move-To-Front 变换 ----

// ---- 第 851 批：Adler-32 展开快速路径 ----

// ---- 第 852 批：CRC-32/CRC-32C 切片四字节表快速路径 ----

// ---- 第 853 批：CRC-64/XZ 切片八字节表快速路径 ----

// ---- 第 854 批：常数时间字节工具 ----

// ---- 第 855 批：URL 百分号编解码快速路径 ----

// ---- 第 856 批：Cookie 请求头零拷贝解析 ----

// ---- 第 857 批：IPv4 严格解析与格式化 ----

// ---- 第 858 批：RFC 4180 CSV 字段转义快速路径 ----

// ---- 第 859 批：整数千分位分组快速路径 ----

// ---- 第 860 批：代码标识符快速转换与净化 ----

// ---- 第 861 批：缩进感知代码写出器 ----

// ---- 第 862 批：预编译动态值路径 ----

// ---- 第 863 批：JSON 数字严格解析与整数格式化 ----

// ---- 第 864 批：十六进制转储快速路径 ----

// ---- 第 865 批：文本与数字填充快速路径 ----

// ---- 第 866 批：轻量词法扫描游标 ----

// ---- 第 867 批：INI 配置快速扫描 ----

// ---- 第 868 批：奇数位素数筛 ----

// ---- 第 869 批：跨字位域提取与写入 ----

// ---- 第 870 批：数值列统计快速路径 ----

// ---- 第 871 批：半开区间归并快速路径 ----

// ---- 第 872 批：Rice 编码快速路径 ----

// ---- 第 873 批：ASCII 字节频率统计快速路径 ----

// ---- 第 874 批：前后缀判定与公共首尾快速路径 ----

// ---- 第 875 批：XML 转义与实体还原快速路径 ----

// ---- 第 876 批：UTF-8 码位定位与按码位切片 ----

// ---- 第 877 批：shell 通配符匹配快速路径 ----

// ---- 第 878 批：ASCII 大小写变换快速路径 ----

// ---- 第 879 批：文本词行与出现次数度量 ----

// ---- 第 880 批：子串批量替换与删除快速路径 ----

// ---- 第 881 批：Unicode BOM 识别与剥离 ----

// ---- 第 882 批：字符串视图连接快速路径 ----

// ---- 第 883 批：字节模式查找与批量变换快速路径 ----

// ---- 第 884 批：字节缓冲差异与重叠长度快速路径 ----

// ---- 第 885 批：字节序翻转快速路径 ----

// ---- 第 886 批：周期缓冲填充与最小周期计算 ----

// ---- 第 887 批：定点位向量 Rank/Select 快速路径 ----

// ---- 第 888 批：Fenwick 顺序统计快速路径 ----

// ---- 第 889 批：位向量区间操作与置位扫描 ----

// ---- 第 890 批：有序数组二分定位与原地增删 ----

// ---- 第 891 批：固定容量有序样本中位数跟踪 ----

// ---- 第 892 批：游程编码与解码快速路径 ----

// ---- 第 893 批：单调与旋转序列定位快速路径 ----

// ---- 第 894 批：最大最小连续子段和快速路径 ----

// ---- 第 895 批：多数元素投票与确认快速路径 ----

// ---- 第 896 批：变位词判定与滑动窗口计数 ----

// ---- 第 897 批：数组原地旋转快速路径 ----

// ---- 第 898 批：有序数组双指针配对求和 ----

// ---- 第 899 批：小整数键稳定计数排序 ----

// ---- 第 900 批：归并逆序对计数快速路径 ----

// ---- 第 901 批：矩阵转置旋转与翻转 ----

// ---- 第 902 批：字典序排列推进快速路径 ----

// ---- 第 903 批：ZigZag 映射与差分编码 ----

// ---- 第 904 批：定宽位打包与解包快速路径 ----

// ---- 第 905 批：频率表归一化快速路径 ----

// ---- 第 906 批：CRC-16/CCITT-FALSE 查表路径 ----

// ---- 第 907 批：CRC-8/SMBUS 查表路径 ----

// ---- 第 908 批：FNV-1a 32/64 位哈希快速路径 ----

// ---- 第 909 批：IPv6 文本解析与前缀比较 ----

// ---- 第 910 批：查询串解析与百分号解码 ----

// ---- 第 911 批：HTTP 状态码分类与解析 ----

// ---- 第 912 批：表格行索引稳定排序与排名 ----

// ---- 第 913 批：定点十进制解析格式化与缩放 ----

// ---- 第 914 批：布尔文本解析与格式化 ----

// ---- 第 915 批：C/C++ 注释剥离与计数 ----

// ---- 第 916 批：源码行起始表与行列定位 ----

// ---- 第 917 批：严格 JSON 语法校验 ----

// ---- 第 918 批：JSON Pointer 转义与分段 ----

// ---- 第 919 批：LEB128 变长整数编解码 ----

// ---- 第 920 批：环境变量占位符展开 ----

// ---- 第 921 批：魔数文件类型识别 ----

// ---- 第 922 批：词法路径规范化与组成提取 ----

// ---- 第 923 批：字节码宽度表遍历快速路径 ----

// ---- 第 924 批：固定容量调用栈帧 ----

// ---- 第 925 批：虚拟机寄存器槽与脏位图 ----

// ---- 第 926 批：前向跳转回填表快速路径 ----

// ---- 第 927 批：虚拟机操作数字压缩与流 ----

// ---- 第 928 批：脚本名称字符串驻留 ----

// ---- 第 929 批：字节码栈深度静态校验 ----

// ---- 第 930 批：事件循环就绪队列 ----

// ---- 第 931 批：调试行号映射表 ----

// ---- 第 932 批：指令起点偏移表 ----

// ---- 第 933 批：动态对象键表快速路径 ----

// ---- 第 934 批：动态数值饱和转换与溢出检查 ----

// ---- 第 935 批：有序键值表交并差归并 ----

// ---- 第 936 批：动态标量哈希混合 ----

// ---- 第 937 批：动态标量三路比较 ----

// ---- 第 938 批：定长缓冲代码输出器 ----

// ---- 第 939 批：生成代码空白行整理 ----

// ---- 第 940 批：泛型类型名格式与元数解析 ----

// ---- 第 941 批：点分命名空间词法工具 ----

// ---- 第 942 批：多语言标识符转义 ----

// ---- 第 943 批：缩进作用域栈 ----

// ---- 第 944 批：代码片段精确预留拼接 ----

// ---- 第 945 批：编译器诊断格式化与解析 ----

// ---- 第 946 批：表达式括号平衡与深度 ----

// ---- 第 947 批：增量生成文件指纹表 ----

// ---- 第 948 批：#region/#endregion 指令扫描 ----

// ---- 第 949 批：Snowflake 风格 ID 打包与拆解 ----

// ---- 第 950 批：GUID 文本解析与格式化 ----

// ---- 第 951 批：SPSC 无锁环形队列 ----

// ---- 第 952 批：字节量可读格式互转 ----

// ---- 第 953 批：路径树词法层级与祖先关系 ----

// ---- 第 954 批：HTTP 头名大小写不敏感表 ----

// ---- 第 955 批：HTTP 状态行解析与生成 ----

// ---- 第 956 批：HTTP chunked 分块帧编解码 ----

// ---- 第 957 批：URL 安全无填充 Base64 ----

// ---- 第 958 批：二维整数凸包快速路径 ----

// ---- 第 959 批：k 路有序数组归并 ----

// ---- 第 960 批：双调序列二分搜索 ----

// ---- 第 961 批：原地堆排序快速路径 ----

// ---- 第 962 批：整数矩阵乘法基础运算 ----

// ---- 第 963 批：两有序数组中位数与第 k 小 ----

// ---- 第 964 批：子序列判定计数与 LIS ----

// ---- 第 965 批：整数键 LRU 索引 ----

// ---- 第 966 批：定时器截止时刻小顶堆 ----

// ---- 第 967 批：行级 LCS 差异快速路径 ----

// ---- 第 968 批：规范 Huffman 码表构建 ----

// ---- 第 969 批：长度前缀二进制记录 ----

// ---- 第 970 批：滑动窗口吞吐统计 ----

// ---- 第 971 批：ANSI 转义序列剥离 ----

// ---- 第 972 批：分层配置有序合并 ----

// ---- 第 973 批：定长块空闲链表分配器 ----

// ---- 第 974 批：Base36 大整数编码 ----

// ---- 第 975 批：host:port 文本解析与格式化 ----

// ---- 第 976 批：指数滑动平均计量器 ----

// ---- 第 977 批：端口范围列表校验与判定 ----

// ---- 第 978 批：头文件保护宏生成与识别 ----

// ---- 第 979 批：UTF-8 安全截断与码点计数 ----

// ---- 第 980 批：电子表格单元格地址解析格式化 ----

// ---- 第 981 批：最长连续游程统计 ----

// ---- 第 982 批：单调栈下一个更大/更小元素 ----

// ---- 第 983 批：POSIX shell 参数引用 ----

// ---- 第 984 批：KMP 前缀函数与匹配 ----

// ---- 第 985 批：Z 函数与线性搜索 ----

// ---- 第 986 批：文件名净化与保留名规避 ----

// ---- 第 987 批：点分版本解析与比较 ----

// ---- 第 988 批：定宽字段解析与格式化 ----

// ---- 第 989 批：空白折叠与词数统计 ----

// ---- 第 990 批：C/C++ 关键字识别 ----

// ---- 第 991 批：媒体类型与参数解析 ----

// ---- 第 992 批：位反转与字节序列位反转 ----

// ---- 第 993 批：HTML 标签剥离 ----

// ---- 第 994 批：字符集名称规范化 ----

// ---- 第 995 批：HTTP Basic 认证头编解码 ----

// ---- 第 996 批：切片说明解析与归一化 ----

// ---- 第 997 批：URL 路径合并与点段消除 ----

// 合并后的模块汇总头
#include "Algorithms/Algorithms.h"

// 合并后的模块汇总头
#include "CodeDom/CodeDom.h"

// 合并后的模块汇总头
#include "Configuration/Configuration.h"

// 合并后的模块汇总头
#include "Cryptography/Cryptography.h"

// 合并后的模块汇总头
#include "Dynamic/Dynamic.h"

// 合并后的模块汇总头
#include "Net/Net.h"

// ---- 第 998 批：英文序数词格式化 ----
#include "Text/OrdinalFormat.h"

// ---- 第 999 批：十六进制颜色解析格式化 ----
#include "Text/HexColor.h"

// ---- 第 1000 批：成对引号括号剥离 ----
#include "Text/TrimQuotes.h"

// ---- 第 1001 批：句首大写转换 ----
#include "Text/SentenceCase.h"

// ---- 第 1002 批：词频统计与 Top-K ----
#include "Text/WordFrequency.h"

// ---- 第 1003 批：最大连续子数组乘积 ----
#include "Algorithms/MaxProductSubarray.h"

// ---- 第 1004 批：三数之和小干阈值计数 ----
#include "Algorithms/ThreeSumCount.h"

// ---- 第 1005 批：差分数组区间加 ----
#include "Algorithms/DifferenceArray.h"

// ---- 第 1006 批：子集和位图 DP ----
#include "Algorithms/SubsetSumBits.h"

// ---- 第 1007 批：模乘与模幂 ----
#include "Algorithms/ModularExponent.h"

// ---- 第 1008 批：HTTP 方法表 ----
#include "Net/HttpMethodTable.h"

// ---- 第 1009 批：主机名通配匹配 ----
#include "Net/HostnameMatch.h"

// ---- 第 1010 批：查询串构造器 ----
#include "Net/QueryStringBuilder.h"

// ---- 第 1011 批：ETag 解析格式化与比较 ----
#include "Net/HttpETag.h"

// ---- 第 1012 批：Accept-Language 协商 ----
#include "Net/HttpLanguage.h"

// ---- 第 1013 批：Base62 大整数编码 ----
#include "Serialization/Base62.h"

// ---- 第 1014 批：JSON 字符串反转义 ----
#include "Serialization/JsonUnescape.h"

// ---- 第 1015 批：Base64 折行编解码 ----
#include "Serialization/Base64LineWrap.h"

// ---- 第 1016 批：位标志名称编解码 ----
#include "Serialization/BitFlagText.h"

// ---- 第 1017 批：百分位与中位数统计 ----
#include "Data/RankStats.h"

// ---- 第 1018 批：文本脱敏掩码 ----
#include "Data/MaskText.h"

// ---- 第 1019 批：分页窗口计算 ----
#include "Data/RowWindow.h"

// ---- 第 1020 批：整数列统计摘要 ----
#include "Data/ColumnStats.h"

// ---- 第 1021 批：定容整数索引池 ----
#include "Collections/FreeIndexPool.h"

// ---- 第 1022 批：环形滑动均值 ----
#include "Collections/RingAverage.h"

// ---- 第 1023 批：有序整数集合 ----
#include "Collections/SmallOrderedSet.h"

// ---- 第 1024 批：平方根分块区间和 ----
#include "Collections/BlockRangeSum.h"

// ---- 第 1025 批：分块行累加器 ----
#include "IO/LineAccumulator.h"

// ---- 第 1026 批：路径公共根提取 ----
#include "IO/PathCommonRoot.h"

// ---- 第 1027 批：行尾风格检测 ----
#include "IO/LineEndingStyle.h"

// ---- 第 1028 批：时长可读格式化 ----
#include "Runtime/TimeSpanText.h"

// ---- 第 1029 批：指数退避延迟 ----
#include "Runtime/Backoff.h"

// ---- 第 1030 批：日志级别解析与判断 ----
#include "Diagnostics/LogSeverity.h"

// ---- 第 1031 批：状态计数汇总 ----
#include "Diagnostics/StatusSummary.h"

// ---- 第 1032 批：Crockford Base32 ----
#include "Cryptography/Base32Crockford.h"

// ---- 第 1033 批：SDBM 哈希 ----
#include "Cryptography/SdbmHash.h"

// ---- 第 1034 批：文档注释折行 ----
#include "CodeDom/DocCommentWrap.h"

// ---- 第 1035 批：字符串字面量转义 ----
#include "CodeDom/StringLiteral.h"

// ---- 第 1036 批：调试断点行集合 ----
#include "Scripting/BreakpointSet.h"

// ---- 第 1037 批：键值行解析与格式化 ----
#include "Formats/KvLine.h"

// ---- 第 1038 批：标题大小写转换 ----
#include "Text/TitleCase.h"

// ---- 第 1039 批：首字母缩写提取 ----
#include "Text/AcronymFormat.h"

// ---- 第 1040 批：词序反转 ----
#include "Text/ReverseWords.h"

// ---- 第 1041 批：括号配对检查 ----
#include "Text/BracketBalance.h"

// ---- 第 1042 批：ROT13 变换 ----
#include "Text/CaesarRot13.h"

// ---- 第 1043 批：唯一奇数次元素 ----
#include "Algorithms/SingleNumber.h"

// ---- 第 1044 批：缺失整数查找 ----
#include "Algorithms/AbsentValue.h"

// ---- 第 1045 批：重复值检测 ----
#include "Algorithms/DuplicateDetect.h"

// ---- 第 1046 批：单次交易最大利润 ----
#include "Algorithms/StockProfit.h"

// ---- 第 1047 批：局部峰值定位 ----
#include "Algorithms/PeakElement.h"

// ---- 第 1048 批：URL 主机提取 ----
#include "Net/UrlHostExtract.h"

// ---- 第 1049 批：Cache-Control 解析 ----
#include "Net/HttpCacheControl.h"

// ---- 第 1050 批：Bearer 头部工具 ----
#include "Net/HttpBearer.h"

// ---- 第 1051 批：X-Forwarded-For 提取 ----
#include "Net/HttpForwardedFor.h"

// ---- 第 1052 批：主机名标签校验 ----
#include "Net/HostLabelValidate.h"

// ---- 第 1053 批：Int32 数组小端编解码 ----
#include "Serialization/IntArrayCodec.h"

// ---- 第 1054 批：十六进制整数文本 ----
#include "Serialization/HexInt.h"

// ---- 第 1055 批：UTF-8 码点写入 ----
#include "Serialization/Utf8CodePointWriter.h"

// ---- 第 1056 批：引号字符串列表 ----
#include "Serialization/QuotedStringList.h"

// ---- 第 1057 批：表格转置 ----
#include "Data/TableTranspose.h"

// ---- 第 1058 批：行掩码筛选 ----
#include "Data/MaskRows.h"

// ---- 第 1059 批：数据集切分 ----
#include "Data/DatasetSplit.h"

// ---- 第 1060 批：表格行去重 ----
#include "Data/TableDedup.h"

// ---- 第 1061 批：整数范围压缩 ----
#include "Collections/RangeCompressor.h"

// ---- 第 1062 批：固定范围桶计数 ----
#include "Collections/BucketCounter.h"

// ---- 第 1063 批：定容整数栈 ----
#include "Collections/BoundedStack.h"

// ---- 第 1064 批：整数键值索引 ----
#include "Collections/IntValueIndex.h"

// ---- 第 1065 批：路径分段 ----
#include "IO/PathSegments.h"

// ---- 第 1066 批：小写扩展名提取 ----
#include "IO/FileExtensionLower.h"

// ---- 第 1067 批：行前缀添加 ----
#include "IO/LinePrefix.h"

// ---- 第 1068 批：字节序名称工具 ----
#include "Runtime/ByteOrderText.h"

// ---- 第 1069 批：哈希种子组合 ----
#include "Runtime/StringHashCombine.h"

// ---- 第 1070 批：计数快照增量 ----
#include "Diagnostics/CounterSnapshot.h"

// ---- 第 1071 批：标签过滤 ----
#include "Diagnostics/TagFilter.h"

// ---- 第 1072 批：DJB2 哈希 ----
#include "Cryptography/Djb2Hash.h"

// ---- 第 1073 批：Jenkins one-at-a-time 哈希 ----
#include "Cryptography/JenkinsOneAtATime.h"

// ---- 第 1074 批：#line 指令格式化 ----
#include "CodeDom/LineNumberDirective.h"

// ---- 第 1075 批：文件头注释格式化 ----
#include "CodeDom/CommentHeaderFormat.h"

// ---- 第 1076 批：执行步数预算 ----
#include "Scripting/ExecutionBudget.h"

// ---- 第 1077 批：CSV 分隔符检测 ----
#include "Formats/CsvDelimiterDetect.h"

// ---- 第 1078 批：ASCII 大小写折叠 ----
#include "Text/AsciiCaseFold.h"

// ---- 第 1079 批：多行文本块缩进 ----
#include "Text/IndentBlock.h"

// ---- 第 1080 批：字节偏移到行列定位 ----
#include "Text/LineColumnMap.h"

// ---- 第 1081 批：ASCII 标点剔除 ----
#include "Text/PunctuationStrip.h"

// ---- 第 1082 批：游程长度编码 ----
#include "Text/RunLengthEncode.h"

// ---- 第 1083 批：引号感知首次分割 ----
#include "Text/QuoteAwareSplit.h"

// ---- 第 1084 批：下划线命名转驼峰命名 ----
#include "Text/SnakeToCamel.h"

// ---- 第 1085 批：子序列匹配 ----
#include "Text/SubsequenceMatch.h"

// ---- 第 1086 批：区间右旋 ----
#include "Algorithms/RotateRight.h"

// ---- 第 1087 批：有序区间归并 ----
#include "Algorithms/MergeSorted.h"

// ---- 第 1088 批：第 K 小元素 ----
#include "Algorithms/KthSmallest.h"

// ---- 第 1089 批：最长连续等值段 ----
#include "Algorithms/LongestRun.h"

// ---- 第 1090 批：等势组合位掩码递增 ----
#include "Algorithms/CombinationNext.h"

// ---- 第 1091 批：前缀异或 ----
#include "Algorithms/PrefixXor.h"

// ---- 第 1092 批：回文子串计数 ----
#include "Algorithms/PalindromeCount.h"

// ---- 第 1093 批：位图空闲槽分配 ----
#include "Collections/FreeSlotBitset.h"

// ---- 第 1094 批：轮询游标 ----
#include "Collections/RoundRobinSelector.h"

// ---- 第 1095 批：滑动窗口最小值 ----
#include "Collections/SlidingWindowMin.h"

// ---- 第 1096 批：相邻区间归并 ----
#include "Collections/MergeAdjacentRanges.h"

// ---- 第 1097 批：优先级桶计数队列 ----
#include "Collections/PriorityBucketQueue.h"

// ---- 第 1098 批：二维下标扁平化 ----
#include "Collections/FlattenIndex.h"

// ---- 第 1099 批：Content-Type 头解析 ----
#include "Net/ContentTypeParse.h"

// ---- 第 1100 批：URL 默认端口归一化 ----
#include "Net/UrlPortNormalize.h"

// ---- 第 1101 批：IPv4 CIDR 匹配 ----
#include "Net/Ipv4CidrMatch.h"

// ---- 第 1102 批：HTTP 请求行解析 ----
#include "Net/HttpRequestLine.h"

// ---- 第 1103 批：Cookie 首对解析 ----
#include "Net/CookieParse.h"

// ---- 第 1104 批：HTTP 状态码类别 ----
#include "Net/HttpStatusClass.h"

// ---- 第 1105 批：ZigZag 有符号变长编码映射 ----
#include "Serialization/ZigZagCodec.h"

// ---- 第 1106 批：单行十六进制转储 ----
#include "Serialization/HexDumpLine.h"

// ---- 第 1107 批：单字节长度 TLV 编解码 ----
#include "Serialization/TlvEncode.h"

// ---- 第 1108 批：CSV 字段转义 ----
#include "Serialization/CsvFieldEscape.h"

// ---- 第 1109 批：无符号 LEB128 解码 ----
#include "Serialization/VarintDecode.h"

// ---- 第 1110 批：定界行指定列提取 ----
#include "Data/ColumnFilter.h"

// ---- 第 1111 批：等宽直方图分桶 ----
#include "Data/HistogramBins.h"

// ---- 第 1112 批：众数统计 ----
#include "Data/MostFrequent.h"

// ---- 第 1113 批：行掩码筛选 ----
#include "Data/RowMaskApply.h"

// ---- 第 1114 批：表格最大列数检测 ----
#include "Data/TableColumnCount.h"

// ---- 第 1115 批：路径层级深度 ----
#include "IO/PathDepth.h"

// ---- 第 1116 批：父路径提取 ----
#include "IO/ParentSegment.h"

// ---- 第 1117 批：换行风格归一化 ----
#include "IO/LineEndingNormalize.h"

// ---- 第 1118 批：文件名主干提取 ----
#include "IO/FileNameStem.h"

// ---- 第 1119 批：字节对齐向上取整 ----
#include "IO/ByteSizeAlign.h"

// ---- 第 1120 批：令牌桶限流 ----
#include "Runtime/TokenBucket.h"

// ---- 第 1121 批：单调序列 ID ----
#include "Runtime/SequenceId.h"

// ---- 第 1122 批：指数退避延时 ----
#include "Runtime/BackoffDelay.h"

// ---- 第 1123 批：十六进制时间戳格式化 ----
#include "Runtime/HexTimestamp.h"

// ---- 第 1124 批：周期日志采样 ----
#include "Diagnostics/LogSampler.h"

// ---- 第 1125 批：无符号样本概要统计 ----
#include "Diagnostics/MetricSummary.h"

// ---- 第 1126 批：链路追踪 ID 格式化 ----
#include "Diagnostics/TraceIdFormat.h"

// ---- 第 1127 批：日志级别阈值判定 ----
#include "Diagnostics/SeverityThreshold.h"

// ---- 第 1128 批：FNV-1a 32 位哈希 ----
#include "Cryptography/Fnv1a32.h"

// ---- 第 1129 批：CRC-8/SMBus 校验 ----
#include "Cryptography/Crc8.h"

// ---- 第 1130 批：32 位字异或折叠校验 ----
#include "Cryptography/XorFold32.h"

// ---- 第 1131 批：循环密钥异或掩码 ----
#include "Cryptography/XorMaskApply.h"

// ---- 第 1132 批：using 指令排序 ----
#include "CodeDom/UsingDirectiveSort.h"

// ---- 第 1133 批：命名空间大括号深度 ----
#include "CodeDom/NamespaceDepth.h"

// ---- 第 1134 批：C# 逐字字符串转义 ----
#include "CodeDom/VerbatimStringEscape.h"

// ---- 第 1135 批：INI 节头解析 ----
#include "Formats/IniSectionParse.h"

// ---- 第 1136 批：键值对行解析 ----
#include "Formats/KeyEqualsValue.h"

// ---- 第 1137 批：脚本常量池去重注册 ----
#include "Scripting/ScriptConstantPool.h"

// ---- 第 1138 批：ASCII 单词计数 ----
#include "Text/AsciiWordCount.h"

// ---- 第 1139 批：连续空白折叠 ----
#include "Text/CollapseWhitespace.h"

// ---- 第 1140 批：行顺序反转 ----
#include "Text/LineReverse.h"

// ---- 第 1141 批：中间省略截断 ----
#include "Text/EllipsisMiddle.h"

// ---- 第 1142 批：kebab-case 命名转换 ----
#include "Text/KebabCase.h"

// ---- 第 1143 批：ASCII 大小写互换 ----
#include "Text/SwapCase.h"

// ---- 第 1144 批：忽略大小写子串包含 ----
#include "Text/ContainsIgnoreCase.h"

// ---- 第 1145 批：有序数组插入位置 ----
#include "Algorithms/SortedInsertPosition.h"

// ---- 第 1146 批：最大子数组和 ----
#include "Algorithms/MaxSubarraySum.h"

// ---- 第 1147 批：一次遍历极值 ----
#include "Algorithms/MinMaxPair.h"

// ---- 第 1148 批：定长滑动窗口均值 ----
#include "Algorithms/MovingAverage.h"

// ---- 第 1149 批：有序数组原地去重 ----
#include "Algorithms/UniqueInPlace.h"

// ---- 第 1150 批：下一个字典序排列 ----
#include "Algorithms/NextPermutation.h"

// ---- 第 1151 批：位图置位计数 ----
#include "Collections/BitsetCount.h"

// ---- 第 1152 批：字节数组循环移位 ----
#include "Collections/RingShiftBytes.h"

// ---- 第 1153 批：定长窗口区间划分 ----
#include "Collections/WindowRanges.h"

// ---- 第 1154 批：连续递增分组计数 ----
#include "Collections/ConsecutiveGroups.h"

// ---- 第 1155 批：偶奇稳定分区 ----
#include "Collections/PartitionIndex.h"

// ---- 第 1156 批：字节频次直方图 ----
#include "Collections/ByteHistogram.h"

// ---- 第 1157 批：查询串键存在检测 ----
#include "Net/UrlQueryHasKey.h"

// ---- 第 1158 批：HTTP 版本解析 ----
#include "Net/HttpVersionParse.h"

// ---- 第 1159 批：IPv6 方括号剥离 ----
#include "Net/Ipv6BracketStrip.h"

// ---- 第 1160 批：主机端口拆分 ----
#include "Net/HostPortSplit.h"

// ---- 第 1161 批：CSV 单行引号感知分割 ----
#include "Serialization/CsvLineSplit.h"

// ---- 第 1162 批：16 位大端字节读写 ----
#include "Serialization/UInt16BigEndian.h"

// ---- 第 1163 批：布尔文本解析 ----
#include "Serialization/BoolTextParse.h"

// ---- 第 1164 批：16 位长度前缀字符串编解码 ----
#include "Serialization/LengthPrefixedString.h"

// ---- 第 1165 批：矩阵行和 ----
#include "Data/RowSum.h"

// ---- 第 1166 批：矩阵列均值 ----
#include "Data/ColumnMean.h"

// ---- 第 1167 批：确定性 Fisher-Yates 洗牌 ----
#include "Data/DeterministicShuffle.h"

// ---- 第 1168 批：路径扩展名提取 ----
#include "IO/PathExtension.h"

// ---- 第 1169 批：去除末尾路径分隔符 ----
#include "IO/StripTrailingSlash.h"

// ---- 第 1170 批：扩展名大小写不敏感匹配 ----
#include "IO/FileExtIs.h"

// ---- 第 1171 批：绝对路径判定 ----
#include "IO/PathIsAbsoluteLite.h"

// ---- 第 1172 批：点分版本号比较 ----
#include "Runtime/VersionCompareLite.h"

// ---- 第 1173 批：毫秒时长文本格式化 ----
#include "Runtime/FormatMillis.h"

// ---- 第 1174 批：闰年与月份天数 ----
#include "Runtime/LeapYearCheck.h"

// ---- 第 1175 批：日志级别名称 ----
#include "Diagnostics/LogLevelName.h"

// ---- 第 1176 批：有序样本百分位排名 ----
#include "Diagnostics/PercentileRank.h"

// ---- 第 1177 批：计数速率换算 ----
#include "Diagnostics/RateFromCounts.h"

// ---- 第 1178 批：Luhn 校验位验证 ----
#include "Cryptography/LuhnCheck.h"

// ---- 第 1179 批：十六进制半字节解码 ----
#include "Cryptography/HexNibbleDecode.h"

// ---- 第 1180 批：32 位雪崩混合函数 ----
#include "Cryptography/Mix32.h"

// ---- 第 1181 批：CRC-16/CCITT-FALSE 校验 ----
#include "Cryptography/Crc16.h"

// ---- 第 1182 批：源码花括号平衡校验 ----
#include "CodeDom/BraceBalanceCheck.h"

// ---- 第 1183 批：C 标识符合法性校验 ----
#include "CodeDom/IdentifierValidate.h"

// ---- 第 1184 批：.env 键值行解析 ----
#include "Formats/EnvLineParse.h"

// ---- 第 1185 批：hosts 映射行解析 ----
#include "Formats/HostsLineParse.h"

// ---- 第 1186 批：寄存器名格式化与解析 ----
#include "Scripting/RegisterNameFormat.h"

// ---- 第 1187 批：整数字面量解析 ----
#include "Scripting/IntLiteralParse.h"

// ---- 第 1202 批：前后缀剥离 ----
#include "Text/StripAffix.h"

// ---- 第 1203 批：交替大小写转换 ----
#include "Text/AlternatingCase.h"

// ---- 第 1204 批：左侧填充到指定宽度 ----
#include "Text/PadLeft.h"

// ---- 第 1205 批：指定字符出现次数统计 ----
#include "Text/CountChar.h"

// ---- 第 1206 批：反斜杠双写转义 ----
#include "Text/EscapeBackslash.h"

// ---- 第 1207 批：最大公约数与最小公倍数 ----
#include "Algorithms/GcdLcm.h"

// ---- 第 1208 批：整数幂与溢出检测 ----
#include "Algorithms/IntPower.h"

// ---- 第 1209 批：前缀和构建与区间求和 ----
#include "Algorithms/RangeSum.h"

// ---- 第 1210 批：试除法素性判定 ----
#include "Algorithms/IsPrime.h"

// ---- 第 1211 批：位图区间置位/清零/计数 ----
#include "Collections/BitsetRangeOps.h"

// ---- 第 1212 批：环形下标推进 ----
#include "Collections/RingIndex.h"

// ---- 第 1213 批：二叉堆下沉与建堆 ----
#include "Collections/BinaryHeapOps.h"

// ---- 第 1214 批：HTTP 头字段拆分 ----
#include "Net/HttpFieldSplit.h"

// ---- 第 1215 批：URL 百分号解码 ----
#include "Net/UrlPercentDecode.h"

// ---- 第 1216 批：32 位大端读写 ----
#include "Serialization/UInt32BigEndian.h"

// ---- 第 1217 批：十六进制文本解码为字节 ----
#include "Serialization/HexDecodeBytes.h"

// ---- 第 1218 批：矩阵行均值 ----
#include "Data/RowMean.h"

// ---- 第 1219 批：矩阵列极值 ----
#include "Data/ColumnMinMax.h"

// ---- 第 1220 批：路径分隔符归一化 ----
#include "IO/PathNormalizeSlashes.h"

// ---- 第 1221 批：路径末段文件名提取 ----
#include "IO/FileNameOnly.h"

// ---- 第 1222 批：时长文本解析为毫秒 ----
#include "Runtime/DurationParseLite.h"

// ---- 第 1223 批：字节序翻转工具 ----
#include "Runtime/ByteSwapLite.h"

// ---- 第 1224 批：日志级别名称解析 ----
#include "Diagnostics/LogLevelParse.h"

// ---- 第 1225 批：计数器样本增量计算 ----
#include "Diagnostics/MetricDelta.h"

// ---- 第 1226 批：整数位循环旋转 ----
#include "Cryptography/RotateBits.h"

// ---- 第 1227 批：奇偶校验位计算 ----
#include "Cryptography/ParityCheck.h"

// ---- 第 1228 批：剥离行尾注释 ----
#include "CodeDom/StripLineComment.h"

// ---- 第 1229 批：驼峰转 snake_case ----
#include "CodeDom/CamelToSnake.h"

// ---- 第 1230 批：CSV 记录数统计 ----
#include "Formats/CsvRecordCount.h"

// ---- 第 1231 批：SemVer 版本号递增 ----
#include "Formats/SemverBump.h"

// ---- 第 1232 批：整数平方根 ----
#include "Algorithms/IsqrtLite.h"

// ---- 第 1233 批：查表法位计数 ----
#include "Algorithms/PopCountTable.h"

// ---- 第 1234 批：前导零与尾随零计数 ----
#include "Algorithms/ClzCtzFast.h"

// ---- 第 1235 批：整数二进制对数 ----
#include "Algorithms/Log2FloorFast.h"

// ---- 第 1236 批：批量整除取余 ----
#include "Algorithms/DivModBatch.h"

// ---- 第 1237 批：小范围整数众数统计 ----
#include "Algorithms/ModeCountFast.h"

// ---- 第 1238 批：分块矩阵转置 ----
#include "Algorithms/MatrixTransposeBlocked.h"

// ---- 第 1239 批：快速倍增斐波那契 ----
#include "Algorithms/FibonacciFast.h"

// ---- 第 1240 批：迭代扩展欧几里得求模逆 ----
#include "Algorithms/ModInverseFast.h"

// ---- 第 1241 批：6k±1 轮式素数筛 ----
#include "Algorithms/SieveWheelFast.h"

// ---- 第 1242 批：查表法 ASCII 小写转换 ----
#include "Text/AsciiLowerTable.h"

// ---- 第 1243 批：空白掩码扫描 ----
#include "Text/WhitespaceMaskScan.h"

// ---- 第 1244 批：查表法十六进制编码 ----
#include "Text/HexEncodeTable.h"

// ---- 第 1245 批：两位十进制查表格式化 ----
#include "Text/DecimalPairTable.h"

// ---- 第 1246 批：就地折叠连续空白 ----
#include "Text/SpaceCollapseScan.h"

// ---- 第 1247 批：零拷贝分隔符切分 ----
#include "Text/DelimiterScan.h"

// ---- 第 1248 批：换行风格与行数统计 ----
#include "Text/NewlineCountScan.h"

// ---- 第 1249 批：小尺寸复制分派 ----
#include "Buffers/CopySmallFast.h"

// ---- 第 1250 批：周期模式填充 ----
#include "Buffers/FillPatternFast.h"

// ---- 第 1251 批：字节比较 ----
#include "Buffers/CompareBytesFast.h"

// ---- 第 1252 批：多区间批量清零 ----
#include "Buffers/ZeroRegionsFast.h"

// ---- 第 1253 批：字级批量位计数 ----
#include "Collections/BitCountWordsFast.h"

// ---- 第 1254 批：字跳过式置位查找 ----
#include "Collections/NextSetBitFast.h"

// ---- 第 1255 批：堆的挖洞式调整 ----
#include "Collections/SiftHoleFast.h"

// ---- 第 1256 批：二分查找边界 ----
#include "Collections/BinarySearchBounds.h"

// ---- 第 1257 批：二分定位插入排序 ----
#include "Collections/InsertionSortLite.h"

// ---- 第 1258 批：小容量线性探测映射 ----
#include "Collections/SmallMapLinear.h"

// ---- 第 1259 批：字宽 XOR 缓冲 ----
#include "Cryptography/XorBytesFast.h"

// ---- 第 1260 批：CRC-32 拼接 ----
#include "Cryptography/Crc32Combine.h"

// ---- 第 1261 批：常量时间比较 ----
#include "Cryptography/CtCompareBytes.h"

// ---- 第 1262 批：常见 HTTP 头名识别 ----
#include "Net/HeaderNameLookup.h"

// ---- 第 1263 批：HTTP 方法分类 ----
#include "Net/HttpMethodClassify.h"

// ---- 第 1264 批：URL 方案与主机扫描 ----
#include "Net/UrlSchemeScan.h"

// ---- 第 1265 批：UTF-8 序列长度判定 ----
#include "Serialization/Utf8SequenceLength.h"

// ---- 第 1266 批：varint 编码长度查表 ----
#include "Serialization/VarintSizeTable.h"

// ---- 第 1267 批：路径段扫描 ----
#include "IO/PathSegmentScan.h"

// ---- 第 1268 批：扩展名分类 ----
#include "IO/ExtensionLookup.h"

// ---- 第 1269 批：补偿求和 ----
#include "Mathematics/KahanSum.h"

// ---- 第 1270 批：4 路展开点积 ----
#include "Mathematics/DotProductFast.h"

// ---- 第 1271 批：行主序矩阵乘向量 ----
#include "Mathematics/MatVecRowFast.h"

// ---- 第 1272 批：快速平方根 ----
#include "Mathematics/SqrtApproxFast.h"

// ---- 第 1273 批：正弦/余弦查表 ----
#include "Mathematics/SinCosTableLookup.h"

// ---- 第 1274 批：指数近似 ----
#include "Mathematics/ExpApproxFast.h"

// ---- 第 1275 批：直方图分桶 ----
#include "Diagnostics/HistogramBucketIndex.h"

// ---- 第 1276 批：指数加权移动平均 ----
#include "Diagnostics/EwmaFast.h"

// ---- 第 1277 批：时钟节拍换算 ----
#include "Runtime/ClockTickConvert.h"

// ---- 第 1278 批：字节序探测 ----
#include "Runtime/ByteOrderDetect.h"

// ---- 第 1279 批：批量 varint 编解码 ----
#include "Compression/VarintBulkEncode.h"

// ---- 第 1280 批：模前缀积 ----
#include "Algorithms/PrefixProductMod.h"

// ---- 第 1281 批：数组旋转 ----
#include "Algorithms/RotateArrayFast.h"

// ---- 第 1282 批：GenBank 平文件 ----
#include "Formats/GenBankFlat.h"

// ---- 第 1283 批：UniProt 平文件 ----
#include "Formats/SwissProtFlat.h"

// ---- 第 1284 批：Atom 1.0 订阅源 ----
#include "Formats/AtomFeed.h"

// ---- 第 1285 批：RSS 2.0 订阅源 ----
#include "Formats/Rss20Feed.h"

// ---- 第 1286 批：EPUB 包文档 ----
#include "Formats/EpubOpf.h"

// ---- 第 1287 批：SVG path 解析 ----
#include "Formats/SvgPathData.h"

// ---- 第 1288 批：DXF ASCII 实体 ----
#include "Formats/DxfLite.h"

// ---- 第 1289 批：G-code 行解析 ----
#include "Formats/Gcode.h"

// ---- 第 1290 批：protobuf 文本格式 ----
#include "Formats/ProtoTextFormat.h"

// ---- 第 1291 批：RPM 头部 ----
#include "Formats/RpmHeader.h"

// ---- 第 1292 批：Windows 快捷方式 ----
#include "Formats/LnkShortcut.h"

// ---- 第 1293 批：AMQP 帧 ----
#include "Formats/AmqpFrame.h"

// ---- 第 1294 批：DICOM 数据元素 ----
#include "Formats/DicomTag.h"

// ---- 第 1295 批：JAR 清单 ----
#include "Formats/ManifestJar.h"

// ---- 第 1296 批：CMakeLists 命令 ----
#include "Formats/CmakeLists.h"

// ---- 第 1297 批：pkg-config 文件 ----
#include "Formats/PkgConfigFile.h"

// ---- 第 1298 批：HCL 属性与块头 ----
#include "Formats/HclLite.h"

// ---- 第 1299 批：Dockerfile 指令 ----
#include "Formats/DockerfileInstr.h"

// ---- 第 1300 批：.gitattributes 规则 ----
#include "Formats/GitAttributes.h"

// ---- 第 1301 批：known_hosts 行 ----
#include "Formats/KnownHosts.h"

// ---- 第 1302 批：package.json ----
#include "Formats/NpmPackageJson.h"

// ---- 第 1303 批：Maven POM ----
#include "Formats/MavenPom.h"

// ---- 第 1304 批：解决方案文件 ----
#include "Formats/SlnProject.h"

// ---- 第 1305 批：MSBuild 工程 ----
#include "Formats/VcxprojFile.h"

// ---- 第 1306 批：Ogg Opus 头 ----
#include "Formats/OggOpus.h"

// ---- 第 1307 批：MP4 box 遍历 ----
#include "Formats/Mp4BoxTree.h"

// ---- 第 1308 批：ADTS AAC 帧头 ----
#include "Formats/AdtsAac.h"

// ---- 第 1309 批：WebP 容器 ----
#include "Formats/WebpImage.h"

// ---- 第 1310 批：JPEG XL 码流头 ----
#include "Formats/JxlCodestream.h"

// ---- 第 1311 批：AVIF 容器 ----
#include "Formats/AvifContainer.h"

// ---- 第 1312 批：Zstandard 帧头 ----
#include "Formats/ZstdFrame.h"

// ---- 第 1313 批：XZ 流头 ----
#include "Formats/XzStream.h"

// ---- 第 1314 批：bzip2 流头 ----
#include "Formats/Bzip2Header.h"

// ---- 第 1315 批：LZMA 独立格式 ----
#include "Formats/LzmaAlone.h"

// ---- 第 1316 批：7z 头部 ----
#include "Formats/SevenZipHeader.h"

// ---- 第 1317 批：RAR 签名 ----
#include "Formats/RarHeader.h"

// ---- 第 1318 批：CAB 头 ----
#include "Formats/CabHeader.h"

// ---- 第 1319 批：ISO 9660 卷描述符 ----
#include "Formats/Iso9660.h"

// ---- 第 1320 批：SquashFS 超级块 ----
#include "Formats/SquashFsSuper.h"

// ---- 第 1321 批：ext 超级块 ----
#include "Formats/Ext4Superblock.h"

// ---- 第 1322 批：NTFS 引导扇区 ----
#include "Formats/NtfsBootSector.h"

// ---- 第 1323 批：FAT 引导扇区 ----
#include "Formats/FatBootSector.h"

// ---- 第 1324 批：GPT 头 ----
#include "Formats/GptHeader.h"

// ---- 第 1325 批：MBR 分区表 ----
#include "Formats/MbrPartition.h"

// ---- 第 1326 批：tar PAX 扩展头 ----
#include "Formats/TarPax.h"

// ---- 第 1327 批：ZIP64 记录 ----
#include "Formats/Zip64.h"

// ---- 第 1328 批：PDF 交叉引用表 ----
#include "Formats/PdfXref.h"

// ---- 第 1329 批：WebAssembly 模块头 ----
#include "Formats/WasmModuleHeader.h"

// ---- 第 1330 批：JSON Web Key ----
#include "Formats/JsonWebKey.h"

// ---- 第 1331 批：JSONC 注释剥离 ----
#include "Formats/JsoncStrip.h"


// ---- 第 1332 批：整数平方根与余数 ----
#include "Algorithms/SqrtRemFast.h"

// ---- 第 1333 批：尾部连续 1 位 ----
#include "Algorithms/TrailingOnesScan.h"

// ---- 第 1334 批：查表法位反转 ----
#include "Algorithms/BitReverseTable.h"

// ---- 第 1335 批：宽中间量乘除 ----
#include "Algorithms/MulDivWide.h"

// ---- 第 1336 批：饱和算术 ----
#include "Algorithms/SaturatingMath.h"

// ---- 第 1337 批：稀疏表区间最值 ----
#include "Algorithms/RangeMinQueryLite.h"

// ---- 第 1338 批：前缀/后缀极值 ----
#include "Algorithms/PrefixMaxScan.h"

// ---- 第 1339 批：稳定二分区 ----
#include "Algorithms/TwoPassPartition.h"

// ---- 第 1340 批：第 k 小元素 ----
#include "Algorithms/NthElementLite.h"

// ---- 第 1341 批：游程计数 ----
#include "Algorithms/RunLengthCountFast.h"

// ---- 第 1342 批：ASCII 数字解析 ----
#include "Text/AsciiDigitTable.h"

// ---- 第 1343 批：字节频次直方图 ----
#include "Text/CharFrequencyScan.h"

// ---- 第 1344 批：ASCII 单词边界 ----
#include "Text/WordBoundaryScan.h"

// ---- 第 1345 批：行首偏移扫描 ----
#include "Text/LineStartsScan.h"

// ---- 第 1346 批：引号与转义扫描 ----
#include "Text/QuoteScanFast.h"

// ---- 第 1347 批：公共前缀 ----
#include "Text/CommonPrefixScan.h"

// ---- 第 1348 批：公共后缀 ----
#include "Text/SuffixMatchScan.h"

// ---- 第 1349 批：批量字节序交换 ----
#include "Buffers/ByteSwapBlocks.h"

// ---- 第 1350 批：位展开为字节 ----
#include "Buffers/ExpandBitsFast.h"

// ---- 第 1351 批：位打包 ----
#include "Buffers/PackBitsFast.h"

// ---- 第 1352 批：字节块循环移位 ----
#include "Buffers/MemRotateBlocks.h"

// ---- 第 1353 批：位图集合运算 ----
#include "Collections/BitSetUnionFast.h"

// ---- 第 1354 批：位图秩/选择 ----
#include "Collections/RankIndexFast.h"

// ---- 第 1355 批：堆替换根 ----
#include "Collections/HeapPushPopFast.h"

// ---- 第 1356 批：相邻去重 ----
#include "Collections/DedupAdjacentFast.h"

// ---- 第 1357 批：差分数组区间累加 ----
#include "Collections/RangeAccumulateFast.h"

// ---- 第 1358 批：环形缓冲跨度 ----
#include "Collections/CircularShiftLite.h"

// ---- 第 1359 批：FNV-1a 64 位哈希 ----
#include "Cryptography/Fnv1a64Fast.h"

// ---- 第 1360 批：64 位雪崩混合 ----
#include "Cryptography/Mix64.h"

// ---- 第 1361 批：CRC-16/CCITT-FALSE ----
#include "Cryptography/Crc16CcittFast.h"

// ---- 第 1362 批：CRC-8 查表 ----
#include "Cryptography/Crc8TableFast.h"

// ---- 第 1363 批：HTTP 日期解析 ----
#include "Net/HttpDateParseFast.h"

// ---- 第 1364 批：查询串键值定位 ----
#include "Net/QueryKeyScan.h"

// ---- 第 1365 批：Host 头拆分 ----
#include "Net/HostHeaderScan.h"

// ---- 第 1366 批：状态行拆分 ----
#include "Net/StatusLineSplit.h"

// ---- 第 1367 批：zigzag varint ----
#include "Serialization/VarintZigZagFast.h"

// ---- 第 1368 批：十六进制解析 ----
#include "Serialization/HexParseFast.h"

// ---- 第 1369 批：UTF-8 编解码 ----
#include "Serialization/Utf8EncodeTable.h"

// ---- 第 1370 批：Base64 字符判定 ----
#include "Serialization/Base64DecodeTable.h"

// ---- 第 1371 批：路径比较 ----
#include "IO/PathCompareFast.h"

// ---- 第 1372 批：文件名哈希 ----
#include "IO/FileNameHashFast.h"

// ---- 第 1373 批：Horner 多项式 ----
#include "Mathematics/PolyEvalFast.h"

// ---- 第 1374 批：矩阵行/列极值 ----
#include "Mathematics/MatrixRowMaxFast.h"

// ---- 第 1375 批：向量归一化 ----
#include "Mathematics/NormalizeVectorFast.h"

// ---- 第 1376 批：批量夹紧 ----
#include "Mathematics/ClampArrayFast.h"

// ---- 第 1377 批：等间隔抽样 ----
#include "Diagnostics/SampleDownFast.h"

// ---- 第 1378 批：有序样本分位 ----
#include "Diagnostics/PercentileFromSorted.h"

// ---- 第 1379 批：整数 ID 哈希 ----
#include "Runtime/IdHashFast.h"

// ---- 第 1380 批：差值 zigzag 批量 ----
#include "Compression/DeltaZigZagBulk.h"

// ---- 第 1381 批：滑动窗口最大值 ----
#include "Algorithms/SlidingMaxDeque.h"


// ---- 第 1382 批：JSON Feed ----
#include "Formats/JsonFeed.h"

// ---- 第 1383 批：DASH MPD ----
#include "Formats/DashManifest.h"

// ---- 第 1384 批：go.mod ----
#include "Formats/GoModFile.h"

// ---- 第 1385 批：Gradle 依赖 ----
#include "Formats/GradleDependencies.h"

// ---- 第 1386 批：Bazel BUILD ----
#include "Formats/BazelBuildFile.h"

// ---- 第 1387 批：ninja 构建 ----
#include "Formats/NinjaBuildFile.h"

// ---- 第 1388 批：meson.build ----
#include "Formats/MesonBuildFile.h"

// ---- 第 1389 批：.htaccess ----
#include "Formats/HtaccessRules.h"

// ---- 第 1390 批：security.txt ----
#include "Formats/SecurityTxt.h"

// ---- 第 1391 批：SPF 记录 ----
#include "Formats/SpfRecord.h"

// ---- 第 1392 批：DMARC 记录 ----
#include "Formats/DmarcRecord.h"

// ---- 第 1393 批：tel URI ----
#include "Formats/TelUri.h"

// ---- 第 1394 批：geo URI ----
#include "Formats/GeoUri.h"

// ---- 第 1395 批：magnet 链接 ----
#include "Formats/MagnetLink.h"

// ---- 第 1396 批：data URI ----
#include "Formats/DataUri.h"

// ---- 第 1397 批：JWT 声明 ----
#include "Formats/JwtClaims.h"

// ---- 第 1398 批：front matter ----
#include "Formats/YamlFrontMatter.h"

// ---- 第 1399 批：LaTeX 命令 ----
#include "Formats/LatexCommand.h"

// ---- 第 1400 批：SQL 迁移文件名 ----
#include "Formats/SqlMigrationName.h"

// ---- 第 1401 批：Keep a Changelog ----
#include "Formats/KeepChangelog.h"

// ---- 第 1402 批：约定式提交 ----
#include "Formats/ConventionalCommit.h"

// ---- 第 1403 批：cron 表达式 ----
#include "Formats/CronNextRun.h"

// ---- 第 1404 批：ISO 8601 持续期 ----
#include "Formats/Iso8601Period.h"

// ---- 第 1405 批：RFC 3339 时间 ----
#include "Formats/Rfc3339Time.h"

// ---- 第 1406 批：SMPTE 时间码 ----
#include "Formats/SmpteTimecode.h"

// ---- 第 1407 批：MIDI 速度事件 ----
#include "Formats/MidiTempo.h"

// ---- 第 1408 批：SBV 字幕 ----
#include "Formats/SbvSubtitles.h"

// ---- 第 1409 批：APNG 块 ----
#include "Formats/ApngChunks.h"

// ---- 第 1410 批：AV1 OBU ----
#include "Formats/Av1Sequence.h"

// ---- 第 1411 批：VP9 帧头 ----
#include "Formats/Vp9Frame.h"

// ---- 第 1412 批：H.264 NAL ----
#include "Formats/H264Nal.h"

// ---- 第 1413 批：EBML vint ----
#include "Formats/MatroskaVint.h"

// ---- 第 1414 批：IFF 块 ----
#include "Formats/IffChunk.h"

// ---- 第 1415 批：CAF 头 ----
#include "Formats/CafChunk.h"

// ---- 第 1416 批：Ogg Vorbis ----
#include "Formats/OggVorbis.h"

// ---- 第 1417 批：FLAC 帧头 ----
#include "Formats/FlacFrame.h"

// ---- 第 1418 批：OpenSSH 公钥 ----
#include "Formats/SshPublicKey.h"

// ---- 第 1419 批：PGP armor ----
#include "Formats/PgpArmor.h"

// ---- 第 1420 批：OID 表 ----
#include "Formats/OidRegistry.h"

// ---- 第 1421 批：CSV 列类型 ----
#include "Formats/CsvColumnType.h"

// ---- 第 1422 批：Markdown 表格 ----
#include "Formats/MarkdownTable.h"

// ---- 第 1423 批：Markdown 任务列表 ----
#include "Formats/MarkdownTaskList.h"

// ---- 第 1424 批：Markdown 标题树 ----
#include "Formats/MarkdownHeadingTree.h"

// ---- 第 1425 批：Markdown 引用链接 ----
#include "Formats/MarkdownLinkRef.h"

// ---- 第 1426 批：Markdown 围栏代码 ----
#include "Formats/MarkdownCodeFence.h"

// ---- 第 1427 批：Markdown 脚注 ----
#include "Formats/MarkdownFootnote.h"

// ---- 第 1428 批：Markdown 引用块 ----
#include "Formats/MarkdownBlockQuote.h"

// ---- 第 1429 批：Web App Manifest ----
#include "Formats/WebAppManifest.h"

// ---- 第 1430 批：nuspec 清单 ----
#include "Formats/NuspecManifest.h"

// ---- 第 1431 批：CBOR 诊断记法 ----
#include "Formats/CborDiagnostic.h"

// ---- 第 1432 批：四路展开求和 ----
#include "Algorithms/SumUInt64Fast.h"

// ---- 第 1433 批：成对扫描极值 ----
#include "Algorithms/MinMaxPairScan.h"

// ---- 第 1434 批：无分支条件计数 ----
#include "Algorithms/CountLessThanFast.h"

// ---- 第 1435 批：无分支二分下界 ----
#include "Algorithms/LowerBoundBranchless.h"

// ---- 第 1436 批：无分支二分上界 ----
#include "Algorithms/UpperBoundBranchless.h"

// ---- 第 1437 批：三路二分查找 ----
#include "Algorithms/BinarySearchFast.h"

// ---- 第 1438 批：允许重叠块拷贝 ----
#include "Algorithms/CopyOverlapFast.h"

// ---- 第 1439 批：字典序块比较 ----
#include "Algorithms/CompareBlocksFast.h"

// ---- 第 1440 批：定长块混合哈希 ----
#include "Algorithms/HashBlocksFast.h"

// ---- 第 1441 批：按块异或折叠 ----
#include "Algorithms/XorBlocksFast.h"

// ---- 第 1442 批：逐块加减饱和 ----
#include "Algorithms/AddBlocksFast.h"

// ---- 第 1443 批：乘加与缩放 ----
#include "Algorithms/MulAddBlocksFast.h"

// ---- 第 1444 批：平方和与内积 ----
#include "Algorithms/SumSquaresFast.h"

// ---- 第 1445 批：一趟扫描方差 ----
#include "Algorithms/VarianceOnePassFast.h"

// ---- 第 1446 批：互相关与最佳滞后 ----
#include "Algorithms/CrossCorrelationFast.h"

// ---- 第 1447 批：滑动窗口和 ----
#include "Algorithms/MovingSumFast.h"

// ---- 第 1448 批：整数滑动平均 ----
#include "Algorithms/MovingAverageFixed.h"

// ---- 第 1449 批：异或前缀和 ----
#include "Algorithms/PrefixXorScan.h"

// ---- 第 1450 批：后缀和与后缀极值 ----
#include "Algorithms/SuffixSumScan.h"

// ---- 第 1451 批：最小值下标 ----
#include "Algorithms/ArgMinScan.h"

// ---- 第 1452 批：最大值下标 ----
#include "Algorithms/ArgMaxScan.h"

// ---- 第 1453 批：前K大有界收集 ----
#include "Algorithms/TopKSelect.h"

// ---- 第 1454 批：中位数的中位数选主元 ----
#include "Algorithms/MedianOfMediansLite.h"

// ---- 第 1455 批：三路划分快速选择 ----
#include "Algorithms/QuickSelectLite.h"

// ---- 第 1456 批：小数组插入排序 ----
#include "Algorithms/InsertionSortSmall.h"

// ---- 第 1457 批：希尔排序增量 ----
#include "Algorithms/ShellSortGaps.h"

// ---- 第 1458 批：梳排序 ----
#include "Algorithms/CombSortLite.h"

// ---- 第 1459 批：二分插入排序 ----
#include "Algorithms/BinaryInsertionSort.h"

// ---- 第 1460 批：原地归并有序段 ----
#include "Algorithms/MergeSortedInPlace.h"

// ---- 第 1461 批：字节计数排序 ----
#include "Algorithms/CountingSortBytes.h"

// ---- 第 1462 批：基256基数排序 ----
#include "Algorithms/RadixSortU32Lite.h"

// ---- 第 1463 批：分桶直方图 ----
#include "Algorithms/BucketHistogram.h"

// ---- 第 1464 批：稳定划分 ----
#include "Algorithms/StablePartitionLite.h"

// ---- 第 1465 批：三路就地划分 ----
#include "Algorithms/ThreeWayPartition.h"

// ---- 第 1466 批：三值数组分组 ----
#include "Algorithms/DutchFlagSort.h"

// ---- 第 1467 批：大顶堆建堆与出入堆 ----
#include "Algorithms/HeapifyFast.h"

// ---- 第 1468 批：区间内堆下沉 ----
#include "Algorithms/SiftDownRange.h"

// ---- 第 1469 批：定长堆选第K小 ----
#include "Algorithms/KthSmallestHeap.h"

// ---- 第 1470 批：原地翻转单词 ----
#include "Text/ReverseWordsFast.h"

// ---- 第 1471 批：空白裁剪边界 ----
#include "Text/TrimWhitespaceFast.h"

// ---- 第 1472 批：制表符展开 ----
#include "Text/TabExpandFast.h"

// ---- 第 1473 批：转义需求统计 ----
#include "Text/EscapeCountFast.h"

// ---- 第 1474 批：UTF-8合法性校验 ----
#include "Text/Utf8ValidateFast.h"

// ---- 第 1475 批：UTF-8码点计数 ----
#include "Text/Utf8LengthFast.h"

// ---- 第 1476 批：批量最大公约数 ----
#include "Algorithms/GcdBulkFast.h"

// ---- 第 1477 批：稀疏数组下标收集 ----
#include "Algorithms/SparseIndexOfFast.h"

// ---- 第 1478 批：浮点ULP距离 ----
#include "Algorithms/FloatUlpCompare.h"

// ---- 第 1479 批：括号深度与配对 ----
#include "Text/BracketDepthScan.h"

// ---- 第 1480 批：缩进宽度分析 ----
#include "Text/IndentProfileScan.h"

// ---- 第 1481 批：忽略大小写文本哈希 ----
#include "Text/CaseFoldHashFast.h"

// ---- 第 1482 批：极简CSS规则扫描 ----
#include "Formats/CssStylesheetMini.h"

// ---- 第 1483 批：iCalendar重复规则 ----
#include "Formats/IcalendarRrule.h"

// ---- 第 1484 批：vCard联系卡片 ----
#include "Formats/VcardContact.h"

// ---- 第 1485 批：ASS字幕 ----
#include "Formats/AssSubtitles.h"

// ---- 第 1486 批：WebVTT字幕 ----
#include "Formats/WebvttSubtitles.h"

// ---- 第 1487 批：M3U播放列表 ----
#include "Formats/PlaylistM3u.h"

// ---- 第 1488 批：PLS播放列表 ----
#include "Formats/PlsPlaylist.h"

// ---- 第 1489 批：ASX播放列表 ----
#include "Formats/AsxPlaylist.h"

// ---- 第 1490 批：RSS与Atom订阅源 ----
#include "Formats/RssAtomFeed.h"

// ---- 第 1491 批：OPML大纲 ----
#include "Formats/OpmlOutline.h"

// ---- 第 1492 批：humans.txt ----
#include "Formats/HumansTxt.h"

// ---- 第 1493 批：ads.txt记录 ----
#include "Formats/AdsTxt.h"

// ---- 第 1494 批：Netscape cookie文件 ----
#include "Formats/NetscapeCookies.h"

// ---- 第 1495 批：WARC记录头 ----
#include "Formats/WarcRecord.h"

// ---- 第 1496 批：HAR归档 ----
#include "Formats/HarArchive.h"

// ---- 第 1497 批：HLS媒体播放列表 ----
#include "Formats/HlsPlaylist.h"

// ---- 第 1498 批：Open Graph元标签 ----
#include "Formats/OpenGraphTags.h"

// ---- 第 1499 批：ID3v2标签头 ----
#include "Formats/Id3v2Tag.h"

// ---- 第 1500 批：Vorbis注释块 ----
#include "Formats/VorbisComment.h"

// ---- 第 1501 批：glTF资产摘要 ----
#include "Formats/GltfJson.h"

// ---- 第 1502 批：COLLADA场景 ----
#include "Formats/ColladaXml.h"

// ---- 第 1503 批：X3D场景 ----
#include "Formats/X3dScene.h"

// ---- 第 1504 批：pcap文件头 ----
#include "Formats/PcapGlobalHeader.h"

// ---- 第 1505 批：pcapng块 ----
#include "Formats/PcapngBlock.h"

// ---- 第 1506 批：ELF文件头 ----
#include "Formats/ElfHeader.h"

// ---- 第 1507 批：Mach-O文件头 ----
#include "Formats/MachOHeader.h"

// ---- 第 1508 批：tar文件头 ----
#include "Formats/TarHeader.h"

// ---- 第 1509 批：cpio条目 ----
#include "Formats/CpioArchive.h"

// ---- 第 1510 批：ZIP扩展字段 ----
#include "Formats/Zip64Extra.h"

// ---- 第 1511 批：gzip成员头 ----
#include "Formats/GzipHeader.h"

// ---- 第 1512 批：xz流头与尾 ----
#include "Formats/XzHeader.h"

// ---- 第 1513 批：Zstandard帧头 ----
#include "Formats/ZstdFrameHeader.h"

// ---- 第 1514 批：LZ4帧头 ----
#include "Formats/Lz4FrameHeader.h"

// ---- 第 1515 批：Brotli流识别 ----
#include "Formats/BrotliStreamHeader.h"

// ---- 第 1516 批：ISOBMFF盒 ----
#include "Formats/IsoBmffBox.h"

// ---- 第 1517 批：RIFF块 ----
#include "Formats/WavRiffChunk.h"

// ---- 第 1518 批：AIFF块 ----
#include "Formats/AiffChunk.h"

// ---- 第 1519 批：au音频头 ----
#include "Formats/AuHeader.h"

// ---- 第 1520 批：SMF头与音轨 ----
#include "Formats/MidiFileHeader.h"

// ---- 第 1521 批：MOD模块头 ----
#include "Formats/ModTrackerHeader.h"

// ---- 第 1522 批：FLAC元数据块 ----
#include "Formats/FlacMetadataBlock.h"

// ---- 第 1523 批：DICOM头与元素 ----
#include "Formats/DicomHeader.h"

// ---- 第 1524 批：PNM文件头 ----
#include "Formats/PnmHeader.h"

// ---- 第 1525 批：BMP文件头 ----
#include "Formats/BmpHeader.h"

// ---- 第 1526 批：TGA文件头 ----
#include "Formats/TgaHeader.h"

// ---- 第 1527 批：ICO目录 ----
#include "Formats/IcoHeader.h"

// ---- 第 1528 批：WebP容器块 ----
#include "Formats/WebpChunk.h"

// ---- 第 1529 批：JPEG段 ----
#include "Formats/JpegSegment.h"

// ---- 第 1530 批：GIF文件头 ----
#include "Formats/GifHeader.h"

// ---- 第 1531 批：properties属性文件 ----
#include "Formats/PropertiesFile.h"

// ---- 第 1532 批：单峰序列三分搜索 ----
#include "Algorithms/TernarySearchLite.h"

// ---- 第 1533 批：插值查找 ----
#include "Algorithms/InterpolationSearchLite.h"

// ---- 第 1534 批：指数查找 ----
#include "Algorithms/ExponentialSearchFast.h"

// ---- 第 1535 批：斐波那契查找 ----
#include "Algorithms/FibonacciSearchLite.h"

// ---- 第 1536 批：跳跃查找 ----
#include "Algorithms/JumpSearchLite.h"

// ---- 第 1537 批：哨兵线性查找 ----
#include "Algorithms/SentinelLinearSearch.h"

// ---- 第 1538 批：并查集 ----
#include "Algorithms/UnionFindFast.h"

// ---- 第 1539 批：树状数组 ----
#include "Algorithms/FenwickTreeLite.h"

// ---- 第 1540 批：区间最小值线段树 ----
#include "Algorithms/SegmentTreeLite.h"

// ---- 第 1541 批：单调队列滑动最值 ----
#include "Algorithms/MinQueueFast.h"

// ---- 第 1542 批：WavPack块头 ----
#include "Formats/WavPackHeader.h"

// ---- 第 1543 批：Monkey音频头 ----
#include "Formats/MonkeyAudioHeader.h"

// ---- 第 1544 批：S3M模块头 ----
#include "Formats/S3mModule.h"

// ---- 第 1545 批：XM模块头 ----
#include "Formats/XmModule.h"

// ---- 第 1546 批：JSON-LD条目 ----
#include "Formats/JsonLdItem.h"

// ---- 第 1547 批：微数据条目 ----
#include "Formats/MicrodataItem.h"

// ---- 第 1548 批：SubRip时间轴 ----
#include "Formats/SrtTimes.h"

// ---- 第 1549 批：YAML扁平扫描 ----
#include "Formats/YamlDump.h"

// ---- 第 1550 批：TOML表与键值 ----
#include "Formats/TomlTable.h"

// ---- 第 1551 批：ID3v1尾部标签 ----
#include "Formats/Id3v1Tag.h"

// ---- 第 1552 批：批量绝对值 ----
#include "Algorithms/AbsArrayFast.h"

// ---- 第 1553 批：批量取负 ----
#include "Algorithms/NegateArrayFast.h"

// ---- 第 1554 批：符号掩码 ----
#include "Algorithms/SignMaskBuild.h"

// ---- 第 1555 批：符号变化计数 ----
#include "Algorithms/CountSignChanges.h"

// ---- 第 1556 批：符号位打包 ----
#include "Algorithms/CompressSignsFast.h"

// ---- 第 1557 批：半字节打包 ----
#include "Algorithms/NibblePackFast.h"

// ---- 第 1558 批：半字节解包 ----
#include "Algorithms/NibbleUnpackFast.h"

// ---- 第 1559 批：位交错 ----
#include "Algorithms/BitInterleaveFast.h"

// ---- 第 1560 批：位解交错 ----
#include "Algorithms/BitDeinterleaveFast.h"

// ---- 第 1561 批：Morton编码 ----
#include "Algorithms/MortonEncodeFast.h"

// ---- 第 1562 批：Morton解码 ----
#include "Algorithms/MortonDecodeFast.h"

// ---- 第 1563 批：格雷码编码 ----
#include "Algorithms/GrayEncodeFast.h"

// ---- 第 1564 批：格雷码解码 ----
#include "Algorithms/GrayDecodeFast.h"

// ---- 第 1565 批：批量循环移位 ----
#include "Algorithms/BitRotateBlocks.h"

// ---- 第 1566 批：奇偶位折叠 ----
#include "Algorithms/ParityFoldFast.h"

// ---- 第 1567 批：xorshift随机数 ----
#include "Algorithms/XorShiftFast.h"

// ---- 第 1568 批：PCG32随机数 ----
#include "Algorithms/PcgNextFast.h"

// ---- 第 1569 批：xoshiro128随机数 ----
#include "Algorithms/XoshiroNextFast.h"

// ---- 第 1570 批：Murmur3终结混合 ----
#include "Algorithms/Murmur3MixFast.h"

// ---- 第 1571 批：SipHash轮函数 ----
#include "Algorithms/SipRoundFast.h"

// ---- 第 1572 批：滚动哈希 ----
#include "Algorithms/RollingHashFast.h"

// ---- 第 1573 批：Zobrist哈希 ----
#include "Algorithms/ZobristHashFast.h"

// ---- 第 1574 批：平方差之和 ----
#include "Algorithms/SumOfSquaresDiff.h"

// ---- 第 1575 批：绝对差均值 ----
#include "Algorithms/MeanAbsoluteDiff.h"

// ---- 第 1576 批：均方根 ----
#include "Algorithms/RmsFast.h"

// ---- 第 1577 批：峰值检测 ----
#include "Algorithms/PeakDetectFast.h"

// ---- 第 1578 批：过零计数 ----
#include "Algorithms/ZeroCrossingCount.h"

// ---- 第 1579 批：包络跟随 ----
#include "Algorithms/EnvelopeFollowFast.h"

// ---- 第 1580 批：量化取整 ----
#include "Algorithms/QuantizeFast.h"

// ---- 第 1581 批：线性转分贝 ----
#include "Algorithms/LinearToDbFast.h"

// ---- 第 1582 批：立体声混音 ----
#include "Algorithms/StereoMixFast.h"

// ---- 第 1583 批：淡入淡出增益 ----
#include "Algorithms/FadeGainFast.h"

// ---- 第 1584 批：矩阵迹 ----
#include "Algorithms/MatrixTraceFast.h"

// ---- 第 1585 批：矩阵加法 ----
#include "Algorithms/MatrixAddFast.h"

// ---- 第 1586 批：矩阵数乘 ----
#include "Algorithms/MatrixScaleFast.h"

// ---- 第 1587 批：矩阵行和 ----
#include "Algorithms/MatrixRowSumFast.h"

// ---- 第 1588 批：矩阵列和 ----
#include "Algorithms/MatrixColSumFast.h"

// ---- 第 1589 批：矩阵范数 ----
#include "Algorithms/MatrixNormFast.h"

// ---- 第 1590 批：方阵原地转置 ----
#include "Algorithms/MatrixTransposeInPlace.h"

// ---- 第 1591 批：平方距离 ----
#include "Algorithms/DistanceSqFast.h"

// ---- 第 1592 批：包围盒扫描 ----
#include "Algorithms/BoundingBoxScan.h"

// ---- 第 1593 批：三角形面积 ----
#include "Algorithms/TriangleAreaFast.h"

// ---- 第 1594 批：点到直线距离 ----
#include "Algorithms/PerpendicularDistance.h"

// ---- 第 1595 批：贝塞尔求值 ----
#include "Algorithms/BezierEvalFast.h"

// ---- 第 1596 批：批量线性插值 ----
#include "Algorithms/LerpBlocks.h"

// ---- 第 1597 批：批量平滑阶跃 ----
#include "Algorithms/SmoothstepBlocks.h"

// ---- 第 1598 批：缓动函数 ----
#include "Algorithms/EaseInOutFast.h"

// ---- 第 1599 批：词数统计 ----
#include "Text/WordCountFast.h"

// ---- 第 1600 批：句子切分 ----
#include "Text/SentenceSplitFast.h"

// ---- 第 1601 批：十六进制转储 ----
#include "Text/HexDumpTextFast.h"

// ---- 第 1602 批：MPEG音频帧头 ----
#include "Formats/MpegAudioFrame.h"

// ---- 第 1603 批：Ogg Opus头 ----
#include "Formats/OpusHead.h"

// ---- 第 1604 批：Speex头 ----
#include "Formats/SpeexHeader.h"

// ---- 第 1605 批：AMR头 ----
#include "Formats/AmrHeader.h"

// ---- 第 1606 批：VOC头 ----
#include "Formats/VocHeader.h"

// ---- 第 1607 批：SGI图像头 ----
#include "Formats/SgiImage.h"

// ---- 第 1608 批：XBM图像 ----
#include "Formats/XbmImage.h"

// ---- 第 1609 批：Radiance HDR头 ----
#include "Formats/RadianceHdr.h"

// ---- 第 1610 批：farbfeld图像头 ----
#include "Formats/FarbfeldImage.h"

// ---- 第 1611 批：DPX头 ----
#include "Formats/DpxHeader.h"

// ---- 第 1612 批：OpenEXR头 ----
#include "Formats/OpenExrHeader.h"

// ---- 第 1613 批：JBIG2文件头 ----
#include "Formats/Jbig2Header.h"

// ---- 第 1614 批：JPEG2000码流头 ----
#include "Formats/Jp2Codestream.h"

// ---- 第 1615 批：AVI RIFF头 ----
#include "Formats/AviHeader.h"

// ---- 第 1616 批：Ogg页头 ----
#include "Formats/OgvPage.h"

// ---- 第 1617 批：TTML字幕 ----
#include "Formats/TtmlSubtitles.h"

// ---- 第 1618 批：MusicXML乐谱 ----
#include "Formats/MusicXmlScore.h"

// ---- 第 1619 批：ABC记谱 ----
#include "Formats/AbcNotation.h"

// ---- 第 1620 批：ChordPro谱 ----
#include "Formats/ChordProFile.h"

// ---- 第 1621 批：TCX训练数据 ----
#include "Formats/TcxActivity.h"

// ---- 第 1622 批：FIT文件头 ----
#include "Formats/FitFile.h"

// ---- 第 1623 批：MARC21记录 ----
#include "Formats/MarcRecord.h"

// ---- 第 1624 批：MODS元数据 ----
#include "Formats/ModsXml.h"

// ---- 第 1625 批：都柏林核心元数据 ----
#include "Formats/DublinCoreXml.h"

// ---- 第 1626 批：RIS引文 ----
#include "Formats/RisCitation.h"

// ---- 第 1627 批：EndNote引文 ----
#include "Formats/EndNoteEnw.h"

// ---- 第 1628 批：CSL-JSON引文 ----
#include "Formats/CslJson.h"

// ---- 第 1629 批：ComicInfo元数据 ----
#include "Formats/ComicInfoXml.h"

// ---- 第 1630 批：multipart表单体 ----
#include "Formats/MultipartFormData.h"

// ---- 第 1631 批：RFC2047编码词 ----
#include "Formats/MimeEncodedWord.h"

// ---- 第 1632 批：Set-Cookie头 ----
#include "Formats/SetCookieHeader.h"

// ---- 第 1633 批：WWW-Authenticate头 ----
#include "Formats/WwwAuthenticateHeader.h"

// ---- 第 1634 批：Link头 ----
#include "Formats/LinkHeader.h"

// ---- 第 1635 批：Accept头 ----
#include "Formats/AcceptHeader.h"

// ---- 第 1636 批：User-Agent解析 ----
#include "Formats/UserAgentParse.h"

// ---- 第 1637 批：CIDR网段 ----
#include "Formats/CidrRange.h"

// ---- 第 1638 批：NanoID生成 ----
#include "Formats/NanoidGen.h"

// ---- 第 1639 批：ULID生成 ----
#include "Formats/UlidGen.h"

// ---- 第 1640 批：KSUID解析 ----
#include "Formats/KsuidParse.h"

// ---- 第 1641 批：Bech32地址 ----
#include "Formats/Bech32Address.h"

// ---- 第 1642 批：以太坊地址 ----
#include "Formats/EthereumAddress.h"

// ---- 第 1643 批：Tor洋葱地址 ----
#include "Formats/TorOnionAddress.h"

// ---- 第 1644 批：ed2k链接 ----
#include "Formats/Ed2kLink.h"

// ---- 第 1645 批：Gopher URL ----
#include "Formats/GopherUrl.h"

// ---- 第 1646 批：XMPP JID ----
#include "Formats/XmppJid.h"

// ---- 第 1647 批：LDAP DN ----
#include "Formats/LdapDn.h"

// ---- 第 1648 批：SPDX许可证 ----
#include "Formats/SpdxLicense.h"

// ---- 第 1649 批：CycloneDX清单 ----
#include "Formats/CycloneDxJson.h"

// ---- 第 1650 批：PURL包地址 ----
#include "Formats/PurlSpec.h"

// ---- 第 1651 批：CPE名称 ----
#include "Formats/CpeName.h"

// ---- 第 1652 批：汉明距离 ----
#include "Algorithms/HammingDistanceFast.h"
// ---- 第 1653 批：位反转 ----
#include "Algorithms/ReverseBitsFast.h"
// ---- 第 1654 批：批量字节序翻转 ----
#include "Algorithms/SwapEndianBlocks.h"
// ---- 第 1655 批：位扩散 ----
#include "Algorithms/BitSpreadFast.h"
// ---- 第 1656 批：位收集 ----
#include "Algorithms/BitGatherFast.h"
// ---- 第 1657 批：2的幂取整 ----
#include "Algorithms/NextPowerOfTwoFast.h"
// ---- 第 1658 批：向上对齐 ----
#include "Algorithms/AlignUpFast.h"
// ---- 第 1659 批：向下对齐 ----
#include "Algorithms/AlignDownFast.h"
// ---- 第 1660 批：2的幂取模 ----
#include "Algorithms/ModPow2Fast.h"
// ---- 第 1661 批：定点乘右移 ----
#include "Algorithms/MulShiftFast.h"
// ---- 第 1662 批：定点乘法 ----
#include "Algorithms/FixedPointMulFast.h"
// ---- 第 1663 批：BCD编码 ----
#include "Algorithms/BcdEncodeFast.h"
// ---- 第 1664 批：BCD解码 ----
#include "Algorithms/BcdDecodeFast.h"
// ---- 第 1665 批：Fletcher16校验 ----
#include "Algorithms/Fletcher16Fast.h"
// ---- 第 1666 批：Fletcher32校验 ----
#include "Algorithms/Fletcher32Fast.h"
// ---- 第 1667 批：Adler32组合 ----
#include "Algorithms/Adler32CombineFast.h"
// ---- 第 1668 批：异或校验 ----
#include "Algorithms/XorChecksumFast.h"
// ---- 第 1669 批：半字节交换 ----
#include "Algorithms/SwapNibblesFast.h"
// ---- 第 1670 批：位平面抽取 ----
#include "Algorithms/BitPlaneExtract.h"
// ---- 第 1671 批：位平面写入 ----
#include "Algorithms/BitPlaneInsert.h"
// ---- 第 1672 批：RGB565转888 ----
#include "Algorithms/Rgb565ToRgb888.h"
// ---- 第 1673 批：RGB888转565 ----
#include "Algorithms/Rgb888ToRgb565.h"
// ---- 第 1674 批：预乘Alpha ----
#include "Algorithms/RgbaPremultiplyFast.h"
// ---- 第 1675 批：Alpha混合 ----
#include "Algorithms/AlphaBlendFast.h"
// ---- 第 1676 批：YUV转RGB ----
#include "Algorithms/YuvToRgbFast.h"
// ---- 第 1677 批：RGB转YUV ----
#include "Algorithms/RgbToYuvFast.h"
// ---- 第 1678 批：亮度计算 ----
#include "Algorithms/LumaFast.h"
// ---- 第 1679 批：对比度拉伸 ----
#include "Algorithms/ContrastStretch.h"
// ---- 第 1680 批：阈值二值化 ----
#include "Algorithms/ThresholdFast.h"
// ---- 第 1681 批：直方图累积分布 ----
#include "Algorithms/HistogramCdfFast.h"
// ---- 第 1682 批：行盒式模糊 ----
#include "Algorithms/BoxBlurRowFast.h"
// ---- 第 1683 批：Sobel梯度 ----
#include "Algorithms/SobelMagnitudeFast.h"
// ---- 第 1684 批：双线性采样 ----
#include "Algorithms/BilinearSampleFast.h"
// ---- 第 1685 批：最近邻采样 ----
#include "Algorithms/NearestSampleFast.h"
// ---- 第 1686 批：环绕索引 ----
#include "Algorithms/WrapIndexFast.h"
// ---- 第 1687 批：钳位索引 ----
#include "Algorithms/ClampIndexFast.h"
// ---- 第 1688 批：镜像索引 ----
#include "Algorithms/ReflectIndexFast.h"
// ---- 第 1689 批：汉明窗 ----
#include "Algorithms/WindowHammingFast.h"
// ---- 第 1690 批：汉宁窗 ----
#include "Algorithms/WindowHannFast.h"
// ---- 第 1691 批：Goertzel单频检测 ----
#include "Algorithms/GoertzelFast.h"
// ---- 第 1692 批：小点数DFT ----
#include "Algorithms/DftMagFast.h"
// ---- 第 1693 批：线性重采样 ----
#include "Algorithms/ResampleLinearFast.h"
// ---- 第 1694 批：均值降采样 ----
#include "Algorithms/DownsampleAverageFast.h"
// ---- 第 1695 批：线性升采样 ----
#include "Algorithms/UpsampleLinearFast.h"
// ---- 第 1696 批：多声道混单 ----
#include "Algorithms/MixdownMonoFast.h"
// ---- 第 1697 批：声道交织 ----
#include "Algorithms/InterleaveChannelsFast.h"
// ---- 第 1698 批：声道解交织 ----
#include "Algorithms/DeinterleaveChannelsFast.h"
// ---- 第 1699 批：软限幅 ----
#include "Algorithms/SoftClipFast.h"
// ---- 第 1700 批：抖动 ----
#include "Algorithms/DitherFast.h"
// ---- 第 1701 批：分贝转线性 ----
#include "Algorithms/DbToLinearFast.h"
// ---- 第 1702 批：SWIFT MT103 ----
#include "Formats/SwiftMt103.h"
// ---- 第 1703 批：ISO 20022头 ----
#include "Formats/Iso20022Header.h"
// ---- 第 1704 批：ISIN代码 ----
#include "Formats/IsinCode.h"
// ---- 第 1705 批：CUSIP代码 ----
#include "Formats/CusipCode.h"
// ---- 第 1706 批：SEDOL代码 ----
#include "Formats/SedolCode.h"
// ---- 第 1707 批：LEI代码 ----
#include "Formats/LeiCode.h"
// ---- 第 1708 批：MIC代码 ----
#include "Formats/MicCode.h"
// ---- 第 1709 批：FIGI代码 ----
#include "Formats/FigiCode.h"
// ---- 第 1710 批：BIC代码 ----
#include "Formats/BicCode.h"
// ---- 第 1711 批：ICD-10编码 ----
#include "Formats/Icd10Code.h"
// ---- 第 1712 批：LOINC编码 ----
#include "Formats/LoincCode.h"
// ---- 第 1713 批：Geohash编码 ----
#include "Formats/GeohashCode.h"
// ---- 第 1714 批：Plus Code ----
#include "Formats/OpenLocationCode.h"
// ---- 第 1715 批：WKT几何 ----
#include "Formats/WktGeometry.h"
// ---- 第 1716 批：Shapefile头 ----
#include "Formats/ShapefileHeader.h"
// ---- 第 1717 批：GeoTIFF标签 ----
#include "Formats/GeoTiffTag.h"
// ---- 第 1718 批：ESRI投影文本 ----
#include "Formats/EsriPrjText.h"
// ---- 第 1719 批：WOFF2头 ----
#include "Formats/Woff2Header.h"
// ---- 第 1720 批：OpenType表目录 ----
#include "Formats/OpenTypeTable.h"
// ---- 第 1721 批：ARJ头 ----
#include "Formats/ArjHeader.h"
// ---- 第 1722 批：BGP路径属性 ----
#include "Formats/BgpAttributePath.h"
// ---- 第 1723 批：OSPF头 ----
#include "Formats/OspfHeader.h"
// ---- 第 1724 批：VRRP头 ----
#include "Formats/VrrpHeader.h"
// ---- 第 1725 批：ICMPv6头 ----
#include "Formats/Icmpv6Header.h"
// ---- 第 1726 批：PTP时间戳 ----
#include "Formats/PtpTimestamp.h"
// ---- 第 1727 批：RADIUS属性 ----
#include "Formats/RadiusAttributeValue.h"
// ---- 第 1728 批：MySQL协议包 ----
#include "Formats/MysqlPacket.h"
// ---- 第 1729 批：PostgreSQL启动包 ----
#include "Formats/PostgresStartup.h"
// ---- 第 1730 批：memcached帧 ----
#include "Formats/MemcachedFrame.h"
// ---- 第 1731 批：OCI镜像清单 ----
#include "Formats/OciManifest.h"
// ---- 第 1732 批：Docker清单列表 ----
#include "Formats/DockerManifestList.h"
// ---- 第 1733 批：MQTT主题匹配 ----
#include "Formats/MqttTopicMatch.h"
// ---- 第 1734 批：AMQP协议头 ----
#include "Formats/AmqpProtocolHeader.h"
// ---- 第 1735 批：STOMP帧 ----
#include "Formats/StompFrame.h"
// ---- 第 1736 批：QUIC变长整数 ----
#include "Formats/QuicVarintCodec.h"
// ---- 第 1737 批：FITS卡片 ----
#include "Formats/FitsCardImage.h"
// ---- 第 1738 批：NetCDF头 ----
#include "Formats/NetcdfHeader.h"
// ---- 第 1739 批：HDF5签名 ----
#include "Formats/Hdf5Signature.h"
// ---- 第 1740 批：PDB头 ----
#include "Formats/PdbHeader.h"
// ---- 第 1741 批：mmCIF头 ----
#include "Formats/CifHeader.h"
// ---- 第 1742 批：GFF3记录 ----
#include "Formats/Gff3Record.h"
// ---- 第 1743 批：EPUB NCX目录 ----
#include "Formats/NcxToc.h"
// ---- 第 1744 批：SAM头 ----
#include "Formats/SamHeader.h"
// ---- 第 1745 批：Newick树 ----
#include "Formats/NewickTree.h"
// ---- 第 1746 批：IIIF清单 ----
#include "Formats/IiifManifest.h"
// ---- 第 1747 批：HTML meta标签 ----
#include "Formats/HtmlMetaTags.h"
// ---- 第 1748 批：sitemap.xml ----
#include "Formats/SitemapUrlSet.h"
// ---- 第 1749 批：JSON Feed ----
#include "Formats/JsonFeedDoc.h"
// ---- 第 1750 批：SVG viewBox ----
#include "Formats/SvgViewBox.h"
// ---- 第 1751 批：CPE匹配 ----
#include "Formats/CpeMatch.h"

// ---- 第 1752 批：极值下标 ----
#include "Algorithms/ArgMinMaxFast.h"
// ---- 第 1753 批：绝对值极值 ----
#include "Algorithms/MinMaxAbsFast.h"
// ---- 第 1754 批：区间重叠 ----
#include "Algorithms/RangeOverlapFast.h"
// ---- 第 1755 批：就地区间合并 ----
#include "Algorithms/IntervalMergeInPlace.h"
// ---- 第 1756 批：有序去重 ----
#include "Algorithms/SortedDedupFast.h"
// ---- 第 1757 批：掩码稳定压缩 ----
#include "Algorithms/StableCompactFast.h"
// ---- 第 1758 批：索引收集 ----
#include "Algorithms/GatherIndicesFast.h"
// ---- 第 1759 批：索引散播 ----
#include "Algorithms/ScatterIndicesFast.h"
// ---- 第 1760 批：批量块反转 ----
#include "Algorithms/ReverseBlocksFast.h"
// ---- 第 1761 批：块交换旋转 ----
#include "Algorithms/BlockSwapFast.h"
// ---- 第 1762 批：模式填充 ----
#include "Algorithms/PatternFillFast.h"
// ---- 第 1763 批：块重复展开 ----
#include "Algorithms/RepeatBlockFast.h"
// ---- 第 1764 批：跨步拷贝 ----
#include "Algorithms/CopyStridedFast.h"
// ---- 第 1765 批：两路交织 ----
#include "Algorithms/Interleave2Fast.h"
// ---- 第 1766 批：两路解交织 ----
#include "Algorithms/Deinterleave2Fast.h"
// ---- 第 1767 批：就地前缀和 ----
#include "Algorithms/PrefixSumInPlace.h"
// ---- 第 1768 批：就地后缀最大 ----
#include "Algorithms/SuffixMaxInPlace.h"
// ---- 第 1769 批：就地前缀最小 ----
#include "Algorithms/PrefixMinInPlace.h"
// ---- 第 1770 批：运行最大值 ----
#include "Algorithms/RunningMaxScan.h"
// ---- 第 1771 批：滑窗和 ----
#include "Algorithms/WindowSumFast.h"
// ---- 第 1772 批：滑窗方差 ----
#include "Algorithms/WindowVarianceFast.h"
// ---- 第 1773 批：指数移动平均 ----
#include "Algorithms/EmaFast.h"
// ---- 第 1774 批：三数中值 ----
#include "Algorithms/Median3Fast.h"
// ---- 第 1775 批：五数中值 ----
#include "Algorithms/Median5Fast.h"
// ---- 第 1776 批：部分排序 ----
#include "Algorithms/PartialSortFast.h"
// ---- 第 1777 批：区间插入排序 ----
#include "Algorithms/InsertionSortRange.h"
// ---- 第 1778 批：堆上浮 ----
#include "Algorithms/SiftUpFast.h"
// ---- 第 1779 批：堆下沉 ----
#include "Algorithms/SiftDownArrayFast.h"
// ---- 第 1780 批：线性建堆 ----
#include "Algorithms/BuildHeapFast.h"
// ---- 第 1781 批：合并到独立缓冲 ----
#include "Algorithms/MergeIntoBuffer.h"
// ---- 第 1782 批：末个相等二分 ----
#include "Algorithms/BinarySearchLastFast.h"
// ---- 第 1783 批：下界扩展 ----
#include "Algorithms/LowerBoundExFast.h"
// ---- 第 1784 批：上界扩展 ----
#include "Algorithms/UpperBoundExFast.h"
// ---- 第 1785 批：等值区间 ----
#include "Algorithms/EqualRangeFast.h"
// ---- 第 1786 批：区间计数 ----
#include "Algorithms/CountInRangeFast.h"
// ---- 第 1787 批：区间加 ----
#include "Algorithms/RangeAddFast.h"
// ---- 第 1788 批：就地差分 ----
#include "Algorithms/DifferenceInPlace.h"
// ---- 第 1789 批：累积乘积 ----
#include "Algorithms/CumProdFast.h"
// ---- 第 1790 批：分块点积 ----
#include "Algorithms/DotProductBlocks.h"
// ---- 第 1791 批：L1范数 ----
#include "Algorithms/NormL1Fast.h"
// ---- 第 1792 批：L2范数 ----
#include "Algorithms/NormL2Fast.h"
// ---- 第 1793 批：余弦相似度 ----
#include "Algorithms/CosineSimilarityFast.h"
// ---- 第 1794 批：位集Jaccard ----
#include "Algorithms/JaccardBitsFast.h"
// ---- 第 1795 批：位集汉明距离 ----
#include "Algorithms/HammingSetFast.h"
// ---- 第 1796 批：分位数位置 ----
#include "Algorithms/QuantileRankFast.h"
// ---- 第 1797 批：加权和 ----
#include "Algorithms/WeightedSumFast.h"
// ---- 第 1798 批：仿射变换 ----
#include "Algorithms/AffineBlocks.h"
// ---- 第 1799 批：批量钳位 ----
#include "Algorithms/ClampBlocksFast.h"
// ---- 第 1800 批：按符号复制 ----
#include "Algorithms/SignCopyFast.h"
// ---- 第 1801 批：批量绝对差 ----
#include "Algorithms/AbsDiffBlocksFast.h"
// ---- 第 1802 批：PGN着法文本 ----
#include "Formats/PgnMoveText.h"
// ---- 第 1803 批：FEN棋局 ----
#include "Formats/FenPosition.h"
// ---- 第 1804 批：SAN着法解析 ----
#include "Formats/SanMoveParse.h"
// ---- 第 1805 批：VCF头 ----
#include "Formats/VcfHeader.h"
// ---- 第 1806 批：Stockholm比对 ----
#include "Formats/StockholmAlignment.h"
// ---- 第 1807 批：PHYLIP距离矩阵 ----
#include "Formats/PhylipDistance.h"
// ---- 第 1808 批：Clustal比对 ----
#include "Formats/ClustalAlignment.h"
// ---- 第 1809 批：NCBI分类谱系 ----
#include "Formats/NcbiTaxonLineage.h"
// ---- 第 1810 批：go.sum ----
#include "Formats/GoSumFile.h"
// ---- 第 1811 批：Cargo.lock ----
#include "Formats/CargoLockFile.h"
// ---- 第 1812 批：Gemfile.lock ----
#include "Formats/GemfileLock.h"
// ---- 第 1813 批：package-lock.json ----
#include "Formats/PackageLockJson.h"
// ---- 第 1814 批：Pipfile.lock ----
#include "Formats/PipfileLock.h"
// ---- 第 1815 批：composer.lock ----
#include "Formats/ComposerLock.h"
// ---- 第 1816 批：pnpm-lock.yaml ----
#include "Formats/PnpmLockYaml.h"
// ---- 第 1817 批：.ninja_log ----
#include "Formats/NinjaLogEntry.h"
// ---- 第 1818 批：Makefile目标 ----
#include "Formats/MakefileTarget.h"
// ---- 第 1819 批：meson选项 ----
#include "Formats/MesonBuildOption.h"
// ---- 第 1820 批：Bazel WORKSPACE ----
#include "Formats/BazelWorkspace.h"
// ---- 第 1821 批：RTF头 ----
#include "Formats/RtfHeader.h"
// ---- 第 1822 批：DjVu头 ----
#include "Formats/DjvuHeader.h"
// ---- 第 1823 批：CHM头 ----
#include "Formats/ChmHeader.h"
// ---- 第 1824 批：PSD头 ----
#include "Formats/PsdHeader.h"
// ---- 第 1825 批：XCF头 ----
#include "Formats/XcfHeader.h"
// ---- 第 1826 批：DDS头 ----
#include "Formats/DdsHeader.h"
// ---- 第 1827 批：KTX2头 ----
#include "Formats/Ktx2Header.h"
// ---- 第 1828 批：PKM头 ----
#include "Formats/PkmHeader.h"
// ---- 第 1829 批：ASTC头 ----
#include "Formats/AstcHeader.h"
// ---- 第 1830 批：HEIF box头 ----
#include "Formats/HeifBoxHeader.h"
// ---- 第 1831 批：AVIF av1C ----
#include "Formats/AvifConfig.h"
// ---- 第 1832 批：JPEG XL头 ----
#include "Formats/JxlHeader.h"
// ---- 第 1833 批：CAF信息块 ----
#include "Formats/CafInfoChunk.h"
// ---- 第 1834 批：AIFF头 ----
#include "Formats/AiffHeader.h"
// ---- 第 1835 批：AU采样格式 ----
#include "Formats/AuSampleFormat.h"
// ---- 第 1836 批：IT模块头 ----
#include "Formats/ItModule.h"
// ---- 第 1837 批：Matroska EBML ----
#include "Formats/MatroskaEbml.h"
// ---- 第 1838 批：PEM标签 ----
#include "Formats/PemLabelParse.h"
// ---- 第 1839 批：OpenSSH公钥 ----
#include "Formats/OpenSshKey.h"
// ---- 第 1840 批：PGP armor主体 ----
#include "Formats/PgpArmorBody.h"
// ---- 第 1841 批：JWK字段 ----
#include "Formats/JwkKey.h"
// ---- 第 1842 批：LDIF变更记录 ----
#include "Formats/LdifChangeRecord.h"
// ---- 第 1843 批：iCalendar属性 ----
#include "Formats/IcalProperty.h"
// ---- 第 1844 批：Hashids解码 ----
#include "Formats/HashidsDecode.h"
// ---- 第 1845 批：Sqids编解码 ----
#include "Formats/SqidsCodec.h"
// ---- 第 1846 批：比特币地址 ----
#include "Formats/BitcoinAddressCodec.h"
// ---- 第 1847 批：Monero地址 ----
#include "Formats/MoneroAddressCodec.h"
// ---- 第 1848 批：Stellar地址 ----
#include "Formats/StellarAddressCodec.h"
// ---- 第 1849 批：UUIDv7提取 ----
#include "Formats/UuidV7Extract.h"
// ---- 第 1850 批：Timeflake解析 ----
#include "Formats/TimeflakeParse.h"
// ---- 第 1851 批：ShortUUID解析 ----
#include "Formats/ShortUuidParse.h"

// ---- 第 1852 批：ASCII 空白裁剪与折叠内核 ----
#include "Text/WhitespaceKernels.h"

// ---- 第 1853 批：ASCII 大小写批量转换与忽略大小写匹配内核 ----
#include "Text/AsciiCaseKernels.h"

// ---- 第 1854 批：UTF-8 校验与码点扫描内核 ----
#include "Text/Utf8ScanKernels.h"

// ---- 第 1855 批：多行文本扫描内核 ----
#include "Text/LineScanKernels.h"

// ---- 第 1856 批：十六进制编解码内核 ----
#include "Text/HexKernels.h"

// ---- 第 1857 批：十进制数字扫描与格式化内核 ----
#include "Text/NumberScanKernels.h"

// ---- 第 1858 批：整型数组统计内核 ----
#include "Algorithms/ArrayStatsKernels.h"

// ---- 第 1859 批：排序与选择内核 ----
#include "Algorithms/SortKernels.h"

// ---- 第 1860 批：有序数组二分查找内核 ----
#include "Algorithms/BinarySearchKernels.h"

// ---- 第 1861 批：32/64 位位运算内核 ----
#include "Algorithms/BitKernels.h"

// ---- 第 1862 批：滑动窗口统计内核 ----
#include "Algorithms/SlidingStatsKernels.h"

// ---- 第 1863 批：整型矩阵运算内核 ----
#include "Algorithms/MatrixKernels.h"

// ---- 第 1864 批：向量距离与相似度内核 ----
#include "Algorithms/DistanceKernels.h"

// ---- 第 1865 批：前缀和/差分/极值内核 ----
#include "Algorithms/PrefixKernels.h"

// ---- 第 1866 批：游程编码与压缩内核 ----
#include "Algorithms/CompressionKernels.h"

// ---- 第 1867 批：区间与数值钳制内核 ----
#include "Algorithms/RangeKernels.h"

// ---- 第 1868 批：序列原地改写内核 ----
#include "Algorithms/SequenceKernels.h"

// ---- 第 1869 批：二叉堆操作内核 ----
#include "Algorithms/HeapKernels.h"

// ---- 第 1870 批：64 位字位集批处理内核 ----
#include "Collections/BitsetKernels.h"

// ---- 第 1871 批：环形字节缓冲操作内核 ----
#include "Collections/RingBufferKernels.h"

// ---- 第 1872 批：开放寻址整型映射内核 ----
#include "Collections/IntMapKernels.h"

// ---- 第 1873 批：字节频次统计内核 ----
#include "Collections/ByteHistogramKernels.h"

// ---- 第 1874 批：位图区间置位/清零/计数内核 ----
#include "Collections/RangeSetKernels.h"

// ---- 第 1875 批：LEB128 变长整数编解码内核 ----
#include "Serialization/VarintKernels.h"

// ---- 第 1876 批：Base64 编解码内核 ----
#include "Serialization/Base64Kernels.h"

// ---- 第 1877 批：CRC32/Adler32/Fletcher 校验内核 ----
#include "Serialization/ChecksumKernels.h"

// ---- 第 1878 批：JSON 字符串转义内核 ----
#include "Serialization/JsonEscapeKernels.h"

// ---- 第 1879 批：矩阵统计与归一化内核 ----
#include "Data/MatrixStatsKernels.h"

// ---- 第 1880 批：表格列统计与行筛选内核 ----
#include "Data/TableFilterKernels.h"

// ---- 第 1881 批：等宽分箱统计内核 ----
#include "Data/BinKernels.h"

// ---- 第 1882 批：向量逐元素运算内核 ----
#include "Data/VectorOpsKernels.h"

// ---- 第 1883 批：IPv4 地址解析与分类内核 ----
#include "Net/Ipv4Kernels.h"

// ---- 第 1884 批：HTTP 头文本扫描内核 ----
#include "Net/HttpHeaderKernels.h"

// ---- 第 1885 批：URL 百分号编码与结构扫描内核 ----
#include "Net/UrlScanKernels.h"

// ---- 第 1886 批：MAC 地址解析与分类内核 ----
#include "Net/MacKernels.h"

// ---- 第 1887 批：路径扫描内核 ----
#include "IO/PathScanKernels.h"

// ---- 第 1888 批：换行风格检测与转换内核 ----
#include "IO/LineEndingKernels.h"

// ---- 第 1889 批：通配符与路径匹配内核 ----
#include "IO/PathMatchKernels.h"

// ---- 第 1890 批：字节流扫描内核 ----
#include "IO/StreamScanKernels.h"

// ---- 第 1891 批：版本号解析与比较内核 ----
#include "Runtime/VersionKernels.h"

// ---- 第 1892 批：时长与日期计算内核 ----
#include "Runtime/TimeFormatKernels.h"

// ---- 第 1893 批：位域提取与插入内核 ----
#include "Runtime/BitfieldKernels.h"

// ---- 第 1894 批：计时与比例换算内核 ----
#include "Diagnostics/StopwatchKernels.h"

// ---- 第 1895 批：日志前缀与转义内核 ----
#include "Diagnostics/LogFormatKernels.h"

// ---- 第 1896 批：样本分桶与滑动统计内核 ----
#include "Diagnostics/HistogramKernels.h"

// ---- 第 1897 批：哈希混合与状态推进内核 ----
#include "Cryptography/HashMixKernels.h"

// ---- 第 1898 批：RFC 4648 Base32 编解码内核 ----
#include "Cryptography/Base32Kernels.h"

// ---- 第 1899 批：循环密钥异或流内核 ----
#include "Cryptography/XorStreamKernels.h"

// ---- 第 1900 批：源码词法扫描内核 ----
#include "CodeDom/TokenScanKernels.h"

// ---- 第 1901 批：二进制头读取内核 ----
#include "Formats/HeaderReadKernels.h"

// ---- 第 1902 批：SquashFS 超级块头解析 ----
#include "Formats/SquashFsHeader.h"

// ---- 第 1903 批：CramFS 超级块解析 ----
#include "Formats/CramfsSuperblock.h"

// ---- 第 1904 批：JFFS2 节点头解析 ----
#include "Formats/Jffs2Node.h"

// ---- 第 1905 批：LZ4 帧头解析 ----
#include "Formats/Lz4BlockHeader.h"

// ---- 第 1906 批：Zstandard 帧头解析 ----
#include "Formats/ZstdBlockHeader.h"

// ---- 第 1907 批：Bzip2 流头解析 ----
#include "Formats/Bzip2StreamHeader.h"

// ---- 第 1908 批：XZ 流头解析 ----
#include "Formats/XzStreamHeader.h"

// ---- 第 1909 批：Gzip 头解析 ----
#include "Formats/GzipHeaderParse.h"

// ---- 第 1910 批：RPM lead 头解析 ----
#include "Formats/RpmLeadHeader.h"

// ---- 第 1911 批：WIM 文件头解析 ----
#include "Formats/WimHeader.h"

// ---- 第 1912 批：VHD 页脚解析 ----
#include "Formats/VhdFooter.h"

// ---- 第 1913 批：QCOW2 镜像头解析 ----
#include "Formats/Qcow2Header.h"

// ---- 第 1914 批：VMDK 稀疏头解析 ----
#include "Formats/VmdkHeader.h"

// ---- 第 1915 批：ISO 9660 主卷描述符解析 ----
#include "Formats/Iso9660Pvd.h"

// ---- 第 1916 批：ext4 超级块解析 ----
#include "Formats/Ext4FsSuperblock.h"

// ---- 第 1917 批：Btrfs 超级块解析 ----
#include "Formats/BtrfsSuperblock.h"

// ---- 第 1918 批：NTFS 卷启动扇区解析 ----
#include "Formats/NtfsVolumeHeader.h"

// ---- 第 1919 批：GPT 分区表头解析 ----
#include "Formats/GptPartitionHeader.h"

// ---- 第 1920 批：文本两端对齐与换行 ----
#include "Text/TextJustify.h"

// ---- 第 1921 批：阅读时长估算工具 ----
#include "Text/ReadingTime.h"

// ---- 第 1922 批：行级差异统计 ----
#include "Text/LineDiffStat.h"

// ---- 第 1923 批：UTF-16 代理对与 UTF-8 转换 ----
#include "Text/Utf16Surrogate.h"

// ---- 第 1924 批：UTF-8 码点边界工具 ----
#include "Text/Utf8Boundary.h"

// ---- 第 1925 批：禁用词屏蔽工具 ----
#include "Text/WordCensor.h"

// ---- 第 1926 批：Cookie 头全量键值解析 ----
#include "Net/CookieList.h"

// ---- 第 1927 批：HTTP Range 请求头解析 ----
#include "Net/HttpRangeHeader.h"

// ---- 第 1928 批：Content-Disposition 头解析 ----
#include "Net/ContentDisposition.h"

// ---- 第 1929 批：HTTP 日期与 Unix 时间戳转换 ----
#include "Net/HttpDateEpoch.h"

// ---- 第 1930 批：URL 路径点段规范化 ----
#include "Net/UrlPathNormalize.h"

// ---- 第 1931 批：低位优先位写入器 ----
#include "Serialization/BitWriterLite.h"

// ---- 第 1932 批：Quoted-Printable 编解码 ----
#include "Serialization/QuotedPrintableCodec.h"

// ---- 第 1933 批：UTF-16LE 编解码 ----
#include "Serialization/Utf16LeCodec.h"

// ---- 第 1934 批：XML 文本转义与反转义 ----
#include "Serialization/XmlEscapeCodec.h"

// ---- 第 1935 批：CSV 字段与行写入器 ----
#include "Serialization/CsvWriterLite.h"

// ---- 第 1936 批：键值分组编号工具 ----
#include "Data/GroupIndices.h"

// ---- 第 1937 批：区间离群值过滤工具 ----
#include "Data/OutlierFilter.h"

// ---- 第 1938 批：独热编码与解码 ----
#include "Data/OneHotEncoder.h"

// ---- 第 1939 批：蓄水池抽样与确定性洗牌 ----
#include "Data/ReservoirSampleKernels.h"

// ---- 第 1940 批：行号前缀格式化 ----
#include "IO/NumberedLines.h"

// ---- 第 1941 批：临时文件名生成与清洗 ----
#include "IO/TempNameGen.h"

// ---- 第 1942 批：PATH 风格路径列表拆分 ----
#include "IO/PathListSplitter.h"

// ---- 第 1943 批：时区偏移解析与格式化 ----
#include "Runtime/TimeZoneOffsetParse.h"

// ---- 第 1944 批：计时 tick 单位换算 ----
#include "Runtime/TickConverter.h"

// ---- 第 1945 批：整数区间列表解析 ----
#include "Runtime/RangeListParse.h"

// ---- 第 1946 批：样本概要统计工具 ----
#include "Diagnostics/SampleSummary.h"

// ---- 第 1947 批：耗时对数量化直方图 ----
#include "Diagnostics/DurationBuckets.h"

// ---- 第 1948 批：XTEA 64 位分组加解密 ----
#include "Cryptography/XteaBlock.h"

// ---- 第 1949 批：模运算工具 ----
#include "Cryptography/ModularArithmetic.h"

// ---- 第 1950 批：预处理指令行解析 ----
#include "CodeDom/PreprocessorDirective.h"

// ---- 第 1951 批：字节码指令字编解码 ----
#include "Scripting/BytecodeWord.h"

// ---- 第 2002 批：AppleDouble 资源分叉头解析 ----
#include "Formats/AppleDoubleHeader.h"

// ---- 第 2003 批：Apple 二进制 plist 头解析 ----
#include "Formats/BplistHeader.h"

// ---- 第 2004 批：Debian control 段落字段解析 ----
#include "Formats/DebControlParse.h"

// ---- 第 2005 批：Mach-O Universal 胖二进制头解析 ----
#include "Formats/FatMachOHeader.h"

// ---- 第 2006 批：LHA/LZH 归档头基础解析 ----
#include "Formats/LhaHeader.h"

// ---- 第 2007 批：Mach-O 加载命令基础解析 ----
#include "Formats/MachoLoadCommand.h"

// ---- 第 2008 批：iNES 卡带头解析 ----
#include "Formats/NesRomHeader.h"

// ---- 第 2009 批：PE 资源目录表解析 ----
#include "Formats/PeResourceDirectory.h"

// ---- 第 2010 批：UDF 卷描述符标签解析 ----
#include "Formats/UdfVolumeDescriptor.h"

// ---- 第 2011 批：ZIP 本地文件头解析 ----
#include "Formats/ZipLocalFileHeader.h"

// ---- 第 2012 批：驼峰命名分词工具 ----
#include "Text/CamelCaseSplit.h"

// ---- 第 2013 批：贪心按词换行排版工具 ----
#include "Text/LineWrapGreedy.h"

// ---- 第 2014 批：制表符按停靠位展开工具 ----
#include "Text/TabExpand.h"

// ---- 第 2015 批：ASCII 进度条与填充条渲染工具 ----
#include "Text/AsciiArtBar.h"

// ---- 第 2016 批：可读时长格式化工具 ----
#include "Text/ReadableDuration.h"

// ---- 第 2017 批：SQL LIKE 模式匹配工具 ----
#include "Text/SqlLikeMatch.h"

// ---- 第 2018 批：JSON \uXXXX 转义序列解码工具 ----
#include "Text/UnicodeEscapeDecode.h"

// ---- 第 2019 批：HTTP Via 代理链解析工具 ----
#include "Net/HttpViaParse.h"

// ---- 第 2020 批：SMTP 回复码与多行文本解析工具 ----
#include "Net/SmtpReplyParse.h"

// ---- 第 2021 批：URL authority 用户信息拆分工具 ----
#include "Net/UrlUserInfoSplit.h"

// ---- 第 2022 批：Accept-Language 质量值解析工具 ----
#include "Net/AcceptLanguageParse.h"

// ---- 第 2023 批：IPv6 字符串压缩与解析轻量工具 ----
#include "Net/Ipv6CompressLite.h"

// ---- 第 2024 批：MessagePack 头字节解码工具 ----
#include "Serialization/MsgPackHeadDecode.h"

// ---- 第 2025 批：JSON Pointer 转义与分段工具 ----
#include "Serialization/JsonPointerEscape.h"

// ---- 第 2026 批：UTF-32 与 UTF-8 互转工具 ----
#include "Serialization/Utf32Codec.h"

// ---- 第 2027 批：Base45 编解码工具（RFC 9285） ----
#include "Serialization/Base45Codec.h"

// ---- 第 2028 批：BER/DER 长度字段编解码工具 ----
#include "Serialization/TlvLengthCodec.h"

// ---- 第 2029 批：双类别交叉频数统计工具 ----
#include "Data/CrossTabCount.h"

// ---- 第 2030 批：均值标准差标准化工具 ----
#include "Data/ZScoreNorm.h"

// ---- 第 2031 批：卡方拟合优度统计量工具 ----
#include "Data/ChiSquareStats.h"

// ---- 第 2032 批：滑动窗口均值与极值工具 ----
#include "Data/MovingStats.h"

// ---- 第 2033 批：稀疏向量点积与合并工具 ----
#include "Data/SparseVectorOps.h"

// ---- 第 2034 批：原子写入临时路径生成工具 ----
#include "IO/AtomicTempPath.h"

// ---- 第 2035 批：文件大小可读格式化工具 ----
#include "IO/FileSizeFormat.h"

// ---- 第 2036 批：路径层级深度工具 ----
#include "IO/DirectoryDepth.h"

// ---- 第 2037 批：相对路径计算工具 ----
#include "IO/PathRelativeTo.h"

// ---- 第 2038 批：CPU 时间片格式化工具 ----
#include "Runtime/CpuTimeFormat.h"

// ---- 第 2039 批：有限次重试策略轻量工具 ----
#include "Runtime/RetryPolicyLite.h"

// ---- 第 2040 批：轻量命令行参数解析工具 ----
#include "Runtime/ParsedArgsLite.h"

// ---- 第 2041 批：日志模板归一化与哈希工具 ----
#include "Diagnostics/LogTemplateHash.h"

// ---- 第 2042 批：延迟分桶与分位数估算工具 ----
#include "Diagnostics/LatencyHistogram.h"

// ---- 第 2043 批：MurmurHash3 终结混合工具 ----
#include "Cryptography/MurmurFinalizerLite.h"

// ---- 第 2044 批：SipHash 单轮变换工具 ----
#include "Cryptography/SipRoundLite.h"

// ---- 第 2045 批：HMAC 密钥填充与掩码工具 ----
#include "Cryptography/HmacXorPad.h"

// ---- 第 2046 批：C++ 头文件引用关系提取工具 ----
#include "CodeDom/CppIncludeGraph.h"

// ---- 第 2047 批：宏参数列表拆分工具 ----
#include "CodeDom/MacroArgSplit.h"

// ---- 第 2048 批：XML 文档标签值提取工具 ----
#include "CodeDom/DocTagExtract.h"

// ---- 第 2049 批：脚本调用栈帧轻量工具 ----
#include "Scripting/StackFrameLite.h"

// ---- 第 2050 批：定容操作码分派表工具 ----
#include "Scripting/OpcodeDispatchTable.h"

// ---- 第 2051 批：无全排序 Top-K 选择工具 ----
#include "Algorithms/TopKSelection.h"

// ---- 第 1952 批：ASCII 字符分类批量扫描内核 ----
#include "Text/CharClassKernels.h"

// ---- 第 1953 批：行边界扫描与切片内核 ----
#include "Text/LineSliceKernels.h"

// ---- 第 1954 批：严格 UTF-8 校验与码点计数内核 ----
#include "Text/Utf8ValidateKernels.h"

// ---- 第 1955 批：ASCII 单词边界扫描内核 ----
#include "Text/WordScanKernels.h"

// ---- 第 1956 批：引号感知扫描与去引号内核 ----
#include "Text/QuoteScanKernels.h"

// ---- 第 1957 批：整数快速格式化与分组内核 ----
#include "Text/NumberFormatKernels.h"

// ---- 第 1958 批：转义序列扫描与还原内核 ----
#include "Text/EscapeScanKernels.h"

// ---- 第 1959 批：制表分列宽度计算与行排版内核 ----
#include "Text/ColumnLayoutKernels.h"

// ---- 第 1960 批：最大/最小子段和高性能内核 ----
#include "Algorithms/KadaneKernels.h"

// ---- 第 1961 批：有序双指针与原地分区内核 ----
#include "Algorithms/TwoPointerKernels.h"

// ---- 第 1962 批：异或前缀指纹与区间快速比对内核 ----
#include "Algorithms/PrefixHashKernels.h"

// ---- 第 1963 批：快速选择与分位数计算内核 ----
#include "Algorithms/HeapSelectKernels.h"

// ---- 第 1964 批：64 位位运算基础内核 ----
#include "Algorithms/BitTrickKernels.h"

// ---- 第 1965 批：三次反转原地旋转内核 ----
#include "Algorithms/RotateKernels.h"

// ---- 第 1966 批：游程编码与解码内核 ----
#include "Algorithms/RunLengthKernels.h"

// ---- 第 1967 批：闭区间合并与覆盖查询内核 ----
#include "Algorithms/IntervalKernels.h"

// ---- 第 1968 批：二维网格行列汇总与最大子矩形内核 ----
#include "Algorithms/GridScanKernels.h"

// ---- 第 1969 批：原地分区与枢轴切分内核 ----
#include "Algorithms/PartitionKernels.h"

// ---- 第 1970 批：有序扁平集合二分操作内核 ----
#include "Collections/FlatSetKernels.h"

// ---- 第 1971 批：定容环形队列批量操作内核 ----
#include "Collections/DenseQueueKernels.h"

// ---- 第 1972 批：64 位分块位集批量运算内核 ----
#include "Collections/BlockBitsetKernels.h"

// ---- 第 1973 批：定容开放寻址整型映射内核 ----
#include "Collections/SmallMapKernels.h"

// ---- 第 1974 批：定容双端优先堆内核 ----
#include "Collections/PriorityRingKernels.h"

// ---- 第 1975 批：空闲索引池复用内核 ----
#include "Collections/IndexPoolKernels.h"

// ---- 第 1976 批：LEB128 可变长整数流式内核 ----
#include "Serialization/VarintStreamKernels.h"

// ---- 第 1977 批：十六进制流式编解码内核 ----
#include "Serialization/HexStreamKernels.h"

// ---- 第 1978 批：查表驱动 CRC 计算内核 ----
#include "Serialization/CrcTableKernels.h"

// ---- 第 1979 批：JSON 词法快速跳过与计数内核 ----
#include "Serialization/JsonTokenKernels.h"

// ---- 第 1980 批：行优先表格列扫描统计内核 ----
#include "Data/ColumnScanKernels.h"

// ---- 第 1981 批：等宽分箱直方图与桶统计内核 ----
#include "Data/BucketStatsKernels.h"

// ---- 第 1982 批：矩阵转置与对称性检查内核 ----
#include "Data/MatrixTransposeKernels.h"

// ---- 第 1983 批：行位图打包与解包内核 ----
#include "Data/RowCodecsKernels.h"

// ---- 第 1984 批：HTTP 头名大小写不敏感查找内核 ----
#include "Net/HeaderMapKernels.h"

// ---- 第 1985 批：URL 组件百分号编解码内核 ----
#include "Net/UrlDecodeKernels.h"

// ---- 第 1986 批：IPv4 前缀掩码与归属判定内核 ----
#include "Net/IpPrefixKernels.h"

// ---- 第 1987 批：端口列表解析与匹配内核 ----
#include "Net/PortListKernels.h"

// ---- 第 1988 批：路径目录名与扩展名拆分内核 ----
#include "IO/PathSplitKernels.h"

// ---- 第 1989 批：换行风格统一与统计内核 ----
#include "IO/LineFeedKernels.h"

// ---- 第 1990 批：星号问号通配符匹配内核 ----
#include "IO/WildcardKernels.h"

// ---- 第 1991 批：字节缓冲扫描与区间复制内核 ----
#include "IO/BufferViewKernels.h"

// ---- 第 1992 批：时钟差值与耗时格式化内核 ----
#include "Runtime/ClockMathKernels.h"

// ---- 第 1993 批：指数退避与抖动调度内核 ----
#include "Runtime/SpinBackoffKernels.h"

// ---- 第 1994 批：布尔数组位图打包内核 ----
#include "Runtime/BitsetPackKernels.h"

// ---- 第 1995 批：定容键计数与 Top-K 统计内核 ----
#include "Diagnostics/TallyKernels.h"

// ---- 第 1996 批：滑动窗口指标环形缓冲内核 ----
#include "Diagnostics/RollingMetricKernels.h"

// ---- 第 1997 批：32/64 位雪崩混合与摘要内核 ----
#include "Cryptography/DigestMixKernels.h"

// ---- 第 1998 批：分块 Base64 流式编解码内核 ----
#include "Cryptography/Base64StreamKernels.h"

// ---- 第 1999 批：异或折叠与流式异或内核 ----
#include "Cryptography/XorFoldKernels.h"

// ---- 第 2000 批：C++ 标识符与关键字扫描内核 ----
#include "CodeDom/IdentifierScanKernels.h"

// ---- 第 2001 批：文件魔数快速识别内核 ----
#include "Formats/MagicScanKernels.h"
