#pragma once

// ============================================================================
//  Extension/StateMachine.h
//  有限状态机（转移表 + 守卫 + 动作）
//
//  语义
//  --------------------------------------------------------------------------
//    * 状态与事件可以是任意可拷贝、可用 == 比较的类型（枚举、整数、String…）；
//    * Fire(event) 按注册顺序找第一条 from == 当前状态、event 匹配、守卫通过
//      的转移；找到后**先更新状态再执行动作**，动作里读 State() 已是新状态；
//    * 没有匹配转移时返回 false，状态与动作都不改变；
//    * 同一对 (from,event) 可以注册多条转移，用守卫区分优先级（先注册先匹配）。
//
//  约定
//  --------------------------------------------------------------------------
//    * 单线程、同步执行；动作抛异常会向上传播，状态停留在已更新的新状态；
//    * 不分配堆内存（除 Delegate 自身的类型擦除）；
//    * 不自动做「未定义转移」兜底，调用方用 CanFire 判断。
// ============================================================================

#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Utility
{
    /// <summary>有限状态机。</summary>
    /// <typeparam name="TState">状态类型。</typeparam>
    /// <typeparam name="TEvent">事件类型。</typeparam>
    template <typename TState, typename TEvent>
    class StateMachine final
    {
    public:
        /// <summary>守卫：返回 true 才允许转移。</summary>
        using Guard = Delegate<bool()>;
        /// <summary>转移动作。</summary>
        using Action = Delegate<void()>;

    private:
        /// <summary>一条转移。</summary>
        struct Transition
        {
            /// <summary>起始状态。</summary>
            TState From;
            /// <summary>触发事件。</summary>
            TEvent Event;
            /// <summary>目标状态。</summary>
            TState To;
            /// <summary>守卫（可为空）。</summary>
            Guard Can;
            /// <summary>动作（可为空）。</summary>
            Action Do;
        };

        /// <summary>当前状态。</summary>
        TState state_;
        /// <summary>转移表（按注册顺序）。</summary>
        std::vector<Transition> transitions_;

        /// <summary>找到可执行的转移下标。</summary>
        /// <param name="event">事件。</param>
        /// <returns>下标；没有返回 transitions_.size()。</returns>
        [[nodiscard]] SizeType Find(const TEvent& event) const
        {
            for (SizeType i = 0; i < transitions_.size(); ++i)
            {
                const Transition& transition = transitions_[i];
                if (!(transition.From == state_) || !(transition.Event == event))
                {
                    continue;
                }
                if (transition.Can && !transition.Can()) { continue; }
                return i;
            }
            return transitions_.size();
        }

    public:
        /// <summary>以初始状态构造。</summary>
        /// <param name="initial">初始状态。</param>
        explicit StateMachine(const TState& initial) : state_(initial)
        {}

        /// <summary>添加转移。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">触发事件。</param>
        /// <param name="to">目标状态。</param>
        /// <param name="guard">守卫（可空）。</param>
        /// <param name="action">动作（可空）。</param>
        void AddTransition(const TState& from, const TEvent& event, const TState& to,
                           Guard guard = Guard(), Action action = Action())
        {
            Transition transition;
            transition.From = from;
            transition.Event = event;
            transition.To = to;
            transition.Can = std::move(guard);
            transition.Do = std::move(action);
            transitions_.push_back(std::move(transition));
        }

        /// <summary>当前状态。</summary>
        /// <returns>状态引用。</returns>
        [[nodiscard]] const TState& State() const noexcept { return state_; }

        /// <summary>转移表大小。</summary>
        /// <returns>转移数。</returns>
        [[nodiscard]] SizeType TransitionCount() const noexcept
        {
            return transitions_.size();
        }

        /// <summary>当前事件是否会引发转移（不执行动作）。</summary>
        /// <param name="event">事件。</param>
        /// <returns>可转移时 true。</returns>
        [[nodiscard]] bool CanFire(const TEvent& event) const
        {
            return Find(event) != transitions_.size();
        }

        /// <summary>触发事件。</summary>
        /// <param name="event">事件。</param>
        /// <returns>发生转移时 true。</returns>
        bool Fire(const TEvent& event)
        {
            const SizeType index = Find(event);
            if (index == transitions_.size()) { return false; }
            state_ = transitions_[index].To;
            if (transitions_[index].Do) { transitions_[index].Do(); }
            return true;
        }

        /// <summary>强制重置状态（不执行动作）。</summary>
        /// <param name="state">新状态。</param>
        void Reset(const TState& state) { state_ = state; }

        /// <summary>清空转移表（保留当前状态）。</summary>
        void ClearTransitions() noexcept { transitions_.clear(); }
    };
}
