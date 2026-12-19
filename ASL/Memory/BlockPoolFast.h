// ============================================================================
//  ASL/Memory/BlockPoolFast.h
//  固定大小块池：外部存储 + 块内嵌空闲链表 + O(1) 获取/归还
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  对象池与节点分配器在启动时一次切分固定大小块，运行期不再调用通用堆。
//  本文件把空闲块索引直接存放在空闲块自身的头部（memcpy 读写，无对齐
//  假设），以单链表头指针实现 O(1) Acquire/Release；外部存储归调用方所有，
//  池本身零动态分配，并校验归还指针确属本池且按块对齐。
// ============================================================================
#ifndef ASL_MEMORY_BLOCKPOOLFAST_H
#define ASL_MEMORY_BLOCKPOOLFAST_H

#include "../Core/Types.h"

#include <cstring>

namespace ASL::Memory
{
    /// <summary>固定块大小的零分配对象块池。</summary>
    class BlockPoolFast final
    {
    public:
        /// <summary>构造未绑定的空块池。</summary>
        BlockPoolFast() noexcept = default;

        /// <summary>绑定外部存储并初始化空闲链表。</summary>
        /// <param name="storage">外部字节数组。</param>
        /// <param name="blockSize">每块字节数，须不小于索引类型宽度（4 字节）。</param>
        /// <param name="blockCount">块个数。</param>
        /// <returns>参数合法并初始化成功返回 true；否则保持原状态返回 false。</returns>
        [[nodiscard]] bool Bind(UInt8* storage, SizeType blockSize,
                                 SizeType blockCount) noexcept
        {
            if (storage == nullptr || blockSize < sizeof(UInt32) || blockCount == 0)
            {
                return false;
            }
            storage_ = storage;
            blockSize_ = blockSize;
            blockCount_ = blockCount;
            freeHead_ = 0;
            available_ = blockCount;
            for (SizeType i = 0; i < blockCount; ++i)
            {
                const UInt32 next = (i + 1 < blockCount)
                                        ? static_cast<UInt32>(i + 1)
                                        : NoBlock;
                std::memcpy(storage_ + i * blockSize_, &next, sizeof(next));
            }
            return true;
        }

        /// <summary>重置池：所有块重新进入空闲链表（不要求先归还）。</summary>
        void Reset() noexcept
        {
            if (storage_ == nullptr) { return; }
            freeHead_ = 0;
            available_ = blockCount_;
            for (SizeType i = 0; i < blockCount_; ++i)
            {
                const UInt32 next = (i + 1 < blockCount_)
                                        ? static_cast<UInt32>(i + 1)
                                        : NoBlock;
                std::memcpy(storage_ + i * blockSize_, &next, sizeof(next));
            }
        }

        /// <summary>获取一个空闲块。</summary>
        /// <returns>块起始地址；池已耗尽或未绑定返回 nullptr。</returns>
        [[nodiscard]] void* Acquire() noexcept
        {
            if (storage_ == nullptr || freeHead_ == NoBlock) { return nullptr; }
            const UInt32 index = freeHead_;
            void* block = storage_ + static_cast<SizeType>(index) * blockSize_;
            UInt32 next = NoBlock;
            std::memcpy(&next, block, sizeof(next));
            freeHead_ = next;
            --available_;
            return block;
        }

        /// <summary>归还一个先前获取的块。</summary>
        /// <param name="block">块起始地址。</param>
        /// <returns>指针属于本池且按块对齐返回 true；否则返回 false 且池状态不变。</returns>
        [[nodiscard]] bool Release(void* block) noexcept
        {
            if (storage_ == nullptr || block == nullptr) { return false; }
            const UInt8* ptr = static_cast<const UInt8*>(block);
            if (ptr < storage_) { return false; }
            const SizeType offset = static_cast<SizeType>(ptr - storage_);
            if (offset >= blockSize_ * blockCount_ || (offset % blockSize_) != 0)
            {
                return false;
            }
            const SizeType index = offset / blockSize_;
            const UInt32 encoded = freeHead_;
            std::memcpy(static_cast<UInt8*>(block), &encoded, sizeof(encoded));
            freeHead_ = static_cast<UInt32>(index);
            ++available_;
            return true;
        }

        /// <summary>块容量（总块数）。</summary>
        /// <returns>Bind 提供的块个数；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return blockCount_; }

        /// <summary>当前空闲块个数。</summary>
        /// <returns>可再次获取的块数。</returns>
        [[nodiscard]] SizeType Available() const noexcept { return available_; }

        /// <summary>每块字节数。</summary>
        /// <returns>块大小；未绑定为 0。</returns>
        [[nodiscard]] SizeType BlockSize() const noexcept { return blockSize_; }

        /// <summary>是否已耗尽全部块。</summary>
        /// <returns>无空闲块返回 true。</returns>
        [[nodiscard]] bool IsExhausted() const noexcept
        {
            return storage_ != nullptr && freeHead_ == NoBlock;
        }

    private:
        static constexpr UInt32 NoBlock = 0xFFFFFFFFu;
        UInt8* storage_ = nullptr;
        SizeType blockSize_ = 0;
        SizeType blockCount_ = 0;
        UInt32 freeHead_ = NoBlock;
        SizeType available_ = 0;
    };
}  // namespace ASL::Memory

#endif  // ASL_MEMORY_BLOCKPOOLFAST_H
