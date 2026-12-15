#pragma once

// ============================================================================
//  Extension/ScopeGuard.h
//  作用域退出时的 RAII 回调（对应 Boost.ScopeExit / std::experimental::scope_exit）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 析构时执行回调，无论正常返回还是异常展开都会触发；
//  2. Dismiss() 可以撤销（例如事务提交成功后不再回滚）；
//  3. 可移动、不可拷贝；移动后源对象不再执行，保证回调恰好运行一次；
//  4. 工厂函数带 [[nodiscard]]：忘记接住返回值会让回调立刻在语句末尾执行，
//     这是这类工具最常见的误用，编译器会直接提醒。
//
//  回调约定：不得抛异常（析构函数隐式 noexcept，抛出会 terminate）。
//  与 Threading::Parallel 里的 Finally 不是一回事——那个是并行任务的
//  收尾钩子，这个是通用的词法作用域守卫。
//
//  用法
//  --------------------------------------------------------------------------
//      auto guard = ASL::Utility::MakeScopeGuard([&]() { ::CloseHandle(h); });
//      if (Commit()) { guard.Dismiss(); }
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <type_traits>
#include <utility>

namespace ASL::Utility
{
    /// <summary>作用域退出守卫；析构时执行且仅执行一次回调。</summary>
    /// <typeparam name="TAction">无参可调用对象类型。</typeparam>
    template <typename TAction>
    class ScopeGuard final
    {
    private:
        /// <summary>保存 <c>action_</c> 的状态；类型与取值范围见声明。</summary>
        TAction action_;
        /// <summary>保存 <c>active_</c> 的状态；类型与取值范围见声明。</summary>
        bool active_;

    public:
        /// <summary>用回调构造守卫。</summary>
        /// <param name="action">退出作用域时要执行的动作。</param>
        explicit ScopeGuard(TAction action)
            : action_(std::move(action))
            , active_(true)
        {}

        /// <summary>析构时执行回调（若未被撤销）。</summary>
        ~ScopeGuard()
        {
            if (active_)
            {
                action_();
            }
        }

        /// <summary>禁止拷贝构造：回调的所有权不可复制。</summary>
        ScopeGuard(const ScopeGuard&) = delete;
        /// <summary>禁止拷贝赋值：回调的所有权不可复制。</summary>
        ScopeGuard& operator=(const ScopeGuard&) = delete;

        /// <summary>移动构造；源对象被撤销，回调的所有权转移给新对象。</summary>
        /// <param name="other">被移动的守卫。</param>
        ScopeGuard(ScopeGuard&& other) noexcept(std::is_nothrow_move_constructible_v<TAction>)
            : action_(std::move(other.action_))
            , active_(other.active_)
        {
            other.active_ = false;
        }

        /// <summary>撤销回调；之后析构不再执行任何动作。</summary>
        void Dismiss() noexcept
        {
            active_ = false;
        }

        /// <summary>查询守卫是否仍会在析构时执行。</summary>
        /// <returns>仍激活时返回 true。</returns>
        [[nodiscard]] bool IsActive() const noexcept
        {
            return active_;
        }
    };

    template <typename TAction>
    /// <summary>创建作用域退出守卫。</summary>
    /// <param name="action">退出作用域时要执行的动作。</param>
    /// <returns>作用域守卫；必须用变量接住，否则回调会在语句结束时立刻执行。</returns>
    [[nodiscard]] ScopeGuard<std::decay_t<TAction>> MakeScopeGuard(TAction&& action)
    {
        return ScopeGuard<std::decay_t<TAction>>(std::forward<TAction>(action));
    }
}  // namespace ASL::Utility
