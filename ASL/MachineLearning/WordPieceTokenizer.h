#pragma once

// ============================================================================
//  ASL/MachineLearning/WordPieceTokenizer.h
//  WordPiece 贪心最长匹配分词（子词前缀 ##）与解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  BytePairEncoder 做的是字节对合并，Transformer 系列模型用的却是 WordPiece：
//  对单词从左到右取最长可匹配子词，非首段加 "##" 前缀，匹配不到就整词 [UNK]。
//  这是 BERT 前置处理的核心，也是唯一能在给定词表下复现的分词规则。
//
//  规则
//  * 词表是 piece → id 的映射；首段用原样 piece，后续用 "##" + 子串；
//  * 每个起点尝试从最长子串往下缩短，命中即停（贪心最长匹配）；
//  * 任何位置匹配不到就返回单个 [UNK]（id 必须为词表中的 0）；
//  * 解码时 id 0 输出 [UNK]，其余去掉 "##" 后直接拼接。
//
//  边界
//  --------------------------------------------------------------------------
//  空词输出空列表；词表为空或缺少 [UNK] 时 Encode 返回 false；指针为空返回 false。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/Dictionary.h"
#include "../Collections/List.h"

namespace ASL::MachineLearning
{
    /// <summary>WordPiece 分词器。</summary>
    class WordPieceTokenizer final
    {
    public:
        /// <summary>[UNK] 的固定 id。</summary>
        static constexpr UInt32 UnknownId = 0;

        /// <summary>构造 <c>WordPieceTokenizer</c>：按参数初始化实例。</summary>
        WordPieceTokenizer() = delete;

        /// <summary>由有序 piece 列表构建词表（下标即 id）。</summary>
        [[nodiscard]] static bool BuildVocabulary(
            const Collections::List<U8String>& pieces,
            Collections::Dictionary<U8String, UInt32>& vocabulary) noexcept
        {
            if (pieces.IsEmpty()) { return false; }
            for (SizeType i = 0; i < pieces.Count(); ++i)
            {
                vocabulary.InsertOrAssign(pieces[i], static_cast<UInt32>(i));
            }
            return vocabulary.Contains(U8String("[UNK]"));
        }

        /// <summary>贪心最长匹配编码。</summary>
        [[nodiscard]] static bool Encode(U8StringView word,
                                          const Collections::Dictionary<U8String, UInt32>& vocabulary,
                                          Collections::List<UInt32>& ids) noexcept
        {
            if (!vocabulary.Contains(U8String("[UNK]"))) { return false; }
            ids.Clear();
            const SizeType length = word.Length();
            SizeType start = 0;
            while (start < length)
            {
                bool found = false;
                for (SizeType end = length; end > start; --end)
                {
                    U8String piece = word.SubView(start, end - start).ToString();
                    if (start > 0)
                    {
                        piece = U8String("##") + piece;
                    }
                    const UInt32* id = vocabulary.TryGetValue(piece);
                    if (id != nullptr)
                    {
                        ids.PushBack(*id);
                        start = end;
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    ids.Clear();
                    ids.PushBack(UnknownId);
                    return true;
                }
            }
            return true;
        }

        /// <summary>把 id 序列解码成字符串（按 piece 拼接）。</summary>
        [[nodiscard]] static bool Decode(const Collections::List<UInt32>& ids,
                                          const Collections::List<U8String>& pieces,
                                          U8String& output) noexcept
        {
            output.Clear();
            for (SizeType i = 0; i < ids.Count(); ++i)
            {
                if (ids[i] >= pieces.Count()) { return false; }
                U8String piece = pieces[static_cast<SizeType>(ids[i])];
                if (piece == U8String("[UNK]"))
                {
                    output += U8String("[UNK]");
                    continue;
                }
                if (piece.Length() >= 2 && piece[0] == '#'
                    && piece[1] == '#')
                {
                    output += piece.SubView(2);
                }
                else
                {
                    output += piece;
                }
            }
            return true;
        }
    };
}  // namespace ASL::MachineLearning
