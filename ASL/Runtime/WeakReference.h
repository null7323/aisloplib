#pragma once

// ============================================================================
//  ASL/Runtime/WeakReference.h
//  WeakReference / WeakReference<T> —— 对应 System.WeakReference
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. .NET 的弱引用依赖 GC；C++ 里等价的机制是"共享控制块 + 弱计数"，
//     也就是本库的 Memory::SharedPointer / Memory::WeakPointer。
//     因此 WeakReference<T> 只能观察由 SharedPointer 托管的对象，
//     这既是限制，也是正确性的来源（对栈对象/裸指针做弱引用没有意义）。
//  2. 语义与 .NET 一致：
//       SetTarget(p) / TryGetTarget(out T) / IsAlive。
//     其中 TryGetTarget 会"提升"为强引用（对应 GC 的短根），
//     拿到之后就保证对象在作用域内不会被释放。
//  3. C++ 不允许同名模板与非模板共存，因此没有 .NET 那个非泛型
//     WeakReference；需要"不关心类型"的弱引用时用 WeakReference<void>。
// ============================================================================

#include "../Core/Types.h"
#include "../Memory/Pointer.h"

namespace ASL
{
    template <typename T>
    /// <summary>类型 <c>WeakReference</c>：职责与用法见下列公开成员。</summary>
    class WeakReference
    {
    private:
        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        Memory::WeakPointer<T> handle;

    public:
        /// <summary>提供 <c>WeakReference</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WeakReference() noexcept = default;

        /// <summary>提供 <c>WeakReference</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit WeakReference(const Memory::SharedPointer<T>& target) noexcept
            : handle(target)
        {}

        /// <summary>构造 <c>WeakReference</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const WeakReference&amp;</c>。</param>
        WeakReference(const WeakReference&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        WeakReference& operator=(const WeakReference&) noexcept = default;
        /// <summary>构造 <c>WeakReference</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>WeakReference&amp;&amp;</c>。</param>
        WeakReference(WeakReference&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        WeakReference& operator=(WeakReference&&) noexcept = default;

        /// <summary>对应 WeakReference&lt;T&gt;.SetTarget</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTarget(const Memory::SharedPointer<T>& target) noexcept
        {
            handle = target;
        }

        /// <summary>对应 WeakReference&lt;T&gt;.TryGetTarget(out T target)</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetTarget(Memory::SharedPointer<T>& target) const noexcept
        {
            target = handle.Lock();
            return target.Get() != nullptr;
        }

        /// <summary>对应 .NET 7 的 TryGetTarget(out T target, bool trackResurrection) 简化版</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Memory::SharedPointer<T> Target() const noexcept
        {
            return handle.Lock();
        }

        /// <summary>目标是否仍然存活</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsAlive() const noexcept
        {
            return !handle.IsExpired();
        }

        /// <summary>
        /// 与 .NET 的 TrackResurrection 对应：本实现不支持复活，
        /// 因此该属性恒为 false，保留只为接口对齐。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr bool TrackResurrection() noexcept
        {
            return false;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return IsAlive();
        }
    };

    // 说明：C++ 无法让 `WeakReference` 与 `WeakReference<T>` 同名共存
    // （模板与非模板不能重载同名），因此这里只提供泛型版本；
    // 需要"不关心类型"的弱引用时用 WeakReference<void>。
}  // namespace ASL
