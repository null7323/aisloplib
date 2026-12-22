# ASL 模块总览

ASL 由 54 个分域目录、60 个 API 模块与 2269 个 `ASL/` 头文件组成，全部 header-only。下表按目录名排序，
“头文件数”含子目录（如 `Net/Http`）；每个公开类型/方法的独立网页见 [逐符号目录](web/symbols/index.html)。

| 模块 | 头文件 | 职责 |
|---|---:|---|
| `ASL/Agent` | 20 | LLM 代理循环、提示词拼装、SSE 解析与工具调用协议 |
| `Algorithms` | 310 | 图论、字符串算法、平衡树、堆、近似检索等经典算法、BinarySearchLite、PrefixSumFast、SlidingWindowFast、SortedSetOpsFast、PartitionFast、EditDistanceFast、LcsFast、HistogramFast、TopKFast、SieveFast、MonotonicSearchFast、KadaneFast、MajorityFast、AnagramFast、RotateFast、PairSumFast、CountingSortFast、InversionCountFast、TransposeFast、NextPermutationFast、ConvexHullFast、MergeKFast、BitonicSearchFast、HeapSortFast、MatrixMultiplyFast、MedianOfTwoSortedFast、SubsequenceFast、LongestRunFast、NextGreaterFast、PrefixFunctionFast、ZFunctionFast、BitReverseFast、MaxProductSubarray、ThreeSumCount、DifferenceArray、SubsetSumBits、ModularExponent、SingleNumber、AbsentValue、DuplicateDetect、StockProfit、PeakElement、RotateRight、MergeSorted、KthSmallest、LongestRun、CombinationNext、PrefixXor、PalindromeCount、SortedInsertPosition、MaxSubarraySum、MinMaxPair、MovingAverage、UniqueInPlace、GcdLcm、IntPower、RangeSum、IsPrime、IsqrtLite、PopCountTable、ClzCtzFast、Log2FloorFast、DivModBatch、ModeCountFast、MatrixTransposeBlocked、FibonacciFast、ModInverseFast、SieveWheelFast、PrefixProductMod、RotateArrayFast、SqrtRemFast、TrailingOnesScan、BitReverseTable、MulDivWide、SaturatingMath、RangeMinQueryLite、PrefixMaxScan、TwoPassPartition、NthElementLite、RunLengthCountFast、SlidingMaxDeque、SumUInt64Fast、MinMaxPairScan、CountLessThanFast、LowerBoundBranchless、UpperBoundBranchless、BinarySearchLite、CopyOverlapFast、CompareBlocksFast、HashBlocksFast、XorBlocksFast、AddBlocksFast、MulAddBlocksFast、SumSquaresFast、VarianceOnePassFast、CrossCorrelationFast、MovingSumFast、MovingAverageFixed、PrefixXorScan、SuffixSumScan、ArgMinScan、ArgMaxScan、TopKSelect、MedianOfMediansLite、QuickSelectLite、InsertionSortSmall、ShellSortGaps、CombSortLite、BinaryInsertionSort、MergeSortedInPlace、CountingSortBytes、RadixSortU32Lite、BucketHistogram、StablePartitionLite、ThreeWayPartition、DutchFlagSort、HeapifyFast、SiftDownRange、KthSmallestHeap、GcdBulkFast、SparseIndexOfFast、FloatUlpCompare、TernarySearchLite、InterpolationSearchLite、ExponentialSearchFast、FibonacciSearchLite、JumpSearchLite、SentinelLinearSearch、UnionFindFast、FenwickTreeLite、SegmentTreeLite、MinQueueFast、AbsArrayFast、NegateArrayFast、SignMaskBuild、CountSignChanges、CompressSignsFast、NibblePackFast、NibbleUnpackFast、BitInterleaveFast、BitDeinterleaveFast、MortonEncodeFast、MortonDecodeFast、GrayEncodeFast、GrayDecodeFast、BitRotateBlocks、ParityFoldFast、XorShiftFast、PcgNextFast、XoshiroNextFast、Murmur3MixFast、SipRoundFast、RollingHashFast、ZobristHashFast、SumOfSquaresDiff、MeanAbsoluteDiff、RmsFast、PeakDetectFast、ZeroCrossingCount、EnvelopeFollowFast、QuantizeFast、LinearToDbFast、StereoMixFast、FadeGainFast、MatrixTraceFast、MatrixAddFast、MatrixScaleFast、MatrixRowSumFast、MatrixColSumFast、MatrixNormFast、MatrixTransposeInPlace、DistanceSqFast、BoundingBoxScan、TriangleAreaFast、PerpendicularDistance、BezierEvalFast、LerpBlocks、SmoothstepBlocks、EaseInOutFast、HammingDistanceFast、ReverseBitsFast、SwapEndianBlocks、BitSpreadFast、BitGatherFast、NextPowerOfTwoFast、AlignUpFast、AlignDownFast、ModPow2Fast、MulShiftFast、FixedPointMulFast、BcdEncodeFast、BcdDecodeFast、Fletcher16Fast、Fletcher32Fast、Adler32CombineFast、XorChecksumFast、SwapNibblesFast、BitPlaneExtract、BitPlaneInsert、Rgb565ToRgb888、Rgb888ToRgb565、RgbaPremultiplyFast、AlphaBlendFast、YuvToRgbFast、RgbToYuvFast、LumaFast、ContrastStretch、ThresholdFast、HistogramCdfFast、BoxBlurRowFast、SobelMagnitudeFast、BilinearSampleFast、NearestSampleFast、WrapIndexFast、ClampIndexFast、ReflectIndexFast、WindowHammingFast、WindowHannFast、GoertzelFast、DftMagFast、ResampleLinearFast、DownsampleAverageFast、UpsampleLinearFast、MixdownMonoFast、InterleaveChannelsFast、DeinterleaveChannelsFast、SoftClipFast、DitherFast、DbToLinearFast |
| `ASL/Bioinformatics` | 6 | 序列比对、k-mer 与生物信息基础结构 |
| `ASL/Buffers` | 26 | 环形缓冲、位流、内存池与零拷贝缓冲视图、ByteWriterFast、ByteReaderFast、BytePatternFast、BufferDiffFast、ByteSwapFast、BufferRepeatFast |
| `ASL/Caching` | 6 | LRU/LFU、TTL 缓存与缓存统计 |
| `ASL/Channels` | 3 | 生产者-消费者通道与背压 |
| `CodeDom` | 44 | 代码模型、C#/SQL/proto/TypeScript 代码生成、表达式编译与 UI 标记文档、GoEmitter、RustEmitter、PythonEmitter、JavaEmitter、CHeaderEmitter、JsonSchemaEmitter、GraphQlEmitter、OpenApiEmitter、MermaidEmitter、MarkdownDocEmitter、CodeIdentifierFast、IndentWriterFast、CommentStripFast、SourceLineTableFast、EmitterBufferFast、BlankLineFast、TypeRefFormatFast、CodeNamespaceFast、EscapeIdentifierFast、IndentStackFast、CodeBuilderFast、DiagnosticFormatFast、ExpressionDepthFast、GeneratedFileMapFast、CodeRegionFast、IncludeGuardFast、KeywordFast、DocCommentWrap、StringLiteral、LineNumberDirective、CommentHeaderFormat、UsingDirectiveSort、NamespaceDepth、VerbatimStringEscape、BraceBalanceCheck、IdentifierValidate、StripLineComment、CamelToSnake |
| `Collections` | 145 | List/Dictionary/HashSet/Tree、GapBuffer 批量编辑等容器与视图、SortFast、BitBlitFast、RingBufferFast、BinaryHeapFast、BitSetIterFast、HashIndexFast、BitFieldFast、IntervalMergeFast、StaticBitVectorFast、OrderStatisticFast、BitSetScanFast、SortedArrayOpsFast、MedianTrackerFast、LruIndexFast、DeadlineQueueFast、FreeIndexPool、RingAverage、SmallOrderedSet、BlockRangeSum、RangeCompressor、BucketCounter、BoundedStack、IntValueIndex、FreeSlotBitset、RoundRobinSelector、SlidingWindowMin、MergeAdjacentRanges、PriorityBucketQueue、FlattenIndex、BitsetCount、RingShiftBytes、WindowRanges、ConsecutiveGroups、PartitionIndex、ByteHistogram、BitsetRangeOps、RingIndex、BinaryHeapOps、BitCountWordsFast、NextSetBitFast、SiftHoleFast、BinarySearchBounds、InsertionSortLite、SmallMapLinear、BitSetUnionFast、RankIndexFast、HeapPushPopFast、DedupAdjacentFast、RangeAccumulateFast、CircularShiftLite |
| `ASL/ComponentModel` | 6 | 属性描述符、类型转换与组件容器 |
| `ASL/Compression` | 27 | Deflate/LZ/Huffman/Reed-Solomon/LZF（含快速解压路径）等压缩与纠错、PackBitsFast、LzssFast、DeltaVarintFast、BitStreamFast、MtfFast、Adler32Fast、GolombRiceFast、RunLengthFast、ZigZagFast、BitPackingWidthFast、FrequencyNormalizeFast、HuffmanTableFast、VarintBulkEncode、DeltaZigZagBulk |
| `ASL/Configuration` | 5 | 配置项、环境覆盖与分层读取、IniScanFast、EnvExpandFast、SettingMergeFast |
| `ASL/Core` | 28 | 类型定义、Delegate、异常、TypeToken 等基础设施 |
| `Cryptography` | 60 | 哈希、HMAC、对称/非对称、X.509、TLS 原语与查表 Base64、Crc32Fast、Crc64Fast、Crc16Fast、Crc8Fast、FnvHashFast、Base32Crockford、SdbmHash、Djb2Hash、JenkinsOneAtATime、Fnv1a32、Crc8、XorFold32、XorMaskApply、LuhnCheck、HexNibbleDecode、Mix32、RotateBits、ParityCheck、XorBytesFast、Crc32Combine、CtCompareBytes、Fnv1a64Fast、Mix64、Crc16CcittFast、Crc8TableFast |
| `Data` | 27 | 数据集、表与轻量 ORM 结构、CsvScanFast、CsvEscapeFast、DecimalFormatFast、TableColumnFast、TableSortFast、ScaledDecimalFast、BoolParseFast、CellAddressFast、FixedWidthFast、SliceSpecFast、RankStats、MaskText、RowWindow、ColumnStats、TableTranspose、MaskRows、DatasetSplit、TableDedup、ColumnFilter、HistogramBins、MostFrequent、RowMaskApply、TableColumnCount、RowSum、ColumnMean、DeterministicShuffle、RowMean、ColumnMinMax |
| `Diagnostics` | 33 | 日志、断言、代码分析、性能计数器与追踪、ThroughputStatsFast、EmaMeterFast、LogSeverity、StatusSummary、CounterSnapshot、TagFilter、LogSampler、MetricSummary、TraceIdFormat、SeverityThreshold、LogLevelName、PercentileRank、RateFromCounts、LogLevelParse、MetricDelta、HistogramBucketIndex、EwmaFast、SampleDownFast、PercentileFromSorted |
| `ASL/Drawing` | 23 | 颜色、几何、渐变、位图与字体度量 |
| `ASL/Dynamic` | 10 | 动态调用与运行时派发、DynamicQuery、DynamicDiff、DynamicTemplate、VariantJson、VariantFormat、DynamicCoercion、DynamicPathFast、VariantKeyFast、NumericCoerceFast、VariantMergeFast、VariantHashFast、VariantCompareFast |
| `ASL/Emulation` | 34 | x86/ARM/CHIP-8/WASM 等指令解释与反汇编、Chip8Disassembler、WasmSectionParser |
| `Formats` | 453 | JSON/XML/CSV/归档/条码/Markdown/PDF/SemVer/QR/种子/MIME/JSON5/JSONL/netrc/robots/HAR/CUE/Mbox/yEnc/uuencode/QIF/GEDCOM/EDIFACT/GeoJSON/GPX/OPML/XBEL/pcapng/netstring/VDF/N-Triples/WKT/JUnit/SARIF/PLS/XSPF/KML/LRC/Base32/Base58/Base85/IntelHex/S-record/PLY/MTL/S-expression/HL7/Netpbm/syslog/Base91/ARFF/VCD /NMEA 0183 语句 /Apple ICNS 图标容器 /HLS M3U8 播放列表 /CPIO newc 归档 /Unix ar 归档 /FASTQ 测序 reads /FASTA 生物序列 /BibTeX 文献库 /WARC 网络归档 /DNS zone 文件 /XDG Desktop Entry /systemd unit 配置 /Nginx 配置 /SGF 棋谱树 /PGN 棋谱 /EDN 数据格式 /OpenSSH 配置 /Git 配置 /crontab 计划任务 /VMware VMX 配置 /hosts 主机映射 /fstab 挂载表 /Newick 系统发育树 /Clustal 多序列比对 /VCF 变异文件 /GFF3 基因组注释 /resolv.conf 读写 /NFS exports 导出表 /LDIF 目录交换格式 /RDF Turtle /Graphviz DOT 图描述 /AIFF 音频容器 /PDB 蛋白质坐标 /FIX 协议消息 /X12 EDI 交换文件 /EditorConfig /sysctl.conf 配置 /logrotate 配置 /Apache HTTP 配置 /sudoers 配置 /sitemap.xml 站点地图 /.gitignore 规则 /Makefile /FITS 头卡 /BED 基因组区间 /PHYLIP 顺序比对 /SFZ 采样器配置 /Org-mode 大纲 /TSV 表格 /UBJSON 通用二进制 JSON /Sun/NeXT AU 音频容器 /Sun Raster 图像 /Khronos Texture 1 容器 /SoundFont 2 音色库 /MQTT 3.1.1 控制报文 /LDAP 搜索过滤器 /RFC 5545 RRULE 重复规则 /RFC 5322 电子邮件消息 /STUN 消息 /DNS 线格式报文 /IPv4 数据包 /Windows .reg 注册表导出 /QOI 无损图像编解码 /Mach-O / Fat 二进制 /Truevision TGA 图像 /GIF87a/89a 图像与 LZW /Windows BMP 图像 /RIFF / RIFX 通用块容器 /SemVer 版本范围匹配 /RIFF WAVE 音频 /ICO / CUR 图标容器 /ZSoft PCX 图像 /BDF 位图字体 /Adobe Font Metrics 字体度量 /Windows PE/COFF 可执行文件头 /COFF 目标文件 /SQLite 3 数据库文件头 /TIFF / EXIF IFD /JPEG 标记段 /PNG 块容器 /ZIP 存储归档 /ICMPv4 报文 /以太网帧与 MAC 地址 /ARP 报文 /TFTP 报文 /DHCPv4 报文 /Diameter 消息 /BGP-4 消息 /TCP 段 /NetFlow v5 导出包 /SWIFT MT940 对账单 /ESRI Shapefile /OpenStreetMap XML /SPICE 电路网表 /Gerber RS-274X 光绘文件 /Java .class 文件 /Android DEX 文件头 /FEN 棋局位置 /Tiled TMX 地图 等格式读写、FileSignatureFast、KvLine、CsvDelimiterDetect、IniSectionParse、KeyEqualsValue、EnvLineParse、HostsLineParse、CsvRecordCount、SemverBump、GenBankFlat、SwissProtFlat、AtomFeed、Rss20Feed、EpubOpf、SvgPathData、DxfLite、Gcode、ProtoTextFormat、RpmHeader、LnkShortcut、AmqpFrame、DicomTag、ManifestJar、CmakeLists、PkgConfigFile、HclLite、DockerfileInstr、GitAttributes、KnownHosts、NpmPackageJson、MavenPom、SlnProject、VcxprojFile、OggOpus、Mp4BoxTree、AdtsAac、WebpImage、JxlCodestream、AvifContainer、ZstdFrame、XzStream、Bzip2Header、LzmaAlone、SevenZipHeader、RarHeader、CabHeader、Iso9660、SquashFsSuper、Ext4Superblock、NtfsBootSector、FatBootSector、GptHeader、MbrPartition、TarPax、Zip64、PdfXref、WasmModuleHeader、JsonWebKey、JsoncStrip、JsonFeed、DashManifest、GoModFile、GradleDependencies、BazelBuildFile、NinjaBuildFile、MesonBuildFile、HtaccessRules、SecurityTxt、SpfRecord、DmarcRecord、TelUri、GeoUri、MagnetLink、DataUri、JwtClaims、YamlFrontMatter、LatexCommand、SqlMigrationName、KeepChangelog、ConventionalCommit、CronNextRun、Iso8601Period、Rfc3339Time、SmpteTimecode、MidiTempo、SbvSubtitles、ApngChunks、Av1Sequence、Vp9Frame、H264Nal、MatroskaVint、IffChunk、CafChunk、OggVorbis、FlacFrame、SshPublicKey、PgpArmor、OidRegistry、CsvColumnType、MarkdownTable、MarkdownTaskList、MarkdownHeadingTree、MarkdownLinkRef、MarkdownCodeFence、MarkdownFootnote、MarkdownBlockQuote、WebAppManifest、NuspecManifest、CborDiagnostic、CssStylesheetMini、IcalendarRrule、VcardContact、AssSubtitles、WebvttSubtitles、PlaylistM3u、PlsTrackList、AsxPlaylist、RssAtomFeed、OpmlOutlineParser、HumansTxt、AdsTxt、NetscapeCookies、WarcHeaderRecord、HarArchive、HlsPlaylist、OpenGraphTags、Id3v2Tag、VorbisComment、GltfJson、ColladaXml、X3dScene、PcapGlobalHeader、PcapngBlock、ElfHeader、MachOHeader、TarHeader、CpioHeaderParser、Zip64Extra、GzipHeader、XzHeader、ZstdFrameHeader、Lz4FrameHeader、BrotliStreamHeader、IsoBmffBox、WavRiffChunk、AiffChunk、AuFileHeader、MidiFileHeader、ModTrackerHeader、FlacMetadataBlock、DicomHeader、PnmHeader、BmpFileHeader、TgaFileHeader、IcoHeader、WebpChunk、JpegMarkerSegment、GifHeader、PropertiesFile、WavPackHeader、MonkeyAudioHeader、S3mModule、XmModule、JsonLdItem、MicrodataItem、SrtTimes、YamlDump、TomlTable、Id3v1Tag、MpegAudioFrame、OpusHeadParser、SpeexHeader、AmrHeader、VocHeader、SgiImageParser、XbmImage、RadianceHdr、FarbfeldImageParser、DpxHeader、OpenExrHeader、Jbig2Header、Jp2Codestream、AviHeader、OgvPage、TtmlSubtitles、MusicXmlScore、AbcNotation、ChordProFile、TcxActivity、FitFile、MarcRecord、ModsXml、DublinCoreXml、RisCitation、EndNoteEnw、CslJson、ComicInfoXml、MultipartFormData、MimeEncodedWord、SetCookieHeader、WwwAuthenticateHeader、LinkHeader、AcceptHeader、UserAgentParse、CidrRange、NanoidGen、UlidGen、KsuidParse、Bech32Address、EthereumAddress、TorOnionAddress、Ed2kLink、GopherUrl、XmppJid、LdapDn、SpdxLicense、CycloneDxJson、PurlSpec、CpeName、SwiftMt103、Iso20022Header、IsinCode、CusipCode、SedolCode、LeiCode、MicCode、FigiCode、BicCode、Icd10Code、LoincCode、GeohashCode、OpenLocationCode、WktGeometry、ShapefileHeader、GeoTiffTag、EsriPrjText、Woff2Header、OpenTypeTable、ArjHeader、BgpAttributePath、OspfHeader、VrrpHeader、Icmpv6Header、PtpTimestamp、RadiusAttributeValue、MysqlPacket、PostgresStartup、MemcachedFrame、OciManifest、DockerManifestList、MqttTopicMatch、AmqpProtocolHeader、StompFrame、QuicVarintCodec、FitsCardImage、NetcdfHeader、Hdf5Signature、PdbHeader、CifHeader、Gff3Record、NcxToc、SamHeader、NewickTree、IiifManifest、HtmlMetaTags、SitemapUrlSet、JsonFeedDoc、SvgViewBox、CpeMatch |
| `ASL/Geometry` | 6 | 二维/三维几何与碰撞 |
| `ASL/Globalization` | 17 | 区域、文化、日期格式与本地化 |
| `ASL/Graphics` | 64 | D3D11/12、OpenGL、Vulkan、Metal 后端与资源管理 |
| `ASL/Gui` | 66 | 控件、布局、XAML、主题、绑定、输入与渲染表面 |
| `ASL/Hardware` | 20 | CPU/GPU/设备枚举、传感器与硬件信息 |
| `IO` | 67 | 文件、目录、流、内存映射、文件锁与隔离存储、PathNormalizeFast、ByteSizeFormatFast、PathTreeFast、FileNameSanitizeFast、LineAccumulator、PathCommonRoot、LineEndingStyle、PathSegments、FileExtensionLower、LinePrefix、PathDepth、ParentSegment、LineEndingNormalize、FileNameStem、ByteSizeAlign、PathExtension、StripTrailingSlash、FileExtIs、PathIsAbsoluteLite、PathNormalizeSlashes、FileNameOnly、PathSegmentScan、ExtensionLookup、PathCompareFast、FileNameHashFast |
| `ASL/Imaging` | 25 | 图像编解码、滤镜、缩放与颜色空间 |
| `ASL/Internal` | 1 | （待补充） |
| `ASL/Linq` | 4 | 惰性序列、查询组合子 |
| `ASL/MachineLearning` | 29 | 神经网络、聚类、回归与序列化 |
| `ASL/Mathematics` | 100 | 线性代数、数值分析、统计、信号与优化 |
| `ASL/Media` | 4 | 音频/视频容器与帧处理 |
| `ASL/Memory` | 14 | 分配器、智能指针、Arena、对象池与内联小缓冲、ArenaFast、BlockPoolFast、FreeListFast |
| `ASL/Microsoft` | 1 | Win32/COM 兼容层 |
| `Net` | 110 | HTTP/1.1、HTTP/2、WebSocket、路由/中间件/头扫描/查询串、SSE、JSON-RPC、DNS、SMTP 等、UrlCodecFast、CookieParseFast、Ipv4ParseFast、Ipv6TextFast、QueryStringFast、HttpStatusFast、HeaderTableFast、StatusLineFast、ChunkedFrameFast、Base64UrlFast、HostPortFast、PortRangeFast、MediaTypeFast、BasicAuthFast、UrlPathJoinFast、HttpMethodTable、HostnameMatch、QueryStringBuilder、HttpETag、HttpLanguage、UrlHostExtract、HttpCacheControl、HttpBearer、HttpForwardedFor、HostLabelValidate、ContentTypeParse、UrlPortNormalize、Ipv4CidrMatch、HttpRequestLine、CookieParse、HttpStatusClass、UrlQueryHasKey、HttpVersionParse、Ipv6BracketStrip、HostPortSplit、HttpFieldSplit、UrlPercentDecode、HeaderNameLookup、HttpMethodClassify、UrlSchemeScan、HttpDateParseFast、QueryKeyScan、HostHeaderScan、StatusLineSplit |
| `ASL/Network` | 10 | 套接字、地址、接口与抓包 |
| `ASL/Numerics` | 52 | 大整数、定点/浮点、矩阵与多项式 |
| `ASL/OSLibrary` | 29 | Windows 系统 API 封装（注册表、服务、进程、证书、键鼠、窗口） |
| `ASL/Reactive` | 4 | 可观察序列与操作符 |
| `ASL/Reflection` | 10 | 类型信息、成员访问与序列化反射 |
| `ASL/Resources` | 2 | 资源字典与本地化资源 |
| `ASL/ReverseEngineering` | 10 | PE/ELF/COFF 解析、DWARF 行号表、字符串提取与反汇编辅助 |
| `Runtime` | 40 | 运行时宿主、模块加载与调用约定、IdDecodeFast、GuidTextFast、LockFreeRingFast、DottedVersionFast、TimeSpanText、Backoff、ByteOrderText、StringHashCombine、TokenBucket、SequenceId、BackoffDelay、HexTimestamp、VersionCompareLite、FormatMillis、LeapYearCheck、DurationParseLite、ByteSwapLite、ClockTickConvert、ByteOrderDetect、IdHashFast |
| `Scripting` | 44 | JS/TS/Lua/Brainfuck/Scheme/Forth 前端、栈式/寄存器 VM、WASM 与宿主互操作、ScriptSourceMap、ScriptDiagnosticFormatter、ScriptRepl、ScriptModuleCache、ScriptTemplate、ScriptAssert、ScriptBenchmark、ScriptBatchRunner、BytecodeDiff、ScriptValueFormatter、RegisterOptimizer、ScriptSession、BytecodeWalkFast、StackFrameFast、RegisterSlotFast、JumpPatchFast、ScriptOperandFast、StringInternFast、BytecodeVerifyFast、ReadyQueueFast、DebugLineMapFast、InstructionOffsetFast、BreakpointSet、ExecutionBudget、ScriptConstantPool、RegisterNameFormat、IntLiteralParse |
| `ASL/Security` | 10 | 凭据、权限、令牌与安全策略 |
| `Serialization` | 39 | 二进制/文本序列化框架、JSON 只读扫描与版本兼容、VarintFast、JsonNumberFast、HexDumpFast、JsonValidateFast、JsonPointerFast、Leb128Fast、BinaryRecordFast、Base62、JsonUnescape、Base64LineWrap、BitFlagText、IntArrayCodec、HexInt、Utf8CodePointWriter、QuotedStringList、ZigZagCodec、HexDumpLine、TlvEncode、CsvFieldEscape、VarintDecode、CsvLineSplit、UInt16BigEndian、BoolTextParse、LengthPrefixedString、UInt32BigEndian、HexDecodeBytes、Utf8SequenceLength、VarintSizeTable、VarintZigZagFast、HexParseFast、Utf8EncodeTable、Base64DecodeTable |
| `ASL/ServiceProcess` | 2 | Windows 服务与进程托管 |
| `ASL/SignalProcessing` | 15 | FFT、滤波器、窗函数与重采样 |
| `Text` | 114 | 字符串、编码、正则、Unicode、BMH 搜索、行号索引、TextRank 加速与词干缓存、TrimFast、WhitespaceSplitFast、NumberParseFast、LineEndingNormalizeFast、CharClassFast、TrimSetFast、SplitAnyFast、Utf8ValidatorFast、Utf16AsciiFast、WordWrapFast、LineScanFast、EscapeHtmlFast、PaddingFast、TokenScanFast、CharFrequencyFast、AffixFast、XmlEscapeFast、Utf8PositionFast、GlobMatchFast、AsciiTransformFast、WordMetricsFast、ReplaceAllFast、BomFast、JoinFast、LineDiffFast、AnsiStripFast、Base36Fast、Utf8TruncateFast、ShellQuoteFast、SqueezeSpacesFast、HtmlTagStripFast、CharsetNameFast、OrdinalFormat、HexColor、TrimQuotes、SentenceCase、WordFrequency、TitleCase、AcronymFormat、ReverseWords、BracketBalance、CaesarRot13、AsciiCaseFold、IndentBlock、LineColumnMap、PunctuationStrip、RunLengthEncode、QuoteAwareSplit、SnakeToCamel、SubsequenceMatch、AsciiWordCount、CollapseWhitespace、LineReverse、EllipsisMiddle、KebabCase、SwapCase、ContainsIgnoreCase、StripAffix、AlternatingCase、PadLeft、CountChar、EscapeBackslash、AsciiLowerTable、WhitespaceMaskScan、HexEncodeTable、DecimalPairTable、SpaceCollapseScan、DelimiterScan、NewlineCountScan、AsciiDigitTable、CharFrequencyScan、WordBoundaryScan、LineStartsScan、QuoteScanFast、CommonPrefixScan、SuffixMatchScan、ReverseWordsFast、TrimWhitespaceFast、TabExpandFast、EscapeCountFast、Utf8ValidatorFast、Utf8LengthFast、BracketDepthScan、IndentProfileScan、CaseFoldHashFast、WordCountFast、SentenceSplitFast、HexDumpTextFast |
| `ASL/Threading` | 32 | 线程池、任务、锁、原子与并发容器 |
| `ASL/Time` | 18 | 时间点、时长、时区、日历与 Cron |
| `ASL/Timers` | 5 | 定时器、调度与节流 |
| `ASL/Transactions` | 4 | 事务、补偿与作用域 |
| `ASL/Xml` | 10 | XML 解析、XPath 与序列化 |

## API 参考

本地文档生成工具扫描全部头文件（`ASL/` 与 `Extension/`）的 XML 注释，
为每个类型、方法、自由函数、公开字段与枚举值生成条目（摘要、参数、返回值、说明），输出：

- [API 参考总索引](ApiReference.md)：模块/头文件/符号数量与文档覆盖率；
- `api/<模块>.md`：每个模块一页（上方“API 参考”分组内可直接浏览）；
- `api/undocumented.md`：尚未补充 XML 注释的符号清单（持续收敛）。

文档覆盖率目前为 **100%**（42 077 个符号全部已文档化）；`build.sh check` 以
`--max-undocumented=0` 作为硬闸口，新增公共符号必须同时补上 XML 注释。

## 常用入口

- `ASL/ASL.h`：全量聚合头（编译期开销最大，适合示例/工具）。
- `ASL/Core/Core.h`、`ASL/Mathematics/Mathematics.h` 等分域聚合头：按需包含，前端时间显著更低。
- `ASL/Gui/GuiXaml.h`：GUI + XAML 一站式入口。

## 依赖方向

```
Core / Memory / Collections / Text
        ↓
IO / Net / Threading / Time / Serialization
        ↓
Drawing / Imaging / Graphics
        ↓
Gui（控件、布局、XAML、主题）
        ↓
Scripting（VM、语言前端、宿主绑定）
```

上层可以依赖下层，反向依赖通过回调/接口（如 GUI 的 `IGuiRenderBackend`）解耦。
