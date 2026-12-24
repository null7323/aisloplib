#pragma once

// 压缩模块（本库此前完全没有压缩能力：有 Tar/Bson/MessagePack 这些容器格式，
// 却没有一个能真正压缩字节流的编解码器）。
//
// Bwt.h          BWT（后缀数组 + LF 逆变换）与分块压缩器：适合长距离重复的文本
// DeflateStream.h 增量压缩/解压器：分片输入、按块检查点、内存有界
// Deflate.h      RFC 1951 / 1950 的完整实现：位流、规范 Huffman、LZ77 匹配、zlib 容器
// GZip.h / GZipStreamDecoder.h  RFC 1952 容器与真正的增量解压：尾部校验、多成员串接
// HuffmanCoding.h 长度受限 Huffman 构造与码长游程编码（Deflate 的动态表底座）
// SimpleCodecs.h 不依赖 Deflate 的基础编解码原语：VarInt/ZigZag、RLE、差分、位打包、
//                字节直方图与熵估算
//
// 各头互不依赖（GZip 依赖 Deflate，Deflate 依赖 HuffmanCoding），可以单独使用；
// 本文件只是把它们一起带进来。

#include "Bwt.h"
#include "BwtStream.h"
#include "Deflate.h"
#include "DeflateStream.h"
#include "GZip.h"
#include "GZipStreamDecoder.h"
#include "HuffmanCoding.h"
#include "SimpleCodecs.h"
#include "EliasFano.h"
#include "IntegerCodecs.h"
#include "Lzss.h"
#include "DeltaEncoding.h"
#include "RansCoder.h"
#include "Lz4Block.h"
#include "Lzf.h"
#include "RangeCoder.h"
#include "ReedSolomon.h"
#include "StreamVByte.h"
#include "GolombRice.h"
#include "Simple8b.h"
#include "VarintG8iu.h"

// ---- 合并自 Compression/Adler32Fast.h ----
// ============================================================================
//  ASL/Compression/Adler32Fast.h
//  Adler-32 展开快速路径：16 字节不展开延迟取模 + 流式组合
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  zlib 风格的 Adler-32 在每 5552 字节才归一化一次模 65521；内层循环若逐
//  字节读写两个累加变量，指令依赖链限制吞吐。本文件按 16 字节一组展开
//  累加，把依赖链拆成独立求和后在块末一次性并入，并额外提供 zlib
//  adler32_combine 等价的 Combine，用于合并分段校验值而无需重算数据。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>Adler-32 校验和快速计算与组合。</summary>
    class Adler32Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Adler32Fast() = delete;

        /// <summary>计算 RFC 1950 Adler-32。</summary>
        /// <param name="data">字节数组（size 为 0 时可为空）。</param>
        /// <param name="size">字节数。</param>
        /// <param name="seed">前一状态；首次传 1。</param>
        /// <returns>高 16 位为 B、低 16 位为 A 的校验值。</returns>
        [[nodiscard]] static UInt32 Compute(const UInt8* data, SizeType size,
                                             UInt32 seed = 1) noexcept
        {
            constexpr UInt32 Modulus = 65521u;
            UInt32 sumA = seed & 0xFFFFu;
            UInt32 sumB = (seed >> 16) & 0xFFFFu;
            if (data == nullptr || size == 0) { return (sumB << 16) | sumA; }
            SizeType offset = 0;
            while (offset < size)
            {
                SizeType chunk = size - offset;
                if (chunk > 5552) { chunk = 5552; }
                SizeType i = 0;
                while (i + 16 <= chunk)
                {
                    const UInt8* p = data + offset + i;
                    sumA += p[0];  sumB += sumA;
                    sumA += p[1];  sumB += sumA;
                    sumA += p[2];  sumB += sumA;
                    sumA += p[3];  sumB += sumA;
                    sumA += p[4];  sumB += sumA;
                    sumA += p[5];  sumB += sumA;
                    sumA += p[6];  sumB += sumA;
                    sumA += p[7];  sumB += sumA;
                    sumA += p[8];  sumB += sumA;
                    sumA += p[9];  sumB += sumA;
                    sumA += p[10]; sumB += sumA;
                    sumA += p[11]; sumB += sumA;
                    sumA += p[12]; sumB += sumA;
                    sumA += p[13]; sumB += sumA;
                    sumA += p[14]; sumB += sumA;
                    sumA += p[15]; sumB += sumA;
                    i += 16;
                }
                for (; i < chunk; ++i)
                {
                    sumA += data[offset + i];
                    sumB += sumA;
                }
                sumA %= Modulus;
                sumB %= Modulus;
                offset += chunk;
            }
            return (sumB << 16) | sumA;
        }

        /// <summary>计算字符串字节的 Adler-32。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="seed">前一状态；首次传 1。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Compute(StringView text, UInt32 seed = 1) noexcept
        {
            return Compute(reinterpret_cast<const UInt8*>(text.Data()),
                           text.Length(), seed);
        }

        /// <summary>合并两段数据的 Adler-32 校验值（等价于拼接后整体计算）。</summary>
        /// <param name="adler1">第一段校验值。</param>
        /// <param name="adler2">第二段校验值。</param>
        /// <param name="length2">第二段字节数。</param>
        /// <returns>两段拼接后的 Adler-32。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 adler1, UInt32 adler2,
                                            SizeType length2) noexcept
        {
            constexpr UInt64 Base = 65521u;
            UInt64 rem = length2 % Base;
            UInt64 sum1 = adler1 & 0xFFFFu;
            UInt64 sum2 = rem * sum1 % Base;
            sum1 += (adler2 & 0xFFFFu) + Base - 1;
            sum2 += ((adler1 >> 16) & 0xFFFFu) + ((adler2 >> 16) & 0xFFFFu) + Base - rem;
            if (sum1 >= Base) { sum1 -= Base; }
            if (sum1 >= Base) { sum1 -= Base; }
            if (sum2 >= (Base << 1)) { sum2 -= (Base << 1); }
            if (sum2 >= Base) { sum2 -= Base; }
            return static_cast<UInt32>((sum1 & 0xFFFFu) | (sum2 << 16));
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/BitPackingWidthFast.h ----
// ============================================================================
//  ASL/Compression/BitPackingWidthFast.h
//  定宽位打包快速路径：1..64 位任意宽度 LSB 优先连续打包与解包
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排列表差值与整数列压缩常按"本块最大值的位宽"紧凑存放，每项只占
//  必要位数。逐项字节对齐会浪费一半以上空间；本文件用 64 位累加器按位
//  追加并每次吐出完整字节，解包反向取位，支持 1 到 64 位且无需额外填充
//  以外的元数据，写入前检查精确字节数。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>定宽整数位打包与解包工具。</summary>
    class BitPackingWidthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitPackingWidthFast() = delete;

        /// <summary>计算表示最大值所需的最少位数。</summary>
        /// <param name="maxValue">最大无符号值。</param>
        /// <returns>1..64 位；0 返回 1。</returns>
        [[nodiscard]] static UInt32 BitsRequired(UInt64 maxValue) noexcept
        {
            if (maxValue == 0) { return 1; }
            UInt32 bits = 0;
            while (maxValue != 0)
            {
                ++bits;
                maxValue >>= 1;
            }
            return bits;
        }

        /// <summary>计算打包 count 个 width 位值需要的字节数。</summary>
        /// <param name="count">值个数。</param>
        /// <param name="width">每个值位宽，范围 1..64。</param>
        /// <returns>所需字节数；宽度非法返回 0。</returns>
        [[nodiscard]] static SizeType PackedBytes(SizeType count,
                                                    UInt32 width) noexcept
        {
            if (width == 0 || width > 64) { return 0; }
            const UInt64 totalBits = static_cast<UInt64>(count) * width;
            return static_cast<SizeType>((totalBits + 7) / 8);
        }

        /// <summary>把无符号值按固定位宽连续打包到输出缓冲。</summary>
        /// <param name="values">输入值数组。</param>
        /// <param name="count">值个数。</param>
        /// <param name="width">每个值位宽，范围 1..64。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="outputBytes">输出缓冲容量。</param>
        /// <returns>写出的字节数；容量不足或参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Pack(const UInt64* values, SizeType count,
                                             UInt32 width, UInt8* output,
                                             SizeType outputBytes) noexcept
        {
            if (width == 0 || width > 64) { return 0; }
            if (count == 0) { return 0; }
            if (values == nullptr || output == nullptr) { return 0; }
            const SizeType needed = PackedBytes(count, width);
            if (needed > outputBytes) { return 0; }
            UInt64 accumulator = 0;
            UInt32 bits = 0;
            SizeType written = 0;
            const UInt64 widthMask = (width == 64) ? ~0ull
                                                   : ((1ull << width) - 1ull);
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 remainder = values[i] & widthMask;
                UInt32 remaining = width;
                while (remaining > 0)
                {
                    const UInt32 room = 64 - bits;
                    const UInt32 chunk = remaining < room ? remaining : room;
                    const UInt64 chunkMask = (chunk == 64)
                                           ? ~0ull : ((1ull << chunk) - 1ull);
                    accumulator |= (remainder & chunkMask) << bits;
                    if (chunk == 64) { remainder = 0; }
                    else { remainder >>= chunk; }
                    bits += chunk;
                    remaining -= chunk;
                    while (bits >= 8)
                    {
                        output[written++] = static_cast<UInt8>(accumulator & 0xFFull);
                        accumulator >>= 8;
                        bits -= 8;
                    }
                }
            }
            if (bits > 0)
            {
                output[written++] = static_cast<UInt8>(accumulator & 0xFFull);
            }
            return written;
        }

        /// <summary>按固定位宽从字节缓冲解包无符号值。</summary>
        /// <param name="input">输入字节缓冲。</param>
        /// <param name="inputBytes">输入字节数。</param>
        /// <param name="count">要解包的值个数。</param>
        /// <param name="width">每个值位宽，范围 1..64。</param>
        /// <param name="output">输出值数组。</param>
        /// <returns>成功返回解包个数 count；参数非法或数据不足返回 0。</returns>
        [[nodiscard]] static SizeType Unpack(const UInt8* input, SizeType inputBytes,
                                              SizeType count, UInt32 width,
                                              UInt64* output) noexcept
        {
            if (width == 0 || width > 64) { return 0; }
            if (count == 0) { return 0; }
            if (input == nullptr || output == nullptr) { return 0; }
            if (PackedBytes(count, width) > inputBytes) { return 0; }
            SizeType cursor = 0;
            UInt64 accumulator = 0;
            UInt32 bits = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 value = 0;
                UInt32 obtained = 0;
                while (obtained < width)
                {
                    if (bits == 0)
                    {
                        accumulator = input[cursor++];
                        bits = 8;
                    }
                    UInt32 take = width - obtained;
                    if (take > bits) { take = bits; }
                    const UInt64 mask = (take == 64)
                                      ? ~0ull : ((1ull << take) - 1ull);
                    value |= (accumulator & mask) << obtained;
                    accumulator >>= take;
                    bits -= take;
                    obtained += take;
                }
                output[i] = value;
            }
            return count;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/BitStreamFast.h ----
// ============================================================================
//  ASL/Compression/BitStreamFast.h
//  LSB 优先位流读写器：位累加器批量写 + 位窗口直读，支持任意位宽
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Deflate 风格编码、Huffman 表、紧凑位域协议需要把可变位宽（1..32）
//  字段连续打包。逐位循环写入会带来大量移位与边界判断；本文件用 64 位
//  累加器一次并入新字段、按字节批量刷出，读取端用 64 位窗口取当前字节
//  组合后右移，支持字节对齐与剩余位数查询，越界读取不推进位置。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::Compression
{
    /// <summary>LSB 优先的位写入器（写入到内部字节缓冲）。</summary>
    class BitWriterFast final
    {
    public:
        /// <summary>构造空写入器。</summary>
        BitWriterFast() noexcept = default;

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
    class BitReaderFast final
    {
    public:
        /// <summary>构造读取器并绑定字节视图。</summary>
        /// <param name="source">位流字节。</param>
        explicit BitReaderFast(StringView source) noexcept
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

// ---- 合并自 Compression/DeltaVarintFast.h ----
// ============================================================================
//  ASL/Compression/DeltaVarintFast.h
//  有符号整数序列增量 + ZigZag + varint 编解码：时间序列紧凑编码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单调或小步变化的时间戳、计数器与坐标序列若逐值 varint 编码，高位长期
//  占据多字节。先对相邻差值做 ZigZag 映射（小负数映射为小正数）再做
//  LEB128 编码，常见序列可降到每值 1–2 字节。本文件采用首值绝对值、
//  后续相邻差值的方案，环绕减法按二补码位模式定义，解码严格校验截断/溢出
//  且失败不修改输出序列。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/Serialization.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>有符号整数序列的增量 ZigZag varint 编码器。</summary>
    class DeltaVarintFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DeltaVarintFast() = delete;

        /// <summary>把整数数组编码为增量 varint 字节串。</summary>
        /// <param name="values">有符号整数序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>编码字节串；空序列返回空串。</returns>
        [[nodiscard]] static String Encode(const Int64* values,
                                            SizeType count)
        {
            String output;
            if (values == nullptr || count == 0) { return output; }
            Int64 previous = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 delta = (i == 0)
                    ? values[i]
                    : static_cast<Int64>(static_cast<UInt64>(values[i]) -
                                         static_cast<UInt64>(previous));
                previous = values[i];
                const UInt64 zigzag = Serialization::VarintFast::ZigZagEncode(delta);
                (void)Serialization::VarintFast::Append(zigzag, output);
            }
            return output;
        }

        /// <summary>单值追加到已有编码流（首值需由调用方单独调用并维护前值）。</summary>
        /// <param name="previous">前一个绝对值，首值传 0 且 <paramref name="first"/> 为 true。</param>
        /// <param name="first">是否序列首值。</param>
        /// <param name="value">当前绝对值。</param>
        /// <param name="output">追加目标。</param>
        static void Append(Int64& previous, bool first, Int64 value,
                            String& output)
        {
            const Int64 delta = first
                ? value
                : static_cast<Int64>(static_cast<UInt64>(value) -
                                     static_cast<UInt64>(previous));
            previous = value;
            (void)Serialization::VarintFast::Append(
                Serialization::VarintFast::ZigZagEncode(delta), output);
        }

        /// <summary>解码增量 varint 字节串。</summary>
        /// <param name="input">编码字节。</param>
        /// <param name="output">成功时写入解码序列（调用前清空）；失败保持不变。</param>
        /// <returns>全部字节恰好构成合法序列返回 true；截断/溢出/尾随返回 false。</returns>
        [[nodiscard]] static bool TryDecode(StringView input,
                                             Collections::List<Int64>& output)
        {
            Collections::List<Int64> decoded;
            SizeType offset = 0;
            Int64 previous = 0;
            bool first = true;
            const SizeType inputLength = input.Length();
            while (offset < inputLength)
            {
                UInt64 zigzag = 0;
                const SizeType startOffset = offset;
                if (!Serialization::VarintFast::TryDecode(input, offset, zigzag))
                {
                    return false;
                }
                if (offset <= startOffset) { return false; }
                const Int64 delta = Serialization::VarintFast::ZigZagDecode(zigzag);
                const Int64 value = first
                    ? delta
                    : static_cast<Int64>(static_cast<UInt64>(previous) +
                                         static_cast<UInt64>(delta));
                decoded.PushBack(value);
                previous = value;
                first = false;
            }
            output = std::move(decoded);
            return true;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/FrequencyNormalizeFast.h ----
// ============================================================================
//  ASL/Compression/FrequencyNormalizeFast.h
//  频率表归一化：保持零符号与最小频次 1，按占比/余数缩放到目标总和
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  算术编码、rANS 与 Huffman 构树前必须把原始计数缩放到有限总和（如
//  4096 或 32768），同时保证出现过的符号至少分配 1，否则编码器会把
//  小概率符号当作永不出现。本文件按最大余数法分配整数份额，零计数
//  保持为零，并在总和非零符号数无法满足时显式失败不修改输出。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>符号频次表归一化与校验工具。</summary>
    class FrequencyNormalizeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FrequencyNormalizeFast() = delete;

        /// <summary>计算频次表总和。</summary>
        /// <param name="counts">频次数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <returns>总和；空指针返回 0。</returns>
        [[nodiscard]] static UInt64 Total(const UInt32* counts,
                                            SizeType alphabet) noexcept
        {
            if (counts == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < alphabet; ++i) { total += counts[i]; }
            return total;
        }

        /// <summary>统计频次非零的符号个数。</summary>
        /// <param name="counts">频次数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <returns>非零频次个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType NonZeroCount(const UInt32* counts,
                                                     SizeType alphabet) noexcept
        {
            if (counts == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (counts[i] != 0) { ++count; }
            }
            return count;
        }

        /// <summary>把原始频次表归一化到指定总和。</summary>
        /// <param name="counts">原始频次数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <param name="target">目标总和，必须不小于非零符号数且大于 0。</param>
        /// <param name="output">归一化结果数组，失败时保持不变。</param>
        /// <returns>成功返回 true；参数非法或无有效频次返回 false。</returns>
        [[nodiscard]] static bool Normalize(const UInt32* counts, SizeType alphabet,
                                              UInt32 target, UInt32* output) noexcept
        {
            if (counts == nullptr || output == nullptr || alphabet == 0 ||
                target == 0)
            {
                return false;
            }
            const SizeType nonZero = NonZeroCount(counts, alphabet);
            const UInt64 total = Total(counts, alphabet);
            if (nonZero == 0 || total == 0 || target < nonZero) { return false; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (counts[i] == 0)
                {
                    output[i] = 0;
                    continue;
                }
                UInt64 scaled = (static_cast<UInt64>(counts[i]) * target) / total;
                if (scaled == 0) { scaled = 1; }
                output[i] = static_cast<UInt32>(scaled);
                sum += scaled;
            }
            while (sum < target)
            {
                SizeType best = 0;
                UInt64 bestRemainder = 0;
                bool found = false;
                for (SizeType i = 0; i < alphabet; ++i)
                {
                    if (counts[i] == 0) { continue; }
                    const UInt64 remainder =
                        (static_cast<UInt64>(counts[i]) * target) % total;
                    if (!found || remainder > bestRemainder)
                    {
                        found = true;
                        best = i;
                        bestRemainder = remainder;
                    }
                }
                ++output[best];
                ++sum;
            }
            while (sum > target)
            {
                SizeType best = alphabet;
                UInt32 bestValue = 0;
                for (SizeType i = 0; i < alphabet; ++i)
                {
                    if (counts[i] == 0 || output[i] <= 1) { continue; }
                    if (best == alphabet || output[i] > bestValue)
                    {
                        best = i;
                        bestValue = output[i];
                    }
                }
                if (best == alphabet) { return false; }
                --output[best];
                --sum;
            }
            return true;
        }

        /// <summary>校验归一化结果的总和与零符号约束。</summary>
        /// <param name="counts">原始频次数组。</param>
        /// <param name="normalized">归一化结果数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <param name="target">期望目标总和。</param>
        /// <returns>总和等于 target、零保持为零、非零不小于 1 时返回 true。</returns>
        [[nodiscard]] static bool Verify(const UInt32* counts,
                                           const UInt32* normalized,
                                           SizeType alphabet,
                                           UInt32 target) noexcept
        {
            if (counts == nullptr || normalized == nullptr) { return false; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (counts[i] == 0 && normalized[i] != 0) { return false; }
                if (counts[i] != 0 && normalized[i] == 0) { return false; }
                sum += normalized[i];
            }
            return sum == target;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/GolombRiceFast.h ----
// ============================================================================
//  ASL/Compression/GolombRiceFast.h
//  Rice 编码快速路径：商一元码 + 余数定宽低位，复用 LSB 位流读写器
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  几何分布数据（残差、索引差、图像预测）用 Rice 编码可接近熵极限：
//  每个非负整数 v 拆成商 q = v >> k 与 k 位余数 r = v & ((1<<k)-1)，
//  商写 q 个 0 加终止 1，余数写 k 位 LSB 优先。本文件复用位流读写器
//  批量输出位模式，提供按序列估计参数 k 的启发式，解码对截断与商溢出
//  严格失败且不修改输出序列。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>无符号 Rice 编码器与解码器。</summary>
    class GolombRiceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GolombRiceFast() = delete;

        /// <summary>把无符号整数序列按参数 k 编码为字节串。</summary>
        /// <param name="values">非负整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">余数位宽，范围 0..31（越界截断到 [0,31]）。</param>
        /// <returns>位打包后的字节串；空序列返回空串。</returns>
        [[nodiscard]] static String Encode(const UInt32* values, SizeType count,
                                            UInt32 k)
        {
            BitWriterFast writer;
            if (values == nullptr || count == 0) { return String(); }
            if (k > 31) { k = 31; }
            const UInt32 mask = k == 0 ? 0u : ((1u << k) - 1u);
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 value = values[i];
                UInt32 quotient = value >> k;
                while (quotient >= 32)
                {
                    (void)writer.PutBits(0u, 32);
                    quotient -= 32;
                }
                if (quotient > 0) { (void)writer.PutBits(0u, quotient); }
                (void)writer.PutBits(1u, 1);
                if (k > 0) { (void)writer.PutBits(value & mask, k); }
            }
            return writer.TakeBytes();
        }

        /// <summary>从位流解码指定个数的 Rice 编码值。</summary>
        /// <param name="stream">Encode 产生的字节串。</param>
        /// <param name="count">要解码的元素个数。</param>
        /// <param name="k">编码时使用的余数位宽（截断到 [0,31]）。</param>
        /// <param name="output">成功时覆盖写入结果；失败保持不变。</param>
        /// <returns>完整解码 count 个值且无溢出返回 true；截断/溢出返回 false。</returns>
        [[nodiscard]] static bool Decode(StringView stream, SizeType count,
                                          UInt32 k,
                                          Collections::List<UInt32>& output)
        {
            if (k > 31) { k = 31; }
            Collections::List<UInt32> decoded;
            BitReaderFast reader(stream);
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 quotient = 0;
                for (;;)
                {
                    UInt32 bit = 0;
                    if (!reader.ReadBits(1, bit)) { return false; }
                    if (bit == 1) { break; }
                    ++quotient;
                    if (quotient > 0xFFFFFFFFull) { return false; }
                }
                UInt32 remainder = 0;
                if (k > 0)
                {
                    if (!reader.ReadBits(k, remainder)) { return false; }
                }
                if (quotient > static_cast<UInt64>(0xFFFFFFFFu >> k)) { return false; }
                const UInt64 value = (quotient << k) | remainder;
                if (value > 0xFFFFFFFFull) { return false; }
                decoded.PushBack(static_cast<UInt32>(value));
            }
            output = std::move(decoded);
            return true;
        }

        /// <summary>按均值估计一个启发式 Rice 参数 k（floor(log2(mean))）。</summary>
        /// <param name="values">非负整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>0..31 的参数；空或均值 &lt; 2 返回 0。</returns>
        [[nodiscard]] static UInt32 EstimateK(const UInt32* values,
                                                SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < count; ++i) { sum += values[i]; }
            if (sum < static_cast<UInt64>(count) * 2ull) { return 0; }
            const UInt64 mean = sum / count;
            UInt32 k = 0;
            while ((static_cast<UInt64>(1) << (k + 1)) <= mean && k < 31) { ++k; }
            return k;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/HuffmanTableFast.h ----
// ============================================================================
//  ASL/Compression/HuffmanTableFast.h
//  规范 Huffman 码表构建：长度计数排序、Kraft 校验与位序反转
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解码器只需符号码长即可重建规范 Huffman 码表。逐符号排序并计算前缀
//  起点成本高；本文件先检查 Kraft 不等式防止非法码长，再按码长计数排序
//  分配规范码字，同时提供位序反转工具供位流解码对齐使用。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>规范 Huffman 码表构建与位反转工具。</summary>
    class HuffmanTableFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HuffmanTableFast() = delete;

        /// <summary>统计非零码长符号个数。</summary>
        /// <param name="lengths">码长数组。</param>
        /// <param name="alphabet">符号数。</param>
        /// <returns>码长大于 0 的符号个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountNonZero(const UInt8* lengths,
                                                     SizeType alphabet) noexcept
        {
            if (lengths == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (lengths[i] != 0) { ++count; }
            }
            return count;
        }

        /// <summary>校验 Kraft 不等式（最长码长 16 位）。</summary>
        /// <param name="lengths">码长数组。</param>
        /// <param name="alphabet">符号数。</param>
        /// <returns>所有码长不超过 16 且 Kraft 和不超过 1 返回 true。</returns>
        [[nodiscard]] static bool IsKraftValid(const UInt8* lengths,
                                                 SizeType alphabet) noexcept
        {
            if (lengths == nullptr) { return false; }
            UInt64 units = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                const UInt8 bits = lengths[i];
                if (bits == 0) { continue; }
                if (bits > 16) { return false; }
                units += 1ull << (16 - bits);
                if (units > 65536ull) { return false; }
            }
            return true;
        }

        /// <summary>由码长数组生成规范 Huffman 码字。</summary>
        /// <param name="lengths">码长数组，0 表示未使用符号。</param>
        /// <param name="alphabet">符号数。</param>
        /// <param name="codes">输出码字数组，长度 alphabet。</param>
        /// <param name="sortedSymbols">按码长/符号排序的工作区，长度 alphabet。</param>
        /// <param name="blCount">长度 17 的码长计数数组。</param>
        /// <returns>Kraft 合法且参数有效返回 true；失败不改 codes。</returns>
        [[nodiscard]] static bool BuildCodes(const UInt8* lengths,
                                               SizeType alphabet,
                                               UInt16* codes,
                                               UInt32* sortedSymbols,
                                               UInt16* blCount) noexcept
        {
            if (lengths == nullptr || codes == nullptr ||
                sortedSymbols == nullptr || blCount == nullptr ||
                alphabet == 0 || !IsKraftValid(lengths, alphabet))
            {
                return false;
            }
            for (SizeType i = 0; i <= 16; ++i) { blCount[i] = 0; }
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (lengths[i] != 0) { ++blCount[lengths[i]]; }
            }
            UInt16 offset[17] = {};
            UInt16 start[17] = {};
            UInt32 code = 0;
            for (UInt32 bits = 1; bits <= 16; ++bits)
            {
                code <<= 1;
                if (code > 65536ull) { return false; }
                start[bits] = static_cast<UInt16>(code);
                offset[bits] = static_cast<UInt16>(code);
                code += blCount[bits];
                if (code > 65536ull) { return false; }
            }
            UInt16 rankStart[18] = {};
            UInt16 cursor[18] = {};
            for (UInt32 bits = 1; bits <= 16; ++bits)
            {
                rankStart[bits + 1] =
                    static_cast<UInt16>(rankStart[bits] + blCount[bits]);
                cursor[bits] = rankStart[bits];
                offset[bits] = start[bits];
            }
            const SizeType written = static_cast<SizeType>(rankStart[17]);
            for (SizeType sym = 0; sym < alphabet; ++sym)
            {
                const UInt8 bits = lengths[sym];
                if (bits != 0)
                {
                    sortedSymbols[cursor[bits]++] = static_cast<UInt32>(sym);
                }
            }
            for (SizeType k = 0; k < written; ++k)
            {
                const UInt32 sym = sortedSymbols[k];
                const UInt8 bits = lengths[sym];
                codes[sym] = offset[bits]++;
            }
            return true;
        }

        /// <summary>反转码字的最低 bits 位。</summary>
        /// <param name="code">原始码字。</param>
        /// <param name="bits">有效位数，范围 0..16。</param>
        /// <returns>反转后的码字。</returns>
        [[nodiscard]] static UInt16 BitReverse(UInt16 code,
                                                 UInt32 bits) noexcept
        {
            if (bits > 16) { return 0; }
            UInt16 reversed = 0;
            for (UInt32 i = 0; i < bits; ++i)
            {
                reversed = static_cast<UInt16>((reversed << 1) | (code & 1u));
                code = static_cast<UInt16>(code >> 1);
            }
            return reversed;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/LzfFast.h ----
// ============================================================================
//  ASL/Compression/LzfFast.h
//  LZF 解压快速路径：批量字面量复制 + 预分配输出 + 零分配写入
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Compression/Lzf.h 的 Decompress 逐个字节 PushBack，并且对字面量段也是
//  一次一字节追加：在 List 里意味着每个字面量都做一次容量检查与增长判断。
//  LZF 的典型负载（日志块、RPC 载荷、存档片段）字面量占比常常过半，
//  这条路径就是热点。本文件保留相同格式与错误语义，但：
//    * 字面量段整段 memcpy；
//    * 已知解压长度时一次性分配，不再逐字节增长；
//    * 提供 DecompressInto 直接写调用方缓冲区，做到零临时分配；
//    * 非重叠匹配（distance >= 长度）也走 memcpy。
//
//  错误语义（与 Lzf 对齐）
//  --------------------------------------------------------------------------
//  数据截断、距离越界、输出长度与 expectedLength 不符都返回 false 并清空输出；
//  expectedLength 为 0 表示不校验长度。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cstring>

namespace ASL::Compression
{
    /// <summary>LZF 解压状态。</summary>
    enum class LzfDecodeStatus : UInt8
    {
        /// <summary>成功。</summary>
        Ok = 0,
        /// <summary>数据损坏（截断/距离越界）。</summary>
        Malformed = 1,
        /// <summary>输出缓冲区不足（仅 DecompressInto 会返回）。</summary>
        Capacity = 2
    };

    /// <summary>LZF 解压快速路径。</summary>
    class LzfFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LzfFast() = delete;

        /// <summary>解压到字节列表。</summary>
        /// <param name="data">压缩数据（长度非零时不可为空）。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="expectedLength">期望解压长度；0 表示不校验。</param>
        /// <param name="output">输出（成功时写入，失败时清空）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Decompress(const void* data, SizeType length, SizeType expectedLength,
                               Collections::List<Byte>& output)
        {
            output.Clear();
            if (data == nullptr && length != 0) { return false; }
            if (length == 0)
            {
                return expectedLength == 0;
            }
            const Byte* source = static_cast<const Byte*>(data);
            if (expectedLength != 0)
            {
                Collections::List<Byte> buffer;
                buffer.Resize(expectedLength);
                SizeType written = 0;
                const LzfDecodeStatus status =
                    Decode(source, length, buffer.Data(), expectedLength, written);
                if (status != LzfDecodeStatus::Ok || written != expectedLength)
                {
                    return false;
                }
                output = std::move(buffer);
                return true;
            }
            // 长度未知：按容量倍增重试，避免逐字节增长
            SizeType capacity = length * 2 + 64;
            for (int attempt = 0; attempt < 24; ++attempt)
            {
                Collections::List<Byte> buffer;
                buffer.Resize(capacity);
                SizeType written = 0;
                const LzfDecodeStatus status =
                    Decode(source, length, buffer.Data(), capacity, written);
                if (status == LzfDecodeStatus::Ok)
                {
                    buffer.Resize(written);
                    output = std::move(buffer);
                    return true;
                }
                if (status == LzfDecodeStatus::Malformed) { return false; }
                capacity *= 2;
            }
            return false;
        }

        /// <summary>解压到调用方缓冲区（零临时分配）。</summary>
        /// <param name="data">压缩数据。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="capacity">目标容量。</param>
        /// <param name="written">输出：实际写入字节数。</param>
        /// <returns>状态码。</returns>
        static LzfDecodeStatus DecompressInto(const void* data, SizeType length,
                                              Byte* destination, SizeType capacity,
                                              SizeType& written)
        {
            written = 0;
            if (data == nullptr && length != 0) { return LzfDecodeStatus::Malformed; }
            if (destination == nullptr && capacity != 0)
            {
                return LzfDecodeStatus::Malformed;
            }
            if (length == 0) { return LzfDecodeStatus::Ok; }
            return Decode(static_cast<const Byte*>(data), length, destination, capacity,
                          written);
        }

    private:
        /// <summary>核心解码循环。</summary>
        /// <param name="source">压缩数据。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="capacity">目标容量。</param>
        /// <param name="written">输出：写入字节数。</param>
        /// <returns>状态码。</returns>
        static LzfDecodeStatus Decode(const Byte* source, SizeType length, Byte* destination,
                                      SizeType capacity, SizeType& written)
        {
            written = 0;
            SizeType input = 0;
            SizeType produced = 0;
            while (input < length)
            {
                const UInt32 control = source[input];
                ++input;
                if (control < 32)
                {
                    const SizeType count = control + 1;
                    if (input + count > length) { return LzfDecodeStatus::Malformed; }
                    if (produced + count > capacity)
                    {
                        return LzfDecodeStatus::Capacity;
                    }
                    std::memcpy(destination + produced, source + input, count);
                    produced += count;
                    input += count;
                    continue;
                }
                SizeType copyLength = control >> 5;
                if (copyLength == 7)
                {
                    if (input >= length) { return LzfDecodeStatus::Malformed; }
                    copyLength += source[input];
                    ++input;
                }
                if (input >= length) { return LzfDecodeStatus::Malformed; }
                const SizeType distance = ((control & 0x1Fu) << 8) + source[input] + 1;
                ++input;
                const SizeType total = copyLength + 2;
                if (distance > produced) { return LzfDecodeStatus::Malformed; }
                if (produced + total > capacity) { return LzfDecodeStatus::Capacity; }
                const Byte* reference = destination + produced - distance;
                if (distance >= total)
                {
                    std::memcpy(destination + produced, reference, total);
                    produced += total;
                    continue;
                }
                // 重叠复制：逐字节向后展开
                for (SizeType index = 0; index < total; ++index)
                {
                    destination[produced + index] = reference[index];
                }
                produced += total;
            }
            written = produced;
            return LzfDecodeStatus::Ok;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/LzssFast.h ----
// ============================================================================
//  ASL/Compression/LzssFast.h
//  LZSS 滑动窗口压缩：4 KB 窗口 + 3 字节哈希链 + 字节对齐令牌流
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置、日志与固件分区常见大量局部重复文本，需要一个实现简短、无外部
//  依赖的 LZ 压缩器。本文件使用 3 字节哈希索引最近位置（4096 项表），在
//  最近 4096 字节窗口中寻找 3..18 字节匹配，输出自描述的字节对齐令牌：
//  控制字节 0..127 表示随后 h+1 个原始字节，128..255 表示长度 h-128+3 的
//  匹配并跟随 2 字节小端偏移。解压单遍完成并在损坏输入时保持输出不变。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>字节对齐令牌的 LZSS 压缩/解压器。</summary>
    class LzssFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LzssFast() = delete;

        /// <summary>滑动窗口最大回溯距离。</summary>
        static constexpr SizeType WindowSize = 4096;
        /// <summary>最短匹配长度。</summary>
        static constexpr SizeType MinMatch = 3;
        /// <summary>最长匹配长度。</summary>
        static constexpr SizeType MaxMatch = 18;

        /// <summary>压缩字节串；空输入返回空串。</summary>
        /// <param name="input">原始字节。</param>
        /// <returns>压缩令牌流。</returns>
        [[nodiscard]] static String Compress(StringView input)
        {
            String output;
            const SizeType length = input.Length();
            if (length == 0) { return output; }
            output.Reserve(length + length / 128 + 4);
            Collections::List<Int32> head;
            head.Resize(4096);
            for (SizeType i = 0; i < 4096; ++i) { head[i] = -1; }
            SizeType literalStart = 0;
            SizeType pos = 0;
            while (pos < length)
            {
                SizeType bestLength = 0;
                SizeType bestOffset = 0;
                if (pos + MinMatch <= length)
                {
                    const UInt32 hash = Hash3(input, pos);
                    const Int32 candidate = head[static_cast<SizeType>(hash)];
                    head[static_cast<SizeType>(hash)] = static_cast<Int32>(pos);
                    if (candidate >= 0 &&
                        pos - static_cast<SizeType>(candidate) <= WindowSize)
                    {
                        const SizeType start = static_cast<SizeType>(candidate);
                        SizeType matched = 0;
                        while (matched < MaxMatch && pos + matched < length &&
                               input[start + matched] == input[pos + matched])
                        {
                            ++matched;
                        }
                        if (matched >= MinMatch)
                        {
                            bestLength = matched;
                            bestOffset = pos - start;
                        }
                    }
                }
                if (bestLength >= MinMatch)
                {
                    FlushLiterals(input, literalStart, pos - literalStart, output);
                    output.PushBack(static_cast<char>(128 + (bestLength - MinMatch)));
                    output.PushBack(static_cast<char>(bestOffset & 0xFFu));
                    output.PushBack(static_cast<char>((bestOffset >> 8) & 0xFFu));
                    for (SizeType k = 1; k < bestLength && pos + k + MinMatch <= length; ++k)
                    {
                        const UInt32 hash = Hash3(input, pos + k);
                        head[static_cast<SizeType>(hash)] = static_cast<Int32>(pos + k);
                    }
                    pos += bestLength;
                    literalStart = pos;
                }
                else
                {
                    ++pos;
                }
            }
            FlushLiterals(input, literalStart, length - literalStart, output);
            return output;
        }

        /// <summary>解压令牌流到目标字符串（失败时保持目标不变）。</summary>
        /// <param name="input">压缩令牌流。</param>
        /// <param name="output">追加目标；损坏输入返回 false 且不追加任何字节。</param>
        /// <returns>解压成功返回 true；截断、非法长度或偏移越界返回 false。</returns>
        static bool DecompressInto(StringView input, String& output)
        {
            String decoded;
            SizeType pos = 0;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                const unsigned char control = static_cast<unsigned char>(input[pos++]);
                if (control < 128)
                {
                    const SizeType count = static_cast<SizeType>(control) + 1;
                    if (pos + count > input.Length()) { return false; }
                    decoded.Append(input.SubView(pos, count));
                    pos += count;
                }
                else
                {
                    const SizeType count = static_cast<SizeType>(control - 128) + MinMatch;
                    if (pos + 2 > input.Length()) { return false; }
                    const SizeType offset = static_cast<SizeType>(
                        static_cast<unsigned char>(input[pos])) |
                        (static_cast<SizeType>(static_cast<unsigned char>(input[pos + 1])) << 8);
                    pos += 2;
                    if (offset == 0 || offset > decoded.Length()) { return false; }
                    for (SizeType k = 0; k < count; ++k)
                    {
                        decoded.PushBack(decoded[decoded.Length() - offset]);
                    }
                }
            }
            output.Append(StringView(decoded));
            return true;
        }

        /// <summary>解压为独立字符串；失败返回空串。</summary>
        /// <param name="input">压缩令牌流。</param>
        /// <returns>解压结果。</returns>
        [[nodiscard]] static String Decompress(StringView input)
        {
            String output;
            return DecompressInto(input, output) ? output : String();
        }

    private:
        static UInt32 Hash3(StringView data, SizeType pos) noexcept
        {
            const UInt32 a = static_cast<unsigned char>(data[pos]);
            const UInt32 b = static_cast<unsigned char>(data[pos + 1]);
            const UInt32 c = static_cast<unsigned char>(data[pos + 2]);
            return ((a * 31u + b) * 31u + c) & 4095u;
        }

        static void FlushLiterals(StringView input, SizeType start, SizeType count,
                                   String& output)
        {
            while (count > 0)
            {
                const SizeType chunk = count > 128 ? 128 : count;
                output.PushBack(static_cast<char>(chunk - 1));
                output.Append(input.SubView(start, chunk));
                start += chunk;
                count -= chunk;
            }
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/MtfFast.h ----
// ============================================================================
//  ASL/Compression/MtfFast.h
//  字节 Move-To-Front 变换：位置表 O(1) 编码 + 顺序表解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Burrows-Wheeler 变换后的字节流存在强烈的局部重复，Move-To-Front 把
//  重复字节映射为小索引（0、1、2…），利于后续 RLE/熵编码。每次从 256 项
//  符号表查找位置并移到表头是 O(256) 的分支循环；本文件用 256 项位置
//  反向表把查找降为一次数组访问，仅移动受影响前缀。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>字节 Move-To-Front 编解码器。</summary>
    class MtfFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MtfFast() = delete;

        /// <summary>执行 Move-To-Front 变换。</summary>
        /// <param name="input">原始字节流。</param>
        /// <returns>索引字节流（长度与输入相同）。</returns>
        [[nodiscard]] static String Encode(StringView input)
        {
            String output;
            const SizeType length = input.Length();
            if (length == 0) { return output; }
            UInt8 symbols[256];
            UInt8 positions[256];
            for (int i = 0; i < 256; ++i)
            {
                symbols[i] = static_cast<UInt8>(i);
                positions[i] = static_cast<UInt8>(i);
            }
            output.Reserve(length);
            for (SizeType k = 0; k < length; ++k)
            {
                const UInt8 value = static_cast<UInt8>(input[k]);
                SizeType index = positions[value];
                output.PushBack(static_cast<char>(index));
                if (index == 0) { continue; }
                while (index > 0)
                {
                    const UInt8 moved = symbols[index - 1];
                    symbols[index] = moved;
                    positions[moved] = static_cast<UInt8>(index);
                    --index;
                }
                symbols[0] = value;
                positions[value] = 0;
            }
            return output;
        }

        /// <summary>逆 Move-To-Front 变换，还原原始字节流。</summary>
        /// <param name="input">索引字节流（每字节作为 0..255 索引）。</param>
        /// <returns>还原字节流（长度相同）。</returns>
        [[nodiscard]] static String Decode(StringView input)
        {
            String output;
            const SizeType length = input.Length();
            if (length == 0) { return output; }
            UInt8 symbols[256];
            for (int i = 0; i < 256; ++i) { symbols[i] = static_cast<UInt8>(i); }
            output.Reserve(length);
            for (SizeType k = 0; k < length; ++k)
            {
                const SizeType index = static_cast<unsigned char>(input[k]);
                const UInt8 value = symbols[index];
                output.PushBack(static_cast<char>(value));
                for (SizeType j = index; j > 0; --j)
                {
                    symbols[j] = symbols[j - 1];
                }
                symbols[0] = value;
            }
            return output;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/PackBitsFast.h ----
// ============================================================================
//  ASL/Compression/PackBitsFast.h
//  PackBits RLE 快速编解码：安全区段批量拷贝 + 单次容量预留
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  PackBits（0x00..0x7F 字面长度 n+1，0x81..0xFF 重复 257-n，0x80 空操作）
//  在扫描线、图标和 Sun Raster 中大量使用。逐字节 PushBack 会带来反复扩容；
//  本文件先线性扫描出字面段与重复段，一次 Reserve 后用 Append(StringView)
//  批量搬运，并提供零分配 DecodeInto 与编码上界估算。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>Apple PackBits 行程编码快速路径。</summary>
    class PackBitsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PackBitsFast() = delete;

        /// <summary>估算编码后最大字节数（不含安全余量之外的额外头）。</summary>
        /// <param name="inputLength">原始字节数。</param>
        /// <returns>Encode 输出长度的上界。</returns>
        [[nodiscard]] static SizeType EncodedBound(SizeType inputLength) noexcept
        {
            if (inputLength == 0) { return 0; }
            return inputLength + (inputLength + 127u) / 128u;
        }

        /// <summary>编码到目标字符串末尾（一次预留精确上界）。</summary>
        /// <param name="input">原始字节。</param>
        /// <param name="output">追加目标；失败时保持不变（空输入时不追加）。</param>
        /// <returns>成功返回 true；输入为空返回 false。</returns>
        static bool EncodeInto(StringView input, String& output)
        {
            const SizeType length = input.Length();
            if (length == 0) { return false; }
            output.Reserve(output.Length() + EncodedBound(length));
            SizeType i = 0;
            while (i < length)
            {
                // 先探测连续 3 个及以上相同字节
                SizeType run = 1;
                while (i + run < length && input[i + run] == input[i] && run < 128)
                {
                    ++run;
                }
                if (run >= 3)
                {
                    output.PushBack(static_cast<char>(257u - run));
                    output.PushBack(input[i]);
                    i += run;
                    continue;
                }
                // 否则收集字面段（最多 128 字节，若末尾只有 1~2 字节也按字面写出）
                const SizeType start = i;
                ++i;
                while (i < length && i - start < 128)
                {
                    SizeType probe = 1;
                    while (i + probe < length && input[i + probe] == input[i] &&
                           probe < 3)
                    {
                        ++probe;
                    }
                    if (probe >= 3) { break; }
                    ++i;
                }
                const SizeType literalLength = i - start;
                output.PushBack(static_cast<char>(literalLength - 1));
                output.Append(StringView(input.Data() + start, literalLength));
            }
            return true;
        }

        /// <summary>编码为 PackBits 字节串。</summary>
        /// <param name="input">原始字节。</param>
        /// <returns>编码结果；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(StringView input)
        {
            String output;
            (void)EncodeInto(input, output);
            return output;
        }

        /// <summary>解码到目标字符串末尾（一次预留容量）。</summary>
        /// <param name="input">PackBits 编码字节。</param>
        /// <param name="output">追加目标；解码失败时保持不变。</param>
        /// <returns>成功返回 true；控制码越界或负载截断返回 false。</returns>
        static bool DecodeInto(StringView input, String& output)
        {
            if (input.IsEmpty()) { return false; }
            SizeType bound = 0;
            if (!DecodedLength(input, bound)) { return false; }
            const SizeType previous = output.Length();
            output.Reserve(previous + bound);
            SizeType i = 0;
            const SizeType inputLength = input.Length();
            while (i < inputLength)
            {
                const signed char code = static_cast<signed char>(input[i++]);
                if (code >= 0)
                {
                    const SizeType count = static_cast<SizeType>(code) + 1;
                    if (i + count > input.Length())
                    {
                        output.Resize(previous);
                        return false;
                    }
                    output.Append(StringView(input.Data() + i, count));
                    i += count;
                }
                else if (code != -128)
                {
                    if (i >= input.Length())
                    {
                        output.Resize(previous);
                        return false;
                    }
                    const SizeType count = 257u - static_cast<unsigned char>(code);
                    for (SizeType k = 0; k < count; ++k)
                    {
                        output.PushBack(input[i]);
                    }
                    ++i;
                }
            }
            return true;
        }

        /// <summary>解码为原始字节串。</summary>
        /// <param name="input">PackBits 编码字节。</param>
        /// <returns>解码结果；失败返回空串。</returns>
        [[nodiscard]] static String Decode(StringView input)
        {
            String output;
            return DecodeInto(input, output) ? output : String();
        }

        /// <summary>预计算 PackBits 解码后的字节数（不解压）。</summary>
        /// <param name="input">PackBits 编码字节。</param>
        /// <param name="length">输出解码字节数（失败时保持不变）。</param>
        /// <returns>码流合法返回 true，控制码或截断错误返回 false。</returns>
        [[nodiscard]] static bool DecodedLength(StringView input,
                                                SizeType& length) noexcept
        {
            SizeType total = 0;
            SizeType i = 0;
            const SizeType inputLength = input.Length();
            while (i < inputLength)
            {
                const signed char code = static_cast<signed char>(input[i++]);
                if (code >= 0)
                {
                    const SizeType count = static_cast<SizeType>(code) + 1;
                    if (i + count > input.Length()) { return false; }
                    total += count;
                    i += count;
                }
                else if (code != -128)
                {
                    if (i >= input.Length()) { return false; }
                    total += 257u - static_cast<unsigned char>(code);
                    ++i;
                }
            }
            length = total;
            return true;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/RunLengthFast.h ----
// ============================================================================
//  ASL/Compression/RunLengthFast.h
//  游程编码快速路径：(值, 长度) 紧凑结构 + 单遍编码/解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  位图、稀疏掩码与低熵传感器数据存在大量连续重复字节。通用 LZ 字典
//  对此类数据开销偏高，而游程编码只需线性扫描。本文件使用紧凑 RunLengthRun 结构
//  （值字节 + 长度字段）编码到调用方缓冲，解码按容量截断，另提供仅统计
//  游程数、最大游程与解码总长的查询，全部零内部分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>单个游程：重复字节值与其连续长度。</summary>
    struct RunLengthRun
    {
        /// <summary>重复出现的字节值。</summary>
        UInt8 Value = 0;
        /// <summary>连续重复的字节个数。</summary>
        SizeType Length = 0;
    };

    /// <summary>游程编码与解码工具。</summary>
    class RunLengthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthFast() = delete;

        /// <summary>把字节缓冲编码为游程数组。</summary>
        /// <param name="data">输入字节缓冲。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">游程输出数组。</param>
        /// <param name="capacity">输出数组可容纳的游程数。</param>
        /// <returns>实际写出的游程数；容量不足时可能只编码前缀。</returns>
        [[nodiscard]] static SizeType Encode(const UInt8* data, SizeType length,
                                              RunLengthRun* output, SizeType capacity) noexcept
        {
            if (data == nullptr || length == 0 || output == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            SizeType pos = 0;
            while (pos < length && written < capacity)
            {
                const UInt8 value = data[pos];
                SizeType runLength = 1;
                while (pos + runLength < length && data[pos + runLength] == value)
                {
                    ++runLength;
                }
                output[written].Value = value;
                output[written].Length = runLength;
                ++written;
                pos += runLength;
            }
            return written;
        }

        /// <summary>把游程数组解码回字节并写入输出缓冲。</summary>
        /// <param name="runs">游程数组。</param>
        /// <param name="runCount">游程个数。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出字节数；达到容量后停止。</returns>
        [[nodiscard]] static SizeType Decode(const RunLengthRun* runs, SizeType runCount,
                                              UInt8* output, SizeType capacity) noexcept
        {
            if (runs == nullptr || runCount == 0 || output == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            for (SizeType i = 0; i < runCount && written < capacity; ++i)
            {
                SizeType remaining = runs[i].Length;
                if (remaining > capacity - written) { remaining = capacity - written; }
                for (SizeType j = 0; j < remaining; ++j)
                {
                    output[written++] = runs[i].Value;
                }
            }
            return written;
        }

        /// <summary>统计缓冲包含的游程个数（不写出）。</summary>
        /// <param name="data">输入字节缓冲。</param>
        /// <param name="length">输入字节数。</param>
        /// <returns>游程数；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType CountRuns(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] != data[i - 1]) { ++runs; }
            }
            return runs;
        }

        /// <summary>计算最长游程的字节长度。</summary>
        /// <param name="data">输入字节缓冲。</param>
        /// <param name="length">输入字节数。</param>
        /// <returns>最长游程长度；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType MaxRunLength(const UInt8* data,
                                                    SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] == data[i - 1]) { ++current; }
                else
                {
                    if (current > best) { best = current; }
                    current = 1;
                }
            }
            return current > best ? current : best;
        }

        /// <summary>计算游程数组解码后的总字节数。</summary>
        /// <param name="runs">游程数组。</param>
        /// <param name="runCount">游程个数。</param>
        /// <returns>解码总长度；空指针返回 0。</returns>
        [[nodiscard]] static SizeType DecodedLength(const RunLengthRun* runs,
                                                      SizeType runCount) noexcept
        {
            if (runs == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < runCount; ++i) { total += runs[i].Length; }
            return total;
        }
    };
}  // namespace ASL::Compression

// ---- 合并自 Compression/ZigZagFast.h ----
// ============================================================================
//  ASL/Compression/ZigZagFast.h
//  ZigZag 有符号映射与差分编码：小负数映射为正整数并支持数组往返
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  变长整数编码对绝对值小的负数会占用满字节，而时间序列相邻差值通常
//  接近零。本文件提供 32/64 位 ZigZag 映射（0,-1,1,-2,2... → 0,1,2,3,4...）
//  与数组差分/ZigZag 组合编码，全部纯位运算无分支，解码可逆且可用于
//  增量压缩前端。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>有符号整数 ZigZag 映射与数组差分编码工具。</summary>
    class ZigZagFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZigZagFast() = delete;

        /// <summary>把 32 位有符号整数映射为无符号 ZigZag 码。</summary>
        /// <param name="value">有符号输入。</param>
        /// <returns>ZigZag 编码值。</returns>
        [[nodiscard]] static UInt32 Encode32(Int32 value) noexcept
        {
            return (static_cast<UInt32>(value) << 1) ^
                   (value < 0 ? 0xFFFFFFFFu : 0u);
        }

        /// <summary>还原 32 位 ZigZag 码为有符号整数。</summary>
        /// <param name="value">ZigZag 编码值。</param>
        /// <returns>原始有符号整数。</returns>
        [[nodiscard]] static Int32 Decode32(UInt32 value) noexcept
        {
            return static_cast<Int32>((value >> 1) ^
                                      (0u - (value & 1u)));
        }

        /// <summary>把 64 位有符号整数映射为无符号 ZigZag 码。</summary>
        /// <param name="value">有符号输入。</param>
        /// <returns>ZigZag 编码值。</returns>
        [[nodiscard]] static UInt64 Encode64(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1) ^
                   (value < 0 ? 0xFFFFFFFFFFFFFFFFull : 0ull);
        }

        /// <summary>还原 64 位 ZigZag 码为有符号整数。</summary>
        /// <param name="value">ZigZag 编码值。</param>
        /// <returns>原始有符号整数。</returns>
        [[nodiscard]] static Int64 Decode64(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^
                                      (0ull - (value & 1ull)));
        }

        /// <summary>对 32 位数组做前向差分并编码为 ZigZag 无符号值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType EncodeDelta32(const Int32* data, SizeType count,
                                                     UInt32* output,
                                                     Int32 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 current = data[i];
                output[i] = Encode32(current - previous);
                previous = current;
            }
            return count;
        }

        /// <summary>还原差分 ZigZag 数组为原始 32 位序列。</summary>
        /// <param name="data">ZigZag 差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType DecodeDelta32(const UInt32* data, SizeType count,
                                                     Int32* output,
                                                     Int32 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                previous = previous + Decode32(data[i]);
                output[i] = previous;
            }
            return count;
        }

        /// <summary>对 64 位数组做前向差分并编码为 ZigZag 无符号值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType EncodeDelta64(const Int64* data, SizeType count,
                                                     UInt64* output,
                                                     Int64 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 current = data[i];
                output[i] = Encode64(current - previous);
                previous = current;
            }
            return count;
        }

        /// <summary>还原差分 ZigZag 数组为原始 64 位序列。</summary>
        /// <param name="data">ZigZag 差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType DecodeDelta64(const UInt64* data, SizeType count,
                                                     Int64* output,
                                                     Int64 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                previous = previous + Decode64(data[i]);
                output[i] = previous;
            }
            return count;
        }
    };
}  // namespace ASL::Compression
