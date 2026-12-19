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
#ifndef ASL_COMPRESSION_BITSTREAMFAST_H
#define ASL_COMPRESSION_BITSTREAMFAST_H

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

#endif  // ASL_COMPRESSION_BITSTREAMFAST_H
