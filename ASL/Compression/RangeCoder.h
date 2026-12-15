#pragma once

// ============================================================================
//  ASL/Compression/RangeCoder.h
//  自适应 order-0 算术编码器（Fenwick 频率树 + E1/E2/E3 重归一化）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  rANS 用静态频率表，Huffman 受整数码长限制；算术编码可以在**不知道全局统计**
//  的情况下边读边更新频率，对短消息、流式数据、局部分布变化更友好。本模块用
//  32 位 low/high + 待定比特的标准区间编码，频率模型用 Fenwick 树维护，
//  编码/解码各 O(log 256)/符号，并周期性把总频率减半以保持精度。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 初始 256 个符号频率均为 1；每编码一个符号频率 +1，总频率超过 32768 时
//    全部执行 freq=(freq+1)/2（保持 ≥1），编码端与解码端严格同步；
//  * E1/E2/E3 重归一化使用标准半区/四分区判断，pending 位处理下溢；
//  * Fenwick 树同时提供 Prefix(symbol) 与 Find(value)，避免每次 O(256) 扫描；
//  * 输出按 MSB 优先写比特，末尾补 0；解码读到末尾后按 0 继续（算术编码本身
//    不携带长度，调用方必须提供原始长度）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 空输入编码为 0 字节，Decode(0, 0) 成功；
//  * 解码需要原始长度；截断输入会得到确定但无意义的结果，不报错；
//  * 频率表不写入码流，编码端与解码端都从“全部 1”开始同步自适应。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <vector>

namespace ASL::Compression
{
    /// <summary>自适应 order-0 频率模型。</summary>
    class AdaptiveByteModel final
    {
    private:
        /// <summary>Fenwick 树（1 基，索引 1..256）。</summary>
        std::array<UInt32, 257> tree_{};
        /// <summary>每个符号的频率。</summary>
        std::array<UInt32, 256> frequency_{};
        /// <summary>总频率。</summary>
        UInt32 total_ = 0;
        /// <summary>触发减半的总频率上限。</summary>
        static constexpr UInt32 MaximumTotal = 1u << 15;

        /// <summary>Fenwick 单点增加。</summary>
        void Add(UInt32 symbol, UInt32 delta) noexcept
        {
            for (UInt32 index = symbol + 1; index <= 256; index += index & (~index + 1))
            {
                tree_[index] += delta;
            }
        }

        /// <summary>按当前 frequency_ 重建树。</summary>
        void Rebuild() noexcept
        {
            tree_.fill(0);
            total_ = 0;
            for (UInt32 symbol = 0; symbol < 256; ++symbol)
            {
                Add(symbol, frequency_[symbol]);
                total_ += frequency_[symbol];
            }
        }

    public:
        /// <summary>构造 <c>AdaptiveByteModel</c>：按参数初始化实例。</summary>
        AdaptiveByteModel() { Reset(); }

        /// <summary>恢复为全部频率 1。</summary>
        void Reset() noexcept
        {
            frequency_.fill(1);
            Rebuild();
        }

        /// <summary>总频率。</summary>
        /// <returns>当前所有符号频率之和。</returns>
        [[nodiscard]] UInt32 Total() const noexcept { return total_; }

        /// <summary>单符号频率。</summary>
        /// <param name="symbol">符号。</param>
        /// <returns>频率，恒 ≥1。</returns>
        [[nodiscard]] UInt32 Frequency(UInt32 symbol) const noexcept
        {
            return frequency_[symbol];
        }

        /// <summary>符号之前的累积频率。</summary>
        /// <param name="symbol">符号。</param>
        /// <returns>sum(freq[0..symbol))。</returns>
        [[nodiscard]] UInt32 Prefix(UInt32 symbol) const noexcept
        {
            UInt32 sum = 0;
            for (UInt32 index = symbol; index > 0; index -= index & (~index + 1))
            {
                sum += tree_[index];
            }
            return sum;
        }

        /// <summary>由累积值反查符号。</summary>
        /// <param name="value">[0, Total()) 内的值。</param>
        /// <returns>对应的符号。</returns>
        [[nodiscard]] UInt32 Find(UInt32 value) const noexcept
        {
            UInt32 index = 0;
            for (UInt32 bit = 256; bit != 0; bit >>= 1)
            {
                const UInt32 next = index + bit;
                if (next <= 256 && tree_[next] <= value)
                {
                    index = next;
                    value -= tree_[next];
                }
            }
            return (index < 256) ? index : 255;
        }

        /// <summary>编码/解码一个符号后更新模型。</summary>
        /// <param name="symbol">刚处理的符号。</param>
        void Update(UInt32 symbol) noexcept
        {
            ++frequency_[symbol];
            ++total_;
            Add(symbol, 1);
            if (total_ > MaximumTotal)
            {
                for (UInt32& value : frequency_) { value = (value + 1) >> 1; }
                Rebuild();
            }
        }
    };

    /// <summary>自适应算术编码器。</summary>
    class RangeCoder final
    {
    private:
        /// <summary>32 位上限。</summary>
        static constexpr UInt64 Top = 0xFFFFFFFFull;
        /// <summary>半区。</summary>
        static constexpr UInt64 Half = 0x80000000ull;
        /// <summary>四分之一。</summary>
        static constexpr UInt64 FirstQuarter = 0x40000000ull;
        /// <summary>四分之三。</summary>
        static constexpr UInt64 ThirdQuarter = 0xC0000000ull;

        /// <summary>MSB 优先位写入器。</summary>
        class BitWriter final
        {
        private:
            std::vector<UInt8> bytes_;
            UInt8 current_ = 0;
            UInt32 bitCount_ = 0;

        public:
            /// <summary>写一位。</summary>
            void Write(UInt32 bit)
            {
                current_ = static_cast<UInt8>((current_ << 1) | (bit & 1u));
                if (++bitCount_ == 8)
                {
                    bytes_.push_back(current_);
                    current_ = 0;
                    bitCount_ = 0;
                }
            }

            /// <summary>补零收尾并取走字节。</summary>
            std::vector<UInt8> Finish()
            {
                if (bitCount_ != 0)
                {
                    current_ = static_cast<UInt8>(current_ << (8 - bitCount_));
                    bytes_.push_back(current_);
                }
                return std::move(bytes_);
            }
        };

        /// <summary>MSB 优先位读取器（越界返回 0）。</summary>
        class BitReader final
        {
        private:
            const UInt8* data_;
            SizeType size_;
            SizeType byte_ = 0;
            UInt32 bit_ = 0;

        public:
            /// <summary>绑定输入。</summary>
            BitReader(const UInt8* data, SizeType size) noexcept : data_(data), size_(size) {}

            /// <summary>读一位。</summary>
            UInt32 Read() noexcept
            {
                if (data_ == nullptr || byte_ >= size_) { return 0; }
                const UInt32 value = (data_[byte_] >> (7 - bit_)) & 1u;
                if (++bit_ == 8) { bit_ = 0; ++byte_; }
                return value;
            }
        };

        /// <summary>输出 pending 位。</summary>
        static void FlushPending(BitWriter& writer, UInt32 bit, UInt32& pending)
        {
            for (UInt32 i = 0; i < pending; ++i) { writer.Write(bit); }
            pending = 0;
        }

    public:
        /// <summary>构造 <c>RangeCoder</c>：按参数初始化实例。</summary>
        RangeCoder() = delete;

        /// <summary>编码一段字节。</summary>
        /// <param name="data">输入。</param>
        /// <param name="size">字节数。</param>
        /// <returns>算术编码码流；空输入返回空。</returns>
        [[nodiscard]] static std::vector<UInt8> Encode(const UInt8* data, SizeType size)
        {
            if (data == nullptr || size == 0) { return std::vector<UInt8>(); }
            AdaptiveByteModel model;
            BitWriter writer;
            UInt64 low = 0;
            UInt64 high = Top;
            UInt32 pending = 0;

            for (SizeType i = 0; i < size; ++i)
            {
                const UInt32 symbol = data[i];
                const UInt32 cumulative = model.Prefix(symbol);
                const UInt32 frequency = model.Frequency(symbol);
                const UInt32 total = model.Total();
                const UInt64 range = high - low + 1;
                high = low + range * (cumulative + frequency) / total - 1;
                low = low + range * cumulative / total;

                for (;;)
                {
                    if (high < Half)
                    {
                        writer.Write(0);
                        FlushPending(writer, 1, pending);
                    }
                    else if (low >= Half)
                    {
                        writer.Write(1);
                        FlushPending(writer, 0, pending);
                        low -= Half;
                        high -= Half;
                    }
                    else if (low >= FirstQuarter && high < ThirdQuarter)
                    {
                        ++pending;
                        low -= FirstQuarter;
                        high -= FirstQuarter;
                    }
                    else
                    {
                        break;
                    }
                    low = (low << 1) & Top;
                    high = ((high << 1) | 1) & Top;
                }
                model.Update(symbol);
            }

            ++pending;
            if (low < FirstQuarter)
            {
                writer.Write(0);
                FlushPending(writer, 1, pending);
            }
            else
            {
                writer.Write(1);
                FlushPending(writer, 0, pending);
            }
            return writer.Finish();
        }

        /// <summary>解码。</summary>
        /// <param name="data">码流。</param>
        /// <param name="size">码流字节数。</param>
        /// <param name="outputSize">原始字节数。</param>
        /// <param name="output">输出。</param>
        /// <returns>成功返回 true（算术编码无法从码流判断截断）。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         SizeType outputSize,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (outputSize == 0) { return true; }
            output.reserve(outputSize);
            AdaptiveByteModel model;
            BitReader reader(data, size);
            UInt64 low = 0;
            UInt64 high = Top;
            UInt64 code = 0;
            for (UInt32 i = 0; i < 32; ++i)
            {
                code = ((code << 1) | reader.Read()) & Top;
            }

            for (SizeType i = 0; i < outputSize; ++i)
            {
                const UInt32 total = model.Total();
                const UInt64 range = high - low + 1;
                const UInt32 value = static_cast<UInt32>(
                    ((code - low + 1) * total - 1) / range);
                const UInt32 symbol = model.Find(value);
                const UInt32 cumulative = model.Prefix(symbol);
                const UInt32 frequency = model.Frequency(symbol);
                output.push_back(static_cast<UInt8>(symbol));
                high = low + range * (cumulative + frequency) / total - 1;
                low = low + range * cumulative / total;

                for (;;)
                {
                    if (high < Half)
                    {
                    }
                    else if (low >= Half)
                    {
                        code -= Half;
                        low -= Half;
                        high -= Half;
                    }
                    else if (low >= FirstQuarter && high < ThirdQuarter)
                    {
                        code -= FirstQuarter;
                        low -= FirstQuarter;
                        high -= FirstQuarter;
                    }
                    else
                    {
                        break;
                    }
                    low = (low << 1) & Top;
                    high = ((high << 1) | 1) & Top;
                    code = ((code << 1) | reader.Read()) & Top;
                }
                model.Update(symbol);
            }
            return true;
        }
    };
}  // namespace ASL::Compression
