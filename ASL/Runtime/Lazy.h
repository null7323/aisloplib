#pragma once

// ============================================================================
//  ASL/Runtime/Lazy.h
//  Lazy<T> —— 对应 System.Lazy<T>
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 三种线程安全模式与 .NET 一致：
//       None                    —— 不做同步，最快，只能单线程用；
//       PublicationOnly         —— 允许多次并发求值，但只发布第一个结果；
//       ExecutionAndPublication —— 默认值，同一时刻只有一个线程求值。
//  2. 求值过程中抛出的异常会被缓存（与 .NET 的 Lazy 一致），后续访问直接重抛，
//     因此不会出现"每次访问都重试一次昂贵构造"的意外行为。
//  3. 没有工厂函数时用 T 的默认构造函数（对应 Lazy() 重载）。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "Exceptions.h"

#include <functional>
#include <mutex>
#include <utility>

namespace ASL
{
    /// <summary>与 System.Threading.LazyThreadSafetyMode 对应</summary>
    enum class LazyThreadSafetyMode : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>PublicationOnly</c>。</summary>
        PublicationOnly = 1,
        /// <summary>枚举值 <c>ExecutionAndPublication</c>。</summary>
        ExecutionAndPublication = 2,
    };

    template <typename T>
    /// <summary>类型 <c>Lazy</c>：职责与用法见下列公开成员。</summary>
    class Lazy
    {
    private:
        Delegate<T()> factory;
        /// <summary>保存 <c>mode</c> 的状态；类型与取值范围见声明。</summary>
        LazyThreadSafetyMode mode;
        /// <summary>保存 <c>gate</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex gate;
        /// <summary>保存 <c>created</c> 的状态；类型与取值范围见声明。</summary>
        mutable bool created;
        /// <summary>保存 <c>faulted</c> 的状态；类型与取值范围见声明。</summary>
        mutable bool faulted;
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        mutable T* value;
        /// <summary>保存 <c>failure</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::exception_ptr failure;

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Create() const
        {
            T* produced = nullptr;
            try
            {
                produced = new T(factory());
            }
            catch (...)
            {
                // 缓存异常：后续访问重抛同一异常，不再重试构造。
                // 工具链备注：裸 throw; 在「clang ASAN + MSVC
                // __CxxFrameHandler3」组合下会让异常展开读非法地址
                // （普通构建、MSVC 构建、四配置测试都正常，属于 sanitizer
                // 与 MSVC EH 的不兼容）。不要为迁就它改成
                // std::rethrow_exception —— 那条路径在同一组合下会栈溢出。
                faulted = true;
                failure = std::current_exception();
                throw;
            }
            value = produced;
            created = true;
            return produced;
        }

        /// <summary>提供 <c>EnsureValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureValue() const
        {
            if (created)
            {
                return;
            }
            if (faulted)
            {
                std::rethrow_exception(failure);
            }

            switch (mode)
            {
                case LazyThreadSafetyMode::None:
                    (void)Create();
                    return;

                case LazyThreadSafetyMode::PublicationOnly:
                {
                    // 允许并发构造，先完成者发布；这里用比较交换语义近似
                    T* produced = Create();
                    if (value == nullptr)
                    {
                        value = produced;
                        created = true;
                    }
                    return;
                }

                case LazyThreadSafetyMode::ExecutionAndPublication:
                default:
                {
                    std::lock_guard<std::mutex> lock(gate);
                    if (created)
                    {
                        return;
                    }
                    if (faulted)
                    {
                        std::rethrow_exception(failure);
                    }
                    (void)Create();
                    return;
                }
            }
        }

    public:
        /// <summary>用 T 的默认构造函数（对应 Lazy()）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Lazy()
            : factory([]() { return T(); })
            , mode(LazyThreadSafetyMode::ExecutionAndPublication)
            , created(false)
            , faulted(false)
            , value(nullptr)
            , failure(nullptr)
        {}

        /// <summary>提供 <c>Lazy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="safetyMode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Lazy(LazyThreadSafetyMode safetyMode)
            : factory([]() { return T(); })
            , mode(safetyMode)
            , created(false)
            , faulted(false)
            , value(nullptr)
            , failure(nullptr)
        {}

        /// <summary>构造 <c>Lazy</c>：按参数初始化实例。</summary>
        /// <param name="valueFactory">输入参数 <c>valueFactory</c>。</param>
        /// <param name="safetyMode">输入参数 <c>safetyMode</c>。</param>
        explicit Lazy(Delegate<T()> valueFactory,
                      LazyThreadSafetyMode safetyMode = LazyThreadSafetyMode::ExecutionAndPublication)
            : factory(std::move(valueFactory))
            , mode(safetyMode)
            , created(false)
            , faulted(false)
            , value(nullptr)
            , failure(nullptr)
        {
            if (!factory)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("valueFactory");
            }
        }

        /// <summary>提供 <c>~Lazy</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Lazy()
        {
            delete value;
        }

        /// <summary>构造 <c>Lazy</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Lazy&amp;</c>。</param>
        Lazy(const Lazy&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Lazy& operator=(const Lazy&) = delete;

        /// <summary>提供 <c>Lazy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Lazy(Lazy&& other) noexcept
            : factory(std::move(other.factory))
            , mode(other.mode)
            , created(other.created)
            , faulted(other.faulted)
            , value(other.value)
            , failure(other.failure)
        {
            other.created = false;
            other.faulted = false;
            other.value = nullptr;
            other.failure = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Lazy& operator=(Lazy&& other) noexcept
        {
            if (this != &other)
            {
                delete value;
                factory = std::move(other.factory);
                mode = other.mode;
                created = other.created;
                faulted = other.faulted;
                value = other.value;
                failure = other.failure;
                other.created = false;
                other.faulted = false;
                other.value = nullptr;
                other.failure = nullptr;
            }
            return *this;
        }

        /// <summary>对应 Lazy&lt;T&gt;.Value：首次访问时求值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Value() const
        {
            EnsureValue();
            return *value;
        }

        /// <summary>对应 Lazy&lt;T&gt;.IsValueCreated</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsValueCreated() const noexcept
        {
            return created;
        }

        /// <summary>对应 Lazy&lt;T&gt;.ValueFactory（只读观察，返回空 function 表示用的是默认构造）</summary>
        [[nodiscard]] const Delegate<T()>& ValueFactory() const noexcept
        {
            return factory;
        }

        /// <summary>提供 <c>Mode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] LazyThreadSafetyMode Mode() const noexcept
        {
            return mode;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T& operator*() const { return Value(); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T* operator->() const { return &Value(); }
        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const { return IsValueCreated(); }
    };
}  // namespace ASL
