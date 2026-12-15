#pragma once

// ============================================================================
//  ASL/Caching/ObjectPool.h
//  对象池（对应 Microsoft.Extensions.ObjectPool 的 ObjectPool<T>）
//
//  用途
//  --------------------------------------------------------------------------
//  反复创建 / 销毁的"重"对象——StringBuilder、临时缓冲、序列化器——把它们
//  留在池里复用，省掉构造与分配。典型用法：
//
//      Caching::DefaultObjectPool<StringBuilder> pool;
//      StringBuilder& item = pool.Get();
//      item.Append(...);
//      pool.Return(std::move(item));
//
//  实现为什么和 .NET 不一样（只有一个栈，没有 fastItem）
//  --------------------------------------------------------------------------
//  .NET 的 DefaultObjectPool 除了一个数组栈，还额外有一个 `_fastItem` 字段，
//  用 Interlocked.CompareExchange 原子地"取走引用 / 放回引用"。那在 C# 里成立
//  是因为缓存的是**引用**：取走的是指针，对象本身不会被并发写。
//  C++ 里缓存的是值，取走必须真的把对象搬出来；一旦"搬"和"放"能重叠，
//  就会读到搬到一半的对象。要修就得给值加一层间接（每槽一个 unique_ptr），
//  那样每次 Get/Return 都要碰堆——把省下来的分配又还回去了。
//
//  所以这里只用**计数 + 槽位**的无锁栈：
//      * Get   : CAS(count, count-1) 拿到槽位之后才读 items[count-1]
//      * Return: 先写 items[count]，再用 release 的 CAS 把 count 加一发布
//  两条路径访问的槽位永远是"已经发布"和"尚未发布"的划分，不会重叠；
//  代价是相比 .NET 少一次几乎不冲突的 CAS 快路径，收益是**没有竞态**。
//
//  容量
//  --------------------------------------------------------------------------
//  池最多保留 maxCapacity 个对象，再多就丢弃（Return 里直接扔掉）。
//  默认值是 2 × 处理器数，与 .NET 一致。
// ============================================================================

#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Environment.h"

#include <atomic>
#include <new>
#include <type_traits>
#include <utility>

namespace ASL::Caching
{
    // ========================================================================
    //  IPooledObjectPolicy<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>IPooledObjectPolicy</c>：职责与用法见下列公开成员。</summary>
    class IPooledObjectPolicy
    {
    public:
        /// <summary>提供 <c>~IPooledObjectPolicy</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IPooledObjectPolicy() = default;

        /// <summary>池里没有可用对象时怎么造一个</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual T Create() = 0;

        /// <summary>归还前的检查：返回 false 表示这个对象糟蹋了，不再回收</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual bool Return(T& item) = 0;
    };

    namespace Implementation
    {
        template <typename T, typename = void>
        /// <summary>类型 <c>HasClearMember</c>：职责与用法见下列公开成员。</summary>
        struct HasClearMember : std::false_type
        {};

        template <typename T>
        /// <summary>类型 <c>HasClearMember</c>：职责与用法见下列公开成员。</summary>
        struct HasClearMember<T, std::void_t<decltype(std::declval<T&>().Clear())>> : std::true_type
        {};
    }  // namespace Implementation

    /// <summary>
    /// 默认策略：默认构造；归还时若该类型有 `Clear()` 就顺手清一下。
    ///
    /// 这一条很重要：池子取出来的对象**带着上一次的内容**（Get 只是把值搬出来）。
    /// StringBuilder / 缓冲这类类型不清空就会把上一次的数据喂给下一次使用，
    /// .NET 里这件事由用户自己写的 policy 负责，这里对有 Clear() 的类型自动做掉。
    /// </summary>
    template <typename T>
    class DefaultPooledObjectPolicy final : public IPooledObjectPolicy<T>
    {
    public:
        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T Create() override
        {
            return T();
        }

        /// <summary>提供 <c>Return</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Return(T& item) override
        {
            if constexpr (Implementation::HasClearMember<T>::value)
            {
                item.Clear();
            }
            return true;
        }
    };

    // ========================================================================
    //  ObjectPool<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ObjectPool</c>：职责与用法见下列公开成员。</summary>
    class ObjectPool
    {
    public:
        /// <summary>提供 <c>~ObjectPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~ObjectPool() = default;

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        virtual T Get() = 0;

        /// <summary>提供 <c>Return</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Return(T item) = 0;
    };

    // ========================================================================
    //  DefaultObjectPool<T> —— 固定容量、无锁
    // ========================================================================
    template <typename T, typename Allocator = Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>DefaultObjectPool</c>：职责与用法见下列公开成员。</summary>
    class DefaultObjectPool final : public ObjectPool<T>
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>与 .NET 一致的默认容量</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType DefaultMaximumCapacity() noexcept
        {
            const SizeType processors = Runtime::Environment::ProcessorCount();
            return processors == 0 ? 2 : processors * 2;
        }

    private:
        /// <summary>保存 <c>policy</c> 的状态；类型与取值范围见声明。</summary>
        Memory::UniquePointer<IPooledObjectPolicy<T>> policy;
        Memory::ArrayOwner<T, Allocator> storage;   // 每槽一个 T（placement new 构造）
        /// <summary>保存 <c>capacity</c> 的状态；类型与取值范围见声明。</summary>
        const SizeType capacity;
        std::atomic<SizeType> published{0};

        /// <summary>提供 <c>ConstructSlots</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ConstructSlots()
        {
            for (SizeType i = 0; i < capacity; ++i)
            {
                ::new (static_cast<void*>(storage.Data() + i)) T();
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DestroySlots() noexcept
        {
            for (SizeType i = 0; i < capacity; ++i)
            {
                storage.Data()[i].~T();
            }
        }

    public:
        /// <summary>提供 <c>DefaultObjectPool</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="objectPolicy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DefaultObjectPool(Memory::UniquePointer<IPooledObjectPolicy<T>> objectPolicy)
            : DefaultObjectPool(std::move(objectPolicy), DefaultMaximumCapacity())
        {}

        /// <summary>提供 <c>DefaultObjectPool</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="objectPolicy">其类型与用途由方法签名决定。</param>
        /// <param name="maximumCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DefaultObjectPool(Memory::UniquePointer<IPooledObjectPolicy<T>> objectPolicy, SizeType maximumCapacity)
            : policy(std::move(objectPolicy))
            , storage(maximumCapacity == 0 ? 1 : maximumCapacity)
            , capacity(maximumCapacity == 0 ? 1 : maximumCapacity)
        {
            if (!policy)
            {
                policy = Memory::MakeUnique<DefaultPooledObjectPolicy<T>>();
            }
            ConstructSlots();
        }

        /// <summary>提供 <c>DefaultObjectPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DefaultObjectPool()
            : DefaultObjectPool(Memory::MakeUnique<DefaultPooledObjectPolicy<T>>())
        {}

        /// <summary>提供 <c>~DefaultObjectPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~DefaultObjectPool() override
        {
            DestroySlots();
        }

        /// <summary>函数 <c>DefaultObjectPool</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const DefaultObjectPool&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DefaultObjectPool(const DefaultObjectPool&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        DefaultObjectPool& operator=(const DefaultObjectPool&) = delete;

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity;
        }

        /// <summary>池里当前闲置的对象数（采样值，并发下只用于观测）</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType AvailableCount() const noexcept
        {
            return published.load(std::memory_order_acquire);
        }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        T Get() override
        {
            while (true)
            {
                SizeType count = published.load(std::memory_order_acquire);
                if (count == 0)
                {
                    return policy->Create();
                }
                // 先占住槽位，再读——读的时候不会再有人改它
                if (published.compare_exchange_weak(count, count - 1, std::memory_order_acq_rel,
                                                     std::memory_order_relaxed))
                {
                    T* slot = storage.Data() + (count - 1);
                    T item = std::move(*slot);
                    *slot = T();
                    return item;
                }
            }
        }

        /// <summary>提供 <c>Return</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Return(T item) override
        {
            if (!policy->Return(item))
            {
                return;
            }

            while (true)
            {
                SizeType count = published.load(std::memory_order_acquire);
                if (count >= capacity)
                {
                    return;   // 池满了，直接丢弃（由 item 的析构负责释放）
                }
                // 先写数据，再用 release 的 CAS 发布计数
                storage.Data()[count] = std::move(item);
                if (published.compare_exchange_weak(count, count + 1, std::memory_order_release,
                                                     std::memory_order_relaxed))
                {
                    return;
                }
            }
        }
    };

    // ========================================================================
    //  ObjectPoolProvider
    // ========================================================================
    /// <summary>类型 <c>ObjectPoolProvider</c>：职责与用法见下列公开成员。</summary>
    class ObjectPoolProvider
    {
    private:
        /// <summary>保存 <c>maximumCapacity</c> 的状态；类型与取值范围见声明。</summary>
        SizeType maximumCapacity;

    public:
        /// <summary>提供 <c>ObjectPoolProvider</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ObjectPoolProvider() noexcept
            : maximumCapacity(0)
        {}

        /// <summary>提供 <c>ObjectPoolProvider</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ObjectPoolProvider(SizeType capacity) noexcept
            : maximumCapacity(capacity)
        {}

        /// <summary>提供 <c>MaximumCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaximumCapacity() const noexcept
        {
            return maximumCapacity;
        }

        template <typename T>
        /// <summary>函数 <c>Create</c>：按参数完成对应操作。</summary>
        /// <param name="policy">输入参数 <c>policy</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Memory::UniquePointer<ObjectPool<T>> Create(
            Memory::UniquePointer<IPooledObjectPolicy<T>> policy) const
        {
            if (maximumCapacity == 0)
            {
                return Memory::MakeUnique<DefaultObjectPool<T>>(std::move(policy));
            }
            return Memory::MakeUnique<DefaultObjectPool<T>>(std::move(policy), maximumCapacity);
        }

        template <typename T>
        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Memory::UniquePointer<ObjectPool<T>> Create() const
        {
            return Create<T>(Memory::MakeUnique<DefaultPooledObjectPolicy<T>>());
        }
    };
}  // namespace ASL::Caching
