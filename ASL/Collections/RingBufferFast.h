// ============================================================================
//  ASL/Collections/RingBufferFast.h
//  2 的幂容量字节环形缓冲：掩码取模、零分配、批量入队/出队视图
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  串口/管道读取与网络流拼接常用定长环形缓冲暂存未消费字节。用取模运算
//  维护读写指针会在每次索引时产生除法指令；本文件要求容量为 2 的幂，
//  以位与掩码替代取模，支持批量写入（返回实际写入量）、批量消费与
//  连续可读视图（跨尾回绕时给出第一段，调用方循环读取）。
// ============================================================================
#ifndef ASL_COLLECTIONS_RINGBUFFERFAST_H
#define ASL_COLLECTIONS_RINGBUFFERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Collections
{
    /// <summary>基于调用方提供的 2 的幂容量字节缓冲的环形队列。</summary>
    class RingBufferFast final
    {
    public:
        /// <summary>构造空环形缓冲（未绑定存储）。</summary>
        RingBufferFast() noexcept = default;

        /// <summary>绑定外部存储并复位读写指针。</summary>
        /// <param name="storage">外部字节数组，长度必须为 2 的幂且非 0。</param>
        /// <param name="capacity">字节容量。</param>
        /// <returns>容量合法并绑定成功返回 true；否则保持原有状态返回 false。</returns>
        [[nodiscard]] bool Bind(UInt8* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0 || (capacity & (capacity - 1)) != 0)
            {
                return false;
            }
            storage_ = storage;
            mask_ = capacity - 1;
            head_ = 0;
            count_ = 0;
            return true;
        }

        /// <summary>清空队列但保留外部存储绑定。</summary>
        void Clear() noexcept
        {
            head_ = 0;
            count_ = 0;
        }

        /// <summary>当前已存字节数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>绑定容量。</summary>
        /// <returns>容量字节数；未绑定时为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return storage_ == nullptr ? 0 : mask_ + 1;
        }

        /// <summary>队列是否为空。</summary>
        /// <returns>无字节返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count_ == 0; }

        /// <summary>队列是否已满。</summary>
        /// <returns>已存字节等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return storage_ != nullptr && count_ == mask_ + 1;
        }

        /// <summary>从队尾写入单个字节。</summary>
        /// <param name="value">待写入字节。</param>
        /// <returns>成功返回 true；未绑定或已满返回 false。</returns>
        [[nodiscard]] bool PushBack(UInt8 value) noexcept
        {
            if (storage_ == nullptr || count_ == mask_ + 1) { return false; }
            storage_[(head_ + count_) & mask_] = value;
            ++count_;
            return true;
        }

        /// <summary>从队尾批量写入字节，写满即止。</summary>
        /// <param name="bytes">待写入字节视图。</param>
        /// <returns>实际写入的字节数（0 到 min(bytes.Length(), 剩余容量)）。</returns>
        SizeType PushBack(StringView bytes) noexcept
        {
            if (storage_ == nullptr) { return 0; }
            SizeType written = 0;
            while (written < bytes.Length() && count_ < mask_ + 1)
            {
                storage_[(head_ + count_) & mask_] =
                    static_cast<UInt8>(bytes[written]);
                ++count_;
                ++written;
            }
            return written;
        }

        /// <summary>弹出队首单个字节。</summary>
        /// <param name="value">成功时写入字节；失败保持不变。</param>
        /// <returns>成功返回 true；空队列或未绑定返回 false。</returns>
        [[nodiscard]] bool PopFront(UInt8& value) noexcept
        {
            if (storage_ == nullptr || count_ == 0) { return false; }
            value = storage_[head_];
            head_ = (head_ + 1) & mask_;
            --count_;
            return true;
        }

        /// <summary>获取队首连续可读片段（不跨回绕点）。</summary>
        /// <returns>连续可读字节视图；空队列或未绑定返回空视图。</returns>
        [[nodiscard]] StringView FrontContiguous() const noexcept
        {
            if (storage_ == nullptr || count_ == 0) { return StringView(); }
            const SizeType untilEnd = (mask_ + 1) - head_;
            const SizeType size = count_ < untilEnd ? count_ : untilEnd;
            return StringView(reinterpret_cast<const char*>(storage_ + head_), size);
        }

        /// <summary>从队首消费指定字节数。</summary>
        /// <param name="count">消费字节数；超过当前长度时全部消费。</param>
        /// <returns>实际消费的字节数。</returns>
        SizeType Consume(SizeType count) noexcept
        {
            if (count > count_) { count = count_; }
            head_ = (head_ + count) & mask_;
            count_ -= count;
            return count;
        }

    private:
        UInt8* storage_ = nullptr;
        SizeType mask_ = 0;
        SizeType head_ = 0;
        SizeType count_ = 0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_RINGBUFFERFAST_H
