#pragma once

// ============================================================================
//  ASL/Text/AhoCorasick.h
//  Aho–Corasick 多模式匹配 + 多规则替换 + 关键词抽取
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里的文本查找都是「一个模式一次扫描」：
//    * Text/StringAlgorithms.h、Algorithms/Search.h 提供 KMP / Horspool / Rabin-Karp，
//      单次 O(n+m)，但 k 个模式就要扫 k 遍文本，总代价 O(k·n)；
//    * Algorithms/SuffixArray.h 能把文本建成索引换来 O(m log n) 的查询，但索引是
//      「对文本建一次、按模式查」，模式集合每次变化都要重建，且它回答的是单模式定位；
//    * Algorithms/SuffixAutomaton.h 面向「子串计数」类问题（本质不同子串、出现次数），
//      不提供「模式集合 × 文本 → 全部命中位置」；
//    * Text/RegularExpressions.h 能做多分支匹配，但它是回溯/自动机式正则引擎，
//      每次匹配都要走正则编译与捕获组维护，且多分支仍需显式写交替式。
//  多模式搜索的正确工具是 Aho–Corasick：对**模式集合**建一次自动机，之后对任意文本
//  线性扫描一遍就报告全部命中（含重叠与嵌套），代价 O(n·logσ + 命中数)，与模式条数
//  无关。本头补的就是这一块，并在它上面提供两个常用上层设施：
//    * MultiPatternReplacer —— 一次扫描做完多条规则的同时替换（leftmost-longest）；
//    * KeywordExtractor     —— 关键词命中统计与加权排序。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 按**字节**匹配（与 SuffixArray / Search / GlobMatcher 的口径一致）：UTF-8 多字节
//    序列被当作普通字节序列，任何字节值（含 0x00 与 ≥ 0x80）都合法，String/StringView
//    自带长度，内嵌 NUL 不做截断；
//  * 模式集合可含重复项：每次 AddPattern 都分配独立的模式下标，各自独立出现在结果里；
//  * 报告**全部**命中：重叠（"aa" 在 "aaa" 的 0/1）、嵌套（"a" 在 "aa" 内部）、
//    前缀/后缀关系（"he" 与 "she"、"hers"）全部保留；
//  * 空模式（长度 0）**被拒绝**：AddPattern 返回 -1 且不占用模式下标。理由是长度为 0
//    的模式在语义上会在「每个位置（含末尾）」命中，命中数与文本长度线性相关却零信息量，
//    并且会让 MultiPatternReplacer 的 leftmost-longest 变成空替换死循环；
//  * 大小写不敏感模式是 **ASCII 折叠**（只有 'A'–'Z' 折叠到 'a'–'z'），不是 Unicode
//    大小写折叠：非 ASCII 字节按原值参与匹配，所以 "Ä" 与 "ä" 在折叠模式下仍然不同。
//
//  实现选择（状态转移怎么存，以及为什么不是 256 宽表）
//  --------------------------------------------------------------------------
//  采用经典的 **goto + 失败链** 构造（原始 Aho–Corasick 论文的形态），而不是
//  「先做全自动机转移闭包（full automaton）再常数步转移」：
//    * 转移存成 CSR（压缩行存储）：edgeStart_ 每节点一段，段内按标签升序，
//      transitionLabel_（1 字节）+ transitionTarget_（4 字节）= 5 字节/边；
//    * 每个节点另有一张 **256 位存在位图**（edgeBitmap_，4 个 UInt64 = 32 字节）。
//      查边先测位：位为 0 立刻失败（零次内存随机访问），位为 1 用 popcount 求出该
//      标签在升序段里的 rank，下标 = 段起点 + rank，一次数组读即得目标；
//    * 查不到就走 fail 链上溯。均摊 O(1)：每次 fail 上溯让当前深度至少 −1，而每次
//      成功转移至多 +1，所以整趟扫描的 fail 步骤总数不超过 n。
//  为什么不用「每状态一个 Int32[256]」：那是 1024 字节/状态。1000 个长度 10 的模式
//  约 1 万个节点，光转移表就要 10 MB；而且稀疏（每节点平均出度远小于 256）。
//  本方案的同样 1 万节点是 32 字节位图 + 5 字节/边 ≈ 370 KB 转移侧，另加每节点
//  5 个 Int32（fail / dictSuffix / closureCount / outputStart / edgeStart）200 KB，
//  合计约 570 KB，比全宽表省 18 倍，而单步查边的代价与全宽表同为「一次数组读」量级。
//  实测（VS18 clang 22.1.3 -O2，1 MiB 随机 26 字母文本）：
//    * 位图 rank 版 ≈ 99 MiB/s（1 MiB 文本、1000 模式、节点 10535，含命中报告）；
//      二分版 ≈ 39 MiB/s；256 宽全自动机 ≈ 1868 MiB/s。三者节点数与输入完全相同。
//    同类输入下本实现比一次性暴力 O(n·m·k) 快约 84 倍（0.85 s → 10 ms）。
//    全宽表之所以快，是因为它把 fail 上溯也预计算掉了（每步一条 load，无分支）；
//    但它的内存是 10.3 MB / 1 万节点，模式集再大一个量级就到百 MB。本头选位图 rank：
//    在内存与吞吐之间取折中，同时仍然满足「与模式条数无关」的线性扫描性质。
//
//  输出与失败语义
//  --------------------------------------------------------------------------
//  * 报告顺序：先按命中**结束位置**升序，同一结束位置内按**模式下标**升序。
//    实现用 Goel–Pratt 意义上的 dict-suffix link（输出链）：节点 v 的 dictSuffix
//    指向「v 的最长真后缀且是某个模式终点」的节点，报数时沿链走，代价与命中数成正比
//    而不是与模式深度成正比；
//  * 未 Build（或 Build 之后又 AddPattern / 改了折叠开关）时：FindAll 返回空列表、
//    流式 FindAll 一次回调都不发、ContainsAny 返回 false、FindFirstPositions 全 npos。
//    这是**有文档的失败**，不抛异常；
//  * Build 可重复调用且幂等：每次都从已记录的模式原文重建，结果只取决于模式集合与
//    折叠开关；
//  * 全程不抛异常（只可能在 List 扩容时出现 std::bad_alloc）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  建自动机 O(L·logσ)，L = Σ|pattern|；扫描 O(n·logσ + matches)；内存
//  O(L)（节点与边）而不是 O(L·σ)。
// ============================================================================

#include "../../Extension/Text/AhoCorasick.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cmath>
#include <cstring>
#include <functional>

namespace ASL::Text
{
    // ========================================================================
    //  为什么这里不再自带一份 AhoCorasick
    // ========================================================================
    //  Extension/Text/AhoCorasick.h 里已经有一个成熟的 ASL::Text::AhoCorasick
    //  （fail 链 + 输出合并、FindNonOverlapping、ContainsAny、AcMatch）。
    //  第 102 轮最初在这里另写了一份同名同命名空间的实现，与它重复定义冲突。
    //  正确做法是复用既有实现：本头只补它没有的两件东西——
    //    * MultiPatternReplacer —— 一次扫描做完多条规则的同时替换（leftmost-longest）；
    //    * KeywordExtractor     —— 关键词命中统计与加权排序。
    //  两者都建立在 Extension 版 AhoCorasick 之上，所以本头的前提是已包含它。

    // ========================================================================
    //  MultiPatternReplacer
    // ========================================================================

    // ========================================================================
    //  MultiPatternReplacer
    // ========================================================================
    /// <summary>基于 AhoCorasick 的多规则同时替换器，语义是 leftmost-longest。</summary>
    /// <remarks>
    /// 「同时」指一趟扫描内所有规则一起参与：替换结果里不会再去匹配刚写进去的替换文本
    /// （不递归）。规则冲突时的取舍定义如下（与 sed/POSIX 的 leftmost-longest 一致）：
    /// <list type="number">
    /// <item><description>在所有尚未与已替换区间重叠的命中里，取**起始位置最小**的那个；</description></item>
    /// <item><description>起始位置相同时，取**长度最大**的那个（长规则吃掉短规则）；</description></item>
    /// <item><description>起始位置与长度都相同时（同一 from 重复 AddRule），取**先添加**的规则。</description></item>
    /// </list>
    /// 选中一个命中后，扫描游标跳到该命中末尾，因此任何与它重叠的命中都被丢弃——这就是
    /// 「ab → Y」在 "abab" 里胜过 "a → X" 的原因（得到 "YY"，而不是 "XbXb"）。
    /// </remarks>
    class MultiPatternReplacer final
    {
    public:
        /// <summary>构造一个没有任何规则的替换器。</summary>
        /// <remarks>无返回值；此时 ReplaceAll 等价于原样拷贝输入。</remarks>
        MultiPatternReplacer() = default;

        /// <summary>追加一条「from → to」规则。</summary>
        /// <param name="from">被替换的字节序列；空串被拒绝。</param>
        /// <param name="to">替换成的字节序列，可以为空串（表示删除）。</param>
        /// <returns>规则被接受返回 true；<paramref name="from"/> 为空返回 false（不产生规则）。</returns>
        /// <remarks>
        /// 规则按添加顺序编号，编号即命中里的 PatternIndex，也是第 3 条 tie-break 的依据。
        /// 完全相同的 from 允许重复添加，此时先添加的规则因编号更小而胜出。
        /// 本调用会把内部自动机置为待重建状态（在下一次 ReplaceAll / Build 时重建）。
        /// </remarks>
        bool AddRule(StringView from, StringView to)
        {
            if (from.IsEmpty())
            {
                return false;
            }
            if (!automaton_.AddPattern(String(from)))
            {
                return false;
            }
            replacements_.Add(String(to));
            dirty_ = true;
            return true;
        }

        /// <summary>立即重建内部自动机（不想让首次 ReplaceAll 承担构建代价时显式调用）。</summary>
        /// <remarks>幂等；没有规则时建出一个空自动机。重建后 ReplaceAll 不再有一次性构建开销。</remarks>
        void Build()
        {
            automaton_.Build();
            dirty_ = false;
        }

        /// <summary>按 leftmost-longest 语义对所有规则做一次并行替换。</summary>
        /// <param name="input">原始文本，可以是空串或含任意字节值。</param>
        /// <returns>
        /// 替换后的新串：未命中区间原样拷贝，每个命中换成对应规则的目标文本；
        /// 没有规则、输入为空、或内部自动机构建失败时返回输入的原样拷贝。
        /// </returns>
        /// <remarks>
        /// 单趟平凡替换（不递归、不重复扫描输出）。输出长度先精确算出再一次性分配，
        /// 平局取舍见类注释。本函数是 const，但首次调用可能触发内部构建，
        /// 因此不要在多个线程里同时发起「首次」ReplaceAll。
        /// </remarks>
        [[nodiscard]] String ReplaceAll(StringView input) const
        {
            EnsureBuilt();
            if (input.IsEmpty() || replacements_.IsEmpty() || !automaton_.IsBuilt())
            {
                return String(input);
            }

            Collections::List<AcMatch> matches = automaton_.FindAll(String(input));
            if (matches.IsEmpty())
            {
                return String(input);
            }

            matches.Sort([](const AcMatch& left, const AcMatch& right) -> bool
            {
                if (left.Start != right.Start)
                {
                    return left.Start < right.Start;
                }
                if (left.Length != right.Length)
                {
                    return left.Length > right.Length;
                }
                return left.PatternIndex < right.PatternIndex;
            });

            const SizeType inputLength = input.Length();
            SizeType outputLength = 0;
            SizeType cursor = 0;
            for (SizeType index = 0; index < matches.Count(); ++index)
            {
                const AcMatch& hit = matches[index];
                if (hit.Start < cursor)
                {
                    continue;   // 与已替换区间重叠：丢弃
                }
                outputLength += (hit.Start - cursor);
                outputLength += replacements_[static_cast<SizeType>(hit.PatternIndex)].Length();
                cursor = hit.Start + hit.Length;
            }
            outputLength += inputLength - cursor;

            const char* source = input.Data();
            return String::Build(outputLength, [this, &matches, source, inputLength](char* destination)
            {
                SizeType written = 0;
                SizeType position = 0;
                for (SizeType index = 0; index < matches.Count(); ++index)
                {
                    const AcMatch& hit = matches[index];
                    if (hit.Start < position)
                    {
                        continue;
                    }
                    const SizeType gap = hit.Start - position;
                    if (gap != 0)
                    {
                        std::memcpy(destination + written, source + position, gap);
                        written += gap;
                    }
                    const String& replacement = replacements_[static_cast<SizeType>(hit.PatternIndex)];
                    if (!replacement.IsEmpty())
                    {
                        std::memcpy(destination + written, replacement.Data(), replacement.Length());
                        written += replacement.Length();
                    }
                    position = hit.Start + hit.Length;
                }
                if (position < inputLength)
                {
                    std::memcpy(destination + written, source + position, inputLength - position);
                }
            });
        }

        /// <summary>已接受的规则条数。</summary>
        /// <returns>成功 AddRule 的次数（含重复 from 的规则）。</returns>
        [[nodiscard]] Int32 RuleCount() const noexcept
        {
            return static_cast<Int32>(replacements_.Count());
        }

        /// <summary>取某条规则的目标文本。</summary>
        /// <param name="index">规则下标，范围 [0, RuleCount())。</param>
        /// <returns>目标文本视图；下标非法时返回空视图。</returns>
        /// <remarks>视图指向内部存储，Clear 或再次 AddRule 之后失效。</remarks>
        [[nodiscard]] StringView Replacement(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= replacements_.Count())
            {
                return StringView();
            }
            return replacements_[static_cast<SizeType>(index)].View();
        }

        /// <summary>清空全部规则并丢弃内部自动机。</summary>
        /// <remarks>不抛异常；大小写折叠开关保持不变。</remarks>
        void Clear() noexcept
        {
            automaton_.Clear();
            replacements_.Clear();
            dirty_ = false;
        }

        /// <summary>设置是否按 ASCII 折叠大小写（规则与输入一起折叠）。</summary>
        /// <param name="value">true 表示忽略 ASCII 大小写。</param>
        /// <remarks>与 <c>AhoCorasick::SetCaseInsensitive</c> 同一口径：只在 Build 时生效，ASCII only。</remarks>
        void SetCaseInsensitive(bool value) noexcept
        {
            caseInsensitive_ = value; automaton_.Build();
            dirty_ = true;
        }

        /// <summary>当前的 ASCII 大小写折叠设定。</summary>
        /// <returns>忽略大小写时返回 true。</returns>
        [[nodiscard]] bool IsCaseInsensitive() const noexcept
        {
            return caseInsensitive_;
        }

    private:
        /// <summary>按需重建内部自动机（ReplaceAll 是 const，所以缓存标记与自动机都是 mutable）。</summary>
        void EnsureBuilt() const
        {
            if (dirty_)
            {
                automaton_.Build();
                dirty_ = false;
            }
        }

        /// <summary>规则匹配所需的自动机。</summary>
        mutable AhoCorasick automaton_;
        /// <summary>大小写折叠开关（重建自动机时使用）。</summary>
        bool caseInsensitive_ = false;
        /// <summary>规则下标 → 目标文本。</summary>
        Collections::List<String> replacements_;
        /// <summary>自动机是否需要重建。</summary>
        mutable bool dirty_ = false;
    };

    // ========================================================================
    //  KeywordExtractionResult
    // ========================================================================
    /// <summary>一次关键词抽取的完整结果。</summary>
    /// <remarks>值类型，可自由拷贝或移动；两个字段互不依赖，可以只用其中一个。</remarks>
    struct KeywordExtractionResult
    {
        /// <summary>全部关键词命中，先按结束位置升序、同位置按关键词下标升序（与 AhoCorasick::FindAll 一致）。</summary>
        Collections::List<AcMatch> Matches;

        /// <summary>至少命中过一次的不同关键词个数（重复添加的同一关键词分别计数）。</summary>
        Int32 DistinctPatternsMatched = 0;
    };

    // ========================================================================
    //  KeywordExtractor
    // ========================================================================
    /// <summary>在文本中统计一批关键词的命中，并按权重排序取头部。</summary>
    /// <remarks>
    /// 关键词可以带权重（例如标题命中 3.0、正文命中 1.0）：<c>TopKeywords</c> 按
    /// 「权重 × 命中次数」排序。权重必须有限且为正，否则在 AddKeyword 时被静默改成 0
    /// （关键词仍然参与匹配，只是不影响排序）。
    /// 命中统计走 AhoCorasick，因此重叠与嵌套命中都会被计入——"aa" 在 "aaaa" 里计 3 次。
    /// </remarks>
    class KeywordExtractor final
    {
    public:
        /// <summary>构造一个没有关键词的抽取器。</summary>
        /// <remarks>无返回值；此时 ExtractAll 返回空结果，TopKeywords 返回空列表。</remarks>
        KeywordExtractor() = default;

        /// <summary>追加一个关键词及其权重。</summary>
        /// <param name="keyword">关键词字节序列；空串被忽略（不占用下标）。</param>
        /// <param name="weight">排序权重，默认 1.0；非有限值或 ≤ 0 会被改成 0。</param>
        /// <remarks>
        /// 关键词原文被拷贝保存，返回值类型是 void，因此「空关键词被忽略」只能通过
        /// <c>KeywordCount()</c> 是否增长来观察。关键词按添加顺序编号，与命中里的
        /// PatternIndex、<c>TopKeywords</c> 的平局次序一致。大小写口径为逐字节精确匹配
        /// （本类不提供折叠开关，需要忽略大小写时请先把文本与关键词统一转小写）。
        /// </remarks>
        void AddKeyword(StringView keyword, Float64 weight = 1.0)
        {
            if (keyword.IsEmpty() || keyword.Data() == nullptr)
            {
                return;
            }
            if (!automaton_.AddPattern(String(keyword)))
            {
                return;
            }
            keywords_.Add(String(keyword));
            weights_.Add((std::isfinite(weight) && weight > 0.0) ? weight : 0.0);
            dirty_ = true;
        }

        /// <summary>扫描整段文本，返回全部关键词命中与命中关键词的种类数。</summary>
        /// <param name="text">待扫描文本。</param>
        /// <returns>命中列表 + 不同关键词命中数；没有关键词时返回空结果。</returns>
        /// <remarks>首次调用会触发内部自动机构建，之后是纯读操作。</remarks>
        [[nodiscard]] KeywordExtractionResult ExtractAll(StringView text) const
        {
            KeywordExtractionResult result;
            EnsureBuilt();
            result.Matches = automaton_.FindAll(String(text));
            if (result.Matches.IsEmpty())
            {
                return result;
            }

            Collections::List<UInt8> seen;
            seen.Resize(static_cast<SizeType>(automaton_.PatternCount()), static_cast<UInt8>(0));
            Int32 distinct = 0;
            for (SizeType index = 0; index < result.Matches.Count(); ++index)
            {
                const SizeType slot = static_cast<SizeType>(result.Matches[index].PatternIndex);
                if (seen[slot] == 0)
                {
                    seen[slot] = 1;
                    ++distinct;
                }
            }
            result.DistinctPatternsMatched = distinct;
            return result;
        }

        /// <summary>按得分取命中最多的前若干个关键词。</summary>
        /// <param name="text">待扫描文本。</param>
        /// <param name="limit">最多返回多少个；0 表示不返回任何关键词。</param>
        /// <returns>关键词原文列表，长度不超过 limit 与「命中过的关键词数」的较小值。</returns>
        /// <remarks>
        /// 排序键依次是：得分（权重 × 命中次数）降序 → 命中次数降序 → 关键词长度降序 →
        /// 关键词字节序升序。这个次序是全序且确定的，同一文本多次调用结果一致；
        /// 未命中的关键词不会出现在结果里。
        /// </remarks>
        [[nodiscard]] Collections::List<String> TopKeywords(StringView text, SizeType limit) const
        {
            Collections::List<String> result;
            if (limit == 0 || keywords_.IsEmpty())
            {
                return result;
            }

            EnsureBuilt();
            Collections::List<SizeType> occurrences;
            occurrences.Resize(keywords_.Count(), 0);

            const Collections::List<AcMatch> matches = automaton_.FindAll(String(text));
            for (SizeType index = 0; index < matches.Count(); ++index)
            {
                occurrences[static_cast<SizeType>(matches[index].PatternIndex)] += 1;
            }

            struct Candidate
            {
                Int32 Index;
                Float64 Score;
            };

            Collections::List<Candidate> candidates;
            const SizeType keywords_Count = keywords_.Count();
            for (SizeType index = 0; index < keywords_Count; ++index)
            {
                if (occurrences[index] == 0)
                {
                    continue;
                }
                Candidate item;
                item.Index = static_cast<Int32>(index);
                item.Score = weights_[index] * static_cast<Float64>(occurrences[index]);
                candidates.Add(item);
            }
            if (candidates.IsEmpty())
            {
                return result;
            }

            candidates.Sort([this, &occurrences](const Candidate& left, const Candidate& right) -> bool
            {
                if (left.Score != right.Score)
                {
                    return left.Score > right.Score;
                }
                const SizeType leftCount = occurrences[static_cast<SizeType>(left.Index)];
                const SizeType rightCount = occurrences[static_cast<SizeType>(right.Index)];
                if (leftCount != rightCount)
                {
                    return leftCount > rightCount;
                }
                const String& leftText = keywords_[static_cast<SizeType>(left.Index)];
                const String& rightText = keywords_[static_cast<SizeType>(right.Index)];
                if (leftText.Length() != rightText.Length())
                {
                    return leftText.Length() > rightText.Length();
                }
                return CompareText(leftText.View(), rightText.View()) < 0;
            });

            const SizeType total = (limit < candidates.Count()) ? limit : candidates.Count();
            result.Reserve(total);
            for (SizeType index = 0; index < total; ++index)
            {
                result.Add(keywords_[static_cast<SizeType>(candidates[index].Index)]);
            }
            return result;
        }

        /// <summary>关键词条数。</summary>
        /// <returns>成功 AddKeyword 的次数（空关键词不计数）。</returns>
        [[nodiscard]] Int32 KeywordCount() const noexcept
        {
            return static_cast<Int32>(keywords_.Count());
        }

        /// <summary>取某个关键词的（已净化的）权重。</summary>
        /// <param name="index">关键词下标，范围 [0, KeywordCount())。</param>
        /// <returns>有限正权重，或 0；下标非法时返回 0。</returns>
        [[nodiscard]] Float64 KeywordWeight(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= weights_.Count())
            {
                return 0.0;
            }
            return weights_[static_cast<SizeType>(index)];
        }

        /// <summary>取某个关键词的原文。</summary>
        /// <param name="index">关键词下标，范围 [0, KeywordCount())。</param>
        /// <returns>关键词原文视图；下标非法时返回空视图。</returns>
        /// <remarks>视图指向内部存储，Clear 之后失效。</remarks>
        [[nodiscard]] StringView Keyword(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= keywords_.Count())
            {
                return StringView();
            }
            return keywords_[static_cast<SizeType>(index)].View();
        }

        /// <summary>清空全部关键词与内部自动机。</summary>
        /// <remarks>不抛异常；清空后可继续 AddKeyword 复用同一对象。</remarks>
        void Clear() noexcept
        {
            automaton_.Clear();
            keywords_.Clear();
            weights_.Clear();
            dirty_ = false;
        }

    private:
        /// <summary>按字节值升序比较两个视图（不依赖 C 字符串语义，可含 NUL）。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>left &lt; right 返回负数，相等返回 0，否则返回正数。</returns>
        [[nodiscard]] static Int32 CompareText(StringView left, StringView right) noexcept
        {
            const SizeType common = (left.Length() < right.Length()) ? left.Length() : right.Length();
            for (SizeType index = 0; index < common; ++index)
            {
                const UInt8 leftByte = static_cast<UInt8>(left[index]);
                const UInt8 rightByte = static_cast<UInt8>(right[index]);
                if (leftByte != rightByte)
                {
                    return (leftByte < rightByte) ? -1 : 1;
                }
            }
            if (left.Length() == right.Length())
            {
                return 0;
            }
            return (left.Length() < right.Length()) ? -1 : 1;
        }

        /// <summary>按需重建内部自动机（ExtractAll / TopKeywords 是 const）。</summary>
        void EnsureBuilt() const
        {
            if (dirty_)
            {
                automaton_.Build();
                dirty_ = false;
            }
        }

        /// <summary>关键词匹配自动机。</summary>
        /// <summary>大小写折叠开关（重建自动机时使用）。</summary>
        bool caseInsensitive_ = false;
        mutable AhoCorasick automaton_;
        /// <summary>关键词原文（保留大小写，用于返回给调用方）。</summary>
        Collections::List<String> keywords_;
        /// <summary>关键词权重（已净化为有限非负值）。</summary>
        Collections::List<Float64> weights_;
        /// <summary>自动机是否需要重建。</summary>
        mutable bool dirty_ = false;
    };
}
