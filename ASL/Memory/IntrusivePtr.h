#pragma once

// ============================================================================
//  ASL/Memory/IntrusivePtr.h
//  侵入式引用计数指针：计数存放在对象内，不额外分配控制块
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  ASL/Graphics/Com/ComPtr.h 只服务 COM 的 AddRef/Release 约定，Memory 门类
//  没有通用的侵入式智能指针。与 std::shared_ptr 相比，侵入式指针：
//    * 不为每个对象单独分配控制块（计数在对象里）；
//    * 可以把裸指针临时转成智能指针而不丢失已存在的引用；
//    * 代价是对象必须继承计数基类，且不支持 weak 提升。
//  需要弱引用或不能改对象布局时请继续使用 shared_ptr/weak_ptr。
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 计数用原子操作，引用增减可跨线程；对象析构只发生一次；
//  * 从裸指针构造时调用 AddRef（"借用并持有"），从 IntrusivePtr 移动则不增计数；
//  * count 归零时通过虚析构 delete this，因此对象必须在堆上且基类析构为虚；
//  * 禁止拷贝计数基类本身，避免把计数状态复制到新对象造成双重释放。
// ============================================================================

#include "../Core/Types.h"

#include <atomic>
#include <utility>

namespace ASL::Memory
{
    /// <summary>侵入式引用计数基类；继承它的堆对象可由 <c>IntrusivePtr</c> 管理。</summary>
    /// <remarks>
    /// 初始计数为 1，代表构造者持有的那一份。用 <c>new T</c> 创建后立即交给
    /// <c>IntrusivePtr&lt;T&gt;</c>（它不再重复 AddRef）；若先持有裸指针再构造
    /// 多个智能指针，每个构造都会 AddRef。
    /// </remarks>
    class IntrusiveRefCounted
    {
    private:
        /// <summary>强引用计数；归零时销毁对象。</summary>
        mutable std::atomic<UInt32> count_{1};

    protected:
        /// <summary>构造计数基类。</summary>
        IntrusiveRefCounted() noexcept = default;

        /// <summary>虚析构：允许通过基类指针安全销毁派生对象。</summary>
        virtual ~IntrusiveRefCounted() = default;

    public:
        /// <summary>构造 <c>IntrusiveRefCounted</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const IntrusiveRefCounted&amp;</c>。</param>
        IntrusiveRefCounted(const IntrusiveRefCounted&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const IntrusiveRefCounted&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        IntrusiveRefCounted& operator=(const IntrusiveRefCounted&) = delete;

        /// <summary>增加引用计数。</summary>
        /// <returns>增加后的计数。</returns>
        UInt32 AddRef() noexcept
        {
            return count_.fetch_add(1u, std::memory_order_relaxed) + 1u;
        }

        /// <summary>减少引用计数，归零时删除自身。</summary>
        /// <returns>减少后的计数。</returns>
        UInt32 Release() noexcept
        {
            const UInt32 remaining = count_.fetch_sub(1u, std::memory_order_acq_rel) - 1u;
            if (remaining == 0u)
            {
                delete this;
            }
            return remaining;
        }

        /// <summary>读取当前引用计数。</summary>
        /// <returns>当前计数；对象已销毁时调用是未定义行为。</returns>
        [[nodiscard]] UInt32 UseCount() const noexcept
        {
            return count_.load(std::memory_order_relaxed);
        }

        /// <summary>尝试从已有引用再取一份（仅当计数非零）。</summary>
        /// <returns>成功返回 true 且计数加一。</returns>
        /// <remarks>
        /// 本类没有独立的弱引用控制块：计数非零意味着对象仍活着，此时
        /// 从裸指针提升是安全的；调用方必须保证裸指针本身不是悬垂指针。
        /// </remarks>
        [[nodiscard]] bool TryAddRef() noexcept
        {
            UInt32 current = count_.load(std::memory_order_relaxed);
            while (current != 0u)
            {
                if (count_.compare_exchange_weak(current, current + 1u,
                                                  std::memory_order_relaxed,
                                                  std::memory_order_relaxed))
                {
                    return true;
                }
            }
            return false;
        }
    };

    // ========================================================================
    //  IntrusivePtr
    // ========================================================================
    /// <summary>持有 <c>IntrusiveRefCounted</c> 派生对象的智能指针。</summary>
    /// <typeparam name="T">对象类型，必须继承自 <c>IntrusiveRefCounted</c>。</typeparam>
    template <typename T>
    class IntrusivePtr final
    {
    private:
        /// <summary>被管理对象；nullptr 表示空指针。</summary>
        T* pointer_ = nullptr;

    public:
        /// <summary>构造空指针。</summary>
        IntrusivePtr() noexcept = default;

        /// <summary>从裸指针构造并增加一份引用。</summary>
        /// <param name="pointer">对象指针，可为 nullptr。</param>
        /// <remarks>
        /// 这里会 AddRef：因为对象构造时已自带一份计数，裸指针通常还被调用方
        /// 持有。若要把构造者那份转移给智能指针，请用 <c>Adopt</c>。
        /// </remarks>
        explicit IntrusivePtr(T* pointer) noexcept
            : pointer_(pointer)
        {
            if (pointer_ != nullptr)
            {
                pointer_->AddRef();
            }
        }

        /// <summary>接管裸指针已有的那一份引用，不增加计数。</summary>
        /// <param name="pointer">对象指针。</param>
        /// <returns>接管后的智能指针。</returns>
        [[nodiscard]] static IntrusivePtr Adopt(T* pointer) noexcept
        {
            IntrusivePtr result;
            result.pointer_ = pointer;
            return result;
        }

        /// <summary>拷贝构造，增加引用。</summary>
        IntrusivePtr(const IntrusivePtr& other) noexcept
            : pointer_(other.pointer_)
        {
            if (pointer_ != nullptr)
            {
                pointer_->AddRef();
            }
        }

        /// <summary>移动构造，不增加引用。</summary>
        IntrusivePtr(IntrusivePtr&& other) noexcept
            : pointer_(other.pointer_)
        {
            other.pointer_ = nullptr;
        }

        /// <summary>析构，减少引用。</summary>
        ~IntrusivePtr()
        {
            if (pointer_ != nullptr)
            {
                pointer_->Release();
            }
        }

        /// <summary>拷贝赋值。</summary>
        IntrusivePtr& operator=(const IntrusivePtr& other) noexcept
        {
            if (this != &other)
            {
                if (other.pointer_ != nullptr)
                {
                    other.pointer_->AddRef();   // 先加后减，处理 self-aliasing
                }
                if (pointer_ != nullptr)
                {
                    pointer_->Release();
                }
                pointer_ = other.pointer_;
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        IntrusivePtr& operator=(IntrusivePtr&& other) noexcept
        {
            if (this != &other)
            {
                if (pointer_ != nullptr)
                {
                    pointer_->Release();
                }
                pointer_ = other.pointer_;
                other.pointer_ = nullptr;
            }
            return *this;
        }

        /// <summary>取得裸指针。</summary>
        [[nodiscard]] T* Get() const noexcept
        {
            return pointer_;
        }

        /// <summary>成员访问。</summary>
        [[nodiscard]] T* operator->() const noexcept
        {
            return pointer_;
        }

        /// <summary>解引用。</summary>
        [[nodiscard]] T& operator*() const noexcept
        {
            return *pointer_;
        }

        /// <summary>是否非空。</summary>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return pointer_ != nullptr;
        }

        /// <summary>当前引用计数；空指针返回 0。</summary>
        [[nodiscard]] UInt32 UseCount() const noexcept
        {
            return (pointer_ != nullptr) ? pointer_->UseCount() : 0u;
        }

        /// <summary>释放当前持有的一份引用。</summary>
        void Reset() noexcept
        {
            if (pointer_ != nullptr)
            {
                T* old = pointer_;
                pointer_ = nullptr;     // 先置空，避免 Release 触发析构时重入
                old->Release();
            }
        }

        /// <summary>与另一个指针是否指向同一对象。</summary>
        [[nodiscard]] bool operator==(const IntrusivePtr& other) const noexcept
        {
            return pointer_ == other.pointer_;
        }
    };
}  // namespace ASL::Memory
