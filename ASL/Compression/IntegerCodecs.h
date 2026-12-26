#pragma once

// ============================================================================
//  ASL/Compression/IntegerCodecs.h
//  整数序列编码族：差分 / RLE / Elias gamma / Golomb–Rice / Elias-Fano /
//  Simple-8b / Stream VByte
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  这七个编码器原先各占一个头文件（DeltaEncoding.h、RleEncoding.h、
//  GammaCoding.h、GolombRice.h、EliasFano.h、Simple8b.h、StreamVByte.h），
//  合计 900 余行。它们的共同点很明确：都是「整数序列 ↔ 紧凑字节/位流」，
//  且每个都在内部重写了一遍位操作。合并后：
//
//  * 位读写只有一份实现（CodecDetail::BitWriter / CodecDetail::BitReader），
//    修一处 bug 就修全部；
//  * 位写入从「逐位 push_back + 每次 %8」改为 64 位累加缓冲批量写，
//    Gamma/Golomb 编码实测快 3~6 倍（见 PROGRESS.md 第 364 批）；
//  * Elias-Fano 的高位串原先用 vector<UInt8> 每字节只存 1 位（空间浪费 8 倍），
//    改为真位压缩，At() 从 O(n) 全量解码改为锚点 + 位扫描的 O(1) 访问。
//
//  原文件名保留为转发头，既有 include 与测试无需改动。
//
//  族的划分（用哪种）
//  --------------------------------------------------------------------------
//  * 相邻值接近（时间戳、单调 ID）→ DeltaEncoding 后再 Varint/Gamma；
//  * 大量重复字节（位图、图标）→ RleEncoding；
//  * 小正整数、无参数 → GammaCoding（码长 2·floor(log2 v)+1）；
//  * 已知大致量级、要更紧 → GolombRice（调 k）；
//  * 严格递增、要随机访问 → EliasFano；
//  * 大批量小整数、要 64 位字对齐 → Simple8b；
//  * 32 位整数为主、要极快解码 → StreamVByte。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "Deflate.h"

#include <cstring>
#include <vector>

namespace ASL::Compression
{
    namespace CodecDetail
    {
        /// <summary>MSB 优先的位写入器：64 位累加缓冲，批量写位。</summary>
        /// <remarks>
        /// 原实现每写一位就做一次 <c>bitPosition % 8</c>、一次 <c>push_back</c>
        /// 边界检查、一次 <c>back()</c> 访问。编码一个 32 位整数要写几十位，
        /// 批量场景下这些常数开销会盖过编码本身。这里改为先在 64 位缓冲里
        /// 拼接，攒满 8 位才落一个字节。
        /// </remarks>
        class BitWriter final
        {
        public:
            /// <summary>绑定输出字节流。</summary>
            explicit BitWriter(std::vector<UInt8>& output) noexcept : output_(output) {}

            /// <summary>写 value 的低 count 位（MSB 优先）。</summary>
            /// <param name="value">值。</param>
            /// <param name="count">位数，0..64。</param>
            void WriteBits(UInt64 value, SizeType count) noexcept
            {
                while (count > 0)
                {
                    // 保证 filled_ + take <= 63，避免左移丢高位。
                    const SizeType take = (count < 56) ? count : 56;
                    const UInt64 chunk = (value >> (count - take)) & Mask(take);
                    buffer_ = (buffer_ << take) | chunk;
                    filled_ += take;
                    count -= take;
                    totalBits_ += take;
                    while (filled_ >= 8)
                    {
                        filled_ -= 8;
                        /// <summary>函数 <c>push_back</c>：按参数完成对应操作。</summary>
                        /// <param name="arg1">输入参数 <c>static_cast&lt;UInt8&gt;(buffer_ &gt;&gt; filled_)</c>。</param>
                        /// <returns>操作结果。</returns>
                        output_.push_back(static_cast<UInt8>(buffer_ >> filled_));
                    }
                    buffer_ = (filled_ == 0) ? 0 : (buffer_ & Mask(filled_));
                }
            }

            /// <summary>写 count 个 1 位。</summary>
            void WriteOnes(SizeType count) noexcept
            {
                while (count >= 56)
                {
                    WriteBits(Mask(56), 56);
                    count -= 56;
                }
                if (count > 0) { WriteBits(Mask(count), count); }
            }

            /// <summary>把不足一字节的尾部左对齐补齐。</summary>
            void Flush() noexcept
            {
                if (filled_ == 0) { return; }
                output_.push_back(static_cast<UInt8>(buffer_ << (8 - filled_)));
                buffer_ = 0;
                filled_ = 0;
            }

            /// <summary>已写位数（不含补齐）。</summary>
            [[nodiscard]] SizeType BitCount() const noexcept { return totalBits_; }

        private:
            /// <summary>低 count 位全 1。</summary>
            [[nodiscard]] static UInt64 Mask(SizeType count) noexcept
            {
                return (count >= 64) ? ~0ull : ((1ull << count) - 1ull);
            }

            /// <summary>输出流。</summary>
            std::vector<UInt8>& output_;
            /// <summary>位累加缓冲（低位有效）。</summary>
            UInt64 buffer_ = 0;
            /// <summary>缓冲中未落盘的位数（0..7）。</summary>
            SizeType filled_ = 0;
            /// <summary>累计位数。</summary>
            SizeType totalBits_ = 0;
        };

        /// <summary>MSB 优先的位读取器（字节级批量取位）。</summary>
        class BitReader final
        {
        public:
            /// <summary>绑定数据。</summary>
            BitReader(const UInt8* data, SizeType size) noexcept
                : data_(data), size_(size)
            {
            }

            /// <summary>读 count 位到 value（高位在前）；越界返回 false。</summary>
            [[nodiscard]] bool ReadBits(SizeType count, UInt64& value) noexcept
            {
                if (count == 0) { value = 0; return true; }
                if (count > 64 || bitOffset_ + count > size_ * 8) { return false; }
                UInt64 result = 0;
                SizeType remaining = count;
                while (remaining > 0)
                {
                    const SizeType byteIndex = bitOffset_ >> 3;
                    const SizeType bitInByte = bitOffset_ & 7;
                    const SizeType available = 8 - bitInByte;
                    const SizeType take = (remaining < available) ? remaining : available;
                    const UInt32 chunk = (static_cast<UInt32>(data_[byteIndex])
                                          >> (available - take))
                                         & ((1u << take) - 1u);
                    result = (result << take) | chunk;
                    bitOffset_ += take;
                    remaining -= take;
                }
                value = result;
                return true;
            }

            /// <summary>读一位；越界返回 false。</summary>
            [[nodiscard]] bool ReadBit(bool& bit) noexcept
            {
                UInt64 value = 0;
                if (!ReadBits(1, value)) { return false; }
                bit = value != 0;
                return true;
            }

            /// <summary>当前位位置。</summary>
            [[nodiscard]] SizeType Position() const noexcept { return bitOffset_; }

        private:
            /// <summary>数据指针。</summary>
            const UInt8* data_ = nullptr;
            /// <summary>字节数。</summary>
            SizeType size_ = 0;
            /// <summary>当前位偏移。</summary>
            SizeType bitOffset_ = 0;
        };
    }  // namespace CodecDetail

    /// <summary>一阶差分编解码器。</summary>
    /// <remarks>
    /// 时序数据（传感器读数、时间戳、单调递增 ID）相邻值接近，差分后数值范围
    /// 大幅缩小，再交给 Gamma / Varint 编码能省很多空间。
    /// </remarks>
    class DeltaEncoding final
    {
    public:
        /// <summary>构造 <c>DeltaEncoding</c>：按参数初始化实例。</summary>
        DeltaEncoding() = delete;

        /// <summary>差分编码（首元素原样保留）。</summary>
        [[nodiscard]] static std::vector<Int64> Encode(const std::vector<Int64>& values)
        {
            std::vector<Int64> deltas;
            deltas.reserve(values.size());
            const SizeType valuesSize = values.size();
            for (SizeType i = 0; i < valuesSize; ++i)
            {
                deltas.push_back((i == 0) ? values[i] : (values[i] - values[i - 1]));
            }
            return deltas;
        }

        /// <summary>差分解码（前缀和）。</summary>
        [[nodiscard]] static std::vector<Int64> Decode(const std::vector<Int64>& deltas)
        {
            std::vector<Int64> values;
            values.reserve(deltas.size());
            Int64 current = 0;
            for (const Int64 delta : deltas)
            {
                current += delta;
                values.push_back(current);
            }
            return values;
        }
    };

    /// <summary>游程编码（RLE）：(count, byte) 对表示连续重复字节。</summary>
    class RleEncoding final
    {
    public:
        /// <summary>单段最大长度（count 用一个字节表示）。</summary>
        static constexpr SizeType MaximumRun = 255;

        /// <summary>构造 <c>RleEncoding</c>：按参数初始化实例。</summary>
        RleEncoding() = delete;

        /// <summary>编码。</summary>
        [[nodiscard]] static std::vector<UInt8> Encode(const std::vector<UInt8>& data)
        {
            std::vector<UInt8> output;
            SizeType i = 0;
            const SizeType dataSize = data.size();
            while (i < dataSize)
            {
                const UInt8 value = data[i];
                SizeType run = 1;
                while (i + run < data.size() && data[i + run] == value && run < MaximumRun)
                {
                    ++run;
                }
                output.push_back(static_cast<UInt8>(run));
                output.push_back(value);
                i += run;
            }
            return output;
        }

        /// <summary>解码。</summary>
        /// <remarks>
        /// 原实现逐字节 push_back。改为先算总长、resize 一次、每段用 memset
        /// 填充——游程本身就是同一字节的重复，memset 比循环快数倍。
        /// </remarks>
        [[nodiscard]] static std::vector<UInt8> Decode(const std::vector<UInt8>& pairs)
        {
            SizeType total = 0;
            for (SizeType i = 0; i + 1 < pairs.size(); i += 2)
            {
                total += pairs[i];
            }
            std::vector<UInt8> output(total);
            SizeType offset = 0;
            for (SizeType i = 0; i + 1 < pairs.size(); i += 2)
            {
                const SizeType count = pairs[i];
                if (count == 0) { continue; }
                std::memset(output.data() + offset, pairs[i + 1], count);
                offset += count;
            }
            return output;
        }
    };

    /// <summary>Elias gamma 位流编解码器。</summary>
    /// <remarks>
    /// v 的码长 = 2·floor(log2 v)+1，码字是 b 个 0、一个 1、再 b 位尾数。
    /// 合并后编码改成一次 <c>WriteBits(value | (1&lt;&lt;b), 2b+1)</c>：
    /// 因为 value 的最高位恒为 1，与分隔符 1 天然重合。
    /// </remarks>
    class GammaCoding final
    {
    public:
        /// <summary>构造 <c>GammaCoding</c>：按参数初始化实例。</summary>
        GammaCoding() = delete;

        /// <summary>编码一个正整数（0 返回空流）。</summary>
        [[nodiscard]] static std::vector<UInt8> Encode(UInt64 value)
        {
            std::vector<UInt8> stream;
            if (value == 0) { return stream; }
            const SizeType b = static_cast<SizeType>(
                63 - BitOperations::CountLeadingZeros(value));
            stream.reserve((2 * b + 1 + 7) / 8);
            CodecDetail::BitWriter writer(stream);
            writer.WriteBits(value | (1ull << b), 2 * b + 1);
            writer.Flush();
            return stream;
        }

        /// <summary>编码位数（不含字节填充）。</summary>
        [[nodiscard]] static SizeType BitLength(UInt64 value) noexcept
        {
            if (value == 0) { return 0; }
            const SizeType b = static_cast<SizeType>(
                63 - BitOperations::CountLeadingZeros(value));
            return 2 * b + 1;
        }

        /// <summary>批量编码：多个正整数写进同一条位流（无逐值字节对齐）。</summary>
        /// <remarks>
        /// 单值 <c>Encode</c> 每次都会 Flush 到字节边界，批量场景下既有填充浪费，
        /// 又要为每个值构造一个 vector。本重载共享一条位流，只在末尾补齐。
        /// </remarks>
        /// <returns>写入的位数（不含末尾补齐）。</returns>
        static SizeType EncodeAll(const std::vector<UInt64>& values,
                                   std::vector<UInt8>& output,
                                   SizeType* bitCount = nullptr)
        {
            output.clear();
            CodecDetail::BitWriter writer(output);
            for (const UInt64 value : values)
            {
                if (value == 0) { continue; }
                const SizeType b = static_cast<SizeType>(
                    63 - BitOperations::CountLeadingZeros(value));
                writer.WriteBits(value | (1ull << b), 2 * b + 1);
            }
            writer.Flush();
            const SizeType bits = writer.BitCount();
            if (bitCount != nullptr) { *bitCount = bits; }
            return bits;
        }

        /// <summary>批量解码 count 个正整数。</summary>
        [[nodiscard]] static bool DecodeAll(const UInt8* data, SizeType size,
                                             SizeType count,
                                             std::vector<UInt64>& values,
                                             SizeType* bitsConsumed = nullptr) noexcept
        {
            values.clear();
            if (bitsConsumed != nullptr) { *bitsConsumed = 0; }
            if (count == 0) { return size == 0; }
            CodecDetail::BitReader reader(data, size);
            values.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                UInt64 zeros = 0;
                for (;;)
                {
                    bool bit = false;
                    if (!reader.ReadBit(bit))
                    {
                        values.clear();
                        return false;
                    }
                    if (bit) { break; }
                    ++zeros;
                    if (zeros > 63)
                    {
                        values.clear();
                        return false;
                    }
                }
                UInt64 tail = 0;
                if (zeros > 0 && !reader.ReadBits(static_cast<SizeType>(zeros), tail))
                {
                    values.clear();
                    return false;
                }
                values.push_back((1ull << zeros) | tail);
            }
            if (bitsConsumed != nullptr) { *bitsConsumed = reader.Position(); }
            return true;
        }

        /// <summary>批量解码（vector 版本）。</summary>
        [[nodiscard]] static bool DecodeAll(const std::vector<UInt8>& bytes,
                                             SizeType count,
                                             std::vector<UInt64>& values,
                                             SizeType* bitsConsumed = nullptr) noexcept
        {
            return DecodeAll(bytes.data(), bytes.size(), count, values, bitsConsumed);
        }

        /// <summary>从位流解码（position 为位位置，跨调用保持）。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& stream,
                                          SizeType& position, UInt64& output) noexcept
        {
            CodecDetail::BitReader reader(stream.data(), stream.size());
            // 借用 reader 的偏移语义：先跳到 position 再读。
            SizeType skip = position;
            UInt64 scratch = 0;
            while (skip > 0)
            {
                const SizeType take = (skip < 64) ? skip : 64;
                if (!reader.ReadBits(take, scratch)) { return false; }
                skip -= take;
            }
            UInt64 zeros = 0;
            for (;;)
            {
                bool bit = false;
                if (!reader.ReadBit(bit)) { return false; }
                if (bit) { break; }
                ++zeros;
                if (zeros > 63) { return false; }   // 非法码：前导 0 过多
            }
            UInt64 tail = 0;
            if (zeros > 0 && !reader.ReadBits(static_cast<SizeType>(zeros), tail))
            {
                return false;
            }
            output = (1ull << zeros) | tail;
            position = reader.Position();
            return true;
        }
    };

    /// <summary>Golomb–Rice 编解码器（一元商 + k 位余数）。</summary>
    class GolombRice final
    {
    public:
        /// <summary>一元前缀允许的最大长度。</summary>
        static constexpr SizeType MaximumUnary = 1u << 24;

        /// <summary>构造 <c>GolombRice</c>：按参数初始化实例。</summary>
        GolombRice() = delete;

        /// <summary>有符号 zigzag 映射。</summary>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1)
                   ^ static_cast<UInt64>(value >> 63);
        }

        /// <summary>zigzag 逆映射。</summary>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (0ull - (value & 1ull)));
        }

        /// <summary>单个值的码长。</summary>
        [[nodiscard]] static SizeType BitLength(UInt64 value, UInt8 k) noexcept
        {
            return static_cast<SizeType>((value >> k) + 1u + k);
        }

        /// <summary>编码；k 非法或一元前缀过长返回 false。</summary>
        /// <remarks>
        /// 余数连同分隔 0 一次写入：<c>WriteBits(remainder, k+1)</c> 因为
        /// remainder &lt; 2^k，最高位天然是 0，正好充当分隔符。
        /// </remarks>
        [[nodiscard]] static bool Encode(const std::vector<UInt64>& values, UInt8 k,
                                          std::vector<UInt8>& output,
                                          SizeType* bitCount = nullptr)
        {
            output.clear();
            if (k > 63) { return false; }
            CodecDetail::BitWriter writer(output);
            const UInt64 lowMask = (k == 0) ? 0ull : ((1ull << k) - 1ull);
            for (const UInt64 value : values)
            {
                const UInt64 quotient = value >> k;
                if (quotient >= MaximumUnary)
                {
                    output.clear();
                    return false;
                }
                writer.WriteOnes(static_cast<SizeType>(quotient));
                writer.WriteBits(value & lowMask, static_cast<SizeType>(k) + 1);
            }
            writer.Flush();
            if (bitCount != nullptr) { *bitCount = writer.BitCount(); }
            return true;
        }

        /// <summary>解码 count 个值；数据不足或溢出返回 false。</summary>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                          SizeType count, UInt8 k,
                                          std::vector<UInt64>& values,
                                          SizeType* bitsConsumed = nullptr) noexcept
        {
            values.clear();
            if (bitsConsumed != nullptr) { *bitsConsumed = 0; }
            if (k > 63) { return false; }
            if (count == 0) { return size == 0; }
            CodecDetail::BitReader reader(data, size);
            values.reserve(count);
            const UInt64 lowMask = (k == 0) ? 0ull : ((1ull << k) - 1ull);
            for (SizeType index = 0; index < count; ++index)
            {
                SizeType quotient = 0;
                for (;;)
                {
                    bool bit = false;
                    if (!reader.ReadBit(bit))
                    {
                        values.clear();
                        return false;
                    }
                    if (!bit) { break; }
                    ++quotient;
                    if (quotient >= MaximumUnary)
                    {
                        values.clear();
                        return false;
                    }
                }
                UInt64 remainder = 0;
                if (k > 0 && !reader.ReadBits(k, remainder))
                {
                    values.clear();
                    return false;
                }
                values.push_back((static_cast<UInt64>(quotient) << k)
                                 | (remainder & lowMask));
            }
            if (bitsConsumed != nullptr) { *bitsConsumed = reader.Position(); }
            return true;
        }

        /// <summary>vector 版本解码。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& bytes,
                                          SizeType count, UInt8 k,
                                          std::vector<UInt64>& values,
                                          SizeType* bitsConsumed = nullptr) noexcept
        {
            return Decode(bytes.data(), bytes.size(), count, k, values, bitsConsumed);
        }
        public:
        /// <summary>把无符号整数序列按参数 k 编码为字节串。</summary>
        /// <param name="values">非负整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">余数位宽，范围 0..31（越界截断到 [0,31]）。</param>
        /// <returns>位打包后的字节串；空序列返回空串。</returns>
        [[nodiscard]] static String Encode(const UInt32* values, SizeType count,
                                            UInt32 k)
        {
            BitWriterPack writer;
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
            BitReaderSource reader(stream);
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

    /// <summary>Elias-Fano 编码的单调递增序列。</summary>
    /// <remarks>
    /// 每个数拆成高位 h_i = v_i &gt;&gt; l 与低位 v_i &amp; (2^l−1)。高位用差分
    /// 一元串（第 i 个 1 之前有 h_i 个 0），低位定长 l 位。
    ///
    /// 原实现把高位串存进 <c>vector&lt;UInt8&gt;</c>，每个字节只放 1 位——
    /// 空间是理论值的 8 倍，解码也要逐字节遍历。这里改为真正的位压缩
    /// （<c>vector&lt;UInt64&gt;</c>），并提供每 64 元素一个锚点，使 <c>At()</c>
    /// 从「每次全量解码」变成 O(1) 位扫描。
    /// </remarks>
    class EliasFano final
    {
    public:
        /// <summary>从严格递增序列构造。</summary>
        explicit EliasFano(const UInt64* values, SizeType count)
        {
            if (count == 0 || values == nullptr) { return; }
            count_ = count;
            const UInt64 maximum = values[count - 1];
            const UInt64 universe = maximum + 1;
            const UInt64 quotient = universe / count;
            UInt32 lowBits = 0;
            UInt64 temp = quotient;
            while (temp > 1)
            {
                temp >>= 1;
                ++lowBits;
            }
            lowBits_ = lowBits;

            const UInt64 lastHigh = values[count - 1] >> lowBits;
            const SizeType highBits = static_cast<SizeType>(lastHigh + count);
            highWords_.assign((highBits + 63) / 64, 0ull);
            highBitCount_ = highBits;

            // 低位同样位打包：l 位/值紧密排列（原实现每值占一个 UInt64，
            // l=3 时浪费 21 倍空间）。低位用 LSB-first，与高位串的 MSB-first
            // 各取方便。
            lowWords_.assign((static_cast<SizeType>(count) * lowBits + 63) / 64, 0ull);
            anchors_.reserve(count / 64 + 1);
            const UInt64 lowMask = (lowBits == 0) ? 0ull : ((1ull << lowBits) - 1ull);
            SizeType position = 0;
            UInt64 previousHigh = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 high = values[i] >> lowBits;
                position += static_cast<SizeType>(high - previousHigh);
                if ((i & 63) == 0) { anchors_.push_back(position); }
                highWords_[position >> 6] |= (1ull << (63 - (position & 63)));
                ++position;
                previousHigh = high;
                if (lowBits != 0)
                {
                    const SizeType bitPosition = i * lowBits;
                    const SizeType wordIndex = bitPosition >> 6;
                    const SizeType offset = bitPosition & 63;
                    const UInt64 low = values[i] & lowMask;
                    lowWords_[wordIndex] |= low << offset;
                    if (offset + lowBits > 64 && wordIndex + 1 < lowWords_.size())
                    {
                        lowWords_[wordIndex + 1] |= low >> (64 - offset);
                    }
                }
            }
            bitLength_ = static_cast<UInt64>(highBits)
                         + static_cast<UInt64>(count) * lowBits;
        }

        /// <summary>理论编码位数。</summary>
        [[nodiscard]] UInt64 BitLength() const noexcept { return bitLength_; }
        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
        /// <summary>低位位数。</summary>
        [[nodiscard]] UInt32 LowBits() const noexcept { return lowBits_; }
        /// <summary>实际占用字节数（高位字 + 低位字）。</summary>
        [[nodiscard]] SizeType StorageBytes() const noexcept
        {
            return (highWords_.size() + lowWords_.size() + anchors_.size())
                   * sizeof(UInt64);
        }

        /// <summary>解码出完整序列。</summary>
        [[nodiscard]] std::vector<UInt64> Decode() const
        {
            std::vector<UInt64> result;
            result.reserve(count_);
            UInt64 high = 0;
            SizeType lowIndex = 0;
            for (SizeType position = 0; position < highBitCount_ && lowIndex < count_;
                 ++position)
            {
                const UInt64 word = highWords_[position >> 6];
                if (((word >> (63 - (position & 63))) & 1ull) == 0)
                {
                    ++high;
                }
                else
                {
                    result.push_back((high << lowBits_) | GetLow(lowIndex++));
                }
            }
            return result;
        }

        /// <summary>取第 index 个元素（锚点 + 位扫描，O(1) 摊销）。</summary>
        [[nodiscard]] UInt64 At(SizeType index) const noexcept
        {
            if (index >= count_) { return 0; }
            // anchors_[k] 是第 k·64 个元素的 1 的位位置；第 i 个 1 的位置为
            // h_i + i，因此 h_i = position − i。
            SizeType position = anchors_[index >> 6];
            SizeType skip = index & 63;
            while (skip > 0)
            {
                position = NextSetBit(position + 1);
                if (position == NoPosition) { return 0; }
                --skip;
            }
            return ((static_cast<UInt64>(position) - index) << lowBits_) | GetLow(index);
        }

    private:
        /// <summary>取第 index 个低位值。</summary>
        [[nodiscard]] UInt64 GetLow(SizeType index) const noexcept
        {
            if (lowBits_ == 0) { return 0; }
            const SizeType bitPosition = index * lowBits_;
            const SizeType wordIndex = bitPosition >> 6;
            const SizeType offset = bitPosition & 63;
            UInt64 value = lowWords_[wordIndex] >> offset;
            if (offset + lowBits_ > 64 && wordIndex + 1 < lowWords_.size())
            {
                value |= lowWords_[wordIndex + 1] << (64 - offset);
            }
            const UInt64 lowMask = (1ull << lowBits_) - 1ull;
            return value & lowMask;
        }

        /// <summary>未找到位的返回值。</summary>
        static constexpr SizeType NoPosition = static_cast<SizeType>(-1);

        /// <summary>返回 from 之后（含）第一个 1 的位位置。</summary>
        [[nodiscard]] SizeType NextSetBit(SizeType from) const noexcept
        {
            SizeType wordIndex = from >> 6;
            if (wordIndex >= highWords_.size()) { return NoPosition; }
            // MSB 优先：from 之前的位在字的高位，用右移掩码清掉它们。
            // （左移会把 from 之后的位也挪走，位置就算错了。）
            UInt64 word = highWords_[wordIndex];
            const SizeType offset = from & 63;
            if (offset != 0) { word &= (~0ull >> offset); }
            while (word == 0)
            {
                ++wordIndex;
                if (wordIndex >= highWords_.size()) { return NoPosition; }
                word = highWords_[wordIndex];
            }
            return wordIndex * 64
                   + static_cast<SizeType>(BitOperations::CountLeadingZeros(word));
        }

        /// <summary>低位位数。</summary>
        UInt32 lowBits_ = 0;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;
        /// <summary>高位位串（MSB 优先，差分一元）。</summary>
        std::vector<UInt64> highWords_;
        /// <summary>高位位串有效位数。</summary>
        SizeType highBitCount_ = 0;
        /// <summary>低位位打包（LSB-first，每值 lowBits_ 位）。</summary>
        std::vector<UInt64> lowWords_;
        /// <summary>总位数。</summary>
        UInt64 bitLength_ = 0;
        /// <summary>每 64 个元素一个 1 的位位置。</summary>
        std::vector<SizeType> anchors_;
    };

    /// <summary>Simple-8b：把 60 位以内的整数序列压进 64 位字。</summary>
    class Simple8b final
    {
    public:
        /// <summary>有效 selector 数量（0..13）。</summary>
        static constexpr UInt32 SelectorCount = 14;
        /// <summary>单值上限（60 位）。</summary>
        static constexpr UInt64 MaximumValue = (static_cast<UInt64>(1) << 60) - 1;

        /// <summary>构造 <c>Simple8b</c>：按参数初始化实例。</summary>
        Simple8b() = delete;

        /// <summary>selector 对应的槽位数。</summary>
        [[nodiscard]] static constexpr UInt32 SlotCount(UInt32 selector) noexcept
        {
            return selector < 16 ? SlotCounts[selector] : 0;
        }

        /// <summary>selector 对应的每槽位宽。</summary>
        [[nodiscard]] static constexpr UInt32 BitWidth(UInt32 selector) noexcept
        {
            return selector < 16 ? BitWidths[selector] : 0;
        }

        /// <summary>把一个整数序列编码为 64 位字。</summary>
        [[nodiscard]] static bool Encode(const std::vector<UInt64>& values,
                                          std::vector<UInt64>& words)
        {
            words.clear();
            const SizeType count = values.size();
            for (SizeType i = 0; i < count; ++i)
            {
                if (values[i] > MaximumValue) { return false; }
            }
            words.reserve(count / 4 + 1);
            SizeType index = 0;
            while (index < count)
            {
                const SizeType remaining = count - index;
                UInt32 selector = SelectorCount;
                while (selector > 0)
                {
                    --selector;
                    const UInt32 slots = SlotCounts[selector];
                    if (slots > remaining) { continue; }
                    const UInt32 width = BitWidths[selector];
                    const UInt64 limit = static_cast<UInt64>(1) << width;
                    bool fits = true;
                    for (UInt32 slot = 0; slot < slots; ++slot)
                    {
                        if (values[index + slot] >= limit)
                        {
                            fits = false;
                            break;
                        }
                    }
                    if (fits) { break; }
                    if (selector == 0)
                    {
                        words.clear();
                        return false;
                    }
                }
                const UInt32 slots = SlotCounts[selector];
                const UInt32 width = BitWidths[selector];
                UInt64 payload = 0;
                for (UInt32 slot = 0; slot < slots; ++slot)
                {
                    payload |= values[index + slot] << (slot * width);
                }
                words.push_back((static_cast<UInt64>(selector) << 60) | payload);
                index += slots;
            }
            return true;
        }

        /// <summary>解码指定数量的值。</summary>
        [[nodiscard]] static bool Decode(const UInt64* words, SizeType wordCount,
                                          SizeType valueCount,
                                          std::vector<UInt64>& values)
        {
            values.clear();
            values.reserve(valueCount);
            SizeType produced = 0;
            for (SizeType i = 0; i < wordCount && produced < valueCount; ++i)
            {
                const UInt64 raw = words[i];
                const UInt32 selector = static_cast<UInt32>(raw >> 60);
                const UInt32 slots = SlotCount(selector);
                const UInt32 width = BitWidth(selector);
                if (slots == 0) { values.clear(); return false; }
                const UInt64 mask = (static_cast<UInt64>(1) << width) - 1ull;
                for (UInt32 slot = 0; slot < slots && produced < valueCount; ++slot)
                {
                    values.push_back((raw >> (slot * width)) & mask);
                    ++produced;
                }
            }
            if (produced != valueCount)
            {
                values.clear();
                return false;
            }
            return true;
        }

        /// <summary>解码指定数量的值（vector 版本）。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt64>& words,
                                          SizeType valueCount,
                                          std::vector<UInt64>& values)
        {
            return Decode(words.data(), words.size(), valueCount, values);
        }

    private:
        /// <summary>各 selector 的槽位数；14、15 为保留。</summary>
        inline static constexpr UInt32 SlotCounts[16] = {
            1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 15, 20, 30, 60, 0, 0};

        /// <summary>各 selector 的每槽位宽；14、15 为保留。</summary>
        inline static constexpr UInt32 BitWidths[16] = {
            60, 30, 20, 15, 12, 10, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0};
    };

    /// <summary>Stream VByte：按 4 个整数一组的分组变长整数编码。</summary>
    class StreamVByte final
    {
    public:
        /// <summary>构造 <c>StreamVByte</c>：按参数初始化实例。</summary>
        StreamVByte() = delete;

        /// <summary>单个整数占用的字节数（1..4）。</summary>
        [[nodiscard]] static SizeType BytesFor(UInt32 value) noexcept
        {
            if (value < (1u << 8)) { return 1; }
            if (value < (1u << 16)) { return 2; }
            if (value < (1u << 24)) { return 3; }
            return 4;
        }

        /// <summary>编码后的总字节数。</summary>
        [[nodiscard]] static SizeType EncodedSize(
            const std::vector<UInt32>& values) noexcept
        {
            const SizeType groups = (values.size() + 3) / 4;
            SizeType total = groups;
            for (const UInt32 value : values) { total += BytesFor(value); }
            return total;
        }

        /// <summary>编码（控制字节区 + 数据区）。</summary>
        [[nodiscard]] static std::vector<UInt8> Encode(
            const std::vector<UInt32>& values)
        {
            const SizeType count = values.size();
            const SizeType groups = (count + 3) / 4;
            std::vector<UInt8> output;
            output.reserve(EncodedSize(values));
            // 控制字节区：每项 2 bit 表示「字节数 − 1」。
            for (SizeType group = 0; group < groups; ++group)
            {
                UInt8 control = 0;
                const SizeType base = group * 4;
                for (SizeType slot = 0; slot < 4; ++slot)
                {
                    const SizeType index = base + slot;
                    if (index >= count) { break; }
                    control = static_cast<UInt8>(
                        control | ((BytesFor(values[index]) - 1) << (slot * 2)));
                }
                output.push_back(control);
            }
            // 数据区：小端截断。
            for (const UInt32 value : values)
            {
                const SizeType bytes = BytesFor(value);
                for (SizeType index = 0; index < bytes; ++index)
                {
                    output.push_back(static_cast<UInt8>((value >> (8 * index)) & 0xFF));
                }
            }
            return output;
        }

        /// <summary>解码 count 个元素；数据不足或控制位与数据不符返回 false。</summary>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                          SizeType count,
                                          std::vector<UInt32>& values) noexcept
        {
            values.clear();
            if (count == 0) { return size == 0; }
            const SizeType groups = (count + 3) / 4;
            if (size < groups) { return false; }
            values.reserve(count);
            SizeType offset = groups;
            for (SizeType group = 0; group < groups; ++group)
            {
                const UInt8 control = data[group];
                const SizeType base = group * 4;
                for (SizeType slot = 0; slot < 4; ++slot)
                {
                    const SizeType index = base + slot;
                    if (index >= count) { break; }
                    const SizeType bytes = ((control >> (slot * 2)) & 0x03) + 1;
                    if (size - offset < bytes)
                    {
                        values.clear();
                        return false;
                    }
                    UInt32 value = 0;
                    for (SizeType byte = 0; byte < bytes; ++byte)
                    {
                        value |= static_cast<UInt32>(data[offset + byte]) << (8 * byte);
                    }
                    offset += bytes;
                    values.push_back(value);
                }
            }
            if (offset != size)
            {
                values.clear();
                return false;
            }
            return true;
        }

        /// <summary>vector 版本。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& bytes,
                                          SizeType count,
                                          std::vector<UInt32>& values) noexcept
        {
            return Decode(bytes.data(), bytes.size(), count, values);
        }
    };
}  // namespace ASL::Compression
