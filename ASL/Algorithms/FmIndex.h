#pragma once

// ============================================================================
//  ASL/Algorithms/FmIndex.h
//  FM 索引：BWT + 前缀计数表 + 采样后缀数组 —— 子串计数与定位的自索引
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里的字符串检索已经有三层，但都缺同一件事：
//    * `Text/StringSimilarity.h` 只算两个串之间的距离，数不了出现次数；
//    * `Algorithms/SuffixArray.h` 有后缀数组与 `Find` / `FindAll`，但每个后缀存一个
//      下标（4 或 8 字节/字符），查找是一次比较器下界（|P| 次比较 × log n 次跳转）；
//    * `Compression/Bwt.h` 有 BWT 及其可逆变换，但那一整套服务压缩，不提供检索。
//  缺的正是「按模式串计数 / 定位」这一层。FM 索引（Ferragina-Manzini）是这一层的
//  标准解法：BWT 上做后向搜索，**计数代价 O(|P|) 且与文本长度无关**，定位只需要
//  采样后缀数组。
//
//  BWT 体系里的哨兵是必需的，不是保险
//  --------------------------------------------------------------------------
//  直接用「文本的后缀数组」导出 BWT 再后向搜索，在 `sa[i] == 0` 那一行会写入
//  `text[n-1]`，等于凭空宣称「空前缀前面还有一个字符」。这让 LF 映射不再是置换，
//  计数会在**最后一个字符**上给出多余命中。正确做法是把文本看作 `T$`：哨兵符号
//  严格小于所有真实字节，长度 n+1，于是每行都对应一个真实前驱。
//  本实现内部一律按 `T$` 组织（哨兵符号 = 0，真实字节 b 映射为 b+1），
//  对外报告的 `Size()` / 命中位置仍是原文的 [0, n) 区间，哨兵不出现在任何返回值里。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * **计数表按 128 位块存全字母表前缀**，不是位向量抽样：`Rank` 变成「查块 +
//    至多 128 次字节比较」，无分支、无 select 依赖。代价是空间约
//    （2 + 4σ/128）字节/字符 —— 对 ASCII 文本 σ ≈ 60，约 4 字节/字符。
//    这不是最省空间的自索引，换来的是与 `Collections/Succinct.h` 完全解耦。
//  * **定位用采样后缀数组 + LF 走步**（默认每 32 个后缀采一个），空间约
//    (1/8 + 4/32) 字节/字符。`SampleRate` 可调，步长越大越省越慢。
//  * 空模式串按「在全部 n 个位置出现」处理：`Count` 返回 n，`Locate` 返回 0..n-1。
//    这不是随口约定 —— 后向搜索的自然结果就是全区间，只是要把哨兵那一行剔掉。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。`Build` 只在输入内存不可读时返回 false 并清空索引；
//  未命中的模式返回空列表与 0；空索引上的任何查询返回空结果。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Succinct.h"

#include <algorithm>

namespace ASL::Algorithms
{
    /// <summary>FM 索引的规模统计，用于核对采样率与空间开销。</summary>
    struct FmIndexStats final
    {
        /// <summary>原文长度（不含哨兵）。</summary>
        SizeType Length = 0;

        /// <summary>实际用到的字母表大小，含哨兵；至多 257。</summary>
        SizeType AlphabetSize = 0;

        /// <summary>后缀数组采样步长：越小定位越快、空间越大。</summary>
        SizeType SampleRate = 0;

        /// <summary>常驻字节数估算（BWT 秩 + 前缀计数表 + 采样后缀数组）。</summary>
        SizeType SpaceBytes = 0;
    };

    /// <summary>
    /// 字节文本上的 FM 索引：支持子串计数与全位置定位，计数代价与文本长度无关。
    /// </summary>
    /// <remarks>
    /// 构造后索引只读，可安全地并发查询。原文不需要保留 —— 索引自身足以回答
    /// 计数与定位，也因此不提供「取回原文」的接口。
    /// </remarks>
    class FmIndex final
    {
    public:
        /// <summary>默认后缀采样步长 32：定位平均走 16 步，空间 0.25 字节/字符。</summary>
        static constexpr SizeType DefaultSampleRate = 32;

        /// <summary>前缀计数表的块宽（位）；`Rank` 的块内扫描上界就是它。</summary>
        static constexpr SizeType RankBlockSize = 128;

        /// <summary>哨兵符号：严格小于一切真实字节的虚拟符号。</summary>
        static constexpr UInt16 SentinelSymbol = 0;

        /// <summary>字母表秩的上界：哨兵 + 256 个字节值。</summary>
        static constexpr SizeType MaxAlphabetSize = 257;

        /// <summary>未使用项的占位秩，保证「查表失败」不必走异常或 optional。</summary>
        static constexpr UInt32 InvalidRank = 0xFFFFFFFFu;

        /// <summary>构造空索引。</summary>
        FmIndex() noexcept = default;

        /// <summary>构造并立即建索引。</summary>
        /// <param name="text">待索引文本；按字节处理，UTF-8 多字节序列会被当作字节序列。</param>
        explicit FmIndex(StringView text)
        {
            Build(text);
        }

        /// <summary>构造并立即按指定采样步长建索引。</summary>
        /// <param name="text">待索引文本，长度可为 0。</param>
        /// <param name="sample">后缀采样步长；取 0 时按 <see cref="DefaultSampleRate"/> 处理。</param>
        FmIndex(StringView text, SizeType sample)
        {
            Build(text, sample);
        }

        /// <summary>建索引（覆盖原有内容）。</summary>
        /// <param name="text">待索引文本，长度可为 0。</param>
        /// <param name="sample">后缀采样步长；取 0 时按 <see cref="DefaultSampleRate"/> 处理。</param>
        /// <returns>成功返回 true；文本内存不可读时返回 false 且索引被清空。</returns>
        bool Build(StringView text, SizeType sample = DefaultSampleRate)
        {
            Clear();
            const SizeType length = text.Length();
            if (length == 0)
            {
                return true;
            }
            const char* raw = text.Data();
            if (raw == nullptr)
            {
                return false;
            }

            sampleRate = (sample == 0) ? DefaultSampleRate : sample;
            textLength = length;
            totalLength = length + 1;

            // <summary>把原文映射成 T$ 的符号序列：字节 b 映射为 b + 1，末尾补哨兵 0。</summary>
            Collections::List<UInt16> symbols;
            symbols.Resize(totalLength);
            bool used[MaxAlphabetSize] = {};
            used[SentinelSymbol] = true;
            for (SizeType index = 0; index < length; ++index)
            {
                const UInt16 symbol = static_cast<UInt16>(
                    static_cast<UInt8>(raw[index]) + 1u);
                symbols[index] = symbol;
                used[symbol] = true;
            }
            symbols[length] = SentinelSymbol;

            // <summary>字母表压紧：只保留真正出现过的符号，按符号值升序，秩即字典序。</summary>
            sortedSymbols.Clear();
            for (SizeType symbol = 0; symbol < MaxAlphabetSize; ++symbol)
            {
                symbolRankOf[symbol] = InvalidRank;
                if (used[symbol])
                {
                    symbolRankOf[symbol] = static_cast<UInt32>(sortedSymbols.Count());
                    sortedSymbols.PushBack(static_cast<UInt32>(symbol));
                }
            }
            alphabetSize = sortedSymbols.Count();
            if (alphabetSize == 0)
            {
                return false;
            }

            // <summary>后缀数组：前缀倍增，与 `SuffixArray.h` 同一算法同一排序键。</summary>
            Collections::List<SizeType> suffixes;
            suffixes.Resize(totalLength);
            for (SizeType index = 0; index < totalLength; ++index)
            {
                suffixes[index] = index;
            }

            Collections::List<Int64> ranks;
            ranks.Resize(totalLength);
            Collections::List<Int64> nextRanks;
            nextRanks.Resize(totalLength);
            for (SizeType index = 0; index < totalLength; ++index)
            {
                ranks[index] = static_cast<Int64>(symbolRankOf[symbols[index]]);
            }

            const SizeType n = totalLength;
            for (SizeType width = 1; width < n;)
            {
                std::sort(suffixes.Begin(), suffixes.End(),
                          [&ranks, &n, width](SizeType left, SizeType right)
                          {
                              if (ranks[left] != ranks[right])
                              {
                                  return ranks[left] < ranks[right];
                              }
                              const Int64 leftSecond =
                                  left + width < n ? ranks[left + width] : -1;
                              const Int64 rightSecond =
                                  right + width < n ? ranks[right + width] : -1;
                              return leftSecond < rightSecond;
                          });

                nextRanks[suffixes[0]] = 0;
                for (SizeType index = 1; index < n; ++index)
                {
                    const SizeType previous = suffixes[index - 1];
                    const SizeType current = suffixes[index];
                    const Int64 previousSecond =
                        previous + width < n ? ranks[previous + width] : -1;
                    const Int64 currentSecond =
                        current + width < n ? ranks[current + width] : -1;
                    const bool different = (ranks[previous] != ranks[current]) ||
                                           (previousSecond != currentSecond);
                    nextRanks[current] = nextRanks[previous] + (different ? 1 : 0);
                }
                for (SizeType index = 0; index < n; ++index)
                {
                    ranks[index] = nextRanks[index];
                }
                if (ranks[suffixes[n - 1]] == static_cast<Int64>(n - 1))
                {
                    break;
                }
                if (width > n / 2)
                {
                    break;
                }
                width <<= 1;
            }

            // <summary>BWT：第 i 行的前驱符号（`T$` 上的循环前驱，哨兵行取 T 的末字节）。</summary>
            bwtRanks.Resize(n);
            for (SizeType row = 0; row < n; ++row)
            {
                const SizeType suffix = suffixes[row];
                const SizeType previous = static_cast<SizeType>(
                    (suffix + n - 1u) % n);
                bwtRanks[row] = static_cast<UInt16>(symbolRankOf[symbols[previous]]);
            }

            // 块前缀计数：occBlocks[b * σ + r] = BWT[0 .. b·Block) 里秩 r 的个数。
            // blockCount 必须覆盖「ceil(n / Block) + 1」个位置，因为 Rank 在
            // position == n 时取块号 ceil(n / Block)，而 C 又要读最后一道前缀，
            // 只开 n/Block + 1 个块会在 n 恰为 Block 整数倍时少一格。
            const SizeType blockCount = n / RankBlockSize + 1u;
            occBlocks.Resize(blockCount * alphabetSize);
            for (SizeType slot = 0; slot < occBlocks.Count(); ++slot)
            {
                occBlocks[slot] = 0;
            }
            {
                Collections::List<UInt32> running;
                running.Resize(alphabetSize);
                for (SizeType rank = 0; rank < alphabetSize; ++rank)
                {
                    running[rank] = 0;
                }
                for (SizeType block = 1; block < blockCount; ++block)
                {
                    const SizeType begin = (block - 1u) * RankBlockSize;
                    const SizeType end = block * RankBlockSize;
                    for (SizeType index = begin; index < end && index < n; ++index)
                    {
                        ++running[bwtRanks[index]];
                    }
                    for (SizeType rank = 0; rank < alphabetSize; ++rank)
                    {
                        occBlocks[block * alphabetSize + rank] = running[rank];
                    }
                }
            }

            /**
             * C[rank]：秩更小的符号在 BWT 里出现的总个数，即后向搜索的桶起点。
             * 必须用**整段** BWT 的符号频次来累加，不能用 occBlocks 的最后一道前缀：
             * 最后一道前缀只覆盖到 (blockCount - 1) · Block 位，n 不是 Block 整数倍时
             * 它缺了尾部那一截，n <= Block 时它甚至是全 0 —— 那样 C 会全为 0，
             * LF 映射坍塌成恒等 0，定位永远走不到被采样的行（死循环）。
             */
            cumulative.Resize(alphabetSize + 1u);
            {
                Collections::List<UInt32> totals;
                totals.Resize(alphabetSize);
                for (SizeType rank = 0; rank < alphabetSize; ++rank)
                {
                    totals[rank] = 0;
                }
                for (SizeType index = 0; index < n; ++index)
                {
                    ++totals[bwtRanks[index]];
                }
                UInt32 sum = 0;
                for (SizeType rank = 0; rank < alphabetSize; ++rank)
                {
                    cumulative[rank] = sum;
                    sum += totals[rank];
                }
                cumulative[alphabetSize] = sum;
            }

            // <summary>采样后缀数组：`SA[row] % sampleRate == 0` 的行被记下，其余靠 LF 走步还原。</summary>
            sampledBits.Clear();
            sampledBits.Reserve(n);
            sampledSuffixes.Clear();
            for (SizeType row = 0; row < n; ++row)
            {
                const bool sampled = (suffixes[row] % sampleRate) == 0;
                sampledBits.PushBack(sampled);
                if (sampled)
                {
                    sampledSuffixes.PushBack(suffixes[row]);
                }
            }
            return true;
        }

        /// <summary>清空索引（保留已分配容量）。</summary>
        void Clear() noexcept
        {
            bwtRanks.Clear();
            occBlocks.Clear();
            cumulative.Clear();
            sortedSymbols.Clear();
            sampledBits.Clear();
            sampledSuffixes.Clear();
            for (SizeType symbol = 0; symbol < MaxAlphabetSize; ++symbol)
            {
                symbolRankOf[symbol] = InvalidRank;
            }
            textLength = 0;
            totalLength = 0;
            alphabetSize = 0;
            sampleRate = DefaultSampleRate;
        }

        /// <summary>原文长度（不含哨兵）；空索引返回 0。</summary>
        /// <returns>建索引时传入的文本字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return textLength; }

        /// <summary>索引是否为空（没有可检索的文本）。</summary>
        /// <returns>原文长度为 0 时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return textLength == 0; }

        /// <summary>后缀数组采样步长。</summary>
        /// <returns>实际生效的步长值。</returns>
        [[nodiscard]] SizeType SampleRate() const noexcept { return sampleRate; }

        /// <summary>模式串在原文里的出现次数。</summary>
        /// <param name="pattern">模式串；按字节比较，空串表示「在全部位置出现」。</param>
        /// <returns>出现次数；空索引、未命中或索引未建成时返回 0。</returns>
        /// <remarks>
        /// 计数是后向搜索的直接结果：把模式从右往左逐个字符地收窄区间，
        /// 一旦区间为空立即返回 0，因此代价是 O(|P|) 次 `Rank`，与文本长度无关。
        /// </remarks>
        [[nodiscard]] SizeType Count(StringView pattern) const
        {
            SizeType left = 0;
            SizeType right = 0;
            if (!BackwardSearch(pattern, left, right))
            {
                return 0;
            }
            return right - left;
        }

        /// <summary>模式串在原文里的全部出现位置（升序）。</summary>
        /// <param name="pattern">模式串；按字节比较，空串返回 0..n-1。</param>
        /// <returns>升序的位置列表；未命中、空索引时返回空列表。</returns>
        /// <remarks>
        /// 每个命中先沿 LF 映射走步到最近一个被采样的后缀，再用「采样位置 − 步数」
        /// 还原真实起点，因此无需保存完整后缀数组。
        /// </remarks>
        [[nodiscard]] Collections::List<SizeType> Locate(StringView pattern) const
        {
            Collections::List<SizeType> positions;
            SizeType left = 0;
            SizeType right = 0;
            if (!BackwardSearch(pattern, left, right))
            {
                return positions;
            }
            positions.Reserve(right - left);
            for (SizeType row = left; row < right; ++row)
            {
                positions.PushBack(ResolvePosition(row));
            }
            std::sort(positions.Begin(), positions.End());
            return positions;
        }

        /// <summary>模式串是否出现（与 `Count(pattern) != 0` 等价，但不数次数）。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>至少出现一次返回 true。</returns>
        [[nodiscard]] bool Contains(StringView pattern) const
        {
            SizeType left = 0;
            SizeType right = 0;
            return BackwardSearch(pattern, left, right);
        }

        /// <summary>`Locate` 的同义词，便于与 `SuffixArrayIndex::FindAll` 对接。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>升序的位置列表。</returns>
        [[nodiscard]] Collections::List<SizeType> FindAll(StringView pattern) const
        {
            return Locate(pattern);
        }

        /// <summary>BWT 的符号序列（含哨兵，便于与外部工具逐位对拍）。</summary>
        /// <returns>长度 n+1 的符号表，取值 0..256，其中 0 只出现一次（哨兵）。</returns>
        [[nodiscard]] Collections::List<UInt32> BwtSymbols() const
        {
            Collections::List<UInt32> symbols;
            symbols.Resize(bwtRanks.Count());
            const SizeType bwtRanksCount = bwtRanks.Count();
            for (SizeType index = 0; index < bwtRanksCount; ++index)
            {
                symbols[index] = sortedSymbols[bwtRanks[index]];
            }
            return symbols;
        }

        /// <summary>索引的空间与规模统计。</summary>
        /// <returns>长度、字母表大小、采样步长与字节数估算。</returns>
        [[nodiscard]] FmIndexStats Stats() const noexcept
        {
            FmIndexStats stats;
            stats.Length = textLength;
            stats.AlphabetSize = alphabetSize;
            stats.SampleRate = sampleRate;
            stats.SpaceBytes = bwtRanks.Capacity() * sizeof(UInt16) +
                               occBlocks.Capacity() * sizeof(UInt32) +
                               cumulative.Capacity() * sizeof(UInt32) +
                               sampledBits.SpaceBytes() +
                               sampledSuffixes.Capacity() * sizeof(SizeType);
            return stats;
        }

    private:
        /// <summary>块内前缀 1 计数：秩 <paramref name="rank"/> 的符号在 BWT[0, position) 里的个数。</summary>
        /// <param name="rank">字母表秩，调用方保证小于 <see cref="alphabetSize"/>。</param>
        /// <param name="position">右开端点，越界按总长处理。</param>
        /// <returns>前缀里该秩符号的出现次数。</returns>
        [[nodiscard]] SizeType Rank(UInt32 rank, SizeType position) const noexcept
        {
            if (position > static_cast<SizeType>(bwtRanks.Count()))
            {
                position = bwtRanks.Count();
            }
            const SizeType block = position / RankBlockSize;
            SizeType result = occBlocks[block * alphabetSize + rank];
            const SizeType begin = block * RankBlockSize;
            for (SizeType index = begin; index < position; ++index)
            {
                if (static_cast<UInt32>(bwtRanks[index]) == rank)
                {
                    ++result;
                }
            }
            return result;
        }



        /// <summary>LF 映射：一行后缀的前驱所在行。</summary>
        /// <param name="row">当前行。</param>
        /// <returns>`C[bwt(row)] + Rank(bwt(row), row)`，即该前驱在排序矩阵里的行号。</returns>
        [[nodiscard]] SizeType Lf(SizeType row) const noexcept
        {
            const UInt32 rank = bwtRanks[row];
            return static_cast<SizeType>(cumulative[rank]) + Rank(rank, row);
        }

        /// <summary>后向搜索：把模式从右往左收窄成后缀数组上的一段区间。</summary>
        /// <param name="pattern">模式串。</param>
        /// <param name="left">输出：区间左端（含）。</param>
        /// <param name="right">输出：区间右端（不含）。</param>
        /// <returns>区间非空返回 true；空索引、越界字符、区间收缩为空都返回 false。</returns>
        [[nodiscard]] bool BackwardSearch(StringView pattern, SizeType& left,
                                          SizeType& right) const
        {
            left = 0;
            right = 0;
            if (textLength == 0)
            {
                return false;
            }
            if (pattern.Length() == 0)
            {
                /**
                 * 空前缀命中全部 n 个真实起点。`T$` 的排序矩阵有 n+1 行，其中第 0 行是
                 * 后缀 `$`（起点 n，就是哨兵自己），不是真实起点；哨兵小于一切真实字节，
                 * 所以那一行**永远**在最前面。因此真实起点恰是区间 [1, n+1)。
                 * 写成 [0, n) 会同时丢掉最后一个真实后缀、并混进那个不存在的起点。
                 */
                left = 1;
                right = totalLength;
                return true;
            }

            const char* raw = pattern.Data();
            if (raw == nullptr)
            {
                return false;
            }

            left = 0;
            right = totalLength;
            for (SizeType index = pattern.Length(); index > 0; --index)
            {
                const UInt16 symbol = static_cast<UInt16>(
                    static_cast<UInt8>(raw[index - 1u]) + 1u);
                const UInt32 rank = symbolRankOf[symbol];
                if (rank == InvalidRank)
                {
                    left = 0;
                    right = 0;
                    return false;
                }
                left = static_cast<SizeType>(cumulative[rank]) + Rank(rank, left);
                right = static_cast<SizeType>(cumulative[rank]) + Rank(rank, right);
                if (left >= right)
                {
                    left = 0;
                    right = 0;
                    return false;
                }
            }
            return true;
        }

        /// <summary>把一行还原成原文起点：走 LF 到被采样的行，再按步数回推起点。</summary>
        /// <param name="row">后缀数组行号。</param>
        /// <returns>原文起点，落在 [0, n)。</returns>
        /// <remarks>
        /// LF 走到的是**前驱**，也就是起点减一。走 steps 步后落在 `sa - steps`，
        /// 因此真实起点是「采样起点 + 步数」，不是减法 —— 写成减号会让定位在
        /// 采样块内整体反向偏移，计数仍然正确、位置全错，是最难自查的一类笔误。
        /// 越界时按 n 回绕：`T$` 的形状保证 `(sa + steps) mod n` 与真实起点一致。
        /// </remarks>
        [[nodiscard]] SizeType ResolvePosition(SizeType row) const noexcept
        {
            SizeType current = row;
            SizeType steps = 0;
            while (!sampledBits.Get(current))
            {
                current = Lf(current);
                ++steps;
            }
            const SizeType base = sampledSuffixes[sampledBits.Rank(current)];
            return (base + (steps % textLength)) % textLength;
        }

        /// <summary>每行的 BWT 符号秩（UInt16，足够容纳 257 个符号）。</summary>
        Collections::List<UInt16> bwtRanks;

        /// <summary>块前缀计数表，按 (块号 × 字母表大小 + 秩) 展平。</summary>
        Collections::List<UInt32> occBlocks;

        /// <summary>字母表：秩 → 符号值（升序，因此秩即字典序）。</summary>
        Collections::List<UInt32> sortedSymbols;

        /// <summary>符号 → 秩 的反查表；未使用项为 <see cref="InvalidRank"/>。</summary>
        UInt32 symbolRankOf[MaxAlphabetSize] = {};

        /// <summary>后向搜索的桶起点：C[秩] = 秩更小的符号在 BWT 里的总个数。</summary>
        Collections::List<UInt32> cumulative;

        /// <summary>采样标记：第 row 位为 1 表示 `SA[row]` 已存入 <see cref="sampledSuffixes"/>。</summary>
        Collections::BitVector sampledBits;

        /// <summary>按行号升序保存的采样后缀起点。</summary>
        Collections::List<SizeType> sampledSuffixes;

        /// <summary>原文长度（不含哨兵）。</summary>
        SizeType textLength = 0;

        /// <summary>`T$` 的长度，即 n + 1。</summary>
        SizeType totalLength = 0;

        /// <summary>实际字母表大小（含哨兵）。</summary>
        SizeType alphabetSize = 0;

        /// <summary>后缀采样步长。</summary>
        SizeType sampleRate = DefaultSampleRate;
    };
} // namespace ASL::Algorithms
