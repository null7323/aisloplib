#pragma once

// ============================================================================
//  ASL/Memory/ConcurrentAllocators.h
//  面向多线程与高频小对象的并发分配器
//
//  为什么需要这一组
//  --------------------------------------------------------------------------
//  Allocator.h 里的 PoolAllocator / GrowingPoolAllocator / ArenaAllocator /
//  StackAllocator 都是**单线程**的：freeList 是裸指针，多线程同时申请会直接
//  破坏链表。DefaultAllocator（malloc/free）线程安全但每次都要走系统分配器
//  的全局锁，链表/树这类"一个节点一次分配"的容器在并发下开销很大。
//
//  这一组提供四种不同取舍：
//
//    1. ThreadLocalPoolAllocator —— **最快**。每线程无锁自由链表，按批从全局
//       仓库取槽；释放进本线程链表，跨线程释放也安全（槽归全局仓库所有）。
//       适合：各线程自己申请自己释放、生命周期短的节点。
//    2. ShardedPoolAllocator —— **跨线程释放友好**。16 个分片各一把锁，
//       槽头记录归属分片；A 线程申请、B 线程释放也不会串到别的分片。
//       适合：生产者/消费者、任务队列节点。
//    3. ConcurrentBumpAllocator —— **只分配不回收**。原子 fetch_add 定位槽，
//       快路径完全无锁，只有每个块用完一次才加锁；Reset() 一次性归还。
//       适合：并行构建只读索引、请求级 arena。
//    4. SynchronizedAllocator —— 给 Allocator.h 里**任意**分配器套一层互斥，
//       把单线程池变成线程安全的，代价是一把全局锁。
//
//  统一约定（与 Allocator.h 的池分配器一致）
//  --------------------------------------------------------------------------
//    * count == 0 → nullptr；count == 1 → 走池槽（本组分配器不会因池空返回
//      nullptr，而是向系统申请新一批，除非系统分配失败）；
//    * count > 1  → 直接走 AlignedMemory（连续多元素请求不该切碎到池里），
//      释放时也按 count 判断，所以 Deallocate 不需要读取槽头就能分流；
//    * 分配器是**类型策略**：容器只保存类型，状态是每 T/参数组合一份的
//      进程级单例（AllocatorTraits<A>::Instance()）。因此 IsAlwaysEqual = true；
//    * 所有分配器提供 Rebind<U>；本组头不修改 Allocator.h 的任何既有类型；
//    * ReleaseAll()/Reset() 必须在**所有工作线程退出、且不再持有池内存**后
//      调用，否则会释放仍在使用的块。普通用法无需调用（进程退出由 OS 回收）。
// ============================================================================

#include "../Core/Types.h"
#include "Allocator.h"

#include <atomic>
#include <mutex>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Memory
{
    namespace ConcurrentAllocatorDetail
    {
        /// <summary>空闲槽链表节点；占用槽的前 sizeof(FreeNode) 字节被复用。</summary>
        struct FreeNode
        {
            /// <summary>下一个空闲槽。</summary>
            FreeNode* next;
        };

        /// <summary>底层大块的头（挂在全局状态上用于统一释放 / 统计）。</summary>
        struct BlockHeader
        {
            /// <summary>下一个大块。</summary>
            BlockHeader* next;
            /// <summary>本块向系统申请的字节数。</summary>
            SizeType byteSize;
            /// <summary>本块申请时使用的对齐。</summary>
            SizeType alignment;
        };

        /// <summary>把若干地址串成 LIFO 空闲链表，返回链表头。</summary>
        /// <param name="base">首槽地址。</param>
        /// <param name="count">槽数。</param>
        /// <param name="stride">槽跨距（字节）。</param>
        /// <returns>链表头。</returns>
        inline FreeNode* LinkSlots(unsigned char* base, SizeType count, SizeType stride) noexcept
        {
            FreeNode* head = nullptr;
            for (SizeType i = 0; i < count; ++i)
            {
                FreeNode* node = reinterpret_cast<FreeNode*>(base + i * stride);
                node->next = head;
                head = node;
            }
            return head;
        }

        /// <summary>把一条本地链表整体挂到全局链表（避免逐节点加锁）。</summary>
        /// <param name="globalHead">全局链表头指针。</param>
        /// <param name="localHead">本地链表头。</param>
        /// <returns>本地链表的尾节点（挂接后不用再遍历）。</returns>
        inline void SpliceList(FreeNode*& globalHead, FreeNode* localHead) noexcept
        {
            if (localHead == nullptr)
            {
                return;
            }
            FreeNode* tail = localHead;
            while (tail->next != nullptr)
            {
                tail = tail->next;
            }
            tail->next = globalHead;
            globalHead = localHead;
        }
    }

    // ========================================================================
    //  1. ThreadLocalPoolAllocator —— 每线程无锁池
    // ========================================================================

    /// <summary>线程本地缓存池：热路径零锁、零系统调用，按批补充槽位。</summary>
    /// <typeparam name="T">元素类型（池按单节点优化）。</typeparam>
    /// <typeparam name="BatchSlots">每次向全局/系统补充的槽数。</typeparam>
    template <typename T, SizeType BatchSlots = 64>
    class ThreadLocalPoolAllocator
    {
        static_assert(BatchSlots > 0, "BatchSlots must be greater than zero.");

    private:
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = ConcurrentAllocatorDetail::FreeNode;
        /// <summary>别名 <c>Block</c>：等价于声明中的目标类型。</summary>
        using Block = ConcurrentAllocatorDetail::BlockHeader;

        /// <summary>槽布局计算（同时满足 T 与 FreeNode/Block 的对齐）。</summary>
        struct Layout
        {
            /// <summary>函数 <c>alignof</c>：按参数完成对应操作。</summary>
            /// <param name="T">输入参数 <c>T</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType BaseAlignment =
                alignof(T) > alignof(Node)
                    ? (alignof(T) > alignof(Block) ? alignof(T) : alignof(Block))
                    : (alignof(Node) > alignof(Block) ? alignof(Node) : alignof(Block));
            /// <summary>函数 <c>AlignUp</c>：按参数完成对应操作。</summary>
            /// <param name="BaseAlignment">输入参数 <c>BaseAlignment</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType Payload =
                Alignment::AlignUp(sizeof(T) > sizeof(Node) ? sizeof(T) : sizeof(Node), BaseAlignment);
            /// <summary>函数 <c>AlignUp</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>sizeof(Block)</c>。</param>
            /// <param name="BaseAlignment">输入参数 <c>BaseAlignment</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType Header =
                Alignment::AlignUp(sizeof(Block), BaseAlignment);
            /// <summary>相邻槽的字节跨距。</summary>
            static constexpr SizeType Stride = Payload;
        };

        /// <summary>进程级仓库：共享空闲链表 + 全部底层块。</summary>
        struct GlobalState
        {
            /// <summary>保护共享链表的互斥量（热路径不经过）。</summary>
            std::mutex mutex;
            /// <summary>其他线程归还的空闲槽。</summary>
            Node* sharedFree = nullptr;
            /// <summary>共享链表中的槽数（近似值，只用于统计）。</summary>
            SizeType sharedCount = 0;
            /// <summary>全部底层块链表。</summary>
            Block* blocks = nullptr;
            /// <summary>已申请的块数。</summary>
            SizeType blockCount = 0;
            /// <summary>是否仍在服务（进程退出时置 false，阻止 TLS 析构再访问）。</summary>
            std::atomic<bool> alive{true};
            /// <summary>代际：ReleaseAll 之后自增，使残留的 TLS 缓存失效。</summary>
            std::atomic<SizeType> generation{0};

            /// <summary>释放全部底层块；要求无并发访问。</summary>
            ~GlobalState()
            {
                alive.store(false, std::memory_order_release);
                Block* current = blocks;
                while (current != nullptr)
                {
                    Block* next = current->next;
                    AlignedMemory::Deallocate(current, current->byteSize, current->alignment);
                    current = next;
                }
                blocks = nullptr;
                blockCount = 0;
                sharedFree = nullptr;
            }
        };

        /// <summary>每类型一份的进程级仓库。</summary>
        /// <returns>仓库引用。</returns>
        static GlobalState& Global()
        {
            static GlobalState state;
            return state;
        }

        /// <summary>向系统申请一批槽，并把剩余槽挂进共享链表。</summary>
        /// <returns>可立即返回给调用方的一个槽；失败返回 nullptr。</returns>
        static Node* Grow()
        {
            GlobalState& state = Global();
            if (!state.alive.load(std::memory_order_acquire))
            {
                return nullptr;
            }
            const SizeType bytes = Layout::Header + BatchSlots * Layout::Stride;
            void* raw = AlignedMemory::Allocate(bytes, Layout::BaseAlignment);
            if (raw == nullptr)
            {
                return nullptr;
            }
            Block* block = ::new (raw) Block();
            block->byteSize = bytes;
            block->alignment = Layout::BaseAlignment;
            unsigned char* slots = static_cast<unsigned char*>(raw) + Layout::Header;

            std::lock_guard<std::mutex> lock(state.mutex);
            block->next = state.blocks;
            state.blocks = block;
            ++state.blockCount;
            Node* rest = ConcurrentAllocatorDetail::LinkSlots(slots + Layout::Stride,
                                                              BatchSlots - 1, Layout::Stride);
            ConcurrentAllocatorDetail::SpliceList(state.sharedFree, rest);
            state.sharedCount += BatchSlots - 1;
            return reinterpret_cast<Node*>(slots);
        }

        /// <summary>从共享链表批量取槽（一次加锁，最多 BatchSlots 个）。</summary>
        /// <returns>取到的链表头。</returns>
        static Node* TakeBatch()
        {
            GlobalState& state = Global();
            std::lock_guard<std::mutex> lock(state.mutex);
            Node* head = state.sharedFree;
            if (head == nullptr)
            {
                return nullptr;
            }
            Node* current = head;
            SizeType taken = 1;
            while (taken < BatchSlots && current->next != nullptr)
            {
                current = current->next;
                ++taken;
            }
            state.sharedFree = current->next;
            current->next = nullptr;
            state.sharedCount = (state.sharedCount > taken) ? state.sharedCount - taken : 0;
            return head;
        }

        /// <summary>把一条本地链表归还到共享链表；仓库已析构时直接放弃。</summary>
        /// <param name="head">本地链表头。</param>
        static void ReturnBatch(Node* head) noexcept
        {
            if (head == nullptr)
            {
                return;
            }
            GlobalState& state = Global();
            if (!state.alive.load(std::memory_order_acquire))
            {
                return;
            }
            std::lock_guard<std::mutex> lock(state.mutex);
            ConcurrentAllocatorDetail::SpliceList(state.sharedFree, head);
        }

        /// <summary>线程退出时把本地缓存归还共享池。</summary>
        struct ThreadCache
        {
            /// <summary>本线程空闲槽链表。</summary>
            Node* free = nullptr;
            /// <summary>这些槽所属的仓库代际。</summary>
            SizeType generation = 0;

            /// <summary>析构时归还；若 ReleaseAll 已释放底层块则直接丢弃，不碰悬垂链表。</summary>
            ~ThreadCache()
            {
                GlobalState& state = Global();
                if (state.alive.load(std::memory_order_acquire) &&
                    state.generation.load(std::memory_order_acquire) == generation)
                {
                    ReturnBatch(free);
                }
                free = nullptr;
            }
        };

        /// <summary>每类型每线程一份的本地缓存。</summary>
        /// <returns>缓存引用。</returns>
        static ThreadCache& Cache()
        {
            // 先构造进程级仓库：C++ 的析构顺序是构造的逆序，
            // 这样主线程退出时 TLS 缓存先析构（要归还槽），仓库后析构。
            GlobalState& state = Global();
            static thread_local ThreadCache cache;
            const SizeType current = state.generation.load(std::memory_order_acquire);
            if (cache.generation != current)
            {
                // ReleaseAll 之后旧缓存里的槽可能已随块一起释放，直接丢弃
                cache.free = nullptr;
                cache.generation = current;
            }
            return cache;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>重绑定到其它元素类型。</summary>
        template <typename U>
        struct Rebind
        {
            /// <summary>重绑定后的分配器类型。</summary>
            using Other = ThreadLocalPoolAllocator<U, BatchSlots>;
        };

        /// <summary>每批补充的槽数。</summary>
        static constexpr SizeType BatchSize = BatchSlots;
        /// <summary>分配器传播策略：全局状态，所有实例等价。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>分配器传播策略：移动赋值不传播。</summary>
        static constexpr bool PropagateOnMoveAssignment = false;
        /// <summary>分配器传播策略：交换不传播。</summary>
        static constexpr bool PropagateOnSwap = false;
        /// <summary>所有实例共享同一进程级状态。</summary>
        static constexpr bool IsAlwaysEqual = true;

        /// <summary>构造分配器（无成员状态）。</summary>
        ThreadLocalPoolAllocator() noexcept = default;

        /// <summary>申请 count 个元素；单元素走无锁 TLS 池。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>首元素地址；失败返回 nullptr。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0)
            {
                return nullptr;
            }
            if (count != 1)
            {
                return static_cast<T*>(AlignedMemory::Allocate(count * sizeof(T), alignof(T)));
            }
            ThreadCache& cache = Cache();
            if (cache.free == nullptr)
            {
                cache.free = TakeBatch();
                if (cache.free == nullptr)
                {
                    Node* single = Grow();
                    if (single == nullptr)
                    {
                        return nullptr;
                    }
                    single->next = nullptr;
                    return reinterpret_cast<T*>(single);
                }
            }
            Node* node = cache.free;
            cache.free = node->next;
            node->next = nullptr;
            return reinterpret_cast<T*>(node);
        }

        /// <summary>释放 count 个元素；单元素无锁归还本线程缓存。</summary>
        /// <param name="ptr">元素地址。</param>
        /// <param name="count">元素个数。</param>
        void Deallocate(T* ptr, SizeType count) noexcept
        {
            if (ptr == nullptr || count == 0)
            {
                return;
            }
            if (count != 1)
            {
                AlignedMemory::Deallocate(ptr, count * sizeof(T), alignof(T));
                return;
            }
            Node* node = reinterpret_cast<Node*>(ptr);
            node->next = Cache().free;
            Cache().free = node;
        }

        /// <summary>单次分配上限。</summary>
        /// <returns>元素个数上限。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        /// <summary>已申请的底层块数（诊断用）。</summary>
        /// <returns>块数。</returns>
        [[nodiscard]] static SizeType BlockCount() noexcept
        {
            std::lock_guard<std::mutex> lock(Global().mutex);
            return Global().blockCount;
        }

        /// <summary>清空共享链表并释放全部底层块；必须先结束所有并发访问。</summary>
        static void ReleaseAll() noexcept
        {
            GlobalState& state = Global();
            // 调用线程的 TLS 缓存必须先清空：这些槽即将随底层块一起释放，
            // 若留到进程退出时由 ThreadCache 析构去遍历就是 use-after-free。
            Cache().free = nullptr;
            state.generation.fetch_add(1, std::memory_order_acq_rel);
            std::lock_guard<std::mutex> lock(state.mutex);
            Block* current = state.blocks;
            while (current != nullptr)
            {
                Block* next = current->next;
                AlignedMemory::Deallocate(current, current->byteSize, current->alignment);
                current = next;
            }
            state.blocks = nullptr;
            state.blockCount = 0;
            state.sharedFree = nullptr;
            state.sharedCount = 0;
        }
    };

    // ========================================================================
    //  2. ShardedPoolAllocator —— 分片锁池（跨线程释放安全）
    // ========================================================================

    /// <summary>分片锁池：每个槽头记录归属分片，任意线程都可安全释放。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="ShardCount">分片数（2 的幂附近即可）。</typeparam>
    /// <typeparam name="BatchSlots">分片每次补充的槽数。</typeparam>
    template <typename T, SizeType ShardCount = 16, SizeType BatchSlots = 64>
    class ShardedPoolAllocator
    {
        static_assert(ShardCount > 0, "ShardCount must be greater than zero.");
        static_assert(BatchSlots > 0, "BatchSlots must be greater than zero.");

    private:
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = ConcurrentAllocatorDetail::FreeNode;
        /// <summary>别名 <c>Block</c>：等价于声明中的目标类型。</summary>
        using Block = ConcurrentAllocatorDetail::BlockHeader;

        /// <summary>槽头：T* 之前固定 Header 字节处，用于反查归属分片。</summary>
        struct SlotHeader
        {
            /// <summary>归属分片下标。</summary>
            UInt32 shard;
            /// <summary>魔数，防止把外来指针误当池槽。</summary>
            UInt32 magic;
        };

        /// <summary>槽布局。</summary>
        struct Layout
        {
            /// <summary>函数 <c>alignof</c>：按参数完成对应操作。</summary>
            /// <param name="T">输入参数 <c>T</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType BaseAlignment =
                alignof(T) > alignof(Node)
                    ? (alignof(T) > alignof(Block) ? alignof(T) : alignof(Block))
                    : (alignof(Node) > alignof(Block) ? alignof(Node) : alignof(Block));
            /// <summary>函数 <c>AlignUp</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>sizeof(SlotHeader)</c>。</param>
            /// <param name="BaseAlignment">输入参数 <c>BaseAlignment</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType Header =
                Alignment::AlignUp(sizeof(SlotHeader), BaseAlignment);
            /// <summary>函数 <c>AlignUp</c>：按参数完成对应操作。</summary>
            /// <param name="BaseAlignment">输入参数 <c>BaseAlignment</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType Payload =
                Alignment::AlignUp(sizeof(T) > sizeof(Node) ? sizeof(T) : sizeof(Node), BaseAlignment);
            /// <summary>相邻槽的字节跨距（含槽头）。</summary>
            static constexpr SizeType Stride = Header + Payload;
        };

        static constexpr UInt32 SlotMagic = 0x58434C50u;   // "ASLP"

        /// <summary>单个分片：一把锁 + 一条空闲链。</summary>
        struct Shard
        {
            /// <summary>保护本分片的互斥量。</summary>
            std::mutex mutex;
            /// <summary>本分片空闲槽链表。</summary>
            Node* free = nullptr;
        };

        /// <summary>进程级状态。</summary>
        struct GlobalState
        {
            /// <summary>全部分片。</summary>
            Shard shards[ShardCount];
            /// <summary>轮询计数器，用于选择分片。</summary>
            std::atomic<SizeType> nextShard{0};
            /// <summary>保护块链表的互斥量。</summary>
            std::mutex blockMutex;
            /// <summary>全部底层块。</summary>
            Block* blocks = nullptr;
            /// <summary>已申请的块数。</summary>
            SizeType blockCount = 0;
        };

        /// <summary>每类型一份的进程级状态。</summary>
        /// <returns>状态引用。</returns>
        static GlobalState& Global()
        {
            static GlobalState state;
            return state;
        }

        /// <summary>为某个分片补充一批槽。</summary>
        /// <param name="shard">分片下标。</param>
        /// <param name="state">全局状态。</param>
        /// <returns>成功时 true。</returns>
        static bool AddBatch(SizeType shard, GlobalState& state)
        {
            const SizeType bytes = Alignment::AlignUp(sizeof(Block), Layout::BaseAlignment) +
                                   BatchSlots * Layout::Stride;
            void* raw = AlignedMemory::Allocate(bytes, Layout::BaseAlignment);
            if (raw == nullptr)
            {
                return false;
            }
            Block* block = ::new (raw) Block();
            block->byteSize = bytes;
            block->alignment = Layout::BaseAlignment;
            unsigned char* slots = static_cast<unsigned char*>(raw) +
                                   Alignment::AlignUp(sizeof(Block), Layout::BaseAlignment);
            for (SizeType i = 0; i < BatchSlots; ++i)
            {
                unsigned char* slot = slots + i * Layout::Stride;
                SlotHeader* header = reinterpret_cast<SlotHeader*>(slot);
                header->shard = static_cast<UInt32>(shard);
                header->magic = SlotMagic;
                Node* node = reinterpret_cast<Node*>(slot + Layout::Header);
                node->next = state.shards[shard].free;
                state.shards[shard].free = node;
            }
            std::lock_guard<std::mutex> lock(state.blockMutex);
            block->next = state.blocks;
            state.blocks = block;
            ++state.blockCount;
            return true;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>重绑定到其它元素类型。</summary>
        template <typename U>
        struct Rebind
        {
            /// <summary>重绑定后的分配器类型。</summary>
            using Other = ShardedPoolAllocator<U, ShardCount, BatchSlots>;
        };

        /// <summary>分片数。</summary>
        static constexpr SizeType ShardTotal = ShardCount;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnMoveAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnSwap = false;
        /// <summary>所有实例共享同一进程级状态。</summary>
        static constexpr bool IsAlwaysEqual = true;

        /// <summary>构造分配器（无成员状态）。</summary>
        ShardedPoolAllocator() noexcept = default;

        /// <summary>申请 count 个元素；单元素走分片池。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>首元素地址；失败返回 nullptr。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0)
            {
                return nullptr;
            }
            if (count != 1)
            {
                return static_cast<T*>(AlignedMemory::Allocate(count * sizeof(T), alignof(T)));
            }
            GlobalState& state = Global();
            const SizeType shard = state.nextShard.fetch_add(1, std::memory_order_relaxed) % ShardCount;
            Shard& bucket = state.shards[shard];
            std::lock_guard<std::mutex> lock(bucket.mutex);
            if (bucket.free == nullptr && !AddBatch(shard, state))
            {
                return nullptr;
            }
            Node* node = bucket.free;
            bucket.free = node->next;
            node->next = nullptr;
            return reinterpret_cast<T*>(node);
        }

        /// <summary>释放 count 个元素；按槽头反查分片，跨线程也安全。</summary>
        /// <param name="ptr">元素地址。</param>
        /// <param name="count">元素个数。</param>
        void Deallocate(T* ptr, SizeType count) noexcept
        {
            if (ptr == nullptr || count == 0)
            {
                return;
            }
            if (count != 1)
            {
                AlignedMemory::Deallocate(ptr, count * sizeof(T), alignof(T));
                return;
            }
            SlotHeader* header = reinterpret_cast<SlotHeader*>(
                reinterpret_cast<unsigned char*>(ptr) - Layout::Header);
            if (header->magic != SlotMagic || header->shard >= ShardCount)
            {
                AlignedMemory::Deallocate(ptr, sizeof(T), alignof(T));
                return;
            }
            GlobalState& state = Global();
            Shard& bucket = state.shards[header->shard];
            Node* node = reinterpret_cast<Node*>(ptr);
            std::lock_guard<std::mutex> lock(bucket.mutex);
            node->next = bucket.free;
            bucket.free = node;
        }

        /// <summary>单次分配上限。</summary>
        /// <returns>元素个数上限。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        /// <summary>已申请的底层块数（诊断用）。</summary>
        /// <returns>块数。</returns>
        [[nodiscard]] static SizeType BlockCount() noexcept
        {
            std::lock_guard<std::mutex> lock(Global().blockMutex);
            return Global().blockCount;
        }

        /// <summary>释放全部底层块；必须先结束所有并发访问。</summary>
        static void ReleaseAll() noexcept
        {
            GlobalState& state = Global();
            for (SizeType i = 0; i < ShardCount; ++i)
            {
                std::lock_guard<std::mutex> lock(state.shards[i].mutex);
                state.shards[i].free = nullptr;
            }
            std::lock_guard<std::mutex> lock(state.blockMutex);
            Block* current = state.blocks;
            while (current != nullptr)
            {
                Block* next = current->next;
                AlignedMemory::Deallocate(current, current->byteSize, current->alignment);
                current = next;
            }
            state.blocks = nullptr;
            state.blockCount = 0;
        }
    };

    // ========================================================================
    //  3. ConcurrentBumpAllocator —— 原子游标竞技场
    // ========================================================================

    /// <summary>并发单调分配竞技场：快路径一次原子加法，不回收单个槽。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="BlockSlots">每个底层块容纳的槽数。</typeparam>
    template <typename T, SizeType BlockSlots = 1024>
    class ConcurrentBumpAllocator
    {
        static_assert(BlockSlots > 0, "BlockSlots must be greater than zero.");

    private:
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = ConcurrentAllocatorDetail::FreeNode;

        /// <summary>槽布局。</summary>
        struct Layout
        {
            /// <summary>底层块的对齐要求。</summary>
            static constexpr SizeType BaseAlignment = alignof(T);
            /// <summary>函数 <c>AlignUp</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>sizeof(T)</c>。</param>
            /// <param name="BaseAlignment">输入参数 <c>BaseAlignment</c>。</param>
            /// <returns>操作结果。</returns>
            static constexpr SizeType Payload =
                Alignment::AlignUp(sizeof(T), BaseAlignment);
        };

        /// <summary>一个底层块（数据区不搬移，指针可并发读）。</summary>
        struct Block
        {
            /// <summary>块内首槽地址。</summary>
            unsigned char* data;
            /// <summary>块字节数。</summary>
            SizeType byteSize;
        };

        /// <summary>进程级状态。</summary>
        struct GlobalState
        {
            /// <summary>全局单调槽序号。</summary>
            std::atomic<SizeType> nextSlot{0};
            /// <summary>保护块数组的互斥量（每 BlockSlots 次分配才进入一次）。</summary>
            std::mutex mutex;
            /// <summary>块指针数组；扩容只搬指针，块本身不搬。</summary>
            std::vector<Block*> blocks;
        };

        /// <summary>每类型一份的进程级状态。</summary>
        /// <returns>状态引用。</returns>
        static GlobalState& Global()
        {
            static GlobalState state;
            return state;
        }

        /// <summary>确保指定下标的块已存在（加锁路径）。</summary>
        /// <param name="blockIndex">块下标。</param>
        /// <returns>块首槽地址；失败返回 nullptr。</returns>
        static unsigned char* EnsureBlock(SizeType blockIndex)
        {
            GlobalState& state = Global();
            std::lock_guard<std::mutex> lock(state.mutex);
            while (state.blocks.size() <= blockIndex)
            {
                const SizeType bytes = BlockSlots * Layout::Payload;
                void* raw = AlignedMemory::Allocate(bytes, Layout::BaseAlignment);
                if (raw == nullptr)
                {
                    return nullptr;
                }
                Block* block = new (std::nothrow) Block();
                if (block == nullptr)
                {
                    AlignedMemory::Deallocate(raw, bytes, Layout::BaseAlignment);
                    return nullptr;
                }
                block->data = static_cast<unsigned char*>(raw);
                block->byteSize = bytes;
                state.blocks.push_back(block);
            }
            return state.blocks[blockIndex]->data;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>重绑定到其它元素类型。</summary>
        template <typename U>
        struct Rebind
        {
            /// <summary>重绑定后的分配器类型。</summary>
            using Other = ConcurrentBumpAllocator<U, BlockSlots>;
        };

        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnMoveAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnSwap = false;
        /// <summary>所有实例共享同一进程级状态。</summary>
        static constexpr bool IsAlwaysEqual = true;

        /// <summary>构造分配器（无成员状态）。</summary>
        ConcurrentBumpAllocator() noexcept = default;

        /// <summary>申请 count 个元素；单元素走原子 bump。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>首元素地址；失败返回 nullptr。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0)
            {
                return nullptr;
            }
            if (count != 1)
            {
                return static_cast<T*>(AlignedMemory::Allocate(count * sizeof(T), alignof(T)));
            }
            const SizeType index = Global().nextSlot.fetch_add(1, std::memory_order_relaxed);
            unsigned char* data = EnsureBlock(index / BlockSlots);
            if (data == nullptr)
            {
                return nullptr;
            }
            return reinterpret_cast<T*>(data + (index % BlockSlots) * Layout::Payload);
        }

        /// <summary>单元素释放是空操作（arena 语义）；多元素走系统释放。</summary>
        /// <param name="ptr">元素地址。</param>
        /// <param name="count">元素个数。</param>
        void Deallocate(T* ptr, SizeType count) noexcept
        {
            if (ptr == nullptr || count == 0 || count == 1)
            {
                return;
            }
            AlignedMemory::Deallocate(ptr, count * sizeof(T), alignof(T));
        }

        /// <summary>单次分配上限。</summary>
        /// <returns>元素个数上限。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        /// <summary>已分配的槽总数（含未释放的）。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static SizeType AllocatedSlots() noexcept
        {
            return Global().nextSlot.load(std::memory_order_relaxed);
        }

        /// <summary>已申请的底层块数。</summary>
        /// <returns>块数。</returns>
        [[nodiscard]] static SizeType BlockCount() noexcept
        {
            std::lock_guard<std::mutex> lock(Global().mutex);
            return static_cast<SizeType>(Global().blocks.size());
        }

        /// <summary>一次性归还全部块并把游标归零；必须无并发访问。</summary>
        static void Reset() noexcept
        {
            GlobalState& state = Global();
            std::lock_guard<std::mutex> lock(state.mutex);
            state.nextSlot.store(0, std::memory_order_relaxed);
            for (Block* block : state.blocks)
            {
                AlignedMemory::Deallocate(block->data, block->byteSize, Layout::BaseAlignment);
                delete block;
            }
            state.blocks.clear();
        }
    };

    // ========================================================================
    //  4. SynchronizedAllocator —— 给任意既有分配器加锁
    // ========================================================================

    /// <summary>线程安全包装器：把 Allocator.h 里任意单线程分配器变成可并发使用。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="BaseAllocator">被包装的分配器类型，ValueType 必须等于 T。</typeparam>
    template <typename T, typename BaseAllocator = PoolAllocator<T, 4096>>
    class SynchronizedAllocator
    {
        static_assert(std::is_same_v<typename BaseAllocator::ValueType, T>,
                      "BaseAllocator::ValueType must match T.");

    private:
        /// <summary>进程级共享状态：一把锁 + 一个被包装的分配器实例。</summary>
        struct SharedState
        {
            /// <summary>保护底层分配器的互斥量。</summary>
            std::mutex mutex;
            /// <summary>被包装的分配器实例。</summary>
            BaseAllocator base;
        };

        /// <summary>每类型一份的共享状态。</summary>
        /// <returns>状态引用。</returns>
        static SharedState& State()
        {
            static SharedState state;
            return state;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>重绑定到其它元素类型（连带重绑定底层分配器）。</summary>
        template <typename U>
        struct Rebind
        {
            /// <summary>重绑定后的分配器类型。</summary>
            using Other = SynchronizedAllocator<U, RebindAllocator<BaseAllocator, U>>;
        };

        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnMoveAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnSwap = false;
        /// <summary>所有实例共享同一进程级状态。</summary>
        static constexpr bool IsAlwaysEqual = true;

        /// <summary>构造包装器（无成员状态）。</summary>
        SynchronizedAllocator() noexcept = default;

        /// <summary>加锁后转发分配请求。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>首元素地址。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            SharedState& state = State();
            std::lock_guard<std::mutex> lock(state.mutex);
            return state.base.Allocate(count);
        }

        /// <summary>加锁后转发释放请求。</summary>
        /// <param name="ptr">元素地址。</param>
        /// <param name="count">元素个数。</param>
        void Deallocate(T* ptr, SizeType count) noexcept
        {
            SharedState& state = State();
            std::lock_guard<std::mutex> lock(state.mutex);
            state.base.Deallocate(ptr, count);
        }

        /// <summary>单次分配上限。</summary>
        /// <returns>元素个数上限。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return AllocatorTraits<BaseAllocator>::MaxSize();
        }
    };
}
