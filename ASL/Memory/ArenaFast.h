// ============================================================================
//  ASL/Memory/ArenaFast.h
//  外部存储绑定的线性竞技场分配器：对齐指针 bump + 快照回退 + 零释放
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解析器、批处理与编译器前端常需要在一次任务内分配大量小对象，任务结束
//  统一释放。通用堆分配逐次调用 malloc/free 不仅开销高，还会带碎片与异常
//  路径。本文件在调用方提供的一块连续缓冲上以指针对齐递增分配，支持
//  任意 2 的幂对齐、快照回退（Mark/Rewind）与整块重置，全程零额外分配。
// ============================================================================
#ifndef ASL_MEMORY_ARENAAST_H
#define ASL_MEMORY_ARENAAST_H

#include "../Core/Types.h"

#include <cstddef>
#include <cstdint>

namespace ASL::Memory
{
    /// <summary>绑定外部缓冲的线性（bump）竞技场分配器。</summary>
    class ArenaFast final
    {
    public:
        /// <summary>构造未绑定存储的分配器。</summary>
        ArenaFast() noexcept = default;

        /// <summary>绑定外部缓冲并重置偏移。</summary>
        /// <param name="buffer">可写连续内存起始地址。</param>
        /// <param name="size">缓冲字节数。</param>
        /// <returns>参数合法并绑定成功返回 true；空指针或零大小返回 false。</returns>
        [[nodiscard]] bool Bind(void* buffer, SizeType size) noexcept
        {
            if (buffer == nullptr || size == 0) { return false; }
            base_ = static_cast<UInt8*>(buffer);
            size_ = size;
            offset_ = 0;
            return true;
        }

        /// <summary>重置分配偏移到缓冲区起点（不释放或清零内存）。</summary>
        void Reset() noexcept { offset_ = 0; }

        /// <summary>返回当前分配标记，供 Rewind 回退。</summary>
        /// <returns>已使用的字节数。</returns>
        [[nodiscard]] SizeType Mark() const noexcept { return offset_; }

        /// <summary>回退到先前保存的标记。</summary>
        /// <param name="mark">Mark 返回值；大于当前偏移时忽略。</param>
        void Rewind(SizeType mark) noexcept
        {
            if (mark <= offset_) { offset_ = mark; }
        }

        /// <summary>已分配字节数（含对齐填充）。</summary>
        /// <returns>当前偏移。</returns>
        [[nodiscard]] SizeType Used() const noexcept { return offset_; }

        /// <summary>绑定缓冲的总容量。</summary>
        /// <returns>容量字节数；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return size_; }

        /// <summary>剩余可用字节数。</summary>
        /// <returns>Capacity() - Used()。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return size_ - offset_;
        }

        /// <summary>按指定对齐分配一块内存。</summary>
        /// <param name="bytes">请求字节数。</param>
        /// <param name="alignment">对齐字节数，必须为 2 的幂。</param>
        /// <returns>对齐后的可写指针；未绑定、对齐非法或空间不足返回 nullptr（偏移不变）。</returns>
        [[nodiscard]] void* Allocate(SizeType bytes,
                                      SizeType alignment = alignof(std::max_align_t)) noexcept
        {
            if (base_ == nullptr || alignment == 0 ||
                (alignment & (alignment - 1)) != 0)
            {
                return nullptr;
            }
            const std::uintptr_t current =
                reinterpret_cast<std::uintptr_t>(base_ + offset_);
            const std::uintptr_t aligned =
                (current + (alignment - 1)) & ~(static_cast<std::uintptr_t>(alignment) - 1);
            const SizeType padding = static_cast<SizeType>(aligned - current);
            if (padding > size_ - offset_ || bytes > size_ - offset_ - padding)
            {
                return nullptr;
            }
            void* result = base_ + offset_ + padding;
            offset_ += padding + bytes;
            return result;
        }

        /// <summary>按类型对齐分配一个对象数组（不调用构造函数）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="count">元素个数。</param>
        /// <returns>数组首指针；空间不足或溢出返回 nullptr。</returns>
        template <typename T>
        [[nodiscard]] T* AllocateArray(SizeType count) noexcept
        {
            if (count != 0 && sizeof(T) > static_cast<SizeType>(-1) / count)
            {
                return nullptr;
            }
            return static_cast<T*>(Allocate(sizeof(T) * count, alignof(T)));
        }

    private:
        UInt8* base_ = nullptr;
        SizeType size_ = 0;
        SizeType offset_ = 0;
    };
}  // namespace ASL::Memory

#endif  // ASL_MEMORY_ARENAAST_H
