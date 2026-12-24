#pragma once

// ============================================================================
//  ASL/Compression/Deflate.h
//  DEFLATE（RFC 1951）与 zlib 容器（RFC 1950）—— 自包含、零外部依赖
//
//  为什么不用系统 zlib
//  --------------------------------------------------------------------------
//  * 本库要求 header-only 且可在任意工具链下直接编译，链接第三方库会破坏这
//    一点；这里需要的又是一次性"缓冲到缓冲"的转换，自己实现比套用流式状态机
//    更短。
//  * 位流细节（LSB-first 打包、Huffman 码的位序反转）显式写在本文件里更便于
//    审计，也避免"压缩能过、解压别人的数据就炸"的典型事故。
//
//  RFC 1951 的两套位序（本文件最容易写错的地方）
//  --------------------------------------------------------------------------
//  * 除 Huffman 码本身外，所有字段（BFINAL/BTYPE、LEN/NLEN、长度与距离的附加
//    位、码长游程的附加位）都是 **LSB-first**：先发出的位落在字节低位。
//    BitWriter::WriteBits 正是按此约定实现——把 value 的低位先塞进缓冲。
//  * Huffman 码在 RFC 里按 **MSB-first** 书写：码 110 表示"先发 1，再发 1，
//    再发 0"。由于位流只能 LSB-first 追加，直接 WriteBits(6, 3) 会写出
//    0,1,1（反了）。因此编码时先取规范码（MSB-first），用
//    HuffmanCode::ReverseBits 翻转，再交给 WriteBits。解码端不必关心这一点：
//    BitReader 逐位吐出的就是"发送顺序"，把每一位左移进累积码即可复原
//    MSB-first 的规范码。
//  * 一句话总结：解压时按位读、往高位拼；压缩时按规范码取值、反转后写。
//
//  实现范围
//  --------------------------------------------------------------------------
//  * 压缩：LZ77（32 KiB 窗口 + 3 字节哈希链，最佳档带惰性匹配）产出令牌，再按块
//    在 stored / 固定 Huffman / 动态 Huffman 三种形式之间按"精确位数"择优。
//    动态表用 HuffmanCoding.h 的长度受限构造（15 位上限 + Kraft 完备性校验），
//    码长表本身用 16/17/18 游程压缩，因此输出体积与 zlib -9 基本持平
//    （典型文本差距在 1% 以内）。快速档只产出固定表：建三次树的开销在吞吐场景
//    换不回体积收益。
//  * 解压：三种块类型（stored / fixed / dynamic）全部支持，含 dynamic 的码长
//    Huffman 表与 16/17/18 游程，因此可以解压他人产生的数据。
//  * 校验：CRC-32 复用本库 Cryptography::Crc 的引擎，Adler-32 单独实现；
//    两者都支持 seed 以便分片累计。
//
//  失败语义
//  --------------------------------------------------------------------------
//  * 全部公开入口不抛异常（Collections::List 扩容外），失败返回 false 并把
//    人类可读的原因写入 String&amp; error；成功时 error 被清空。
//  * 解压前先校验结构与边界，绝不按流里声明的长度直接分配内存：所有写入都
//    经过统一出口，由 maxOutputBytes 拦截解压炸弹。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Cryptography/Crc.h"
#include "../String.h"
#include "HuffmanCoding.h"

#include <cstring>

namespace ASL::Compression
{
    // ========================================================================
    //  压缩等级
    // ========================================================================
    /// <summary>DEFLATE 的压缩等级；等级只影响编码器的搜索强度与块形式，不影响可解性。</summary>
    /// <remarks>
    /// 等级同时控制两件事：LZ77 哈希链的搜索深度，以及是否值得为每块建动态码表。
    /// Store 完全不压缩；Fast 只探 16 步且只用固定码表（省下三次建树）；Default
    /// 探 64 步并在三种块形式里择优；Best 探 256 步并启用惰性匹配（下一个位置能
    /// 吃到更长匹配时先写一个字面量）。<c>DeflateLevel</c> 与 zlib 的
    /// <c>Z_DEFAULT_COMPRESSION</c> 等档位没有数值对应关系，只是形状相似。
    /// </remarks>
    enum class DeflateLevel : UInt8
    {
        /// <summary>不压缩：每 65535 字节一个 stored 块，输出体积约为输入 + 5 字节/块。</summary>
        Store = 0,
        /// <summary>快速：哈希链只探 16 步，适合热路径或已压缩数据。</summary>
        Fast = 1,
        /// <summary>默认：哈希链探 64 步，在速度与压缩率之间取平衡。</summary>
        Default = 2,
        /// <summary>最佳：哈希链探 256 步，尽量榨干重复模式。</summary>
        Best = 3
    };

    /// <summary>逐块解压的结果，供增量解码器判断"该等更多输入"还是"数据真的坏了"。</summary>
    /// <remarks>
    /// 截断与损坏在块内部无法区分（两者都表现为"读到一半没有字节"），因此这里把
    /// 这类失败统一报成 <c>NeedMoreInput</c>，由调用方在输入明确结束时升级为错误。
    /// 只有"输出超过上限"这种与输入长度无关的失败才直接判 <c>Failed</c>。
    /// </remarks>
    enum class InflateStatus : UInt8
    {
        /// <summary>正好解完一个块，位流可以继续。</summary>
        BlockComplete = 0,
        /// <summary>当前缓冲不足以解完这个块，需要更多输入。</summary>
        NeedMoreInput = 1,
        /// <summary>数据确实不可解（例如保留块类型、输出超限）。</summary>
        Failed = 2
    };

    namespace Detail
    {
        /// <summary>把 <paramref name="bits"/> 的低 <paramref name="bitCount"/> 位按位翻转。</summary>
        /// <param name="bits">待翻转的值，只用低位部分。</param>
        /// <param name="bitCount">有效位数，0~32；为 0 时返回 0。</param>
        /// <returns>翻转后的值，位宽不变。</returns>
        /// <remarks>
        /// DEFLATE 的 Huffman 码按 MSB-first 定义，而位流是 LSB-first 追加，所以
        /// 写入前必须把码字翻过来。这里逐位循环而不是 64 位掩码技巧，因为码长最多
        /// 15 位、调用频率远低于解压路径，可读性更重要。
        /// </remarks>
        [[nodiscard]] inline UInt32 ReverseBits(UInt32 bits, UInt32 bitCount) noexcept
        {
            UInt32 result = 0;
            for (UInt32 index = 0; index < bitCount; ++index)
            {
                result = (result << 1) | (bits & 1u);
                bits >>= 1;
            }
            return result;
        }

        /// <summary>LZ77 滑动窗口大小（32 KiB），同时也是最大回溯距离。</summary>
        inline constexpr UInt32 WindowSize = 32768;
        /// <summary>最小匹配长度；短于 3 的匹配不划算（长度码加距离码至少要 13 位）。</summary>
        inline constexpr UInt32 MinMatchLength = 3;
        /// <summary>最大匹配长度，由长度码 285 定义。</summary>
        inline constexpr UInt32 MaxMatchLength = 258;
        /// <summary>DEFLATE 允许的最大 Huffman 码长。</summary>
        inline constexpr UInt32 MaxCodeLength = 15;
        /// <summary>字面量/长度符号上限，含 286、287 两个保留值。</summary>
        inline constexpr UInt32 LiteralSymbolCount = 288;
        /// <summary>距离符号上限，含 30、31 两个保留值。</summary>
        inline constexpr UInt32 DistanceSymbolCount = 32;
        /// <summary>哈希桶数量：2^15 个桶配 32 KiB 窗口，平均链长约 1。</summary>
        inline constexpr UInt32 HashBucketCount = 1u << 15;
        /// <summary>stored 块单块能承载的最大字节数（LEN 是 16 位字段）。</summary>
        inline constexpr UInt32 MaxStoredBlock = 65535;
        /// <summary>一个令牌块最多容纳多少个令牌。</summary>
        /// <remarks>
        /// 16384 是"频率统计收敛"和"表头开销占比"之间的折中：块越大，Huffman 表
        /// 越贴近整体分布、表头越摊薄，但一次编码要缓存的令牌也越多；16384 个令牌
        /// 最多占 64 KiB 内存，而表头只有几十字节，占比已经低于 0.1%。
        /// </remarks>
        inline constexpr UInt32 MaxBlockTokens = 16384;

        /// <summary>长度码 257~285 的起始长度（RFC 1951 §3.2.5）。</summary>
        inline constexpr UInt16 LengthBase[29] = {
            3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35,
            43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
        };

        /// <summary>与 <c>LengthBase</c> 一一对应的附加位数；码 285 没有附加位。</summary>
        inline constexpr UInt8 LengthExtraBits[29] = {
            0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3,
            3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
        };

        /// <summary>距离码 0~29 的起始距离（RFC 1951 §3.2.5）。</summary>
        inline constexpr UInt16 DistanceBase[30] = {
            1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257,
            385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289,
            16385, 24577
        };

        /// <summary>与 <c>DistanceBase</c> 一一对应的附加位数，最大 13（覆盖到 32768）。</summary>
        inline constexpr UInt8 DistanceExtraBits[30] = {
            0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7,
            7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
        };

        /// <summary>
        /// 码长码（0~18）在 dynamic 块头里的传输顺序（RFC 1951 §3.2.7）。
        /// 不是自然序；HCLEN 只给出前缀若干项，剩余项按 0 处理。
        /// </summary>
        inline constexpr UInt8 CodeLengthOrder[19] = {
            16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
        };

        /// <summary>按长度查长度码下标（0 对应符号 257，28 对应 285）。</summary>
        /// <param name="length">匹配长度，约定范围 3~258。</param>
        /// <returns>长度码下标；从大到小找第一个 <c>base &lt;= length</c> 的码，
        /// 保证 258 归到码 285 而不是码 284 的附加区间。</returns>
        [[nodiscard]] inline UInt32 LengthCodeIndex(UInt32 length) noexcept
        {
            for (UInt32 index = 28; index > 0; --index)
            {
                if (length >= LengthBase[index])
                {
                    return index;
                }
            }
            return 0;
        }

        /// <summary>按距离查距离码（0~29）。</summary>
        /// <param name="distance">回溯距离，约定范围 1~32768。</param>
        /// <returns>覆盖该距离的距离码；同样从大到小查找，避免边界值落到低一档。</returns>
        [[nodiscard]] inline UInt32 DistanceCodeIndex(UInt32 distance) noexcept
        {
            for (UInt32 index = 29; index > 0; --index)
            {
                if (distance >= DistanceBase[index])
                {
                    return index;
                }
            }
            return 0;
        }

        /// <summary>固定 Huffman 块的字面量/长度码长表（RFC 1951 §3.2.6）。</summary>
        /// <param name="lengths">输出数组，长度必须是 288。</param>
        /// <remarks>
        /// 0~143 用 8 位、144~255 用 9 位、256~279 用 7 位、280~287 用 8 位。
        /// 这组码长满足 Kraft 等式（1/4 + 1/2 + 1/4 = 1），因此用通用规范 Huffman
        /// 构造即可得到与 RFC 完全一致的码字，不必手抄码表——手抄错一位就会得到
        /// "看起来合理但永远对不上"的静默错误。
        /// </remarks>
        inline void FillFixedLiteralLengths(UInt8 (&lengths)[LiteralSymbolCount]) noexcept
        {
            for (UInt32 symbol = 0; symbol < 144; ++symbol)
            {
                lengths[symbol] = 8;
            }
            for (UInt32 symbol = 144; symbol < 256; ++symbol)
            {
                lengths[symbol] = 9;
            }
            for (UInt32 symbol = 256; symbol < 280; ++symbol)
            {
                lengths[symbol] = 7;
            }
            for (UInt32 symbol = 280; symbol < LiteralSymbolCount; ++symbol)
            {
                lengths[symbol] = 8;
            }
        }

        /// <summary>三字节乘法散列，取乘积高位使 2^15 个桶近似均匀。</summary>
        /// <param name="data">指向至少 3 个可读字节的起点。</param>
        /// <returns>0 ~ <c>HashBucketCount - 1</c> 之间的桶下标。</returns>
        /// <remarks>
        /// 先拼成 24 位再乘黄金比例常数：乘法把低位的规律性推到高位，取高位就能
        /// 避开"ASCII 文本低位分布极偏"的问题。这里不做滚动更新，因为一次性压缩
        /// 不需要 zlib 那种逐字节递推的省算力技巧。
        /// </remarks>
        [[nodiscard]] inline UInt32 Hash3(const UInt8* data) noexcept
        {
            const UInt32 value = static_cast<UInt32>(data[0]) |
                                 (static_cast<UInt32>(data[1]) << 8) |
                                 (static_cast<UInt32>(data[2]) << 16);
            // 右移 32 - 15 位取乘积高位，结果必然落在 [0, 32768)，直接当桶下标。
            return (value * 2654435761u) >> (32u - 15u);
        }

        /// <summary>把压缩等级映射为哈希链的最大搜索深度。</summary>
        /// <param name="level">压缩等级。</param>
        /// <returns>每步最多比较多少个候选位置；Store 返回 0（不做匹配搜索）。</returns>
        /// <remarks>
        /// 等级除了决定这里的搜索深度，还决定是否启用动态码表与惰性匹配（见
        /// <c>CompressBlocks</c>）。Best 用 256 步已覆盖绝大多数重复模式，再深
        /// 收益递减而耗时线性上升。
        /// </remarks>
        [[nodiscard]] inline UInt32 ChainLimit(DeflateLevel level) noexcept
        {
            switch (level)
            {
            case DeflateLevel::Fast: return 16;
            case DeflateLevel::Default: return 64;
            case DeflateLevel::Best: return 256;
            default: return 0;
            }
        }
    }  // namespace Detail

    // ========================================================================
    //  BitWriter
    // ========================================================================
    /// <summary>
    /// DEFLATE 位流写入器：把位按 LSB-first 追加到 <c>Collections::List&lt;UInt8&gt;</c>。
    /// </summary>
    /// <remarks>
    /// 内部维护一个 64 位累加器与 0~7 的位计数，写满 8 位就吐一个字节。因为单次
    /// 最多写 32 位，累加器最多用到 7 + 32 = 39 位，UInt64 足够，不会溢出。
    /// 对象只持有目标容器的引用（不拥有），生命周期由调用方保证；容器扩容不影响
    /// 正确性，因为每次都通过引用重新取指针。
    /// </remarks>
    class BitWriter final
    {
    public:
        /// <summary>绑定输出容器；已有内容会被保留，新字节追加在末尾。</summary>
        /// <param name="output">接收位流的容器，必须以引用形式活得比本对象长。</param>
        explicit BitWriter(Collections::List<UInt8>& output) noexcept
            : target(&output)
            , buffer(0)
            , bufferedBits(0)
        {}

        /// <summary>写入不超过 32 位的字段，低位先出。</summary>
        /// <param name="value">待写入的值；高于 <paramref name="bitCount"/> 的位被忽略。</param>
        /// <param name="bitCount">要写多少位，0 表示不写；大于 32 时按 32 处理。</param>
        /// <remarks>
        /// 这里刻意不检查"写的是否超出容器容量"——输出是内存容器，容量由 List
        /// 自行增长；真正的错误只可能来自分配失败，那属于 List 的异常范围。
        /// </remarks>
        void WriteBits(UInt32 value, UInt32 bitCount)
        {
            if (bitCount == 0)
            {
                return;
            }
            if (bitCount > 32)
            {
                bitCount = 32;
            }
            const UInt64 mask = (bitCount >= 32)
                ? 0xFFFFFFFFull
                : ((static_cast<UInt64>(1) << bitCount) - 1ull);
            buffer |= (static_cast<UInt64>(value) & mask) << bufferedBits;
            bufferedBits += bitCount;
            while (bufferedBits >= 8)
            {
                target->PushBack(static_cast<UInt8>(buffer & 0xFFull));
                buffer >>= 8;
                bufferedBits -= 8;
            }
        }

        /// <summary>写入一个 Huffman 码：先按 MSB-first 取码，翻转后再按 LSB-first 写入。</summary>
        /// <param name="code">规范码，按 RFC 表里的 MSB-first 形式给出。</param>
        /// <param name="bitCount">码长，1~15。</param>
        /// <remarks>
        /// 这是全文件唯一需要"反转位序"的地方。漏掉这一步时压缩端与解压端都是
        /// 自己写的会互相抵消（自测能过），但与真实 zlib 数据一交叉就立刻失败，
        /// 所以单独抽成有名字的函数而不是让调用方自己拼。
        /// </remarks>
        void WriteHuffmanCode(UInt32 code, UInt32 bitCount)
        {
            WriteBits(Detail::ReverseBits(code, bitCount), bitCount);
        }

        /// <summary>补齐到字节边界后再写一个整字节。</summary>
        /// <param name="value">要写入的字节。</param>
        /// <remarks>stored 块头之后的数据区必须是字节对齐的，这个入口把"补零 + 写字节"合成一步。</remarks>
        void WriteAlignedByte(UInt8 value)
        {
            AlignToByte();
            target->PushBack(value);
        }

        /// <summary>补齐到字节边界后追加一段连续字节。</summary>
        /// <param name="data">源数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <remarks>stored 块的数据区走这里：一次 PushRange 比逐字节 PushBack 快，且
        /// 不会在补充字节与数据之间插进多余的分支。</remarks>
        void WriteAlignedBytes(const UInt8* data, SizeType size)
        {
            AlignToByte();
            if (size != 0 && data != nullptr)
            {
                target->PushRange(data, size);
            }
        }

        /// <summary>取出尚未落地的缓冲位（0~7 位），用于跨调用保持位连续性。</summary>
        /// <param name="bits">输出位值，低位对齐。</param>
        /// <param name="count">输出位数，0~7。</param>
        /// <remarks>
        /// DEFLATE 的块之间没有"对齐标记"，因此把流切成多段写入时，上一段末尾的
        /// 不完整字节必须由下一段接着写。丢掉这几位（或者当成填充补零）会让下一块
        /// 的块头错位，解压端读到的就是垃圾——这正是"分段压缩能在自家解压器上跑通、
        /// 交给 zlib 就报 LEN/NLEN 不匹配"的根因。
        /// </remarks>
        void TakeRemainder(UInt32& bits, UInt32& count) const noexcept
        {
            bits = static_cast<UInt32>(buffer & 0xFFull);
            count = bufferedBits;
        }

        /// <summary>用上一段遗留的缓冲位初始化写入器。</summary>
        /// <param name="bits">遗留位值。</param>
        /// <param name="count">遗留位数，必须小于 8。</param>
        void SeedRemainder(UInt32 bits, UInt32 count) noexcept
        {
            buffer = static_cast<UInt64>(bits) & ((count >= 8) ? 0xFFull : ((1ull << count) - 1ull));
            bufferedBits = (count >= 8) ? 0u : count;
        }

        /// <summary>把当前位缓冲的剩余高位补零后落成一个字节；已在边界上则什么都不做。</summary>
        /// <remarks>
        /// 补零是 RFC 1951 对 stored 块的要求（"skip any remaining bits in current
        /// partially used byte"）。丢弃未满字节里已写入的位是安全的：那里只可能是
        /// 本块最后几个字段的填充。
        /// </remarks>
        void AlignToByte() noexcept
        {
            if (bufferedBits > 0)
            {
                target->PushBack(static_cast<UInt8>(buffer & 0xFFull));
                buffer = 0;
                bufferedBits = 0;
            }
        }

        /// <summary>从流开始算起已经写出的总位数（含尚未落地的缓冲位）。</summary>
        /// <returns>位数，等于 <c>ByteCount() * 8 + 缓冲位数</c>。</returns>
        [[nodiscard]] UInt64 BitPosition() const noexcept
        {
            return static_cast<UInt64>(target->Count()) * 8ull + bufferedBits;
        }

        /// <summary>已经落地到容器的整字节数；用于在 stored 块里回填 LEN/NLEN。</summary>
        /// <returns>容器当前长度，不含尚未凑满一字节的缓冲位。</returns>
        [[nodiscard]] SizeType ByteCount() const noexcept
        {
            return target->Count();
        }

    private:
        /// <summary>输出容器，不拥有。</summary>
        Collections::List<UInt8>* target;
        /// <summary>位累加器，低位是尚未落地的位。</summary>
        UInt64 buffer;
        /// <summary>累加器里有效位数，始终 0~7。</summary>
        UInt32 bufferedBits;
    };

    // ========================================================================
    //  BitReader
    // ========================================================================
    /// <summary>
    /// DEFLATE 位流读取器：按 LSB-first 从只读缓冲取位，越界一律返回 false。
    /// </summary>
    /// <remarks>
    /// 读取失败时**不推进**读指针：调用方在判断失败后可以直接放弃，也可以换一种
    /// 解释重试，不会因为"读了一半"而错位。这一点对"截断输入必须干净地失败"
    /// 很关键——如果越界时推进了指针，后续错误信息就会指向错误的偏移。
    /// </remarks>
    class BitReader final
    {
    public:
        /// <summary>绑定一段只读字节。</summary>
        /// <param name="data">数据起点；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数，读取位置以位为单位从这里推导。</param>
        explicit BitReader(const UInt8* data, SizeType size) noexcept
            : source(data)
            , byteLength(size)
            , bitOffset(0)
        {}

        /// <summary>读若干位，LSB-first 组装到 <paramref name="out"/> 的低位。</summary>
        /// <param name="bitCount">要读的位数，1~32。</param>
        /// <param name="out">输出值，高位补 0；失败时被置 0。</param>
        /// <returns>剩余位不足或参数非法时返回 false，且读指针不动。</returns>
        /// <remarks>
        /// 位序不能换：DEFLATE 的字段是"最低位先出现在流里"，所以第 i 个读到的位
        /// 要放到结果的第 i 位，而不是左移累加。
        /// </remarks>
        [[nodiscard]] bool ReadBits(UInt32 bitCount, UInt32& out)
        {
            out = 0;
            if (bitCount == 0)
            {
                return true;
            }
            if (bitCount > 32 || source == nullptr)
            {
                return false;
            }
            const UInt64 totalBits = TotalBits();
            if (bitOffset > totalBits || static_cast<UInt64>(bitCount) > totalBits - bitOffset)
            {
                return false;
            }
            UInt32 value = 0;
            for (UInt32 index = 0; index < bitCount; ++index)
            {
                const UInt64 position = bitOffset + index;
                const UInt8 current = source[static_cast<SizeType>(position >> 3)];
                value |= static_cast<UInt32>((current >> (position & 7ull)) & 1u) << index;
            }
            bitOffset += bitCount;
            out = value;
            return true;
        }

        /// <summary>先对齐到字节边界，再读一个整字节。</summary>
        /// <param name="out">输出字节；失败时被置 0。</param>
        /// <returns>对齐后仍有完整字节时返回 true。</returns>
        /// <remarks>
        /// 对齐会丢弃当前字节里剩余的填充位。RFC 1951 允许这些位是任意值，所以
        /// "跳过"而不是"校验为零"才是正确行为。
        /// </remarks>
        [[nodiscard]] bool ReadAlignedByte(UInt8& out)
        {
            out = 0;
            AlignToByte();
            if (source == nullptr || bitOffset + 8ull > TotalBits())
            {
                return false;
            }
            out = source[static_cast<SizeType>(bitOffset >> 3)];
            bitOffset += 8;
            return true;
        }

        /// <summary>先对齐到字节边界，再读一段连续字节。</summary>
        /// <param name="destination">目标缓冲，必须能容纳 <paramref name="byteCount"/> 字节。</param>
        /// <param name="byteCount">字节数；0 时直接成功。</param>
        /// <returns>剩余不足时返回 false，且不写目标缓冲、不推进读指针。</returns>
        /// <remarks>stored 块的数据区走这条路径：一次 memcpy 比逐字节读快得多，也保证原子性。</remarks>
        [[nodiscard]] bool ReadAlignedBytes(UInt8* destination, SizeType byteCount)
        {
            AlignToByte();
            if (byteCount == 0)
            {
                return true;
            }
            if (source == nullptr || destination == nullptr)
            {
                return false;
            }
            const UInt64 totalBits = TotalBits();
            if (bitOffset > totalBits)
            {
                return false;
            }
            if (static_cast<UInt64>(byteCount) > (totalBits - bitOffset) / 8ull)
            {
                return false;
            }
            std::memcpy(destination, source + static_cast<SizeType>(bitOffset >> 3), byteCount);
            bitOffset += static_cast<UInt64>(byteCount) * 8ull;
            return true;
        }

        /// <summary>把读位置推到下一个字节边界，丢弃本字节剩余的填充位。</summary>
        void AlignToByte() noexcept
        {
            bitOffset = (bitOffset + 7ull) & ~static_cast<UInt64>(7ull);
        }

        /// <summary>是否还有未消费的位。</summary>
        /// <returns>读位置严格小于总位数时为 true。</returns>
        [[nodiscard]] bool HasBits() const noexcept
        {
            return bitOffset < TotalBits();
        }

        /// <summary>从流起点算起已消费的位数。</summary>
        /// <returns>位偏移；可用于错误信息里定位出错位置。</returns>
        [[nodiscard]] UInt64 BitPosition() const noexcept
        {
            return bitOffset;
        }

        /// <summary>把读位置直接设到指定的位偏移。</summary>
        /// <param name="offset">目标位偏移。</param>
        /// <returns>偏移不超过总位数时返回 true 并生效；越界时返回 false 且不改动位置。</returns>
        /// <remarks>
        /// 给"可恢复解压"用：增量解码器在每个块结束时记下位偏移，下一批数据到达后
        /// 从该偏移继续，而不是从头重扫整个流。允许偏移停在非字节边界上——块与块
        /// 之间本来就没有对齐要求。
        /// </remarks>
        [[nodiscard]] bool SeekBits(UInt64 offset) noexcept
        {
            if (offset > TotalBits())
            {
                return false;
            }
            bitOffset = offset;
            return true;
        }

    private:
        /// <summary>数据总位数；按 UInt64 计算避免 32 位平台上 SizeType 乘法溢出。</summary>
        [[nodiscard]] UInt64 TotalBits() const noexcept
        {
            return static_cast<UInt64>(byteLength) * 8ull;
        }

        /// <summary>只读数据起点，不拥有。</summary>
        const UInt8* source;
        /// <summary>数据字节数。</summary>
        SizeType byteLength;
        /// <summary>当前读位置，单位是位。</summary>
        UInt64 bitOffset;
    };

    // ========================================================================
    //  Checksums
    // ========================================================================
    /// <summary>DEFLATE 相关的两种校验：Adler-32（zlib 容器）与 CRC-32（gzip 容器）。</summary>
    /// <remarks>
    /// 两者都提供 seed 形参以支持分片累计：把上一次的返回值传回去即可，等价于对
    /// 拼接后的整段数据算一次。
    /// </remarks>
    class Checksums final
    {
    public:
        /// <summary>禁用实例化：只有静态函数，没有状态。</summary>
        Checksums() = delete;

        /// <summary>计算 RFC 1950 定义的 Adler-32。</summary>
        /// <param name="data">数据起点；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="seed">上一次的结果；首次调用传 1（这也是空数据的校验值）。</param>
        /// <returns>32 位校验值，高 16 位是 B、低 16 位是 A。</returns>
        /// <remarks>
        /// 模数是 65521（小于 2^16 的最大素数）。为了不做除法，每 5552 字节才取一次
        /// 模：5552 是使 B 在累加过程中不会溢出 UInt32 的最大块长（255*n*(n+1)/2 与
        /// 65521*(n+1) 都小于 2^32-1）。超过这个块长就必须中途归约，否则会静默溢出。
        /// </remarks>
        [[nodiscard]] static UInt32 Adler32(const UInt8* data, SizeType size, UInt32 seed = 1) noexcept
        {
            constexpr UInt32 Modulus = 65521;
            constexpr SizeType MaxChunk = 5552;

            UInt32 sumA = seed & 0xFFFFu;
            UInt32 sumB = (seed >> 16) & 0xFFFFu;
            if (data == nullptr || size == 0)
            {
                return (sumB << 16) | sumA;
            }

            SizeType remaining = size;
            const UInt8* cursor = data;
            while (remaining > 0)
            {
                const SizeType chunk = (remaining < MaxChunk) ? remaining : MaxChunk;
                for (SizeType index = 0; index < chunk; ++index)
                {
                    sumA += cursor[index];
                    sumB += sumA;
                }
                sumA %= Modulus;
                sumB %= Modulus;
                cursor += chunk;
                remaining -= chunk;
            }
            return (sumB << 16) | sumA;
        }

        /// <summary>计算 CRC-32/ISO-HDLC（即 gzip、PNG、ZIP 用的那种）。</summary>
        /// <param name="data">数据起点；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="seed">上一次的结果；首次调用传 0（与 zlib 的 crc32(0, ...) 一致）。</param>
        /// <returns>32 位校验值。</returns>
        /// <remarks>
        /// 直接复用 <c>Cryptography::Crc</c>：它已经按 CRC RevEng 目录实现了
        /// CRC-32/ISO-HDLC（poly 0x04C11DB7、init/xorout 全 1、refin/refout 为真，
        /// check 值 0xCBF43926），再造一张 256 项表只会多一份手抄风险。
        /// 关键映射是 <c>init = ReverseBits32(seed) ^ 0xFFFFFFFF</c>，不是
        /// <c>seed ^ 0xFFFFFFFF</c>：<c>Crc::Compute</c> 的引擎是 MSB-first，输出时会
        /// 做一次 <c>ReflectOut</c>（32 位全翻转）再异或；而 crc32 的 seed 语义是
        /// "上一段已经翻转、已经异或过的最终值"。把最终值直接当寄存器初值，等于把
        /// 上一次的输出又翻转了一遍。seed=0 时两种写法恰好重合（0 翻转仍是 0，
        /// 异或全 1 后是 0xFFFFFFFF），所以单段调用永远看不出问题——分片累计
        /// （例如流式 gzip 的 CRC）才会静默算出错误值。
        /// </remarks>
        [[nodiscard]] static UInt32 Crc32(const UInt8* data, SizeType size, UInt32 seed = 0)
        {
            Cryptography::Crc::Parameters parameters = Cryptography::Crc::Crc32IsoHdlc();
            parameters.InitialValue = static_cast<UInt64>(Detail::ReverseBits(seed, 32) ^ 0xFFFFFFFFu);
            const UInt64 value = Cryptography::Crc::Compute(parameters, data, size);
            return static_cast<UInt32>(value & 0xFFFFFFFFull);
        }
    };

    // ========================================================================
    //  HuffmanCode
    // ========================================================================
    /// <summary>规范 Huffman 码表（RFC 1951 §3.2.2），用于 fixed/dynamic 两族码表。</summary>
    /// <remarks>
    /// 只保存"码长到符号"的规范排布，不展开成大查找表：DEFLATE 的码表最多 288 个
    /// 符号、码长 15，逐位解码已经足够快，而查表会把对象撑到几十 KB，放在栈上很危险。
    /// 每个对象约 1.5 KB，仍建议不要一次建太多份。
    /// </remarks>
    struct HuffmanCode final
    {
    public:
        /// <summary>由码长表构造规范码表。</summary>
        /// <param name="lengths">每个符号的码长，0 表示该符号不使用。</param>
        /// <param name="symbolCount">符号个数，最多 288。</param>
        /// <param name="out">输出码表；失败时保持无效状态（<c>IsValid</c> 为 false）。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>码表合法时返回 true。</returns>
        /// <remarks>
        /// 拒绝三种非法输入，这是安全解码的前提：
        /// 1. 超额订阅（over-subscribed）：Kraft 和大于 1，即出现"两个不同符号共享
        ///    同一码字前缀"的矛盾，任何解码都会产生歧义，必须报错而不是随便挑一个；
        /// 2. 完全不完整：所有码长都为 0，没有可解码的符号；
        /// 3. 一般意义的不完整（Kraft 和小于 1）。这里唯一放行的特例是"只有一个
        ///    符号且码长为 1"——RFC 1951 §3.2.7 明确说只用一个距离码时就该这样编码，
        ///    剩下那个码字永远不出现，属于合法的 incomplete code。其它不完整码表在
        ///    zlib 里同样被拒绝，放行会让损坏数据被解成看似合理的垃圾。
        /// </remarks>
        static bool Build(const UInt8* lengths, SizeType symbolCount, HuffmanCode& out, String& error)
        {
            error = String();
            out = HuffmanCode();

            if (lengths == nullptr || symbolCount == 0)
            {
                error = String("HuffmanCode::Build: empty symbol set");
                return false;
            }
            if (symbolCount > MaxSymbols)
            {
                error = String("HuffmanCode::Build: symbol count exceeds 288");
                return false;
            }

            UInt32 used = 0;
            for (SizeType symbol = 0; symbol < symbolCount; ++symbol)
            {
                const UInt8 length = lengths[symbol];
                if (length > Detail::MaxCodeLength)
                {
                    error = String("HuffmanCode::Build: code length exceeds 15 bits");
                    return false;
                }
                out.lengths_[symbol] = length;
                if (length > 0)
                {
                    ++out.counts_[length];
                    ++used;
                    if (length > out.maxLength_)
                    {
                        out.maxLength_ = length;
                    }
                }
            }
            if (used == 0)
            {
                error = String("HuffmanCode::Build: every symbol has code length 0");
                return false;
            }

            // Kraft-McMillan 不等式：每深入一层，可用码字数是上一层的两倍减去本层占用。
            Int32 available = 1;
            for (UInt32 length = 1; length <= Detail::MaxCodeLength; ++length)
            {
                available <<= 1;
                available -= static_cast<Int32>(out.counts_[length]);
                if (available < 0)
                {
                    error = String("HuffmanCode::Build: over-subscribed code table");
                    return false;
                }
            }
            if (available > 0 && !(used == 1 && out.maxLength_ == 1))
            {
                error = String("HuffmanCode::Build: incomplete code table");
                return false;
            }

            // 规范码分配：同码长的码字按符号序递增，长度每加一就整体左移一位。
            UInt32 nextCode[Detail::MaxCodeLength + 1] = {};
            UInt32 code = 0;
            for (UInt32 length = 1; length <= Detail::MaxCodeLength; ++length)
            {
                code = (code + out.counts_[length - 1]) << 1;
                nextCode[length] = code;
            }

            UInt32 offsets[Detail::MaxCodeLength + 1] = {};
            UInt32 running = 0;
            for (UInt32 length = 1; length <= Detail::MaxCodeLength; ++length)
            {
                offsets[length] = running;
                running += out.counts_[length];
            }

            for (SizeType symbol = 0; symbol < symbolCount; ++symbol)
            {
                const UInt8 length = out.lengths_[symbol];
                if (length == 0)
                {
                    continue;
                }
                out.codes_[symbol] = static_cast<UInt16>(nextCode[length] & 0x7FFFu);
                ++nextCode[length];
                // 解码表按"码长升序、同长按符号升序"排列，与规范码的数值顺序一致。
                out.symbols_[offsets[length]] = static_cast<UInt16>(symbol);
                ++offsets[length];
            }

            out.alphabetSize_ = static_cast<UInt32>(symbolCount);
            out.usedCount_ = used;
            out.valid_ = true;
            return true;
        }

        /// <summary>把 <paramref name="symbol"/> 编码为规范码。</summary>
        /// <param name="symbol">符号值，必须小于构造时的符号个数且码长非 0。</param>
        /// <param name="bits">输出码字，**MSB-first**，调用方需先翻转再交给 BitWriter。</param>
        /// <param name="bitCount">输出码长。</param>
        /// <returns>符号可用时返回 true；未构造、越界或该符号码长为 0 时返回 false。</returns>
        /// <remarks>
        /// 这里坚持返回 MSB-first 的规范码而不是直接反转：解码端与编码端的对称性
        /// 更容易验证，也让"到底哪一层负责翻转"只有一个明确答案（BitWriter 的
        /// WriteHuffmanCode）。
        /// </remarks>
        [[nodiscard]] bool Encode(UInt32 symbol, UInt32& bits, UInt32& bitCount) const noexcept
        {
            bits = 0;
            bitCount = 0;
            if (!valid_ || symbol >= alphabetSize_)
            {
                return false;
            }
            if (lengths_[symbol] == 0)
            {
                return false;
            }
            bits = codes_[symbol];
            bitCount = lengths_[symbol];
            return true;
        }

        /// <summary>从位流解码一个符号。</summary>
        /// <param name="reader">位流读取器，读到一半失败时其位置可能已前移。</param>
        /// <param name="symbol">输出符号。</param>
        /// <returns>读到的码字属于本表时返回 true；位流耗尽或码字未定义时返回 false。</returns>
        /// <remarks>
        /// 采用规范解码（与 zlib 的 puff 相同）：逐位读入并左移进累积码，每加一位就
        /// 判断该长度下的码字区间 [first, first + count) 是否命中。命中时按"小于该
        /// 长度的码字数"换算符号下标。这正好抵消了编码端的位序反转：位流按发送顺序
        /// 逐位到达，累积码自然回到 MSB-first 的数值。
        /// 与查表法相比它省内存但慢一些；码长上限 15，最坏每符号 15 次一位读。
        /// </remarks>
        [[nodiscard]] bool Decode(BitReader& reader, UInt32& symbol) const
        {
            symbol = 0;
            if (!valid_)
            {
                return false;
            }
            UInt32 code = 0;
            UInt32 first = 0;
            UInt32 index = 0;
            for (UInt32 length = 1; length <= Detail::MaxCodeLength; ++length)
            {
                UInt32 bit = 0;
                if (!reader.ReadBits(1, bit))
                {
                    return false;
                }
                code |= bit;
                const UInt32 count = counts_[length];
                if (code < first + count)
                {
                    const UInt32 slot = index + (code - first);
                    if (slot >= usedCount_)
                    {
                        return false;
                    }
                    symbol = symbols_[slot];
                    return true;
                }
                index += count;
                first = (first + count) << 1;
                code <<= 1;
            }
            // 走满 15 位仍未命中：码字不存在（损坏数据或码表不匹配）。
            return false;
        }

        /// <summary>码表是否可用于编解码。</summary>
        /// <returns>成功通过 <c>Build</c> 后为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return valid_;
        }

        /// <summary>实际拥有码字的符号个数（码长非 0 的数量）。</summary>
        /// <returns>0 ~ 288；未构造时为 0。注意它可能小于构造时传入的符号个数，
        /// 因为一列全 0 的码长表示"该符号不使用"。</returns>
        [[nodiscard]] SizeType SymbolCount() const noexcept
        {
            return usedCount_;
        }

        /// <summary>本表的最大码长。</summary>
        /// <returns>1 ~ 15；未构造时为 0。</returns>
        /// <remarks>dynamic 块头里码长码的最大长度也必须落入 15，越界要在读之前就拒绝。</remarks>
        [[nodiscard]] UInt32 MaxBitLength() const noexcept
        {
            return maxLength_;
        }

        /// <summary>把 MSB-first 的规范码翻转为 DEFLATE 位流所需的 LSB-first 值。</summary>
        /// <param name="bits">规范码。</param>
        /// <param name="bitCount">码长。</param>
        /// <returns>可直接交给 <c>BitWriter::WriteBits</c> 的值。</returns>
        /// <remarks>对外暴露是为了让调用方（含测试）能显式验证位序，而不必依赖内部细节。</remarks>
        [[nodiscard]] static UInt32 ReverseBits(UInt32 bits, UInt32 bitCount) noexcept
        {
            return Detail::ReverseBits(bits, bitCount);
        }

    private:
        /// <summary>单个码表能容纳的最大符号数。</summary>
        static constexpr UInt32 MaxSymbols = 288;

        /// <summary>每个码长上有多少个符号（下标 0 恒为 0）。</summary>
        UInt16 counts_[Detail::MaxCodeLength + 1] = {};

        /// <summary>按码长升序、同长按符号升序排列的符号表，解码时按偏移取用。</summary>
        UInt16 symbols_[MaxSymbols] = {};

        /// <summary>每个符号的规范码（MSB-first）。</summary>
        UInt16 codes_[MaxSymbols] = {};

        /// <summary>每个符号的码长，0 表示不使用。</summary>
        UInt8 lengths_[MaxSymbols] = {};

        /// <summary>构造时传入的符号个数，也是 <c>Encode</c> 的合法上界。</summary>
        /// <remarks>
        /// 必须与 <c>usedCount_</c> 分开保存：真实数据的字面量表往往只有几十个符号有
        /// 码字（其余码长为 0），若用"有码字的符号数"当上界，<c>Encode(256)</c> 这种
        /// 对合法符号的查询会被误判为越界。
        /// </remarks>
        UInt32 alphabetSize_ = 0;

        /// <summary>拥有码字的符号个数，等于 <c>symbols_</c> 的有效长度。</summary>
        UInt32 usedCount_ = 0;

        /// <summary>最大码长。</summary>
        UInt32 maxLength_ = 0;

        /// <summary><c>Build</c> 成功与否。</summary>
        bool valid_ = false;
    };

    // ========================================================================
    //  Deflate
    // ========================================================================
    /// <summary>RFC 1951 原始 DEFLATE 流的压缩与解压。</summary>
    /// <remarks>
    /// 压缩端先做 LZ77（32 KiB 窗口 + 3 字节哈希链），再把令牌按块编码成
    /// stored / 固定 Huffman / 动态 Huffman 中位数最少的一种；解压端是完整的三种
    /// 块类型解码器。两端共享同一套长度/距离表，避免"编码用一张表、解码用另一张表"
    /// 这类只有交叉测试才能发现的错位。
    /// </remarks>
    class Deflate final
    {
    private:
        /// <summary>
        /// 允许 zlib 容器直接在本类输出上追加：先写 2 字节头，再让 DEFLATE 体接在
        /// 后面，避免"先压到临时容器再整体拷贝"的额外内存与一次全量复制。
        /// </summary>
        friend class Zlib;

        /// <summary>
        /// gzip 容器同样需要在已写好的头部后面追加 DEFLATE 体（头部长度可变），
        /// 因此共享同一个追加入口而不是先压到临时缓冲再拼接。
        /// </summary>
        friend class GZip;

        /// <summary>
        /// 流式编码器必须自己持有位写入器（块之间要保留不足一字节的位），
        /// 因此直接调用块级写入原语，而不是走"一次性压缩"的入口。
        /// </summary>
        friend class DeflateEncoder;

        /// <summary>解压输出出口：屏蔽"写进 List 还是写进定长缓冲"的差异。</summary>
        /// <remarks>
        /// 所有字节都从这里落地，因此解压炸弹防护只需检查一处：<c>limit</c> 非 0 时
        /// 任何超出都会立刻失败，而不是先分配内存再发现超限。定长模式下
        /// <c>capacity</c> 就是硬边界，写满即失败（对应 <c>DecompressTo</c> 的语义）。
        /// </remarks>
        class InflateSink final
        {
        public:
            /// <summary>目标容器；为 nullptr 时走定长缓冲模式。</summary>
            Collections::List<UInt8>* list = nullptr;
            /// <summary>定长目标缓冲；仅在 <c>list</c> 为 nullptr 时使用。</summary>
            UInt8* fixed = nullptr;
            /// <summary>定长模式的容量。</summary>
            SizeType capacity = 0;
            /// <summary>已经写出的字节数。</summary>
            SizeType count = 0;
            /// <summary>允许的最大输出字节数，0 表示不限。</summary>
            SizeType limit = 0;
            /// <summary>是否启用输出上限；允许上限本身为 0（仅接受空输出）。</summary>
            bool limitEnabled = false;
            /// <summary>最近一次写入是否因达到输出上限失败。</summary>
            bool limitExceeded = false;
            /// <summary>预设字典（窗口前缀），可空。</summary>
            /// <remarks>
            /// DEFLATE 允许回溯到"本次流开始之前"的数据，这正是 RFC 1950 的 FDICT
            /// 与 HTTP 的 <c>deflate-dict</c> 用法：字典相当于在流开始前已经输出过的
            /// 字节。它只参与回溯，不计入 <c>Count()</c>，也不占用输出上限。
            /// </remarks>
            const UInt8* dictionary = nullptr;
            /// <summary>预设字典的字节数，最多 32768（更长的部分解压端无法回溯到）。</summary>
            SizeType dictionarySize = 0;

            /// <summary>当前已写出字节数。</summary>
            [[nodiscard]] SizeType Count() const noexcept
            {
                return count;
            }

            /// <summary>写一个字节，越界（超限或超容量）时失败。</summary>
            /// <param name="value">字节值。</param>
            /// <param name="error">失败原因。</param>
            /// <returns>写入成功返回 true。</returns>
            bool Put(UInt8 value, String& error)
            {
                if ((limitEnabled || limit != 0) && count >= limit)
                {
                    error = String("Deflate: output exceeds maxOutputBytes limit");
                    limitExceeded = true;
                    return false;
                }
                if (list != nullptr)
                {
                    list->PushBack(value);
                }
                else
                {
                    if (count >= capacity)
                    {
                        error = String("Deflate::DecompressTo: output buffer is too small");
                        return false;
                    }
                    fixed[count] = value;
                }
                ++count;
                return true;
            }

            /// <summary>批量追加字节，用于 stored 块的数据区。</summary>
            /// <param name="data">源数据。</param>
            /// <param name="length">字节数。</param>
            /// <param name="error">失败原因。</param>
            /// <returns>全部写入返回 true；超限时可能已写入一部分。</returns>
            bool AppendBytes(const UInt8* data, SizeType length, String& error)
            {
                for (SizeType index = 0; index < length; ++index)
                {
                    if (!Put(data[index], error))
                    {
                        return false;
                    }
                }
                return true;
            }

            /// <summary>按回溯距离复制一段已解出的数据。</summary>
            /// <param name="distance">回溯距离，1 ~ <c>Count() + dictionarySize</c>。</param>
            /// <param name="length">要复制的字节数。</param>
            /// <param name="error">失败原因。</param>
            /// <returns>复制成功返回 true。</returns>
            /// <remarks>
            /// 必须**逐字节向前**复制而不是 memcpy：DEFLATE 允许距离小于长度
            /// （例如 distance=1、length=258 就是用前一个字节填满一段），此时源区间
            /// 与目标区间重叠且目标尚未生成，只有顺序复制才等价于"边生成边引用"。
            /// 有预设字典时，回溯可以越过流的起点落进字典：虚拟缓冲是
            /// "字典 + 已输出字节"，源位置按这个拼接视图计算。跨过交界处的匹配
            /// （前半段来自字典、后半段来自刚解出的数据）也必须正确。
            /// </remarks>
            bool Copy(SizeType distance, SizeType length, String& error)
            {
                if (distance == 0 || distance > count + dictionarySize)
                {
                    error = String("Deflate: back-reference distance exceeds decoded output");
                    return false;
                }
                const SizeType start = count;
                for (SizeType index = 0; index < length; ++index)
                {
                    // 源在"字典 + 输出"拼接视图里的绝对位置；拼接视图的总长度随
                    // 输出增长，但每一次引用的基准是复制开始时的位置，所以用 start。
                    const SizeType source = dictionarySize + start - distance + index;
                    const UInt8 value = (source < dictionarySize)
                        ? dictionary[source]
                        : ((list != nullptr) ? (*list)[source - dictionarySize]
                                             : fixed[source - dictionarySize]);
                    if (!Put(value, error))
                    {
                        return false;
                    }
                }
                return true;
            }
        };

    public:
        /// <summary>把一段内存压缩为原始 DEFLATE 位流（无 zlib 头、无校验尾）。</summary>
        /// <param name="input">输入数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="out">输出容器；成功时被清空并填成完整位流，失败时内容未定义。</param>
        /// <param name="level">压缩等级；<c>Store</c> 产出 stored 块，其余产出 fixed 块。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// 单块输出：整个输入放在一个 BFINAL=1 的块里，不会切成多块（stored 例外，
        /// 受 16 位 LEN 限制必须每 65535 字节一块）。超过 2 GiB 的输入无法用 Int32
        /// 表示哈希链位置，自动退回 stored，保证不会因为位置回绕而产生错误匹配。
        /// </remarks>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             DeflateLevel level, String& error)
        {
            error = String();
            out.Clear();
            return CompressAppend(input, size, out, level, error);
        }

        /// <summary>省略压缩等级的版本，等价于传 <c>DeflateLevel::Default</c>。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="out">输出容器。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// 用重载而不是默认实参，是因为 <paramref name="error"/> 排在 level 之后，
        /// C++ 不允许"非尾部形参带默认值"；拆成两个入口既保留了
        /// <c>Compress(in, n, out, error)</c> 的写法，也不必给引用形参造一个哑对象。
        /// </remarks>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             String& error)
        {
            return Compress(input, size, out, DeflateLevel::Default, error);
        }

        

        /// <summary>用预设字典压缩：解压时必须提供同一份字典。</summary>
        /// <param name="dictionary">字典字节；nullptr 表示无字典。</param>
        /// <param name="dictionarySize">字典字节数，只有最后 32768 字节有效。</param>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="level">压缩等级。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// 典型用途是 HTTP 的 <c>deflate-dict</c> 与 RFC 1950 的 FDICT：双方事先约定
        /// 一段"领域字典"（例如一组常见 JSON 键名），短消息的重复内容就能直接命中
        /// 字典而不必自带。字典本身不进入压缩产物，因此字典选得越贴合数据，
        /// 收益越大；选错则连表头开销都收不回来。
        /// </remarks>
        static bool CompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize,
                                           const UInt8* input, SizeType size,
                                           Collections::List<UInt8>& out, DeflateLevel level,
                                           String& error)
        {
            error = String();
            out.Clear();
            BitWriter writer(out);
            if (!CompressBlocksInto(writer, dictionary, dictionarySize, input, size, level, true, error))
            {
                out.Clear();
                return false;
            }
            writer.AlignToByte();
            return true;
        }

        /// <summary>解压原始 DEFLATE 位流。</summary>
        /// <param name="input">位流起点；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">位流字节数。</param>
        /// <param name="out">输出容器；成功时被清空并填成解压结果。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数，0 表示不限。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解压成功返回 true。</returns>
        /// <remarks>
        /// <paramref name="maxOutputBytes"/> 是防解压炸弹的唯一闸门：DEFLATE 的压缩比
        /// 理论上没有上限（几百字节可膨胀成几 GB），因此在没有显式上限时本函数会
        /// 按流内容持续增长内存。处理不可信输入时务必给一个业务上合理的上界
        /// （例如"不超过 HTTP 请求声明的长度"）。
        /// 中途失败时 <paramref name="out"/> 被清空，避免调用方误用半截数据。
        /// </remarks>
        static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                               SizeType maxOutputBytes, String& error)
        {
            SizeType consumed = 0;
            return DecompressWithConsumed(input, size, out, maxOutputBytes, consumed, error);
        }

        /// <summary>解压原始 DEFLATE 位流，并报告它占用了多少字节输入。</summary>
        /// <param name="input">位流起点；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">位流字节数。</param>
        /// <param name="out">输出容器；成功时被清空并填成解压结果。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数，0 表示不限。</param>
        /// <param name="consumed">成功时为位流占用的整字节数（末字节按向上取整），
        /// 失败时为 0。用于在同一段输入里继续解析后续结构（gzip 的 CRC/ISIZE、
        /// 多成员拼接等）。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解压成功返回 true。</returns>
        /// <remarks>
        /// DEFLATE 流本身以位为单位结束，最后一个字节里通常还剩若干填充位。容器格式
        /// （gzip、zlib）的尾部总在下一字节边界上，因此这里按 <c>ceil(bits/8)</c>
        /// 汇报占用长度，而不是精确的位数——调用方拿到的游标可以直接用于后续
        /// 定长字段的读取。
        /// 不检查"位流之后还有没有多余字节"：拼接多个 DEFLATE 流是合法用法，
        /// 判定尾部内容属于谁由容器层负责。
        /// </remarks>
        static bool DecompressWithConsumed(const UInt8* input, SizeType size,
                                           Collections::List<UInt8>& out, SizeType maxOutputBytes,
                                           SizeType& consumed, String& error)
        {
            error = String();
            out.Clear();
            consumed = 0;
            if (input == nullptr && size != 0)
            {
                error = String("Deflate::Decompress: input is null but size is not zero");
                return false;
            }

            BitReader reader(input, size);
            InflateSink sink;
            sink.list = &out;
            sink.limit = maxOutputBytes;
            sink.limitEnabled = maxOutputBytes != 0;
            if (!InflateStream(reader, sink, error))
            {
                out.Clear();
                return false;
            }
            const UInt64 bits = reader.BitPosition();
            consumed = static_cast<SizeType>((bits + 7ull) / 8ull);
            return true;
        }

        /// <summary>用预设字典解压原始 DEFLATE 位流。</summary>
        /// <param name="dictionary">字典字节；必须与压缩端使用的完全一致。</param>
        /// <param name="dictionarySize">字典字节数，只有最后 32768 字节参与回溯。</param>
        /// <param name="input">位流起点。</param>
        /// <param name="size">位流字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数，0 表示不限。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解压成功返回 true。</returns>
        /// <remarks>
        /// 字典被当作"流开始之前已经输出过的字节"参与回溯，但不计入输出、也不占用
        /// <paramref name="maxOutputBytes"/>：上限针对的是真正交付给调用方的数据。
        /// 字典不匹配不会立刻暴露成"距离越界"——大多数情况下会解出一段长度正确、
        /// 内容错误的数据，因此容器层（RFC 1950 的 DICTID）才用 Adler-32 提前校验。
        /// </remarks>
        static bool DecompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize,
                                             const UInt8* input, SizeType size,
                                             Collections::List<UInt8>& out, SizeType maxOutputBytes,
                                             String& error)
        {
            error = String();
            out.Clear();
            if (input == nullptr && size != 0)
            {
                error = String("Deflate::Decompress: input is null but size is not zero");
                return false;
            }
            if (dictionary == nullptr)
            {
                dictionarySize = 0;
            }
            if (dictionarySize > Detail::WindowSize)
            {
                dictionary += dictionarySize - Detail::WindowSize;
                dictionarySize = Detail::WindowSize;
            }

            BitReader reader(input, size);
            InflateSink sink;
            sink.list = &out;
            sink.limit = maxOutputBytes;
            sink.dictionary = dictionary;
            sink.dictionarySize = dictionarySize;
            if (!InflateStream(reader, sink, error))
            {
                out.Clear();
                return false;
            }
            return true;
        }

        /// <summary>从指定位偏移开始，只解一个 DEFLATE 块并报告块结束位置。</summary>
        /// <param name="input">位流缓冲。</param>
        /// <param name="size">缓冲字节数。</param>
        /// <param name="startBit">本块起始位偏移（可以停在字节中间）。</param>
        /// <param name="out">输出容器；本块解出的字节被追加。</param>
        /// <param name="maxOutputBytes">本块允许写入的最大字节数，0 表示不限。</param>
        /// <param name="dictionary">回溯字典，可空。</param>
        /// <param name="dictionarySize">字典字节数。</param>
        /// <param name="finished">输出本块是否为 BFINAL 块。</param>
        /// <param name="endBit">输出本块结束后的位偏移（仅 <c>BlockComplete</c> 时有效）。</param>
        /// <param name="error">失败或需要更多输入时的原因。</param>
        /// <returns>块完成 / 需要更多输入 / 数据不可解。</returns>
        /// <remarks>
        /// 这是增量解压的积木：调用方持有一段缓冲与一个"块边界"位偏移，反复调用本函数
        /// 推进。返回 <c>NeedMoreInput</c> 时 <paramref name="out"/> 里可能已有本块的
        /// 部分输出（函数无法在块中间回滚），调用方应丢弃这一段的增量、保留位偏移
        /// 不变，等新数据到了再重试同一个块。
        /// 之所以按块而不是按"每条指令"切分，是因为块内状态（Huffman 表、窗口）在
        /// 块边界上可以完整重建，不需要把解码器写成显式状态机。
        /// </remarks>
        static InflateStatus InflateOneBlock(const UInt8* input, SizeType size, UInt64 startBit,
                                             Collections::List<UInt8>& out, SizeType maxOutputBytes,
                                             const UInt8* dictionary, SizeType dictionarySize,
                                              bool& finished, UInt64& endBit, String& error,
                                              bool enforceOutputLimit = false)
        {
            error = String();
            finished = false;
            endBit = startBit;
            if (input == nullptr && size != 0)
            {
                error = String("Deflate::InflateOneBlock: input is null but size is not zero");
                return InflateStatus::Failed;
            }

            BitReader reader(input, size);
            if (!reader.SeekBits(startBit))
            {
                error = String("Deflate::InflateOneBlock: start bit is beyond the end of input");
                return InflateStatus::NeedMoreInput;
            }

            InflateSink sink;
            sink.list = &out;
            sink.limit = maxOutputBytes;
            sink.limitEnabled = enforceOutputLimit || maxOutputBytes != 0;
            sink.dictionary = dictionary;
            sink.dictionarySize = dictionarySize;

            UInt32 lastFlag = 0;
            UInt32 blockType = 0;
            if (!reader.ReadBits(1, lastFlag) || !reader.ReadBits(2, blockType))
            {
                error = String("Deflate: truncated stream before block header");
                return InflateStatus::NeedMoreInput;
            }

            bool ok = false;
            switch (blockType)
            {
            case 0: ok = InflateStored(reader, sink, error); break;
            case 1: ok = InflateFixed(reader, sink, error); break;
            case 2: ok = InflateDynamic(reader, sink, error); break;
            default:
                error = String("Deflate: reserved block type 3");
                return InflateStatus::Failed;
            }

            if (!ok)
            {
                // 输出上限与输入长度无关，属于硬错误；其余一律按"输入不足"上报，
                // 由调用方在流结束时把保留的错误信息升级为最终错误。
                if (sink.limitExceeded)
                {
                    return InflateStatus::Failed;
                }
                return InflateStatus::NeedMoreInput;
            }

            finished = (lastFlag != 0);
            endBit = reader.BitPosition();
            return InflateStatus::BlockComplete;
        }

        /// <summary>把原始 DEFLATE 位流解压到调用方预分配的定长缓冲。</summary>
        /// <param name="input">位流起点。</param>
        /// <param name="size">位流字节数。</param>
        /// <param name="output">目标缓冲，容量由 <paramref name="outputCapacity"/> 给出。</param>
        /// <param name="outputCapacity">目标缓冲容量；0 时只接受空结果。</param>
        /// <param name="written">实际写出的字节数；失败时为 0。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解压成功且完全装进目标缓冲时返回 true。</returns>
        /// <remarks>
        /// 适用于"已知原始大小"的场景（例如 zlib 头里没有长度、但协议另有声明）：
        /// 一次分配到位，避免 List 反复扩容与最后的大块拷贝。
        /// 缓冲不足时返回 false 而不是部分成功——部分结果对调用方没有意义，且会让
        /// "写出去的长度"与"实际内容"不一致。
        /// </remarks>
        static bool DecompressTo(const UInt8* input, SizeType size, UInt8* output,
                                 SizeType outputCapacity, SizeType& written, String& error)
        {
            error = String();
            written = 0;
            if (input == nullptr && size != 0)
            {
                error = String("Deflate::DecompressTo: input is null but size is not zero");
                return false;
            }
            if (output == nullptr && outputCapacity != 0)
            {
                error = String("Deflate::DecompressTo: output buffer is null");
                return false;
            }

            BitReader reader(input, size);
            InflateSink sink;
            sink.fixed = output;
            sink.capacity = outputCapacity;
            if (!InflateStream(reader, sink, error))
            {
                return false;
            }
            written = sink.Count();
            return true;
        }

    private:
        // --------------------------------------------------------------------
        //  压缩端
        // --------------------------------------------------------------------

        /// <summary>把 DEFLATE 位流追加到 <paramref name="out"/> 现有内容之后。</summary>
        /// <param name="input">输入数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="out">输出容器，内容被保留并在末尾追加位流。</param>
        /// <param name="level">压缩等级。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 与公开的 <c>Compress</c> 仅差"是否先清空"，抽出来是为了让 zlib 容器能把
        /// 2 字节头先写进去再追加 DEFLATE 体，而不必先压缩到临时缓冲再整体复制。
        /// 注意 BitWriter 只在构造时记录容器引用，因此追加模式下位流从当前长度接着写，
        /// 不需要额外对齐（DEFLATE 体本身以位为单位、与前面的字节边界无耦合）。
        /// </remarks>
        static bool CompressAppend(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                                   DeflateLevel level, String& error)
        {
            BitWriter writer(out);
            if (!CompressBlocksInto(writer, nullptr, 0, input, size, level, true, error))
            {
                return false;
            }
            writer.AlignToByte();
            return true;
        }

        /// <summary>把输入切成 stored 块（BTYPE=00）写出。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器。</param>
        /// <param name="finalBlock">是否是整条流的最后一段；false 时所有块都写 BFINAL=0。</param>
        /// <returns>总是 true：stored 只可能因为 List 分配失败而中断。</returns>
        /// <remarks>
        /// 每块格式：BFINAL(1) + BTYPE(2) + 补零到字节 + LEN(2, LE) + NLEN(2, LE) + 原始
        /// 字节。LEN 是 16 位，所以单块最多 65535 字节；size 为 0 且是最后一段时仍要
        /// 写一个空块，否则产物不是"完整的 DEFLATE 流"（没有任何块就以 BFINAL=1
        /// 结束的流），解压端会认为输入被截断。
        /// </remarks>
        static bool CompressStored(BitWriter& writer, const UInt8* input, SizeType size,
                                   bool finalBlock)
        {
            if (size == 0 && !finalBlock)
            {
                return true;   // 空段且不是最后一段：什么都不写，流继续
            }
            SizeType offset = 0;
            while (true)
            {
                const SizeType remaining = size - offset;
                const SizeType chunk = (remaining < Detail::MaxStoredBlock)
                    ? remaining
                    : static_cast<SizeType>(Detail::MaxStoredBlock);
                const bool lastOfData = (offset + chunk) >= size;
                const bool last = lastOfData && finalBlock;

                writer.WriteBits(last ? 1u : 0u, 1);
                writer.WriteBits(0u, 2);   // BTYPE = 00（stored）
                writer.AlignToByte();

                const UInt16 length = static_cast<UInt16>(chunk);
                const UInt16 complement = static_cast<UInt16>(length ^ 0xFFFFu);
                writer.WriteBits(length & 0xFFu, 8);
                writer.WriteBits((length >> 8) & 0xFFu, 8);
                writer.WriteBits(complement & 0xFFu, 8);
                writer.WriteBits((complement >> 8) & 0xFFu, 8);
                if (chunk > 0)
                {
                    writer.WriteAlignedBytes(input + offset, chunk);
                }

                offset += chunk;
                if (lastOfData)
                {
                    break;
                }
            }
            return true;
        }

        /// <summary>写一个 Huffman 符号；固定码表下不会失败。</summary>
        /// <param name="writer">位流写入器。</param>
        /// <param name="table">码表。</param>
        /// <param name="symbol">符号值。</param>
        /// <remarks>
        /// 编码失败的返回值被丢弃是有意的：调用点只会传入固定码表里必然存在的符号
        /// （0~285 的字面量/长度码与 0~29 的距离码），失败即代表程序错误而非数据问题。
        /// </remarks>
        static void EmitSymbol(BitWriter& writer, const HuffmanCode& table, UInt32 symbol)
        {
            UInt32 bits = 0;
            UInt32 bitCount = 0;
            if (table.Encode(symbol, bits, bitCount))
            {
                writer.WriteHuffmanCode(bits, bitCount);
            }
        }

        // --------------------------------------------------------------------
        //  压缩端
        // --------------------------------------------------------------------

        /// <summary>LZ77 令牌：字面量，或"匹配长度 + 回溯距离"。</summary>
        /// <remarks>
        /// 用 <c>Distance == 0</c> 而不是额外的标志位区分两种令牌：距离 0 在 DEFLATE
        /// 里本来就不合法（最小距离是 1），因此不会与真实匹配混淆，一个结构体就能
        /// 同时承载两种情况，令牌数组的体积也保持在 4 字节/个。
        /// </remarks>
        struct Token final
        {
            /// <summary>字面量字节值（0~255），或匹配长度（3~258）。</summary>
            UInt16 Length = 0;
            /// <summary>回溯距离（1~32768）；0 表示这是字面量。</summary>
            UInt16 Distance = 0;
        };

        /// <summary>32 KiB 滑窗哈希链匹配器。</summary>
        /// <remarks>
        /// 与"边走边插"的经典写法不同，这里用一个单调递增的 <c>inserted</c> 游标保证
        /// 每个位置最多登记一次。这样匹配器可以被"前进 N 字节"整体跳过（惰性匹配、
        /// 长匹配），不必在每个被跳过的位置上重复登记，也不会出现自环。
        /// </remarks>
        class MatchFinder final
        {
        public:
            /// <summary>绑定输入并预置空的哈希表。</summary>
            /// <param name="data">输入数据，生命周期必须覆盖本对象。</param>
            /// <param name="length">输入字节数。</param>
            /// <param name="depth">每条链最多比较多少个候选位置。</param>
            MatchFinder(const UInt8* data, SizeType length, UInt32 depth)
                : input(data)
                , size(length)
                , chainLimit(depth)
                , head(static_cast<SizeType>(Detail::HashBucketCount), -1)
                , chain(static_cast<SizeType>(Detail::WindowSize), -1)
                , inserted(0)
            {}

            /// <summary>在 <paramref name="position"/> 处找最长匹配。</summary>
            /// <param name="position">当前编码位置。</param>
            /// <param name="bestLength">输出匹配长度；没有匹配时为 0。</param>
            /// <param name="bestDistance">输出回溯距离；没有匹配时为 0。</param>
            /// <remarks>
            /// 调用前不要求调用方手动登记过任何位置：函数内部会把 <c>[0, position)</c>
            /// 里尚未登记的位置补齐。剩余字节不足 3 个时直接返回无匹配，因为
            /// DEFLATE 的最短匹配就是 3。
            /// </remarks>
            void Find(SizeType position, SizeType& bestLength, SizeType& bestDistance)
            {
                bestLength = 0;
                bestDistance = 0;
                if (position + Detail::MinMatchLength > size)
                {
                    return;
                }
                InsertUpTo(position);

                const UInt32 bucket = Detail::Hash3(input + position);
                Int32 candidate = head[bucket];
                const SizeType remaining = size - position;
                const SizeType maxLength = (remaining < Detail::MaxMatchLength)
                    ? remaining
                    : static_cast<SizeType>(Detail::MaxMatchLength);

                UInt32 budget = chainLimit;
                while (candidate >= 0 && budget > 0)
                {
                    --budget;
                    const SizeType candidatePosition = static_cast<SizeType>(candidate);
                    const SizeType distance = position - candidatePosition;
                    if (distance == 0 || distance > Detail::WindowSize)
                    {
                        break;
                    }
                    // 先用"当前最优长度的下一个字节"做一次廉价淘汰：绝大多数候选
                    // 在这一步就被排除，不必进入逐字节比较。
                    if (bestLength < maxLength &&
                        input[candidatePosition + bestLength] == input[position + bestLength])
                    {
                        SizeType length = 0;
                        while (length < maxLength &&
                               input[candidatePosition + length] == input[position + length])
                        {
                            ++length;
                        }
                        if (length > bestLength)
                        {
                            bestLength = length;
                            bestDistance = distance;
                            if (length == maxLength)
                            {
                                break;
                            }
                        }
                    }

                    const Int32 next = chain[candidatePosition & (Detail::WindowSize - 1)];
                    if (next >= candidate)
                    {
                        break;   // 环形槽已被更新位置覆盖，继续走会成环
                    }
                    candidate = next;
                }
            }

        private:
            /// <summary>把 <c>[inserted, limit)</c> 的每个位置登记进哈希链。</summary>
            /// <param name="limit">登记到这个位置之前为止（不含）。</param>
            /// <remarks>
            /// 末尾不足 3 字节的位置不可能成为匹配起点，直接跳过并把游标推到
            /// <paramref name="limit"/>，否则 <c>inserted</c> 会永远追不上 <c>limit</c>
            /// 而在调用点形成死循环。
            /// </remarks>
            void InsertUpTo(SizeType limit)
            {
                while (inserted < limit)
                {
                    if (size - inserted < Detail::MinMatchLength)
                    {
                        inserted = limit;
                        return;
                    }
                    const UInt32 bucket = Detail::Hash3(input + inserted);
                    chain[inserted & (Detail::WindowSize - 1)] = head[bucket];
                    head[bucket] = static_cast<Int32>(inserted);
                    ++inserted;
                }
            }

            /// <summary>输入数据，不拥有。</summary>
            const UInt8* input;
            /// <summary>输入字节数。</summary>
            SizeType size;
            /// <summary>每条哈希链的最大比较次数。</summary>
            UInt32 chainLimit;
            /// <summary>哈希桶，存"最近一次出现该三元组的位置"。</summary>
            Collections::List<Int32> head;
            /// <summary>环形前驱表，大小为 32 KiB。</summary>
            Collections::List<Int32> chain;
            /// <summary>已登记位置的上界。</summary>
            SizeType inserted;
        };

        /// <summary>动态 Huffman 块头的全部中间结果。</summary>
        /// <remarks>
        /// 把"建表"和"写位流"分开，是因为选择块形式时必须先知道三种形式的精确位数；
        /// 若边算边写，就只能在已经写出块头之后才发现另一种形式更省，届时不带
        /// 回溯的位流无法撤回。
        /// </remarks>
        struct DynamicTables final
        {
            /// <summary>字面量/长度码表。</summary>
            HuffmanCode literal;
            /// <summary>距离码表。</summary>
            HuffmanCode distance;
            /// <summary>码长码表（0~18 符号，码长不超过 7）。</summary>
            HuffmanCode codeLength;
            /// <summary>字面量与距离码长的游程序列（两段拼在一起传输）。</summary>
            Collections::List<CodeLengthRun> runs;
            /// <summary>字面量/长度码长，长度 288，仅前 286 项有效。</summary>
            UInt8 literalLengths[Detail::LiteralSymbolCount] = {};
            /// <summary>距离码长，长度 32。</summary>
            UInt8 distanceLengths[Detail::DistanceSymbolCount] = {};
            /// <summary>码长码的码长，按符号 0~18 排列。</summary>
            UInt8 codeLengthLengths[CodeLengthCodec::SymbolCount] = {};
            /// <summary>HLIT：字面量码长个数，257~286。</summary>
            UInt32 hlit = 0;
            /// <summary>HDIST：距离码长个数，1~32。</summary>
            UInt32 hdist = 0;
            /// <summary>HCLEN：码长码长个数，4~19。</summary>
            UInt32 hclen = 0;
            /// <summary>头部（块头 3 位 + 计数字段 + 码长表 + 游程）的总位数。</summary>
            UInt64 headerBits = 0;
            /// <summary>三张码表是否都构造成功。</summary>
            bool valid = false;
        };

        /// <summary>构造动态块的头部（不做位流写入）。</summary>
        /// <param name="literalFreq">字面量/长度符号频率，长度 288，其中 256 必须非零。</param>
        /// <param name="distanceFreq">距离符号频率，长度 32。</param>
        /// <param name="hasMatches">本块是否含匹配（否则距离表只放一个 1 位码）。</param>
        /// <param name="tables">输出头部结构。</param>
        /// <returns>三张码表都能构造出来时返回 true。</returns>
        /// <remarks>
        /// 三个计数字段的裁剪规则来自 RFC 1951 §3.2.7，写错任何一处都会被解压端
        /// 判为"码长表与声明不符"：
        /// * HLIT 至少 257（即使 256 以上的符号一个都没用到），最多 286；
        /// * HDIST 至少 1，最多 32；
        /// * HCLEN 至少 4，且按 <c>CodeLengthOrder</c> 的前缀顺序裁到最后一项非零。
        /// 码长码本身必须完备（Kraft 和等于 1）：zlib 的 inflate_table 对 CODES 类型
        /// 不接受任何不完整码表，连"单符号"特例都不放行。
        /// </remarks>
        static bool BuildDynamicTables(const UInt32* literalFreq, const UInt32* distanceFreq,
                                        bool hasMatches, DynamicTables& tables)
        {
            tables = DynamicTables();
            if (!HuffmanBuilder::BuildLengths(literalFreq, 286, Detail::MaxCodeLength,
                                              tables.literalLengths))
            {
                return false;
            }
            if (hasMatches)
            {
                if (!HuffmanBuilder::BuildLengths(distanceFreq, 30, Detail::MaxCodeLength,
                                                  tables.distanceLengths))
                {
                    return false;
                }
            }
            else
            {
                // 没有匹配时距离表用不到，但 HDIST 仍须 >= 1，且"码长 1 的单符号表"
                // 是 DEFLATE 明确允许的唯一不完备形式。
                tables.distanceLengths[0] = 1;
            }

            UInt32 hlit = 257;
            for (UInt32 symbol = 286; symbol > 257; --symbol)
            {
                if (tables.literalLengths[symbol - 1] != 0)
                {
                    hlit = symbol;
                    break;
                }
            }
            UInt32 hdist = 1;
            for (UInt32 symbol = 32; symbol > 1; --symbol)
            {
                if (tables.distanceLengths[symbol - 1] != 0)
                {
                    hdist = symbol;
                    break;
                }
            }

            CodeLengthCodec::Encode(tables.literalLengths, hlit, tables.runs);
            CodeLengthCodec::Encode(tables.distanceLengths, hdist, tables.runs);

            UInt32 codeLengthFreq[CodeLengthCodec::SymbolCount] = {};
            CodeLengthCodec::Frequencies(tables.runs.Data(), tables.runs.Count(), codeLengthFreq);
            if (!HuffmanBuilder::BuildLengths(codeLengthFreq, CodeLengthCodec::SymbolCount, 7,
                                              tables.codeLengthLengths))
            {
                return false;
            }

            UInt32 hclen = 4;
            for (UInt32 index = 19; index > 4; --index)
            {
                if (tables.codeLengthLengths[Detail::CodeLengthOrder[index - 1]] != 0)
                {
                    hclen = index;
                    break;
                }
            }

            String buildError;
            if (!HuffmanCode::Build(tables.literalLengths, 286, tables.literal, buildError))
            {
                return false;
            }
            if (!HuffmanCode::Build(tables.distanceLengths, hasMatches ? 30 : 1,
                                    tables.distance, buildError))
            {
                return false;
            }
            if (!HuffmanCode::Build(tables.codeLengthLengths, CodeLengthCodec::SymbolCount,
                                    tables.codeLength, buildError))
            {
                return false;
            }

            tables.hlit = hlit;
            tables.hdist = hdist;
            tables.hclen = hclen;
            tables.headerBits = 3ull + 14ull + 3ull * hclen;
            tables.headerBits += HuffmanBuilder::BitCost(tables.codeLengthLengths, codeLengthFreq,
                                                         CodeLengthCodec::SymbolCount);
            tables.headerBits += CodeLengthCodec::ExtraBitCount(tables.runs.Data(), tables.runs.Count());
            tables.valid = true;
            return true;
        }

        /// <summary>按给定码表写出一串令牌，并补上块结束符。</summary>
        /// <param name="writer">位流写入器。</param>
        /// <param name="tokens">令牌序列。</param>
        /// <param name="literal">字面量/长度码表。</param>
        /// <param name="distance">距离码表。</param>
        /// <remarks>
        /// 长度与距离的附加位在这里按 RFC 表写入，取值方式是"实际值减基值"，低位在前。
        /// 码 285（长度 258）的附加位为 0，这是唯一一个"基值等于最大值"的长度码，
        /// 写错会变成 258 也走 5 位附加位、输出多 5 位垃圾。
        /// </remarks>
        static void EmitTokens(BitWriter& writer, const Collections::List<Token>& tokens,
                               const HuffmanCode& literal, const HuffmanCode& distance)
        {
            for (SizeType index = 0; index < tokens.Count(); ++index)
            {
                const Token& token = tokens[index];
                if (token.Distance == 0)
                {
                    EmitSymbol(writer, literal, token.Length);
                    continue;
                }

                const UInt32 lengthIndex = Detail::LengthCodeIndex(token.Length);
                EmitSymbol(writer, literal, 257u + lengthIndex);
                const UInt32 lengthExtra = Detail::LengthExtraBits[lengthIndex];
                if (lengthExtra != 0)
                {
                    writer.WriteBits(static_cast<UInt32>(token.Length) - Detail::LengthBase[lengthIndex],
                                     lengthExtra);
                }

                const UInt32 distanceIndex = Detail::DistanceCodeIndex(token.Distance);
                EmitSymbol(writer, distance, distanceIndex);
                const UInt32 distanceExtra = Detail::DistanceExtraBits[distanceIndex];
                if (distanceExtra != 0)
                {
                    writer.WriteBits(static_cast<UInt32>(token.Distance) - Detail::DistanceBase[distanceIndex],
                                     distanceExtra);
                }
            }
            EmitSymbol(writer, literal, 256u);   // 块结束符
        }

        /// <summary>统计令牌里所有长度/距离附加位的位数。</summary>
        /// <param name="tokens">令牌序列。</param>
        /// <returns>附加位总数；字面量不贡献任何位。</returns>
        /// <remarks>
        /// 固定表与动态表的附加位完全相同，因此只算一次就能在代价比较里共用，
        /// 避免"动态算一遍、固定再算一遍"时漏掉某个分支。
        /// </remarks>
        static UInt64 TokenExtraBits(const Collections::List<Token>& tokens)
        {
            UInt64 bits = 0;
            for (SizeType index = 0; index < tokens.Count(); ++index)
            {
                const Token& token = tokens[index];
                if (token.Distance == 0)
                {
                    continue;
                }
                bits += Detail::LengthExtraBits[Detail::LengthCodeIndex(token.Length)];
                bits += Detail::DistanceExtraBits[Detail::DistanceCodeIndex(token.Distance)];
            }
            return bits;
        }

        /// <summary>把输入切成令牌块并逐块编码。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数，保证不超过 2 GiB（超过时调用方已退回 stored）。</param>
        /// <param name="level">压缩等级，决定链深、是否惰性匹配、是否允许动态表。</param>
        /// <param name="out">输出容器。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 分块策略：令牌数达到 <c>MaxBlockTokens</c> 或覆盖的原始字节达到 65535
        /// （stored 块的上限）就收一个块。两个条件同时存在的原因是：
        /// * 只用令牌数切，长匹配会让块的原始字节数远超 65535，stored 兜底失效；
        /// * 只用字节数切，短字面量会让令牌数组提前膨胀，频率统计也更慢收敛。
        /// 快速档（<c>DeflateLevel::Fast</c>）只产出固定码表块：动态表要为每块建三次
        /// 树、再算一次码长表，在"要求吞吐"的场景里这笔开销换不回体积收益。
        /// </remarks>
        static bool CompressBlockSequence(BitWriter& writer, const UInt8* input, SizeType size,
                                          SizeType startOffset, DeflateLevel level, bool finalBlock,
                                          String& error)
        {
            if (size == startOffset)
            {
                if (!finalBlock)
                {
                    return true;   // 空段且不是最后一段：不产出任何块
                }
                // 空输入也要产出合法流：一个 BFINAL 的固定块，只含块结束符。
                UInt8 fixedLengths[Detail::LiteralSymbolCount] = {};
                Detail::FillFixedLiteralLengths(fixedLengths);
                HuffmanCode literal;
                if (!HuffmanCode::Build(fixedLengths, Detail::LiteralSymbolCount, literal, error))
                {
                    return false;
                }
                writer.WriteBits(1u, 1);
                writer.WriteBits(1u, 2);
                EmitSymbol(writer, literal, 256u);
                return true;
            }

            const bool allowDynamic = (level != DeflateLevel::Fast);
            const bool lazy = (level == DeflateLevel::Best);
            MatchFinder finder(input, size, Detail::ChainLimit(level));
            Collections::List<Token> tokens;
            SizeType blockStart = startOffset;
            SizeType position = startOffset;
            bool finished = false;

            while (position < size && !finished)
            {
                SizeType bestLength = 0;
                SizeType bestDistance = 0;
                finder.Find(position, bestLength, bestDistance);

                bool useLiteral = (bestLength < Detail::MinMatchLength);
                if (!useLiteral && lazy && position + 1 < size)
                {
                    // 惰性匹配：下一个位置能吃到更长的匹配时，宁可在这里多写一个
                    // 字面量。只对"最佳"档开启，因为它让匹配搜索的调用次数接近翻倍。
                    SizeType nextLength = 0;
                    SizeType nextDistance = 0;
                    finder.Find(position + 1, nextLength, nextDistance);
                    if (nextLength > bestLength)
                    {
                        useLiteral = true;
                    }
                }

                if (useLiteral)
                {
                    Token token;
                    token.Length = input[position];
                    token.Distance = 0;
                    tokens.Add(token);
                    ++position;
                }
                else
                {
                    Token token;
                    token.Length = static_cast<UInt16>(bestLength);
                    token.Distance = static_cast<UInt16>(bestDistance);
                    tokens.Add(token);
                    position += bestLength;
                }

                const bool spanFull = (position - blockStart) >= Detail::MaxStoredBlock;
                if (tokens.Count() >= Detail::MaxBlockTokens || spanFull || position >= size)
                {
                    const bool last = finalBlock && (position >= size);
                    if (!EmitBlock(writer, input, blockStart, position, tokens, last, allowDynamic))
                    {
                        return false;
                    }
                    tokens.Clear();
                    blockStart = position;
                    finished = last;
                }
            }
            return true;
        }

        /// <summary>按"窗口前缀 + 一段数据"写块，可选择是否终结整条流。</summary>
        /// <param name="writer">位流写入器；可以是承接上一段遗留位的写入器。</param>
        /// <param name="prefix">窗口前缀（字典），可空。</param>
        /// <param name="prefixSize">前缀字节数，超过 32768 时只保留尾部。</param>
        /// <param name="data">本段数据。</param>
        /// <param name="size">本段字节数。</param>
        /// <param name="level">压缩等级。</param>
        /// <param name="finalBlock">本段最后一块是否写 BFINAL。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 不负责字节对齐：调用方写完最后一段后自行调用 <c>BitWriter::AlignToByte</c>。
        /// 分开的原因是流式压缩需要在段与段之间**保留**不足一字节的位，而对齐会把它们
        /// 变成填充位，让下一段的块头错位。
        /// </remarks>
        static bool CompressBlocksInto(BitWriter& writer, const UInt8* prefix, SizeType prefixSize,
                                       const UInt8* data, SizeType size, DeflateLevel level,
                                       bool finalBlock, String& error)
        {
            error = String();
            if (data == nullptr && size != 0)
            {
                error = String("Deflate::Compress: input is null but size is not zero");
                return false;
            }
            if (prefix == nullptr)
            {
                prefixSize = 0;
            }
            if (prefixSize > Detail::WindowSize)
            {
                prefix += prefixSize - Detail::WindowSize;
                prefixSize = Detail::WindowSize;
            }

            const bool storesOnly = (level == DeflateLevel::Store) || (size > 0x7FFFFFFFull);
            if (storesOnly)
            {
                return CompressStored(writer, data, size, finalBlock);
            }

            if (prefixSize == 0)
            {
                return CompressBlockSequence(writer, data, size, 0, level, finalBlock, error);
            }

            // 拼接"前缀 + 本段"后一次性匹配：这样第一段就能吃到前缀里的重复，
            // 实现上也不必让匹配器跨两个缓冲区做特判。
            Collections::List<UInt8> combined;
            combined.Reserve(prefixSize + size);
            combined.PushRange(prefix, prefixSize);
            if (size != 0)
            {
                combined.PushRange(data, size);
            }
            return CompressBlockSequence(writer, combined.Data(), combined.Count(), prefixSize,
                                         level, finalBlock, error);
        }

        /// <summary>把一个令牌块写成 stored / 固定 / 动态里最省的那种形式。</summary>
        /// <param name="writer">位流写入器。</param>
        /// <param name="input">输入数据。</param>
        /// <param name="blockStart">本块覆盖的起始字节偏移。</param>
        /// <param name="blockEnd">本块覆盖的结束字节偏移（不含）。</param>
        /// <param name="tokens">本块的令牌。</param>
        /// <param name="last">是否为最后一个块（决定 BFINAL）。</param>
        /// <param name="allowDynamic">是否允许产出动态 Huffman 块。</param>
        /// <returns>写出成功返回 true。</returns>
        /// <remarks>
        /// 代价比较是"精确位数"而不是启发式：三种形式都算到位的量级，再取最小。
        /// 这在小块上很关键——动态表头往往要 60~100 位，一个 40 字节的小块用它
        /// 反而比固定表更差，而真实数据里这种"最后剩一点尾巴"的块非常常见。
        /// stored 只在跨度不超过 65535 字节时参与比较：LEN 是 16 位字段，超了就得
        /// 拆成多个块，那会改变 BFINAL 的归属，代价大于收益。
        /// </remarks>
        static bool EmitBlock(BitWriter& writer, const UInt8* input, SizeType blockStart,
                              SizeType blockEnd, const Collections::List<Token>& tokens, bool last,
                              bool allowDynamic)
        {
            UInt32 literalFreq[Detail::LiteralSymbolCount] = {};
            UInt32 distanceFreq[Detail::DistanceSymbolCount] = {};
            UInt64 matchCount = 0;
            for (SizeType index = 0; index < tokens.Count(); ++index)
            {
                const Token& token = tokens[index];
                if (token.Distance == 0)
                {
                    ++literalFreq[token.Length];
                    continue;
                }
                ++literalFreq[257u + Detail::LengthCodeIndex(token.Length)];
                ++distanceFreq[Detail::DistanceCodeIndex(token.Distance)];
                ++matchCount;
            }
            ++literalFreq[256];   // 块结束符

            const UInt64 extraBits = TokenExtraBits(tokens);

            UInt8 fixedLengths[Detail::LiteralSymbolCount] = {};
            Detail::FillFixedLiteralLengths(fixedLengths);
            UInt64 fixedCost = 3ull + extraBits + 5ull * matchCount;
            for (UInt32 symbol = 0; symbol < Detail::LiteralSymbolCount; ++symbol)
            {
                fixedCost += static_cast<UInt64>(literalFreq[symbol]) * fixedLengths[symbol];
            }

            DynamicTables dynamic;
            UInt64 dynamicCost = ~0ull;
            if (allowDynamic && BuildDynamicTables(literalFreq, distanceFreq, matchCount != 0, dynamic))
            {
                dynamicCost = dynamic.headerBits + extraBits;
                dynamicCost += HuffmanBuilder::BitCost(dynamic.literalLengths, literalFreq, 286);
                if (matchCount != 0)
                {
                    dynamicCost += HuffmanBuilder::BitCost(dynamic.distanceLengths, distanceFreq, 30);
                }
            }

            const SizeType span = blockEnd - blockStart;
            const bool storedAllowed = (span <= static_cast<SizeType>(Detail::MaxStoredBlock));
            UInt64 storedCost = ~0ull;
            if (storedAllowed)
            {
                const UInt64 nextBit = writer.BitPosition() + 3ull;
                const UInt64 padding = (8ull - (nextBit & 7ull)) & 7ull;
                storedCost = 3ull + padding + 32ull + static_cast<UInt64>(span) * 8ull;
            }

            if (storedAllowed && storedCost <= fixedCost && storedCost <= dynamicCost)
            {
                writer.WriteBits(last ? 1u : 0u, 1);
                writer.WriteBits(0u, 2);   // BTYPE = 00
                writer.AlignToByte();
                const UInt16 length = static_cast<UInt16>(span);
                const UInt16 complement = static_cast<UInt16>(length ^ 0xFFFFu);
                writer.WriteBits(length & 0xFFu, 8);
                writer.WriteBits((length >> 8) & 0xFFu, 8);
                writer.WriteBits(complement & 0xFFu, 8);
                writer.WriteBits((complement >> 8) & 0xFFu, 8);
                if (span > 0)
                {
                    writer.WriteAlignedBytes(input + blockStart, span);
                }
                return true;
            }

            if (dynamic.valid && dynamicCost < fixedCost)
            {
                writer.WriteBits(last ? 1u : 0u, 1);
                writer.WriteBits(2u, 2);   // BTYPE = 10
                writer.WriteBits(dynamic.hlit - 257u, 5);
                writer.WriteBits(dynamic.hdist - 1u, 5);
                writer.WriteBits(dynamic.hclen - 4u, 4);
                for (UInt32 index = 0; index < dynamic.hclen; ++index)
                {
                    writer.WriteBits(dynamic.codeLengthLengths[Detail::CodeLengthOrder[index]], 3);
                }
                for (SizeType index = 0; index < dynamic.runs.Count(); ++index)
                {
                    const CodeLengthRun& run = dynamic.runs[index];
                    EmitSymbol(writer, dynamic.codeLength, run.Symbol);
                    if (run.ExtraBits != 0)
                    {
                        writer.WriteBits(run.ExtraValue, run.ExtraBits);
                    }
                }
                EmitTokens(writer, tokens, dynamic.literal, dynamic.distance);
                return true;
            }

            UInt8 distanceLengths[Detail::DistanceSymbolCount] = {};
            for (UInt32 symbol = 0; symbol < Detail::DistanceSymbolCount; ++symbol)
            {
                // 固定距离码是 32 个 5 位码（30、31 保留不用）。补齐到 32 个让
                // Kraft 和为 1，构造才能通过；解码端会拒绝 30、31。
                distanceLengths[symbol] = 5;
            }
            HuffmanCode literal;
            HuffmanCode distance;
            String buildError;
            if (!HuffmanCode::Build(fixedLengths, Detail::LiteralSymbolCount, literal, buildError) ||
                !HuffmanCode::Build(distanceLengths, Detail::DistanceSymbolCount, distance, buildError))
            {
                return false;
            }
            writer.WriteBits(last ? 1u : 0u, 1);
            writer.WriteBits(1u, 2);   // BTYPE = 01
            EmitTokens(writer, tokens, literal, distance);
            return true;
        }

        // --------------------------------------------------------------------

        // --------------------------------------------------------------------
        //  解压端
        // --------------------------------------------------------------------

        /// <summary>按块循环解压，直到遇到 BFINAL。</summary>
        /// <param name="reader">位流读取器。</param>
        /// <param name="sink">输出出口。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>全部块成功解出返回 true。</returns>
        /// <remarks>
        /// 每次循环至少消费 3 位块头，因此恶意输入不可能造成死循环：位流耗尽时
        /// 下一轮读块头就会失败返回。
        /// </remarks>
        static bool InflateStream(BitReader& reader, InflateSink& sink, String& error)
        {
            bool last = false;
            while (!last)
            {
                UInt32 lastFlag = 0;
                UInt32 blockType = 0;
                if (!reader.ReadBits(1, lastFlag) || !reader.ReadBits(2, blockType))
                {
                    error = String("Deflate: truncated stream before block header");
                    return false;
                }
                last = (lastFlag != 0);
                switch (blockType)
                {
                case 0:
                    if (!InflateStored(reader, sink, error))
                    {
                        return false;
                    }
                    break;
                case 1:
                    if (!InflateFixed(reader, sink, error))
                    {
                        return false;
                    }
                    break;
                case 2:
                    if (!InflateDynamic(reader, sink, error))
                    {
                        return false;
                    }
                    break;
                default:
                    error = String("Deflate: reserved block type 3");
                    return false;
                }
            }
            return true;
        }

        /// <summary>解一个 stored 块（BTYPE=00）。</summary>
        /// <param name="reader">位流读取器。</param>
        /// <param name="sink">输出出口。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// LEN 与 NLEN 必须互为反码，这是 RFC 规定的完整性检查；不做这一步的话，
        /// 一个损坏的长度字段会把后续字节流整体错位，错误会推迟到很远才暴露。
        /// </remarks>
        static bool InflateStored(BitReader& reader, InflateSink& sink, String& error)
        {
            reader.AlignToByte();
            UInt8 header[4] = {};
            if (!reader.ReadAlignedBytes(header, 4))
            {
                error = String("Deflate: truncated stored block header");
                return false;
            }
            const UInt32 length = static_cast<UInt32>(header[0]) |
                                  (static_cast<UInt32>(header[1]) << 8);
            const UInt32 complement = static_cast<UInt32>(header[2]) |
                                      (static_cast<UInt32>(header[3]) << 8);
            if ((length ^ 0xFFFFu) != complement)
            {
                error = String("Deflate: stored block LEN/NLEN mismatch");
                return false;
            }

            UInt8 chunk[1024];
            UInt32 remaining = length;
            while (remaining > 0)
            {
                const SizeType step = (remaining < sizeof(chunk))
                    ? static_cast<SizeType>(remaining)
                    : sizeof(chunk);
                if (!reader.ReadAlignedBytes(chunk, step))
                {
                    error = String("Deflate: truncated stored block payload");
                    return false;
                }
                if (!sink.AppendBytes(chunk, step, error))
                {
                    return false;
                }
                remaining -= static_cast<UInt32>(step);
            }
            return true;
        }

        /// <summary>解一个 fixed Huffman 块（BTYPE=01）。</summary>
        /// <param name="reader">位流读取器。</param>
        /// <param name="sink">输出出口。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 码表每次重建（288 + 32 个符号的循环），比起在函数内放 static 缓存更简单，
        /// 也避免多线程首次初始化时的额外同步开销——这点构造代价相对数据量可以忽略。
        /// </remarks>
        static bool InflateFixed(BitReader& reader, InflateSink& sink, String& error)
        {
            UInt8 literalLengths[Detail::LiteralSymbolCount] = {};
            UInt8 distanceLengths[Detail::DistanceSymbolCount] = {};
            Detail::FillFixedLiteralLengths(literalLengths);
            for (UInt32 symbol = 0; symbol < Detail::DistanceSymbolCount; ++symbol)
            {
                distanceLengths[symbol] = 5;
            }

            HuffmanCode literals;
            HuffmanCode distances;
            if (!HuffmanCode::Build(literalLengths, Detail::LiteralSymbolCount, literals, error))
            {
                return false;
            }
            if (!HuffmanCode::Build(distanceLengths, Detail::DistanceSymbolCount, distances, error))
            {
                return false;
            }
            return InflateHuffmanData(reader, sink, literals, true, distances, error);
        }

        /// <summary>解一个 dynamic Huffman 块（BTYPE=10）。</summary>
        /// <param name="reader">位流读取器。</param>
        /// <param name="sink">输出出口。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 头部分三步：读 HLIT/HDIST/HCLEN、按 <c>CodeLengthOrder</c> 读码长码的码长、
        /// 再用码长码解出字面量与距离两张表的码长（含 16/17/18 三种游程）。
        /// 所有长度都在写入前做上限检查：游程展开超过 HLIT+HDIST 立即失败，避免用
        /// 一个 128 的游程把 320 字节的栈数组写穿。
        /// </remarks>
        static bool InflateDynamic(BitReader& reader, InflateSink& sink, String& error)
        {
            UInt32 literalBits = 0;
            UInt32 distanceBits = 0;
            UInt32 codeLengthBits = 0;
            if (!reader.ReadBits(5, literalBits) || !reader.ReadBits(5, distanceBits) ||
                !reader.ReadBits(4, codeLengthBits))
            {
                error = String("Deflate: truncated dynamic block header");
                return false;
            }

            const UInt32 literalCount = 257u + literalBits;     // 257 ~ 288
            const UInt32 distanceCount = 1u + distanceBits;     // 1 ~ 32
            const UInt32 codeLengthCount = 4u + codeLengthBits; // 4 ~ 19

            UInt8 codeLengthLengths[19] = {};
            for (UInt32 index = 0; index < codeLengthCount; ++index)
            {
                UInt32 value = 0;
                if (!reader.ReadBits(3, value))
                {
                    error = String("Deflate: truncated code length table");
                    return false;
                }
                codeLengthLengths[Detail::CodeLengthOrder[index]] = static_cast<UInt8>(value);
            }

            HuffmanCode codeLengthTree;
            if (!HuffmanCode::Build(codeLengthLengths, 19, codeLengthTree, error))
            {
                error = String("Deflate: invalid code-length Huffman table: ") + error;
                return false;
            }

            const UInt32 total = literalCount + distanceCount;
            UInt8 lengths[Detail::LiteralSymbolCount + Detail::DistanceSymbolCount] = {};
            UInt32 index = 0;
            while (index < total)
            {
                UInt32 symbol = 0;
                if (!codeLengthTree.Decode(reader, symbol))
                {
                    error = String("Deflate: invalid code length symbol or truncated stream");
                    return false;
                }
                if (symbol < 16u)
                {
                    lengths[index] = static_cast<UInt8>(symbol);
                    ++index;
                    continue;
                }

                UInt32 extra = 0;
                UInt32 repeat = 0;
                UInt8 value = 0;
                if (symbol == 16u)
                {
                    if (index == 0)
                    {
                        error = String("Deflate: repeat code 16 appears before any code length");
                        return false;
                    }
                    if (!reader.ReadBits(2, extra))
                    {
                        error = String("Deflate: truncated repeat length bits");
                        return false;
                    }
                    repeat = 3u + extra;
                    value = lengths[index - 1];
                }
                else if (symbol == 17u)
                {
                    if (!reader.ReadBits(3, extra))
                    {
                        error = String("Deflate: truncated repeat length bits");
                        return false;
                    }
                    repeat = 3u + extra;
                }
                else if (symbol == 18u)
                {
                    if (!reader.ReadBits(7, extra))
                    {
                        error = String("Deflate: truncated repeat length bits");
                        return false;
                    }
                    repeat = 11u + extra;
                }
                else
                {
                    error = String("Deflate: code length symbol above 18");
                    return false;
                }

                if (index + repeat > total)
                {
                    error = String("Deflate: code length repeat overruns the table");
                    return false;
                }
                for (UInt32 step = 0; step < repeat; ++step)
                {
                    lengths[index] = value;
                    ++index;
                }
            }

            HuffmanCode literals;
            if (!HuffmanCode::Build(lengths, literalCount, literals, error))
            {
                error = String("Deflate: invalid literal/length table: ") + error;
                return false;
            }

            // 没有块结束符 256 的表一定解不出完整块，提前报错比解到一半失败更清晰。
            UInt32 probeBits = 0;
            UInt32 probeCount = 0;
            if (!literals.Encode(256u, probeBits, probeCount))
            {
                error = String("Deflate: literal table lacks the end-of-block symbol 256");
                return false;
            }

            bool hasDistances = false;
            for (UInt32 offset = 0; offset < distanceCount; ++offset)
            {
                if (lengths[literalCount + offset] != 0)
                {
                    hasDistances = true;
                    break;
                }
            }

            // 全零距离表是合法存在的（该块只有字面量）。此时不建表，遇到长度码再报错。
            HuffmanCode distances;
            if (hasDistances &&
                !HuffmanCode::Build(lengths + literalCount, distanceCount, distances, error))
            {
                error = String("Deflate: invalid distance table: ") + error;
                return false;
            }

            return InflateHuffmanData(reader, sink, literals, hasDistances, distances, error);
        }

        /// <summary>用已建好的码表解出块内数据，直到读到 256。</summary>
        /// <param name="reader">位流读取器。</param>
        /// <param name="sink">输出出口。</param>
        /// <param name="literals">字面量/长度码表。</param>
        /// <param name="hasDistances">距离码表是否存在（全零表时为 false）。</param>
        /// <param name="distances">距离码表；<paramref name="hasDistances"/> 为 false 时不使用。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>读到块结束符返回 true。</returns>
        /// <remarks>
        /// 三处边界检查缺一不可：长度符号不能是保留的 286/287、距离符号不能是保留的
        /// 30/31、回溯距离不能超过已解出的字节数。漏掉最后一条会让 Copy 读到未初始化
        /// 内存，是解压器最典型的越界来源。
        /// </remarks>
        static bool InflateHuffmanData(BitReader& reader, InflateSink& sink,
                                       const HuffmanCode& literals, bool hasDistances,
                                       const HuffmanCode& distances, String& error)
        {
            while (true)
            {
                UInt32 symbol = 0;
                if (!literals.Decode(reader, symbol))
                {
                    error = String("Deflate: invalid literal/length code or truncated stream");
                    return false;
                }
                if (symbol < 256u)
                {
                    if (!sink.Put(static_cast<UInt8>(symbol), error))
                    {
                        return false;
                    }
                    continue;
                }
                if (symbol == 256u)
                {
                    return true;
                }
                if (symbol > 285u)
                {
                    error = String("Deflate: reserved length symbol 286/287");
                    return false;
                }

                const UInt32 lengthIndex = symbol - 257u;
                UInt32 length = Detail::LengthBase[lengthIndex];
                const UInt32 lengthExtra = Detail::LengthExtraBits[lengthIndex];
                if (lengthExtra != 0)
                {
                    UInt32 extra = 0;
                    if (!reader.ReadBits(lengthExtra, extra))
                    {
                        error = String("Deflate: truncated length extra bits");
                        return false;
                    }
                    length += extra;
                }

                if (!hasDistances)
                {
                    error = String("Deflate: block uses a match but defines no distance code");
                    return false;
                }

                UInt32 distanceSymbol = 0;
                if (!distances.Decode(reader, distanceSymbol))
                {
                    error = String("Deflate: invalid distance code or truncated stream");
                    return false;
                }
                if (distanceSymbol >= 30u)
                {
                    error = String("Deflate: reserved distance symbol 30/31");
                    return false;
                }

                UInt32 distance = Detail::DistanceBase[distanceSymbol];
                const UInt32 distanceExtra = Detail::DistanceExtraBits[distanceSymbol];
                if (distanceExtra != 0)
                {
                    UInt32 extra = 0;
                    if (!reader.ReadBits(distanceExtra, extra))
                    {
                        error = String("Deflate: truncated distance extra bits");
                        return false;
                    }
                    distance += extra;
                }

                if (!sink.Copy(distance, length, error))
                {
                    return false;
                }
            }
        }
    };

    // ========================================================================
    //  Zlib
    // ========================================================================
    /// <summary>RFC 1950 zlib 容器：2 字节头 + DEFLATE 数据 + 大端 Adler-32。</summary>
    /// <remarks>
    /// 与 <c>Deflate</c> 的差别只在包装：头部携带压缩等级提示与窗口大小，尾部带
    /// 完整性校验。解压时**必须**校验 Adler-32，否则截断/篡改的数据会被当成成功。
    /// </remarks>
    class Zlib final
    {
    public:
        /// <summary>压缩为 zlib 流。</summary>
        /// <param name="input">输入数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写为完整 zlib 流。</param>
        /// <param name="level">压缩等级，决定 <c>FLEVEL</c> 提示位与 DEFLATE 块类型。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// 头部第二字节按 RFC 1950 §2.2 选择：Store/Fast 用 0x01（FLEVEL=0，最快）、
        /// Default 用 0x9C（FLEVEL=2）、Best 用 0xDA（FLEVEL=3）。三者都满足
        /// (0x78*256 + FLG) % 31 == 0 的 FCHECK 约定，因此任意解压器都能直接接受。
        /// FLEVEL 只是给解压端的性能提示，不参与解码决策。
        /// </remarks>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             DeflateLevel level, String& error)
        {
            error = String();
            out.Clear();
            out.Reserve(size);

            out.PushBack(0x78);
            out.PushBack(ZlibFlags(level, false));
            if (!Deflate::CompressAppend(input, size, out, level, error))
            {
                out.Clear();
                return false;
            }

            const UInt32 checksum = Checksums::Adler32(input, size, 1u);
            out.PushBack(static_cast<UInt8>((checksum >> 24) & 0xFFu));
            out.PushBack(static_cast<UInt8>((checksum >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((checksum >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>(checksum & 0xFFu));
            return true;
        }

        /// <summary>省略压缩等级的版本，等价于传 <c>DeflateLevel::Default</c>。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="out">输出容器；成功时为完整 zlib 流。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// 同 <c>Deflate::Compress</c>：error 位于 level 之后，无法用默认实参表达，
        /// 因此提供 4 参重载。默认档位是 Default，头部相应写 0x789C。
        /// </remarks>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             String& error)
        {
            return Compress(input, size, out, DeflateLevel::Default, error);
        }

        /// <summary>用预设字典压缩为带 FDICT 的 zlib 流。</summary>
        /// <param name="dictionary">字典字节；nullptr 表示无字典（退化为普通压缩）。</param>
        /// <param name="dictionarySize">字典字节数，只有最后 32768 字节参与匹配。</param>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写为完整 zlib 流。</param>
        /// <param name="level">压缩等级。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// FDICT 置位后头部多出 4 字节 DICTID（字典的 Adler-32，大端），解压端必须
        /// 提供同一份字典才能解。DICTID 的作用不是安全校验，而是把"字典选错了"
        /// 这种必然导致数据错乱的情况提前暴露成明确的错误——否则解出来的是长度
        /// 正确、内容全错的字节，排查成本极高。
        /// </remarks>
        static bool CompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize,
                                           const UInt8* input, SizeType size,
                                           Collections::List<UInt8>& out, DeflateLevel level,
                                           String& error)
        {
            error = String();
            out.Clear();
            out.Reserve(size);
            if (dictionary == nullptr)
            {
                dictionarySize = 0;
            }
            if (dictionarySize == 0)
            {
                return Compress(input, size, out, level, error);
            }

            out.PushBack(0x78);
            out.PushBack(ZlibFlags(level, true));
            const UInt32 dictionaryId = Checksums::Adler32(dictionary, dictionarySize, 1u);
            out.PushBack(static_cast<UInt8>((dictionaryId >> 24) & 0xFFu));
            out.PushBack(static_cast<UInt8>((dictionaryId >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((dictionaryId >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>(dictionaryId & 0xFFu));

            BitWriter writer(out);
            writer.AlignToByte();   // 头部是整字节写的，确保位缓冲为空
            if (!Deflate::CompressBlocksInto(writer, dictionary, dictionarySize, input, size,
                                             level, true, error))
            {
                out.Clear();
                return false;
            }
            writer.AlignToByte();
            const UInt32 checksum = Checksums::Adler32(input, size, 1u);
            out.PushBack(static_cast<UInt8>((checksum >> 24) & 0xFFu));
            out.PushBack(static_cast<UInt8>((checksum >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((checksum >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>(checksum & 0xFFu));
            return true;
        }

        /// <summary>用预设字典解压 zlib 流（支持 FDICT，也接受未置位 FDICT 的普通流）。</summary>
        /// <param name="dictionary">字典字节；流里声明了 FDICT 时必须提供。</param>
        /// <param name="dictionarySize">字典字节数。</param>
        /// <param name="input">zlib 流起点。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数，0 表示不限。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解压并校验通过时返回 true。</returns>
        /// <remarks>
        /// 流未声明 FDICT 时忽略字典、等价于普通 <c>Decompress</c>：同一个服务端可能
        /// 对"短消息用字典、长消息不用"两种请求都返回 <c>Content-Encoding: deflate</c>，
        /// 客户端不该为此准备两条解压路径。
        /// 声明了 FDICT 却没有提供字典、或 DICTID 不匹配，都返回明确错误而不是尝试
        /// 硬解——后者只会产出错乱数据。
        /// </remarks>
        static bool DecompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize,
                                             const UInt8* input, SizeType size,
                                             Collections::List<UInt8>& out, SizeType maxOutputBytes,
                                             String& error)
        {
            error = String();
            out.Clear();
            if (input == nullptr && size != 0)
            {
                error = String("Zlib::Decompress: input is null but size is not zero");
                return false;
            }
            if (size < 2)
            {
                error = String("Zlib::ValidateHeader: header needs at least 2 bytes");
                return false;
            }
            if (!ValidateHeaderCore(input, size, true, error))
            {
                return false;
            }

            const bool presetDictionary = (input[1] & 0x20u) != 0u;
            if (!presetDictionary)
            {
                return Decompress(input, size, out, maxOutputBytes, error);
            }
            if (dictionary == nullptr || dictionarySize == 0)
            {
                error = String("Zlib::Decompress: stream requires a preset dictionary");
                return false;
            }
            if (size < 10)
            {
                error = String("Zlib::Decompress: stream is too short for FDICT plus Adler-32");
                return false;
            }

            const UInt32 expectedId = (static_cast<UInt32>(input[2]) << 24) |
                                      (static_cast<UInt32>(input[3]) << 16) |
                                      (static_cast<UInt32>(input[4]) << 8) |
                                      static_cast<UInt32>(input[5]);
            const UInt32 actualId = Checksums::Adler32(dictionary, dictionarySize, 1u);
            if (expectedId != actualId)
            {
                error = String("Zlib::Decompress: DICTID mismatch (wrong preset dictionary)");
                return false;
            }

            if (!Deflate::DecompressWithDictionary(dictionary, dictionarySize, input + 6, size - 10,
                                                   out, maxOutputBytes, error))
            {
                out.Clear();
                return false;
            }

            const UInt32 actual = Checksums::Adler32(out.Data(), out.Count(), 1u);
            const UInt32 expected = (static_cast<UInt32>(input[size - 4]) << 24) |
                                    (static_cast<UInt32>(input[size - 3]) << 16) |
                                    (static_cast<UInt32>(input[size - 2]) << 8) |
                                    static_cast<UInt32>(input[size - 1]);
            if (actual != expected)
            {
                error = String("Zlib::Decompress: Adler-32 mismatch (data corrupted or truncated)");
                out.Clear();
                return false;
            }
            return true;
        }

        /// <summary>解压 zlib 流并校验 Adler-32。</summary>
        /// <param name="input">zlib 流起点。</param>
        /// <param name="size">字节数，至少 6（2 字节头 + 4 字节校验）。</param>
        /// <param name="out">输出容器；成功时被覆写为解压结果。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数，0 表示不限。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>头部合法、DEFLATE 数据可解且校验一致时返回 true。</returns>
        /// <remarks>
        /// 校验失败时 <paramref name="out"/> 被清空：内容虽然"解出来了"，但已被证明
        /// 不可信，交付给调用方只会让问题延后到更难排查的地方。
        /// 尾部 4 字节不参与 DEFLATE 解码（BitReader 只覆盖 [2, size-4)），因此末尾
        /// 有额外附加数据时会被忽略，这与 zlib 的宽容行为一致。
        /// </remarks>
        static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                               SizeType maxOutputBytes, String& error)
        {
            error = String();
            out.Clear();
            if (!ValidateHeader(input, size, error))
            {
                return false;
            }
            if (size < 6)
            {
                error = String("Zlib::Decompress: stream is shorter than header plus Adler-32");
                return false;
            }

            const SizeType payloadSize = size - 6;
            if (!Deflate::Decompress(input + 2, payloadSize, out, maxOutputBytes, error))
            {
                out.Clear();
                return false;
            }

            const UInt32 actual = Checksums::Adler32(out.Data(), out.Count(), 1u);
            const UInt32 expected = (static_cast<UInt32>(input[size - 4]) << 24) |
                                    (static_cast<UInt32>(input[size - 3]) << 16) |
                                    (static_cast<UInt32>(input[size - 2]) << 8) |
                                    static_cast<UInt32>(input[size - 1]);
            if (actual != expected)
            {
                error = String("Zlib::Decompress: Adler-32 mismatch (data corrupted or truncated)");
                out.Clear();
                return false;
            }
            return true;
        }

        /// <summary>只校验 2 字节 zlib 头，用于在完整解压前快速判别与诊断。</summary>
        /// <param name="data">流起点。</param>
        /// <param name="size">字节数。</param>
        /// <param name="error">不合法时的具体原因；合法时被清空。</param>
        /// <returns>头部可被本实现解压时返回 true。</returns>
        /// <remarks>
        /// 依次检查：CM 必须是 8（DEFLATE）、CINFO 不得大于 7（窗口不超过 32 KiB）、
        /// (CMF*256 + FLG) 必须被 31 整除（FCHECK）、FDICT 必须为 0（本实现不支持
        /// 预置字典，若置位则数据无法在缺少字典时解出，必须明确报错而不是解出垃圾）。
        /// </remarks>
        [[nodiscard]] static bool ValidateHeader(const UInt8* data, SizeType size, String& error)
        {
            return ValidateHeaderCore(data, size, false, error);
        }

    private:
        /// <summary>头部校验的共用实现，可选择是否放行 FDICT。</summary>
        /// <param name="data">流起点。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="allowDictionary">是否允许 FDICT 置位。</param>
        /// <param name="error">失败原因；合法时被清空。</param>
        /// <returns>头部可被本实现接受时返回 true。</returns>
        /// <remarks>
        /// 是否放行 FDICT 必须由调用方决定，而不是在头部校验里一刀切：只有真正准备
        /// 了字典的路径（<c>DecompressWithDictionary</c>）才能接受置位的流，否则
        /// "看不懂 FDICT 却继续解码"会解出垃圾。
        /// </remarks>
        [[nodiscard]] static bool ValidateHeaderCore(const UInt8* data, SizeType size,
                                                      bool allowDictionary, String& error)
        {
            error = String();
            if (data == nullptr)
            {
                error = String("Zlib::ValidateHeader: data is null");
                return false;
            }
            if (size < 2)
            {
                error = String("Zlib::ValidateHeader: header needs at least 2 bytes");
                return false;
            }

            const UInt32 cmf = data[0];
            const UInt32 flg = data[1];
            if ((cmf & 0x0Fu) != 8u)
            {
                error = String("Zlib::ValidateHeader: compression method is not DEFLATE (CM != 8)");
                return false;
            }
            if ((cmf >> 4) > 7u)
            {
                error = String("Zlib::ValidateHeader: window size code CINFO is above 7");
                return false;
            }
            if (((cmf << 8) | flg) % 31u != 0u)
            {
                error = String("Zlib::ValidateHeader: FCHECK does not make the header divisible by 31");
                return false;
            }
            if ((flg & 0x20u) != 0u && !allowDictionary)
            {
                error = String("Zlib::ValidateHeader: preset dictionary (FDICT) is not supported");
                return false;
            }
            return true;
        }

        /// <summary>生成 zlib 头第二字节（含 FLEVEL 提示与 FCHECK）。</summary>
        /// <param name="level">压缩等级，决定 FLEVEL 两位。</param>
        /// <param name="presetDictionary">是否置 FDICT 位。</param>
        /// <returns>满足 <c>(0x78 * 256 + FLG) % 31 == 0</c> 的 FLG 字节。</returns>
        /// <remarks>
        /// FCHECK 不是固定值：改动 FLEVEL 或 FDICT 都会打破整除关系，必须重算。
        /// 这里用"逐个加一到能整除"的写法而不是抄一张常数表——常数表在增加新档位
        /// 时会漏项，而这一步只在每次压缩时算一次，代价可以忽略。
        /// </remarks>
        [[nodiscard]] static UInt8 ZlibFlags(DeflateLevel level, bool presetDictionary) noexcept
        {
            UInt32 flags = 0;
            switch (level)
            {
            case DeflateLevel::Default: flags = 0x80u; break;   // FLEVEL = 2
            case DeflateLevel::Best: flags = 0xC0u; break;      // FLEVEL = 3
            default: flags = 0x00u; break;                      // FLEVEL = 0
            }
            if (presetDictionary)
            {
                flags |= 0x20u;
            }
            while (((0x78u << 8) + flags) % 31u != 0u)
            {
                ++flags;
            }
            return static_cast<UInt8>(flags & 0xFFu);
        }
    };

    // ========================================================================
    //  CompressionUtil
    // ========================================================================
    /// <summary>面向字符串与体积判断的便捷包装。</summary>
    /// <remarks>
    /// 这里的字符串按字节处理，不做编码转换：<c>String</c> 内部是 char 序列，
    /// 文本压缩的语义就是"把这些字节压小"，与它是不是 UTF-8 无关。
    /// </remarks>
    class CompressionUtil final
    {
    public:
        /// <summary>禁用实例化：全部是静态函数。</summary>
        CompressionUtil() = delete;

        /// <summary>把字符串按字节压缩为 zlib 流。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="out">输出容器；成功时为完整 zlib 流。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        [[nodiscard]] static bool CompressString(const String& text, Collections::List<UInt8>& out,
                                                 String& error)
        {
            const UInt8* data = reinterpret_cast<const UInt8*>(text.Data());
            return Zlib::Compress(data, text.Length(), out, DeflateLevel::Default, error);
        }

        /// <summary>把 zlib 流解压回字符串。</summary>
        /// <param name="data">zlib 流起点。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出字符串；成功时被覆写。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解压并校验通过时返回 true。</returns>
        /// <remarks>
        /// 不检查解压结果是否为合法 UTF-8：二进制数据也能原样还原，是否当作文本是
        /// 调用方的判断。空结果显式构造空串，避免 <c>List::Data()</c> 在空列表上
        /// 返回 nullptr 时把空指针交给 String 构造。
        /// </remarks>
        [[nodiscard]] static bool DecompressString(const UInt8* data, SizeType size, String& out,
                                                   String& error)
        {
            Collections::List<UInt8> buffer;
            if (!Zlib::Decompress(data, size, buffer, 0, error))
            {
                return false;
            }
            if (buffer.Count() == 0)
            {
                out = String();
                return true;
            }
            out = String(reinterpret_cast<const char*>(buffer.Data()), buffer.Count());
            return true;
        }

        /// <summary>压缩比：压缩后体积除以原始体积。</summary>
        /// <param name="originalSize">原始字节数。</param>
        /// <param name="compressedSize">压缩后字节数。</param>
        /// <returns>比值，小于 1 表示变小；原始为 0 时返回 0 以避免除零。</returns>
        /// <remarks>
        /// 返回值不带百分号，调用方自行格式化；原始为 0 视为"没有可比信息"，用 0
        /// 而不是 1 或无穷大，避免上层算出 NaN 后到处传播。
        /// </remarks>
        [[nodiscard]] static double CompressionRatio(SizeType originalSize, SizeType compressedSize) noexcept
        {
            if (originalSize == 0)
            {
                return 0.0;
            }
            return static_cast<double>(compressedSize) / static_cast<double>(originalSize);
        }

        /// <summary>判断一段数据是否像 zlib 流。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="size">字节数。</param>
        /// <returns>首字节为 0x78 且 (b0*256 + b1) % 31 == 0 时返回 true。</returns>
        /// <remarks>
        /// 这是"嗅探"而非校验：0x78 表示 CINFO=7、CM=8，FCHECK 再过滤掉 1/31 的
        /// 误判。若要确定可解，仍需调用 <c>Zlib::ValidateHeader</c> 与完整解压。
        /// 只读 2 字节，因此可以安全地在缩短的输入上调用。
        /// </remarks>
        [[nodiscard]] static bool LooksLikeZlib(const UInt8* data, SizeType size) noexcept
        {
            if (data == nullptr || size < 2)
            {
                return false;
            }
            if (data[0] != 0x78u)
            {
                return false;
            }
            const UInt32 header = (static_cast<UInt32>(data[0]) << 8) | static_cast<UInt32>(data[1]);
            return (header % 31u) == 0u;
        }
    };

    /// <summary>LSB 优先的位写入器（写入到内部字节缓冲）。</summary>
    class BitWriterPack final
    {
    public:
        /// <summary>构造空写入器。</summary>
        BitWriterPack() noexcept = default;

        /// <summary>写入低位对齐的若干位（低 <paramref name="bits"/> 位有效）。</summary>
        /// <param name="value">待写入值。</param>
        /// <param name="bits">位宽，范围 1..32。</param>
        /// <returns>成功返回 true；位宽非法返回 false 且状态不变。</returns>
        [[nodiscard]] bool PutBits(UInt32 value, UInt32 bits)
        {
            if (bits == 0 || bits > 32) { return false; }
            const UInt64 masked = static_cast<UInt64>(value) &
                ((bits == 32) ? 0xFFFFFFFFull : ((1ull << bits) - 1ull));
            buffer_ |= masked << pendingBits_;
            pendingBits_ += bits;
            while (pendingBits_ >= 8)
            {
                bytes_.PushBack(static_cast<char>(buffer_ & 0xFFu));
                buffer_ >>= 8;
                pendingBits_ -= 8;
            }
            return true;
        }

        /// <summary>填充 0 位直到当前字节边界。</summary>
        void AlignToByte()
        {
            if (pendingBits_ != 0)
            {
                bytes_.PushBack(static_cast<char>(buffer_ & 0xFFu));
                buffer_ = 0;
                pendingBits_ = 0;
            }
        }

        /// <summary>已写入的总位数（含尚未刷出的位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept
        {
            return bytes_.Length() * 8 + pendingBits_;
        }

        /// <summary>刷新尾部不足一字节的位并返回字节缓冲（消费内部缓冲）。</summary>
        /// <returns>完整位流字节。</returns>
        [[nodiscard]] String TakeBytes()
        {
            AlignToByte();
            String result = std::move(bytes_);
            bytes_ = String();
            return result;
        }

        /// <summary>丢弃全部未完成位与字节，回到空状态。</summary>
        void Reset() noexcept
        {
            bytes_.Clear();
            buffer_ = 0;
            pendingBits_ = 0;
        }

    private:
        String bytes_;
        UInt64 buffer_ = 0;
        UInt32 pendingBits_ = 0;
    };

    /// <summary>LSB 优先的位读取器（从给定字节流按位读取）。</summary>
    class BitReaderSource final
    {
    public:
        /// <summary>构造读取器并绑定字节视图。</summary>
        /// <param name="source">位流字节。</param>
        explicit BitReaderSource(StringView source) noexcept
            : source_(source)
        {
        }

        /// <summary>读取若干位（LSB 优先组合）。</summary>
        /// <param name="bits">位宽，范围 1..32。</param>
        /// <param name="value">成功时写入低位对齐的值；失败保持不变。</param>
        /// <returns>剩余位数足够返回 true；否则不推进位置返回 false。</returns>
        [[nodiscard]] bool ReadBits(UInt32 bits, UInt32& value) noexcept
        {
            if (bits == 0 || bits > 32) { return false; }
            if (BitsRemaining() < bits) { return false; }
            UInt64 collected = 0;
            UInt32 got = 0;
            while (got < bits)
            {
                const SizeType byteIndex = bitPosition_ / 8;
                const UInt32 bitOffset = static_cast<UInt32>(bitPosition_ % 8);
                const UInt64 current = static_cast<unsigned char>(source_[byteIndex]);
                UInt32 take = 8 - bitOffset;
                if (take > bits - got) { take = bits - got; }
                const UInt64 piece = (current >> bitOffset) & ((1ull << take) - 1ull);
                collected |= piece << got;
                bitPosition_ += take;
                got += take;
            }
            value = static_cast<UInt32>(collected);
            return true;
        }

        /// <summary>跳过到下一个字节边界。</summary>
        void AlignToByte() noexcept
        {
            const SizeType remainder = bitPosition_ % 8;
            if (remainder != 0)
            {
                const SizeType skip = 8 - remainder;
                if (skip < BitsRemaining()) { bitPosition_ += skip; }
                else { bitPosition_ = source_.Length() * 8; }
            }
        }

        /// <summary>剩余可读位数。</summary>
        /// <returns>总位数 - 当前位偏移。</returns>
        [[nodiscard]] SizeType BitsRemaining() const noexcept
        {
            const SizeType total = source_.Length() * 8;
            return bitPosition_ >= total ? 0 : total - bitPosition_;
        }

        /// <summary>当前位偏移（自流起点）。</summary>
        /// <returns>已消费位数。</returns>
        [[nodiscard]] SizeType BitPosition() const noexcept { return bitPosition_; }

    private:
        StringView source_;
        SizeType bitPosition_ = 0;
    };
}  // namespace ASL::Compression
