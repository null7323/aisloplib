// ============================================================================
//  ASL/Memory/FreeListFast.h
//  定长块空闲链表：O(1) 分配/释放、越界校验与整池重置
// ============================================================================
#ifndef ASL_MEMORY_FREELISTFAST_H
#define ASL_MEMORY_FREELISTFAST_H

#include "../Core/Types.h"

#include <cstring>

namespace ASL::Memory
{
    /// <summary>定长块空闲链表分配器（状态保存于对象内，不动态分配）。</summary>
    class FreeListFast final
    {
    public:
        /// <summary>构造未初始化的分配器。</summary>
        FreeListFast() noexcept = default;

        /// <summary>初始化空闲链表并串联全部块。</summary>
        /// <param name="buffer">块缓冲区，容量至少 blockCount * blockSize。</param>
        /// <param name="blockCount">块数量。</param>
        /// <param name="blockSize">每块字节数，至少为 4。</param>
        /// <returns>参数合法且初始化成功返回 true。</returns>
        [[nodiscard]] bool Initialize(void* buffer, SizeType blockCount,
                                      SizeType blockSize) noexcept
        {
            buffer_ = nullptr;
            blockCount_ = 0;
            blockSize_ = 0;
            freeHead_ = 0xFFFFFFFFu;
            usedCount_ = 0;
            initialized_ = false;
            if (buffer == nullptr || blockCount == 0 || blockSize < sizeof(UInt32))
            {
                return false;
            }
            buffer_ = static_cast<UInt8*>(buffer);
            blockCount_ = blockCount;
            blockSize_ = blockSize;
            freeHead_ = 0;
            initialized_ = true;
            RebuildLinks();
            return true;
        }

        /// <summary>分配一个块。</summary>
        /// <returns>块首地址；未初始化或已满返回 nullptr。</returns>
        [[nodiscard]] void* Allocate() noexcept
        {
            if (!initialized_ || freeHead_ == 0xFFFFFFFFu) { return nullptr; }
            const UInt32 index = freeHead_;
            UInt32 next = 0xFFFFFFFFu;
            std::memcpy(&next, buffer_ + index * blockSize_, sizeof(next));
            freeHead_ = next;
            ++usedCount_;
            return buffer_ + index * blockSize_;
        }

        /// <summary>释放先前分配的块（LIFO 压回空闲链表）。</summary>
        /// <param name="block">Allocate 返回的指针。</param>
        /// <returns>指针属于本池且按块对齐时返回 true。</returns>
        [[nodiscard]] bool Release(void* block) noexcept
        {
            if (!initialized_ || block == nullptr) { return false; }
            UInt8* bytes = static_cast<UInt8*>(block);
            if (bytes < buffer_) { return false; }
            const SizeType offset = static_cast<SizeType>(bytes - buffer_);
            if (offset >= blockCount_ * blockSize_) { return false; }
            if (offset % blockSize_ != 0) { return false; }
            const UInt32 index = static_cast<UInt32>(offset / blockSize_);
            const UInt32 next = freeHead_;
            std::memcpy(buffer_ + index * blockSize_, &next, sizeof(next));
            freeHead_ = index;
            --usedCount_;
            return true;
        }

        /// <summary>重置为空闲状态（不写块内容，仅重建空闲链表）。</summary>
        void Clear() noexcept
        {
            if (!initialized_) { return; }
            freeHead_ = 0;
            usedCount_ = 0;
            RebuildLinks();
        }

        /// <summary>是否已初始化。</summary>
        /// <returns>已初始化返回 true。</returns>
        [[nodiscard]] bool IsInitialized() const noexcept { return initialized_; }

        /// <summary>总块数。</summary>
        /// <returns>块数量。</returns>
        [[nodiscard]] SizeType BlockCount() const noexcept { return blockCount_; }

        /// <summary>已使用块数。</summary>
        /// <returns>已分配块数量。</returns>
        [[nodiscard]] SizeType UsedCount() const noexcept { return usedCount_; }

        /// <summary>空闲块数。</summary>
        /// <returns>可分配块数量。</returns>
        [[nodiscard]] SizeType FreeCount() const noexcept
        {
            if (!initialized_) { return 0; }
            return blockCount_ - usedCount_;
        }

        /// <summary>单块字节数。</summary>
        /// <returns>块大小。</returns>
        [[nodiscard]] SizeType BlockSize() const noexcept { return blockSize_; }

    private:
        /// <summary>串联全部块为 0 -> 1 -> ... 的空闲链表。</summary>
        void RebuildLinks() noexcept
        {
            for (SizeType index = 0; index + 1 < blockCount_; ++index)
            {
                const UInt32 next = static_cast<UInt32>(index + 1);
                std::memcpy(buffer_ + index * blockSize_, &next, sizeof(next));
            }
            const UInt32 end = 0xFFFFFFFFu;
            std::memcpy(buffer_ + (blockCount_ - 1) * blockSize_, &end, sizeof(end));
        }

        UInt8* buffer_ = nullptr;
        SizeType blockCount_ = 0;
        SizeType blockSize_ = 0;
        UInt32 freeHead_ = 0xFFFFFFFFu;
        SizeType usedCount_ = 0;
        bool initialized_ = false;
    };
}  // namespace ASL::Memory

#endif  // ASL_MEMORY_FREELISTFAST_H
