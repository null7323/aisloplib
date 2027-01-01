#pragma once

// ============================================================================
//  ASL/Memory/Allocator.h
//  内存分配器
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 分配器是**类型策略**，容器不持有分配器实例：
//         List<int, PoolAllocator<int, 1024>>  v;       // 只写类型，不传对象
//         Dictionary<String, int, Hash<String>, EqualTo<String>, ArenaAllocator<...>> map;
//     容器通过 AllocatorTraits<A>::Allocate(count) 这类静态入口使用分配器，
//     每种分配器类型对应一个进程级静态实例（首次使用时构造）；
//     因此有状态分配器（池 / 竞技场 / 栈式）是"每类型一份"的全局实例，
//     同类型的多个容器共享它，这一点与 .NET 的 ArrayPool<T>.Shared 类似。
//
//  2. 所有分配器统一暴露 5 个操作（ASL 风格 PascalCase）：
//         T*     Allocate(SizeType count);
//         void   Deallocate(T* ptr, SizeType count) noexcept;
//         void   Construct(T* ptr, Args&&... args);
//         void   Destroy(T* ptr) noexcept;
//         SizeType   MaxSize() const noexcept;
//
//  3. 分配器特性通过 AllocatorTraits<Alloc> 转发，容器只与 traits 打交道，
//     从而兼容“最简分配器”（只提供 Allocate/Deallocate 也能工作）。
//
//  4. 有状态的分配器（池 / 区域 / 栈）内部持有引用计数共享状态：
//     同一个分配器对象的副本共享同一块内存，满足标准对分配器
//     a == b ⇒ 可用 a 释放 b 分配的内存 的要求；容器侧则通过
//     AllocatorTraits<A>::Instance() 取得该类型的静态实例。
//
//  5. 每个分配器都提供 Rebind<U>，以便节点式容器（SortedDictionary/LinkedList）内部
//     重新绑定到节点类型。
//
//  6. 谁在用分配器
//         Collections/*     —— List / Dictionary / SortedDictionary / Deque / BitArray …
//         Buffers/*         —— ArrayPool / MemoryPool / ArrayPoolBufferWriter
//         Algorithms/Sort   —— StableSort 的临时缓冲
//     全部以 Memory::DefaultAllocator<T>（= FreeAllocator，malloc/free）作默认值，
//     所以不写第二个模板参数时行为就是"系统分配"，与没有分配器之前完全一致。
// ============================================================================

#include "../Core/Types.h"

#include <atomic>
#include <cstdlib>
#include <new>
#include <utility>

namespace ASL::Memory
{
    // ------------------------------------------------------------------------
    // 原始对齐内存申请 / 释放
    // ------------------------------------------------------------------------

    /// <summary>原始对齐内存工具（静态函数集合）</summary>
    class AlignedMemory
    {
    public:
    /// <summary>申请 bytes 字节、按 alignment 对齐的原始内存（失败返回 nullptr）</summary>
    /// <param name="bytes">其类型与用途由方法签名决定。</param>
    /// <param name="alignment">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static void* Allocate(SizeType bytes, SizeType alignment) noexcept
    {
        if (bytes == 0)
        {
            return nullptr;
        }
        if (alignment <= alignof(std::max_align_t))
        {
            return std::malloc(bytes);
        }
        return ::operator new(bytes, std::align_val_t(alignment));
    }

    /// <summary>释放由 AlignedMemory::Allocate 返回的内存</summary>
    /// <param name="ptr">其类型与用途由方法签名决定。</param>
    /// <param name="bytes">其类型与用途由方法签名决定。</param>
    /// <param name="alignment">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    static void Deallocate(void* ptr, SizeType bytes, SizeType alignment) noexcept
    {
        if (ptr == nullptr)
        {
            return;
        }
        if (alignment <= alignof(std::max_align_t))
        {
            std::free(ptr);
        }
        else
        {
            ::operator delete(ptr, bytes, std::align_val_t(alignment));
        }
    }
    /// <summary>原地扩容（realloc 语义）：对齐不超过 max_align_t 时可用，否则返回 nullptr</summary>
    /// <param name="ptr">原缓冲地址，可为 nullptr（等价于首次分配）。</param>
    /// <param name="bytes">目标总字节数。</param>
    /// <param name="alignment">类型的对齐要求。</param>
    /// <returns>成功返回新地址（可能与 ptr 不同，原有内容保留）；失败返回 nullptr 且原缓冲仍有效。</returns>
    /// <remarks>over-aligned 类型走的是 operator new(align_val_t)，与 realloc 不兼容，直接拒绝。</remarks>
    [[nodiscard]] static void* Reallocate(void* ptr, SizeType bytes, SizeType alignment) noexcept
    {
        if (bytes == 0)
        {
            std::free(ptr);
            return nullptr;
        }
        if (alignment > alignof(std::max_align_t))
        {
            return nullptr;
        }
        return std::realloc(ptr, bytes);
    }
    };

    namespace Implementation
    {
        // 探测分配器是否声明了某个编译期策略常量；未声明时给出保守默认值
        template <typename A, bool = requires { A::PropagateOnCopyAssignment; }>
        /// <summary>类型 <c>DetectPropagateCopy</c>：职责与用法见下列公开成员。</summary>
        struct DetectPropagateCopy
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = A::PropagateOnCopyAssignment;
        };
        template <typename A>
        /// <summary>类型 <c>DetectPropagateCopy</c>：职责与用法见下列公开成员。</summary>
        struct DetectPropagateCopy<A, false>
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = false;
        };

        template <typename A, bool = requires { A::PropagateOnMoveAssignment; }>
        /// <summary>类型 <c>DetectPropagateMove</c>：职责与用法见下列公开成员。</summary>
        struct DetectPropagateMove
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = A::PropagateOnMoveAssignment;
        };
        template <typename A>
        /// <summary>类型 <c>DetectPropagateMove</c>：职责与用法见下列公开成员。</summary>
        struct DetectPropagateMove<A, false>
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = true;
        };

        template <typename A, bool = requires { A::PropagateOnSwap; }>
        /// <summary>类型 <c>DetectPropagateSwap</c>：职责与用法见下列公开成员。</summary>
        struct DetectPropagateSwap
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = A::PropagateOnSwap;
        };
        template <typename A>
        /// <summary>类型 <c>DetectPropagateSwap</c>：职责与用法见下列公开成员。</summary>
        struct DetectPropagateSwap<A, false>
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = true;
        };

        template <typename A, bool = requires { A::IsAlwaysEqual; }>
        /// <summary>类型 <c>DetectAlwaysEqual</c>：职责与用法见下列公开成员。</summary>
        struct DetectAlwaysEqual
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = A::IsAlwaysEqual;
        };
        template <typename A>
        /// <summary>类型 <c>DetectAlwaysEqual</c>：职责与用法见下列公开成员。</summary>
        struct DetectAlwaysEqual<A, false>
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = false;
        };

        // 探测分配器是否支持「原地扩容」（realloc 语义）。
        // 只有底层就是 malloc/realloc 的分配器才能声明它；对象池 / 竞技场 / 栈式分配器
        // 把内存切成了自有块，realloc 会破坏它们的记账，必须保持 false。
        template <typename A, bool = requires { A::Reallocatable; }>
        /// <summary>类型 <c>DetectReallocatable</c>：职责与用法见下列公开成员。</summary>
        struct DetectReallocatable
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = A::Reallocatable;
        };
        template <typename A>
        /// <summary>类型 <c>DetectReallocatable</c>：职责与用法见下列公开成员。</summary>
        struct DetectReallocatable<A, false>
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr bool Value = false;
        };
    }

    // ------------------------------------------------------------------------
    // AllocatorTraits：容器与分配器之间的唯一桥梁
    // ------------------------------------------------------------------------
    template <typename Allocator>
    /// <summary>类型 <c>AllocatorTraits</c>：职责与用法见下列公开成员。</summary>
    struct AllocatorTraits
    {
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = typename Allocator::ValueType;

        // --------------------------------------------------------------------
        // 类型级入口：容器不持有分配器实例
        //
        // 分配器在这里被当作"策略类型 + 静态对象"使用：每种分配器类型只有
        // 一个进程级实例（首次使用时构造），容器只需要类型参数，不需要
        // 在对象里多存一个可能带状态的成员。有状态的分配器（对象池 / 竞技场 /
        // 栈式）因此变成"每种类型一个全局实例"，请按这一语义使用。
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Instance</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Allocator& Instance()
        {
            static Allocator instance;
            return instance;
        }

        /// <summary>分配 count 个元素</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ValueType* Allocate(SizeType count)
        {
            return Instance().Allocate(count);
        }

        /// <summary>释放 count 个元素</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Deallocate(ValueType* ptr, SizeType count) noexcept
        {
            Instance().Deallocate(ptr, count);
        }

        template <typename... Args>
        /// <summary>原地构造</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Construct(ValueType* ptr, Args&&... args)
        {
            if constexpr (requires { Instance().Construct(ptr, std::forward<Args>(args)...); })
            {
                Instance().Construct(ptr, std::forward<Args>(args)...);
            }
            else
            {
                ::new (static_cast<void*>(ptr)) ValueType(std::forward<Args>(args)...);
            }
        }

        /// <summary>原地析构</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Destroy(ValueType* ptr) noexcept
        {
            if constexpr (requires { Instance().Destroy(ptr); })
            {
                Instance().Destroy(ptr);
            }
            else
            {
                ptr->~ValueType();
            }
        }

        /// <summary>单次可分配的最大元素数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType MaxSize() noexcept
        {
            if constexpr (requires { Instance().MaxSize(); })
            {
                return Instance().MaxSize();
            }
            else
            {
                return NumericLimits::MaxValue<SizeType>() / sizeof(ValueType);
            }
        }

        /// <summary>单次分配 count 个元素</summary>
        /// <param name="alloc">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ValueType* Allocate(Allocator& alloc, SizeType count)
        {
            return alloc.Allocate(count);
        }

        /// <summary>释放 count 个元素</summary>
        /// <param name="alloc">其类型与用途由方法签名决定。</param>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Deallocate(Allocator& alloc, ValueType* ptr, SizeType count) noexcept
        {
            alloc.Deallocate(ptr, count);
        }

        template <typename... Args>
        /// <summary>原地构造；分配器未自定义时退化为 placement new</summary>
        /// <param name="alloc">其类型与用途由方法签名决定。</param>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Construct(Allocator& alloc, ValueType* ptr, Args&&... args)
        {
            if constexpr (requires { alloc.Construct(ptr, std::forward<Args>(args)...); })
            {
                alloc.Construct(ptr, std::forward<Args>(args)...);
            }
            else
            {
                ::new (static_cast<void*>(ptr)) ValueType(std::forward<Args>(args)...);
            }
        }

        /// <summary>原地析构；分配器未自定义时退化为显式析构调用</summary>
        /// <param name="alloc">其类型与用途由方法签名决定。</param>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Destroy(Allocator& alloc, ValueType* ptr) noexcept
        {
            if constexpr (requires { alloc.Destroy(ptr); })
            {
                alloc.Destroy(ptr);
            }
            else
            {
                ptr->~ValueType();
            }
        }

        /// <summary>单次可分配的最大元素数</summary>
        /// <param name="alloc">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType MaxSize(const Allocator& alloc) noexcept
        {
            if constexpr (requires { alloc.MaxSize(); })
            {
                return alloc.MaxSize();
            }
            else
            {
                return NumericLimits::MaxValue<SizeType>() / sizeof(ValueType);
            }
        }

        // —— 传播策略：容器拷贝 / 移动 / 交换时是否需要连带搬运分配器 ——
        /// <summary>保存 <c>PropagateOnCopyAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnCopyAssignment = Implementation::DetectPropagateCopy<Allocator>::Value;
        /// <summary>保存 <c>PropagateOnMoveAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnMoveAssignment = Implementation::DetectPropagateMove<Allocator>::Value;
        /// <summary>保存 <c>PropagateOnSwap</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnSwap           = Implementation::DetectPropagateSwap<Allocator>::Value;
        /// <summary>保存 <c>IsAlwaysEqual</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsAlwaysEqual             = Implementation::DetectAlwaysEqual<Allocator>::Value;
        /// <summary>底层是否支持原地扩容（realloc）；对象池 / 竞技场类分配器为 false。</summary>
        static constexpr bool IsReallocatable           = Implementation::DetectReallocatable<Allocator>::Value;

        /// <summary>把已分配缓冲原地扩到 count 个元素（失败返回 nullptr，原缓冲仍然有效）</summary>
        /// <param name="ptr">已分配的缓冲，可为 nullptr（等价于首次分配）。</param>
        /// <param name="count">目标元素个数。</param>
        /// <returns>成功返回新缓冲首地址；失败返回 nullptr 且原缓冲保持不变。</returns>
        /// <remarks>
        /// <para>只有 <see cref="IsReallocatable"/> 为真时才可调用（容器用 <c>if constexpr</c> 守住）。
        /// 语义等价于「Allocate + 搬移 + Deallocate」，但允许分配器原地扩展：
        /// 扩容时把全部元素搬一遍是纯粹的浪费——实测 10 万 int 的几何增长，
        /// 走 realloc 比「新分配 + memcpy + 释放」快 <b>3~7 倍</b>（大块也有 1.05~1.27 倍），
        /// 且峰值内存不翻倍。</para>
        /// </remarks>
        [[nodiscard]] static ValueType* Reallocate(ValueType* ptr, SizeType count)
        {
            if constexpr (IsReallocatable)
            {
                if constexpr (requires { Instance().Reallocate(ptr, count); })
                {
                    return Instance().Reallocate(ptr, count);
                }
            }
            return nullptr;
        }
    };

    /// <summary>分配器重绑定：把 Allocator&lt;T&gt; 变成 Allocator&lt;U&gt;</summary>
    template <typename Allocator, typename U>
    using RebindAllocator = typename Allocator::template Rebind<U>::Other;

    // ========================================================================
    //  FreeAllocator —— 通用分配器（malloc / free），无状态
    //  【动态版】容量只受系统内存限制，适合作为所有容器的默认分配器。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>FreeAllocator</c>：职责与用法见下列公开成员。</summary>
    class FreeAllocator
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        template <typename U>
        /// <summary>类型 <c>Rebind</c>：职责与用法见下列公开成员。</summary>
        struct Rebind
        {
            /// <summary>别名 <c>Other</c>：等价于声明中的目标类型。</summary>
            using Other = FreeAllocator<U>;
        };

        /// <summary>保存 <c>PropagateOnCopyAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>保存 <c>PropagateOnMoveAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnMoveAssignment = true;
        /// <summary>保存 <c>PropagateOnSwap</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnSwap           = false;
        /// <summary>保存 <c>IsAlwaysEqual</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsAlwaysEqual             = true;

        /// <summary>提供 <c>FreeAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FreeAllocator() noexcept = default;

        template <typename U>
        /// <summary>构造 <c>FreeAllocator</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FreeAllocator&lt;U&gt;&amp;</c>。</param>
        FreeAllocator(const FreeAllocator<U>&) noexcept
        {}

        /// <summary>提供 <c>~FreeAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~FreeAllocator() noexcept = default;

        /// <summary>提供 <c>Allocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0)
            {
                return nullptr;
            }
            void* memory = AlignedMemory::Allocate(count * sizeof(T), alignof(T));
            return static_cast<T*>(memory);
        }

        /// <summary>提供 <c>Deallocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Deallocate(T* ptr, SizeType count) noexcept
        {
            AlignedMemory::Deallocate(ptr, count * sizeof(T), alignof(T));
        }

        /// <summary>底层分配方式是否支持原地扩容：malloc/free 语义下为 true</summary>
        static constexpr bool Reallocatable = true;

        /// <summary>把缓冲原地扩到 count 个元素（失败返回 nullptr，原缓冲保持有效）</summary>
        /// <param name="ptr">已分配的缓冲，可为 nullptr。</param>
        /// <param name="count">目标元素个数。</param>
        /// <returns>成功返回新缓冲；失败返回 nullptr。</returns>
        /// <remarks>
        /// <para>容器在扩容时可以不走「新分配 + 搬移 + 释放」，而是让分配器原地扩展：
        /// 实测（同机、几何增长到 10 万 / 100 万 int）快 <b>3~7 倍</b> / 1.27 倍，
        /// 因为省掉了整段搬移与一次分配释放。over-aligned 类型不受支持（返回 nullptr，
        /// 容器自动退回搬移路径）。</para>
        /// </remarks>
        [[nodiscard]] T* Reallocate(T* ptr, SizeType count)
        {
            return static_cast<T*>(AlignedMemory::Reallocate(static_cast<void*>(ptr), count * sizeof(T), alignof(T)));
        }

        template <typename... Args>
        /// <summary>提供 <c>Construct</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Construct(T* ptr, Args&&... args)
        {
            ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Destroy(T* ptr) noexcept
        {
            ptr->~T();
        }

        /// <summary>提供 <c>MaxSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        template <typename U>
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const FreeAllocator&lt;U&gt;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const FreeAllocator<U>&) const noexcept
        {
            return true;
        }

        template <typename U>
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const FreeAllocator&lt;U&gt;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const FreeAllocator<U>&) const noexcept
        {
            return false;
        }
    };

    // ========================================================================
    //  PoolAllocator<T, BlockCount> —— 固定容量对象池
    //  【定长版】块数量写在模板参数里；内部用侵入式 free-list 复用槽位，
    //  分配 / 释放都是 O(1) 且无锁竞争（单线程语义）。
    //  单节点请求（count == 1）池满时返回 nullptr；连续多元素请求
    //  （count > 1，例如 List/Deque 的缓冲区）直接走系统分配，
    //  这样容器拿着池分配器也能正常扩容。
    // ========================================================================
    template <typename T, SizeType BlockCount>
    /// <summary>类型 <c>PoolAllocator</c>：职责与用法见下列公开成员。</summary>
    class PoolAllocator
    {
        static_assert(BlockCount > 0, "BlockCount must be greater than zero.");

    private:
        /// <summary>类型 <c>FreeNode</c>：职责与用法见下列公开成员。</summary>
        struct FreeNode
        {
            /// <summary>保存 <c>next</c> 的状态；类型与取值范围见声明。</summary>
            FreeNode* next;
        };

        /// <summary>槽位大小：能同时容纳 T 与链表指针，并按 alignof(T) 对齐</summary>
        static constexpr SizeType SlotSize = Alignment::AlignUp(sizeof(T) > sizeof(FreeNode) ? sizeof(T) : sizeof(FreeNode), alignof(T));

        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            unsigned char* storage;               // 原始内存块
            FreeNode* freeList;                   // 空闲槽链表头
            SizeType used;                            // 已分配槽位数
            std::atomic<SizeType> referenceCount;     // 共享引用计数
        };

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        State* state;

        /// <summary>构造并返回 <c>CreateState</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static State* CreateState()
        {
            void* rawMemory = AlignedMemory::Allocate(sizeof(State), alignof(State));
            if (rawMemory == nullptr)
            {
                return nullptr;
            }
            State* newState = ::new (rawMemory) State();

            newState->storage = static_cast<unsigned char*>(
                AlignedMemory::Allocate(BlockCount * SlotSize, alignof(T)));
            newState->freeList = nullptr;
            newState->used = 0;
            newState->referenceCount.store(1, std::memory_order_relaxed);

            if (newState->storage != nullptr)
            {
                // 逆序串成链表，使首次分配的地址递增（对 cache 预取更友好）
                for (SizeType i = BlockCount; i > 0; --i)
                {
                    FreeNode* node = reinterpret_cast<FreeNode*>(newState->storage + (i - 1) * SlotSize);
                    node->next = newState->freeList;
                    newState->freeList = node;
                }
            }
            return newState;
        }

        /// <summary>提供 <c>Retain</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Retain() noexcept
        {
            if (state != nullptr)
            {
                state->referenceCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release() noexcept
        {
            if (state == nullptr)
            {
                return;
            }
            if (state->referenceCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                AlignedMemory::Deallocate(state->storage, BlockCount * SlotSize, alignof(T));
                state->~State();
                AlignedMemory::Deallocate(state, sizeof(State), alignof(State));
            }
            state = nullptr;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        template <typename U>
        /// <summary>类型 <c>Rebind</c>：职责与用法见下列公开成员。</summary>
        struct Rebind
        {
            /// <summary>别名 <c>Other</c>：等价于声明中的目标类型。</summary>
            using Other = PoolAllocator<U, BlockCount>;
        };

        /// <summary>保存 <c>Capacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Capacity = BlockCount;

        /// <summary>保存 <c>PropagateOnCopyAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>保存 <c>PropagateOnMoveAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnMoveAssignment = true;
        /// <summary>保存 <c>PropagateOnSwap</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnSwap           = true;
        /// <summary>保存 <c>IsAlwaysEqual</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsAlwaysEqual             = false;

        /// <summary>提供 <c>PoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PoolAllocator()
            : state(CreateState())
        {}

        /// <summary>提供 <c>PoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PoolAllocator(const PoolAllocator& other) noexcept
            : state(other.state)
        {
            Retain();
        }

        /// <summary>提供 <c>PoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PoolAllocator(PoolAllocator&& other) noexcept
            : state(other.state)
        {
            other.state = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        PoolAllocator& operator=(const PoolAllocator& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                Retain();
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        PoolAllocator& operator=(PoolAllocator&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                other.state = nullptr;
            }
            return *this;
        }

        /// <summary>提供 <c>~PoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~PoolAllocator() noexcept
        {
            Release();
        }

        /// <summary>提供 <c>Allocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0)
            {
                return nullptr;
            }
            // 池只优化"单个节点"（链表节点、哈希槽位）；连续多元素请求
            // 直接走系统分配，保证容器（List/Deque）拿着池分配器也能正确扩容
            if (count != 1)
            {
                return static_cast<T*>(AlignedMemory::Allocate(count * sizeof(T), alignof(T)));
            }
            if (state == nullptr || state->freeList == nullptr)
            {
                return nullptr;   // 池满
            }
            FreeNode* node = state->freeList;
            state->freeList = node->next;
            ++state->used;
            return reinterpret_cast<T*>(node);
        }

        /// <summary>提供 <c>Deallocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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
            if (state == nullptr)
            {
                return;
            }
            FreeNode* node = reinterpret_cast<FreeNode*>(ptr);
            node->next = state->freeList;
            state->freeList = node;
            --state->used;
        }

        template <typename... Args>
        /// <summary>提供 <c>Construct</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Construct(T* ptr, Args&&... args)
        {
            ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Destroy(T* ptr) noexcept
        {
            ptr->~T();
        }

        /// <summary>池只限制"单节点"的数量；连续块走系统分配，因此上限与通用分配器一致</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        /// <summary>已使用槽位数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Used() const noexcept
        {
            return state == nullptr ? BlockCount : state->used;
        }

        /// <summary>剩余可用槽位数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Available() const noexcept
        {
            return Capacity - Used();
        }

        /// <summary>池是否已耗尽</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return state == nullptr || state->freeList == nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const PoolAllocator& other) const noexcept
        {
            return state == other.state;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const PoolAllocator& other) const noexcept
        {
            return state != other.state;
        }
    };

    // ========================================================================
    //  GrowingPoolAllocator<T, ChunkElements> —— 可增长对象池
    //  【动态版】槽位耗尽时自动追加一个 ChunkElements 大小的新块，
    //  释放的槽位回到 free-list，跨块复用，永不因满而失败（除非内存不足）。
    // ========================================================================
    template <typename T, SizeType ChunkElements = 256>
    /// <summary>类型 <c>GrowingPoolAllocator</c>：职责与用法见下列公开成员。</summary>
    class GrowingPoolAllocator
    {
        static_assert(ChunkElements > 0, "ChunkElements must be greater than zero.");

    private:
        /// <summary>类型 <c>FreeNode</c>：职责与用法见下列公开成员。</summary>
        struct FreeNode
        {
            /// <summary>保存 <c>next</c> 的状态；类型与取值范围见声明。</summary>
            FreeNode* next;
        };

        /// <summary>保存 <c>SlotSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType SlotSize = Alignment::AlignUp(sizeof(T) > sizeof(FreeNode) ? sizeof(T) : sizeof(FreeNode), alignof(T));

        /// <summary>类型 <c>Chunk</c>：职责与用法见下列公开成员。</summary>
        struct Chunk
        {
            /// <summary>保存 <c>next</c> 的状态；类型与取值范围见声明。</summary>
            Chunk* next;
        };

        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>chunkList</c> 的状态；类型与取值范围见声明。</summary>
            Chunk* chunkList;
            /// <summary>保存 <c>freeList</c> 的状态；类型与取值范围见声明。</summary>
            FreeNode* freeList;
            /// <summary>保存 <c>chunkCount</c> 的状态；类型与取值范围见声明。</summary>
            SizeType chunkCount;
            /// <summary>保存 <c>used</c> 的状态；类型与取值范围见声明。</summary>
            SizeType used;
            /// <summary>保存 <c>referenceCount</c> 的状态；类型与取值范围见声明。</summary>
            std::atomic<SizeType> referenceCount;
        };

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        State* state;

        /// <summary>构造并返回 <c>CreateState</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static State* CreateState()
        {
            void* rawMemory = AlignedMemory::Allocate(sizeof(State), alignof(State));
            if (rawMemory == nullptr)
            {
                return nullptr;
            }
            State* newState = ::new (rawMemory) State();
            newState->chunkList = nullptr;
            newState->freeList = nullptr;
            newState->chunkCount = 0;
            newState->used = 0;
            newState->referenceCount.store(1, std::memory_order_relaxed);
            return newState;
        }

        /// <summary>追加一个块，并把其中所有槽位串入 free-list</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool AddChunk()
        {
            SizeType headerBytes = Alignment::AlignUp(sizeof(Chunk), alignof(T));
            SizeType blockBytes = headerBytes + ChunkElements * SlotSize;
            unsigned char* raw = static_cast<unsigned char*>(AlignedMemory::Allocate(blockBytes, alignof(T)));
            if (raw == nullptr)
            {
                return false;
            }

            Chunk* chunk = ::new (static_cast<void*>(raw)) Chunk();
            chunk->next = state->chunkList;
            state->chunkList = chunk;
            ++state->chunkCount;

            unsigned char* slots = raw + headerBytes;
            for (SizeType i = ChunkElements; i > 0; --i)
            {
                FreeNode* node = reinterpret_cast<FreeNode*>(slots + (i - 1) * SlotSize);
                node->next = state->freeList;
                state->freeList = node;
            }
            return true;
        }

        /// <summary>提供 <c>Retain</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Retain() noexcept
        {
            if (state != nullptr)
            {
                state->referenceCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release() noexcept
        {
            if (state == nullptr)
            {
                return;
            }
            if (state->referenceCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                SizeType headerBytes = Alignment::AlignUp(sizeof(Chunk), alignof(T));
                Chunk* chunk = state->chunkList;
                while (chunk != nullptr)
                {
                    Chunk* next = chunk->next;
                    AlignedMemory::Deallocate(chunk, headerBytes + ChunkElements * SlotSize, alignof(T));
                    chunk = next;
                }
                state->~State();
                AlignedMemory::Deallocate(state, sizeof(State), alignof(State));
            }
            state = nullptr;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        template <typename U>
        /// <summary>类型 <c>Rebind</c>：职责与用法见下列公开成员。</summary>
        struct Rebind
        {
            /// <summary>别名 <c>Other</c>：等价于声明中的目标类型。</summary>
            using Other = GrowingPoolAllocator<U, ChunkElements>;
        };

        /// <summary>保存 <c>ChunkCapacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType ChunkCapacity = ChunkElements;

        /// <summary>保存 <c>PropagateOnCopyAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>保存 <c>PropagateOnMoveAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnMoveAssignment = true;
        /// <summary>保存 <c>PropagateOnSwap</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnSwap           = true;
        /// <summary>保存 <c>IsAlwaysEqual</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsAlwaysEqual             = false;

        /// <summary>提供 <c>GrowingPoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        GrowingPoolAllocator()
            : state(CreateState())
        {
            if (state != nullptr)
            {
                AddChunk();   // 预热一块，避免首次分配即触发两次内存申请
            }
        }

        /// <summary>提供 <c>GrowingPoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        GrowingPoolAllocator(const GrowingPoolAllocator& other) noexcept
            : state(other.state)
        {
            Retain();
        }

        /// <summary>提供 <c>GrowingPoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        GrowingPoolAllocator(GrowingPoolAllocator&& other) noexcept
            : state(other.state)
        {
            other.state = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        GrowingPoolAllocator& operator=(const GrowingPoolAllocator& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                Retain();
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        GrowingPoolAllocator& operator=(GrowingPoolAllocator&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                other.state = nullptr;
            }
            return *this;
        }

        /// <summary>提供 <c>~GrowingPoolAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~GrowingPoolAllocator() noexcept
        {
            Release();
        }

        /// <summary>提供 <c>Allocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0)
            {
                return nullptr;
            }
            // 与固定池一致：单节点走池，连续多元素走系统分配
            if (count != 1)
            {
                return static_cast<T*>(AlignedMemory::Allocate(count * sizeof(T), alignof(T)));
            }
            if (state == nullptr)
            {
                return nullptr;
            }
            if (state->freeList == nullptr && !AddChunk())
            {
                return nullptr;
            }
            FreeNode* node = state->freeList;
            state->freeList = node->next;
            ++state->used;
            return reinterpret_cast<T*>(node);
        }

        /// <summary>提供 <c>Deallocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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
            if (state == nullptr)
            {
                return;
            }
            FreeNode* node = reinterpret_cast<FreeNode*>(ptr);
            node->next = state->freeList;
            state->freeList = node;
            --state->used;
        }

        template <typename... Args>
        /// <summary>提供 <c>Construct</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Construct(T* ptr, Args&&... args)
        {
            ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Destroy(T* ptr) noexcept
        {
            ptr->~T();
        }

        /// <summary>池只限制"单节点"的数量；连续块走系统分配，因此上限与通用分配器一致</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        /// <summary>提供 <c>Used</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Used() const noexcept
        {
            return state == nullptr ? 0 : state->used;
        }

        /// <summary>提供 <c>ChunkCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ChunkCount() const noexcept
        {
            return state == nullptr ? 0 : state->chunkCount;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const GrowingPoolAllocator& other) const noexcept
        {
            return state == other.state;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const GrowingPoolAllocator& other) const noexcept
        {
            return state != other.state;
        }
    };

    // ========================================================================
    //  ArenaAllocator<T> —— 区域（bump）分配器
//  【动态版】按块链式增长，分配只是移动指针；不支持单个释放，
    //  由 Clear() 一次性回收整片区域。适合“批量构建、整体销毁”的场景
    //  （如编译器的 AST、一次请求内的临时对象）。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ArenaAllocator</c>：职责与用法见下列公开成员。</summary>
    class ArenaAllocator
    {
    private:
        /// <summary>类型 <c>Chunk</c>：职责与用法见下列公开成员。</summary>
        struct Chunk
        {
            /// <summary>保存 <c>next</c> 的状态；类型与取值范围见声明。</summary>
            Chunk* next;
            /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
            SizeType elementCount;
            /// <summary>保存 <c>usedBytes</c> 的状态；类型与取值范围见声明。</summary>
            SizeType usedBytes;
        };

        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>head</c> 的状态；类型与取值范围见声明。</summary>
            Chunk* head;
            /// <summary>保存 <c>chunkElements</c> 的状态；类型与取值范围见声明。</summary>
            SizeType chunkElements;
            /// <summary>保存 <c>totalBytes</c> 的状态；类型与取值范围见声明。</summary>
            SizeType totalBytes;
            /// <summary>保存 <c>usedBytes</c> 的状态；类型与取值范围见声明。</summary>
            SizeType usedBytes;
            /// <summary>保存 <c>chunkCount</c> 的状态；类型与取值范围见声明。</summary>
            SizeType chunkCount;
            /// <summary>保存 <c>referenceCount</c> 的状态；类型与取值范围见声明。</summary>
            std::atomic<SizeType> referenceCount;
        };

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        State* state;
        /// <summary>保存 <c>bumpPointer</c> 的状态；类型与取值范围见声明。</summary>
        unsigned char* bumpPointer;
        /// <summary>保存 <c>bumpEnd</c> 的状态；类型与取值范围见声明。</summary>
        unsigned char* bumpEnd;

        /// <summary>保存 <c>DefaultChunkElements</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DefaultChunkElements = 256;

        /// <summary>构造并返回 <c>CreateState</c> 描述的新实例或结果。</summary>
        /// <param name="chunkElements">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static State* CreateState(SizeType chunkElements)
        {
            void* rawMemory = AlignedMemory::Allocate(sizeof(State), alignof(State));
            if (rawMemory == nullptr)
            {
                return nullptr;
            }
            State* newState = ::new (rawMemory) State();
            newState->head = nullptr;
            newState->chunkElements = chunkElements == 0 ? DefaultChunkElements : chunkElements;
            newState->totalBytes = 0;
            newState->usedBytes = 0;
            newState->chunkCount = 0;
            newState->referenceCount.store(1, std::memory_order_relaxed);
            return newState;
        }

        /// <summary>申请一个新块并挂到链首，返回其数据区起点</summary>
        /// <param name="elementCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        unsigned char* PushChunk(SizeType elementCount)
        {
            SizeType headerBytes = Alignment::AlignUp(sizeof(Chunk), alignof(T));
            SizeType blockBytes = headerBytes + elementCount * sizeof(T);
            unsigned char* raw = static_cast<unsigned char*>(AlignedMemory::Allocate(blockBytes, alignof(T)));
            if (raw == nullptr)
            {
                return nullptr;
            }

            Chunk* chunk = ::new (static_cast<void*>(raw)) Chunk();
            chunk->next = state->head;
            chunk->elementCount = elementCount;
            chunk->usedBytes = 0;
            state->head = chunk;
            ++state->chunkCount;
            state->totalBytes += blockBytes;

            bumpEnd = raw + blockBytes;
            return raw + headerBytes;
        }

        /// <summary>提供 <c>Retain</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Retain() noexcept
        {
            if (state != nullptr)
            {
                state->referenceCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release() noexcept
        {
            if (state == nullptr)
            {
                return;
            }
            if (state->referenceCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                DestroyChunks();
                state->~State();
                AlignedMemory::Deallocate(state, sizeof(State), alignof(State));
            }
            state = nullptr;
            bumpPointer = nullptr;
            bumpEnd = nullptr;
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DestroyChunks() noexcept
        {
            SizeType headerBytes = Alignment::AlignUp(sizeof(Chunk), alignof(T));
            Chunk* chunk = state->head;
            while (chunk != nullptr)
            {
                Chunk* next = chunk->next;
                AlignedMemory::Deallocate(chunk, headerBytes + chunk->elementCount * sizeof(T), alignof(T));
                chunk = next;
            }
            state->head = nullptr;
            state->chunkCount = 0;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        template <typename U>
        /// <summary>类型 <c>Rebind</c>：职责与用法见下列公开成员。</summary>
        struct Rebind
        {
            /// <summary>别名 <c>Other</c>：等价于声明中的目标类型。</summary>
            using Other = ArenaAllocator<U>;
        };

        /// <summary>保存 <c>PropagateOnCopyAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>保存 <c>PropagateOnMoveAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnMoveAssignment = true;
        /// <summary>保存 <c>PropagateOnSwap</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnSwap           = true;
        /// <summary>保存 <c>IsAlwaysEqual</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsAlwaysEqual             = false;

        /// <summary>提供 <c>ArenaAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="chunkElements">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArenaAllocator(SizeType chunkElements = DefaultChunkElements)
            : state(CreateState(chunkElements))
            , bumpPointer(nullptr)
            , bumpEnd(nullptr)
        {
            if (state != nullptr)
            {
                bumpPointer = PushChunk(state->chunkElements);
            }
        }

        /// <summary>提供 <c>ArenaAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArenaAllocator(const ArenaAllocator& other) noexcept
            : state(other.state)
            , bumpPointer(other.bumpPointer)
            , bumpEnd(other.bumpEnd)
        {
            Retain();
        }

        /// <summary>提供 <c>ArenaAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArenaAllocator(ArenaAllocator&& other) noexcept
            : state(other.state)
            , bumpPointer(other.bumpPointer)
            , bumpEnd(other.bumpEnd)
        {
            other.state = nullptr;
            other.bumpPointer = nullptr;
            other.bumpEnd = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        ArenaAllocator& operator=(const ArenaAllocator& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                bumpPointer = other.bumpPointer;
                bumpEnd = other.bumpEnd;
                Retain();
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        ArenaAllocator& operator=(ArenaAllocator&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                bumpPointer = other.bumpPointer;
                bumpEnd = other.bumpEnd;
                other.state = nullptr;
                other.bumpPointer = nullptr;
                other.bumpEnd = nullptr;
            }
            return *this;
        }

        /// <summary>提供 <c>~ArenaAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ArenaAllocator() noexcept
        {
            Release();
        }

        /// <summary>提供 <c>Allocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0 || state == nullptr)
            {
                return nullptr;
            }

            SizeType bytes = count * sizeof(T);
            if (bumpPointer == nullptr || static_cast<SizeType>(bumpEnd - bumpPointer) < bytes)
            {
                SizeType neededElements = (bytes + sizeof(T) - 1) / sizeof(T);
                SizeType newChunkElements = neededElements > state->chunkElements
                    ? neededElements
                    : state->chunkElements;
                bumpPointer = PushChunk(newChunkElements);
                if (bumpPointer == nullptr)
                {
                    return nullptr;
                }
            }

            T* result = reinterpret_cast<T*>(bumpPointer);
            bumpPointer += bytes;
            state->usedBytes += bytes;
            return result;
        }

        /// <summary>函数 <c>Deallocate</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>T*</c>。</param>
        /// <param name="SizeType">输入参数 <c>SizeType</c>。</param>
        /// <returns>操作结果。</returns>
        void Deallocate(T*, SizeType) noexcept
        {
            // 区域分配器不支持单个释放：内存由 Clear() / 析构统一回收
        }

        template <typename... Args>
        /// <summary>提供 <c>Construct</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Construct(T* ptr, Args&&... args)
        {
            ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Destroy(T* ptr) noexcept
        {
            ptr->~T();
        }

        /// <summary>提供 <c>MaxSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return NumericLimits::MaxValue<SizeType>() / sizeof(T);
        }

        /// <summary>重置分配器：保留第一块内存，bump 指针回到起点（所有既有对象失效）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            if (state == nullptr)
            {
                return;
            }
            // 释放除首块之外的所有块，避免长期运行下内存膨胀
            Chunk* first = state->head;
            if (first != nullptr)
            {
                Chunk* chunk = first->next;
                SizeType headerBytes = Alignment::AlignUp(sizeof(Chunk), alignof(T));
                while (chunk != nullptr)
                {
                    Chunk* next = chunk->next;
                    AlignedMemory::Deallocate(chunk, headerBytes + chunk->elementCount * sizeof(T), alignof(T));
                    chunk = next;
                }
                first->next = nullptr;
                state->head = first;
                state->chunkCount = 1;
                state->totalBytes = headerBytes + first->elementCount * sizeof(T);
                bumpPointer = reinterpret_cast<unsigned char*>(first) + headerBytes;
                bumpEnd = bumpPointer + first->elementCount * sizeof(T);
            }
            state->usedBytes = 0;
        }

        /// <summary>已分配字节数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType UsedBytes() const noexcept
        {
            return state == nullptr ? 0 : state->usedBytes;
        }

        /// <summary>向系统申请的字节总数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ReservedBytes() const noexcept
        {
            return state == nullptr ? 0 : state->totalBytes;
        }

        /// <summary>提供 <c>ChunkCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ChunkCount() const noexcept
        {
            return state == nullptr ? 0 : state->chunkCount;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const ArenaAllocator& other) const noexcept
        {
            return state == other.state;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const ArenaAllocator& other) const noexcept
        {
            return state != other.state;
        }
    };

    // ========================================================================
    //  StackAllocator<T, BufferElements> —— 栈式分配器
    //  【定长版】容量写在模板参数里；支持 SavePoint 快照与 Restore 回滚，
    //  典型用于递归下降解析、渲染帧内的临时对象（LIFO 生命周期）。
    // ========================================================================
    template <typename T, SizeType BufferElements>
    /// <summary>类型 <c>StackAllocator</c>：职责与用法见下列公开成员。</summary>
    class StackAllocator
    {
        static_assert(BufferElements > 0, "BufferElements must be greater than zero.");

    public:
        /// <summary>分配快照：记录分配器在某一时刻的水位</summary>
        struct SavePoint
        {
        private:
            friend class StackAllocator;
            /// <summary>保存 <c>marker</c> 的状态；类型与取值范围见声明。</summary>
            unsigned char* marker;

            /// <summary>执行 <c>SavePoint</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <param name="position">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit SavePoint(unsigned char* position) noexcept
                : marker(position)
            {}
        };

    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
            unsigned char* buffer;
            /// <summary>保存 <c>top</c> 的状态；类型与取值范围见声明。</summary>
            unsigned char* top;
            /// <summary>保存 <c>end</c> 的状态；类型与取值范围见声明。</summary>
            unsigned char* end;
            /// <summary>保存 <c>referenceCount</c> 的状态；类型与取值范围见声明。</summary>
            std::atomic<SizeType> referenceCount;
        };

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        State* state;

        /// <summary>构造并返回 <c>CreateState</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static State* CreateState()
        {
            void* rawMemory = AlignedMemory::Allocate(sizeof(State), alignof(State));
            if (rawMemory == nullptr)
            {
                return nullptr;
            }
            State* newState = ::new (rawMemory) State();
            newState->buffer = static_cast<unsigned char*>(
                AlignedMemory::Allocate(BufferElements * sizeof(T), alignof(T)));
            newState->top = newState->buffer;
            newState->end = (newState->buffer == nullptr) ? nullptr : newState->buffer + BufferElements * sizeof(T);
            newState->referenceCount.store(1, std::memory_order_relaxed);
            return newState;
        }

        /// <summary>提供 <c>Retain</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Retain() noexcept
        {
            if (state != nullptr)
            {
                state->referenceCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release() noexcept
        {
            if (state == nullptr)
            {
                return;
            }
            if (state->referenceCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                AlignedMemory::Deallocate(state->buffer, BufferElements * sizeof(T), alignof(T));
                state->~State();
                AlignedMemory::Deallocate(state, sizeof(State), alignof(State));
            }
            state = nullptr;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        template <typename U>
        /// <summary>类型 <c>Rebind</c>：职责与用法见下列公开成员。</summary>
        struct Rebind
        {
            /// <summary>别名 <c>Other</c>：等价于声明中的目标类型。</summary>
            using Other = StackAllocator<U, BufferElements>;
        };

        /// <summary>保存 <c>Capacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Capacity = BufferElements;

        /// <summary>保存 <c>PropagateOnCopyAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>保存 <c>PropagateOnMoveAssignment</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnMoveAssignment = true;
        /// <summary>保存 <c>PropagateOnSwap</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool PropagateOnSwap           = true;
        /// <summary>保存 <c>IsAlwaysEqual</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsAlwaysEqual             = false;

        /// <summary>提供 <c>StackAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StackAllocator()
            : state(CreateState())
        {}

        /// <summary>提供 <c>StackAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StackAllocator(const StackAllocator& other) noexcept
            : state(other.state)
        {
            Retain();
        }

        /// <summary>提供 <c>StackAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StackAllocator(StackAllocator&& other) noexcept
            : state(other.state)
        {
            other.state = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        StackAllocator& operator=(const StackAllocator& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                Retain();
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        StackAllocator& operator=(StackAllocator&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                state = other.state;
                other.state = nullptr;
            }
            return *this;
        }

        /// <summary>提供 <c>~StackAllocator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~StackAllocator() noexcept
        {
            Release();
        }

        /// <summary>提供 <c>Allocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            if (count == 0 || state == nullptr || state->buffer == nullptr)
            {
                return nullptr;
            }
            SizeType bytes = count * sizeof(T);
            if (static_cast<SizeType>(state->end - state->top) < bytes)
            {
                return nullptr;   // 容量不足：调用方应按失败处理
            }
            T* result = reinterpret_cast<T*>(state->top);
            state->top += bytes;
            return result;
        }

        /// <summary>函数 <c>Deallocate</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>T*</c>。</param>
        /// <param name="SizeType">输入参数 <c>SizeType</c>。</param>
        /// <returns>操作结果。</returns>
        void Deallocate(T*, SizeType) noexcept
        {
            // 单个释放在栈式语义下无意义：请用 Restore / Reset 回滚
        }

        template <typename... Args>
        /// <summary>提供 <c>Construct</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Construct(T* ptr, Args&&... args)
        {
            ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Destroy(T* ptr) noexcept
        {
            ptr->~T();
        }

        /// <summary>提供 <c>MaxSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return BufferElements;
        }

        /// <summary>保存当前水位</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SavePoint GetSavePoint() const noexcept
        {
            return SavePoint(state == nullptr ? nullptr : state->top);
        }

        /// <summary>回滚到某一水位（此前分配的所有对象一并失效）</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Restore(const SavePoint& point) noexcept
        {
            if (state != nullptr && point.marker != nullptr)
            {
                state->top = point.marker;
            }
        }

        /// <summary>清空整个栈</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            if (state != nullptr)
            {
                state->top = state->buffer;
            }
        }

        /// <summary>提供 <c>UsedBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType UsedBytes() const noexcept
        {
            return state == nullptr ? 0 : static_cast<SizeType>(state->top - state->buffer);
        }

        /// <summary>提供 <c>UsedElements</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType UsedElements() const noexcept
        {
            return UsedBytes() / sizeof(T);
        }

        /// <summary>提供 <c>AvailableElements</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType AvailableElements() const noexcept
        {
            return (state == nullptr || state->buffer == nullptr)
                ? 0
                : static_cast<SizeType>(state->end - state->top) / sizeof(T);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const StackAllocator& other) const noexcept
        {
            return state == other.state;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const StackAllocator& other) const noexcept
        {
            return state != other.state;
        }
    };

    // ------------------------------------------------------------------------
    // 默认分配器别名
    // ------------------------------------------------------------------------

    /// <summary>容器默认使用的分配器</summary>
    template <typename T>
    using DefaultAllocator = FreeAllocator<T>;

    // ========================================================================
    //  ArrayOwner<T, Allocator> —— 走分配器的数组所有权（相当于 unique_ptr<T[]>）
    //
    //  为什么需要它
    //  -----------------------------------------------------------------------
    //  内部临时缓冲过去写成
    //        T* buffer = AllocatorTraits<A>::Allocate(n);
    //        ...
    //        AllocatorTraits<A>::Deallocate(buffer, n);
    //  中间只要多一个 return / throw 就会漏。ArrayOwner 把指针和长度绑在一起，
    //  析构自动归还，不引入引用计数、也不做 GC 那套（就是独占所有权）。
    //
    //  只负责**内存**，不构造 / 析构元素——需要元素生命周期的场合请用
    //  ArrayPool（那里会构造 T）或容器的成员函数。
    // ========================================================================
    template <typename T, typename Allocator = DefaultAllocator<T>>
    /// <summary>类型 <c>ArrayOwner</c>：职责与用法见下列公开成员。</summary>
    class ArrayOwner
    {
    private:
        /// <summary>别名 <c>Traits</c>：等价于声明中的目标类型。</summary>
        using Traits = AllocatorTraits<Allocator>;

        /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
        T* data = nullptr;
        /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
        SizeType length = 0;

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType = Allocator;

        /// <summary>提供 <c>ArrayOwner</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArrayOwner() noexcept = default;

        /// <summary>申请 count 个元素；失败时 Data() 为 nullptr（不抛异常）</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArrayOwner(SizeType count)
            : data(Traits::Allocate(count))
            , length(data == nullptr ? 0 : count)
        {}

        /// <summary>提供 <c>~ArrayOwner</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ArrayOwner()
        {
            Reset();
        }

        /// <summary>构造 <c>ArrayOwner</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ArrayOwner&amp;</c>。</param>
        ArrayOwner(const ArrayOwner&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ArrayOwner& operator=(const ArrayOwner&) = delete;

        /// <summary>提供 <c>ArrayOwner</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArrayOwner(ArrayOwner&& other) noexcept
            : data(other.data)
            , length(other.length)
        {
            other.data = nullptr;
            other.length = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        ArrayOwner& operator=(ArrayOwner&& other) noexcept
        {
            if (this != &other)
            {
                Reset();
                data = other.data;
                length = other.length;
                other.data = nullptr;
                other.length = 0;
            }
            return *this;
        }

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Data() const noexcept
        {
            return data;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return length;
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return data == nullptr;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit operator bool() const noexcept
        {
            return data != nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept
        {
            return data[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept
        {
            return data[index];
        }

        /// <summary>放弃所有权（调用方负责按同一分配器释放）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Release() noexcept
        {
            T* result = data;
            data = nullptr;
            length = 0;
            return result;
        }

        /// <summary>释放当前内存；count &gt; 0 时同时申请一块新内存</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(SizeType count = 0)
        {
            if (data != nullptr)
            {
                Traits::Deallocate(data, length);
            }
            data = nullptr;
            length = 0;
            if (count > 0)
            {
                data = Traits::Allocate(count);
                length = data == nullptr ? 0 : count;
            }
        }
    };

}  // namespace ASL::Memory
