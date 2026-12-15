#pragma once

// ============================================================================
//  ASL/Buffers/ArrayPool.h
//  数组池（对应 System.Buffers.ArrayPool<T>）
//
//  用途
//  --------------------------------------------------------------------------
//  高频分配"短期用一下"的数组（解析缓冲、编码临时区、网络收包）会让分配器
//  成为瓶颈。ArrayPool 按 2 的幂分桶缓存数组，Rent 时取最合适的一档，
//  Return 时放回；同一进程内共享一个实例即可。
//
//  分配器是模板参数
//  --------------------------------------------------------------------------
//  第二个模板参数决定池从哪里拿内存，默认 Memory::DefaultAllocator<T>
//  （= FreeAllocator，malloc / free），所以 ArrayPool<T> 的写法完全不变：
//
//      ArrayPool<Byte>                              默认：系统分配
//      ArrayPool<Byte, ArenaAllocator<Byte>>        竞技场：Deallocate 是空操作，
//                                                   靠 Clear() 一次性回收
//      ArrayPool<Byte, GrowingPoolAllocator<Byte>>  可增长对象池
//      ArrayPool<Byte, MyCountingAllocator<Byte>>   自己的分配器
//
//  与容器保持同一套约定（见 Memory/Allocator.h）：
//    * 只写类型，不传分配器对象；
//    * 通过 AllocatorTraits<Allocator>::Instance() 取该类型的进程级实例；
//    * 池连自己的空闲链表节点都从这个分配器里申请（重绑定到 Node），
//      不会偷偷走全局 new。
//
//  约定（与 .NET 一致）
//  --------------------------------------------------------------------------
//  * Rent 返回的数组元素个数 >= 请求长度，实际长度通过 out 参数告知；
//  * 池化数组里的内容**不保证清零**——需要干净缓冲请自己 Fill；
//  * Return 之后不要再访问该数组（它可能立刻被另一个线程租走）；
//  * 池只缓存到 1M 元素，更大的请求直接分配，释放时不会被塞进任何桶。
//
//  与 .NET 的一处差异
//  --------------------------------------------------------------------------
//  .NET 的 T[] 必然完成零初始化（托管数组的构造语义）；本库为了不让 Rent
//  变成一次 O(n) 的清零，只对**非平凡默认构造**的类型构造元素，平凡类型
//  （Byte / Int32 / 指针……）拿到的是原始内存。这也是为什么文档一直强调
//  "内容不保证清零"。
// ============================================================================

#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Memory/Allocator.h"

#include <array>
#include <mutex>
#include <type_traits>

namespace ASL::Buffers
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>ArrayPool</c>：职责与用法见下列公开成员。</summary>
    class ArrayPool
    {
    private:
        /// <summary>别名 <c>AllocatorTraits</c>：等价于声明中的目标类型。</summary>
        using AllocatorTraits = ASL::Memory::AllocatorTraits<Allocator>;

        /// <summary>
        /// 池化块的空闲链表节点。单独申请（而不是把 next 指针塞进缓冲区首部），
        /// 是因为缓冲区只保证按 alignof(T) 对齐——对 Byte 来说就是 1 字节对齐，
        /// 在里面写指针属于未定义行为。
        /// </summary>
        struct Node
        {
            /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
            T* buffer;
            /// <summary>保存 <c>next</c> 的状态；类型与取值范围见声明。</summary>
            Node* next;
        };

        /// <summary>别名 <c>NodeAllocator</c>：等价于声明中的目标类型。</summary>
        using NodeAllocator = ASL::Memory::RebindAllocator<Allocator, Node>;
        /// <summary>别名 <c>NodeTraits</c>：等价于声明中的目标类型。</summary>
        using NodeTraits = ASL::Memory::AllocatorTraits<NodeAllocator>;

        /// <summary>平凡类型不需要构造/析构，别让 Rent 白白变成 O(n) 的循环</summary>
        static constexpr bool NeedsConstruction = !std::is_trivially_default_constructible_v<T>;
        /// <summary>保存 <c>NeedsDestruction</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool NeedsDestruction = !std::is_trivially_destructible_v<T>;

    public:
        /// <summary>最小桶：16 个元素；最大桶：16 &lt;&lt; (BucketCount-1)</summary>
        static constexpr SizeType MinBucketShift = 4;
        /// <summary>保存 <c>BucketCount</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BucketCount = 17;

        /// <summary>池能缓存的单个数组上限（再大的请求直接分配）</summary>
        static constexpr SizeType MaxArrayLength = static_cast<SizeType>(1) << (MinBucketShift + BucketCount - 1);

        /// <summary>进程级共享池（每种 &lt;T, Allocator&gt; 组合一个）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static ArrayPool& Shared()
        {
            static ArrayPool pool;
            return pool;
        }

    private:
        /// <summary>类型 <c>Bucket</c>：职责与用法见下列公开成员。</summary>
        struct Bucket
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            std::mutex mutex;
            /// <summary>挂着缓冲区的节点（可以按 BucketLength(index) 归还内存）</summary>
            Node* cached = nullptr;
            /// <summary>空节点缓存：让 Rent/Return 的稳态不产生任何分配器调用</summary>
            Node* spare = nullptr;
            /// <summary>保存 <c>cachedCount</c> 的状态；类型与取值范围见声明。</summary>
            SizeType cachedCount = 0;
        };

        /// <summary>保存 <c>buckets</c> 的状态；类型与取值范围见声明。</summary>
        std::array<Bucket, BucketCount> buckets;

        /// <summary>提供 <c>BucketLength</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType BucketLength(SizeType index) noexcept
        {
            return static_cast<SizeType>(1) << (MinBucketShift + index);
        }

        /// <summary>返回合适的桶下标；超出最大桶返回 InvalidIndex</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType BucketIndex(SizeType length) noexcept
        {
            if (length <= BucketLength(0))
            {
                return 0;
            }
            SizeType index = 0;
            SizeType capacity = BucketLength(0);
            while (capacity < length)
            {
                capacity <<= 1;
                ++index;
                if (index >= BucketCount)
                {
                    return InvalidIndex;
                }
            }
            return index;
        }

        // --------------------------------------------------------------------
        //  缓冲区生命周期：申请 / 释放
        // --------------------------------------------------------------------

        /// <summary>构造并返回 <c>CreateBuffer</c> 描述的新实例或结果。</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* CreateBuffer(SizeType length)
        {
            if (length == 0)
            {
                return nullptr;
            }
            T* buffer = AllocatorTraits::Allocate(length);
            if (buffer == nullptr)
            {
                return nullptr;
            }

            if constexpr (NeedsConstruction)
            {
                SizeType built = 0;
                try
                {
                    for (; built < length; ++built)
                    {
                        AllocatorTraits::Construct(buffer + built);
                    }
                }
                catch (...)
                {
                    for (SizeType i = 0; i < built; ++i)
                    {
                        AllocatorTraits::Destroy(buffer + i);
                    }
                    AllocatorTraits::Deallocate(buffer, length);
                    return nullptr;
                }
            }
            return buffer;
        }

        /// <summary>移除 <c>DeleteBuffer</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void DeleteBuffer(T* buffer, SizeType length) noexcept
        {
            if (buffer == nullptr)
            {
                return;
            }
            if constexpr (NeedsDestruction)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    AllocatorTraits::Destroy(buffer + i);
                }
            }
            AllocatorTraits::Deallocate(buffer, length);
        }

        // --------------------------------------------------------------------
        //  空闲链表节点：同样走分配器
        // --------------------------------------------------------------------

        /// <summary>构造并返回 <c>CreateNode</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Node* CreateNode()
        {
            Node* node = NodeTraits::Allocate(1);
            if (node != nullptr)
            {
                NodeTraits::Construct(node);
            }
            return node;
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void DestroyNode(Node* node) noexcept
        {
            if (node == nullptr)
            {
                return;
            }
            NodeTraits::Destroy(node);
            NodeTraits::Deallocate(node, 1);
        }

    public:
        /// <summary>提供 <c>ArrayPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArrayPool() = default;

        /// <summary>提供 <c>~ArrayPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ArrayPool()
        {
            Trim();
        }

        /// <summary>构造 <c>ArrayPool</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ArrayPool&amp;</c>。</param>
        ArrayPool(const ArrayPool&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ArrayPool& operator=(const ArrayPool&) = delete;

        // --------------------------------------------------------------------
        //  租 / 还
        // --------------------------------------------------------------------

        /// <summary>提供 <c>Rent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="minimumLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Rent(SizeType minimumLength)
        {
            SizeType actualLength = 0;
            return Rent(minimumLength, actualLength);
        }

        /// <summary>提供 <c>Rent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="minimumLength">其类型与用途由方法签名决定。</param>
        /// <param name="actualLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Rent(SizeType minimumLength, SizeType& actualLength)
        {
            const SizeType index = BucketIndex(minimumLength);
            if (index == InvalidIndex)
            {
                // 超过池上限：直接分配，Return 时会被识别并释放
                actualLength = minimumLength;
                return CreateBuffer(minimumLength);
            }

            const SizeType length = BucketLength(index);
            {
                Bucket& bucket = buckets[index];
                std::lock_guard<std::mutex> lock(bucket.mutex);
                if (bucket.cached != nullptr)
                {
                    Node* node = bucket.cached;
                    bucket.cached = node->next;
                    --bucket.cachedCount;
                    T* reused = node->buffer;
                    // 节点不还给分配器，转进备用链表等下一次 Return 复用
                    node->buffer = nullptr;
                    node->next = bucket.spare;
                    bucket.spare = node;
                    actualLength = length;
                    return reused;
                }
            }
            actualLength = length;
            return CreateBuffer(length);
        }

        /// <summary>租一段并同时把长度包成 Span（避免"忘了长度"这类错误）</summary>
        /// <param name="minimumLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<T> RentSpan(SizeType minimumLength)
        {
            SizeType actualLength = 0;
            T* buffer = Rent(minimumLength, actualLength);
            if (buffer == nullptr)
            {
                return Collections::Span<T>();
            }
            return Collections::Span<T>(buffer, actualLength);
        }

        /// <summary>归还；length 必须是 Rent 时得到的实际长度</summary>
        /// <param name="array">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Return(T* array, SizeType length)
        {
            if (array == nullptr)
            {
                return;
            }
            const SizeType index = BucketIndex(length);
            if (index == InvalidIndex || BucketLength(index) != length)
            {
                // 不是池分配的尺寸：直接释放，避免把错误大小的块塞进桶里
                DeleteBuffer(array, length);
                return;
            }

            Bucket& bucket = buckets[index];
            {
                std::lock_guard<std::mutex> lock(bucket.mutex);
                // 优先复用备用节点，稳态下 Return 不触碰分配器
                Node* node = bucket.spare;
                if (node != nullptr)
                {
                    bucket.spare = node->next;
                }
                else
                {
                    node = CreateNode();
                }
                if (node != nullptr)
                {
                    node->buffer = array;
                    node->next = bucket.cached;
                    bucket.cached = node;
                    ++bucket.cachedCount;
                    return;
                }
            }
            // 连链表节点都拿不到：不缓存，直接还回分配器
            DeleteBuffer(array, length);
        }

        /// <summary>提供 <c>ReturnSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReturnSpan(Collections::Span<T> span)
        {
            Return(span.Data(), span.Count());
        }

        // --------------------------------------------------------------------
        //  观测 / 维护
        // --------------------------------------------------------------------

        /// <summary>当前缓存的数组总数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType CachedCount()
        {
            SizeType total = 0;
            for (SizeType i = 0; i < BucketCount; ++i)
            {
                std::lock_guard<std::mutex> lock(buckets[i].mutex);
                total += buckets[i].cachedCount;
            }
            return total;
        }

        /// <summary>释放所有缓存（池本身仍可用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Trim() noexcept
        {
            for (SizeType i = 0; i < BucketCount; ++i)
            {
                Node* cached = nullptr;
                Node* spare = nullptr;
                {
                    std::lock_guard<std::mutex> lock(buckets[i].mutex);
                    cached = buckets[i].cached;
                    spare = buckets[i].spare;
                    buckets[i].cached = nullptr;
                    buckets[i].spare = nullptr;
                    buckets[i].cachedCount = 0;
                }
                const SizeType length = BucketLength(i);
                while (cached != nullptr)
                {
                    Node* next = cached->next;
                    DeleteBuffer(cached->buffer, length);
                    DestroyNode(cached);
                    cached = next;
                }
                while (spare != nullptr)
                {
                    Node* next = spare->next;
                    DestroyNode(spare);
                    spare = next;
                }
            }
        }

        /// <summary>池的分配器类型（便于调用方做 static_assert 或进一步重绑定）</summary>
        using AllocatorType = Allocator;
    };
}  // namespace ASL::Buffers
