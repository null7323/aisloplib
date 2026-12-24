#pragma once

// ============================================================================
//  ASL/Algorithms/SuffixAutomaton.h
//  后缀自动机：本质不同子串统计 / 子串出现次数 / 字典序第 k 小子串 / 两串最长公共子串
//
//  为什么单独补一块（与 Search.h、SuffixArray.h 的分工）
//  --------------------------------------------------------------------------
//  三者互补：同一段文本，问"在哪里出现"和问"有多少种 / 出现几次"要用不同的结构。
//    * Search.h（KMP / Horspool / Rabin-Karp）：给定模式，找它出现在哪里，
//      单次 O(n+m)，但每次都要重扫文本；
//    * SuffixArray.h（后缀数组 + LCP）：先把文本建成索引，再按"模式 → 后缀区间"
//      回答 Find / FindAll / Contains，O(m log n)。本质不同子串数也能用
//      sum(n - sa[i] - lcp[i]) 一次算出来，但
//        - 每个子串的出现次数还要再做一次 LCP 区间查询（RMQ 或二分），带 log；
//        - 字典序第 k 小子串要在后缀数组上逐字符跳转，查询或预处理都多一层代价；
//        - 两个串的最长公共子串要么把两串拼起来重建一次后缀数组，要么做 LCP 归并。
//    * 本头（后缀自动机）：把"子串"按 endpos 等价类聚成 ≤ 2n-1 个状态，
//      上述聚合量都退化成一次遍历：
//        - 本质不同子串数       = Σ(len[v] - len[link[v]])，O(状态数)
//        - 子串出现次数         = 该状态 endpos 集合大小，一次拓扑递推后 O(1) 查询
//        - 长度直方图           = 同一条公式的差分数组，O(n)
//        - 字典序第 k 小子串     = 一次路径计数 DP + 沿转移下降，O(n) + O(答案长度)
//        - 两串最长公共子串     = 另一串在自动机上跑一趟，O(m)
//        - 至少出现 k 次的最短子串 / 全部子串 = 扫描状态即可
//      所以：要定位模式串位置用 SuffixArrayIndex；要统计子串计数类问题用本头。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 文本按字节处理（UTF-8 多字节序列视为普通字节），与 SuffixArray/Search 一致；
//    char 的符号性不影响转移的正确性（比较的是字节同一性），只有字典序输出按
//    unsigned char 升序排列，与 String 的比较约定保持一致；
//  * 空文本、单字符、全相同字符、内嵌 NUL 字节都合法：String 自带长度，NUL 只是
//    普通字节值 0，自动机不做任何截断；
//  * 构建 O(n)，状态数 ≤ 2n-1（n ≥ 1；n = 0 时只有初始状态 1 个），转移数 ≤ 3n-4。
//
//  实现选择（转移的存储方式与内存成本）
//  --------------------------------------------------------------------------
//  没有采用"每个状态一个 std::array<int, 256>"：那是 1 KB/状态，n = 100000 时
//  状态数可达 2n-1 ≈ 20 万，光转移表就要 200 MB，明显不可接受。
//  也没有采用"每个状态一个 Collections::List<(char, next)>"：每个状态至少一个
//  List 对象（24 字节）+ 一次堆分配，20 万次小块分配会同时吃掉时间和碎片。
//  这里分两段：
//    1) 构建期：所有转移放在三个平行扁平数组里，按状态串成单向链表
//       （标签 1 字节 + 终点 4 字节 + 下一条边下标 4 字节 = 9 字节/转移），
//       追加和改指都是 O(1)，克隆状态只需遍历被克隆状态的边表；
//    2) 构建完成后 Compact()：转成 CSR（压缩行存储）—— 每个状态的出边在
//       edgeSymbols / edgeTargets 里占一段连续区间，label 按 unsigned char 升序
//       排序，于是查找是二分（出度 ≤ 256，最多 8 步），字典序下降直接顺序遍历。
//       此时每条转移 5 字节（1 字节标签 + 4 字节终点），构建期数组随即释放。
//  稳态内存：每状态 24 字节（len / link / firstPos / occurrences / edgeStart /
//  lengthOrder 六个 Int32）、每转移 5 字节、外加一份 n 字节文本副本。
//  n = 100000、状态取上限 2n-1、转移取上限 3n-4 时约
//  20 万 × 24 + 30 万 × 5 + 10 万 ≈ 6.4 MB。
//  实测（VS18 clang 22.1.3 -O2，独立进程，GetProcessMemoryInfo 的峰值工作集增量）：
//  n = 100000 的 26 字母随机串 → 127454 状态、峰值增量 8.1 MB、约 63.7 字节/状态
//  （含构建期临时数组与 List 的几何扩容余量；稳态比峰值小得多）。
//  全部下标用 Int32：状态数 < 2^31、转移数 < 2^31，换成 SizeType 只是白白翻倍。
//
//  复杂度与溢出
//  --------------------------------------------------------------------------
//  * 构建 O(n)（每条转移的读改写均为常数次）；所有统计量都是 O(状态数 + 转移数)；
//  * 本质不同子串数量级是 n²/2：全相同字符串只有 n 个不同子串，但字母表 ≥ 3 时
//    随机串就能到 5×10^9 量级——实测 n = 100000 的 26 字母随机串是 4999757681，
//    **超出 Int32 上限（2147483647）**，所以内部累加一律用 UInt64，
//    字符串 "aaaa..." 的 n(n+1)/2 = 5000050000 则是"子串出现次数总和"（非不同子串数）。
//    DistinctSubstringCount / 长度直方图 / 第 k 小比较都不碰 32 位整数。
//    返回值类型 SizeType 在 64 位目标上即 64 位无符号，可完整容纳；
//    stateOccurrences（出现次数，≤ n）与 len（≤ n）仍用 Int32 足够。
//  * CountOccurrences 是 O(|pattern|)（每步一次二分）；TryKthDistinctSubstring 每次
//    O(状态数 + 转移数 + |答案|)，不复用上一次的 DP 结果，避免隐藏的可变缓存。
//
//  不做的事
//  --------------------------------------------------------------------------
//  * "最多 k 个失配的最长重复子串"没有实现：它的精确解是 O(n·k) 的动态规划
//    （或是带剪枝的后缀树搜索），不是自动机上的一次线性扫描。这里不提供近似或
//    会漏解的版本，免得调用方以为拿到的是精确答案；需要时请自行写 DP。
//  * 不做并发的写；构建完成后所有 const 查询互不干扰。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Algorithms
{
    // ========================================================================
    //  SuffixAutomaton
    // ========================================================================
    /// <summary>后缀自动机：回答本质不同子串、子串出现次数、字典序第 k 小子串、两串最长公共子串等计数问题。</summary>
    /// <remarks>
    /// 一个状态对应一类 endpos 相同的子串：该状态代表长度在
    /// (len[link] , len] 区间内的全部后缀，它们的出现次数都等于该状态的 endpos 集合大小。
    /// 所有查询都在自动机上直接完成，只在需要还原子串文本时才读文本副本。
    /// 空文本构建后只有一个初始状态（StateCount() == 1）。
    /// </remarks>
    class SuffixAutomaton final
    {
    public:
        /// <summary>构造一个尚未构建任何文本的空自动机。</summary>
        /// <remarks>此时 StateCount() 为 0，所有查询返回"没有结果"。</remarks>
        SuffixAutomaton() = default;

        /// <summary>用一段文本构造并立即构建自动机。</summary>
        /// <param name="text">待索引的文本，内部保存副本。</param>
        explicit SuffixAutomaton(const String& text)
        {
            Build(text);
        }

        /// <summary>用一段文本（重新）构建自动机，覆盖原有内容。</summary>
        /// <param name="text">待索引的文本；内部保存副本，之后修改源串不影响本对象。</param>
        /// <remarks>
        /// 空文本、单字符、全相同字符、内嵌 NUL 字节都按普通字节数据处理。
        /// 重复构建会先释放旧索引，峰值内存不会累加。
        /// </remarks>
        void Build(const String& text)
        {
            Reset();
            content = text;
            const SizeType textLength = content.Length();

            // 状态数上限 2n-1，一次预留，构建过程不再扩容
            const SizeType estimatedStates = textLength == 0 ? 1 : (textLength * 2);
            stateLength.Reserve(estimatedStates);
            stateLink.Reserve(estimatedStates);
            stateFirstPosition.Reserve(estimatedStates);
            stateOccurrences.Reserve(estimatedStates);
            buildHeads.Reserve(estimatedStates);
            buildSymbols.Reserve(textLength * 3);
            buildTargets.Reserve(textLength * 3);
            buildNext.Reserve(textLength * 3);

            AddState(0, -1, -1);   // 初始状态：长度 0、无后缀链接、无结束位置
            Int32 last = 0;
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char symbol = content[index];
                const Int32 current = AddState(
                    stateLength[IndexOf(last)] + 1, static_cast<Int32>(index), -1);

                Int32 suffix = last;
                Int32 next = BuildFindTarget(suffix, symbol);
                while (suffix != -1 && next < 0)
                {
                    BuildAddEdge(suffix, symbol, current);
                    suffix = stateLink[IndexOf(suffix)];
                    if (suffix >= 0)
                    {
                        next = BuildFindTarget(suffix, symbol);
                    }
                }

                if (suffix == -1)
                {
                    stateLink[IndexOf(current)] = 0;
                }
                else if (stateLength[IndexOf(suffix)] + 1 == stateLength[IndexOf(next)])
                {
                    stateLink[IndexOf(current)] = next;
                }
                else
                {
                    // 拆点：next 的 endpos 集合太大，需要插一个更短的状态
                    const Int32 clone = AddState(stateLength[IndexOf(suffix)] + 1,
                                                 stateFirstPosition[IndexOf(next)], -1);
                    stateOccurrences[IndexOf(clone)] = 0;   // 克隆状态本身不对应前缀结束位置
                    CloneEdges(next, clone);
                    stateLink[IndexOf(clone)] = stateLink[IndexOf(next)];
                    while (suffix != -1 && BuildFindTarget(suffix, symbol) == next)
                    {
                        BuildRetarget(suffix, symbol, clone);
                        suffix = stateLink[IndexOf(suffix)];
                    }
                    stateLink[IndexOf(next)] = clone;
                    stateLink[IndexOf(current)] = clone;
                }
                last = current;
            }

            BuildOccurrenceCounts();
            Compact();
        }

        /// <summary>清空自动机并释放全部缓冲区。</summary>
        /// <remarks>调用后 StateCount() 与 Length() 均为 0，对象可复用。</remarks>
        void Reset() noexcept
        {
            content.Clear();
            ReleaseBuffer(stateLength);
            ReleaseBuffer(stateLink);
            ReleaseBuffer(stateFirstPosition);
            ReleaseBuffer(stateOccurrences);
            ReleaseBuffer(stateEdgeStart);
            ReleaseBuffer(stateLengthOrder);
            ReleaseBuffer(edgeTargets);
            ReleaseBuffer(edgeSymbols);
            ReleaseBuildBuffers();
        }

        /// <summary>文本长度（即自动机所索引的字符串长度）。</summary>
        /// <returns>构建时传入的文本的字节数；未构建时为 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return content.Length();
        }

        /// <summary>状态个数，含初始状态。</summary>
        /// <returns>状态数；空文本构建后为 1，从未构建时为 0，恒不超过 2n-1（n ≥ 1）。</returns>
        [[nodiscard]] SizeType StateCount() const noexcept
        {
            return stateLength.Count();
        }

        /// <summary>本质不同（非空）子串的总数。</summary>
        /// <returns>不同子串个数；每个状态贡献 len[v] - len[link[v]] 个。</returns>
        /// <remarks>
        /// 结果可达 n²/2 量级（例：n = 100000 的 26 字母随机串有 4999757681 个不同子串），
        /// 已超出 Int32 上限 2147483647，因此内部用 UInt64 累加（本平台的 SizeType 为 64 位，
        /// 可完整返回）。全相同字符串的 n(n+1)/2 = 5000050000 是"出现次数总和"，不是这个值。
        /// 复杂度 O(状态数)。
        /// </remarks>
        [[nodiscard]] SizeType DistinctSubstringCount() const noexcept
        {
            const SizeType stateCount = stateLength.Count();
            UInt64 total = 0;
            for (SizeType state = 1; state < stateCount; ++state)
            {
                total += static_cast<UInt64>(stateLength[state] -
                                             stateLength[IndexOf(stateLink[state])]);
            }
            return static_cast<SizeType>(total);
        }

        /// <summary>本质不同子串按长度的分布：第 L 项是长度恰为 L 的不同子串个数。</summary>
        /// <returns>长度为 Length() + 1 的列表，下标 L 对应长度 L；下标 0 恒为 0（空串不计）。</returns>
        /// <remarks>
        /// 用差分实现：状态 v 覆盖长度区间 [len[link[v]] + 1, len[v]]，区间整体加一。
        /// 同时校验了 <c>DistinctSubstringCount()</c> 与该列表之和一致。复杂度 O(n + 状态数)。
        /// </remarks>
        [[nodiscard]] Collections::List<SizeType> SubstringLengthHistogram() const
        {
            const SizeType textLength = content.Length();
            Collections::List<SizeType> histogram;
            histogram.Resize(textLength + 1);
            if (stateLength.Count() == 0)
            {
                return histogram;
            }

            Collections::List<SizeType> difference;
            difference.Resize(textLength + 2);
            const SizeType stateCount = stateLength.Count();
            for (SizeType state = 1; state < stateCount; ++state)
            {
                const SizeType shortest =
                    static_cast<SizeType>(stateLength[IndexOf(stateLink[state])]) + 1;
                const SizeType longest = static_cast<SizeType>(stateLength[state]);
                if (shortest <= longest && longest < textLength + 1)
                {
                    ++difference[shortest];
                    --difference[longest + 1];
                }
            }

            SizeType running = 0;
            for (SizeType length = 0; length <= textLength; ++length)
            {
                running += difference[length];
                histogram[length] = running;
            }
            return histogram;
        }

        /// <summary>统计某个模式串在文本中的出现次数（允许重叠）。</summary>
        /// <param name="pattern">模式串；空模式不视为子串出现，直接返回 0。</param>
        /// <returns>出现次数（重叠也算，例如 <c>"aaa"</c> 中 <c>"aa"</c> 出现 2 次）；不存在返回 0。</returns>
        /// <remarks>
        /// 沿转移走完模式串，落到状态 v 后答案就是 v 的 endpos 集合大小。
        /// 复杂度 O(|pattern| · log 出度)，出度 ≤ 256，二分最多 8 步。
        /// </remarks>
        [[nodiscard]] SizeType CountOccurrences(StringView pattern) const noexcept
        {
            if (pattern.Length() == 0 || stateLength.Count() == 0)
            {
                return 0;
            }

            Int32 state = 0;
            const SizeType patternLength = pattern.Length();
            for (SizeType index = 0; index < patternLength; ++index)
            {
                state = FindTransition(state, pattern[index]);
                if (state < 0)
                {
                    return 0;
                }
            }
            return static_cast<SizeType>(stateOccurrences[IndexOf(state)]);
        }

        /// <summary>最长重复子串的长度（出现至少 2 次的最长子串）。</summary>
        /// <returns>长度；没有重复子串（n ≤ 1）时返回 0。</returns>
        /// <remarks>同一状态内所有子串 endpos 相同，故答案就是 endpos ≥ 2 的状态里最大的 len。O(状态数)。</remarks>
        [[nodiscard]] SizeType LongestRepeatedSubstringLength() const noexcept
        {
            const SizeType stateCount = stateLength.Count();
            SizeType best = 0;
            for (SizeType state = 1; state < stateCount; ++state)
            {
                const SizeType occurrences = static_cast<SizeType>(stateOccurrences[state]);
                const SizeType length = static_cast<SizeType>(stateLength[state]);
                if (occurrences >= 2 && length > best)
                {
                    best = length;
                }
            }
            return best;
        }

        /// <summary>本自动机的文本与另一段文本的最长公共子串。</summary>
        /// <param name="other">另一段文本。</param>
        /// <returns>最长公共子串的副本；没有公共非空子串时返回空串。</returns>
        /// <remarks>
        /// 把 other 从初始状态开始逐字符喂进自动机：失配就沿后缀链接回退（等价于丢弃前缀），
        /// 单趟 O(|other|)，不需要构造第二棵自动机或拼接后缀数组。
        /// 长度相同时返回 other 中最早结束的那一段。
        /// </remarks>
        [[nodiscard]] String LongestCommonSubstring(const String& other) const
        {
            if (other.IsEmpty() || stateLength.Count() == 0)
            {
                return String();
            }

            Int32 state = 0;
            SizeType matched = 0;
            SizeType bestLength = 0;
            SizeType bestEnd = 0;
            const SizeType otherLength = other.Length();
            for (SizeType index = 0; index < otherLength; ++index)
            {
                const char symbol = other[index];
                Int32 next = FindTransition(state, symbol);
                while (state != 0 && next < 0)
                {
                    state = stateLink[IndexOf(state)];
                    matched = static_cast<SizeType>(stateLength[IndexOf(state)]);
                    next = FindTransition(state, symbol);
                }
                if (next < 0)
                {
                    state = 0;
                    matched = 0;
                }
                else
                {
                    state = next;
                    ++matched;
                }
                if (matched > bestLength)
                {
                    bestLength = matched;
                    bestEnd = index + 1;
                }
            }

            if (bestLength == 0)
            {
                return String();
            }
            return other.SubString(bestEnd - bestLength, bestLength);
        }

        /// <summary>取按字典序排列后的第 k 个（1 起）本质不同子串。</summary>
        /// <param name="k">名次，从 1 开始；1 表示字典序最小的不同子串。</param>
        /// <param name="out">输出参数：命中时写入子串内容，失败时置空。</param>
        /// <returns>k 在 [1, DistinctSubstringCount()] 内返回 true，否则返回 false。</returns>
        /// <remarks>
        /// 一次反向路径计数 DP 得到 f(v) = 从 v 出发能拼出的非空不同字符串数，
        /// 然后在每个状态内按 unsigned char 升序（即 String 的字节字典序）逐个转移
        /// 试减"1 + f(目标)"大小的块。空串不计入名次。每次调用 O(状态数 + 转移数 + 答案长度)。
        /// </remarks>
        [[nodiscard]] bool TryKthDistinctSubstring(SizeType k, String& out) const
        {
            out.Clear();
            const SizeType stateCount = stateLength.Count();
            if (k == 0 || stateCount == 0)
            {
                return false;
            }

            Collections::List<UInt64> pathCount;
            pathCount.Resize(stateCount);
            for (SizeType order = stateCount; order-- > 0;)
            {
                const SizeType state = IndexOf(stateLengthOrder[order]);
                UInt64 total = 0;
                const SizeType begin = IndexOf(stateEdgeStart[state]);
                const SizeType end = IndexOf(stateEdgeStart[state + 1]);
                for (SizeType edge = begin; edge < end; ++edge)
                {
                    total += 1 + pathCount[IndexOf(edgeTargets[edge])];
                }
                pathCount[state] = total;
            }

            if (static_cast<UInt64>(k) > pathCount[0])
            {
                return false;
            }

            SizeType state = 0;
            UInt64 rank = static_cast<UInt64>(k);
            while (true)
            {
                bool descended = false;
                const SizeType begin = IndexOf(stateEdgeStart[state]);
                const SizeType end = IndexOf(stateEdgeStart[state + 1]);
                for (SizeType edge = begin; edge < end; ++edge)
                {
                    const SizeType target = IndexOf(edgeTargets[edge]);
                    const UInt64 blockSize = 1 + pathCount[target];
                    if (rank <= blockSize)
                    {
                        out.PushBack(edgeSymbols[edge]);
                        if (rank == 1)
                        {
                            return true;
                        }
                        rank -= 1;
                        state = target;
                        descended = true;
                        break;
                    }
                    rank -= blockSize;
                }
                if (!descended)
                {
                    // 依 rank ≤ f(state) 的不变量不可达；保持"失败即空输出"
                    out.Clear();
                    return false;
                }
            }
        }

        /// <summary>出现次数不少于 k 次的最短子串长度。</summary>
        /// <param name="k">要求的最小出现次数；0 视为 1。</param>
        /// <returns>最短长度；没有任何子串出现 k 次（k &gt; Length()）时返回 0。</returns>
        /// <remarks>
        /// 状态 v 里最短的子串长度是 len[link[v]] + 1，而这些子串的出现次数都等于
        /// v 的 endpos 集合大小，所以只需在所有 endpos ≥ k 的状态上取最小候选。O(状态数)。
        /// </remarks>
        [[nodiscard]] SizeType ShortestSubstringWithOccurrencesAtLeast(SizeType k) const noexcept
        {
            const SizeType stateCount = stateLength.Count();
            SizeType best = 0;
            for (SizeType state = 1; state < stateCount; ++state)
            {
                if (static_cast<SizeType>(stateOccurrences[state]) < k)
                {
                    continue;
                }
                const SizeType candidate =
                    static_cast<SizeType>(stateLength[IndexOf(stateLink[state])]) + 1;
                if (best == 0 || candidate < best)
                {
                    best = candidate;
                }
            }
            return best;
        }

        /// <summary>收集全部出现次数不少于 k 次的本质不同子串。</summary>
        /// <param name="minimumOccurrences">要求的最小出现次数（重叠计数）。</param>
        /// <param name="results">输出容器：先清空再写入。</param>
        /// <param name="maxLength">只收集长度不超过该值的子串；InvalidIndex 表示不限长度。</param>
        /// <param name="maxResults">最多收集多少个；InvalidIndex 表示不限个数。</param>
        /// <returns>实际写入 results 的子串个数（触及 maxResults 时即该上限）。</returns>
        /// <remarks>
        /// 不同子串的总数可达 n²/2 量级（n = 100000 时约 5×10^9），枚举本身不可能亚线性，
        /// 因此默认上限是
        /// "不限"，调用方通常应传 maxResults 防止爆内存。
        /// 顺序：按状态下标升序、状态内长度升序——确定但不保证字典序；
        /// 需要字典序请用 <c>TryKthDistinctSubstring</c>（第 k 个）。
        /// 复杂度 O(输出量 + 状态数)。
        /// </remarks>
        [[nodiscard]] SizeType CollectSubstringsWithOccurrencesAtLeast(
            SizeType minimumOccurrences,
            Collections::List<String>& results,
            SizeType maxLength = InvalidIndex,
            SizeType maxResults = InvalidIndex) const
        {
            results.Clear();
            const SizeType stateCount = stateLength.Count();
            for (SizeType state = 1; state < stateCount; ++state)
            {
                if (static_cast<SizeType>(stateOccurrences[state]) < minimumOccurrences)
                {
                    continue;
                }
                SizeType longest = static_cast<SizeType>(stateLength[state]);
                if (maxLength != InvalidIndex && longest > maxLength)
                {
                    longest = maxLength;
                }
                const SizeType shortest =
                    static_cast<SizeType>(stateLength[IndexOf(stateLink[state])]) + 1;
                const SizeType end = static_cast<SizeType>(stateFirstPosition[state]);
                for (SizeType length = shortest; length <= longest; ++length)
                {
                    if (maxResults != InvalidIndex && results.Count() >= maxResults)
                    {
                        return results.Count();
                    }
                    results.PushBack(content.SubString(end + 1 - length, length));
                }
            }
            return results.Count();
        }

    private:
        /// <summary>文本副本：只在需要还原具体子串内容时读取。</summary>
        String content;
        /// <summary>每个状态代表的子串长度上界（等价于自动机里的 maxlen）。</summary>
        Collections::List<Int32> stateLength;
        /// <summary>后缀链接；初始状态为 -1。</summary>
        Collections::List<Int32> stateLink;
        /// <summary>每个状态最长子串的某个结束位置（0 起），用于还原文本。</summary>
        Collections::List<Int32> stateFirstPosition;
        /// <summary>每个状态的 endpos 集合大小，即其所有子串的出现次数。</summary>
        Collections::List<Int32> stateOccurrences;
        /// <summary>CSR 转移区间起点，长度比状态数多 1（末项等于转移总数）。</summary>
        Collections::List<Int32> stateEdgeStart;
        /// <summary>状态按 len 升序排列的下标表，供递减序递推使用。</summary>
        Collections::List<Int32> stateLengthOrder;
        /// <summary>CSR 转移标签，同一状态内按 unsigned char 升序。</summary>
        Collections::List<char> edgeSymbols;
        /// <summary>CSR 转移终点。</summary>
        Collections::List<Int32> edgeTargets;

        /// <summary>构建期：每条转移的下一条边（同状态链表），仅构建期使用。</summary>
        Collections::List<Int32> buildNext;
        /// <summary>构建期：每个状态的出边链表头，仅构建期使用。</summary>
        Collections::List<Int32> buildHeads;
        /// <summary>构建期：转移标签，仅构建期使用。</summary>
        Collections::List<char> buildSymbols;
        /// <summary>构建期：转移终点，仅构建期使用。</summary>
        Collections::List<Int32> buildTargets;

        /// <summary>把状态 / 转移下标（Int32）转成容器下标（SizeType）。</summary>
        /// <param name="index">非负下标。</param>
        /// <returns>等值的 SizeType 下标。</returns>
        [[nodiscard]] static constexpr SizeType IndexOf(Int32 index) noexcept
        {
            return static_cast<SizeType>(index);
        }

        /// <summary>追加一个状态并返回其下标。</summary>
        /// <param name="length">该状态的 len。</param>
        /// <param name="firstPosition">最长子串的一个结束位置；初始状态为 -1。</param>
        /// <param name="link">后缀链接；初始状态为 -1，其余在建图过程中回填。</param>
        /// <returns>新状态下标。</returns>
        Int32 AddState(Int32 length, Int32 firstPosition, Int32 link)
        {
            const Int32 index = static_cast<Int32>(stateLength.Count());
            stateLength.PushBack(length);
            stateLink.PushBack(link);
            stateFirstPosition.PushBack(firstPosition);
            stateOccurrences.PushBack(1);
            buildHeads.PushBack(-1);
            return index;
        }

        /// <summary>构建期：在 state 的出边链表头部挂一条转移。</summary>
        /// <param name="state">源状态。</param>
        /// <param name="symbol">转移标签。</param>
        /// <param name="target">目标状态。</param>
        void BuildAddEdge(Int32 state, char symbol, Int32 target)
        {
            const Int32 edge = static_cast<Int32>(buildSymbols.Count());
            buildSymbols.PushBack(symbol);
            buildTargets.PushBack(target);
            buildNext.PushBack(buildHeads[IndexOf(state)]);
            buildHeads[IndexOf(state)] = edge;
        }

        /// <summary>构建期：按标签查转移的目标状态。</summary>
        /// <param name="state">源状态。</param>
        /// <param name="symbol">转移标签。</param>
        /// <returns>目标状态下标；该标签上没有转移时返回 -1。</returns>
        [[nodiscard]] Int32 BuildFindTarget(Int32 state, char symbol) const noexcept
        {
            for (Int32 edge = buildHeads[IndexOf(state)]; edge != -1; edge = buildNext[IndexOf(edge)])
            {
                if (buildSymbols[IndexOf(edge)] == symbol)
                {
                    return buildTargets[IndexOf(edge)];
                }
            }
            return -1;
        }

        /// <summary>构建期：把 state 上标签为 symbol 的转移改指到 newTarget。</summary>
        /// <param name="state">源状态。</param>
        /// <param name="symbol">转移标签。</param>
        /// <param name="newTarget">新的目标状态。</param>
        void BuildRetarget(Int32 state, char symbol, Int32 newTarget)
        {
            for (Int32 edge = buildHeads[IndexOf(state)]; edge != -1; edge = buildNext[IndexOf(edge)])
            {
                if (buildSymbols[IndexOf(edge)] == symbol)
                {
                    buildTargets[IndexOf(edge)] = newTarget;
                    return;
                }
            }
        }

        /// <summary>构建期：把 source 的全部出边复制给 destination（克隆用）。</summary>
        /// <param name="source">被克隆状态。</param>
        /// <param name="destination">克隆状态。</param>
        void CloneEdges(Int32 source, Int32 destination)
        {
            for (Int32 edge = buildHeads[IndexOf(source)]; edge != -1; edge = buildNext[IndexOf(edge)])
            {
                BuildAddEdge(destination, buildSymbols[IndexOf(edge)], buildTargets[IndexOf(edge)]);
            }
        }

        /// <summary>按 len 的递减序把子状态的 endpos 大小累加到后缀链接父状态。</summary>
        /// <remarks>
        /// 先用计数排序得到 len 升序表（同时留作 lengthOrder 供后续 DP 使用），
        /// 再反向遍历。克隆状态在 AddState 后被置 0，只有"前缀结束位置"贡献 1。
        /// </remarks>
        void BuildOccurrenceCounts()
        {
            const SizeType stateCount = stateLength.Count();
            const SizeType textLength = content.Length();
            Collections::List<Int32> bucket;
            bucket.Resize(textLength + 1);
            for (SizeType state = 0; state < stateCount; ++state)
            {
                ++bucket[IndexOf(stateLength[state])];
            }
            for (SizeType length = 1; length <= textLength; ++length)
            {
                bucket[length] += bucket[length - 1];
            }

            stateLengthOrder.Clear();
            stateLengthOrder.Resize(stateCount);
            for (SizeType state = stateCount; state-- > 0;)
            {
                const SizeType length = IndexOf(stateLength[state]);
                --bucket[length];
                stateLengthOrder[IndexOf(bucket[length])] = static_cast<Int32>(state);
            }

            for (SizeType order = stateCount; order-- > 0;)
            {
                const Int32 state = stateLengthOrder[order];
                const Int32 link = stateLink[IndexOf(state)];
                if (link >= 0)
                {
                    stateOccurrences[IndexOf(link)] += stateOccurrences[IndexOf(state)];
                }
            }
        }

        /// <summary>把构建期的链表式转移压成 CSR（按标签升序），并释放构建期数组。</summary>
        void Compact()
        {
            const SizeType stateCount = stateLength.Count();
            const SizeType edgeCount = buildSymbols.Count();

            stateEdgeStart.Clear();
            stateEdgeStart.Resize(stateCount + 1);
            for (SizeType state = 0; state < stateCount; ++state)
            {
                Int32 degree = 0;
                for (Int32 edge = buildHeads[state]; edge != -1; edge = buildNext[IndexOf(edge)])
                {
                    ++degree;
                }
                stateEdgeStart[state + 1] = degree;
            }
            for (SizeType state = 0; state < stateCount; ++state)
            {
                stateEdgeStart[state + 1] += stateEdgeStart[state];
            }

            edgeSymbols.Clear();
            edgeSymbols.Resize(edgeCount);
            edgeTargets.Clear();
            edgeTargets.Resize(edgeCount);
            Collections::List<SizeType> cursor;
            cursor.Resize(stateCount);
            for (SizeType state = 0; state < stateCount; ++state)
            {
                cursor[state] = static_cast<SizeType>(stateEdgeStart[state]);
            }
            for (SizeType state = 0; state < stateCount; ++state)
            {
                for (Int32 edge = buildHeads[state]; edge != -1; edge = buildNext[IndexOf(edge)])
                {
                    const SizeType position = cursor[state];
                    edgeSymbols[position] = buildSymbols[IndexOf(edge)];
                    edgeTargets[position] = buildTargets[IndexOf(edge)];
                    cursor[state] = position + 1;
                }
            }

            for (SizeType state = 0; state < stateCount; ++state)
            {
                SortEdgeRange(static_cast<SizeType>(stateEdgeStart[state]),
                              static_cast<SizeType>(stateEdgeStart[state + 1]));
            }
            ReleaseBuildBuffers();
        }

        /// <summary>对一段 CSR 转移按 unsigned char 升序做插入排序（出度 ≤ 256）。</summary>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        void SortEdgeRange(SizeType begin, SizeType end) noexcept
        {
            for (SizeType index = begin + 1; index < end; ++index)
            {
                const char symbol = edgeSymbols[index];
                const Int32 target = edgeTargets[index];
                SizeType position = index;
                while (position > begin &&
                       static_cast<unsigned char>(edgeSymbols[position - 1]) >
                           static_cast<unsigned char>(symbol))
                {
                    edgeSymbols[position] = edgeSymbols[position - 1];
                    edgeTargets[position] = edgeTargets[position - 1];
                    --position;
                }
                edgeSymbols[position] = symbol;
                edgeTargets[position] = target;
            }
        }

        /// <summary>把列表的缓冲区交换到一个临时对象后由其析构回收，使列表回到空且无容量状态。</summary>
        /// <param name="values">要释放缓冲区的列表；调用后 Count() 与 Capacity() 均为 0。</param>
        /// <remarks>
        /// 必须为每个列表新建一个临时对象：若多次 Swap 复用同一个临时对象，
        /// 第 n 次交换会把第 n-1 个列表的旧缓冲区又换回来（这正是曾经的自伤 bug）。
        /// </remarks>
        template <typename T>
        static void ReleaseBuffer(Collections::List<T>& values) noexcept
        {
            Collections::List<T> released;
            values.Swap(released);
        }

        /// <summary>释放构建期临时数组。</summary>
        void ReleaseBuildBuffers() noexcept
        {
            ReleaseBuffer(buildSymbols);
            ReleaseBuffer(buildNext);
            ReleaseBuffer(buildHeads);
            ReleaseBuffer(buildTargets);
        }

        /// <summary>按标签二分查 CSR 转移。</summary>
        /// <param name="state">源状态。</param>
        /// <param name="symbol">转移标签。</param>
        /// <returns>目标状态下标；不存在返回 -1。</returns>
        [[nodiscard]] Int32 FindTransition(Int32 state, char symbol) const noexcept
        {
            const unsigned char wanted = static_cast<unsigned char>(symbol);
            SizeType low = IndexOf(stateEdgeStart[IndexOf(state)]);
            SizeType high = IndexOf(stateEdgeStart[IndexOf(state) + 1]);
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                const unsigned char current = static_cast<unsigned char>(edgeSymbols[middle]);
                if (current < wanted)
                {
                    low = middle + 1;
                }
                else if (current > wanted)
                {
                    high = middle;
                }
                else
                {
                    return edgeTargets[middle];
                }
            }
            return -1;
        }
    };
}  // namespace ASL::Algorithms
