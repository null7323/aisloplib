#pragma once

// ============================================================================
//  ASL/Compression/Bwt.h
//  Burrows-Wheeler 变换（BWT）与基于它的分块压缩器
//
//  为什么在 DEFLATE 之外再放一个编码器
//  --------------------------------------------------------------------------
//  DEFLATE 的强项是"快且在任意数据上都不退化"，弱点是只用 32 KiB 窗口，长距离
//  重复（重复段落、结构化日志、源代码里的相似函数）根本看不到。BWT 把整块的
//  上下文压进"相同后缀聚在一起"这一性质里，再配合 MTF + 游程 + Huffman，
//  在文本类数据上通常能比 DEFLATE 再小 10%~25%，代价是速度慢一个数量级、
//  需要一块可排序的缓冲。两者的适用场景不重叠，因此并存而不是互相替代。
//
//  数据流
//  --------------------------------------------------------------------------
//  * 压缩：原始字节 → BWT（循环移位排序）→ MTF → 零游程 → canonical Huffman；
//  * 解压：Huffman → 零游程展开 → 逆 MTF → 逆 BWT（LF 映射）。
//  每一块自带码长表（257 个符号，每符号 4 bit = 129 字节），因此块之间完全独立，
//  解压不需要跨块状态；块头还记录原始长度与 primary 索引，任何一处不匹配都可以
//  在分配内存前拒绝。
//
//  三个容易写错的点
//  --------------------------------------------------------------------------
//  1. BWT 排序的是**循环移位**，不是普通后缀。两者在"某个旋转是另一个旋转的前缀"
//     时会给出不同顺序（"c" 与 "cbacbcc" 在循环意义下是 "cbcbacbc" 与 "cbacbccb"），
//     用后缀序算出的最后一列同样"看起来合理"，逆变换却会解出别的内容。这里用倍增 +
//     模运算的秩，既不真的构造 n 个旋转，也不需要哨兵字符。
//  2. 逆变换必须用 LF 映射**倒着**填输出：<c>p = LF[p]</c> 走的是"前一个字符在
//     排序矩阵里的行号"，正着填会得到循环移位而不是原串。
//  3. MTF 的初值表是 0..255 的自然序，不是"上次使用顺序"；把它当成自适应表会
//     让编解码两端各自演化出不同的表，症状是解出来的数据"看起来像乱码但长度对"。
//
//  失败语义
//  --------------------------------------------------------------------------
//  与 Deflate 一致：返回 bool + 可读错误，不抛异常；解压先校验块头再分配，
//  <c>maxOutputBytes</c> 是唯一的输出上限闸门。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Deflate.h"
#include "HuffmanCoding.h"

namespace ASL::Compression
{
    // ========================================================================
    //  Bwt
    // ========================================================================
    /// <summary>Burrows-Wheeler 变换及其逆变换。</summary>
    /// <remarks>
    /// 只用循环移位排序表与 LF 映射，不构造 n×n 的排序矩阵。所有函数对空输入与单字节
    /// 输入都有明确定义，调用方不必特判。
    /// </remarks>
    class Bwt final
    {
    public:
        /// <summary>禁用实例化。</summary>
        Bwt() = delete;

        /// <summary>对一段字节做 BWT，输出最后一列与 primary 索引。</summary>
        /// <param name="input">输入数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出最后一列，长度与输入相同。</param>
        /// <param name="primaryIndex">输出原串在排序矩阵中的行号，逆变换必需。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 复杂度 O(n log n)（循环移位排序的倍增 + 计数排序），额外内存约
        /// 16 字节/输入字节。
        /// 结构上不做块大小限制，但调用方应自行分块：排序缓冲与块长成正比，
        /// 一次性对几百 MB 做变换会直接把内存吃穿。
        /// </remarks>
        static bool Transform(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                              UInt32& primaryIndex, String& error)
        {
            error = String();
            out.Clear();
            primaryIndex = 0;
            if (input == nullptr && size != 0)
            {
                error = String("Bwt::Transform: input is null but size is not zero");
                return false;
            }
            if (size > MaxTransformSize)
            {
                error = String("Bwt::Transform: block is larger than the 32-bit ordering limit");
                return false;
            }
            if (size == 0)
            {
                return true;
            }

            Collections::List<Int32> orderTable;
            BuildOrderTable(input, size, orderTable);

            out.Reserve(size);
            for (SizeType index = 0; index < size; ++index)
            {
                const SizeType start = static_cast<SizeType>(orderTable[index]);
                if (start == 0)
                {
                    primaryIndex = static_cast<UInt32>(index);
                    out.Add(input[size - 1]);
                }
                else
                {
                    out.Add(input[start - 1]);
                }
            }
            return true;
        }

        /// <summary>由最后一列与 primary 索引还原原始字节。</summary>
        /// <param name="input">BWT 输出的最后一列。</param>
        /// <param name="size">字节数。</param>
        /// <param name="primaryIndex">变换时得到的 primary 索引。</param>
        /// <param name="out">输出原始数据，长度与输入相同。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// primary 越界必须拒绝：它会被当成 LF 链的起点，越界的起点不会立刻崩溃，
        /// 而是把整条链读成另一段合法但错误的置换，最终解出"长度正确、内容全错"
        /// 的数据——这类错误比崩溃难查得多。
        /// </remarks>
        static bool InverseTransform(const UInt8* input, SizeType size, UInt32 primaryIndex,
                                     Collections::List<UInt8>& out, String& error)
        {
            error = String();
            out.Clear();
            if (input == nullptr && size != 0)
            {
                error = String("Bwt::InverseTransform: input is null but size is not zero");
                return false;
            }
            if (size == 0)
            {
                return primaryIndex == 0;
            }
            if (static_cast<SizeType>(primaryIndex) >= size)
            {
                error = String("Bwt::InverseTransform: primary index is out of range");
                return false;
            }

            // C[c]：字母表中比 c 小的字符总数，也就是 F 列里字符 c 的起始行号。
            UInt32 starts[256] = {};
            UInt32 totals[256] = {};
            for (SizeType index = 0; index < size; ++index)
            {
                ++totals[input[index]];
            }
            UInt32 running = 0;
            for (UInt32 symbol = 0; symbol < 256; ++symbol)
            {
                starts[symbol] = running;
                running += totals[symbol];
            }

            Collections::List<UInt32> lastToFirst(size, 0u);
            UInt32 seen[256] = {};
            for (SizeType index = 0; index < size; ++index)
            {
                const UInt8 symbol = input[index];
                lastToFirst[index] = starts[symbol] + seen[symbol];
                ++seen[symbol];
            }

            out.Reserve(size);
            for (SizeType index = 0; index < size; ++index)
            {
                out.Add(0);
            }
            UInt32 row = primaryIndex;
            for (SizeType step = 0; step < size; ++step)
            {
                out[size - 1 - step] = input[row];
                row = lastToFirst[row];
            }
            return true;
        }

    private:
        /// <summary>单次变换允许的最大字节数。</summary>
        /// <remarks>
        /// 排序表与排名数组都用 Int32 存储位置；4 GiB 是硬上限，但真正先撞到的
        /// 是内存（约 16 字节/输入字节），所以调用方应把块控制在几百 KB 内。
        /// </remarks>
        static constexpr SizeType MaxTransformSize = 0x7FFFFFFFull;

        /// <summary>用倍增法 + 计数排序构造"循环移位排序表"。</summary>
        /// <param name="data">输入数据。</param>
        /// <param name="size">字节数，保证大于 0。</param>
        /// <param name="orderTable">输出排序表，长度为 <paramref name="size"/>；
        /// 第 i 项是"排名第 i 的循环移位的起始位置"。</param>
        /// <remarks>
        /// 每一轮按 (rank[i], rank[(i+k) mod n]) 排序，键都加 1 以避开 0。
        /// 用模运算而不是"普通后缀 + 越界键 0"，是因为 BWT 排序的对象是首尾相接的
        /// 旋转串：两者在前缀互为后缀时会给出不同顺序（"c" 与 "cbacbcc" 在旋转意义
        /// 下是 "cbacbccb" 与 "cbcbacbc"），用错会让逆变换解出别的内容。
        /// 排序用两趟计数排序而不是比较排序：键的范围是 O(n)，计数排序线性，
        /// 整体 O(n log n) 而不是 O(n log² n)。周期串不会让循环提前结束出错——
        /// 秩不再增加时顺序已经稳定，继续倍增只是浪费一次遍历，因此以秩收敛为终止条件。
        /// </remarks>
        static void BuildOrderTable(const UInt8* data, SizeType size,
                                    Collections::List<Int32>& orderTable)
        {
            const SizeType count = size;
            orderTable.Clear();
            orderTable.Reserve(count);
            Collections::List<Int32> rank(static_cast<SizeType>(count), 0);
            Collections::List<Int32> nextRank(static_cast<SizeType>(count), 0);
            Collections::List<Int32> firstKey(static_cast<SizeType>(count), 0);
            Collections::List<Int32> secondKey(static_cast<SizeType>(count), 0);
            Collections::List<Int32> scratch(static_cast<SizeType>(count), 0);

            for (SizeType index = 0; index < count; ++index)
            {
                orderTable.Add(static_cast<Int32>(index));
                rank[index] = static_cast<Int32>(data[index]);
            }

            for (SizeType step = 1; step < count; step <<= 1)
            {
                for (SizeType index = 0; index < count; ++index)
                {
                    // 模运算让键按"循环移位"而不是"后缀"比较：BWT 排序的是首尾相接的
                    // 旋转串，用普通后缀会得到另一套顺序（例如 "bcbacbcc" 的 c 组，
                    // 后缀序是 c < cbacbcc < cbcc，旋转序却是 cbacbccb < cbcbacbc），
                    // 变换本身仍可逆，但逆变换会解出完全不同的内容。
                    secondKey[index] = rank[(index + step) % count] + 1;
                    firstKey[index] = rank[index] + 1;
                }

                CountingSort(orderTable, scratch, secondKey);
                CountingSort(scratch, orderTable, firstKey);

                Int32 classes = 0;
                nextRank[orderTable[0]] = 0;
                for (SizeType index = 1; index < count; ++index)
                {
                    const Int32 previous = orderTable[index - 1];
                    const Int32 current = orderTable[index];
                    if (firstKey[previous] != firstKey[current] ||
                        secondKey[previous] != secondKey[current])
                    {
                        ++classes;
                    }
                    nextRank[current] = classes;
                }
                rank = nextRank;
                if (static_cast<SizeType>(classes) + 1 >= count)
                {
                    break;   // 所有后缀已区分开，再倍增不会改变顺序
                }
            }
        }

        /// <summary>按 <paramref name="key"/> 对位置做稳定的计数排序。</summary>
        /// <param name="source">待排序的位置序列。</param>
        /// <param name="destination">输出序列，与 <paramref name="source"/> 等长。</param>
        /// <param name="key">每个位置对应的键，取值 0 ~ <paramref name="keyCount"/>-1。</param>
        /// <param name="keyCount">键的上界（不含），等于输入长度时覆盖所有后缀。</param>
        /// <remarks>
        /// 计数排序的稳定性来自"按 source 顺序累加"：第二趟必须稳定，否则两趟
        /// 基数排序的结果会退化成"只按第一键排序"，排序表随之错位。
        /// </remarks>
        static void CountingSort(const Collections::List<Int32>& source,
                                 Collections::List<Int32>& destination,
                                 const Collections::List<Int32>& key)
        {
            // 键的上界必须实测而不是想当然地取 "输入长度"：第一轮的 rank 是字节值
            // （0~255），比长度大得多；按长度开桶会直接越界写坏堆内存（ASan 抓到
            // 的正是这里）。实测一次 O(n) 换掉一个隐蔽的越界，值得。
            Int32 highest = 0;
            for (SizeType index = 0; index < source.Count(); ++index)
            {
                // 键按"位置"存放，而 source 是上一趟排好的位置序列，必须用
                // key[source[index]] 而不是 key[index]：第二趟的 source 已被打乱，
                // 用下标当位置会把整张表统计错位。
                const Int32 value = key[source[index]];
                if (value > highest)
                {
                    highest = value;
                }
            }

            Collections::List<Int32> buckets(static_cast<SizeType>(highest) + 1, 0);
            for (SizeType index = 0; index < source.Count(); ++index)
            {
                ++buckets[key[source[index]]];
            }
            Int32 offset = 0;
            for (SizeType slot = 0; slot <= static_cast<SizeType>(highest); ++slot)
            {
                const Int32 amount = buckets[slot];
                buckets[slot] = offset;
                offset += amount;
            }
            for (SizeType index = 0; index < source.Count(); ++index)
            {
                const Int32 position = source[index];
                destination[buckets[key[position]]++] = position;
            }
        }
    };

    // ========================================================================
    //  BwtCodec
    // ========================================================================
    /// <summary>BWT + MTF + 零游程 + Huffman 的分块压缩器。</summary>
    /// <remarks>
    /// 产物是自定义容器（魔数 XBWT），不与 bzip2 兼容：bzip2 的块头用位级编码、
    /// 码长表用两段 delta 编码，复刻它既不能带来互操作收益，又会让"两套格式各自
    /// 演化"的风险翻倍。这里的容器只求自洽、可校验、易审计。
    /// </remarks>
    class BwtCodec final
    {
    public:
        /// <summary>默认块大小（256 KiB）。</summary>
        /// <remarks>
        /// 块越大，BWT 的上下文越长、压缩率越高，但排序缓冲按 16 字节/字节线性增长：
        /// 256 KiB 块约占 4 MiB，是"明显优于 DEFLATE"与"内存可控"之间的折中。
        /// bzip2 用 900 KiB 是为了压过 gzip；本库更在意可预测的内存占用。
        /// </remarks>
        static constexpr SizeType DefaultBlockSize = 256u * 1024u;

        /// <summary>禁用实例化。</summary>
        BwtCodec() = delete;

        /// <summary>用默认块大小压缩。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             String& error)
        {
            return Compress(input, size, out, DefaultBlockSize, error);
        }

        /// <summary>按指定块大小压缩。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="blockSize">每块的原始字节数，会被夹到 [MinBlockSize, MaxBlockSize]。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 每块独立选择"原样存储"或"BWT 编码"：小块（或高熵数据）用 BWT 时，
        /// 129 字节码长表 + 8 字节头往往比省下的字节还多，此时保留原样反而更小。
        /// 这个比较用的是精确字节数，不是启发式。
        /// </remarks>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             SizeType blockSize, String& error)
        {
            error = String();
            out.Clear();
            out.Reserve(size);
            if (input == nullptr && size != 0)
            {
                error = String("BwtCodec::Compress: input is null but size is not zero");
                return false;
            }
            if (blockSize < MinBlockSize)
            {
                blockSize = MinBlockSize;
            }
            if (blockSize > MaxBlockSize)
            {
                blockSize = MaxBlockSize;
            }

            out.PushBack(MagicB);
            out.PushBack(MagicW);
            out.PushBack(MagicT);
            out.PushBack(FormatVersion);
            out.PushBack(static_cast<UInt8>(blockSize >> 16));

            SizeType offset = 0;
            while (offset < size)
            {
                const SizeType span = ((size - offset) < blockSize) ? (size - offset) : blockSize;
                if (!EncodeBlock(input + offset, span, out))
                {
                    out.Clear();
                    error = String("BwtCodec::Compress: failed to encode block");
                    return false;
                }
                offset += span;
            }
            return true;
        }

        /// <summary>解压本压缩器产出的数据。</summary>
        /// <param name="input">压缩数据起点。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；失败时被清空。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数，0 表示不限。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 每个块头声明的长度都会先与剩余上限、剩余输入比较，再决定是否分配；
        /// 一个声明 4 GiB 而实际只有 10 字节的输入不会让进程先申请 4 GiB 内存。
        /// </remarks>
        static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                               SizeType maxOutputBytes, String& error)
        {
            error = String();
            out.Clear();
            if (input == nullptr && size != 0)
            {
                error = String("BwtCodec::Decompress: input is null but size is not zero");
                return false;
            }
            if (size < HeaderSize)
            {
                error = String("BwtCodec::Decompress: stream is shorter than the 5-byte header");
                return false;
            }
            if (input[0] != MagicB || input[1] != MagicW || input[2] != MagicT)
            {
                error = String("BwtCodec::Decompress: bad magic (expected XBWT)");
                return false;
            }
            const UInt8 version = input[3];
            if (version != FormatVersion && version != LegacyVersion)
            {
                error = String("BwtCodec::Decompress: unsupported format version");
                return false;
            }
            const UInt32 alphabetCount = (version == FormatVersion)
                ? SymbolCount
                : LegacySymbolCount;

            SizeType offset = HeaderSize;
            while (offset < size)
            {
                if (size - offset < BlockHeaderSize)
                {
                    error = String("BwtCodec::Decompress: truncated block header");
                    out.Clear();
                    return false;
                }
                const UInt8 mode = input[offset];
                const UInt32 originalLength = ReadLittleEndian32(input + offset + 1);
                offset += BlockHeaderSize;

                if (maxOutputBytes != 0 && originalLength > maxOutputBytes - out.Count())
                {
                    error = String("BwtCodec::Decompress: output exceeds maxOutputBytes");
                    out.Clear();
                    return false;
                }

                if (mode == ModeStored)
                {
                    if (size - offset < originalLength)
                    {
                        error = String("BwtCodec::Decompress: truncated stored block");
                        out.Clear();
                        return false;
                    }
                    if (originalLength != 0)
                    {
                        out.PushRange(input + offset, originalLength);
                        offset += originalLength;
                    }
                    continue;
                }
                if (mode != ModeBwt)
                {
                    error = String("BwtCodec::Decompress: unknown block mode");
                    out.Clear();
                    return false;
                }

                if (size - offset < EncodedBlockHeaderSize)
                {
                    error = String("BwtCodec::Decompress: truncated BWT block header");
                    out.Clear();
                    return false;
                }
                const UInt32 primaryIndex = ReadLittleEndian32(input + offset);
                const UInt32 symbolCount = ReadLittleEndian32(input + offset + 4);
                offset += 8;

                if (size - offset < TableBytes + 4)
                {
                    error = String("BwtCodec::Decompress: truncated code length table");
                    out.Clear();
                    return false;
                }
                UInt8 lengths[SymbolCount] = {};
                for (UInt32 symbol = 0; symbol < alphabetCount; ++symbol)
                {
                    const UInt8 packed = input[offset + symbol / 2];
                    lengths[symbol] = static_cast<UInt8>((symbol & 1u) == 0 ? (packed & 0x0Fu)
                                                                          : ((packed >> 4) & 0x0Fu));
                }
                offset += TableBytes;

                const UInt32 payloadBytes = ReadLittleEndian32(input + offset);
                offset += 4;
                if (size - offset < payloadBytes)
                {
                    error = String("BwtCodec::Decompress: truncated Huffman payload");
                    out.Clear();
                    return false;
                }
                // 每个符号至少 1 位，因此 payload 位数必须够读 symbolCount 个符号；
                // 这条检查把"符号数被改成天文数字"的损坏挡在解码循环之前。
                if (static_cast<UInt64>(symbolCount) > static_cast<UInt64>(payloadBytes) * 8ull)
                {
                    error = String("BwtCodec::Decompress: symbol count exceeds payload capacity");
                    out.Clear();
                    return false;
                }

                Collections::List<UInt8> transformed;
                const bool decoded = (version == FormatVersion)
                    ? DecodeBlockV2(input + offset, payloadBytes, lengths, symbolCount,
                                    originalLength, transformed, error)
                    : DecodeBlockV1(input + offset, payloadBytes, lengths, symbolCount,
                                    originalLength, transformed, error);
                if (!decoded)
                {
                    out.Clear();
                    return false;
                }
                offset += payloadBytes;

                Collections::List<UInt8> plain;
                if (!Bwt::InverseTransform(transformed.Data(), transformed.Count(), primaryIndex,
                                           plain, error))
                {
                    out.Clear();
                    return false;
                }
                if (plain.Count() != originalLength)
                {
                    error = String("BwtCodec::Decompress: inverse transform length mismatch");
                    out.Clear();
                    return false;
                }
                if (plain.Count() != 0)
                {
                    out.PushRange(plain.Data(), plain.Count());
                }
            }
            return true;
        }

        /// <summary>判断数据是否以本格式的魔数开头。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="size">字节数。</param>
        /// <returns>至少 4 字节且前 3 字节为 XBWT 魔数时返回 true。</returns>
        [[nodiscard]] static bool LooksLikeBwt(const UInt8* data, SizeType size) noexcept
        {
            return data != nullptr && size >= 4 &&
                   data[0] == MagicB && data[1] == MagicW && data[2] == MagicT;
        }

    private:
        /// <summary>魔数第一个字节（'X'）。</summary>
        static constexpr UInt8 MagicB = 'X';
        /// <summary>魔数第二个字节（'B'）。</summary>
        static constexpr UInt8 MagicW = 'B';
        /// <summary>魔数第三个字节（'W'）。</summary>
        static constexpr UInt8 MagicT = 'W';
        /// <summary>当前格式版本：RUNA/RUNB 零游程编码。</summary>
        static constexpr UInt8 FormatVersion = 2u;
        /// <summary>历史格式版本：游程符号 + 一个原样写入的计数字节，仍能解码。</summary>
        static constexpr UInt8 LegacyVersion = 1u;
        /// <summary>文件头长度：魔数 3 + 版本 1 + 块大小高位 1。</summary>
        static constexpr SizeType HeaderSize = 5u;
        /// <summary>块头长度：模式 1 + 原始长度 4。</summary>
        static constexpr SizeType BlockHeaderSize = 5u;
        /// <summary>BWT 块在块头之后还要读的定长部分：primary 4 + 符号数 4。</summary>
        static constexpr SizeType EncodedBlockHeaderSize = 8u;
        /// <summary>块模式：原样存储。</summary>
        static constexpr UInt8 ModeStored = 0u;
        /// <summary>块模式：BWT + Huffman。</summary>
        static constexpr UInt8 ModeBwt = 1u;
        /// <summary>Huffman 字母表大小：256 个 MTF 索引 + RUNA + RUNB。</summary>
        static constexpr UInt32 SymbolCount = 258u;
        /// <summary>v1 格式的字母表大小：256 个索引 + 1 个游程符号。</summary>
        static constexpr UInt32 LegacySymbolCount = 257u;
        /// <summary>v1 的游程符号；其后跟一个原样写入的计数字节。</summary>
        static constexpr UInt32 RunSymbol = 256u;
        /// <summary>RUNA：二进制 0 位，同时给游程基数贡献 1。</summary>
        static constexpr UInt32 RunA = 256u;
        /// <summary>RUNB：二进制 1 位，同时给游程基数贡献 2。</summary>
        static constexpr UInt32 RunB = 257u;
        /// <summary>码长表的字节数（每个符号 4 bit）。</summary>
        static constexpr SizeType TableBytes = (SymbolCount + 1u) / 2u;
        /// <summary>允许的最小块大小。</summary>
        static constexpr SizeType MinBlockSize = 1u * 1024u;
        /// <summary>允许的最大块大小（受排序缓冲约束）。</summary>
        static constexpr SizeType MaxBlockSize = 4u * 1024u * 1024u;

        /// <summary>小端读取 32 位整数。</summary>
        /// <param name="data">至少 4 个可读字节。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 ReadLittleEndian32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>小端追加 32 位整数。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="value">待写入的值。</param>
        static void PushLittleEndian32(Collections::List<UInt8>& out, UInt32 value)
        {
            out.PushBack(static_cast<UInt8>(value & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 24) & 0xFFu));
        }

        /// <summary>MTF 变换：把字节映射成"距上次出现的位置"。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出 MTF 索引序列，长度相同。</param>
        /// <remarks>
        /// BWT 之后相同的上下文相邻，因此 MTF 索引大量落在 0/1/2 上，这正好是
        /// 后续 Huffman 最容易压小的分布。表格移动是 O(index) 的，最坏 256 次，
        /// 实测平均值只有个位数。
        /// </remarks>
        static void MoveToFront(const UInt8* data, SizeType size, Collections::List<UInt8>& out)
        {
            UInt8 table[256] = {};
            for (UInt32 symbol = 0; symbol < 256; ++symbol)
            {
                table[symbol] = static_cast<UInt8>(symbol);
            }
            out.Clear();
            out.Reserve(size);
            for (SizeType index = 0; index < size; ++index)
            {
                const UInt8 value = data[index];
                UInt32 position = 0;
                while (table[position] != value)
                {
                    ++position;
                }
                out.Add(static_cast<UInt8>(position));
                for (UInt32 step = position; step > 0; --step)
                {
                    table[step] = table[step - 1];
                }
                table[0] = value;
            }
        }

        /// <summary>MTF 逆变换：把索引序列还原成字节。</summary>
        /// <param name="indices">MTF 索引序列。</param>
        /// <param name="out">输出字节，长度相同。</param>
        static void InverseMoveToFront(const Collections::List<UInt8>& indices, Collections::List<UInt8>& out)
        {
            UInt8 table[256] = {};
            for (UInt32 symbol = 0; symbol < 256; ++symbol)
            {
                table[symbol] = static_cast<UInt8>(symbol);
            }
            out.Clear();
            out.Reserve(indices.Count());
            for (SizeType index = 0; index < indices.Count(); ++index)
            {
                const UInt32 position = indices[index];
                const UInt8 value = table[position];
                out.Add(value);
                for (UInt32 step = position; step > 0; --step)
                {
                    table[step] = table[step - 1];
                }
                table[0] = value;
            }
        }

        /// <summary>把 MTF 索引序列编成 v2 符号流：0~255 原样，零游程用 RUNA/RUNB。</summary>
        /// <param name="indices">MTF 索引序列。</param>
        /// <param name="symbols">输出符号流。</param>
        /// <remarks>
        /// bzip2 风格的 RLE2：长度为 N 的零游程写成 k 个 RUNA/RUNB，
        /// 其中 base = 2^k - 1、value = N - base 的二进制位（低位在前）决定每位是
        /// RUNA(0) 还是 RUNB(1)。解码端按"每个符号贡献 (1 + bit) &lt;&lt; 位数"还原，
        /// 因此 k 个符号能表示 [2^k - 1, 2^(k+1) - 2] 的所有游程长度。
        /// 相比 v1 的"256 + 8 位计数字节"，长游程从固定约 10 位降到约 log2(N)+1 位，
        /// 这正是 BWT+MTF 输出里最密集的那部分数据。
        /// </remarks>
        static void EncodeZeroRunsV2(const Collections::List<UInt8>& indices,
                                     Collections::List<UInt16>& symbols)
        {
            symbols.Clear();
            SizeType index = 0;
            while (index < indices.Count())
            {
                if (indices[index] != 0)
                {
                    symbols.Add(indices[index]);
                    ++index;
                    continue;
                }

                SizeType run = 1;
                while (index + run < indices.Count() && indices[index + run] == 0)
                {
                    ++run;
                }

                UInt32 digits = 1;
                while (run > (static_cast<UInt32>(1) << (digits + 1)) - 2u)
                {
                    ++digits;
                }
                const UInt32 base = (static_cast<UInt32>(1) << digits) - 1u;
                const UInt32 value = static_cast<UInt32>(run) - base;
                for (UInt32 bit = 0; bit < digits; ++bit)
                {
                    symbols.Add(((value >> bit) & 1u) != 0u ? RunB : RunA);
                }
                index += run;
            }
        }



        /// <summary>把一个块用 v2 格式编码进输出（必要时退回原样存储）。</summary>
        /// <param name="data">块起点。</param>
        /// <param name="size">块长度，至少 1。</param>
        /// <param name="out">输出容器。</param>
        /// <returns>成功返回 true。</returns>
        static bool EncodeBlock(const UInt8* data, SizeType size, Collections::List<UInt8>& out)
        {
            Collections::List<UInt8> transformed;
            UInt32 primaryIndex = 0;
            String error;
            if (!Bwt::Transform(data, size, transformed, primaryIndex, error))
            {
                return false;
            }

            Collections::List<UInt8> mtf;
            MoveToFront(transformed.Data(), transformed.Count(), mtf);

            Collections::List<UInt16> symbols;
            EncodeZeroRunsV2(mtf, symbols);

            UInt32 frequencies[SymbolCount] = {};
            for (SizeType index = 0; index < symbols.Count(); ++index)
            {
                ++frequencies[symbols[index]];
            }

            UInt8 lengths[SymbolCount] = {};
            if (!HuffmanBuilder::BuildLengths(frequencies, SymbolCount, 15, lengths))
            {
                return false;
            }

            HuffmanCode table;
            if (!HuffmanCode::Build(lengths, SymbolCount, table, error))
            {
                return false;
            }

            Collections::List<UInt8> payload;
            BitWriter writer(payload);
            for (SizeType index = 0; index < symbols.Count(); ++index)
            {
                UInt32 bits = 0;
                UInt32 bitCount = 0;
                if (!table.Encode(symbols[index], bits, bitCount))
                {
                    return false;
                }
                writer.WriteHuffmanCode(bits, bitCount);
            }
            writer.AlignToByte();

            const SizeType encodedSize = BlockHeaderSize + EncodedBlockHeaderSize + TableBytes + 4 +
                                         payload.Count();
            if (encodedSize >= BlockHeaderSize + size)
            {
                out.PushBack(ModeStored);
                PushLittleEndian32(out, static_cast<UInt32>(size));
                out.PushRange(data, size);
                return true;
            }

            out.PushBack(ModeBwt);
            PushLittleEndian32(out, static_cast<UInt32>(size));
            PushLittleEndian32(out, primaryIndex);
            PushLittleEndian32(out, static_cast<UInt32>(symbols.Count()));
            for (SizeType index = 0; index < TableBytes; ++index)
            {
                const UInt8 low = lengths[index * 2];
                const UInt8 high = (index * 2 + 1 < SymbolCount) ? lengths[index * 2 + 1] : 0;
                out.PushBack(static_cast<UInt8>((low & 0x0Fu) | static_cast<UInt8>(high << 4)));
            }
            PushLittleEndian32(out, static_cast<UInt32>(payload.Count()));
            if (payload.Count() != 0)
            {
                out.PushRange(payload.Data(), payload.Count());
            }
            return true;
        }



        /// <summary>解码 v1 格式的块载荷（游程符号 + 原样计数字节）。</summary>
        /// <param name="payload">Huffman 位流。</param>
        /// <param name="payloadBytes">位流字节数。</param>
        /// <param name="lengths">257 个符号的码长。</param>
        /// <param name="symbolCount">符号流长度（含游程符号与计数字节）。</param>
        /// <param name="originalLength">块原始长度，用于上限校验。</param>
        /// <param name="transformed">输出 BWT 最后一列。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 保留这条路是为了能解旧产物：格式升级后，用户手上已经落盘的 .xbwt 文件
        /// 不能突然变成垃圾。v1 的游程计数是**未编码的原样字节**，不参与 Huffman，
        /// 因此频率统计与解码循环都要跳过它。
        /// </remarks>
        static bool DecodeBlockV1(const UInt8* payload, SizeType payloadBytes, const UInt8* lengths,
                                UInt32 symbolCount, SizeType originalLength,
                                Collections::List<UInt8>& transformed, String& error)
        {
            HuffmanCode table;
            if (!HuffmanCode::Build(lengths, LegacySymbolCount, table, error))
            {
                return false;
            }

            BitReader reader(payload, payloadBytes);
            Collections::List<UInt8> indices;
            UInt32 decoded = 0;
            while (decoded < symbolCount)
            {
                UInt32 symbol = 0;
                if (!table.Decode(reader, symbol))
                {
                    error = String("BwtCodec: corrupted Huffman payload");
                    return false;
                }
                ++decoded;
                if (symbol == RunSymbol)
                {
                    UInt32 count = 0;
                    if (decoded >= symbolCount || !reader.ReadBits(8, count))
                    {
                        error = String("BwtCodec: truncated zero run");
                        return false;
                    }
                    ++decoded;
                    const SizeType repeat = static_cast<SizeType>(count) + 1;
                    if (repeat > originalLength - indices.Count())
                    {
                        error = String("BwtCodec: zero run exceeds the declared block length");
                        return false;
                    }
                    for (SizeType step = 0; step < repeat; ++step)
                    {
                        indices.Add(0);
                    }
                    continue;
                }
                if (indices.Count() >= originalLength)
                {
                    error = String("BwtCodec: decoded bytes exceed the declared block length");
                    return false;
                }
                indices.Add(static_cast<UInt8>(symbol));
            }

            if (indices.Count() != originalLength)
            {
                error = String("BwtCodec: decoded block length does not match the header");
                return false;
            }

            InverseMoveToFront(indices, transformed);
            return true;
        }
        /// <summary>解码 v2 格式的块载荷（RUNA/RUNB 零游程）。</summary>
        /// <param name="payload">Huffman 位流。</param>
        /// <param name="payloadBytes">位流字节数。</param>
        /// <param name="lengths">258 个符号的码长。</param>
        /// <param name="symbolCount">符号流长度。</param>
        /// <param name="originalLength">块原始长度，用于上限校验。</param>
        /// <param name="transformed">输出 BWT 最后一列。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 连续的 RUNA/RUNB 属于同一个游程；先收集这些符号，再从低位往高位
        /// 汇总 <c>(1 + bit) &lt;&lt; i</c>，得到零的个数。逐个符号维护累加器也行，
        /// 但收集后反向遍历更贴近编码端的"低位在前"定义，不容易写反。
        /// 游程展开前必须先与剩余容量比较：8 字节头声明 4 GiB 原始长度、
        /// 载荷却只有一个游程时，不能先分配再发现超界。
        /// </remarks>
        static bool DecodeBlockV2(const UInt8* payload, SizeType payloadBytes, const UInt8* lengths,
                                  UInt32 symbolCount, SizeType originalLength,
                                  Collections::List<UInt8>& transformed, String& error)
        {
            HuffmanCode table;
            if (!HuffmanCode::Build(lengths, SymbolCount, table, error))
            {
                return false;
            }

            BitReader reader(payload, payloadBytes);
            Collections::List<UInt8> indices;
            UInt32 decoded = 0;
            while (decoded < symbolCount)
            {
                UInt32 symbol = 0;
                if (!table.Decode(reader, symbol))
                {
                    error = String("BwtCodec: corrupted Huffman payload");
                    return false;
                }
                ++decoded;

                if (symbol != RunA && symbol != RunB)
                {
                    if (symbol > 255u)
                    {
                        error = String("BwtCodec: undefined Huffman symbol");
                        return false;
                    }
                    if (indices.Count() >= originalLength)
                    {
                        error = String("BwtCodec: decoded bytes exceed the declared block length");
                        return false;
                    }
                    indices.Add(static_cast<UInt8>(symbol));
                    continue;
                }

                UInt32 runSymbols[40] = {};
                UInt32 runCount = 0;
                runSymbols[runCount++] = symbol;
                bool pendingLiteral = false;
                UInt8 pendingValue = 0;
                while (decoded < symbolCount)
                {
                    UInt32 next = 0;
                    if (!table.Decode(reader, next))
                    {
                        error = String("BwtCodec: truncated RUNA/RUNB run");
                        return false;
                    }
                    ++decoded;
                    if (next != RunA && next != RunB)
                    {
                        // 多读了一个非游程符号：先保存，避免把它吞掉造成后续错位。
                        pendingLiteral = true;
                        pendingValue = static_cast<UInt8>(next);
                        break;
                    }
                    if (runCount >= sizeof(runSymbols) / sizeof(runSymbols[0]))
                    {
                        error = String("BwtCodec: RUNA/RUNB run is too long");
                        return false;
                    }
                    runSymbols[runCount++] = next;
                }

                UInt64 run = 0;
                for (UInt32 position = runCount; position > 0; --position)
                {
                    const UInt32 item = runSymbols[position - 1];
                    run = run * 2ull + ((item == RunB) ? 2ull : 1ull);
                    if (run > static_cast<UInt64>(originalLength))
                    {
                        error = String("BwtCodec: RUNA/RUNB run exceeds the declared block length");
                        return false;
                    }
                }
                const SizeType repeat = static_cast<SizeType>(run);
                if (repeat > originalLength - indices.Count())
                {
                    error = String("BwtCodec: zero run exceeds the declared block length");
                    return false;
                }
                for (SizeType step = 0; step < repeat; ++step)
                {
                    indices.Add(0);
                }

                if (pendingLiteral)
                {
                    if (indices.Count() >= originalLength)
                    {
                        error = String("BwtCodec: decoded bytes exceed the declared block length");
                        return false;
                    }
                    indices.Add(pendingValue);
                }
            }

            if (indices.Count() != originalLength)
            {
                error = String("BwtCodec: decoded block length does not match the header");
                return false;
            }

            InverseMoveToFront(indices, transformed);
            return true;
        }

    };
}  // namespace ASL::Compression
