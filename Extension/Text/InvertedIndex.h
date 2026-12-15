#pragma once

// ============================================================================
//  Extension/InvertedIndex.h
//  内存倒排索引与 BM25 / TF-IDF 检索
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Trie.h 解决前缀查找、StringDistance.h 解决模糊串比较，但「一批文档里
//    哪些与查询最相关」需要的是词项倒排 + 相关性打分。本头提供可直接嵌入
//    本地工具（笔记检索、日志检索、离线帮助系统）的最小实现，不依赖外部
//    搜索引擎，也不做任何网络访问。
//
//  设计取舍（正确性优先）
//  --------------------------------------------------------------------------
//    * 不缓存倒排表、df 与平均文档长度：每次 Search 从当前文档集现场统计。
//      这样 RemoveDocument / AddDocument 覆盖后绝不会出现「缓存的 IDF 指向
//      已删除文档」这类静默错分，代价是检索为线性扫描，适合中小文档集；
//    * 词项规范化：ASCII 字母数字转小写并按连续段切分；CJK 统一表意文字
//      按单字切分（不做词典分词，保证可重现）；其它字节视为分隔符；
//    * 查询词项去重后累加，避免重复词把分数放大；
//    * 排序按分数降序、同分按文档 ID 字典序，结果稳定可测。
//
//  评分公式
//  --------------------------------------------------------------------------
//    idf = ln(1 + (N - df + 0.5) / (df + 0.5))，保证非负；
//    BM25  = idf * tf * (k1 + 1) / (tf + k1 * (1 - b + b * dl / avgdl))；
//    TF-IDF = idf * (1 + ln(tf))。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <unordered_map>
#include <vector>

namespace ASL::Text
{
    /// <summary>相关性打分模型。</summary>
    enum class RetrievalMode : UInt8
    {
        /// <summary>BM25（默认，k1=1.2、b=0.75）。</summary>
        Bm25,
        /// <summary>TF-IDF 变体。</summary>
        TfIdf
    };

    /// <summary>一条检索命中。</summary>
    struct SearchHit
    {
        /// <summary>文档 ID。</summary>
        String DocumentId;
        /// <summary>相关性分数（非负）。</summary>
        Float64 Score = 0.0;
        /// <summary>命中的查询词项数。</summary>
        SizeType MatchedTerms = 0;
    };

    /// <summary>内存倒排索引（BM25 / TF-IDF）。</summary>
    class InvertedIndex final
    {
    private:
        /// <summary>一篇文档的词项频次表。</summary>
        struct Document
        {
            /// <summary>文档 ID。</summary>
            std::string Id;
            /// <summary>词项总数（含重复）。</summary>
            SizeType Length = 0;
            /// <summary>按词项字典序排列的 (term, tf)。</summary>
            std::vector<std::pair<std::string, UInt32>> Terms;
        };

        /// <summary>文档集合。</summary>
        std::vector<Document> documents_;
        /// <summary>
        /// 文档 ID → 下标。没有它时 Find/Contains/AddDocument 都是线性扫描，
        /// 批量建索引（每篇都要先查重）会退化成 O(n²)。
        /// 用无序表：ID 查找不需要有序，删除时重建一次即可。
        /// </summary>
        std::unordered_map<std::string, std::size_t> idIndex_;
        /// <summary>打分模型。</summary>
        RetrievalMode mode_ = RetrievalMode::Bm25;
        /// <summary>BM25 的 k1。</summary>
        Float64 k1_ = 1.2;
        /// <summary>BM25 的 b。</summary>
        Float64 b_ = 0.75;

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>查找文档下标。</summary>
        /// <param name="id">文档 ID。</param>
        /// <returns>下标；不存在时返回 documents_.size()。</returns>
        [[nodiscard]] std::vector<Document>::size_type Find(const std::string& id) const
        {
            const auto found = idIndex_.find(id);
            return found == idIndex_.end()
                       ? documents_.size()
                       : static_cast<std::vector<Document>::size_type>(found->second);
        }

        /// <summary>重建 ID 索引（仅删除文档后调用，O(n)）。</summary>
        void RebuildIdIndex()
        {
            idIndex_.clear();
            idIndex_.reserve(documents_.size());
            for (std::size_t i = 0; i < documents_.size(); ++i)
            {
                idIndex_.emplace(documents_[i].Id, i);
            }
        }

        /// <summary>取文档内某词项的频次。</summary>
        /// <param name="document">文档。</param>
        /// <param name="term">词项。</param>
        /// <returns>频次；不含时返回 0。</returns>
        [[nodiscard]] static UInt32 TermFrequency(const Document& document,
                                                  const std::string& term)
        {
            for (const auto& entry : document.Terms)
            {
                if (entry.first == term) { return entry.second; }
                if (entry.first > term) { break; }
            }
            return 0;
        }

    public:
        /// <summary>构造空索引（BM25）。</summary>
        InvertedIndex() = default;

        /// <summary>以指定打分模型构造空索引。</summary>
        /// <param name="mode">打分模型。</param>
        explicit InvertedIndex(RetrievalMode mode) : mode_(mode) {}

        /// <summary>切分为规范化词项。</summary>
        /// <param name="text">原文。</param>
        /// <returns>词项列表（保持出现顺序，含重复）。</returns>
        [[nodiscard]] static Collections::List<String> Tokenize(const String& text)
        {
            const std::string source = ToStd(text);
            Collections::List<String> result;
            std::string current;
            auto flush = [&result, &current]()
            {
                if (!current.empty())
                {
                    result.Add(MakeString(current));
                    current.clear();
                }
            };
            std::string::size_type index = 0;
            while (index < source.size())
            {
                const unsigned char c = static_cast<unsigned char>(source[index]);
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9'))
                {
                    const char lowered = (c >= 'A' && c <= 'Z')
                                             ? static_cast<char>(c - 'A' + 'a')
                                             : static_cast<char>(c);
                    current += lowered;
                    ++index;
                    continue;
                }
                // UTF-8 三字节的统一表意文字（U+4E00..U+9FFF）按单字成词
                if (c >= 0xE4 && c <= 0xE9 && index + 2 < source.size() &&
                    (static_cast<unsigned char>(source[index + 1]) & 0xC0) == 0x80 &&
                    (static_cast<unsigned char>(source[index + 2]) & 0xC0) == 0x80)
                {
                    const UInt32 codepoint =
                        (static_cast<UInt32>(c & 0x0F) << 12) |
                        (static_cast<UInt32>(static_cast<unsigned char>(source[index + 1]) & 0x3F) << 6) |
                        static_cast<UInt32>(static_cast<unsigned char>(source[index + 2]) & 0x3F);
                    flush();
                    if (codepoint >= 0x4E00 && codepoint <= 0x9FFF)
                    {
                        result.Add(MakeString(source.substr(index, 3)));
                    }
                    index += 3;
                    continue;
                }
                flush();
                ++index;
            }
            flush();
            return result;
        }

        /// <summary>添加（或覆盖）一篇文档。</summary>
        /// <param name="id">文档 ID，不能为空。</param>
        /// <param name="text">正文；空文本会登记为长度 0 的文档。</param>
        /// <returns>ID 合法时 true。</returns>
        bool AddDocument(const String& id, const String& text)
        {
            const std::string key = ToStd(id);
            if (key.empty()) { return false; }
            const auto existing = Find(key);
            if (existing != documents_.size())
            {
                documents_.erase(documents_.begin() + static_cast<std::ptrdiff_t>(existing));
                // 覆盖会让后续文档下标整体前移，ID 索引必须同步重建，
                // 否则 RemoveDocument 会拿着过期下标删错文档。
                RebuildIdIndex();
            }
            Document document;
            document.Id = key;
            const Collections::List<String> tokens = Tokenize(text);
            document.Length = tokens.Count();
            // 词项表始终有序（TermFrequency 依赖有序做提前退出）。
            // 早期实现是"线性查找 + 末尾追加 + 最后统一排序"，
            // 每篇文档的每个词都要扫一遍已收词项，长文档上是 O(n²)；
            // 改成二分定位后，插入即有序，且不需要再 sort 一次。
            for (SizeType i = 0; i < tokens.Count(); ++i)
            {
                const std::string term = ToStd(tokens[i]);
                const auto position = std::lower_bound(
                    document.Terms.begin(), document.Terms.end(), term,
                    [](const auto& entry, const std::string& key) { return entry.first < key; });
                if (position != document.Terms.end() && position->first == term)
                {
                    ++position->second;
                }
                else
                {
                    document.Terms.insert(position, {term, 1U});
                }
            }
            idIndex_.emplace(key, documents_.size());
            documents_.push_back(std::move(document));
            return true;
        }

        /// <summary>删除一篇文档。</summary>
        /// <param name="id">文档 ID。</param>
        /// <returns>原本存在时 true。</returns>
        bool RemoveDocument(const String& id)
        {
            const auto index = Find(ToStd(id));
            if (index == documents_.size()) { return false; }
            documents_.erase(documents_.begin() + static_cast<std::ptrdiff_t>(index));
            RebuildIdIndex();
            return true;
        }

        /// <summary>是否包含文档。</summary>
        /// <param name="id">文档 ID。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(const String& id) const
        {
            return Find(ToStd(id)) != documents_.size();
        }

        /// <summary>文档数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType DocumentCount() const noexcept
        {
            return static_cast<SizeType>(documents_.size());
        }

        /// <summary>全局不同词项数量（词汇表大小）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType TermCount() const
        {
            std::vector<std::string> vocabulary;
            for (const Document& document : documents_)
            {
                for (const auto& entry : document.Terms)
                {
                    vocabulary.push_back(entry.first);
                }
            }
            std::sort(vocabulary.begin(), vocabulary.end());
            vocabulary.erase(std::unique(vocabulary.begin(), vocabulary.end()),
                             vocabulary.end());
            return static_cast<SizeType>(vocabulary.size());
        }

        /// <summary>全部文档的词项总数（含重复）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType TokenCount() const noexcept
        {
            SizeType total = 0;
            for (const Document& document : documents_) { total += document.Length; }
            return total;
        }

        /// <summary>清空索引（保留打分参数）。</summary>
        void Clear() noexcept
        {
            documents_.clear();
            idIndex_.clear();
        }

        /// <summary>设置打分模型。</summary>
        /// <param name="mode">模型。</param>
        void SetMode(RetrievalMode mode) noexcept { mode_ = mode; }

        /// <summary>当前打分模型。</summary>
        /// <returns>模型。</returns>
        [[nodiscard]] RetrievalMode Mode() const noexcept { return mode_; }

        /// <summary>设置 BM25 参数。</summary>
        /// <param name="k1">词频饱和系数，须大于 0。</param>
        /// <param name="b">长度归一化系数，须在 0 到 1 之间。</param>
        /// <returns>参数合法时 true；失败时不改动参数。</returns>
        bool SetBm25Parameters(Float64 k1, Float64 b)
        {
            if (!std::isfinite(k1) || !std::isfinite(b) || k1 <= 0.0 ||
                b < 0.0 || b > 1.0) { return false; }
            k1_ = k1;
            b_ = b;
            return true;
        }

        /// <summary>检索并按相关性排序。</summary>
        /// <param name="query">查询文本。</param>
        /// <param name="topK">最多返回的命中数；0 表示全部。</param>
        /// <param name="requireAllTerms">是否要求命中全部查询词项。</param>
        /// <returns>命中列表。</returns>
        [[nodiscard]] Collections::List<SearchHit> Search(const String& query,
                                                          SizeType topK = 10,
                                                          bool requireAllTerms = false) const
        {
            Collections::List<SearchHit> result;
            if (documents_.empty()) { return result; }
            const Collections::List<String> queryTokens = Tokenize(query);
            std::vector<std::string> terms;
            for (SizeType i = 0; i < queryTokens.Count(); ++i)
            {
                const std::string term = ToStd(queryTokens[i]);
                if (std::find(terms.begin(), terms.end(), term) == terms.end())
                {
                    terms.push_back(term);
                }
            }
            if (terms.empty()) { return result; }

            const Float64 totalDocuments = static_cast<Float64>(documents_.size());
            SizeType totalLength = 0;
            for (const Document& document : documents_) { totalLength += document.Length; }
            Float64 averageLength = static_cast<Float64>(totalLength) / totalDocuments;
            if (averageLength <= 0.0) { averageLength = 1.0; }

            // 每个查询词项只统计一次 df，避免内层重复扫描
            std::vector<Float64> idf;
            idf.reserve(terms.size());
            for (const std::string& term : terms)
            {
                Float64 documentFrequency = 0.0;
                for (const Document& document : documents_)
                {
                    if (TermFrequency(document, term) > 0) { documentFrequency += 1.0; }
                }
                idf.push_back(std::log(1.0 + (totalDocuments - documentFrequency + 0.5) /
                                             (documentFrequency + 0.5)));
            }

            std::vector<SearchHit> hits;
            for (const Document& document : documents_)
            {
                Float64 score = 0.0;
                SizeType matched = 0;
                const Float64 documentLength = static_cast<Float64>(document.Length);
                for (SizeType i = 0; i < terms.size(); ++i)
                {
                    const UInt32 tf = TermFrequency(document, terms[static_cast<SizeType>(i)]);
                    if (tf == 0) { continue; }
                    ++matched;
                    const Float64 frequency = static_cast<Float64>(tf);
                    if (mode_ == RetrievalMode::Bm25)
                    {
                        const Float64 denominator = frequency +
                            k1_ * (1.0 - b_ + b_ * documentLength / averageLength);
                        score += idf[static_cast<SizeType>(i)] * frequency * (k1_ + 1.0) /
                                 denominator;
                    }
                    else
                    {
                        score += idf[static_cast<SizeType>(i)] * (1.0 + std::log(frequency));
                    }
                }
                if (matched == 0) { continue; }
                if (requireAllTerms && matched != terms.size()) { continue; }
                SearchHit hit;
                hit.DocumentId = MakeString(document.Id);
                hit.Score = score;
                hit.MatchedTerms = matched;
                hits.push_back(hit);
            }
            std::sort(hits.begin(), hits.end(),
                      [](const SearchHit& left, const SearchHit& right)
                      {
                          if (left.Score != right.Score) { return left.Score > right.Score; }
                          // 直接比字节范围：比较器里构造 std::string 会在
                          // O(n log n) 次比较中产生同样多次堆分配。
                          const SizeType leftLength = left.DocumentId.Length();
                          const SizeType rightLength = right.DocumentId.Length();
                          const SizeType shared = leftLength < rightLength
                                                      ? leftLength : rightLength;
                          const int order = std::char_traits<char>::compare(
                              left.DocumentId.Data(), right.DocumentId.Data(), shared);
                          if (order != 0) { return order < 0; }
                          return leftLength < rightLength;
                      });
            for (SizeType i = 0; i < hits.size(); ++i)
            {
                if (topK > 0 && result.Count() >= topK) { break; }
                result.Add(hits[static_cast<SizeType>(i)]);
            }
            return result;
        }
    };
}  // namespace ASL::Text
