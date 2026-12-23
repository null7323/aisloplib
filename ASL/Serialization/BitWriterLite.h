// ASL/Serialization/BitWriterLite.h
// 低位优先位写入器
#ifndef ASL_SERIALIZATION_BITWRITERLITE_H
#define ASL_SERIALIZATION_BITWRITERLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>低位优先位写入器工具。</summary>
    class BitWriterLite final
    {
    public:
        /// <summary>构造绑定到缓冲区的位写入器。</summary>
        /// <param name="buffer">输出字节缓冲区。</param>
        /// <param name="capacity">缓冲区字节容量。</param>
        BitWriterLite(UInt8* buffer, SizeType capacity) noexcept
            : buffer_(buffer), capacity_(capacity)
        {
        }
        /// <summary>写入低 bits 位（低位优先装入字节流）。</summary>
        /// <param name="value">取值来源。</param>
        /// <param name="bits">写入位数（0-32）。</param>
        /// <returns>成功返回 true；位宽越界或容量不足返回 false。</returns>
        [[nodiscard]] bool PutBits(UInt32 value, UInt8 bits) noexcept
        {
            if (bits > 32 || buffer_ == nullptr) { overflow_ = true; return false; }
            if (bitCount_ + bits > capacity_ * 8u) { overflow_ = true; return false; }
            for (UInt8 i = 0; i < bits; ++i)
            {
                const SizeType position = bitCount_ + i;
                const UInt8 mask = static_cast<UInt8>(1u << (position & 7u));
                if (((value >> i) & 1u) != 0) { buffer_[position >> 3] |= mask; }
                else { buffer_[position >> 3] = static_cast<UInt8>(buffer_[position >> 3] & static_cast<UInt8>(~mask)); }
            }
            bitCount_ += bits;
            return true;
        }
        /// <summary>写入一个完整字节。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool PutByte(UInt8 value) noexcept
        {
            return PutBits(value, 8);
        }
        /// <summary>返回已写入的位数。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept { return bitCount_; }
        /// <summary>返回已占用的完整及部分字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType ByteCount() const noexcept { return (bitCount_ + 7u) / 8u; }
        /// <summary>是否存在越界写入尝试。</summary>
        /// <returns>发生过溢出返回 true。</returns>
        [[nodiscard]] bool IsOverflow() const noexcept { return overflow_; }
        /// <summary>重置写入位置与溢出标记（不清空缓冲区）。</summary>
        /// <returns>无返回值。</returns>
        void Reset() noexcept
        {
            bitCount_ = 0;
            overflow_ = false;
        }
    private:
        UInt8* buffer_;
        SizeType capacity_;
        SizeType bitCount_ = 0;
        bool overflow_ = false;
    };
}
#endif  // ASL_SERIALIZATION_BITWRITERLITE_H
