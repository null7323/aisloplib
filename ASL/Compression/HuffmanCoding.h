#pragma once

// ============================================================================
//  ASL/Compression/HuffmanCoding.h
//  Huffman 码表构造（长度受限）与码长游程编码 —— 与 Deflate 解耦的通用底座
//
//  为什么不直接用 Deflate.h 里的 HuffmanCode
//  --------------------------------------------------------------------------
//  Deflate.h 的 HuffmanCode 只做"给定码长表 → 规范码/解码"这一半，另一半
//  "给定频率 → 码长表"（也就是真正需要算法的一部分）原先散落在编码器内部并且
//  只支持固定码表。本文件把这一半独立出来，并解决三个必须成对出现的问题：
//
//  1. 长度上限。Huffman 树在极端偏斜的频率分布下会退化出超过 15 层的叶子，
//     而 DEFLATE 的码长字段只有 4 位（1~15），超限的码表无法表示。这里同时
//     实现"最优树"和"超限修复"，修复后的码表仍然满足 Kraft 等式（即完备，
//     不存在无法表示的位模式）。
//  2. 完备性。解压端（zlib 的 inflate_table）会拒绝 Kraft 和小于 1 的码表，
//     只有"单个码长为 1 的符号"是唯一例外。因此本文件在构造结束后显式校验
//     Kraft 和，必要时退回"频率平滑"重建，绝不输出一个"能编码但对方解不了"
//     的码表。
//  3. 码长表的传输。码长本身也要编码（DEFLATE 用 19 个符号 + 16/17/18 三个
//     游程符号）。游程规则里"16 必须复用上一个码长"这条约束最容易写错，
//     所以编码与解码都在这里给出，并且互为逆运算。
//
//  设计边界
//  --------------------------------------------------------------------------
//  * 只处理"频率/码长/码字"这类纯数组，不碰位流、不做 I/O，因此可以单独
//    测试，也不会与 Deflate.h 形成包含环。
//  * 不分配堆内存之外的资源，全部函数都标 noexcept：失败通过返回值表达。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

namespace ASL::Compression
{
    // ========================================================================
    //  HuffmanBuilder
    // ========================================================================
    /// <summary>由符号频率构造长度受限的 Huffman 码长表，并分配规范码。</summary>
    /// <remarks>
    /// 全静态、无状态。0 频符号不参与构造（码长为 0，表示该符号不在码表中），
    /// 这与 DEFLATE 的 "length 0 = 未使用" 约定一致。
    /// </remarks>
    class HuffmanBuilder final
    {
    public:
        /// <summary>本实现允许的最大字母表大小。</summary>
        /// <remarks>
        /// 上限存在的意义是让内部临时数组可以放在栈上而不必每次构造都申请堆内存：
        /// 288（DEFLATE 字面量表）、32（距离表）、19（码长表）、256（字节表）都在
        /// 范围内，而 512 已经覆盖到"按 16 位符号切分"的 BWT 后端用量。
        /// </remarks>
        static constexpr UInt32 MaxAlphabet = 512;

        /// <summary>禁用实例化。</summary>
        HuffmanBuilder() = delete;

        /// <summary>由频率表构造长度不超过 <paramref name="maxBits"/> 的码长表。</summary>
        /// <param name="frequencies">每个符号的出现次数；0 表示该符号不使用。</param>
        /// <param name="symbolCount">符号个数，1 ~ <c>MaxAlphabet</c>。</param>
        /// <param name="maxBits">允许的最大码长，通常 15（DEFLATE 主表）或 7（码长表）。</param>
        /// <param name="lengths">输出码长表，长度至少 <paramref name="symbolCount"/>；
        /// 不使用的位置写 0。</param>
        /// <returns>构造成功返回 true；参数非法、没有任何非零频率、或
        /// <paramref name="maxBits"/> 小于 <c>ceil(log2(符号数))</c> 时返回 false。</returns>
        /// <remarks>
        /// 流程分三步：
        /// 1. 用双队列法（Leaves 队列 + 内部结点队列，二者都按权重非降序）建最优树，
        ///    复杂度 O(n log n) 来自排序，合并本身是线性的；
        /// 2. 自根向下计算深度，超过 <paramref name="maxBits"/> 的结点钳到上限并计入
        ///    溢出数，再按 zlib 的"把一个叶子下沉、把两个溢出项提为兄弟"修正码长直方图；
        /// 3. 按频率升序把码长从长到短分配给符号（低频拿长码），最后校验 Kraft 和。
        ///
        /// 第 3 步的校验不是形式主义：历史实现里出现过"修正后总长少一个单位"的
        /// 静默损坏，产物在自家解码器上能过（因为解码器不检查完备性），交给 zlib
        /// 才报 "invalid code lengths"。校验失败时退回"频率平滑"（给所有非零频率
        /// 加同一个常数后重建），这条路必然收敛到接近均匀的树，深度不超过
        /// <c>ceil(log2(符号数)) + 1</c>，因此不会再次超限。
        /// </remarks>
        [[nodiscard]] static bool BuildLengths(const UInt32* frequencies, UInt32 symbolCount,
                                               UInt32 maxBits, UInt8* lengths) noexcept
        {
            if (frequencies == nullptr || lengths == nullptr)
            {
                return false;
            }
            if (symbolCount == 0 || symbolCount > MaxAlphabet)
            {
                return false;
            }
            if (maxBits == 0 || maxBits > MaxCodeBits)
            {
                return false;
            }

            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                lengths[symbol] = 0;
            }

            UInt32 used = 0;
            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                if (frequencies[symbol] != 0)
                {
                    ++used;
                }
            }
            if (used == 0)
            {
                return false;
            }
            if (used == 1)
            {
                // 单符号码表：给一个 1 位码。DEFLATE 明确允许（且只允许）这种不完备表。
                for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
                {
                    if (frequencies[symbol] != 0)
                    {
                        lengths[symbol] = 1;
                        break;
                    }
                }
                return true;
            }
            if (maxBits < CeilLog2(used))
            {
                return false;
            }

            if (BuildOnce(frequencies, symbolCount, maxBits, lengths) && IsComplete(lengths, symbolCount, maxBits))
            {
                return true;
            }

            // 兜底：把频率压平后重建。加常数保持相对顺序，因此结果仍是"较频繁的符号
            // 码更短"，只是不再是最优树——比输出一个非法码表要好得多。
            UInt32 smoothing = 1;
            for (UInt32 attempt = 0; attempt < 24; ++attempt)
            {
                UInt32 smoothed[MaxAlphabet] = {};
                for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
                {
                    if (frequencies[symbol] != 0)
                    {
                        const UInt64 boosted = static_cast<UInt64>(frequencies[symbol]) + smoothing;
                        smoothed[symbol] = (boosted > 0xFFFFFFFFull)
                            ? 0xFFFFFFFFu
                            : static_cast<UInt32>(boosted);
                    }
                }
                if (BuildOnce(smoothed, symbolCount, maxBits, lengths) &&
                    IsComplete(lengths, symbolCount, maxBits))
                {
                    return true;
                }
                smoothing <<= 1;
            }
            return false;
        }

        /// <summary>按码长表分配规范码（MSB-first，与 RFC 1951 §3.2.2 一致）。</summary>
        /// <param name="lengths">码长表，0 表示该符号不使用。</param>
        /// <param name="symbolCount">符号个数。</param>
        /// <param name="codes">输出规范码，长度至少 <paramref name="symbolCount"/>；
        /// 不使用的符号写 0。</param>
        /// <returns>码长的 Kraft 和不超过 1（即可以无歧义分配）时返回 true。</returns>
        /// <remarks>
        /// 分配规则是"同码长按符号序号递增、码长每加一整体左移一位"，与解码端的
        /// 规范解码完全对应。返回的码字是 MSB-first 形式，写进 LSB-first 位流之前
        /// 必须做位序翻转（Deflate 的 BitWriter::WriteHuffmanCode 负责这一步）。
        /// 这里不校验完备性：不完整的码表仍然可以分配出无歧义的码字，只是会有
        /// 一些位模式永远不出现，是否接受由调用方决定。
        /// </remarks>
        [[nodiscard]] static bool AssignCanonicalCodes(const UInt8* lengths, UInt32 symbolCount,
                                                        UInt16* codes) noexcept
        {
            if (lengths == nullptr || codes == nullptr || symbolCount == 0 ||
                symbolCount > MaxAlphabet)
            {
                return false;
            }

            UInt32 counts[MaxCodeBits + 1] = {};
            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                const UInt32 length = lengths[symbol];
                if (length > MaxCodeBits)
                {
                    return false;
                }
                if (length != 0)
                {
                    ++counts[length];
                }
            }

            // 先做一次 Kraft 检查，避免"码字不够分"时把重复码字写出去。
            UInt64 kraft = 0;
            for (UInt32 length = 1; length <= MaxCodeBits; ++length)
            {
                kraft += static_cast<UInt64>(counts[length]) << (MaxCodeBits - length);
            }
            if (kraft > (1ull << MaxCodeBits))
            {
                return false;
            }

            UInt32 nextCode[MaxCodeBits + 1] = {};
            UInt32 code = 0;
            for (UInt32 length = 1; length <= MaxCodeBits; ++length)
            {
                code = (code + counts[length - 1]) << 1;
                nextCode[length] = code;
            }

            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                const UInt32 length = lengths[symbol];
                if (length == 0)
                {
                    codes[symbol] = 0;
                    continue;
                }
                codes[symbol] = static_cast<UInt16>(nextCode[length] & 0xFFFFu);
                ++nextCode[length];
            }
            return true;
        }

        /// <summary>判断码长表是否恰好用满码空间（Kraft 和等于 1）。</summary>
        /// <param name="lengths">码长表。</param>
        /// <param name="symbolCount">符号个数。</param>
        /// <param name="maxBits">码长上限，用于把 Kraft 和换算成整数。</param>
        /// <returns>完备（或"单个 1 位码"这一 DEFLATE 特例）时返回 true。</returns>
        /// <remarks>
        /// 用整数比较而不是浮点累加 2^-len：浮点在 15 层时仍然精确，但一旦有人把
        /// 上限改成 30 层以上就会因为舍入把"差一个单位"判成相等。这里统一左移到
        /// <paramref name="maxBits"/> 位，全程整数，不会出现这种误判。
        /// </remarks>
        [[nodiscard]] static bool IsComplete(const UInt8* lengths, UInt32 symbolCount,
                                             UInt32 maxBits) noexcept
        {
            if (lengths == nullptr || symbolCount == 0 || maxBits == 0 || maxBits > MaxCodeBits)
            {
                return false;
            }
            UInt64 kraft = 0;
            UInt32 used = 0;
            UInt32 longest = 0;
            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                const UInt32 length = lengths[symbol];
                if (length == 0)
                {
                    continue;
                }
                if (length > maxBits)
                {
                    return false;
                }
                ++used;
                if (length > longest)
                {
                    longest = length;
                }
                kraft += static_cast<UInt64>(1) << (maxBits - length);
            }
            if (used == 0)
            {
                return false;
            }
            if (used == 1 && longest == 1)
            {
                return true;
            }
            return kraft == (1ull << maxBits);
        }

        /// <summary>计算码长表在给定频率下的总位数（不含任何头部开销）。</summary>
        /// <param name="lengths">码长表。</param>
        /// <param name="frequencies">每个符号的出现次数。</param>
        /// <param name="symbolCount">符号个数。</param>
        /// <returns>加权位数；某个非零频率的符号码长为 0 时返回 0（表示码表不匹配）。</returns>
        /// <remarks>
        /// 用于"动态表 vs 固定表 vs 直接存储"的代价比较。返回值是 UInt64：输入
        /// 上亿字节时加权位数会超过 2^32，用 32 位会在比较时回绕成"动态表更划算"。
        /// </remarks>
        [[nodiscard]] static UInt64 BitCost(const UInt8* lengths, const UInt32* frequencies,
                                            UInt32 symbolCount) noexcept
        {
            if (lengths == nullptr || frequencies == nullptr || symbolCount == 0 ||
                symbolCount > MaxAlphabet)
            {
                return 0;
            }
            UInt64 cost = 0;
            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                const UInt32 frequency = frequencies[symbol];
                if (frequency == 0)
                {
                    continue;
                }
                const UInt32 length = lengths[symbol];
                if (length == 0)
                {
                    return 0;
                }
                cost += static_cast<UInt64>(frequency) * length;
            }
            return cost;
        }

    private:
        /// <summary>内部使用的最大码长。</summary>
        /// <remarks>
        /// 比 DEFLATE 的 15 位留出余量（BWT 后端的码表可以用到 20 位以上），但仍
        /// 远小于"用 UInt32 移位就会溢出"的 32 位。
        /// </remarks>
        static constexpr UInt32 MaxCodeBits = 24;

        /// <summary>不小于 <paramref name="value"/> 的 2 的幂的指数。</summary>
        /// <param name="value">正整数。</param>
        /// <returns><c>ceil(log2(value))</c>；value 为 1 时返回 0。</returns>
        [[nodiscard]] static UInt32 CeilLog2(UInt32 value) noexcept
        {
            UInt32 bits = 0;
            UInt32 capacity = 1;
            while (capacity < value)
            {
                capacity <<= 1;
                ++bits;
            }
            return bits;
        }

        /// <summary>建一次树并尽力把码长压到上限之内（不保证完备）。</summary>
        /// <param name="frequencies">频率表。</param>
        /// <param name="symbolCount">符号个数。</param>
        /// <param name="maxBits">码长上限。</param>
        /// <param name="lengths">输出码长表。</param>
        /// <returns>树建成且码长写入成功时返回 true。</returns>
        /// <remarks>
        /// 结点数组按"叶子在前、内部结点在后"排布，内部结点下标随合并递增，因此
        /// 合并产生的权重天然非降序，双队列法不需要堆。
        /// 权重用 UInt64：频率是 UInt32 时，一条退化链上的累加会溢出 32 位。
        /// </remarks>
        [[nodiscard]] static bool BuildOnce(const UInt32* frequencies, UInt32 symbolCount,
                                            UInt32 maxBits, UInt8* lengths) noexcept
        {
            UInt32 order[MaxAlphabet] = {};
            UInt32 used = 0;
            for (UInt32 symbol = 0; symbol < symbolCount; ++symbol)
            {
                if (frequencies[symbol] != 0)
                {
                    order[used++] = symbol;
                }
            }
            if (used < 2)
            {
                return false;
            }

            // 插入排序：used 最多 512，且真实数据的非零符号数通常只有几十个。
            for (UInt32 index = 1; index < used; ++index)
            {
                const UInt32 value = order[index];
                const UInt32 weight = frequencies[value];
                UInt32 cursor = index;
                while (cursor > 0)
                {
                    const UInt32 previous = order[cursor - 1];
                    const UInt32 previousWeight = frequencies[previous];
                    if (previousWeight < weight ||
                        (previousWeight == weight && previous < value))
                    {
                        break;
                    }
                    order[cursor] = previous;
                    --cursor;
                }
                order[cursor] = value;
            }

            UInt64 weights[2 * MaxAlphabet] = {};
            Int32 parents[2 * MaxAlphabet] = {};
            for (UInt32 index = 0; index < used; ++index)
            {
                weights[index] = frequencies[order[index]];
                parents[index] = -1;
            }

            UInt32 leafCursor = 0;
            UInt32 innerCursor = used;
            UInt32 nextNode = used;
            const UInt32 totalNodes = 2 * used - 1;
            while (nextNode < totalNodes)
            {
                const UInt32 first = TakeSmallest(weights, leafCursor, innerCursor, nextNode, used);
                const UInt32 second = TakeSmallest(weights, leafCursor, innerCursor, nextNode, used);
                weights[nextNode] = weights[first] + weights[second];
                parents[first] = static_cast<Int32>(nextNode);
                parents[second] = static_cast<Int32>(nextNode);
                ++nextNode;
            }

            // 自根向下钳制深度。结点编号保证 parent 恒大于 child（内部结点在合并时
            // 才创建），因此从根的前一个下标倒序扫一遍就能拿到父结点已算好的深度，
            // 不必再维护子结点表或递归（深退化树上的递归会直接吃穿栈）。
            // 钳制计数只统计叶子：修正的目标是"叶子码长直方图"，内部结点的深度
            // 只是中间量，把它算进溢出数会让修正步数与实际超出量脱节。
            UInt32 depth[2 * MaxAlphabet] = {};
            UInt32 overflow = 0;
            for (UInt32 node = totalNodes - 1; node > 0; --node)
            {
                const UInt32 parentIndex = node - 1;
                const Int32 parent = parents[parentIndex];
                if (parent < 0)
                {
                    continue;
                }
                UInt32 nodeDepth = depth[static_cast<UInt32>(parent)] + 1;
                if (nodeDepth > maxBits)
                {
                    nodeDepth = maxBits;
                    if (parentIndex < used)
                    {
                        ++overflow;
                    }
                }
                depth[parentIndex] = nodeDepth;
            }

            UInt32 counts[MaxCodeBits + 2] = {};
            for (UInt32 index = 0; index < used; ++index)
            {
                counts[depth[index]]++;
            }

            // zlib 的修正：把最深的一层腾空，腾出的容量提为上一层的一对兄弟结点。
            while (overflow > 0)
            {
                UInt32 bits = maxBits - 1;
                while (bits > 0 && counts[bits] == 0)
                {
                    --bits;
                }
                if (bits == 0 || counts[maxBits] == 0)
                {
                    return false;   // 修正条件不成立，交给平滑兜底
                }
                counts[bits]--;
                counts[bits + 1] += 2;
                counts[maxBits]--;
                overflow -= 2;
            }

            // 低频符号拿长码：order 已按 (频率, 符号) 升序，正好从最长长度往下发。
            UInt32 assign = 0;
            for (UInt32 bits = maxBits; bits > 0; --bits)
            {
                for (UInt32 step = 0; step < counts[bits]; ++step)
                {
                    if (assign >= used)
                    {
                        return false;
                    }
                    lengths[order[assign++]] = static_cast<UInt8>(bits);
                }
            }
            return assign == used;
        }

        /// <summary>从"叶子队列"和"内部结点队列"里取权重最小的一个。</summary>
        /// <param name="weights">结点权重数组。</param>
        /// <param name="leafCursor">叶子队列的读位置，取用后自增。</param>
        /// <param name="innerCursor">内部结点队列的读位置，取用后自增。</param>
        /// <param name="nodeCount">已经生成的结点总数（内部队列的上界）。</param>
        /// <param name="leafCount">叶子总数（叶子队列的上界）。</param>
        /// <returns>被选中结点的下标。</returns>
        /// <remarks>
        /// 权重相等时优先取叶子：这不会改变最优性（两者权重相同，交换后总代价不变），
        /// 但会让"全等频率"这类输入产出确定的码长分布，便于测试与跨实现比对。
        /// </remarks>
        [[nodiscard]] static UInt32 TakeSmallest(const UInt64* weights, UInt32& leafCursor,
                                                  UInt32& innerCursor, UInt32 nodeCount,
                                                  UInt32 leafCount) noexcept
        {
            const bool hasLeaf = leafCursor < leafCount;
            const bool hasInner = innerCursor < nodeCount;
            if (hasLeaf && (!hasInner || weights[leafCursor] <= weights[innerCursor]))
            {
                return leafCursor++;
            }
            return innerCursor++;
        }
    };

    // ========================================================================
    //  CodeLengthRun / CodeLengthCodec
    // ========================================================================
    /// <summary>码长游程编码的一个单元：符号 + 可选的附加位。</summary>
    /// <remarks>
    /// 与 DEFLATE §3.2.7 的三元组一一对应，但去掉了"符号"必须是 0~18 的隐含约束，
    /// 由 <c>CodeLengthCodec</c> 负责保证。字段用最窄的宽度，一个单元 4 字节，
    /// 一个 286 符号的码长表最坏情况约 286 个单元，可以放心放在栈上。
    /// </remarks>
    struct CodeLengthRun final
    {
        /// <summary>码长符号：0~15 表示码长本身，16/17/18 表示游程。</summary>
        UInt8 Symbol = 0;
        /// <summary>紧跟其后的附加位数（0/2/3/7）。</summary>
        UInt8 ExtraBits = 0;
        /// <summary>附加位的值，按 LSB-first 写入位流。</summary>
        UInt16 ExtraValue = 0;
    };

    /// <summary>把码长表压成 0~18 的符号序列（含 16/17/18 三种游程）。</summary>
    /// <remarks>
    /// 只有一条规则需要小心：符号 16 表示"重复**上一个**码长 3~6 次"，因此它
    /// 不能作为序列的第一个符号出现。编码端遇到开头就是长串相同值时，必须先原样
    /// 写出第一个值再开游程；解码端遇到孤立的 16 必须报错而不是猜一个默认值。
    /// </remarks>
    class CodeLengthCodec final
    {
    public:
        /// <summary>码长字母表的符号个数（0~18）。</summary>
        static constexpr UInt32 SymbolCount = 19;

        /// <summary>禁用实例化。</summary>
        CodeLengthCodec() = delete;

        /// <summary>把码长表编码为游程序列。</summary>
        /// <param name="lengths">码长表；每项 0~15。</param>
        /// <param name="count">码长个数，0 时输出为空。</param>
        /// <param name="out">输出容器；内容被追加（不清空），便于把字面量表与距离表
        /// 拼进同一个码长流。</param>
        /// <remarks>
        /// 游程阈值刻意与 RFC 对齐：零游程 3~10 用 17、11~138 用 18，非零游程
        /// 3~6 用 16。把阈值调得更激进（例如 2 也用游程）会让码长表的位数变多，
        /// 因为游程符号自身还要占 1~7 位。
        /// </remarks>
        static void Encode(const UInt8* lengths, UInt32 count, Collections::List<CodeLengthRun>& out)
        {
            if (lengths == nullptr)
            {
                return;
            }
            UInt32 index = 0;
            while (index < count)
            {
                const UInt8 value = lengths[index];
                UInt32 run = 1;
                while (index + run < count && lengths[index + run] == value)
                {
                    ++run;
                }

                if (value == 0)
                {
                    UInt32 remaining = run;
                    while (remaining > 0)
                    {
                        if (remaining >= 11)
                        {
                            const UInt32 chunk = (remaining > 138) ? 138 : remaining;
                            CodeLengthRun unit;
                            unit.Symbol = 18;
                            unit.ExtraBits = 7;
                            unit.ExtraValue = static_cast<UInt16>(chunk - 11);
                            out.Add(unit);
                            remaining -= chunk;
                        }
                        else if (remaining >= 3)
                        {
                            const UInt32 chunk = (remaining > 10) ? 10 : remaining;
                            CodeLengthRun unit;
                            unit.Symbol = 17;
                            unit.ExtraBits = 3;
                            unit.ExtraValue = static_cast<UInt16>(chunk - 3);
                            out.Add(unit);
                            remaining -= chunk;
                        }
                        else
                        {
                            CodeLengthRun unit;
                            unit.Symbol = 0;
                            out.Add(unit);
                            --remaining;
                        }
                    }
                }
                else
                {
                    // 第一个值必须原样写出：16 的含义是"重复上一个"，没有上一个就无从复用。
                    CodeLengthRun head;
                    head.Symbol = value;
                    out.Add(head);

                    UInt32 remaining = run - 1;
                    while (remaining > 0)
                    {
                        if (remaining >= 3)
                        {
                            const UInt32 chunk = (remaining > 6) ? 6 : remaining;
                            CodeLengthRun unit;
                            unit.Symbol = 16;
                            unit.ExtraBits = 2;
                            unit.ExtraValue = static_cast<UInt16>(chunk - 3);
                            out.Add(unit);
                            remaining -= chunk;
                        }
                        else
                        {
                            CodeLengthRun unit;
                            unit.Symbol = value;
                            out.Add(unit);
                            --remaining;
                        }
                    }
                }
                index += run;
            }
        }

        /// <summary>把游程序列还原成码长表（<c>Encode</c> 的逆运算）。</summary>
        /// <param name="runs">游程序列。</param>
        /// <param name="runCount">单元个数。</param>
        /// <param name="lengths">输出码长表，长度至少 <paramref name="count"/>。</param>
        /// <param name="count">期望还原出的码长个数。</param>
        /// <returns>序列自洽且恰好填满 <paramref name="count"/> 项时返回 true。</returns>
        /// <remarks>
        /// 三种失败都会被拒绝：16 出现在首位、展开后超出 <paramref name="count"/>、
        /// 展开后不足 <paramref name="count"/>。全部返回 false 而不是"尽力而为"，
        /// 因为截断的码长表会让后续的规范码分配整体错位，错误会跑到很远的地方才炸。
        /// </remarks>
        [[nodiscard]] static bool Decode(const CodeLengthRun* runs, SizeType runCount,
                                          UInt8* lengths, UInt32 count) noexcept
        {
            if (lengths == nullptr || count == 0 || count > HuffmanBuilder::MaxAlphabet)
            {
                return false;
            }
            if (runs == nullptr && runCount != 0)
            {
                return false;
            }

            UInt32 written = 0;
            UInt8 previous = 0;
            bool hasPrevious = false;
            for (SizeType index = 0; index < runCount; ++index)
            {
                const CodeLengthRun& unit = runs[index];
                if (unit.Symbol <= 15)
                {
                    if (written >= count)
                    {
                        return false;
                    }
                    lengths[written++] = unit.Symbol;
                    previous = unit.Symbol;
                    hasPrevious = true;
                    continue;
                }

                UInt32 repeat = 0;
                UInt32 value = 0;
                if (unit.Symbol == 16)
                {
                    if (!hasPrevious)
                    {
                        return false;
                    }
                    repeat = static_cast<UInt32>(unit.ExtraValue) + 3;
                    value = previous;
                }
                else if (unit.Symbol == 17)
                {
                    repeat = static_cast<UInt32>(unit.ExtraValue) + 3;
                    value = 0;
                }
                else if (unit.Symbol == 18)
                {
                    repeat = static_cast<UInt32>(unit.ExtraValue) + 11;
                    value = 0;
                }
                else
                {
                    return false;
                }

                if (repeat > count - written)
                {
                    return false;
                }
                for (UInt32 step = 0; step < repeat; ++step)
                {
                    lengths[written++] = static_cast<UInt8>(value);
                }
                previous = static_cast<UInt8>(value);
                hasPrevious = true;
            }
            return written == count;
        }

        /// <summary>统计游程序列里每个码长符号出现的次数（用于构造码长码表）。</summary>
        /// <param name="runs">游程序列。</param>
        /// <param name="runCount">单元个数。</param>
        /// <param name="frequencies">输出数组，长度必须是 <c>SymbolCount</c>；
        /// 进入前会被清零。</param>
        /// <remarks>
        /// 只统计符号本身，不统计附加位：附加位是定长写入的，不参与 Huffman 编码，
        /// 它们的位数在代价模型里单独按 <c>ExtraBits</c> 累加。
        /// </remarks>
        static void Frequencies(const CodeLengthRun* runs, SizeType runCount,
                                UInt32 (&frequencies)[SymbolCount]) noexcept
        {
            for (UInt32 symbol = 0; symbol < SymbolCount; ++symbol)
            {
                frequencies[symbol] = 0;
            }
            if (runs == nullptr)
            {
                return;
            }
            for (SizeType index = 0; index < runCount; ++index)
            {
                if (runs[index].Symbol < SymbolCount)
                {
                    ++frequencies[runs[index].Symbol];
                }
            }
        }

        /// <summary>游程序列的附加位总数（这些位不经过 Huffman 编码）。</summary>
        /// <param name="runs">游程序列。</param>
        /// <param name="runCount">单元个数。</param>
        /// <returns>位数之和。</returns>
        [[nodiscard]] static UInt64 ExtraBitCount(const CodeLengthRun* runs, SizeType runCount) noexcept
        {
            if (runs == nullptr)
            {
                return 0;
            }
            UInt64 bits = 0;
            for (SizeType index = 0; index < runCount; ++index)
            {
                bits += runs[index].ExtraBits;
            }
            return bits;
        }
    };
}  // namespace ASL::Compression
