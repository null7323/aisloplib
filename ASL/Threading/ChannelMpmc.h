#pragma once

// ============================================================================
//  ASL/Threading/ChannelMpmc.h
//  MPMC 有界环形通道：多生产者多消费者的 FIFO（单线程语义模型）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/BoundedQueue 是队列容器；本文件提供"通道"语义（Send/Recv
//  明确失败原因），与 Go channel / Rust mpsc 的接口习惯一致。真实并发需
//  原子/条件变量，本文件先建模语义，可用 Python 对拍。
//
//  实现要点
//  * Send 满返回 false（不阻塞、不覆盖）；
//  * Recv 空返回 false；
//  * 环形缓冲 head/size。
//
//  边界
//  --------------------------------------------------------------------------
//  capacity>=1。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Threading
{
    /// <summary>有界 MPMC 通道。</summary>
    class ChannelMpmc final
    {
    private:
        /// <summary>缓冲。</summary>
        std::vector<Int64> buffer_;
        /// <summary>容量。</summary>
        SizeType capacity_ = 1;
        /// <summary>头。</summary>
        SizeType head_ = 0;
        /// <summary>元素数。</summary>
        SizeType size_ = 0;

    public:
        /// <summary>构造通道。</summary>
        /// <param name="capacity">容量。</param>
        explicit ChannelMpmc(SizeType capacity)
            : buffer_(capacity < 1 ? 1 : capacity, 0)
            , capacity_(capacity < 1 ? 1 : capacity)
        {
        }

        /// <summary>发送。</summary>
        /// <param name="value">值。</param>
        /// <returns>成功返回 true；满返回 false。</returns>
        bool Send(Int64 value)
        {
            if (size_ >= capacity_) { return false; }
            buffer_[(head_ + size_) % capacity_] = value;
            ++size_;
            return true;
        }

        /// <summary>接收。</summary>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true；空返回 false。</returns>
        bool Recv(Int64& output)
        {
            if (size_ == 0) { return false; }
            output = buffer_[head_];
            head_ = (head_ + 1) % capacity_;
            --size_;
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }
        /// <summary>是否为空。</summary>
        [[nodiscard]] bool Empty() const noexcept { return size_ == 0; }
    };
}  // namespace ASL::Threading
