#pragma once

// ============================================================================
//  ASL/Memory/SlabPool.h
//  定长块池（slab pool）/ 类型化包装 / 按尺寸分级的池
//
//  与 Allocator.h 的分工
//  --------------------------------------------------------------------------
//  Allocator.h 的 PoolAllocator / GrowingPoolAllocator 是**分配器策略类型**，
//  作为容器的模板参数使用；ArenaAllocator 只支持整体回收。本模块是可直接
//  构造的**池对象**，面向"频繁申请/归还同类小对象"的场景（树节点、事件、
//  AST 节点）：按 slab 追加容量、支持单对象归还与复用、并按固定口径暴露统计。
//
//  为什么按 slab 追加
//  --------------------------------------------------------------------------
//  1. 一次向系统申请一块足够大的内存（默认容纳 64 个对象），摊薄 new / malloc
//     的簿记开销；
//  2. 同一 slab 内的对象地址连续，遍历链表/树时缓存局部性好；
//  3. 已分配的 slab 永不搬移，因此已经借出的块地址在池生命周期内稳定。
//
//  空闲管理：每 slab 一张位图
//  --------------------------------------------------------------------------
//  不用侵入式 free list，因为链表节点要求每块至少 sizeof(void*) 字节，而
//  objectSize=1、alignment=1 时 chunkSize 只能是 1。位图把簿记成本挪到 slab
//  头部，使 chunkSize 严格等于 roundUp(objectSize, alignment)。
//  第 i 位为 1 表示第 i 块已借出；分配从 searchStart 起循环找第一个 0 位，
//  归还时把 searchStart 指回该块，因此刚归还的块会被优先复用。
//
//  复杂度与线程模型
//  --------------------------------------------------------------------------
//  Allocate 为 O(1) 均摊（当前 slab 有空闲块时）或 O(1) 追加；
//  Deallocate 需按地址定位所属 slab，为 O(slab 数)；
//  全部操作**不加锁**（与 Allocator.h 的池分配器一致），跨线程使用由外层加锁。
//
//  失败语义
//  --------------------------------------------------------------------------
//  所有路径都不抛异常：申请失败返回 nullptr，Reserve 返回实际成功的 slab 数。
//  构造参数非法（objectSize==0、objectsPerSlab==0、alignment 非 2 的幂）时
//  对象进入"无效"状态，此后 Allocate 恒返回 nullptr、Reserve 恒返回 0，
//  其余查询返回零值统计，析构 / Reset 仍然安全。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstddef>
#include <new>
#include <utility>

namespace ASL::Memory
{
    // ------------------------------------------------------------------------
    // SlabDetail —— 本头专用的无状态小工具（避免与 Allocator.h /
    // AlignedBuffer.h 的 Implementation 命名空间重名）
    // ------------------------------------------------------------------------
    namespace SlabDetail
    {
        /// <summary>判断 value 是否为 2 的幂；0 不算（对齐值必须至少为 1）。</summary>
        /// <param name="value">待判断的整数。</param>
        /// <returns>是 2 的幂时返回 true。</returns>
        inline bool IsPowerOfTwo(SizeType value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>
        /// 向系统申请 bytes 字节、按 alignment 对齐的内存。
        /// 使用 nothrow 重载：失败返回 nullptr 而不是抛 std::bad_alloc；
        /// 当 alignment 大于 alignof(std::max_align_t) 时走对齐版 new，否则走普通 new。
        /// </summary>
        /// <param name="bytes">字节数，必须大于 0。</param>
        /// <param name="alignment">2 的幂，且与实际块内偏移一致。</param>
        /// <returns>首地址；失败返回 nullptr。</returns>
        inline void* AllocateBlock(SizeType bytes, SizeType alignment) noexcept
        {
            if (alignment > alignof(std::max_align_t))
            {
                return ::operator new(bytes, std::align_val_t(alignment), std::nothrow);
            }
            return ::operator new(bytes, std::nothrow);
        }

        /// <summary>
        /// 释放 AllocateBlock 申请的内存。alignment 必须与申请时完全一致，
        /// 否则对齐版与普通版 delete 不匹配属于未定义行为。
        /// </summary>
        /// <param name="memory">AllocateBlock 返回的地址；nullptr 时直接返回。</param>
        /// <param name="alignment">申请时使用的对齐值。</param>
        inline void FreeBlock(void* memory, SizeType alignment) noexcept
        {
            if (memory == nullptr)
            {
                return;
            }
            if (alignment > alignof(std::max_align_t))
            {
                ::operator delete(memory, std::align_val_t(alignment));
                return;
            }
            ::operator delete(memory);
        }
    } // namespace SlabDetail

    // ------------------------------------------------------------------------
    //  SlabPoolStats —— 池的统计快照（纯值类型）
    // ------------------------------------------------------------------------
    /// <summary>
    /// SlabPool / TypedSlabPool / SizeClassPool 共用的统计快照。
    /// 除 PeakInUse 与 SlabAllocations 是累计值外，其余字段描述"当前"状态。
    /// </summary>
    struct SlabPoolStats
    {
        /// <summary>当前持有的 slab 数（Reset 后归零）。</summary>
        UInt64 SlabCount = 0;
        /// <summary>单个对象块的大小（字节，含对齐填充），等于 roundUp(objectSize, alignment)。</summary>
        UInt64 ChunkSize = 0;
        /// <summary>单个 slab 能容纳的对象块数。</summary>
        UInt64 ChunksPerSlab = 0;
        /// <summary>当前已借出的对象块数。</summary>
        UInt64 InUse = 0;
        /// <summary>当前空闲的对象块数（所有 slab 之和）。</summary>
        UInt64 FreeChunks = 0;
        /// <summary>历史峰值 InUse；累计值，Reset 与析构都不会把它抹掉。</summary>
        UInt64 PeakInUse = 0;
        /// <summary>累计向系统申请 slab 的次数；累计值，Reset 不会把它抹掉。</summary>
        UInt64 SlabAllocations = 0;

        /// <summary>
        /// 为对象块区域预留的总字节数 = SlabCount * ChunkSize * ChunksPerSlab。
        /// 只统计块区，不含每个 slab 头部的链表指针、位图与对齐填充，
        /// 因此是"实际占用"的下界。
        /// </summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt64 BytesReserved() const noexcept
        {
            return SlabCount * ChunkSize * ChunksPerSlab;
        }

        /// <summary>把全部字段拼成可读文本，便于日志与探针断言。</summary>
        /// <returns>
        /// 形如
        /// "SlabPoolStats{SlabCount=.. ChunkSize=.. ChunksPerSlab=.. InUse=.. FreeChunks=.. PeakInUse=.. SlabAllocations=.. BytesReserved=..}"
        /// 的文本。
        /// </returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder builder;
            builder.Append("SlabPoolStats{SlabCount=")
                   .Append(SlabCount)
                   .Append(" ChunkSize=")
                   .Append(ChunkSize)
                   .Append(" ChunksPerSlab=")
                   .Append(ChunksPerSlab)
                   .Append(" InUse=")
                   .Append(InUse)
                   .Append(" FreeChunks=")
                   .Append(FreeChunks)
                   .Append(" PeakInUse=")
                   .Append(PeakInUse)
                   .Append(" SlabAllocations=")
                   .Append(SlabAllocations)
                   .Append(" BytesReserved=")
                   .Append(BytesReserved())
                   .Append("}");
            return builder.ToStringMove();
        }
    };

    template <typename T>
    class TypedSlabPool;

    // ========================================================================
    //  SlabPool —— 定长块池
    // ========================================================================
    /// <summary>
    /// 以 slab 为单位向系统申请内存、按固定 chunkSize 切块借出的对象池。
    /// 单线程语义；所有接口不抛异常，失败返回 nullptr / 0。
    /// </summary>
    class SlabPool final
    {
    private:
        template <typename T>
        /// <summary>字段 <c>TypedSlabPool</c>：保存所属类型的状态。</summary>
        friend class TypedSlabPool;

        /// <summary>slab 头部：紧跟其后是位图，再之后（按 alignment 对齐）才是对象块区。</summary>
        struct SlabHeader
        {
            /// <summary>下一个 slab；池内单向链表，最新申请的排在头部。</summary>
            SlabHeader* next;
            /// <summary>本 slab 内仍空闲的块数。</summary>
            SizeType freeCount;
            /// <summary>分配扫描起点（块下标），归还时指回被归还的块以实现优先复用。</summary>
            SizeType searchStart;
        };

        /// <summary>构造时传入的对象尺寸（未对齐的原始请求值）。</summary>
        SizeType objectSize_ = 0;
        /// <summary>对象块的对齐边界。</summary>
        SizeType alignment_ = 0;
        /// <summary>单块实际占用 = roundUp(objectSize_, alignment_)。</summary>
        SizeType chunkSize_ = 0;
        /// <summary>单个 slab 的块数。</summary>
        UInt32 objectsPerSlab_ = 0;
        /// <summary>每个 slab 的位图字节数 = ceil(objectsPerSlab_ / 8)。</summary>
        SizeType bitmapBytes_ = 0;
        /// <summary>块区相对 slab 首地址的偏移（已按 alignment_ 对齐）。</summary>
        SizeType chunkOffset_ = 0;
        /// <summary>单个 slab 的总字节数 = chunkOffset_ + objectsPerSlab_ * chunkSize_。</summary>
        SizeType slabBytes_ = 0;

        /// <summary>slab 链表头。</summary>
        SlabHeader* slabs_ = nullptr;
        /// <summary>分配提示：最近仍有空闲块的 slab；为空表示需要重新扫描。</summary>
        SlabHeader* active_ = nullptr;

        /// <summary>当前 slab 数。</summary>
        UInt64 slabCount_ = 0;
        /// <summary>当前已借出块数。</summary>
        UInt64 inUse_ = 0;
        /// <summary>当前空闲块数（所有 slab 的 freeCount 之和）。</summary>
        UInt64 freeChunks_ = 0;
        /// <summary>历史峰值借出块数（累计值）。</summary>
        UInt64 peakInUse_ = 0;
        /// <summary>累计向系统申请 slab 的次数（累计值）。</summary>
        UInt64 slabAllocations_ = 0;
        /// <summary>构造参数是否合法；false 时一切分配请求直接失败。</summary>
        bool valid_ = false;

        /// <summary>取 slab 位图首字节（紧跟头部，无对齐要求）。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <returns>位图首字节指针。</returns>
        static unsigned char* BitmapOf(SlabHeader* slab) noexcept
        {
            return reinterpret_cast<unsigned char*>(slab) + sizeof(SlabHeader);
        }

        /// <summary>取只读位图首字节。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <returns>位图首字节指针。</returns>
        static const unsigned char* BitmapOf(const SlabHeader* slab) noexcept
        {
            return reinterpret_cast<const unsigned char*>(slab) + sizeof(SlabHeader);
        }

        /// <summary>取 slab 的块区首地址。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <returns>第 0 块地址；按 alignment_ 对齐。</returns>
        unsigned char* ChunkBase(SlabHeader* slab) const noexcept
        {
            return reinterpret_cast<unsigned char*>(slab) + chunkOffset_;
        }

        /// <summary>取 slab 的只读块区首地址。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <returns>第 0 块地址。</returns>
        const unsigned char* ChunkBase(const SlabHeader* slab) const noexcept
        {
            return reinterpret_cast<const unsigned char*>(slab) + chunkOffset_;
        }

        /// <summary>查询第 index 块是否已借出。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <param name="index">块下标，必须小于 objectsPerSlab_。</param>
        /// <returns>位图为 1 时返回 true。</returns>
        static bool IsAllocated(const SlabHeader* slab, SizeType index) noexcept
        {
            const unsigned char* bitmap = BitmapOf(slab);
            return (bitmap[index >> 3] & static_cast<unsigned char>(1u << (index & 7u))) != 0;
        }

        /// <summary>把第 index 块标记为已借出。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <param name="index">块下标。</param>
        static void SetAllocated(SlabHeader* slab, SizeType index) noexcept
        {
            unsigned char* bitmap = BitmapOf(slab);
            bitmap[index >> 3] = static_cast<unsigned char>(bitmap[index >> 3] | (1u << (index & 7u)));
        }

        /// <summary>把第 index 块标记为空闲。</summary>
        /// <param name="slab">所属 slab。</param>
        /// <param name="index">块下标。</param>
        static void ClearAllocated(SlabHeader* slab, SizeType index) noexcept
        {
            unsigned char* bitmap = BitmapOf(slab);
            bitmap[index >> 3] = static_cast<unsigned char>(bitmap[index >> 3] & ~(1u << (index & 7u)));
        }

        /// <summary>从 searchStart 起循环扫描，取出第一个空闲块并标记为已借出。</summary>
        /// <param name="slab">目标 slab，调用方保证 freeCount &gt; 0。</param>
        /// <returns>块下标；理论上不会失败。</returns>
        SizeType TakeFreeIndex(SlabHeader& slab) noexcept
        {
            SizeType index = slab.searchStart;
            for (SizeType scanned = 0; scanned < objectsPerSlab_; ++scanned)
            {
                if (!IsAllocated(&slab, index))
                {
                    SetAllocated(&slab, index);
                    slab.searchStart = (index + 1 < objectsPerSlab_) ? index + 1 : 0;
                    return index;
                }
                index = (index + 1 < objectsPerSlab_) ? index + 1 : 0;
            }
            return 0;   // 不可达：freeCount > 0 保证至少有一个 0 位
        }

        /// <summary>线性查找仍有空闲块的 slab（active_ 失效时使用）。</summary>
        /// <returns>找到的 slab；全部已满返回 nullptr。</returns>
        SlabHeader* FindSlabWithFree() const noexcept
        {
            for (SlabHeader* slab = slabs_; slab != nullptr; slab = slab->next)
            {
                if (slab->freeCount != 0)
                {
                    return slab;
                }
            }
            return nullptr;
        }

        /// <summary>
        /// 按地址定位所属 slab。只做整数比较，不对 void* 做指针算术。
        /// 复杂度 O(slab 数)：slab 之间不连续，无法用地址算术直接定位。
        /// </summary>
        /// <param name="pointer">待定位的块地址。</param>
        /// <returns>所属 slab；不属于本池时返回 nullptr。</returns>
        SlabHeader* FindSlab(void* pointer) const noexcept
        {
            const NativeUnsignedInteger address = reinterpret_cast<NativeUnsignedInteger>(pointer);
            const NativeUnsignedInteger span =
                static_cast<NativeUnsignedInteger>(objectsPerSlab_) * static_cast<NativeUnsignedInteger>(chunkSize_);
            for (SlabHeader* slab = slabs_; slab != nullptr; slab = slab->next)
            {
                const NativeUnsignedInteger base = reinterpret_cast<NativeUnsignedInteger>(ChunkBase(slab));
                if (address >= base && (address - base) < span)
                {
                    return slab;
                }
            }
            return nullptr;
        }

        /// <summary>申请一块新 slab 并清零位图；失败返回 false（不改变池状态）。</summary>
        /// <returns>成功时返回 true。</returns>
        bool EnsureSlab() noexcept
        {
            if (!valid_)
            {
                return false;
            }
            void* memory = SlabDetail::AllocateBlock(slabBytes_, alignment_);
            if (memory == nullptr)
            {
                return false;
            }

            SlabHeader* slab = ::new (memory) SlabHeader();
            slab->next = slabs_;
            slab->freeCount = objectsPerSlab_;
            slab->searchStart = 0;

            unsigned char* bitmap = BitmapOf(slab);
            for (SizeType index = 0; index < bitmapBytes_; ++index)
            {
                bitmap[index] = 0;
            }

            slabs_ = slab;
            active_ = slab;
            ++slabCount_;
            ++slabAllocations_;
            freeChunks_ += objectsPerSlab_;
            return true;
        }

        /// <summary>
        /// 遍历所有已借出的块并把地址交给 visitor。仅供 TypedSlabPool 在析构时
        /// 逐个调用元素析构函数使用，因此放在私有区并由 friend 授权。
        /// 回调收到的地址在回调期间保持有效；回调不得调用 Allocate / Deallocate。
        /// </summary>
        /// <typeparam name="TVisitor">形如 void(void*) 的可调用对象。</typeparam>
        /// <param name="visitor">访问器。</param>
        template <typename TVisitor>
        void VisitAllocatedChunks(TVisitor&& visitor) const
        {
            if (!valid_)
            {
                return;
            }
            for (const SlabHeader* slab = slabs_; slab != nullptr; slab = slab->next)
            {
                unsigned char* base = const_cast<unsigned char*>(ChunkBase(slab));
                for (SizeType index = 0; index < objectsPerSlab_; ++index)
                {
                    if (IsAllocated(slab, index))
                    {
                        visitor(base + index * chunkSize_);
                    }
                }
            }
        }

    public:
        /// <summary>
        /// 构造池并计算出块大小与 slab 布局；不向系统申请任何内存（首次 Allocate
        /// 或显式 Reserve 时才申请）。
        /// </summary>
        /// <param name="objectSize">
        /// 单个对象的字节数，必须大于 0。实际块大小会向上对齐到 alignment。
        /// </param>
        /// <param name="objectsPerSlab">每个 slab 的块数，必须大于 0，默认 64。</param>
        /// <param name="alignment">
        /// 块对齐边界（字节），必须是 2 的幂；默认 alignof(std::max_align_t)，
        /// 即系统 malloc 所能保证的自然对齐。
        /// </param>
        SlabPool(SizeType objectSize, UInt32 objectsPerSlab = 64,
                 SizeType alignment = alignof(std::max_align_t))
        {
            if (objectSize == 0 || objectsPerSlab == 0 || !SlabDetail::IsPowerOfTwo(alignment))
            {
                return;   // 参数非法：valid_ 保持 false，后续分配一律失败
            }

            const SizeType maxValue = NumericLimits::MaxValue<SizeType>();
            if (objectSize > maxValue - alignment)
            {
                return;   // AlignUp 会溢出
            }
            const SizeType chunkSize = ASL::Alignment::AlignUp(objectSize, alignment);
            if (static_cast<SizeType>(objectsPerSlab) > maxValue / chunkSize)
            {
                return;   // 块区字节数会溢出
            }

            const SizeType bitmapBytes = (static_cast<SizeType>(objectsPerSlab) + 7) / 8;
            const SizeType chunkOffset = ASL::Alignment::AlignUp(sizeof(SlabHeader) + bitmapBytes, alignment);
            const SizeType slabBytes = chunkOffset + static_cast<SizeType>(objectsPerSlab) * chunkSize;

            objectSize_ = objectSize;
            alignment_ = alignment;
            chunkSize_ = chunkSize;
            objectsPerSlab_ = objectsPerSlab;
            bitmapBytes_ = bitmapBytes;
            chunkOffset_ = chunkOffset;
            slabBytes_ = slabBytes;
            valid_ = true;
        }

        /// <summary>函数 <c>SlabPool</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SlabPool&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SlabPool(const SlabPool&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SlabPool&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SlabPool& operator=(const SlabPool&) = delete;

        /// <summary>析构时释放全部 slab；仍有未归还的块也直接丢弃（不再调用任何元素析构）。</summary>
        ~SlabPool() noexcept
        {
            Reset();
        }

        /// <summary>
        /// 借出一个对象块。空闲块耗尽时自动追加一个 slab。
        /// 返回的块内容未初始化，大小至少为 objectSize，地址按 alignment 对齐。
        /// </summary>
        /// <returns>块地址；池无效或系统内存不足时返回 nullptr。</returns>
        [[nodiscard]] void* Allocate()
        {
            if (!valid_)
            {
                return nullptr;
            }
            if (freeChunks_ == 0 && !EnsureSlab())
            {
                return nullptr;
            }

            SlabHeader* slab = active_;
            if (slab == nullptr || slab->freeCount == 0)
            {
                slab = FindSlabWithFree();
            }
            if (slab == nullptr)
            {
                return nullptr;   // 不可达：freeChunks_ > 0 时必有可用 slab
            }

            const SizeType index = TakeFreeIndex(*slab);
            --slab->freeCount;
            --freeChunks_;
            ++inUse_;
            if (inUse_ > peakInUse_)
            {
                peakInUse_ = inUse_;
            }

            // 提示只在仍有空闲块时保留，避免下次分配再扫一遍链表
            active_ = (slab->freeCount != 0) ? slab : nullptr;
            return ChunkBase(slab) + index * chunkSize_;
        }

        /// <summary>
        /// 归还一个由本池 Allocate 借出的块。块内容不析构、不清零，归还后立即可被
        /// 下一次 Allocate 复用（优先复用刚归还的块）。
        /// </summary>
        /// <remarks>
        /// pointer 必须来自本池且尚未归还，否则是未定义行为（双重归还会破坏统计）。
        /// 实现上对"不属于本池"与"未对齐到块边界"的地址静默忽略而不是崩溃，
        /// 但这不是可依赖的契约，只是把 UB 的后果限制在统计失真。
        /// </remarks>
        /// <param name="pointer">要归还的块地址；nullptr 时无操作。</param>
        void Deallocate(void* pointer) noexcept
        {
            if (pointer == nullptr || slabs_ == nullptr)
            {
                return;
            }
            SlabHeader* slab = FindSlab(pointer);
            if (slab == nullptr)
            {
                return;
            }

            const NativeUnsignedInteger address = reinterpret_cast<NativeUnsignedInteger>(pointer);
            const NativeUnsignedInteger base = reinterpret_cast<NativeUnsignedInteger>(ChunkBase(slab));
            const SizeType offset = static_cast<SizeType>(address - base);
            if (offset % chunkSize_ != 0)
            {
                return;   // 不是块首地址：UB 输入，忽略
            }
            const SizeType index = offset / chunkSize_;
            if (IsAllocated(slab, index) == false)
            {
                return;   // 双重归还：UB 输入，忽略以保持统计自洽
            }

            ClearAllocated(slab, index);
            ++slab->freeCount;
            ++freeChunks_;
            --inUse_;
            slab->searchStart = index;   // LIFO 风格：下次优先复用这一块
            active_ = slab;
        }

        /// <summary>
        /// 批量预分配 slabs 个 slab，用于把"首次分配时的系统调用"提前到初始化阶段。
        /// 逐个申请，遇到第一次失败即停止（失败后池仍可用，只是容量没达到预期）。
        /// </summary>
        /// <param name="slabs">希望追加的 slab 数；0 直接返回 0。</param>
        /// <returns>实际成功的 slab 数；池无效或内存不足时小于 slabs。</returns>
        UInt32 Reserve(UInt32 slabs)
        {
            UInt32 created = 0;
            while (created < slabs && EnsureSlab())
            {
                ++created;
            }
            return created;
        }

        /// <summary>
        /// 归还所有块并释放全部 slab（等价于"清空池"）。可重复调用，对空池无操作。
        /// SlabCount / InUse / FreeChunks 归零，PeakInUse 与 SlabAllocations
        /// 是累计值，保留不变；之后可继续 Allocate，会按需重新申请 slab。
        /// </summary>
        void Reset() noexcept
        {
            SlabHeader* slab = slabs_;
            while (slab != nullptr)
            {
                SlabHeader* next = slab->next;
                slab->~SlabHeader();
                SlabDetail::FreeBlock(slab, alignment_);
                slab = next;
            }
            slabs_ = nullptr;
            active_ = nullptr;
            slabCount_ = 0;
            inUse_ = 0;
            freeChunks_ = 0;
        }

        /// <summary>读取当前统计快照（值语义，可安全保存到日志）。</summary>
        /// <returns>统计快照。</returns>
        [[nodiscard]] SlabPoolStats Stats() const noexcept
        {
            SlabPoolStats stats;
            stats.SlabCount = slabCount_;
            stats.ChunkSize = static_cast<UInt64>(chunkSize_);
            stats.ChunksPerSlab = static_cast<UInt64>(objectsPerSlab_);
            stats.InUse = inUse_;
            stats.FreeChunks = freeChunks_;
            stats.PeakInUse = peakInUse_;
            stats.SlabAllocations = slabAllocations_;
            return stats;
        }

        /// <summary>构造时请求的对象字节数（未对齐的原始值）。</summary>
        /// <returns>objectSize；池无效时返回 0。</returns>
        [[nodiscard]] SizeType ObjectSize() const noexcept
        {
            return objectSize_;
        }

        /// <summary>块对齐边界；池无效时返回 0。</summary>
        /// <returns>alignment。</returns>
        [[nodiscard]] SizeType Alignment() const noexcept
        {
            return alignment_;
        }
    };

    // ========================================================================
    //  TypedSlabPool<T> —— 类型化包装
    // ========================================================================
    /// <summary>
    /// 把 SlabPool 包装成 T 的对象池：Create 负责 placement new，Destroy 负责
    /// 显式析构后归还块。块大小取 sizeof(T)，对齐取 alignof(T)。
    /// 单线程语义；接口本身不抛异常（构造 T 抛出的异常被吞掉并返回 nullptr）。
    /// </summary>
    /// <typeparam name="T">对象类型；其析构函数不应抛出。</typeparam>
    template <typename T>
    class TypedSlabPool final
    {
    private:
        /// <summary>底层未类型化池。</summary>
        SlabPool pool_;

    public:
        /// <summary>构造池；不申请内存，首次 Create 时才追加 slab。</summary>
        /// <param name="objectsPerSlab">每个 slab 的对象数，必须大于 0，默认 64。</param>
        explicit TypedSlabPool(UInt32 objectsPerSlab = 64)
            : pool_(sizeof(T), objectsPerSlab, alignof(T))
        {}

        /// <summary>构造 <c>TypedSlabPool</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TypedSlabPool&amp;</c>。</param>
        TypedSlabPool(const TypedSlabPool&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const TypedSlabPool&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        TypedSlabPool& operator=(const TypedSlabPool&) = delete;

        /// <summary>
        /// 析构时先对所有仍存活的对象调用其析构函数，再释放全部 slab。
        /// 这一行为保证"借出后忘记 Destroy"不会跳过业务析构（但请优先显式
        /// Destroy，因为逐个析构需要遍历每个 slab 的位图）。
        /// 注意：析构顺序为 slab 链表顺序（最新 slab 在前）内的块下标升序，
        /// 不是创建顺序；若 T 的析构依赖创建顺序，请自行管理生命周期。
        /// </summary>
        ~TypedSlabPool() noexcept
        {
            pool_.VisitAllocatedChunks([](void* memory) noexcept
            {
                static_cast<T*>(memory)->~T();
            });
        }

        /// <summary>借出一个块并在其中构造 T。</summary>
        /// <typeparam name="TArgs">构造参数类型。</typeparam>
        /// <param name="args">转发给 T 的构造函数。</param>
        /// <returns>对象地址；池无效、内存不足或 T 的构造抛出异常时返回 nullptr（此时块已归还）。</returns>
        template <typename... TArgs>
        [[nodiscard]] T* Create(TArgs&&... args)
        {
            void* memory = pool_.Allocate();
            if (memory == nullptr)
            {
                return nullptr;
            }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
            try
            {
                return ::new (memory) T(std::forward<TArgs>(args)...);
            }
            catch (...)
            {
                pool_.Deallocate(memory);
                return nullptr;
            }
#else
            return ::new (memory) T(std::forward<TArgs>(args)...);
#endif
        }

        /// <summary>调用 object 的析构函数并归还其块。nullptr 时无操作。</summary>
        /// <param name="object">由本池 Create 返回且尚未 Destroy 的对象。</param>
        void Destroy(T* object) noexcept
        {
            if (object == nullptr)
            {
                return;
            }
            object->~T();
            pool_.Deallocate(object);
        }

        /// <summary>读取底层池的统计；InUse 即当前存活对象数。</summary>
        /// <returns>统计快照。</returns>
        [[nodiscard]] SlabPoolStats Stats() const noexcept
        {
            return pool_.Stats();
        }

        /// <summary>当前存活对象数（已 Create 且未 Destroy）。</summary>
        /// <returns>存活对象个数。</returns>
        [[nodiscard]] SizeType LiveCount() const noexcept
        {
            return static_cast<SizeType>(pool_.Stats().InUse);
        }
    };

    // ========================================================================
    //  SizeClassPool —— 按尺寸分级的通用小块池
    // ========================================================================
    /// <summary>
    /// 按 8 / 16 / 32 / 64 / 128 / 256 / 512 / 1024 字节分级的小块分配器：
    /// 请求向上归入最小的够用级别，超过 1024 字节的请求直连系统分配。
    /// 单线程语义；接口不抛异常，失败返回 nullptr。
    /// </summary>
    /// <remarks>
    /// API 契约：Deallocate 必须传回与 Allocate **完全一致**的 size。
    /// 误传的后果：
    ///   1. 误传后仍落在同一级别（例如 20 与 24 都归 32 级）—— 行为正确；
    ///   2. 落到别的级别（例如 20 传成 40）—— 指针不属于该级别池，
    ///      SlabPool::Deallocate 会静默忽略，块永远不回池（泄漏），但不崩溃；
    ///   3. 大块与小块的 size 互相误传（1024 与 1025）—— 一边是池内指针、
    ///      一边是系统指针，属于未定义行为，可能直接破坏堆。
    /// 因此 size 必须由调用方保存，不能"猜"。
    /// </remarks>
    class SizeClassPool final
    {
    public:
        /// <summary>分级数量：8 到 1024 共 8 级。</summary>
        static constexpr SizeType ClassCount = 8;
        /// <summary>最大分级字节数；超过它的请求走直分配。</summary>
        static constexpr SizeType LargestClass = 1024;

    private:
        /// <summary>一个分级：固定尺寸的 SlabPool。构造函数用于在数组成员里指定级别大小。</summary>
        struct Bucket
        {
            /// <summary>该级别对应的定长池。</summary>
            SlabPool pool;

            /// <summary>按级别大小构造池；对齐取 alignof(std::max_align_t)。</summary>
            /// <param name="sizeClass">该级别的块大小（8 的倍数，2 的幂）。</param>
            /// <param name="objectsPerSlab">每 slab 块数。</param>
            explicit Bucket(SizeType sizeClass, UInt32 objectsPerSlab)
                : pool(sizeClass, objectsPerSlab, alignof(std::max_align_t))
            {}
        };

        /// <summary>8 个分级的池，下标 i 对应 8 &lt;&lt; i 字节。</summary>
        Bucket buckets_[ClassCount];
        /// <summary>超过最大分级的直分配次数（累计值）。</summary>
        UInt64 largeAllocations_ = 0;

        /// <summary>第 index 级（0 基）的块大小。</summary>
        /// <param name="index">级别下标，必须小于 ClassCount。</param>
        /// <returns>8 &lt;&lt; index。</returns>
        static SizeType ClassSizeAt(SizeType index) noexcept
        {
            return static_cast<SizeType>(8) << index;
        }

        /// <summary>把 1..1024 的请求向上归入级别：返回最小的满足 ClassSizeAt(i) &gt;= size 的 i。</summary>
        /// <param name="size">请求字节数，调用方保证 1 &lt;= size &lt;= LargestClass。</param>
        /// <returns>级别下标。</returns>
        static SizeType ClassIndexFor(SizeType size) noexcept
        {
            SizeType index = 0;
            while (ClassSizeAt(index) < size)
            {
                ++index;
            }
            return index;
        }

    public:
        /// <summary>
        /// 构造 8 个分级池；不申请内存，各级在首次使用时各自追加 slab。
        /// </summary>
        /// <param name="objectsPerSlab">每级每 slab 的块数，必须大于 0，默认 64。</param>
        explicit SizeClassPool(UInt32 objectsPerSlab = 64)
            : buckets_{
                  Bucket(8, objectsPerSlab),
                  Bucket(16, objectsPerSlab),
                  Bucket(32, objectsPerSlab),
                  Bucket(64, objectsPerSlab),
                  Bucket(128, objectsPerSlab),
                  Bucket(256, objectsPerSlab),
                  Bucket(512, objectsPerSlab),
                  Bucket(1024, objectsPerSlab)}
        {}

        /// <summary>构造 <c>SizeClassPool</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SizeClassPool&amp;</c>。</param>
        SizeClassPool(const SizeClassPool&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SizeClassPool&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SizeClassPool& operator=(const SizeClassPool&) = delete;

        /// <summary>
        /// 借出至少 size 字节的块。size 归入对应级别池；超过 1024 时直接走
        /// 系统分配（对齐为 alignof(std::max_align_t)，不支持更大的对齐请求）。
        /// </summary>
        /// <param name="size">请求字节数；0 返回 nullptr。</param>
        /// <returns>块地址；内存不足时返回 nullptr。</returns>
        [[nodiscard]] void* Allocate(SizeType size)
        {
            if (size == 0)
            {
                return nullptr;
            }
            if (size > LargestClass)
            {
                void* memory = SlabDetail::AllocateBlock(size, alignof(std::max_align_t));
                if (memory == nullptr)
                {
                    return nullptr;
                }
                ++largeAllocations_;
                return memory;
            }
            return buckets_[ClassIndexFor(size)].pool.Allocate();
        }

        /// <summary>
        /// 归还由 Allocate(size) 借出的块。size 必须与申请时完全一致，
        /// 否则见类注释中的误传后果（泄漏或未定义行为）。
        /// </summary>
        /// <param name="pointer">块地址；nullptr 时无操作。</param>
        /// <param name="size">申请时的字节数，必须与 Allocate 的实参一致。</param>
        void Deallocate(void* pointer, SizeType size) noexcept
        {
            if (pointer == nullptr || size == 0)
            {
                return;
            }
            if (size > LargestClass)
            {
                SlabDetail::FreeBlock(pointer, alignof(std::max_align_t));
                return;
            }
            buckets_[ClassIndexFor(size)].pool.Deallocate(pointer);
        }

        /// <summary>
        /// 读取 size 所属级别的统计。超过最大分级（或 size == 0）时没有对应级别，
        /// 返回只填了 ChunkSize（= size）的空统计；直分配次数请查 LargeAllocations()。
        /// </summary>
        /// <param name="size">请求字节数。</param>
        /// <returns>该级别的统计快照。</returns>
        [[nodiscard]] SlabPoolStats StatsFor(SizeType size) const
        {
            if (size == 0 || size > LargestClass)
            {
                SlabPoolStats stats;
                stats.ChunkSize = static_cast<UInt64>(size);
                return stats;
            }
            return buckets_[ClassIndexFor(size)].pool.Stats();
        }

        /// <summary>分级数量，恒为 8（8 / 16 / 32 / 64 / 128 / 256 / 512 / 1024）。</summary>
        /// <returns>分级数。</returns>
        [[nodiscard]] SizeType SizeClassCount() const noexcept
        {
            return ClassCount;
        }

        /// <summary>超过最大分级的直分配次数（累计值，Deallocate 不回退）。</summary>
        /// <returns>直分配次数。</returns>
        [[nodiscard]] UInt64 LargeAllocations() const noexcept
        {
            return largeAllocations_;
        }
    };
}  // namespace ASL::Memory
