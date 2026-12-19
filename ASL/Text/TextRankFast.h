// ============================================================================
//  ASL/Text/TextRankFast.h
//  TextRank 摘要加速：倒排索引剪枝，跳过相似度必然为 0 的句对
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Text/TextRank::RankSentences 对**每一对**句子都调用 Similarity，而 Similarity
//  内部要重新 Tokenize 两句并做 O(|a|·|b|) 的多重集交集，共 O(n²) 对、每对
//  两次分词 —— 长文档摘要的热点全在这里。但相似度的定义是
//  "共同词数 / (log|a|+log|b|)"：两句没有共同词时结果恒为 0，这些计算纯属浪费。
//
//  做法
//  --------------------------------------------------------------------------
//  1. 每个句子只分词一次，得到 Profile（保留重复项的多重集）；
//  2. 建立"词 → 句子集合"的倒排表，只为共享至少一个词的句对打候选标记；
//  3. 仍然按 (i 升序, j 升序) 的顺序计算候选对的相似度并累加行和，
//     **运算顺序与 TextRank 完全相同**，因此分数逐位一致，只是少算了 0。
//
//  统计
//  --------------------------------------------------------------------------
//  LastComparedPairs 记录最近一次调用实际计算的句对数，测试用它证明剪枝生效。
// ============================================================================
#ifndef ASL_TEXT_TEXTRANKFAST_H
#define ASL_TEXT_TEXTRANKFAST_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "TextRank.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace ASL::Text
{
    /// <summary>TextRank 摘要加速实现。</summary>
    class TextRankFast final
    {
    public:
        /// <summary>句子的分词结果（允许重复项）。</summary>
        struct Profile
        {
            /// <summary>词序列。</summary>
            Collections::List<String> Terms;
        };

        /// <summary>静态类，禁止实例化。</summary>
        TextRankFast() = delete;

        /// <summary>最近一次 RankSentences 实际计算相似度的句对数。</summary>
        /// <returns>句对数。</returns>
        [[nodiscard]] static SizeType LastComparedPairs() noexcept
        {
            return lastComparedPairs;
        }

        /// <summary>最近一次 RankSentences 标记出的候选句对数。</summary>
        /// <returns>候选句对数。</returns>
        [[nodiscard]] static SizeType LastCandidatePairs() noexcept
        {
            return lastCandidatePairs;
        }

        /// <summary>对单个句子分词。</summary>
        /// <param name="sentence">句子。</param>
        /// <returns>分词结果。</returns>
        [[nodiscard]] static Profile BuildProfile(StringView sentence)
        {
            Profile profile;
            profile.Terms = TextRank::Tokenize(sentence);
            return profile;
        }

        /// <summary>按 TextRank 的定义计算两个 Profile 的相似度。</summary>
        /// <param name="left">左句分词。</param>
        /// <param name="right">右句分词。</param>
        /// <returns>相似度（无共同词时为 0）。</returns>
        [[nodiscard]] static Float64 Similarity(const Profile& left, const Profile& right)
        {
            const Collections::List<String>& a = left.Terms;
            const Collections::List<String>& b = right.Terms;
            if (a.Count() == 0 || b.Count() == 0) { return 0.0; }
            std::vector<char> used(b.Count(), 0);
            Int32 common = 0;
            for (SizeType i = 0; i < a.Count(); ++i)
            {
                for (SizeType j = 0; j < b.Count(); ++j)
                {
                    if (used[j] != 0) { continue; }
                    if (a[i] == b[j])
                    {
                        used[j] = 1;
                        ++common;
                        break;
                    }
                }
            }
            if (common == 0) { return 0.0; }
            const Float64 denominator = std::log(static_cast<Float64>(a.Count()) + 1.0) +
                                        std::log(static_cast<Float64>(b.Count()) + 1.0);
            if (denominator <= 0.0) { return 0.0; }
            return static_cast<Float64>(common) / denominator;
        }

        /// <summary>句子排序（与 TextRank::RankSentences 结果一致）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxSentences">最多返回的句子数（&lt;= 0 返回空）。</param>
        /// <param name="damping">阻尼系数。</param>
        /// <param name="iterations">迭代次数。</param>
        /// <returns>按分数降序的句子。</returns>
        static Collections::List<TextRankSentence> RankSentences(
            StringView text, Int32 maxSentences, Float64 damping = 0.85,
            Int32 iterations = 30)
        {
            lastComparedPairs = 0;
            lastCandidatePairs = 0;
            Collections::List<TextRankSentence> results;
            if (maxSentences <= 0) { return results; }
            Collections::List<String> sentences = TextRank::SplitSentences(text);
            const Int32 count = static_cast<Int32>(sentences.Count());
            if (count == 0) { return results; }
            std::vector<Profile> profiles(static_cast<SizeType>(count));
            for (Int32 index = 0; index < count; ++index)
            {
                profiles[static_cast<SizeType>(index)] =
                    BuildProfile(StringView(sentences[static_cast<SizeType>(index)]));
            }
            // 倒排表：词 → 出现过的句子
            Collections::List<Posting> postings;
            for (Int32 sentence = 0; sentence < count; ++sentence)
            {
                const Collections::List<String>& terms =
                    profiles[static_cast<SizeType>(sentence)].Terms;
                for (SizeType index = 0; index < terms.Count(); ++index)
                {
                    AddPosting(postings, terms[index], sentence);
                }
            }
            // 候选位图：只有共享过词的句对才需要算相似度
            std::vector<UInt8> candidate(static_cast<SizeType>(count) *
                                             static_cast<SizeType>(count),
                                         0);
            for (SizeType posting = 0; posting < postings.Count(); ++posting)
            {
                const Collections::List<Int32>& where = postings[posting].Sentences;
                for (SizeType left = 0; left < where.Count(); ++left)
                {
                    for (SizeType right = left + 1; right < where.Count(); ++right)
                    {
                        const Int32 a = where[left] < where[right] ? where[left] : where[right];
                        const Int32 b = where[left] < where[right] ? where[right] : where[left];
                        UInt8& slot = candidate[static_cast<SizeType>(a) *
                                                    static_cast<SizeType>(count) +
                                                static_cast<SizeType>(b)];
                        if (slot == 0)
                        {
                            slot = 1;
                            ++lastCandidatePairs;
                        }
                    }
                }
            }
            // 与 TextRank 相同的 (i, j) 升序求和，保证浮点结果逐位一致
            std::vector<Float64> matrix(static_cast<SizeType>(count) *
                                            static_cast<SizeType>(count),
                                        0.0);
            std::vector<Float64> rowSum(static_cast<SizeType>(count), 0.0);
            for (Int32 i = 0; i < count; ++i)
            {
                for (Int32 j = i + 1; j < count; ++j)
                {
                    if (candidate[static_cast<SizeType>(i) * static_cast<SizeType>(count) +
                                  static_cast<SizeType>(j)] == 0)
                    {
                        continue;
                    }
                    const Float64 similarity =
                        Similarity(profiles[static_cast<SizeType>(i)],
                                   profiles[static_cast<SizeType>(j)]);
                    ++lastComparedPairs;
                    matrix[static_cast<SizeType>(i * count + j)] = similarity;
                    matrix[static_cast<SizeType>(j * count + i)] = similarity;
                    rowSum[static_cast<SizeType>(i)] += similarity;
                    rowSum[static_cast<SizeType>(j)] += similarity;
                }
            }
            const Float64 safeDamping = ClampUnit(damping);
            const Int32 passes = iterations < 1 ? 1 : iterations;
            std::vector<Float64> scores(static_cast<SizeType>(count),
                                        1.0 / static_cast<Float64>(count));
            std::vector<Float64> next(scores.size(), 0.0);
            for (Int32 pass = 0; pass < passes; ++pass)
            {
                const Float64 base = (1.0 - safeDamping) / static_cast<Float64>(count);
                for (Int32 i = 0; i < count; ++i)
                {
                    Float64 sum = 0.0;
                    for (Int32 j = 0; j < count; ++j)
                    {
                        if (j == i) { continue; }
                        const Float64 denominator = rowSum[static_cast<SizeType>(j)];
                        if (denominator <= 0.0) { continue; }
                        sum += matrix[static_cast<SizeType>(j * count + i)] / denominator *
                               scores[static_cast<SizeType>(j)];
                    }
                    next[static_cast<SizeType>(i)] = base + safeDamping * sum;
                }
                scores.swap(next);
            }
            std::vector<Int32> order(static_cast<SizeType>(count));
            std::iota(order.begin(), order.end(), 0);
            std::stable_sort(order.begin(), order.end(), [&scores](Int32 a, Int32 b)
            {
                return scores[static_cast<SizeType>(a)] > scores[static_cast<SizeType>(b)];
            });
            const Int32 limit = maxSentences < count ? maxSentences : count;
            for (Int32 rank = 0; rank < limit; ++rank)
            {
                const Int32 index = order[static_cast<SizeType>(rank)];
                TextRankSentence item;
                item.Text = sentences[static_cast<SizeType>(index)];
                item.Score = scores[static_cast<SizeType>(index)];
                item.Order = index;
                results.PushBack(std::move(item));
            }
            return results;
        }

    private:
        /// <summary>倒排表条目。</summary>
        struct Posting
        {
            /// <summary>词。</summary>
            String Term;
            /// <summary>出现该词的句子下标（已按加入顺序去重）。</summary>
            Collections::List<Int32> Sentences;
        };

        /// <summary>把句子加入某个词的倒排列表（同一句只记一次）。</summary>
        /// <param name="postings">倒排表。</param>
        /// <param name="term">词。</param>
        /// <param name="sentence">句子下标。</param>
        static void AddPosting(Collections::List<Posting>& postings, const String& term,
                               Int32 sentence)
        {
            for (SizeType index = 0; index < postings.Count(); ++index)
            {
                if (postings[index].Term != term) { continue; }
                Collections::List<Int32>& where = postings[index].Sentences;
                if (!where.IsEmpty() && where[where.Count() - 1] == sentence) { return; }
                where.PushBack(sentence);
                return;
            }
            Posting posting;
            posting.Term = term;
            posting.Sentences.PushBack(sentence);
            postings.PushBack(std::move(posting));
        }

        /// <summary>把数值钳制到 0..1（与 TextRank 内部实现一致）。</summary>
        /// <param name="value">输入。</param>
        /// <returns>钳制结果。</returns>
        [[nodiscard]] static Float64 ClampUnit(Float64 value) noexcept
        {
            if (value < 0.0) { return 0.0; }
            if (value > 1.0) { return 1.0; }
            return value;
        }

        /// <summary>最近一次实际计算的句对数。</summary>
        inline static SizeType lastComparedPairs = 0;
        /// <summary>最近一次候选句对数。</summary>
        inline static SizeType lastCandidatePairs = 0;
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_TEXTRANKFAST_H
