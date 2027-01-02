#pragma once

// ============================================================================
//  ASL/Core/Delegate.h
//  Delegate<R(Args...)> —— 类型擦除的可调用体（对标 std::function）
//
//  基本用法
//  --------------------------------------------------------------------------
//      ASL::Delegate<int(int)> square = [](int v) { return v * v; };
//      int r = square(7);                       // 49
//
//      auto d = ASL::MakeDelegate<void(int)>([](int v) { Use(v); });
//      auto m = ASL::BindMember(object, &Widget::Layout);   // 绑定成员函数
//
//  相对 std::function 的差异（均为刻意设计）
//  --------------------------------------------------------------------------
//  1. 内联缓冲 24 字节（3 个指针）。std::function 在 libstdc++ 只有 16 字节，
//     「对象指针 + 成员指针」这类最常见的回调会溢出到堆；这里可以留在栈上。
//  2. vtable 是按 <签名, 可调用体类型> 生成的编译期常量表，直接放 .rodata：
//     没有虚函数、没有 RTTI、没有运行时注册，取表地址是链接期常量。
//  3. 平凡可拷贝的可调用体（函数指针、捕获了 POD 的 lambda、成员指针组合）
//     的拷贝走 memcpy、析构是空操作。std::function 在这条路径上仍要经过
//     manager 指针的 switch 分派。
//  4. 内联 / 堆两种存储各自有专属 invoker：调用点不需要判断存储位置，
//     只有一次间接调用。
//  5. 空调用不再要求异常可用：operator() 走冷路径抛 InvalidOperationException，
//     TryInvoke 则返回 false 且不抛。std::function 只能抛 bad_function_call。
//  6. 提供 Target<T>() / HasTarget<T>() / TargetTypeToken()，可以安全地取回
//     原始可调用体做检查，不需要 typeid。
//
//  约束与边界
//  --------------------------------------------------------------------------
//  * 可调用体必须可拷贝构造（与 std::function 相同）。需要独占语义时把
//    unique_ptr 之类包进 Memory::SharedPointer 再捕获。
//  * 内联要求：sizeof(F) <= 24、alignof(F) <= alignof(std::max_align_t)、
//    且移动构造不抛。否则自动转堆分配，语义不变。
//  * 调用 const 对象上的 Delegate 允许修改可调用体的内部状态（mutable 语义），
//    与 std::function 一致。
//  * 不保证线程安全：同一 Delegate 的并发调用要求可调用体自身可并发；
//    并发改写 Delegate 需外部同步。
// ============================================================================

#include "Traits.h"
#include "CoreTraits.h"
#include "Types.h"
#include "../Collections/List.h"
#include "../Runtime/Exceptions.h"

#include <array>
#include <cstring>
#include <functional>
#include <new>
#include <type_traits>
#include <utility>

namespace ASL
{
    template <typename Signature>
    class Delegate;

    template <typename Signature>
    class DelegateRef;

    template <typename Signature>
    class MoveOnlyDelegate;

    template <typename Signature>
    class DelegateList;

    // ========================================================================
    //  DelegateDetail —— 签名的编译期分解与按类型的存储操作
    // ========================================================================
    namespace DelegateDetail
    {
        /// <summary>内联缓冲字节数（3 个指针宽）。</summary>
        inline constexpr SizeType InlineCapacity = 3 * sizeof(void*);

        // --------------------------------------------------------------------
        //  签名提取：支持函数类型、函数指针、成员函数指针与仿函数
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = void;
        };

        template <typename R, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R(Args...)>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename R, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R (*)(Args...)>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename R, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R (&)(Args...)>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R (C::*)(Args...)>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R (C::*)(Args...) const>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R (C::*)(Args...) noexcept>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>SignatureOf</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOf<R (C::*)(Args...) const noexcept>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = R(Args...);
        };

        template <typename F>
        /// <summary>类型 <c>SignatureOfFunctor</c>：职责与用法见下列公开成员。</summary>
        struct SignatureOfFunctor
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = typename SignatureOf<decltype(&F::operator())>::Type;
        };

        /// <summary>从任意可调用体推导签名（用于 CTAD）。</summary>
        template <typename F, bool IsClass = std::is_class_v<Decay<F>>>
        struct DeducedSignature : SignatureOf<Decay<F>>
        {};

        template <typename F>
        /// <summary>类型 <c>DeducedSignature</c>：职责与用法见下列公开成员。</summary>
        struct DeducedSignature<F, true> : SignatureOfFunctor<Decay<F>>
        {};

        // --------------------------------------------------------------------
        //  类型标记：复用 Core/TypeToken.h 的零 RTTI 公共工具
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>函数 <c>TagOf</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const void* TagOf() noexcept
        {
            return ASL::TypeToken<T>();
        }

        // --------------------------------------------------------------------
        //  invoker：Inline 由调用方按存储方式选择，因此热点路径没有分支
        // --------------------------------------------------------------------
        template <typename F, bool Inline, typename R, typename... Args>
        /// <summary>函数 <c>InvokeErased</c>：按参数完成对应操作。</summary>
        /// <param name="storage">输入参数 <c>storage</c>。</param>
        /// <param name="arguments">输入参数 <c>arguments</c>。</param>
        /// <returns>操作结果。</returns>
        R InvokeErased(const void* storage, Args&&... arguments)
        {
            F* target = nullptr;
            if constexpr (Inline)
            {
                // storage 本身就是对象地址：直接重解释，指针常量折叠成加法
                target = const_cast<F*>(reinterpret_cast<const F*>(storage));
            }
            else
            {
                // 用 memcpy 取指针，避免 reinterpret_cast<F* const*> 的类型双关；
                // 优化后就是一次普通加载。
                std::memcpy(&target, storage, sizeof(void*));
            }
            if constexpr (std::is_void_v<R>)
            {
                std::invoke(*target, std::forward<Args>(arguments)...);
            }
            else
            {
                return std::invoke(*target, std::forward<Args>(arguments)...);
            }
        }

        // --------------------------------------------------------------------
        //  存储操作：参数一律是「对象地址」（内联时为缓冲地址，堆时为分配块）
        // --------------------------------------------------------------------
        template <typename F>
        /// <summary>函数 <c>CopyErased</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <returns>操作结果。</returns>
        void CopyErased(void* destination, const void* source) noexcept(
            std::is_nothrow_copy_constructible_v<F>)
        {
            if constexpr (std::is_trivially_copyable_v<F>)
            {
                std::memcpy(destination, source, sizeof(F));
            }
            else
            {
                ::new (destination) F(*static_cast<const F*>(source));
            }
        }

        /// <summary>仅内联存储使用；堆存储移动时只搬运指针。</summary>
        template <typename F>
        void MoveErased(void* destination, void* source) noexcept
        {
            if constexpr (std::is_trivially_copyable_v<F>)
            {
                std::memcpy(destination, source, sizeof(F));
            }
            else
            {
                F* from = static_cast<F*>(source);
                ::new (destination) F(std::move(*from));
                from->~F();
            }
        }

        template <typename F>
        /// <summary>函数 <c>DestroyErased</c>：按参数完成对应操作。</summary>
        /// <param name="object">输入参数 <c>object</c>。</param>
        /// <returns>操作结果。</returns>
        void DestroyErased(void* object) noexcept
        {
            if constexpr (!std::is_trivially_destructible_v<F>)
            {
                static_cast<F*>(object)->~F();
            }
        }

        /// <summary>可调用体是否可以放进内联缓冲。</summary>
        template <typename F>
        inline constexpr bool FitsInline =
            sizeof(F) <= InlineCapacity &&
            alignof(F) <= alignof(std::max_align_t) &&
            std::is_nothrow_move_constructible_v<F>;

        // --------------------------------------------------------------------
        //  类型擦除表：每个 <签名, 可调用体类型> 一个编译期常量
        // --------------------------------------------------------------------
        template <typename R, typename... Args>
        /// <summary>类型 <c>Operations</c>：职责与用法见下列公开成员。</summary>
        struct Operations
        {
            /// <summary>调用入口（已按存储方式特化）。</summary>
            R (*Invoker)(const void* storage, Args&&... arguments);
            /// <summary>在目标地址上构造副本。</summary>
            void (*Copy)(void* destination, const void* source);
            /// <summary>内联对象的移动构造（堆存储不使用）。</summary>
            void (*Move)(void* destination, void* source) noexcept;
            /// <summary>析构目标地址上的对象。</summary>
            void (*Destroy)(void* object) noexcept;
            /// <summary>可调用体尺寸。</summary>
            SizeType Size;
            /// <summary>可调用体对齐。</summary>
            SizeType Alignment;
            /// <summary>可调用体的类型标记（替代 typeid）。</summary>
            const void* Tag;
            /// <summary>是否内联存储。</summary>
            bool Inline;
            /// <summary>是否平凡可拷贝（拷贝/析构可省去构造与析构调用）。</summary>
            bool Trivial;
        };

        template <typename F, typename R, typename... Args>
        /// <summary>函数 <c>BuildOperations</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Operations<R, Args...> BuildOperations() noexcept
        {
            Operations<R, Args...> operations{};
            operations.Invoker = &InvokeErased<F, FitsInline<F>, R, Args...>;
            operations.Copy = &CopyErased<F>;
            operations.Move = &MoveErased<F>;
            operations.Destroy = &DestroyErased<F>;
            operations.Size = sizeof(F);
            operations.Alignment = alignof(F);
            operations.Tag = TagOf<F>();
            operations.Inline = FitsInline<F>;
            operations.Trivial = std::is_trivially_copyable_v<F>;
            return operations;
        }

        template <typename F, typename Signature>
        struct OperationsHolder;

        template <typename F, typename R, typename... Args>
        /// <summary>类型 <c>OperationsHolder</c>：职责与用法见下列公开成员。</summary>
        struct OperationsHolder<F, R(Args...)>
        {
            /// <summary>常量初始化：无守卫变量、无运行时注册，地址是链接期常量。</summary>
            inline static constexpr Operations<R, Args...> Value =
                BuildOperations<F, R, Args...>();
        };

        // --------------------------------------------------------------------
        //  move-only 可调用体的操作表
        //
        //  不能复用 BuildOperations：它会取 &CopyErased<F>，从而实例化出对
        //  move-only 类型非法的拷贝构造。这里 Copy 直接留空，其余完全相同。
        // --------------------------------------------------------------------
        template <typename F, typename R, typename... Args>
        /// <summary>函数 <c>BuildMoveOnlyOperations</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Operations<R, Args...> BuildMoveOnlyOperations() noexcept
        {
            Operations<R, Args...> operations{};
            operations.Invoker = &InvokeErased<F, FitsInline<F>, R, Args...>;
            operations.Copy = nullptr;
            operations.Move = &MoveErased<F>;
            operations.Destroy = &DestroyErased<F>;
            operations.Size = sizeof(F);
            operations.Alignment = alignof(F);
            operations.Tag = TagOf<F>();
            operations.Inline = FitsInline<F>;
            operations.Trivial = std::is_trivially_copyable_v<F>;
            return operations;
        }

        template <typename F, typename Signature>
        struct MoveOnlyOperationsHolder;

        template <typename F, typename R, typename... Args>
        /// <summary>类型 <c>MoveOnlyOperationsHolder</c>：职责与用法见下列公开成员。</summary>
        struct MoveOnlyOperationsHolder<F, R(Args...)>
        {
            inline static constexpr Operations<R, Args...> Value =
                BuildMoveOnlyOperations<F, R, Args...>();
        };

        // --------------------------------------------------------------------
        //  非拥有视图（DelegateRef）的 trampoline
        //
        //  state 指向视图里那个 8 字节槽：内容要么是「可调用对象的地址」，
        //  要么是「函数指针的位模式」。两种都用 memcpy 读出，避免函数指针
        //  与 void* 之间非标准的 reinterpret_cast。
        // --------------------------------------------------------------------
        template <typename F, typename R, typename... Args>
        /// <summary>函数 <c>InvokeObjectRef</c>：按参数完成对应操作。</summary>
        /// <param name="state">输入参数 <c>state</c>。</param>
        /// <param name="arguments">输入参数 <c>arguments</c>。</param>
        /// <returns>操作结果。</returns>
        R InvokeObjectRef(const void* state, Args&&... arguments)
        {
            const void* target = nullptr;
            std::memcpy(&target, state, sizeof(void*));
            F* object = static_cast<F*>(const_cast<void*>(target));
            if constexpr (std::is_void_v<R>)
            {
                std::invoke(*object, std::forward<Args>(arguments)...);
            }
            else
            {
                return std::invoke(*object, std::forward<Args>(arguments)...);
            }
        }

        template <typename F, typename R, typename... Args>
        /// <summary>函数 <c>InvokeFunctionRef</c>：按参数完成对应操作。</summary>
        /// <param name="state">输入参数 <c>state</c>。</param>
        /// <param name="arguments">输入参数 <c>arguments</c>。</param>
        /// <returns>操作结果。</returns>
        R InvokeFunctionRef(const void* state, Args&&... arguments)
        {
            F function = nullptr;
            std::memcpy(&function, state, sizeof(function));
            if constexpr (std::is_void_v<R>)
            {
                std::invoke(function, std::forward<Args>(arguments)...);
            }
            else
            {
                return std::invoke(function, std::forward<Args>(arguments)...);
            }
        }

        // --------------------------------------------------------------------
        //  原始内存分配：对齐超过默认值的类型走对齐版本，必须配对释放
        // --------------------------------------------------------------------
        template <typename F>
        /// <summary>函数 <c>AllocateTarget</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* AllocateTarget()
        {
            if constexpr (alignof(F) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            {
                return ::operator new(sizeof(F), std::align_val_t{alignof(F)});
            }
            else
            {
                return ::operator new(sizeof(F));
            }
        }

        template <typename F>
        /// <summary>函数 <c>DeallocateTarget</c>：按参数完成对应操作。</summary>
        /// <param name="memory">输入参数 <c>memory</c>。</param>
        /// <returns>操作结果。</returns>
        void DeallocateTarget(void* memory) noexcept
        {
            if constexpr (alignof(F) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            {
                ::operator delete(memory, std::align_val_t{alignof(F)});
            }
            else
            {
                ::operator delete(memory);
            }
        }

        /// <summary>函数 <c>AllocateRaw</c>：按参数完成对应操作。</summary>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <param name="alignment">输入参数 <c>alignment</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline void* AllocateRaw(SizeType size, SizeType alignment)
        {
            if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            {
                return ::operator new(size, std::align_val_t{alignment});
            }
            return ::operator new(size);
        }

        /// <summary>函数 <c>DeallocateRaw</c>：按参数完成对应操作。</summary>
        /// <param name="memory">输入参数 <c>memory</c>。</param>
        /// <param name="alignment">输入参数 <c>alignment</c>。</param>
        /// <returns>操作结果。</returns>
        inline void DeallocateRaw(void* memory, SizeType alignment) noexcept
        {
            if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            {
                ::operator delete(memory, std::align_val_t{alignment});
                return;
            }
            ::operator delete(memory);
        }
    }

    // ========================================================================
    //  Delegate<R(Args...)>
    // ========================================================================
    /// <summary>类型擦除的可调用体（对标 std::function，更小的内联占用与更少的间接跳转）。</summary>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    template <typename R, typename... Args>
    class Delegate<R(Args...)>
    {
    public:
        /// <summary>签名类型。</summary>
        using Signature = R(Args...);
        /// <summary>返回类型。</summary>
        using ResultType = R;
        /// <summary>内联缓冲字节数。</summary>
        static constexpr SizeType InlineCapacity = DelegateDetail::InlineCapacity;

    private:
        /// <summary>别名 <c>Operations</c>：等价于声明中的目标类型。</summary>
        using Operations = DelegateDetail::Operations<R, Args...>;

        // --------------------------------------------------------------------
        //  槽布局：缓冲在前、表指针在后，使 sizeof 保持在 4 个指针以内
        //  （24 字节缓冲 + 8 字节表指针 = 32，与 std::function 同尺寸，
        //   但可用内联空间从 16 字节提升到 24 字节）
        // --------------------------------------------------------------------
        alignas(std::max_align_t) unsigned char buffer[InlineCapacity];
        const Operations* operations = nullptr;

    public:
        // --------------------------------------------------------------------
        //  构造 / 析构
        // --------------------------------------------------------------------
        // 用户提供（而非 = default）以便 `const Delegate<...> value;` 合法
        /// <summary>函数 <c>Delegate</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Delegate() noexcept {}

        /// <summary>用 nullptr 构造空委托（不持有目标）。</summary>
        /// <param name="arg1">仅接受 <c>std::nullptr_t</c> 的占位参数。</param>
        Delegate(std::nullptr_t) noexcept {}

        /// <summary>函数 <c>Delegate</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate(const Delegate& other)
        {
            CopyFrom(other);
        }

        /// <summary>函数 <c>Delegate</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate(Delegate&& other) noexcept
        {
            MoveFrom(other);
        }

        template <typename F,
                  typename = std::enable_if_t<!std::is_same_v<Decay<F>, Delegate>>>
        /// <summary>函数 <c>Delegate</c>：按参数完成对应操作。</summary>
        /// <param name="callable">输入参数 <c>callable</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate(F&& callable)
        {
            Assign(std::forward<F>(callable));
        }

        /// <summary>函数 <c>~Delegate</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~Delegate()
        {
            Clear();
        }

        // --------------------------------------------------------------------
        //  赋值
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate& operator=(const Delegate& other)
        {
            if (this != &other)
            {
                // 先构造再交换：拷贝抛异常时 *this 保持原值
                Delegate temporary(other);
                Swap(temporary);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate& operator=(Delegate&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                MoveFrom(other);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate& operator=(std::nullptr_t) noexcept
        {
            Clear();
            return *this;
        }

        template <typename F,
                  typename = std::enable_if_t<!std::is_same_v<Decay<F>, Delegate>>>
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="callable">输入参数 <c>callable</c>。</param>
        /// <returns>操作结果。</returns>
        Delegate& operator=(F&& callable)
        {
            Delegate temporary(std::forward<F>(callable));
            Swap(temporary);
            return *this;
        }

        // --------------------------------------------------------------------
        //  调用
        // --------------------------------------------------------------------
        /// <summary>调用目标；为空时抛 InvalidOperationException。</summary>
        R operator()(Args... arguments) const
        {
            if (ASL_UNLIKELY(operations == nullptr))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Delegate invoked while empty");
            }
            return operations->Invoker(static_cast<const void*>(buffer),
                                       std::forward<Args>(arguments)...);
        }

        /// <summary>目标非空时调用，返回是否真的调用了（不抛异常）。仅非 void 返回可用。</summary>
        /// <param name="output">结果写回位置。</param>
        /// <param name="arguments">实参。</param>
        /// <returns>调用了返回 true；为空返回 false 且不修改 output。</returns>
        template <typename TResult = R, typename... TArguments>
            requires (!std::is_void_v<TResult>)
        [[nodiscard]] bool TryInvoke(TResult& output, TArguments&&... arguments) const
        {
            if (operations == nullptr)
            {
                return false;
            }
            output = operations->Invoker(static_cast<const void*>(buffer),
                                         std::forward<TArguments>(arguments)...);
            return true;
        }

        /// <summary>目标非空时调用，返回是否真的调用了（不抛异常）。仅 void 返回可用。</summary>
        /// <param name="arguments">实参。</param>
        /// <returns>调用了返回 true；为空返回 false。</returns>
        template <typename... TArguments>
            requires std::is_void_v<R>
        [[nodiscard]] bool TryInvoke(TArguments&&... arguments) const
        {
            if (operations == nullptr)
            {
                return false;
            }
            operations->Invoker(static_cast<const void*>(buffer),
                                std::forward<TArguments>(arguments)...);
            return true;
        }

        // --------------------------------------------------------------------
        //  状态查询
        // --------------------------------------------------------------------
        /// <summary>是否没有目标。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return operations == nullptr; }

        /// <summary>是否有目标。</summary>
        [[nodiscard]] explicit operator bool() const noexcept { return operations != nullptr; }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return operations == nullptr; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(std::nullptr_t) const noexcept { return operations != nullptr; }

        /// <summary>目标是否内联存放（未发生堆分配）。</summary>
        [[nodiscard]] bool IsInline() const noexcept
        {
            return operations != nullptr && operations->Inline;
        }

        /// <summary>目标可调用体的字节数；空时为 0。</summary>
        [[nodiscard]] SizeType TargetSize() const noexcept
        {
            return operations == nullptr ? 0 : operations->Size;
        }

        /// <summary>目标类型标记，可与 DelegateDetail::TagOf&lt;T&gt;() 比较。</summary>
        [[nodiscard]] const void* TargetTypeToken() const noexcept
        {
            return operations == nullptr ? nullptr : operations->Tag;
        }

        // --------------------------------------------------------------------
        //  目标访问（替代 std::function::target）
        // --------------------------------------------------------------------
        /// <summary>目标是否为 T 类型。</summary>
        template <typename T>
        [[nodiscard]] bool HasTarget() const noexcept
        {
            const Operations* expected = OperationsOf<T>();
            return expected != nullptr && operations == expected;
        }

        /// <summary>取目标指针；类型不匹配或为空时返回 nullptr。</summary>
        template <typename T>
        [[nodiscard]] const RemoveCvRef<T>* Target() const noexcept
        {
            if (!HasTarget<T>())
            {
                return nullptr;
            }
            return static_cast<const RemoveCvRef<T>*>(TargetObject());
        }

        /// <summary>取目标指针（可变）；类型不匹配或为空时返回 nullptr。</summary>
        template <typename T>
        [[nodiscard]] RemoveCvRef<T>* Target() noexcept
        {
            return const_cast<RemoveCvRef<T>*>(
                static_cast<const Delegate&>(*this).template Target<T>());
        }

        // --------------------------------------------------------------------
        //  重置 / 交换
        // --------------------------------------------------------------------
        /// <summary>清空目标。</summary>
        void Clear() noexcept
        {
            if (operations == nullptr)
            {
                return;
            }
            if (operations->Inline)
            {
                // 平凡目标没有析构语义，省掉一次间接调用
                if (!operations->Trivial)
                {
                    operations->Destroy(static_cast<void*>(buffer));
                }
            }
            else
            {
                void* memory = nullptr;
                std::memcpy(&memory, buffer, sizeof(void*));
                operations->Destroy(memory);
                DelegateDetail::DeallocateRaw(memory, operations->Alignment);
            }
            operations = nullptr;
        }

        /// <summary>清空目标（与 Clear 等价，保留 .NET 习惯命名）。</summary>
        void Reset() noexcept { Clear(); }

        /// <summary>替换目标（强异常保证：构造失败时保持原值）。</summary>
        template <typename F,
                  typename = std::enable_if_t<!std::is_same_v<Decay<F>, Delegate>>>
        void Reset(F&& callable)
        {
            Delegate temporary(std::forward<F>(callable));
            Swap(temporary);
        }

        /// <summary>与另一个 Delegate 交换目标。</summary>
        void Swap(Delegate& other) noexcept
        {
            if (this == &other)
            {
                return;
            }
            // MoveFrom 要求目标侧为空，因此按「腾空 → 各自接管」三步完成交换
            Delegate temporary(std::move(*this));
            MoveFrom(other);
            other.MoveFrom(temporary);
        }

        /// <summary>函数 <c>swap</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        friend void swap(Delegate& left, Delegate& right) noexcept { left.Swap(right); }

    private:
        // --------------------------------------------------------------------
        //  内部：类型 T 若是该签名的合法可调用体，则给出它的 Operations 表
        //  （否则为 nullptr；这样 Target&lt;int&gt;() 之类只需返回 nullptr，不会硬错误）
        // --------------------------------------------------------------------
        template <typename T>
        [[nodiscard]] static const Operations* OperationsOf() noexcept
        {
            if constexpr (std::is_invocable_r_v<R, RemoveCvRef<T>&, Args...>)
            {
                return &DelegateDetail::OperationsHolder<RemoveCvRef<T>, Signature>::Value;
            }
            else
            {
                return nullptr;
            }
        }

        // --------------------------------------------------------------------
        //  内部：目标对象地址（内联为缓冲地址，堆为持有的指针）
        // --------------------------------------------------------------------
        [[nodiscard]] const void* TargetObject() const noexcept
        {
            if (operations->Inline)
            {
                return static_cast<const void*>(buffer);
            }
            void* memory = nullptr;
            std::memcpy(&memory, buffer, sizeof(void*));
            return memory;
        }

        void StorePointer(void* memory) noexcept
        {
            std::memcpy(buffer, &memory, sizeof(void*));
        }

        // --------------------------------------------------------------------
        //  内部：构造目标（要求当前为空）
        // --------------------------------------------------------------------
        template <typename F>
        void Assign(F&& callable)
        {
            using Target = Decay<F>;
            static_assert(std::is_invocable_r_v<R, Target&, Args...>,
                          "Delegate: callable is not invocable with the declared signature");
            static_assert(std::is_copy_constructible_v<Target>,
                          "Delegate: callable must be copy constructible; "
                          "wrap move-only callables in Memory::SharedPointer");

            if constexpr (DelegateDetail::FitsInline<Target>)
            {
                // 先构造成功再登记 vtable：构造抛异常时保持空状态
                ::new (static_cast<void*>(buffer)) Target(std::forward<F>(callable));
                operations = &DelegateDetail::OperationsHolder<Target, Signature>::Value;
            }
            else
            {
                void* memory = DelegateDetail::AllocateTarget<Target>();
                try
                {
                    ::new (memory) Target(std::forward<F>(callable));
                }
                catch (...)
                {
                    DelegateDetail::DeallocateTarget<Target>(memory);
                    throw;
                }
                StorePointer(memory);
                operations = &DelegateDetail::OperationsHolder<Target, Signature>::Value;
            }
        }

        void CopyFrom(const Delegate& other)
        {
            const Operations* ops = other.operations;
            if (ops == nullptr)
            {
                return;
            }
            if (ops->Inline)
            {
                // 平凡可拷贝的目标直接 memcpy：连一次间接调用都不需要。
                // 拷贝长度用编译期常量而不是 ops->Size —— 后者是运行期值，
                // 会被编成一次 libc memcpy 调用，比 3 条加载/存储慢一个量级。
                // 尾部的未初始化字节按 unsigned char 读取，是标准允许的。
                if (ops->Trivial)
                {
                    std::memcpy(buffer, other.buffer, InlineCapacity);
                }
                else
                {
                    ops->Copy(static_cast<void*>(buffer), static_cast<const void*>(other.buffer));
                }
                operations = ops;
                return;
            }

            void* memory = DelegateDetail::AllocateRaw(ops->Size, ops->Alignment);
            try
            {
                ops->Copy(memory, other.TargetObject());
            }
            catch (...)
            {
                DelegateDetail::DeallocateRaw(memory, ops->Alignment);
                throw;
            }
            StorePointer(memory);
            operations = ops;
        }

        void MoveFrom(Delegate& other) noexcept
        {
            operations = other.operations;
            if (operations == nullptr)
            {
                return;
            }
            if (operations->Inline)
            {
                if (operations->Trivial)
                {
                    // 同拷贝路径：长度用编译期常量，只搬有效字节
                    std::memcpy(buffer, other.buffer, InlineCapacity);
                }
                else
                {
                    operations->Move(static_cast<void*>(buffer), other.buffer);
                }
            }
            else
            {
                // 堆存储：只搬运指针，源对象不再持有所有权
                std::memcpy(buffer, other.buffer, sizeof(void*));
            }
            other.operations = nullptr;
        }
    };

    // ========================================================================
    //  推导指引：Delegate d = [](int v) { return v; };  // → Delegate<int(int)>
    // ========================================================================
    template <typename F>
    /// <summary>函数 <c>Delegate</c>：按参数完成对应操作。</summary>
    /// <param name="F">输入参数 <c>F</c>。</param>
    /// <returns>操作结果。</returns>
    Delegate(F) -> Delegate<typename DelegateDetail::DeducedSignature<F>::Type>;

    // ========================================================================
    //  DelegateRef<R(Args...)> —— 非拥有可调用体视图
    //
    //  对标 C++26 std::function_ref，与 ASL::Collections::Span 对称：
    //    * 对象恰好 16 字节（8 字节槽 + 8 字节 trampoline），零分配、零拷贝；
    //    * 只绑定左值可调用体；**故意拒绝绑定临时对象**，避免视图悬垂
    //      （这是 function_ref 最常见的误用）；函数指针单独走可移植的
    //      位模式存储，不需要函数指针 ↔ void* 的非标准转换；
    //    * 适合「同步回调参数」：调用方不必为一次调用构造/拷贝 Delegate。
    //
    //  生命周期：视图不延长被绑定对象的寿命，必须比本次同步调用活得久。
    //  与 std::function_ref 的差异：ASL 允许空状态（默认 / nullptr），
    //  空调用走与 Delegate 一致的冷异常路径，并提供不抛的 TryInvoke。
    // ========================================================================
    /// <summary>非拥有的可调用体视图（零分配，仅绑定左值）。</summary>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    template <typename R, typename... Args>
    class DelegateRef<R(Args...)>
    {
    public:
        /// <summary>签名类型。</summary>
        using Signature = R(Args...);
        /// <summary>返回类型。</summary>
        using ResultType = R;

    private:
        /// <summary>别名 <c>Invoker</c>：等价于声明中的目标类型。</summary>
        using Invoker = R (*)(const void* state, Args&&... arguments);

        // 8 字节槽：对象地址，或函数指针的位模式
        alignas(alignof(void*)) unsigned char state[sizeof(void*)];
        Invoker invoker = nullptr;

    public:
        /// <summary>函数 <c>DelegateRef</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        DelegateRef() noexcept = default;
        /// <summary>函数 <c>DelegateRef</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        DelegateRef(std::nullptr_t) noexcept {}
        /// <summary>拷贝构造：复制目标引用（默认实现，仅复制轻量状态）。</summary>
        /// <param name="other">源委托。</param>
        DelegateRef(const DelegateRef&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const DelegateRef&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DelegateRef& operator=(const DelegateRef&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        DelegateRef& operator=(std::nullptr_t) noexcept
        {
            invoker = nullptr;
            return *this;
        }

        /// <summary>绑定函数指针（含可隐式转换的 noexcept 函数指针）。</summary>
        DelegateRef(R (*function)(Args...)) noexcept
        {
            std::memcpy(state, &function, sizeof(function));
            invoker = &DelegateDetail::InvokeFunctionRef<R (*)(Args...), R, Args...>;
        }

        /// <summary>绑定左值可调用体 / 函数引用；右值被约束排除，避免悬垂。</summary>
        template <typename F,
                  typename = std::enable_if_t<
                      !std::is_same_v<RemoveCvRef<F>, DelegateRef> &&
                      std::is_lvalue_reference_v<F&&> &&
                      std::is_invocable_r_v<R, RemoveCvRef<F>&, Args...>>>
        DelegateRef(F&& callable) noexcept
        {
            using Target = RemoveCvRef<F>;
            if constexpr (std::is_function_v<std::remove_reference_t<F>>)
            {
                // 函数左值：转成函数指针存位模式，避免函数地址 → void* 的转换
                using FunctionPointer = std::add_pointer_t<std::remove_reference_t<F>>;
                FunctionPointer function = std::addressof(callable);
                std::memcpy(state, &function, sizeof(function));
                invoker = &DelegateDetail::InvokeFunctionRef<FunctionPointer, R, Args...>;
            }
            else
            {
                const void* object = static_cast<const void*>(std::addressof(callable));
                std::memcpy(state, &object, sizeof(object));
                invoker = &DelegateDetail::InvokeObjectRef<Target, R, Args...>;
            }
        }

        /// <summary>调用目标；为空时抛 InvalidOperationException。</summary>
        R operator()(Args... arguments) const
        {
            if (ASL_UNLIKELY(invoker == nullptr))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("DelegateRef invoked while empty");
            }
            return invoker(static_cast<const void*>(state), std::forward<Args>(arguments)...);
        }

        /// <summary>目标非空时调用并写回结果（不抛异常）。仅非 void 返回可用。</summary>
        template <typename TResult = R, typename... TArguments>
            requires (!std::is_void_v<TResult>)
        [[nodiscard]] bool TryInvoke(TResult& output, TArguments&&... arguments) const
        {
            if (invoker == nullptr)
            {
                return false;
            }
            output = invoker(static_cast<const void*>(state),
                             std::forward<TArguments>(arguments)...);
            return true;
        }

        /// <summary>目标非空时调用（不抛异常）。仅 void 返回可用。</summary>
        template <typename... TArguments>
            requires std::is_void_v<R>
        [[nodiscard]] bool TryInvoke(TArguments&&... arguments) const
        {
            if (invoker == nullptr)
            {
                return false;
            }
            invoker(static_cast<const void*>(state), std::forward<TArguments>(arguments)...);
            return true;
        }

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return invoker == nullptr; }
        /// <summary>函数 <c>bool</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] explicit operator bool() const noexcept { return invoker != nullptr; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return invoker == nullptr; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(std::nullptr_t) const noexcept { return invoker != nullptr; }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept { invoker = nullptr; }
        /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Reset() noexcept { Clear(); }

        /// <summary>重新绑定到另一个左值可调用体。</summary>
        template <typename F>
        void Reset(F&& callable) noexcept
        {
            DelegateRef replacement(std::forward<F>(callable));
            *this = replacement;
        }

        /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        void Swap(DelegateRef& other) noexcept
        {
            DelegateRef temporary = *this;
            *this = other;
            other = temporary;
        }

        /// <summary>函数 <c>swap</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        friend void swap(DelegateRef& left, DelegateRef& right) noexcept { left.Swap(right); }
    };

    template <typename F>
    /// <summary>函数 <c>DelegateRef</c>：按参数完成对应操作。</summary>
    /// <param name="F">输入参数 <c>F</c>。</param>
    /// <returns>操作结果。</returns>
    DelegateRef(F) -> DelegateRef<typename DelegateDetail::DeducedSignature<F>::Type>;

    template <typename Signature, typename F>
    /// <summary>函数 <c>MakeDelegateRef</c>：按参数完成对应操作。</summary>
    /// <param name="callable">输入参数 <c>callable</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] DelegateRef<Signature> MakeDelegateRef(F&& callable) noexcept
    {
        return DelegateRef<Signature>(std::forward<F>(callable));
    }

    // ========================================================================
    //  工厂
    // ========================================================================
    /// <summary>构造 Delegate（显式指定签名，便于在重载较多时消除歧义）。</summary>
    template <typename Signature, typename F>
    [[nodiscard]] Delegate<Signature> MakeDelegate(F&& callable)
    {
        return Delegate<Signature>(std::forward<F>(callable));
    }

    /// <summary>绑定成员函数（非 const）。</summary>
    template <typename R, typename C, typename... Args>
    [[nodiscard]] Delegate<R(Args...)> BindMember(C* object, R (C::*method)(Args...))
    {
        return Delegate<R(Args...)>([object, method](Args... arguments) -> R
        {
            return (object->*method)(std::forward<Args>(arguments)...);
        });
    }

    /// <summary>绑定成员函数（const）。</summary>
    template <typename R, typename C, typename... Args>
    [[nodiscard]] Delegate<R(Args...)> BindMember(const C* object, R (C::*method)(Args...) const)
    {
        return Delegate<R(Args...)>([object, method](Args... arguments) -> R
        {
            return (object->*method)(std::forward<Args>(arguments)...);
        });
    }

    // ========================================================================
    //  MoveOnlyDelegate<R(Args...)> —— 对标 C++23 std::move_only_function
    //
    //  Delegate 要求可调用体可拷贝（与 std::function 相同）。捕获 unique_ptr、
    //  Promise、独占句柄之类的回调需要「可移动但不可拷贝」的容器，这就是本类。
    //
    //  * 只移动：拷贝构造/赋值显式删除，编译期暴露误用；
    //  * 与 Delegate 共用 DelegateDetail 的 invoker / 搬迁 / 析构 / 分配原语，
    //    但使用独立的操作表（Copy 槽为 nullptr，不实例化任何拷贝路径）；
    //  * 内联条件与 Delegate 相同：<=24 字节、对齐合适、移动构造不抛。
    // ========================================================================
    /// <summary>只移动的类型擦除可调用体（允许 move-only 捕获）。</summary>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    template <typename R, typename... Args>
    class MoveOnlyDelegate<R(Args...)>
    {
    public:
        /// <summary>别名 <c>Signature</c>：等价于声明中的目标类型。</summary>
        using Signature = R(Args...);
        /// <summary>别名 <c>ResultType</c>：等价于声明中的目标类型。</summary>
        using ResultType = R;
        /// <summary>字段 <c>InlineCapacity</c>：保存所属类型的状态。</summary>
        static constexpr SizeType InlineCapacity = DelegateDetail::InlineCapacity;

    private:
        /// <summary>别名 <c>Operations</c>：等价于声明中的目标类型。</summary>
        using Operations = DelegateDetail::Operations<R, Args...>;

        alignas(std::max_align_t) unsigned char buffer[InlineCapacity];
        const Operations* operations = nullptr;

    public:
        /// <summary>函数 <c>MoveOnlyDelegate</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate() noexcept {}
        /// <summary>用 nullptr 构造空委托（不持有目标）。</summary>
        /// <param name="arg1">仅接受 <c>std::nullptr_t</c> 的占位参数。</param>
        MoveOnlyDelegate(std::nullptr_t) noexcept {}

        /// <summary>函数 <c>MoveOnlyDelegate</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const MoveOnlyDelegate&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate(const MoveOnlyDelegate&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const MoveOnlyDelegate&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate& operator=(const MoveOnlyDelegate&) = delete;

        /// <summary>函数 <c>MoveOnlyDelegate</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate(MoveOnlyDelegate&& other) noexcept
        {
            MoveFrom(other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate& operator=(MoveOnlyDelegate&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                MoveFrom(other);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate& operator=(std::nullptr_t) noexcept
        {
            Clear();
            return *this;
        }

        template <typename F,
                  typename = std::enable_if_t<!std::is_same_v<Decay<F>, MoveOnlyDelegate>>>
        /// <summary>函数 <c>MoveOnlyDelegate</c>：按参数完成对应操作。</summary>
        /// <param name="callable">输入参数 <c>callable</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate(F&& callable)
        {
            Assign(std::forward<F>(callable));
        }

        template <typename F,
                  typename = std::enable_if_t<!std::is_same_v<Decay<F>, MoveOnlyDelegate>>>
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="callable">输入参数 <c>callable</c>。</param>
        /// <returns>操作结果。</returns>
        MoveOnlyDelegate& operator=(F&& callable)
        {
            MoveOnlyDelegate temporary(std::forward<F>(callable));
            Swap(temporary);
            return *this;
        }

        /// <summary>函数 <c>~MoveOnlyDelegate</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~MoveOnlyDelegate()
        {
            Clear();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        R operator()(Args... arguments) const
        {
            if (ASL_UNLIKELY(operations == nullptr))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "MoveOnlyDelegate invoked while empty");
            }
            return operations->Invoker(static_cast<const void*>(buffer),
                                       std::forward<Args>(arguments)...);
        }

        template <typename TResult = R, typename... TArguments>
            /// <summary>函数 <c>requires</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>!std::is_void_v&lt;TResult&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            requires (!std::is_void_v<TResult>)
        [[nodiscard]] bool TryInvoke(TResult& output, TArguments&&... arguments) const
        {
            if (operations == nullptr)
            {
                return false;
            }
            output = operations->Invoker(static_cast<const void*>(buffer),
                                         std::forward<TArguments>(arguments)...);
            return true;
        }

        /// <summary>目标非空时调用（void 返回版本），返回是否真的调用了（不抛异常）。</summary>
        /// <param name="arguments">实参，按委托签名转发。</param>
        /// <returns>调用了返回 true；目标为空返回 false。</returns>
        template <typename... TArguments>
            requires std::is_void_v<R>
        [[nodiscard]] bool TryInvoke(TArguments&&... arguments) const
        {
            if (operations == nullptr)
            {
                return false;
            }
            operations->Invoker(static_cast<const void*>(buffer),
                                std::forward<TArguments>(arguments)...);
            return true;
        }

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return operations == nullptr; }
        /// <summary>函数 <c>bool</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] explicit operator bool() const noexcept { return operations != nullptr; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return operations == nullptr; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="nullptr_t">输入参数 <c>nullptr_t</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(std::nullptr_t) const noexcept { return operations != nullptr; }
        /// <summary>函数 <c>IsInline</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsInline() const noexcept
        {
            return operations != nullptr && operations->Inline;
        }
        /// <summary>函数 <c>TargetSize</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType TargetSize() const noexcept
        {
            return operations == nullptr ? 0 : operations->Size;
        }
        /// <summary>函数 <c>TargetTypeToken</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const void* TargetTypeToken() const noexcept
        {
            return operations == nullptr ? nullptr : operations->Tag;
        }

        template <typename T>
        /// <summary>函数 <c>HasTarget</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool HasTarget() const noexcept
        {
            if constexpr (std::is_invocable_r_v<R, RemoveCvRef<T>&, Args...>)
            {
                return operations ==
                       &DelegateDetail::MoveOnlyOperationsHolder<RemoveCvRef<T>, Signature>::Value;
            }
            else
            {
                return false;
            }
        }

        template <typename T>
        /// <summary>函数 <c>Target</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const RemoveCvRef<T>* Target() const noexcept
        {
            if (!HasTarget<T>())
            {
                return nullptr;
            }
            return static_cast<const RemoveCvRef<T>*>(TargetObject());
        }

        template <typename T>
        /// <summary>函数 <c>Target</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] RemoveCvRef<T>* Target() noexcept
        {
            return const_cast<RemoveCvRef<T>*>(
                static_cast<const MoveOnlyDelegate&>(*this).template Target<T>());
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            if (operations == nullptr)
            {
                return;
            }
            if (operations->Inline)
            {
                if (!operations->Trivial)
                {
                    operations->Destroy(static_cast<void*>(buffer));
                }
            }
            else
            {
                void* memory = nullptr;
                std::memcpy(&memory, buffer, sizeof(void*));
                operations->Destroy(memory);
                DelegateDetail::DeallocateRaw(memory, operations->Alignment);
            }
            operations = nullptr;
        }

        /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Reset() noexcept { Clear(); }

        template <typename F,
                  typename = std::enable_if_t<!std::is_same_v<Decay<F>, MoveOnlyDelegate>>>
        /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
        /// <param name="callable">输入参数 <c>callable</c>。</param>
        /// <returns>操作结果。</returns>
        void Reset(F&& callable)
        {
            MoveOnlyDelegate temporary(std::forward<F>(callable));
            Swap(temporary);
        }

        /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        void Swap(MoveOnlyDelegate& other) noexcept
        {
            if (this == &other)
            {
                return;
            }
            MoveOnlyDelegate temporary(std::move(*this));
            MoveFrom(other);
            other.MoveFrom(temporary);
        }

        /// <summary>函数 <c>swap</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        friend void swap(MoveOnlyDelegate& left, MoveOnlyDelegate& right) noexcept
        {
            left.Swap(right);
        }

    private:
        [[nodiscard]] const void* TargetObject() const noexcept
        {
            if (operations->Inline)
            {
                return static_cast<const void*>(buffer);
            }
            void* memory = nullptr;
            std::memcpy(&memory, buffer, sizeof(void*));
            return memory;
        }

        void StorePointer(void* memory) noexcept
        {
            std::memcpy(buffer, &memory, sizeof(void*));
        }

        template <typename F>
        void Assign(F&& callable)
        {
            using Target = Decay<F>;
            static_assert(std::is_invocable_r_v<R, Target&, Args...>,
                          "MoveOnlyDelegate: callable is not invocable with the declared signature");
            static_assert(std::is_move_constructible_v<Target>,
                          "MoveOnlyDelegate: callable must be move constructible");

            if constexpr (DelegateDetail::FitsInline<Target>)
            {
                ::new (static_cast<void*>(buffer)) Target(std::forward<F>(callable));
                operations = &DelegateDetail::MoveOnlyOperationsHolder<Target, Signature>::Value;
            }
            else
            {
                void* memory = DelegateDetail::AllocateTarget<Target>();
                try
                {
                    ::new (memory) Target(std::forward<F>(callable));
                }
                catch (...)
                {
                    DelegateDetail::DeallocateTarget<Target>(memory);
                    throw;
                }
                StorePointer(memory);
                operations = &DelegateDetail::MoveOnlyOperationsHolder<Target, Signature>::Value;
            }
        }

        void MoveFrom(MoveOnlyDelegate& other) noexcept
        {
            operations = other.operations;
            if (operations == nullptr)
            {
                return;
            }
            if (operations->Inline)
            {
                if (operations->Trivial)
                {
                    std::memcpy(buffer, other.buffer, InlineCapacity);
                }
                else
                {
                    operations->Move(static_cast<void*>(buffer), other.buffer);
                }
            }
            else
            {
                std::memcpy(buffer, other.buffer, sizeof(void*));
            }
            other.operations = nullptr;
        }
    };

    template <typename F>
    /// <summary>函数 <c>MoveOnlyDelegate</c>：按参数完成对应操作。</summary>
    /// <param name="F">输入参数 <c>F</c>。</param>
    /// <returns>操作结果。</returns>
    MoveOnlyDelegate(F) -> MoveOnlyDelegate<typename DelegateDetail::DeducedSignature<F>::Type>;

    template <typename Signature, typename F>
    /// <summary>函数 <c>MakeMoveOnlyDelegate</c>：按参数完成对应操作。</summary>
    /// <param name="callable">输入参数 <c>callable</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] MoveOnlyDelegate<Signature> MakeMoveOnlyDelegate(F&& callable)
    {
        return MoveOnlyDelegate<Signature>(std::forward<F>(callable));
    }

    // ========================================================================
    //  DelegateList<R(Args...)> —— 多播（事件）集合 + 订阅令牌
    //
    //  为什么不用 List<Delegate>：事件订阅必须能安全取消。委托相等在 C++ 里
    //  无法通用判定（lambda 没有可比较的标识），所以这里用「订阅令牌」：
    //  Add 返回 Token，Remove(Token) 精确移除，不依赖可调用体是否可比较。
    //
    //  广播语义
    //  ------------------------------------------------------------------------
    //  * Invoke 开始时对订阅表做一次快照：广播期间新增的处理不会被本次调用
    //    收到，广播期间移除的处理本次仍会被调用。这与 .NET 多播委托一致，
    //    也避免「处理器在回调里退订自己」导致的迭代器失效。
    //  * 按值传递的参数类型在每次广播时会各复制一次（无法把右值转给多个消费者）。
    //  * Token 单调递增、不复用；Remove 对已失效 Token 返回 false。
    // ========================================================================
    template <typename R, typename... Args>
    /// <summary>类型 <c>DelegateList</c>：职责与用法见下列公开成员。</summary>
    class DelegateList<R(Args...)>
    {
    public:
        /// <summary>处理器类型。</summary>
        using Handler = Delegate<R(Args...)>;
        /// <summary>订阅令牌；0 表示无效。</summary>
        using Token = UInt64;

        /// <summary>函数 <c>DelegateList</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        DelegateList() = default;

        /// <summary>订阅一个处理器。</summary>
        /// <param name="handler">处理器（可为空，空处理器会被跳过但仍占用令牌）。</param>
        /// <returns>订阅令牌，用于 Remove。</returns>
        Token Add(Handler handler)
        {
            const Token token = ++lastToken;
            Entry entry;
            entry.Id = token;
            entry.Handler = std::move(handler);
            entries.PushBack(std::move(entry));
            return token;
        }

        /// <summary>按令牌取消订阅。</summary>
        /// <param name="token">订阅令牌。</param>
        /// <returns>移除成功返回 true；令牌不存在返回 false。</returns>
        bool Remove(Token token)
        {
            if (token == 0)
            {
                return false;
            }
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].Id == token)
                {
                    entries.RemoveAt(static_cast<Int32>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>令牌是否存在。</summary>
        [[nodiscard]] bool Contains(Token token) const
        {
            for (const Entry& entry : entries)
            {
                if (entry.Id == token)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>广播调用，返回实际调用的非空处理器数量。</summary>
        /// <param name="arguments">实参。</param>
        SizeType Invoke(Args... arguments) const
        {
            // 快照保证广播期间的结构变更不影响本次遍历。常见事件只有 1~4 个
            // 订阅者，此时用栈上定长数组，避免每次广播一次堆分配 + List 拷贝。
            const SizeType count = entries.Count();
            if (count <= InlineSnapshotCapacity)
            {
                std::array<Handler, InlineSnapshotCapacity> snapshot;
                for (SizeType i = 0; i < count; ++i)
                {
                    snapshot[i] = entries[i].Handler;
                }
                return InvokeRange(snapshot.data(), count, false, arguments...);
            }

            Collections::List<Handler> snapshot;
            snapshot.Reserve(count);
            for (const Entry& entry : entries)
            {
                snapshot.PushBack(entry.Handler);
            }
            return InvokeRange(snapshot.Data(), count, false, arguments...);
        }

        /// <summary>按订阅的**逆序**广播（事务回滚 / 栈式清理）。</summary>
        /// <param name="arguments">实参。</param>
        /// <returns>实际调用的非空处理器数量。</returns>
        SizeType InvokeReverse(Args... arguments) const
        {
            const SizeType count = entries.Count();
            if (count <= InlineSnapshotCapacity)
            {
                std::array<Handler, InlineSnapshotCapacity> snapshot;
                for (SizeType i = 0; i < count; ++i)
                {
                    snapshot[i] = entries[i].Handler;
                }
                return InvokeRange(snapshot.data(), count, true, arguments...);
            }

            Collections::List<Handler> snapshot;
            snapshot.Reserve(count);
            for (const Entry& entry : entries)
            {
                snapshot.PushBack(entry.Handler);
            }
            return InvokeRange(snapshot.Data(), count, true, arguments...);
        }

        /// <summary>带异常隔离的广播：单个处理器抛异常不影响后续处理器。</summary>
        /// <param name="arguments">实参。</param>
        /// <returns>成功完成（未抛异常）的处理器数量。</returns>
        /// <remarks>
        /// 与 Invoke 的区别只在异常策略：Invoke 让异常向上传播并中断广播，
        /// InvokeSafely 逐个吞掉异常继续。无异常构建下等价于 Invoke。
        /// 适合「通知型」事件（日志、监控、UI 刷新），不适合需要事务性结果的场景。
        /// </remarks>
        SizeType InvokeSafely(Args... arguments) const
        {
            const SizeType count = entries.Count();
            if (count <= InlineSnapshotCapacity)
            {
                std::array<Handler, InlineSnapshotCapacity> snapshot;
                for (SizeType i = 0; i < count; ++i)
                {
                    snapshot[i] = entries[i].Handler;
                }
                return InvokeRangeSafely(snapshot.data(), count, arguments...);
            }

            Collections::List<Handler> snapshot;
            snapshot.Reserve(count);
            for (const Entry& entry : entries)
            {
                snapshot.PushBack(entry.Handler);
            }
            return InvokeRangeSafely(snapshot.Data(), count, arguments...);
        }

        /// <summary>按订阅顺序返回当前处理器列表（对标 .NET GetInvocationList）。</summary>
        [[nodiscard]] Collections::List<Handler> GetInvocationList() const
        {
            Collections::List<Handler> result;
            result.Reserve(entries.Count());
            for (const Entry& entry : entries)
            {
                result.PushBack(entry.Handler);
            }
            return result;
        }

        /// <summary>广播调用并按订阅顺序收集返回值。仅非 void 返回可用。</summary>
        /// <param name="arguments">实参。</param>
        /// <returns>各处理器返回值。</returns>
        template <typename TResult = R>
            requires (!std::is_void_v<TResult>)
        [[nodiscard]] Collections::List<TResult> Broadcast(Args... arguments) const
        {
            const SizeType count = entries.Count();
            Collections::List<TResult> results;
            results.Reserve(count);
            if (count <= InlineSnapshotCapacity)
            {
                std::array<Handler, InlineSnapshotCapacity> snapshot;
                for (SizeType i = 0; i < count; ++i)
                {
                    snapshot[i] = entries[i].Handler;
                }
                BroadcastRange(snapshot.data(), count, results, arguments...);
            }
            else
            {
                Collections::List<Handler> snapshot;
                snapshot.Reserve(count);
                for (const Entry& entry : entries)
                {
                    snapshot.PushBack(entry.Handler);
                }
                BroadcastRange(snapshot.Data(), count, results, arguments...);
            }
            return results;
        }

        /// <summary>处理器数量（含空处理器）。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return entries.Count(); }

        /// <summary>是否没有订阅者。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return entries.Count() == 0; }

        /// <summary>清空全部订阅（令牌全部失效）。</summary>
        void Clear() noexcept
        {
            entries.Clear();
            lastToken = 0;
        }

    private:
        /// <summary>栈上快照容量：超过此值才回退到堆上的 List 快照。</summary>
        static constexpr SizeType InlineSnapshotCapacity = 8;

        static SizeType InvokeRange(const Handler* handlers, SizeType count,
                                    bool reverse, Args... arguments)
        {
            SizeType invoked = 0;
            if (reverse)
            {
                for (SizeType i = count; i > 0; --i)
                {
                    const Handler& handler = handlers[i - 1];
                    if (!handler)
                    {
                        continue;
                    }
                    handler(arguments...);
                    ++invoked;
                }
                return invoked;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!handlers[i])
                {
                    continue;
                }
                handlers[i](arguments...);
                ++invoked;
            }
            return invoked;
        }

        static SizeType InvokeRangeSafely(const Handler* handlers, SizeType count,
                                          Args... arguments)
        {
            SizeType invoked = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!handlers[i])
                {
                    continue;
                }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
                try
                {
                    handlers[i](arguments...);
                }
                catch (...)
                {
                    continue;   // 隔离：继续调用后续订阅者
                }
#else
                handlers[i](arguments...);
#endif
                ++invoked;
            }
            return invoked;
        }

        template <typename TResult>
        static void BroadcastRange(const Handler* handlers, SizeType count,
                                   Collections::List<TResult>& results,
                                   Args... arguments)
        {
            for (SizeType i = 0; i < count; ++i)
            {
                if (!handlers[i])
                {
                    continue;
                }
                results.PushBack(handlers[i](arguments...));
            }
        }

        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>字段 <c>Id</c>：保存所属类型的状态。</summary>
            Token Id = 0;
            /// <summary>字段 <c>Handler</c>：保存所属类型的状态。</summary>
            Handler Handler;
        };

        Collections::List<Entry> entries;
        Token lastToken = 0;
    };
}
