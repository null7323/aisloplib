#pragma once

// ============================================================================
//  ASL/Memory/BuddyAllocator.h
//  伙伴系统（buddy allocator）：固定池、2 的幂块、O(log n) 分裂与合并
//
//  背景
//  --------------------------------------------------------------------------
//  SlabPool 面向「同尺寸小对象」；本模块面向「尺寸不一、频繁申请/归还」的
//  固定内存池（帧缓冲、解码缓冲、临时工作区）。伙伴系统把整个池视为
//  2^maxOrder 个最小块：
//    * 分配：向上取整到 2 的幂尺寸，从该阶或更高阶找空闲块，逐级对半分裂；
//    * 释放：读回块头里的阶数，若伙伴块空闲则合并，重复直到无法合并；
//    * 合并只需异或地址：offset ^ blockSize(order) 就是伙伴的偏移。
//
//  布局
//  --------------------------------------------------------------------------
//  [块头 16 字节][用户区 ...][尾部对齐填充]
//  块头保存阶数、魔数与申请字节数。用户指针 = 块起始 + 16，池基址按 16
//  字节对齐，最小块是 ≥ 32 的 2 的幂，因此返回的指针始终 16 字节对齐。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 容量向上取整到 2 的幂个最小块（Capacity() 返回实际容量）；
//  * minimumBlockBytes 必须是 ≥ 32 的 2 的幂，否则对象进入无效状态；
//  * Allocate(0) 返回 nullptr；容量不足返回 nullptr，不抛异常；
//  * 重复释放、外来指针、指向块内部的指针、已被覆写的块头都会被拒绝；
//  * 所有操作不加锁；跨线程使用由外层同步。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Allocate：O(maxOrder + 分裂次数)，不扫描空闲链表；
//  Deallocate：O(maxOrder × 同阶空闲块个数)——合并前需要在同阶空闲表中
//  查找伙伴。空闲表用 vector 保存偏移，规模远小于总块数。
//
//  取舍
//  --------------------------------------------------------------------------
//  未使用侵入式链表：空闲块仍在池内存里，链表节点要占用块本身的空间，
//  会破坏「最小块 ≥ 32」的尺寸约定与块头布局。代价是释放时伙伴查找为
//  线性；对本模块面向的中等规模池（≤ 数万块）可以忽略，换取实现简单、
//  任意时刻都能用 Validate() 做一致性检查。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Memory
{
    namespace BuddyDetail
    {
        /// <summary>块头：阶数、魔数、申请字节数。</summary>
        struct BlockHeader final
        {
            /// <summary>字段 <c>Order</c>：保存所属类型的状态。</summary>
            UInt32 Order = 0;
            /// <summary>字段 <c>Magic</c>：保存所属类型的状态。</summary>
            UInt32 Magic = 0;
            /// <summary>字段 <c>Requested</c>：保存所属类型的状态。</summary>
            UInt64 Requested = 0;
        };

        /// <summary>块头魔数（"ASLB"），用于识别外来/重复释放的指针。</summary>
        inline constexpr UInt32 BlockMagic = 0x58434C42u;

        /// <summary>16 字节对齐的存储单元，保证池基址满足 max_align_t。</summary>
        struct alignas(16) StorageUnit final
        {
            /// <summary>字段 <c>Words</c>：保存所属类型的状态。</summary>
            UInt64 Words[2] = {0, 0};
        };

        /// <summary>判断 value 是否为 2 的幂。</summary>
        [[nodiscard]] inline bool IsPowerOfTwo(SizeType value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }
    }  // namespace BuddyDetail

    /// <summary>固定容量伙伴系统分配器。</summary>
    class BuddyAllocator final
    {
    public:
        /// <summary>块头大小（字节）。</summary>
        static constexpr SizeType HeaderSize = sizeof(BuddyDetail::BlockHeader);

        static_assert(HeaderSize == 16, "块头必须保持 16 字节以维持对齐");

        /// <summary>构造 <c>BuddyAllocator</c>：按参数初始化实例。</summary>
        BuddyAllocator() = default;

        /// <summary>构造并按容量初始化；参数非法时对象进入无效状态。</summary>
        explicit BuddyAllocator(SizeType capacityBytes,
                                SizeType minimumBlockBytes = 64)
        {
            static_cast<void>(Initialize(capacityBytes, minimumBlockBytes));
        }

        /// <summary>构造 <c>BuddyAllocator</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BuddyAllocator&amp;</c>。</param>
        BuddyAllocator(const BuddyAllocator&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const BuddyAllocator&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BuddyAllocator& operator=(const BuddyAllocator&) = delete;
        /// <summary>构造 <c>BuddyAllocator</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>BuddyAllocator&amp;&amp;</c>。</param>
        BuddyAllocator(BuddyAllocator&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>BuddyAllocator&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BuddyAllocator& operator=(BuddyAllocator&&) = delete;

        /// <summary>
        /// 初始化池。capacityBytes 向上取整到 2 的幂个最小块；
        /// minimumBlockBytes 必须是 ≥ 32 的 2 的幂。
        /// </summary>
        /// <returns>成功返回 true；失败时对象保持无效。</returns>
        [[nodiscard]] bool Initialize(SizeType capacityBytes,
                                      SizeType minimumBlockBytes = 64)
        {
            valid_ = false;
            freeLists_.clear();
            storage_.clear();
            capacity_ = 0;
            minimumBlockSize_ = 0;
            maxOrder_ = 0;
            usedBytes_ = 0;
            requestedBytes_ = 0;
            allocationCount_ = 0;
            peakAllocatedBytes_ = 0;
            generation_ = 0;

            if (capacityBytes == 0 || minimumBlockBytes == 0)
            {
                return false;
            }
            if (!BuddyDetail::IsPowerOfTwo(minimumBlockBytes)
                || minimumBlockBytes < HeaderSize * 2)
            {
                return false;
            }

            SizeType blocks = (capacityBytes + minimumBlockBytes - 1)
                              / minimumBlockBytes;
            if (blocks == 0)
            {
                return false;
            }
            SizeType roundedBlocks = 1;
            UInt32 maxOrder = 0;
            while (roundedBlocks < blocks)
            {
                const SizeType doubled = roundedBlocks << 1;
                if (doubled <= roundedBlocks)
                {
                    return false;  // 溢出：容量过大
                }
                roundedBlocks = doubled;
                ++maxOrder;
            }
            const SizeType capacity = roundedBlocks * minimumBlockBytes;
            if (capacity / minimumBlockBytes != roundedBlocks)
            {
                return false;
            }
            if (capacity % sizeof(BuddyDetail::StorageUnit) != 0)
            {
                return false;
            }

            storage_.assign(capacity / sizeof(BuddyDetail::StorageUnit),
                            BuddyDetail::StorageUnit{});
            freeLists_.resize(maxOrder + 1);
            for (UInt32 order = 0; order <= maxOrder; ++order)
            {
                // 阶 order 的空闲块最多有 roundedBlocks >> order 个；
                // 预留后 push_back 不再分配，Allocate/Deallocate 可保持 noexcept。
                freeLists_[order].reserve(roundedBlocks >> order);
            }
            freeLists_[maxOrder].push_back(0);

            capacity_ = capacity;
            minimumBlockSize_ = minimumBlockBytes;
            maxOrder_ = maxOrder;
            valid_ = true;
            return true;
        }

        /// <summary>对象是否处于可用状态。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>实际容量（字节），已向上取整到 2 的幂个最小块。</summary>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>最小块大小（字节）。</summary>
        [[nodiscard]] SizeType MinimumBlock() const noexcept
        {
            return minimumBlockSize_;
        }

        /// <summary>最大阶数；容量 = MinimumBlock() &lt;&lt; MaxOrder()。</summary>
        [[nodiscard]] SizeType MaxOrder() const noexcept { return maxOrder_; }

        /// <summary>已分配块占用的字节数（含块头与内部碎片）。</summary>
        [[nodiscard]] SizeType AllocatedBytes() const noexcept { return usedBytes_; }

        /// <summary>调用方申请字节数之和。</summary>
        [[nodiscard]] SizeType RequestedBytes() const noexcept
        {
            return requestedBytes_;
        }

        /// <summary>当前未释放的分配次数。</summary>
        [[nodiscard]] SizeType AllocationCount() const noexcept
        {
            return allocationCount_;
        }

        /// <summary>历史峰值（按块占用字节计）。</summary>
        [[nodiscard]] SizeType PeakAllocatedBytes() const noexcept
        {
            return peakAllocatedBytes_;
        }

        /// <summary>空闲字节数。</summary>
        [[nodiscard]] SizeType FreeBytes() const noexcept
        {
            return capacity_ - usedBytes_;
        }

        /// <summary>
        /// 分配至少 bytes 字节，返回 16 字节对齐的用户指针；失败返回 nullptr。
        /// bytes 为 0 视为失败（与 new 的语义不同，避免返回不可释放的指针）。
        /// </summary>
        [[nodiscard]] void* Allocate(SizeType bytes) noexcept
        {
            if (!valid_ || bytes == 0 || bytes > capacity_)
            {
                return nullptr;
            }
            const SizeType needed = bytes + HeaderSize;
            if (needed < bytes)
            {
                return nullptr;
            }
            const SizeType blocks = (needed + minimumBlockSize_ - 1)
                                    / minimumBlockSize_;
            UInt32 order = 0;
            SizeType span = 1;
            while (span < blocks)
            {
                span <<= 1;
                ++order;
            }
            if (order > maxOrder_)
            {
                return nullptr;
            }

            UInt32 source = order;
            while (source <= maxOrder_ && freeLists_[source].empty())
            {
                ++source;
            }
            if (source > maxOrder_)
            {
                return nullptr;
            }

            SizeType offset = freeLists_[source].back();
            freeLists_[source].pop_back();
            while (source > order)
            {
                --source;
                const SizeType buddy = offset + BlockSize(source);
                freeLists_[source].push_back(buddy);
            }

            auto* header = reinterpret_cast<BuddyDetail::BlockHeader*>(
                RawMemory() + offset);
            header->Order = order;
            header->Magic = BuddyDetail::BlockMagic ^ generation_;
            header->Requested = bytes;

            const SizeType blockBytes = BlockSize(order);
            usedBytes_ += blockBytes;
            requestedBytes_ += bytes;
            ++allocationCount_;
            peakAllocatedBytes_ = std::max(peakAllocatedBytes_, usedBytes_);
            return RawMemory() + offset + HeaderSize;
        }

        /// <summary>
        /// 归还 Allocate 返回的指针。非法指针、重复释放返回 false，
        /// 且不改变池状态。
        /// </summary>
        [[nodiscard]] bool Deallocate(void* pointer) noexcept
        {
            if (!valid_ || pointer == nullptr)
            {
                return false;
            }
            auto* raw = static_cast<UInt8*>(pointer);
            UInt8* base = RawMemory();
            if (raw < base + HeaderSize || raw >= base + capacity_)
            {
                return false;
            }
            const SizeType userOffset = static_cast<SizeType>(raw - base);
            if ((userOffset - HeaderSize) % minimumBlockSize_ != 0)
            {
                return false;
            }
            auto* header = reinterpret_cast<BuddyDetail::BlockHeader*>(
                raw - HeaderSize);
            if (header->Magic != (BuddyDetail::BlockMagic ^ generation_))
            {
                return false;
            }
            SizeType order = header->Order;
            if (order > maxOrder_)
            {
                return false;
            }
            SizeType offset = userOffset - HeaderSize;
            const SizeType blockBytes = BlockSize(order);
            if (offset % blockBytes != 0)
            {
                return false;
            }

            auto& ownList = freeLists_[order];
            if (std::find(ownList.begin(), ownList.end(), offset) != ownList.end())
            {
                return false;  // 重复释放
            }

            usedBytes_ -= blockBytes;
            requestedBytes_ -= static_cast<SizeType>(header->Requested);
            --allocationCount_;
            header->Magic = 0;

            // 逐级与伙伴合并：伙伴偏移 = offset ^ 块大小。
            while (order < maxOrder_)
            {
                const SizeType buddy = offset ^ BlockSize(order);
                auto& buddies = freeLists_[order];
                const auto found = std::find(buddies.begin(), buddies.end(), buddy);
                if (found == buddies.end())
                {
                    break;
                }
                buddies.erase(found);
                offset = std::min(offset, buddy);
                ++order;
            }
            freeLists_[order].push_back(offset);
            return true;
        }

        /// <summary>归还全部块（不释放底层存储），统计清零。</summary>
        void Reset() noexcept
        {
            if (!valid_)
            {
                return;
            }
            // 递增代际：Reset 之前借出的指针再次释放会因魔数不匹配被拒绝。
            ++generation_;
            for (auto& list : freeLists_)
            {
                list.clear();
            }
            freeLists_[maxOrder_].push_back(0);
            usedBytes_ = 0;
            requestedBytes_ = 0;
            allocationCount_ = 0;
            peakAllocatedBytes_ = 0;
        }

        /// <summary>指针是否落在本池的用户区内（不校验是否已分配）。</summary>
        [[nodiscard]] bool Owns(const void* pointer) const noexcept
        {
            if (!valid_ || pointer == nullptr)
            {
                return false;
            }
            const auto address = reinterpret_cast<SizeType>(pointer);
            const auto begin = reinterpret_cast<SizeType>(RawMemory());
            return address >= begin + HeaderSize && address < begin + capacity_;
        }

        /// <summary>最大的空闲块字节数；池满时为 0。</summary>
        [[nodiscard]] SizeType LargestFreeBlock() const noexcept
        {
            if (!valid_)
            {
                return 0;
            }
            for (UInt32 order = maxOrder_ + 1; order > 0; --order)
            {
                if (!freeLists_[order - 1].empty())
                {
                    return BlockSize(order - 1);
                }
            }
            return 0;
        }

        /// <summary>
        /// 一致性检查：空闲块对齐、不越界、互不重叠，且
        /// 已用字节 + 空闲字节 == 容量。O(F log F)，F 为空闲块数。
        /// </summary>
        [[nodiscard]] bool Validate() const
        {
            if (!valid_)
            {
                return false;
            }
            struct FreeRange final
            {
                SizeType Offset = 0;
                SizeType Bytes = 0;
            };
            std::vector<FreeRange> freeRanges;
            SizeType totalFree = 0;
            for (UInt32 order = 0; order <= maxOrder_; ++order)
            {
                const SizeType blockBytes = BlockSize(order);
                for (const SizeType offset : freeLists_[order])
                {
                    if (offset % blockBytes != 0)
                    {
                        return false;
                    }
                    if (offset > capacity_ || blockBytes > capacity_ - offset)
                    {
                        return false;
                    }
                    freeRanges.push_back(FreeRange{offset, blockBytes});
                    totalFree += blockBytes;
                }
            }
            if (usedBytes_ + totalFree != capacity_)
            {
                return false;
            }
            std::sort(freeRanges.begin(), freeRanges.end(),
                      [](const FreeRange& left, const FreeRange& right)
                      {
                          return left.Offset < right.Offset;
                      });
            for (SizeType index = 1; index < freeRanges.size(); ++index)
            {
                const FreeRange& previous = freeRanges[index - 1];
                if (previous.Offset + previous.Bytes > freeRanges[index].Offset)
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>池基址（字节）。</summary>
        [[nodiscard]] UInt8* RawMemory() noexcept
        {
            return reinterpret_cast<UInt8*>(storage_.data());
        }

        /// <summary>池基址（只读）。</summary>
        [[nodiscard]] const UInt8* RawMemory() const noexcept
        {
            return reinterpret_cast<const UInt8*>(storage_.data());
        }

        /// <summary>阶 order 的块字节数。</summary>
        [[nodiscard]] SizeType BlockSize(SizeType order) const noexcept
        {
            return minimumBlockSize_ << order;
        }

        std::vector<BuddyDetail::StorageUnit> storage_;
        std::vector<std::vector<SizeType>> freeLists_;
        SizeType capacity_ = 0;
        SizeType minimumBlockSize_ = 0;
        UInt32 maxOrder_ = 0;
        SizeType usedBytes_ = 0;
        SizeType requestedBytes_ = 0;
        SizeType allocationCount_ = 0;
        SizeType peakAllocatedBytes_ = 0;
        UInt32 generation_ = 0;
        bool valid_ = false;
    };
}  // namespace ASL::Memory
