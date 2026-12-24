#pragma once

// ============================================================================
//  ASL/MachineLearning/BytePairEncoder.h
//  字节级 BPE：合并学习 / 编码 / 解码（GPT 类分词器的最小实现）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Transformer/语言模型需要把文本切成子词单元；BPE 是最常见的一种。本模块在
//  字节（0..255）之上学习合并规则：每轮统计相邻对，选最高频对生成新 ID，
//  直到达到目标合并数。纯字节输入保证任意 UTF-8 都能无损往返。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 训练语料是 `vector<vector<UInt32>>`，初值应为字节；新 ID 从 256 开始；
//  * 每轮用有序 map 统计 pair，频数相同时取字典序最小的 pair，保证确定性；
//  * 编码按“当前最小合并 rank”反复合并所有出现位置，等价于按学习顺序应用；
//  * 解码用显式栈展开合并树，避免深链递归；
//  * 训练合并数可超过实际 pair 数，遇到没有 pair 时提前停止。
//
//  边界
//  --------------------------------------------------------------------------
//  * 空语料返回 0 合并；空序列不参与统计；
//  * Decode 遇到未知 ID 时跳过该 ID（不抛异常），便于容错；
//  * 只实现字节 BPE，不做 Unicode 归一化、特殊 token 或预分词。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <map>
#include <utility>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>字节级 BPE 编解码器。</summary>
    class BytePairEncoder final
    {
    private:
        /// <summary>一条合并规则：新 ID = 256 + 下标。</summary>
        std::vector<std::pair<UInt32, UInt32>> merges_;

        /// <summary>替换序列中的某个 pair。</summary>
        static void ReplacePair(std::vector<UInt32>& sequence, UInt32 left,
                                UInt32 right, UInt32 replacement)
        {
            std::vector<UInt32> merged;
            merged.reserve(sequence.size());
            for (SizeType i = 0; i < sequence.size(); )
            {
                if (i + 1 < sequence.size() && sequence[i] == left
                    && sequence[i + 1] == right)
                {
                    merged.push_back(replacement);
                    i += 2;
                }
                else
                {
                    merged.push_back(sequence[i]);
                    ++i;
                }
            }
            sequence.swap(merged);
        }

    public:
        /// <summary>构造 <c>BytePairEncoder</c>：按参数初始化实例。</summary>
        BytePairEncoder() = default;

        /// <summary>从语料学习合并规则。</summary>
        /// <param name="corpus">语料（每项是一串字节/已有 token）。</param>
        /// <param name="mergeCount">目标合并数。</param>
        /// <returns>训练好的编码器。</returns>
        [[nodiscard]] static BytePairEncoder Train(
            const std::vector<std::vector<UInt32>>& corpus, UInt32 mergeCount)
        {
            BytePairEncoder encoder;
            std::vector<std::vector<UInt32>> work = corpus;
            for (UInt32 iteration = 0; iteration < mergeCount; ++iteration)
            {
                std::map<std::pair<UInt32, UInt32>, UInt32> counts;
                for (const std::vector<UInt32>& sequence : work)
                {
                    for (SizeType i = 0; i + 1 < sequence.size(); ++i)
                    {
                        ++counts[{sequence[i], sequence[i + 1]}];
                    }
                }
                if (counts.empty()) { break; }
                std::pair<UInt32, UInt32> best = counts.begin()->first;
                UInt32 bestCount = 0;
                for (const auto& entry : counts)
                {
                    if (entry.second > bestCount)
                    {
                        best = entry.first;
                        bestCount = entry.second;
                    }
                }
                const UInt32 replacement = 256
                    + static_cast<UInt32>(encoder.merges_.size());
                encoder.merges_.push_back(best);
                for (std::vector<UInt32>& sequence : work)
                {
                    ReplacePair(sequence, best.first, best.second, replacement);
                }
            }
            return encoder;
        }

        /// <summary>合并规则数。</summary>
        [[nodiscard]] UInt32 MergeCount() const noexcept
        {
            return static_cast<UInt32>(merges_.size());
        }

        /// <summary>词表大小（256 + 合并数）。</summary>
        [[nodiscard]] UInt32 VocabularySize() const noexcept
        {
            return 256u + static_cast<UInt32>(merges_.size());
        }

        /// <summary>编码一串 token。</summary>
        /// <param name="symbols">输入 token。</param>
        /// <returns>合并后的 token。</returns>
        [[nodiscard]] std::vector<UInt32> Encode(
            const std::vector<UInt32>& symbols) const
        {
            std::vector<UInt32> result = symbols;
            if (merges_.empty()) { return result; }

            std::map<std::pair<UInt32, UInt32>, UInt32> ranks;
            for (UInt32 rank = 0; rank < merges_.size(); ++rank)
            {
                ranks.emplace(merges_[rank], rank);
            }
            for (;;)
            {
                SizeType bestPosition = result.size();
                UInt32 bestRank = static_cast<UInt32>(-1);
                std::pair<UInt32, UInt32> bestPair{0, 0};
                for (SizeType i = 0; i + 1 < result.size(); ++i)
                {
                    const auto found = ranks.find({result[i], result[i + 1]});
                    if (found != ranks.end() && found->second < bestRank)
                    {
                        bestRank = found->second;
                        bestPosition = i;
                        bestPair = found->first;
                    }
                }
                if (bestPosition == result.size()) { break; }
                ReplacePair(result, bestPair.first, bestPair.second,
                            256u + bestRank);
            }
            return result;
        }

        /// <summary>编码一段文本（按字节）。</summary>
        [[nodiscard]] std::vector<UInt32> Encode(StringView text) const
        {
            std::vector<UInt32> symbols;
            symbols.reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                symbols.push_back(static_cast<UInt32>(
                    static_cast<UInt8>(text[i])));
            }
            return Encode(symbols);
        }

        /// <summary>把 token 展开成字节。</summary>
        /// <param name="ids">token。</param>
        /// <returns>字节序列；未知 ID 被跳过。</returns>
        [[nodiscard]] std::vector<UInt32> DecodeToSymbols(
            const std::vector<UInt32>& ids) const
        {
            std::vector<UInt32> output;
            output.reserve(ids.size());
            std::vector<UInt32> stack(ids.rbegin(), ids.rend());
            while (!stack.empty())
            {
                const UInt32 id = stack.back();
                stack.pop_back();
                if (id < 256)
                {
                    output.push_back(id);
                    continue;
                }
                const UInt32 index = id - 256;
                if (index >= merges_.size()) { continue; }
                stack.push_back(merges_[index].second);
                stack.push_back(merges_[index].first);
            }
            return output;
        }

        /// <summary>解码为字节串。</summary>
        /// <param name="ids">token。</param>
        /// <returns>原始字节（可含 NUL）。</returns>
        [[nodiscard]] String Decode(const std::vector<UInt32>& ids) const
        {
            const std::vector<UInt32> bytes = DecodeToSymbols(ids);
            String text;
            text.Resize(bytes.size());
            char* data = text.MutableData();
            for (SizeType i = 0; i < bytes.size(); ++i)
            {
                data[i] = static_cast<char>(bytes[i] & 0xFFu);
            }
            return text;
        }
    };
}  // namespace ASL::MachineLearning
