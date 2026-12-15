#pragma once

// ============================================================================
//  ASL/Memory/Pointer.h
//  智能指针
//
//    UniquePointer<T>  —— 独占所有权，零开销（大小等同于裸指针）
//    SharedPointer<T>  —— 引用计数共享所有权（原子计数，线程安全）
//    WeakPointer<T>    —— 非拥有观察者，打破循环引用
//
//  与 std 版本的差异：
//    * 命名遵循 PascalCase（MakeUnique / MakeShared / Reset / Get 等）
//    * UniquePointer 支持自定义删除器作为模板参数（同样可享受空基类优化）
// ============================================================================

#include "../Core/Traits.h"
#include "../Core/Types.h"
#include "Memory.h"

#include <atomic>
#include <cstddef>
#include <utility>

namespace ASL::Memory
{
    // ------------------------------------------------------------------------
    // 默认删除器
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>DefaultDeleter</c>：职责与用法见下列公开成员。</summary>
    struct DefaultDeleter
    {
        /// <summary>提供 <c>DefaultDeleter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DefaultDeleter() noexcept = default;

        /// <summary>允许从 DefaultDeleter&lt;U&gt; 转换（UniquePointer&lt;Derived&gt; → UniquePointer&lt;Base&gt;）</summary>
        template <typename U>
        DefaultDeleter(const DefaultDeleter<U>&) noexcept
        {}

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void operator()(T* ptr) const noexcept
        {
            static_assert(sizeof(T) > 0, "Cannot delete an incomplete type.");
            delete ptr;
        }
    };

    template <typename T>
    /// <summary>类型 <c>DefaultDeleter</c>：职责与用法见下列公开成员。</summary>
    struct DefaultDeleter<T[]>
    {
        /// <summary>提供 <c>DefaultDeleter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DefaultDeleter() noexcept = default;

        template <typename U>
        /// <summary>构造 <c>DefaultDeleter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DefaultDeleter&lt;U[]&gt;&amp;</c>。</param>
        DefaultDeleter(const DefaultDeleter<U[]>&) noexcept
        {}

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void operator()(T* ptr) const noexcept
        {
            delete[] ptr;
        }
    };

    // ========================================================================
    //  UniquePointer
    // ========================================================================
    template <typename T, typename Deleter = DefaultDeleter<T>>
    /// <summary>类型 <c>UniquePointer</c>：职责与用法见下列公开成员。</summary>
    class UniquePointer
    {
    private:
        // 空成员优化：无状态删除器不占空间
        /// <summary>保存 <c>deleter</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS Deleter deleter;
        /// <summary>保存 <c>pointer</c> 的状态；类型与取值范围见声明。</summary>
        T* pointer;

    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;
        /// <summary>别名 <c>DeleterType</c>：等价于声明中的目标类型。</summary>
        using DeleterType = Deleter;

        /// <summary>提供 <c>UniquePointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UniquePointer() noexcept
            : deleter()
            , pointer(nullptr)
        {}

        /// <summary>提供 <c>UniquePointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UniquePointer(T* ptr) noexcept
            : deleter()
            , pointer(ptr)
        {}

        /// <summary>提供 <c>UniquePointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="customDeleter">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UniquePointer(T* ptr, const Deleter& customDeleter) noexcept
            : deleter(customDeleter)
            , pointer(ptr)
        {}

        /// <summary>提供 <c>UniquePointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UniquePointer(UniquePointer&& other) noexcept
            : deleter(std::move(other.deleter))
            , pointer(other.pointer)
        {
            other.pointer = nullptr;
        }

        template <typename U, typename OtherDeleter>
        /// <summary>提供 <c>UniquePointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UniquePointer(UniquePointer<U, OtherDeleter>&& other) noexcept
            : deleter(std::move(other.GetDeleter()))
            , pointer(other.Release())
        {}

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        UniquePointer& operator=(UniquePointer&& other) noexcept
        {
            if (this != &other)
            {
                Reset(other.Release());
                deleter = std::move(other.deleter);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="NullPtr">输入参数 <c>NullPtr</c>。</param>
        /// <returns>操作结果。</returns>
        UniquePointer& operator=(NullPtr) noexcept
        {
            Reset();
            return *this;
        }

        /// <summary>构造 <c>UniquePointer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const UniquePointer&amp;</c>。</param>
        UniquePointer(const UniquePointer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        UniquePointer& operator=(const UniquePointer&) = delete;

        /// <summary>提供 <c>~UniquePointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~UniquePointer() noexcept
        {
            Reset();
        }

        /// <summary>交出所有权（不析构）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Release() noexcept
        {
            T* temp = pointer;
            pointer = nullptr;
            return temp;
        }

        /// <summary>析构当前对象并接管 ptr</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(T* ptr = nullptr) noexcept
        {
            T* old = pointer;
            pointer = ptr;
            if (old != nullptr)
            {
                deleter(old);
            }
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(UniquePointer& other) noexcept
        {
            T* tempPointer = pointer;
            pointer = other.pointer;
            other.pointer = tempPointer;

            using std::swap;
            swap(deleter, other.deleter);
        }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T* Get() const noexcept
        {
            return pointer;
        }

        /// <summary>获取 <c>GetDeleter</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Deleter& GetDeleter() noexcept
        {
            return deleter;
        }

        /// <summary>获取 <c>GetDeleter</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Deleter& GetDeleter() const noexcept
        {
            return deleter;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return pointer != nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="NullPtr">输入参数 <c>NullPtr</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(NullPtr) const noexcept
        {
            return pointer == nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="NullPtr">输入参数 <c>NullPtr</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(NullPtr) const noexcept
        {
            return pointer != nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        T& operator*() const noexcept
        {
            return *pointer;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        T* operator->() const noexcept
        {
            return pointer;
        }
    };

    template <typename T, typename... Args>
    /// <summary>工厂函数：构造并接管一个对象</summary>
    /// <param name="args">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UniquePointer<T> MakeUnique(Args&&... args)
    {
        return UniquePointer<T>(new T(std::forward<Args>(args)...));
    }

    // ========================================================================
    //  SharedPointer / WeakPointer
    // ========================================================================

    /// <summary>
    /// 引用计数控制块基类
    /// Dispose() 负责销毁被管理对象；虚析构保证 MakeShared 的
    /// “控制块 + 对象” 连续布局也能被正确回收。
    /// </summary>
    struct SharedControlBlock
    {
        std::atomic<SizeType> sharedCount;   // 强引用计数
        std::atomic<SizeType> weakCount;     // 弱引用计数（自身持 1 个弱引用）

        /// <summary>提供 <c>SharedControlBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedControlBlock() noexcept
            : sharedCount(1)
            , weakCount(1)
        {}

        /// <summary>提供 <c>~SharedControlBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~SharedControlBlock() = default;

        /// <summary>强引用归零时销毁被管理对象</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Dispose() noexcept = 0;
    };

    /// <summary>托管裸指针的控制块</summary>
    template <typename T>
    struct PointerControlBlock final : SharedControlBlock
    {
        /// <summary>保存 <c>pointer</c> 的状态；类型与取值范围见声明。</summary>
        T* pointer;

        /// <summary>提供 <c>PointerControlBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PointerControlBlock(T* ptr) noexcept
            : SharedControlBlock()
            , pointer(ptr)
        {}

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept override
        {
            delete pointer;
            pointer = nullptr;
        }
    };

    /// <summary>托管数组的控制块（MakeSharedArray 使用，析构用 delete[]）</summary>
    template <typename T>
    struct ArrayControlBlock final : SharedControlBlock
    {
        /// <summary>保存 <c>pointer</c> 的状态；类型与取值范围见声明。</summary>
        T* pointer;

        /// <summary>提供 <c>ArrayControlBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArrayControlBlock(T* ptr) noexcept
            : SharedControlBlock()
            , pointer(ptr)
        {}

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept override
        {
            delete[] pointer;
            pointer = nullptr;
        }
    };

    /// <summary>原地构造对象的控制块（MakeShared 使用，仅一次内存分配）</summary>
    template <typename T>
    struct InPlaceControlBlock final : SharedControlBlock
    {
        /// <summary>提供 <c>alignas</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="T">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        alignas(T) unsigned char storage[sizeof(T)];

        /// <summary>提供 <c>InPlaceControlBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        InPlaceControlBlock() noexcept
            : SharedControlBlock()
        {}

        template <typename... Args>
        /// <summary>提供 <c>Construct</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T* Construct(Args&&... args)
        {
            return ::new (static_cast<void*>(storage)) T(std::forward<Args>(args)...);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept override
        {
            reinterpret_cast<T*>(storage)->~T();
        }
    };

    template <typename T>
    class WeakPointer;

    template <typename T>
    class SharedPointer;

    template <typename T, typename... Args>
    /// <summary>原地构造的共享指针工厂（前向声明，供 friend 使用）</summary>
    /// <param name="args">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    SharedPointer<T> MakeShared(Args&&... args);

    template <typename T>
    /// <summary>数组型共享指针工厂（前向声明，供 friend 使用）</summary>
    /// <param name="count">元素个数。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    SharedPointer<T> MakeSharedArray(SizeType count);

    template <typename T>
    /// <summary>类型 <c>SharedPointer</c>：职责与用法见下列公开成员。</summary>
    class SharedPointer
    {
    private:
        template <typename U>
        friend class SharedPointer;

        template <typename U>
        friend class WeakPointer;

        template <typename U, typename... Args>
        friend SharedPointer<U> MakeShared(Args&&... args);

        template <typename U>
        friend SharedPointer<U> MakeSharedArray(SizeType count);

        /// <summary>保存 <c>pointer</c> 的状态；类型与取值范围见声明。</summary>
        T* pointer;
        /// <summary>保存 <c>control</c> 的状态；类型与取值范围见声明。</summary>
        SharedControlBlock* control;

        /// <summary>提供 <c>Increment</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Increment() noexcept
        {
            if (control != nullptr)
            {
                control->sharedCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        /// <summary>提供 <c>Decrement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Decrement() noexcept
        {
            if (control == nullptr)
            {
                return;
            }
            if (control->sharedCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                control->Dispose();
                pointer = nullptr;
                // 释放控制块自持的那个弱引用
                if (control->weakCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
                {
                    delete control;
                }
            }
            control = nullptr;
            pointer = nullptr;
        }

    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;

        /// <summary>提供 <c>SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedPointer() noexcept
            : pointer(nullptr)
            , control(nullptr)
        {}

        /// <summary>提供 <c>SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SharedPointer(T* ptr)
            : pointer(ptr)
            , control(ptr != nullptr ? static_cast<SharedControlBlock*>(new PointerControlBlock<T>(ptr)) : nullptr)
        {}

        /// <summary>别名构造：共享同一控制块，但指向被管理对象的某个子对象</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <param name="aliasPointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedPointer(const SharedPointer& other, T* aliasPointer) noexcept
            : pointer(aliasPointer)
            , control(other.control)
        {
            Increment();
        }

        /// <summary>提供 <c>SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedPointer(const SharedPointer& other) noexcept
            : pointer(other.pointer)
            , control(other.control)
        {
            Increment();
        }

        template <typename U>
        /// <summary>提供 <c>SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedPointer(const SharedPointer<U>& other) noexcept
            : pointer(other.pointer)
            , control(other.control)
        {
            Increment();
        }

        /// <summary>提供 <c>SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedPointer(SharedPointer&& other) noexcept
            : pointer(other.pointer)
            , control(other.control)
        {
            other.pointer = nullptr;
            other.control = nullptr;
        }

        template <typename U>
        /// <summary>提供 <c>SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SharedPointer(SharedPointer<U>&& other) noexcept
            : pointer(other.pointer)
            , control(other.control)
        {
            other.pointer = nullptr;
            other.control = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        SharedPointer& operator=(const SharedPointer& other) noexcept
        {
            if (this != &other)
            {
                // 先增后减，保证自赋值安全
                SharedControlBlock* newControl = other.control;
                T* newPointer = other.pointer;
                if (newControl != nullptr)
                {
                    newControl->sharedCount.fetch_add(1, std::memory_order_relaxed);
                }
                Decrement();
                control = newControl;
                pointer = newPointer;
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        SharedPointer& operator=(SharedPointer&& other) noexcept
        {
            if (this != &other)
            {
                Decrement();
                pointer = other.pointer;
                control = other.control;
                other.pointer = nullptr;
                other.control = nullptr;
            }
            return *this;
        }

        /// <summary>提供 <c>~SharedPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~SharedPointer() noexcept
        {
            Decrement();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            Decrement();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(T* ptr)
        {
            SharedPointer(ptr).Swap(*this);
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(SharedPointer& other) noexcept
        {
            T* tempPointer = pointer;
            pointer = other.pointer;
            other.pointer = tempPointer;

            SharedControlBlock* tempControl = control;
            control = other.control;
            other.control = tempControl;
        }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T* Get() const noexcept
        {
            return pointer;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        T& operator*() const noexcept
        {
            return *pointer;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        T* operator->() const noexcept
        {
            return pointer;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return pointer != nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="NullPtr">输入参数 <c>NullPtr</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(NullPtr) const noexcept
        {
            return pointer == nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="NullPtr">输入参数 <c>NullPtr</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(NullPtr) const noexcept
        {
            return pointer != nullptr;
        }

        /// <summary>当前强引用计数（0 表示空）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ReferenceCount() const noexcept
        {
            return control == nullptr ? 0 : control->sharedCount.load(std::memory_order_relaxed);
        }

        /// <summary>是否唯一持有</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsUnique() const noexcept
        {
            return ReferenceCount() == 1;
        }
    };

    template <typename T, typename... Args>
    /// <summary>
    /// 工厂函数：单次内存分配同时容纳控制块与对象
    /// （相比 SharedPointer(new T) 少一次堆分配，且控制块与对象相邻，cache 局部性更好）
    /// </summary>
    /// <param name="args">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline SharedPointer<T> MakeShared(Args&&... args)
    {
        InPlaceControlBlock<T>* block = new InPlaceControlBlock<T>();
        T* object = block->Construct(std::forward<Args>(args)...);

        SharedPointer<T> result;
        result.pointer = object;
        result.control = block;
        return result;
    }

    template <typename T>
    /// <summary>工厂函数：创建并托管一个数组（析构时用 delete[]）</summary>
    /// <param name="count">元素个数。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline SharedPointer<T> MakeSharedArray(SizeType count)
    {
        if (count == 0)
        {
            return SharedPointer<T>();
        }

        T* raw = new T[count];
        SharedPointer<T> result;
        result.pointer = raw;
        result.control = static_cast<SharedControlBlock*>(new ArrayControlBlock<T>(raw));
        return result;
    }

    // ========================================================================
    //  WeakPointer
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>WeakPointer</c>：职责与用法见下列公开成员。</summary>
    class WeakPointer
    {
    private:
        /// <summary>保存 <c>pointer</c> 的状态；类型与取值范围见声明。</summary>
        T* pointer;
        /// <summary>保存 <c>control</c> 的状态；类型与取值范围见声明。</summary>
        SharedControlBlock* control;

        /// <summary>提供 <c>IncrementWeak</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void IncrementWeak() noexcept
        {
            if (control != nullptr)
            {
                control->weakCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        /// <summary>提供 <c>DecrementWeak</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DecrementWeak() noexcept
        {
            if (control != nullptr && control->weakCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete control;
            }
            control = nullptr;
            pointer = nullptr;
        }

    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;

        /// <summary>提供 <c>WeakPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WeakPointer() noexcept
            : pointer(nullptr)
            , control(nullptr)
        {}

        /// <summary>提供 <c>WeakPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="shared">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WeakPointer(const SharedPointer<T>& shared) noexcept
            : pointer(shared.pointer)
            , control(shared.control)
        {
            IncrementWeak();
        }

        /// <summary>提供 <c>WeakPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WeakPointer(const WeakPointer& other) noexcept
            : pointer(other.pointer)
            , control(other.control)
        {
            IncrementWeak();
        }

        /// <summary>提供 <c>WeakPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WeakPointer(WeakPointer&& other) noexcept
            : pointer(other.pointer)
            , control(other.control)
        {
            other.pointer = nullptr;
            other.control = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        WeakPointer& operator=(const WeakPointer& other) noexcept
        {
            if (this != &other)
            {
                SharedControlBlock* newControl = other.control;
                if (newControl != nullptr)
                {
                    newControl->weakCount.fetch_add(1, std::memory_order_relaxed);
                }
                DecrementWeak();
                control = newControl;
                pointer = other.pointer;
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="shared">输入参数 <c>shared</c>。</param>
        /// <returns>操作结果。</returns>
        WeakPointer& operator=(const SharedPointer<T>& shared) noexcept
        {
            WeakPointer(shared).Swap(*this);
            return *this;
        }

        /// <summary>提供 <c>~WeakPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~WeakPointer() noexcept
        {
            DecrementWeak();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            DecrementWeak();
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(WeakPointer& other) noexcept
        {
            T* tempPointer = pointer;
            pointer = other.pointer;
            other.pointer = tempPointer;

            SharedControlBlock* tempControl = control;
            control = other.control;
            other.control = tempControl;
        }

        /// <summary>尝试提升为 SharedPointer；对象已销毁时返回空</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SharedPointer<T> Lock() const noexcept
        {
            SharedPointer<T> result;
            if (control != nullptr)
            {
                SizeType count = control->sharedCount.load(std::memory_order_relaxed);
                while (count != 0)
                {
                    // CAS 保证不会“复活”正在析构的对象
                    if (control->sharedCount.compare_exchange_weak(
                            count, count + 1, std::memory_order_acq_rel, std::memory_order_relaxed))
                    {
                        result.pointer = pointer;
                        result.control = control;
                        return result;
                    }
                }
            }
            return result;
        }

        /// <summary>被观察对象是否已经过期</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsExpired() const noexcept
        {
            return control == nullptr || control->sharedCount.load(std::memory_order_relaxed) == 0;
        }

        /// <summary>提供 <c>ReferenceCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ReferenceCount() const noexcept
        {
            return control == nullptr ? 0 : control->sharedCount.load(std::memory_order_relaxed);
        }
    };

}  // namespace ASL::Memory
