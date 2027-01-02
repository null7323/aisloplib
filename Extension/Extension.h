#pragma once

// ============================================================================
//  Extension/Extension.h
//  ASL 扩展模块汇总头
//
//  目录与命名空间
//  --------------------------------------------------------------------------
//  Extension/ 只是**物理上的分组**：放的是不属于 .NET BCL 对齐范畴、
//  但写工具/服务时很常用的补充能力。命名空间按功能正常命名，
//  **不带 Extension 这一层**：
//
//      ASL::Cli                    ArgumentParser      命令行解析
//      ASL::Configuration          EnvironmentFile     .env 文件解析与变量展开
//      ASL::Configuration          ConfigProfile       分层配置合并 / 插值 / 差异
//      ASL::Configuration          FeatureFlags        特性开关与确定性分桶
//      ASL::Diagnostics            StopwatchScope      RAII 作用域计时
//      ASL::Diagnostics            HealthCheckRegistry 健康检查注册与聚合
//      ASL::Formats::Csv           CsvReader/Writer    RFC 4180 CSV
//      ASL::Formats::Ini           IniDocument         INI 配置读写
//      ASL::Formats::JsonLines     JsonLines/Writer    NDJSON 校验与流式写入
//      ASL::Serialization          JsonPointer /       RFC 6901 指针与
//                                  JsonPatch           RFC 6902 Patch
//      ASL::IO                     GlobPattern         路径通配符
//      ASL::Net::Http             HttpRouteTable      按方法分表的 HTTP 路由（404/405）
//      ASL::IO                     PathRouteTable      多模式路由（glob + 路径模板，
//                                                      按 specificity 排序）
//      ASL::Net                    UriTemplate         RFC 6570 URI 模板展开
//      ASL::Net                    QueryString         查询串编解码与构造
//      ASL::Net::Http             AuthenticationChallenge WWW-Authenticate / Proxy-Authenticate 解析
//      ASL::Text                   StringMetrics       编辑距离 / 相似度
//      ASL::Text                   TextDiff            行级差异与 unified diff
//      ASL::Text                   Trie                字节前缀树
//      ASL::Text                   StringTemplate      轻量变量模板渲染
//      ASL::Text                   TextWrapper         CJK 宽度感知排版
//                                                      （宽度表委托本体 DisplayWidth）
//      ASL::Text                   SecretMask          邮箱/手机/证件脱敏
//      ASL::Utility                ScopeGuard / Ulid   RAII 守卫与可排序 ID
//      ASL::Utility                LruCache            LRU 缓存（O(1) 访问与淘汰）
//      ASL::Utility                CircuitBreaker      三态熔断器
//      ASL::Utility                CronSchedule        cron 表达式与下次触发时间
//      ASL::Utility                RetryPolicy         指数退避重试
//      ASL::Utility                SemanticVersion     semver 2.0.0 解析与比较
//      ASL::Utility                TextTable           文本表格渲染
//      ASL::Utility                Money               Decimal 货币金额与分摊
//      ASL::Utility                PageRequest /       分页请求、切片与游标
//                                  PageResult / Page
//      ASL::Utility                TokenBucket         令牌桶限流
//      ASL::Utility                Signal / EventBus   类型化信号槽与事件总线
//      ASL::Utility                Validator          流式规则校验
//      ASL::Utility                VersionRange        semver 范围约束
//      ASL::Utility                StateMachine        有限状态机（守卫/动作）
//      ASL::Utility                Humanize            字节/时长/数量/相对时间
//      ASL::Utility                ExpressionEvaluator 字符串表达式解析与求值
//      ASL::Utility                UnitConverter       单位换算、量纲与前缀
//      ASL::Time                   RecurrenceRule      iCalendar RRULE 重复规则
//      ASL::Text                   InvertedIndex       倒排索引与 BM25 / TF-IDF 检索
//      ASL::Diagnostics            ProgressReporter    进度 / 速率 / ETA（注入时钟）
//      ASL::Drawing                ColorSpaces         HSL/HSV/Hex 与 WCAG 对比度
//      ASL::Text                   Slug                URL 别名与拉丁转写
//      ASL::Text                   CaseConverter       标识符命名风格转换
//      ASL::Text                   Diff3               三方合并与冲突块
//      ASL::Drawing                AccessiblePalette   由品牌色生成达标配色
//      ASL::Text                   Markdown            Markdown 片段与表格
//      ASL::Text                   WordDiff            词级差异与 HTML 渲染
//      ASL::Text                   AhoCorasick         多模式匹配（AC 自动机）
//      ASL::Serialization          JsonDiff            JSON 结构差异与 Patch 生成
//      ASL::Diagnostics            ProgressGroup       多任务加权进度
//      ASL::Text                   UnifiedPatch        应用 unified diff
//      ASL::Drawing                ThemeExport         配色导出为 CSS / JSON
//      ASL::Utility                NumberWords         金额中文大写与英文数字
//      ASL::Utility                LfuCache            LFU + 同频次 LRU 缓存
//      ASL::Utility                UuidV7              RFC 9562 时间有序 UUID
//                                                      （官方向量 / 单调生成器）
//
//  数学学科相关能力已全部上移到 ASL/Mathematics/，命名空间统一
//  ASL::Mathematics，由 ASL/ASL.h 提供：概率草图 / 区间集 / 流式统计 /
//  图算法 / 一致性哈希环 / 概率抽样。Extension/ 只保留工程侧的通用组件
//  （格式、CLI、网络串、文本、状态机、缓存、调度、事件与校验）。
//
//  目录结构（头文件按功能分入子文件夹，根级只保留本汇总头）
//  --------------------------------------------------------------------------
//      Cli/            命令行解析
//      Configuration/  分层配置、.env、特性开关
//      Formats/        CSV / INI / JSON Lines / JSON Pointer / JSON Diff / Gorilla 时序压缩
//      Text/           文本差异、模板、分词、索引、脱敏、排版、Slug 等
//      Net/            HTTP 路由、路径路由、查询串、URI 模板
//      IO/             路径通配符
//      Drawing/        色彩空间、无障碍配色、主题导出
//      Time/           cron 表达式、iCalendar RRULE
//      Diagnostics/    健康检查、进度报告、作用域计时
//      Utility/        缓存、熔断、重试、限流、校验、状态机、ID、单位等
//
//  子目录内的头文件之间用同级相对路径互相引用；引用本体一律写
//  "../../ASL/..."。命名空间按功能正常命名，不带 Extension 这一层，
//  因此 `using namespace ASL::Cli;` 即可直接使用。这些头不进入 ASL/ASL.h，
//  ASL/ 目录保持可独立分发，扩展按需单独包含：
//
//      #include "Extension/Extension.h"
//      #include "ASL/ASL.h"
//
//  所有模块都是 header-only，只依赖 ASL 本体与 C++20 标准库。
// ============================================================================

// ---- Agent ----
#include "Agent/Agent.h"

// ---- Cli ----
#include "Cli/ArgumentParser.h"

// ---- Configuration ----
#include "Configuration/ConfigProfile.h"
#include "Configuration/EnvFile.h"
#include "Configuration/FeatureFlags.h"

// ---- Formats ----
#include "Formats/Csv.h"
#include "Formats/Gorilla.h"
#include "Formats/Ini.h"
#include "Formats/JsonDiff.h"
#include "Formats/JsonPath.h"
#include "Formats/JsonLines.h"
#include "Formats/JsonMergePatch.h"
#include "Formats/JsonPointer.h"

// ---- Text ----
#include "Text/AhoCorasick.h"
#include "Text/CaseConverter.h"
#include "Text/Diff3.h"
#include "Text/InvertedIndex.h"
#include "Text/Markdown.h"
#include "Text/SecretMask.h"
#include "Text/Slug.h"
#include "Text/StringDistance.h"
#include "Text/StringTemplate.h"
#include "Text/TextDiff.h"
#include "Text/TextWrap.h"
#include "Text/Tokenizer.h"
#include "Text/Trie.h"
#include "Text/UnifiedPatch.h"
#include "Text/WordDiff.h"

// ---- Net ----
#include "Net/Http/AuthenticationChallenges.h"
#include "Net/Http/LinkHeader.h"
#include "Net/HttpRouteTable.h"
#include "Net/PathRouteTable.h"
#include "Net/QueryString.h"
#include "Net/UriTemplate.h"

// ---- IO ----
#include "IO/Glob.h"

// ---- Drawing ----
#include "Drawing/AccessiblePalette.h"
#include "Drawing/ColorSpaces.h"
#include "Drawing/ThemeExport.h"

// ---- Time ----
#include "Time/CronSchedule.h"
#include "Time/RecurrenceRule.h"

// ---- Diagnostics ----
#include "Diagnostics/HealthCheck.h"
#include "Diagnostics/ProgressGroup.h"
#include "Diagnostics/ProgressReporter.h"
#include "Diagnostics/StopwatchScope.h"

// ---- Utility ----
#include "Utility/CircuitBreaker.h"
#include "Utility/ExpressionEvaluator.h"
#include "Utility/Humanize.h"
#include "Utility/LruCache.h"
#include "Utility/LfuCache.h"
#include "Utility/Money.h"
#include "Utility/NumberWords.h"
#include "Utility/Pagination.h"
#include "Utility/RetryPolicy.h"
#include "Utility/ScopeGuard.h"
#include "Utility/SemanticVersion.h"
#include "Utility/Signal.h"
#include "Utility/StateMachine.h"
#include "Utility/TextTable.h"
#include "Utility/TokenBucket.h"
#include "Utility/Ulid.h"
#include "Utility/UuidV7.h"
#include "Utility/UnitConverter.h"
#include "Utility/Validation.h"
#include "Utility/VersionRange.h"

// ---- 具体问题求解（物理分组在 Extension，命名空间仍为 ASL::*） ----
#include "Algorithms/RainWater.h"
#include "Algorithms/TaskScheduling.h"
#include "Algorithms/CandyDistribution.h"
#include "Algorithms/StockTrading.h"
#include "Algorithms/GasStation.h"
#include "Algorithms/MajorityElement.h"
#include "Algorithms/JumpGame.h"
#include "Algorithms/JobSequencing.h"
#include "Algorithms/MaxSubarray.h"
#include "Algorithms/WaterJug.h"
#include "Algorithms/MatrixChain.h"
#include "Algorithms/EggDropping.h"
#include "Algorithms/PolylineSimplification.h"
#include "Algorithms/ImpartialGames.h"
#include "Algorithms/BinPacking.h"
#include "Algorithms/SlidingPuzzle.h"
#include "Algorithms/TicTacToeSolver.h"
#include "Algorithms/GameOfLife.h"
#include "Algorithms/KnightTour.h"
#include "Algorithms/IntervalScheduling.h"
#include "Algorithms/MazeGenerator.h"
#include "Algorithms/BitonicSort.h"
#include "Algorithms/StringClassics.h"
#include "Algorithms/RectangleClassics.h"
#include "Algorithms/ConsecutiveSequence.h"
#include "Algorithms/TopologicalSortClassics.h"
#include "Algorithms/GridSearchClassics.h"
#include "Algorithms/DpClassicsII.h"
#include "Algorithms/GreedyIntervalClassics.h"
#include "Algorithms/StackListClassics.h"
#include "Algorithms/BitClassics.h"
#include "Algorithms/BinaryTreeClassics.h"
#include "Algorithms/MatrixDpClassics.h"
#include "Algorithms/StringDpClassics.h"
#include "Algorithms/ArrayTwoPointer.h"
#include "Algorithms/MonotonicStackClassics.h"
#include "Algorithms/HashPrefixClassics.h"
#include "Algorithms/BinarySearchClassics.h"
#include "Algorithms/MathClassics.h"
#include "Algorithms/SlidingWindowClassics.h"
#include "Algorithms/GridPathClassics.h"
#include "Algorithms/DynamicProgrammingClassics.h"
#include "Algorithms/HeapProblemClassics.h"
#include "Algorithms/BacktrackingClassics.h"
#include "Algorithms/UnionFindClassics.h"
#include "Algorithms/MatrixAndIntervalClassics.h"
#include "Algorithms/StackGreedyClassics.h"
#include "Algorithms/SlidingWindowClassicsII.h"
#include "Algorithms/GameTheoryClassics.h"
#include "Algorithms/GridComponentClassics.h"
#include "Algorithms/IntervalSweepClassics.h"
#include "Algorithms/ArraySweepClassics.h"
#include "Algorithms/StringGreedyClassics.h"
#include "Algorithms/MatrixSearchClassics.h"
#include "Algorithms/MonotonicWindowClassics.h"
#include "Algorithms/StringParseClassics.h"

// ---- 200 批次 Extension 分组头（每批 7 个类型）----
#include "Batches/B0001_B0010.h"
#include "Batches/B0011_B0020.h"
#include "Batches/B0021_B0030.h"
#include "Batches/B0031_B0040.h"
#include "Batches/B0041_B0050.h"
#include "Batches/B0051_B0060.h"
#include "Batches/B0061_B0070.h"
#include "Batches/B0071_B0080.h"
#include "Batches/B0081_B0090.h"
#include "Batches/B0091_B0100.h"
#include "Batches/B0101_B0110.h"
#include "Batches/B0111_B0120.h"
#include "Batches/B0121_B0130.h"
#include "Batches/B0131_B0140.h"
#include "Batches/B0141_B0150.h"
#include "Batches/B0151_B0160.h"
#include "Batches/B0161_B0170.h"
#include "Batches/B0171_B0180.h"
#include "Batches/B0181_B0190.h"
#include "Batches/B0191_B0200.h"

// ---- 第二轮 100 批次 Extension 分组头（每批 20 个类型）----
#include "Batches/B0201_B0210.h"
#include "Batches/B0211_B0220.h"
#include "Batches/B0221_B0230.h"
#include "Batches/B0231_B0240.h"
#include "Batches/B0241_B0250.h"
#include "Batches/B0251_B0260.h"
#include "Batches/B0261_B0270.h"
#include "Batches/B0271_B0280.h"
#include "Batches/B0281_B0290.h"
#include "Batches/B0291_B0300.h"

// ---- 第三轮 40 批次 Extension 分组头（每批 20 个类型）----
#include "Batches/B0301_B0310.h"
#include "Batches/B0311_B0320.h"
#include "Batches/B0321_B0330.h"
#include "Batches/B0331_B0340.h"
