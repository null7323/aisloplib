#pragma once

// ============================================================================
//  ASL/Graphics/Compute/HeapSuballocator.h
//  显存堆子分配：首次适配 + 对齐 + 相邻空闲块合并 + 碎片率
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  一帧里会反复申请/释放中间缓冲，直接每次向驱动要一块会既慢又碎片化。
//  常规做法是向驱动要一个大堆，自己切分（suballocation）。本模块提供最小可
//  用的确定性实现：
//  * 空闲块按偏移有序，首次适配（首个放得下的块），同输入永远同结果；
//  * 对齐不足时向后推，切分后保留前后两段空闲；
//  * 释放时与相邻空闲块合并，避免"释放了却仍申请不到"；
//  * 给出峰值占用与碎片率（最大空闲块占全部空闲的比例，基点表示）。
//
//  边界
//  --------------------------------------------------------------------------
//  容量 0、尺寸 0、对齐 0（改用默认对齐）都有明确行为；表满时分配失败返回
//  InvalidOffset；Free 只接受"某次分配返回的偏移"，否则返回 false。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Graphics::Compute
{
    /// <summary>堆子分配器（首次适配）。</summary>
    class HeapSuballocator final
    {
    public:
        /// <summary>失败返回值。</summary>
        static constexpr UInt64 InvalidOffset = static_cast<UInt64>(-1);
        /// <summary>最大同时存在的空闲块数。</summary>
        static constexpr SizeType MaximumBlocks = 48;

    private:
        /// <summary>一段区间。</summary>
        struct Block final
        {
            /// <summary>起始偏移。</summary>
            UInt64 Offset = 0;
            /// <summary>字节长度。</summary>
            UInt64 Size = 0;
        };

        /// <summary>总容量。</summary>
        UInt64 total_ = 0;
        /// <summary>默认对齐。</summary>
        UInt64 defaultAlignment_ = 256;
        /// <summary>空闲块（按偏移升序）。</summary>
        Block free_[MaximumBlocks]{};
        /// <summary>空闲块数。</summary>
        SizeType freeCount_ = 0;
        /// <summary>已分配块。</summary>
        Block allocated_[MaximumBlocks]{};
        /// <summary>已分配块数。</summary>
        SizeType allocatedCount_ = 0;
        /// <summary>当前占用字节。</summary>
        UInt64 used_ = 0;
        /// <summary>峰值占用字节。</summary>
        UInt64 peak_ = 0;

        /// <summary>向上对齐。</summary>
        [[nodiscard]] static UInt64 AlignUp(UInt64 value, UInt64 alignment) noexcept
        {
            if (alignment == 0) { return value; }
            const UInt64 remainder = value % alignment;
            return (remainder == 0) ? value : value + (alignment - remainder);
        }

        /// <summary>在 index 处插入空闲块并保持有序。</summary>
        void InsertFree(UInt64 offset, UInt64 size) noexcept
        {
            if (freeCount_ >= MaximumBlocks) { return; }
            SizeType position = freeCount_;
            while (position > 0 && free_[position - 1].Offset > offset) { --position; }
            for (SizeType i = freeCount_; i > position; --i) { free_[i] = free_[i - 1]; }
            free_[position] = Block{offset, size};
            ++freeCount_;
        }

        /// <summary>合并所有相邻空闲块。</summary>
        void MergeFree() noexcept
        {
            SizeType write = 0;
            for (SizeType read = 0; read < freeCount_; ++read)
            {
                if (write > 0
                    && free_[write - 1].Offset + free_[write - 1].Size == free_[read].Offset)
                {
                    free_[write - 1].Size += free_[read].Size;
                }
                else
                {
                    free_[write] = free_[read];
                    ++write;
                }
            }
            freeCount_ = write;
        }

    public:
        /// <summary>构造一个容量为 totalBytes 的堆。</summary>
        explicit constexpr HeapSuballocator(UInt64 totalBytes,
                                            UInt64 defaultAlignment = 256) noexcept
            : total_(totalBytes)
            , defaultAlignment_((defaultAlignment == 0) ? 1 : defaultAlignment)
        {
            // 构造即可用：否则调用方必须先 Reset() 才能分配，
            // 忘了就表现为"整块空闲却分配失败"（编写期踩过）。
            if (total_ != 0)
            {
                free_[0] = Block{0, total_};
                freeCount_ = 1;
            }
        }

        /// <summary>重置为空堆。</summary>
        constexpr void Reset() noexcept
        {
            freeCount_ = 0;
            allocatedCount_ = 0;
            used_ = 0;
            peak_ = 0;
            if (total_ != 0)
            {
                free_[0] = Block{0, total_};
                freeCount_ = 1;
            }
        }

        /// <summary>分配；失败返回 InvalidOffset。alignment 为 0 时用默认对齐。</summary>
        [[nodiscard]] UInt64 Allocate(UInt64 size, UInt64 alignment = 0) noexcept
        {
            if (size == 0 || allocatedCount_ >= MaximumBlocks) { return InvalidOffset; }
            const UInt64 required = (alignment == 0) ? defaultAlignment_ : alignment;
            for (SizeType index = 0; index < freeCount_; ++index)
            {
                const UInt64 blockStart = free_[index].Offset;
                const UInt64 blockEnd = blockStart + free_[index].Size;
                const UInt64 candidate = AlignUp(blockStart, required);
                if (candidate + size > blockEnd) { continue; }

                // 切分：保留 [blockStart, candidate) 与 (candidate+size, blockEnd)
                Block leading{};
                bool hasLeading = false;
                if (candidate > blockStart)
                {
                    leading = Block{blockStart, candidate - blockStart};
                    hasLeading = true;
                }
                const UInt64 tailStart = candidate + size;
                Block trailing{};
                bool hasTrailing = false;
                if (tailStart < blockEnd)
                {
                    trailing = Block{tailStart, blockEnd - tailStart};
                    hasTrailing = true;
                }
                // 原地替换，必要时后移
                SizeType write = index;
                if (hasLeading)
                {
                    free_[write] = leading;
                    ++write;
                }
                if (hasTrailing)
                {
                    if (write == index) { free_[write] = trailing; ++write; }
                    else
                    {
                        // hasLeading 已占用 index，尾部需要挤出位置
                        for (SizeType i = freeCount_; i > write; --i) { free_[i] = free_[i - 1]; }
                        free_[write] = trailing;
                        ++write;
                        ++freeCount_;
                    }
                }
                if (!hasLeading && !hasTrailing)
                {
                    for (SizeType i = index; i + 1 < freeCount_; ++i)
                    {
                        free_[i] = free_[i + 1];
                    }
                    --freeCount_;
                }
                else if (hasLeading && !hasTrailing)
                {
                    // 已写入 leading，块数不变
                }
                allocated_[allocatedCount_] = Block{candidate, size};
                ++allocatedCount_;
                used_ += size;
                if (used_ > peak_) { peak_ = used_; }
                return candidate;
            }
            return InvalidOffset;
        }

        /// <summary>释放某次分配返回的偏移；不存在返回 false。</summary>
        [[nodiscard]] bool Free(UInt64 offset) noexcept
        {
            for (SizeType index = 0; index < allocatedCount_; ++index)
            {
                if (allocated_[index].Offset != offset) { continue; }
                const UInt64 size = allocated_[index].Size;
                for (SizeType i = index; i + 1 < allocatedCount_; ++i)
                {
                    allocated_[i] = allocated_[i + 1];
                }
                --allocatedCount_;
                used_ -= size;
                InsertFree(offset, size);
                MergeFree();
                return true;
            }
            return false;
        }

        /// <summary>当前占用字节。</summary>
        [[nodiscard]] UInt64 Used() const noexcept { return used_; }

        /// <summary>峰值占用字节。</summary>
        [[nodiscard]] UInt64 PeakUsed() const noexcept { return peak_; }

        /// <summary>最大空闲块字节数。</summary>
        [[nodiscard]] UInt64 LargestFreeBlock() const noexcept
        {
            UInt64 largest = 0;
            for (SizeType i = 0; i < freeCount_; ++i)
            {
                if (free_[i].Size > largest) { largest = free_[i].Size; }
            }
            return largest;
        }

        /// <summary>空闲块数量。</summary>
        [[nodiscard]] SizeType FreeBlockCount() const noexcept { return freeCount_; }

        /// <summary>总容量。</summary>
        [[nodiscard]] UInt64 Capacity() const noexcept { return total_; }

        /// <summary>碎片率（基点）：10000 表示所有空闲都分散，0 表示完全连续。</summary>
        [[nodiscard]] UInt32 FragmentationBasisPoints() const noexcept
        {
            UInt64 totalFree = 0;
            for (SizeType i = 0; i < freeCount_; ++i) { totalFree += free_[i].Size; }
            if (totalFree == 0) { return 0; }
            const UInt64 largest = LargestFreeBlock();
            return static_cast<UInt32>(10000 - (largest * 10000) / totalFree);
        }
    };
}  // namespace ASL::Graphics::Compute
