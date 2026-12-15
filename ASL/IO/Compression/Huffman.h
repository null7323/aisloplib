#pragma once

// ============================================================================
//  ASL/IO/Compression/Huffman.h
//  独立的 Huffman 编解码器（canonical Huffman，Huffman 1952 / Schwartz 1964）
//
//  为什么是 canonical
//  --------------------------------------------------------------------------
//  经典 Huffman(1952) 树只唯一确定"每个符号的码长"，并不唯一确定码字本身：
//  不同的左右子树摆放会得到不同但等价的码字，解码端必须同时拿到整棵树。
//  canonical（规范）Huffman 则规定：先对所有符号求出码长，再把符号按
//  (码长, 符号值) 升序排序，顺序分配递增的码字。这样码字完全由"码长表 +
//  符号序号"决定，解码端只需 256 字节的码长表即可重建全部解码信息，
//  这正是 DEFLATE(RFC 1951)、BZIP2、JPEG 等格式采用 canonical 码的原因。
//
//  字节内的位序
//  --------------------------------------------------------------------------
//  本模块统一 MSB-first：码字的最高位先写入字节流的最高位。这是网络字节序
//  惯例，与 DEFLATE 的 LSB-first 相反，但便于人肉核对 canonical 码字。
//
//  末尾填充 bit（重要，使用契约）
//  --------------------------------------------------------------------------
//  Encode 只返回字节列表，末尾不足 8 位补 0，因此 output.Count()*8 可能大于
//  真实有效位数。若把填充位也交给 Decode，它们会被解成额外符号（例如单符号
//  码 "0" 会把每个填充 0 解成一个符号）。本实现不改 API、不加 EOF 符号，
//  而是让 Decode 严格只消费前 bitLength 个 bit：调用方需传入精确有效位数，
//  即 sum_i CodeLengths()[data[i]]。这样填充位落在消费区间之外，天然被忽略。
//  Decode 对区间内无法匹配的非法码返回 false；结尾若残留半个码字，说明位数
//  与码表不匹配或码流损坏，同样返回 false。探针按此契约计算 bitLength。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"

#include <algorithm>
#include <queue>
#include <vector>

namespace ASL::IO::Compression
{
    /// <summary>
    /// 一个 canonical Huffman 码字。<c>Code</c> 按 MSB 对齐存放在 UInt64 的低
    /// <c>Length</c> 位中；<c>Length</c> 为 0 表示该符号不在码表中（频率 0）。
    /// </summary>
    /// <remarks>
    /// 长度上限 64 与 <c>UInt64</c> 的宽度一致：canonical 码字最长不会超过
    /// 存储它的整数位数，否则无法在固定 64 位内表示一个码字。
    /// </remarks>
    struct HuffmanCode final
    {
        /// <summary>码字数值，只有低 <c>Length</c> 位有效。</summary>
        UInt64 Code = 0;

        /// <summary>码字位长，0 表示符号未参与编码；有效范围 0..64。</summary>
        UInt8 Length = 0;
    };

    namespace Implementation
    {
        // --------------------------------------------------------------------
        //  构造 Huffman 树的内部节点
        // --------------------------------------------------------------------

        /// <summary>Huffman 树节点；叶子用 <c>Symbol</c> >= 0 标识，内部节点为 -1。</summary>
        struct HuffmanTreeNode final
        {
            /// <summary>字段 <c>Frequency</c>：保存所属类型的状态。</summary>
            UInt64 Frequency;
            /// <summary>字段 <c>Symbol</c>：保存所属类型的状态。</summary>
            Int32 Symbol;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            Int32 Left;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            Int32 Right;
            UInt32 Order;  // 确定性 tie-break 键：叶子用符号值，内部节点用创建序号
        };

        /// <summary>最小堆比较器：频率小者优先，频率相同用 <c>Order</c> 小者优先。</summary>
        /// <remarks>
        /// 频率相同时若不固定次序，堆的实现细节会左右码长分配，导致同一输入
        /// 在不同 STL 上产生不同码表。用 (frequency, order) 双键消除这种不确定性。
        /// </remarks>
        struct HuffmanNodeComparer final
        {
            /// <summary>字段 <c>Nodes</c>：保存所属类型的状态。</summary>
            const std::vector<HuffmanTreeNode>* Nodes;

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            bool operator()(Int32 a, Int32 b) const noexcept
            {
                const HuffmanTreeNode& x = (*Nodes)[static_cast<SizeType>(a)];
                const HuffmanTreeNode& y = (*Nodes)[static_cast<SizeType>(b)];
                if (x.Frequency != y.Frequency)
                {
                    return x.Frequency > y.Frequency;  // priority_queue 是最大堆，反转即最小堆
                }
                return x.Order > y.Order;
            }
        };

        /// <summary>按 (码长, 符号值) 排序，canonical 分配的硬性次序。</summary>
        inline bool HuffmanSymbolLess(UInt8 leftLength, Int32 leftSymbol,
                                      UInt8 rightLength, Int32 rightSymbol) noexcept
        {
            if (leftLength != rightLength)
            {
                return leftLength < rightLength;
            }
            return leftSymbol < rightSymbol;
        }

        /// <summary>从频率表求每个符号的 Huffman 码长，写入 <paramref name="lengths"/>。</summary>
        /// <param name="frequency">256 项频率表，允许为 0。</param>
        /// <param name="lengths">输出：256 项码长表，调用方需清零或覆盖全部项。</param>
        /// <remarks>
        /// 三个退化情形：
        ///   1. 全 0 频率：无法从频率推断"哪些符号出现过"，于是给全部 256 个符号
        ///      等长的 8 bit 码（canonical 分配后恰好是 code == symbol 的恒等码），
        ///      任意字节都能编解码；
        ///   2. 单符号：Huffman 树只有一个叶子，强制给 1 bit，保证码长至少为 1
        ///      （0 bit 码无法在数据流中区分两个相邻符号）；
        ///   3. 树深超过 64：UInt64 装不下更长的 canonical 码，退回情形 1 的
        ///      8 bit 等长码以保证正确性（牺牲压缩率，不牺牲往返一致性）。
        /// </remarks>
        inline void BuildHuffmanLengths(const UInt64 frequency[256], UInt8 lengths[256])
        {
            Int32 nonzeroCount = 0;
            Int32 soleSymbol = 0;
            for (Int32 symbol = 0; symbol < 256; ++symbol)
            {
                lengths[static_cast<SizeType>(symbol)] = 0;
                if (frequency[static_cast<SizeType>(symbol)] != 0)
                {
                    ++nonzeroCount;
                    soleSymbol = symbol;
                }
            }

            if (nonzeroCount == 0)
            {
                for (Int32 symbol = 0; symbol < 256; ++symbol)
                {
                    lengths[static_cast<SizeType>(symbol)] = 8;
                }
                return;
            }

            if (nonzeroCount == 1)
            {
                lengths[static_cast<SizeType>(soleSymbol)] = 1;
                return;
            }

            // 仅把正频率符号建为叶子；0 频率符号不进树（它们理应不出现在数据中）。
            std::vector<HuffmanTreeNode> nodes;
            nodes.reserve(511);  // 最多 256 叶 + 255 内部节点
            for (Int32 symbol = 0; symbol < 256; ++symbol)
            {
                const UInt64 f = frequency[static_cast<SizeType>(symbol)];
                if (f != 0)
                {
                    nodes.push_back(HuffmanTreeNode{ f, symbol, -1, -1,
                                                     static_cast<UInt32>(symbol) });
                }
            }

            HuffmanNodeComparer comparer{ &nodes };
            std::priority_queue<Int32, std::vector<Int32>, HuffmanNodeComparer> heap(comparer);
            for (SizeType index = 0; index < nodes.size(); ++index)
            {
                heap.push(static_cast<Int32>(index));
            }

            UInt32 nextOrder = 256;  // 内部节点的 tie-break 键，避开叶子的 0..255
            while (heap.size() > 1)
            {
                const Int32 left = heap.top();
                heap.pop();
                const Int32 right = heap.top();
                heap.pop();

                HuffmanTreeNode parent;
                parent.Frequency = nodes[static_cast<SizeType>(left)].Frequency +
                                   nodes[static_cast<SizeType>(right)].Frequency;
                parent.Symbol = -1;
                parent.Left = left;
                parent.Right = right;
                parent.Order = nextOrder++;

                const Int32 parentIndex = static_cast<Int32>(nodes.size());
                nodes.push_back(parent);
                heap.push(parentIndex);
            }

            // 迭代式遍历树求深度，避免深树上的递归调用。
            struct TraversalFrame
            {
                Int32 Node;
                UInt8 Depth;
            };

            UInt8 maxLength = 0;
            std::vector<TraversalFrame> stack;
            stack.push_back(TraversalFrame{ heap.top(), 0 });
            while (!stack.empty())
            {
                const TraversalFrame frame = stack.back();
                stack.pop_back();
                const HuffmanTreeNode& node = nodes[static_cast<SizeType>(frame.Node)];
                if (node.Symbol >= 0)
                {
                    const UInt8 leafDepth = frame.Depth == 0 ? static_cast<UInt8>(1) : frame.Depth;
                    lengths[static_cast<SizeType>(node.Symbol)] = leafDepth;
                    maxLength = (std::max)(maxLength, leafDepth);
                }
                else
                {
                    stack.push_back(TraversalFrame{ node.Left, static_cast<UInt8>(frame.Depth + 1) });
                    stack.push_back(TraversalFrame{ node.Right, static_cast<UInt8>(frame.Depth + 1) });
                }
            }

            if (maxLength > 64)
            {
                // depth 可能超过 UInt64 容量（偏斜频率分布），退回等长码保正确性。
                for (Int32 symbol = 0; symbol < 256; ++symbol)
                {
                    lengths[static_cast<SizeType>(symbol)] = 8;
                }
            }
        }

        /// <summary>依据码长表分配 canonical 码字（Huffman 树形状不再参与）。</summary>
        /// <param name="lengths">256 项码长表。</param>
        /// <param name="codes">输出：256 项码字表，全部项都会被覆盖。</param>
        /// <remarks>
        /// 规则：按 (length, symbol) 升序，首码字为 0；每遇到一个更长码长，
        /// 当前码字左移 (新长度 - 旧长度) 位，随后 +1。这样生成的码字集合
        /// 前缀无关，且与树的具体左右摆放无关，解码端只靠码长表即可还原。
        /// </remarks>
        inline void AssignCanonicalCodes(const UInt8 lengths[256], HuffmanCode codes[256])
        {
            for (Int32 symbol = 0; symbol < 256; ++symbol)
            {
                codes[static_cast<SizeType>(symbol)] = HuffmanCode{};
            }

            std::vector<Int32> ordered;
            ordered.reserve(256);
            for (Int32 symbol = 0; symbol < 256; ++symbol)
            {
                if (lengths[static_cast<SizeType>(symbol)] != 0)
                {
                    ordered.push_back(symbol);
                }
            }

            std::sort(ordered.begin(), ordered.end(),
                      [lengths](Int32 a, Int32 b)
                      {
                          return HuffmanSymbolLess(lengths[static_cast<SizeType>(a)], a,
                                                   lengths[static_cast<SizeType>(b)], b);
                      });

            UInt64 code = 0;
            UInt8 previousLength = 0;
            bool first = true;
            for (Int32 symbol : ordered)
            {
                const UInt8 currentLength = lengths[static_cast<SizeType>(symbol)];
                if (first)
                {
                    code = 0;
                    first = false;
                }
                else
                {
                    code <<= static_cast<Int32>(currentLength - previousLength);
                }
                previousLength = currentLength;

                codes[static_cast<SizeType>(symbol)].Code = code;
                codes[static_cast<SizeType>(symbol)].Length = currentLength;
                ++code;
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  HuffmanEncoder
    // ========================================================================
    /// <summary>
    /// canonical Huffman 编码器：由 256 项频率表构造码表，并把字节流按 MSB-first
    /// 打包为压缩后的字节流。
    /// </summary>
    /// <remarks>
    /// 典型用法：先用样本统计出 frequency，构造编码器，把 <c>CodeTable()</c> 和
    /// <c>CodeLengths()</c> 随数据一起交给解码端，再调用 <c>Encode()</c>。
    /// 编解码两端必须使用同一份频率表构造出的码表。
    /// </remarks>
    class HuffmanEncoder final
    {
    private:
        HuffmanCode codeTable[256];
        UInt8 codeLengths[256];

    public:
        /// <summary>由频率表构造 canonical 码表。</summary>
        /// <param name="frequency">256 项频率表；项值为 0 表示该符号不参与编码。</param>
        /// <remarks>
        /// 频率相同按符号值 tie-break，保证不同实现得到相同码长。全 0、单符号、
        /// 超深树等退化情形的处理见 <c>Implementation::BuildHuffmanLengths</c>。
        /// </remarks>
        explicit HuffmanEncoder(const UInt64 frequency[256])
        {
            Implementation::BuildHuffmanLengths(frequency, codeLengths);
            Implementation::AssignCanonicalCodes(codeLengths, codeTable);
        }

        /// <summary>把数据编码为 MSB-first 的字节流。</summary>
        /// <param name="data">输入字节起点。</param>
        /// <param name="length">输入字节数。</param>
        /// <returns>压缩后的字节列表；末尾不足 8 位补 0。</returns>
        /// <remarks>
        /// 前置条件：数据中出现的每个字节在构造频率表里都应为正频率（全 0 频率
        /// 的退化表除外，那时所有符号都有 8 bit 码）。空的 <paramref name="data"/>
        /// 或 <paramref name="length"/> 为 0 返回空列表。
        /// 解码时必须传入精确有效位数，计算方法见类级注释的"末尾填充 bit"。
        /// </remarks>
        [[nodiscard]] Collections::List<Byte> Encode(const Byte* data, SizeType length) const
        {
            Collections::List<Byte> output;
            if (data == nullptr || length == 0)
            {
                return output;
            }

            Byte current = 0;
            UInt8 filledBits = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const HuffmanCode& symbolCode = codeTable[data[index]];
                for (Int32 bit = static_cast<Int32>(symbolCode.Length) - 1; bit >= 0; --bit)
                {
                    const UInt64 one = static_cast<UInt64>(1);
                    current = static_cast<Byte>((current << 1) |
                                                static_cast<Byte>((symbolCode.Code >> bit) & one));
                    ++filledBits;
                    if (filledBits == 8)
                    {
                        output.PushBack(current);
                        current = 0;
                        filledBits = 0;
                    }
                }
            }

            // 把最后不足一字节的部分左对齐后补 0 写出。
            if (filledBits != 0)
            {
                output.PushBack(static_cast<Byte>(current << (8 - filledBits)));
            }
            return output;
        }

        /// <summary>返回 256 项只读码字表，供解码端构造 <c>HuffmanDecoder</c>。</summary>
        /// <returns>指向内部 256 项数组的指针，生命周期与编码器相同。</returns>
        [[nodiscard]] const HuffmanCode* CodeTable() const noexcept
        {
            return codeTable;
        }

        /// <summary>返回 256 项只读码长表（每项 0..64），随码字表一起传给解码端。</summary>
        /// <returns>指向内部 256 项数组的指针，生命周期与编码器相同。</returns>
        /// <remarks>解码端可用它计算精确有效位数：sum_i CodeLengths()[data[i]]。</remarks>
        [[nodiscard]] const UInt8* CodeLengths() const noexcept
        {
            return codeLengths;
        }
    };

    // ========================================================================
    //  HuffmanDecoder
    // ========================================================================
    /// <summary>
    /// canonical Huffman 解码器：用 256 项码字表 + 码长表重建 first-code/index
    /// 加速表，逐 bit（MSB-first）还原字节流。
    /// </summary>
    /// <remarks>
    /// 解码复杂度 O(bitLength)，每读一个 bit 只做一次区间比较，不需要遍历树，
    /// 这正是 canonical 码相对"存整棵树"方案的核心优势（first-code/index
    /// 表是 DEFLATE RFC 1951 第 3.2.2 节的标准做法）。
    /// </remarks>
    class HuffmanDecoder final
    {
    private:
        UInt8 maxLength = 0;
        UInt32 sortedCount = 0;
        UInt64 firstCode[65]{};
        UInt32 firstIndex[65]{};
        UInt32 countByLength[65]{};
        Int32 sortedSymbols[256]{};

    public:
        /// <summary>由编码端的码字表与码长表构造解码加速表。</summary>
        /// <param name="table">编码器返回的 256 项码字表。</param>
        /// <param name="lengths">编码器返回的 256 项码长表。</param>
        /// <remarks>传入的指针内容会被立即复制，调用方随后释放也能正常工作。</remarks>
        HuffmanDecoder(const HuffmanCode table[256], const UInt8 lengths[256])
        {
            (void)table;  // canonical 解码只需码长 + 排序后的符号；码字数值可重建，保留形参以匹配 API。

            for (Int32 symbol = 0; symbol < 256; ++symbol)
            {
                const UInt8 length = lengths[static_cast<SizeType>(symbol)];
                if (length == 0 || length > 64)
                {
                    continue;
                }
                ++countByLength[length];
                sortedSymbols[sortedCount++] = symbol;
                if (length > maxLength)
                {
                    maxLength = length;
                }
            }

            std::sort(sortedSymbols, sortedSymbols + sortedCount,
                      [lengths](Int32 a, Int32 b)
                      {
                          return Implementation::HuffmanSymbolLess(
                              lengths[static_cast<SizeType>(a)], a,
                              lengths[static_cast<SizeType>(b)], b);
                      });

            // canonical first-code 公式：first[len] = (first[len-1] + count[len-1]) << 1
            UInt64 code = 0;
            UInt32 index = 0;
            for (UInt32 length = 1; length <= maxLength; ++length)
            {
                firstCode[length] = code;
                firstIndex[length] = index;
                index += countByLength[length];
                code = (code + countByLength[length]) << 1;
            }
        }

        /// <summary>从 MSB-first 位流解码 <paramref name="bitLength"/> 个 bit。</summary>
        /// <param name="bitstream">位流起点；调用方需保证有 ceil(bitLength/8) 个字节。</param>
        /// <param name="bitLength">精确有效位数，不必是 8 的倍数。0 表示空输入。</param>
        /// <param name="out">解码出的字节追加到该列表（不清空，便于拼接多段）。</param>
        /// <returns>全部 bit 成功匹配返回 true；遇到非法码字返回 false。</returns>
        /// <remarks>
        /// 只消费前 <paramref name="bitLength"/> 个 bit，因此 Encode 写入的末尾
        /// 填充位不会变成额外符号。区间内一旦累积位数超过 maxLength 仍无匹配，
        /// 说明码表不一致或数据损坏，返回 false；结尾残留不完整码字同样返回
        /// false —— 因为精确 bitLength 一定结束在码字边界上，残留即意味着损坏。
        /// </remarks>
        [[nodiscard]] bool Decode(const Byte* bitstream, SizeType bitLength,
                                  Collections::List<Byte>& out) const
        {
            if (bitLength == 0)
            {
                return true;
            }
            if (bitstream == nullptr || maxLength == 0)
            {
                return false;
            }

            UInt64 code = 0;
            UInt8 length = 0;
            for (SizeType bitPosition = 0; bitPosition < bitLength; ++bitPosition)
            {
                const UInt8 bit = static_cast<UInt8>(
                    (bitstream[bitPosition >> 3] >> (7 - (bitPosition & 7))) & 1u);
                code = (code << 1) | bit;
                ++length;

                if (length <= maxLength)
                {
                    const UInt64 first = firstCode[length];
                    const UInt32 count = countByLength[length];
                    if (code >= first && (code - first) < static_cast<UInt64>(count))
                    {
                        // 差值已确认 < count <= 256，转 UInt32 不会截断。
                        const UInt32 slot = firstIndex[length] +
                                            static_cast<UInt32>(code - first);
                        out.PushBack(static_cast<Byte>(sortedSymbols[slot]));
                        code = 0;
                        length = 0;
                        continue;
                    }
                }

                if (length > maxLength)
                {
                    return false;  // 累积位数已超过任何合法码长：非法码 / 码表不匹配
                }
            }

            // 精确 bitLength 必然结束在码字边界；残留半个码字即为位数不符 / 损坏。
            return length == 0;
        }
    };
}  // namespace ASL::IO::Compression
