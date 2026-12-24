// ============================================================================
//  ASL/Text/TextRank.h
//  TextRank：基于图排序的句子排序与关键词抽取（Mihalcea & Tarau, 2004）。
//
//    * 句子：切分支持 . ! ? ; 与中文 。！？；，按相似度建完全图；
//    * 关键词：在滑动窗口内的词共现图上做加权 PageRank；
//    * 相似度：共同词数 / (log(|A|+1) + log(|B|+1))；
//    * 词法：ASCII 单词按字母/数字串（转小写），CJK 按单个 UTF-8 码点切分，
//      可移除常见英文停用词。
//  适用场景：摘要抽取、标签推荐、文档关键词；不替代分词器与语义模型。
// ============================================================================
#ifndef ASL_TEXT_TEXTRANK_H
#define ASL_TEXT_TEXTRANK_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace ASL::Text
{
    /// <summary>句子排序结果。</summary>
    struct TextRankSentence
    {
        /// <summary>句子原文。</summary>
        String Text;
        /// <summary>TextRank 分数。</summary>
        Float64 Score = 0.0;
        /// <summary>原文中的顺序（从 0 开始）。</summary>
        Int32 Order = 0;
    };

    /// <summary>TextRank 算法实现（纯函数）。</summary>
    class TextRank
    {
    public:
        /// <summary>句子的分词结果（允许重复项）。</summary>
        struct Profile
        {
            /// <summary>词序列。</summary>
            Collections::List<String> Terms;
        };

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
            profile.Terms = Tokenize(sentence);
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

        /// <summary>按标点切分句子。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>句子列表（去除空白与空句）。</returns>
        static Collections::List<String> SplitSentences(StringView text)
        {
            Collections::List<String> sentences;
            String current;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const unsigned char byte = static_cast<unsigned char>(text.Data()[index]);
                bool delimiter = false;
                SizeType skip = 1;
                if (byte == '.' || byte == '!' || byte == '?' || byte == ';' ||
                    byte == '\n' || byte == '\r')
                {
                    delimiter = true;
                }
                else if (byte == 0xE3 && index + 2 < text.Length() &&
                         static_cast<unsigned char>(text.Data()[index + 1]) == 0x80 &&
                         static_cast<unsigned char>(text.Data()[index + 2]) == 0x82)
                {
                    delimiter = true;   // 。
                    skip = 3;
                }
                else if (byte == 0xEF && index + 2 < text.Length() &&
                         static_cast<unsigned char>(text.Data()[index + 1]) == 0xBC)
                {
                    const unsigned char third =
                        static_cast<unsigned char>(text.Data()[index + 2]);
                    if (third == 0x81 || third == 0x9F || third == 0x9B)
                    {
                        delimiter = true;   // ！？；
                        skip = 3;
                    }
                }
                if (delimiter)
                {
                    String segment(current);
                    segment = segment.Trim();
                    if (!segment.IsEmpty()) { sentences.PushBack(segment); }
                    current = String();
                    index += skip;
                    continue;
                }
                current.PushBack(text.Data()[index]);
                ++index;
            }
            String tail(current);
            tail = tail.Trim();
            if (!tail.IsEmpty()) { sentences.PushBack(tail); }
            return sentences;
        }

        /// <summary>切词（ASCII 单词转小写，CJK 按码点）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="removeStopwords">是否移除常见英文停用词。</param>
        /// <returns>词列表。</returns>
        static Collections::List<String> Tokenize(StringView text, bool removeStopwords = true)
        {
            Collections::List<String> tokens;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const unsigned char byte = static_cast<unsigned char>(text.Data()[index]);
                if (IsAsciiWordChar(static_cast<char>(byte)))
                {
                    String word;
                    while (index < text.Length() &&
                           IsAsciiWordChar(text.Data()[index]))
                    {
                        char c = text.Data()[index];
                        if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                        word.PushBack(c);
                        ++index;
                    }
                    if (!word.IsEmpty() && !(removeStopwords && IsStopword(StringView(word))))
                    {
                        tokens.PushBack(word);
                    }
                    continue;
                }
                if (byte >= 0x80)
                {
                    const SizeType length = Utf8Length(byte);
                    if (index + length <= text.Length())
                    {
                        const StringView token(text.Data() + index, length);
                        if (!IsCjkPunctuation(token)) { tokens.PushBack(String(token)); }
                        index += length;
                        continue;
                    }
                }
                ++index;
            }
            return tokens;
        }

        /// <summary>两句相似度（共同词 / 对数长度和）。</summary>
        /// <param name="left">句子 A。</param>
        /// <param name="right">句子 B。</param>
        /// <returns>0..1 左右的相似度。</returns>
        static Float64 Similarity(StringView left, StringView right)
        {
            const Collections::List<String> a = Tokenize(left);
            const Collections::List<String> b = Tokenize(right);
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

        /// <summary>句子排序（抽取式摘要，倒排索引剪枝加速）。</summary>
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
            Collections::List<String> sentences = SplitSentences(text);
            const Int32 count = static_cast<Int32>(sentences.Count());
            if (count == 0) { return results; }
            std::vector<Profile> profiles(static_cast<SizeType>(count));
            for (Int32 index = 0; index < count; ++index)
            {
                profiles[static_cast<SizeType>(index)] =
                    BuildProfile(StringView(sentences[static_cast<SizeType>(index)]));
            }
            // 倒排表：词 -> 出现过的句子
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
            // 与逐对实现相同的 (i, j) 升序求和，保证浮点结果逐位一致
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

        /// <summary>关键词抽取（窗口共现图上的 PageRank）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxKeywords">最多返回的关键词数（&lt;= 0 返回空）。</param>
        /// <param name="window">共现窗口（词距）。</param>
        /// <param name="damping">阻尼系数。</param>
        /// <param name="iterations">迭代次数。</param>
        /// <returns>按分数降序的关键词。</returns>
        static Collections::List<String> Keywords(StringView text, Int32 maxKeywords,
                                                  Int32 window = 2, Float64 damping = 0.85,
                                                  Int32 iterations = 30)
        {
            Collections::List<String> results;
            if (maxKeywords <= 0) { return results; }
            const Collections::List<String> tokens = Tokenize(text);
            if (tokens.Count() == 0) { return results; }
            // 建立词表（保留首次出现顺序，最多 512 个不同词）
            const SizeType vocabularyLimit = 512;
            std::vector<String> words;
            std::vector<Int32> sequence(tokens.Count(), -1);
            for (SizeType index = 0; index < tokens.Count(); ++index)
            {
                const String& token = tokens[index];
                Int32 found = -1;
                for (SizeType word = 0; word < words.size(); ++word)
                {
                    if (words[word] == token) { found = static_cast<Int32>(word); break; }
                }
                if (found < 0)
                {
                    if (words.size() >= vocabularyLimit) { continue; }
                    found = static_cast<Int32>(words.size());
                    words.push_back(token);
                }
                sequence[index] = found;
            }
            const Int32 count = static_cast<Int32>(words.size());
            if (count == 0) { return results; }
            std::vector<Float64> matrix(static_cast<SizeType>(count * count), 0.0);
            std::vector<Float64> rowSum(static_cast<SizeType>(count), 0.0);
            const Int32 span = window < 1 ? 1 : window;
            for (SizeType index = 0; index < sequence.size(); ++index)
            {
                if (sequence[index] < 0) { continue; }
                for (Int32 step = 1; step <= span; ++step)
                {
                    const SizeType other = index + static_cast<SizeType>(step);
                    if (other >= sequence.size()) { break; }
                    const Int32 left = sequence[index];
                    const Int32 right = sequence[other];
                    if (right < 0 || left == right) { continue; }
                    matrix[static_cast<SizeType>(left * count + right)] += 1.0;
                    matrix[static_cast<SizeType>(right * count + left)] += 1.0;
                    rowSum[static_cast<SizeType>(left)] += 1.0;
                    rowSum[static_cast<SizeType>(right)] += 1.0;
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
            const Int32 limit = maxKeywords < count ? maxKeywords : count;
            for (Int32 rank = 0; rank < limit; ++rank)
            {
                results.PushBack(words[static_cast<SizeType>(order[static_cast<SizeType>(rank)])]);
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

        /// <summary>最近一次实际计算的句对数。</summary>
        inline static SizeType lastComparedPairs = 0;
        /// <summary>最近一次候选句对数。</summary>
        inline static SizeType lastCandidatePairs = 0;

        /// <summary>是否为 ASCII 单词字符（字母或数字）。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] static bool IsAsciiWordChar(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9');
        }

        /// <summary>按 UTF-8 首字节推断码点长度。</summary>
        /// <param name="lead">首字节。</param>
        /// <returns>1..4。</returns>
        [[nodiscard]] static SizeType Utf8Length(unsigned char lead) noexcept
        {
            if ((lead & 0x80) == 0) { return 1; }
            if ((lead & 0xE0) == 0xC0) { return 2; }
            if ((lead & 0xF0) == 0xE0) { return 3; }
            if ((lead & 0xF8) == 0xF0) { return 4; }
            return 1;
        }

        /// <summary>是否为常见英文停用词。</summary>
        /// <param name="token">已转小写的词。</param>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] static bool IsStopword(StringView token)
        {
            static const char* const words[] = {
                "a", "an", "and", "are", "as", "at", "be", "been", "but", "by", "can",
                "do", "does", "for", "from", "had", "has", "have", "he", "her", "his",
                "i", "if", "in", "is", "it", "its", "not", "of", "on", "or", "our",
                "she", "so", "that", "the", "their", "them", "then", "there", "they",
                "this", "to", "was", "we", "were", "will", "with", "you", "your"
            };
            for (const char* word : words)
            {
                if (token == StringView(word)) { return true; }
            }
            return false;
        }

        /// <summary>是否为常见 CJK 标点（不参与切词）。</summary>
        /// <param name="token">UTF-8 码点。</param>
        /// <returns>是标点返回 true。</returns>
        [[nodiscard]] static bool IsCjkPunctuation(StringView token) noexcept
        {
            if (token.Length() != 3) { return false; }
            const unsigned char a = static_cast<unsigned char>(token.Data()[0]);
            const unsigned char b = static_cast<unsigned char>(token.Data()[1]);
            const unsigned char c = static_cast<unsigned char>(token.Data()[2]);
            // 。、〈〉《》「」『』【】〔〕
            if (a == 0xE3 && ((b == 0x80 && (c == 0x81 || c == 0x82 || c == 0x8B ||
                                              c == 0x8C || c == 0x89 || c == 0x8A)) ||
                              (b == 0x80 && (c == 0x9C || c == 0x9D)))) { return true; }
            // ，．；：！？（）［］｛｝
            if (a == 0xEF && b == 0xBC)
            {
                if (c == 0x8C || c == 0x8E || c == 0x9B || c == 0x9A || c == 0x81 ||
                    c == 0x9F || c == 0x88 || c == 0x89 || c == 0xBB || c == 0xBD ||
                    c == 0x9B || c == 0x9D)
                {
                    return true;
                }
            }
            // “”‘’（E2 80 9C/9D/98/99）
            if (a == 0xE2 && b == 0x80 &&
                (c == 0x9C || c == 0x9D || c == 0x98 || c == 0x99))
            {
                return true;
            }
            return false;
        }

        /// <summary>把数值钳制到 0..1。</summary>
        /// <param name="value">输入。</param>
        /// <returns>钳制结果。</returns>
        [[nodiscard]] static Float64 ClampUnit(Float64 value) noexcept
        {
            if (value < 0.0) { return 0.0; }
            if (value > 1.0) { return 1.0; }
            return value;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_TEXTRANK_H
