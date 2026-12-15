#pragma once

// ============================================================================
//  ASL/Transactions/Saga.h
//  补偿事务（Saga）——用一串"正向动作 + 补偿动作"替代分布式锁
//
//  为什么不用环境事务
//  --------------------------------------------------------------------------
//  Transactions.h 的环境事务要求所有参与者支持 Prepare / Commit 两阶段，
//  在跨服务（HTTP、消息队列、第三方 API）时做不到。Saga 的思路是：
//
//      * 每一步执行后立刻生效（没有真正的原子性）；
//      * 一旦某一步失败，就把**已经成功**的步骤按逆序逐个补偿掉；
//      * 补偿动作必须幂等、可重试——这是 Saga 的前提，本类不做强制检查。
//
//  语义
//  --------------------------------------------------------------------------
//  * 步骤顺序执行，任一抛出异常就停止后续步骤；
//  * 失败步骤本身默认也参与补偿（它可能已经产生了部分副作用），可以用
//    Execute(false) 关掉这个行为；
//  * 补偿按逆序执行，单个补偿失败不会中断其余补偿（记录次数并回调），
//    因为半途而废只会让状态更乱；
//  * 同一个 Saga 只能结算一次：Execute 之后再 Execute 直接返回上次结果，
//    Compensate 重复调用无副作用。
//
//  用法
//  --------------------------------------------------------------------------
//      Transactions::Saga saga;
//      saga.AddStep(String("reserve"),
//                   []() { /* 下单锁库存 */ },
//                   []() { /* 释放库存 */ });
//      saga.AddStep(String("charge"),
//                   []() { /* 扣款 */ },
//                   []() { /* 退款 */ });
//      if (!saga.Execute()) { /* 已自动补偿，saga.FailedStepName() 指出失败点 */ }
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <functional>
#include <utility>

namespace ASL::Transactions
{
    /// <summary>补偿事务：正向执行 + 失败时逆序补偿。</summary>
    class Saga final
    {
    public:
        /// <summary>正向动作。</summary>
        using Action = Delegate<void()>;
        /// <summary>补偿动作。</summary>
        using Compensation = Delegate<void()>;
        /// <summary>补偿失败回调：参数为步骤下标与异常。</summary>
        using CompensationFailureHandler =
            Delegate<void(SizeType, const Runtime::Exception&)>;

        /// <summary>Saga 的生命周期状态。</summary>
        enum class State : UInt8
        {
            /// <summary>尚未执行。</summary>
            NotStarted = 0,
            /// <summary>正在执行。</summary>
            Running,
            /// <summary>所有步骤成功。</summary>
            Completed,
            /// <summary>失败且已完成补偿。</summary>
            Compensated,
            /// <summary>失败但补偿尚未发生（理论上不会停留在此状态）。</summary>
            Failed
        };

    private:
        /// <summary>一个步骤。</summary>
        struct Step final
        {
            /// <summary>步骤名（仅用于诊断）。</summary>
            String Name;
            /// <summary>正向动作。</summary>
            Action Forward;
            /// <summary>补偿动作。</summary>
            Compensation Backward;
        };

        /// <summary>步骤表。</summary>
        Collections::List<Step> steps;
        /// <summary>当前状态。</summary>
        State state = State::NotStarted;
        /// <summary>已成功完成的步骤数。</summary>
        SizeType executed = 0;
        /// <summary>失败步骤下标（-1 表示没有失败）。</summary>
        Int64 failedIndex = -1;
        /// <summary>失败步骤名。</summary>
        String failedName;
        /// <summary>补偿失败的次数。</summary>
        SizeType compensationFailures = 0;
        /// <summary>补偿失败回调。</summary>
        CompensationFailureHandler failureHandler;

        /// <summary>从第 <paramref name="count"/> 步开始逆序补偿。</summary>
        /// <param name="count">参与补偿的步骤数（补偿 [0, count) 区间）。</param>
        void CompensateRange(SizeType count)
        {
            for (SizeType index = count; index > 0; --index)
            {
                const Step& step = steps[index - 1];
                if (!step.Backward)
                {
                    continue;
                }
                try
                {
                    step.Backward();
                }
                catch (const Runtime::Exception& error)
                {
                    ++compensationFailures;
                    if (failureHandler)
                    {
                        failureHandler(index - 1, error);
                    }
                }
                catch (...)
                {
                    // 补偿不能因为非标准异常而中断，否则状态会停在半路
                    ++compensationFailures;
                }
            }
        }

    public:
        /// <summary>构造空 Saga。</summary>
        Saga() = default;

        /// <summary>构造 <c>Saga</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Saga&amp;</c>。</param>
        Saga(const Saga&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        Saga& operator=(const Saga&) = delete;
        /// <summary>允许移动（步骤表与状态整体转移）。</summary>
        Saga(Saga&&) noexcept = default;
        /// <summary>允许移动赋值。</summary>
        Saga& operator=(Saga&&) noexcept = default;
        /// <summary>析构。</summary>
        ~Saga() = default;

        /// <summary>追加一个步骤。</summary>
        /// <param name="name">步骤名，用于诊断。</param>
        /// <param name="forward">正向动作，可为空表示"无事可做"。</param>
        /// <param name="backward">补偿动作，可为空表示"无需补偿"。</param>
        void AddStep(const String& name, Action forward, Compensation backward)
        {
            Step step;
            step.Name = name;
            step.Forward = std::move(forward);
            step.Backward = std::move(backward);
            steps.PushBack(std::move(step));
        }

        /// <summary>顺序执行所有步骤；失败时自动补偿。</summary>
        /// <param name="compensateFailedStep">失败步骤本身是否也参与补偿，默认 true。</param>
        /// <returns>全部成功时 true。</returns>
        [[nodiscard]] bool Execute(bool compensateFailedStep = true)
        {
            if (state == State::Completed)
            {
                return true;
            }
            if (state == State::Compensated)
            {
                return false;
            }

            state = State::Running;
            executed = 0;
            failedIndex = -1;
            failedName = String();

            for (SizeType index = 0; index < steps.Count(); ++index)
            {
                try
                {
                    if (steps[index].Forward)
                    {
                        steps[index].Forward();
                    }
                    executed = index + 1;
                }
                catch (const Runtime::Exception&)
                {
                    failedIndex = static_cast<Int64>(index);
                    failedName = steps[index].Name;
                    state = State::Failed;
                    CompensateRange(compensateFailedStep ? index + 1 : index);
                    state = State::Compensated;
                    return false;
                }
                catch (...)
                {
                    failedIndex = static_cast<Int64>(index);
                    failedName = steps[index].Name;
                    state = State::Failed;
                    CompensateRange(compensateFailedStep ? index + 1 : index);
                    state = State::Compensated;
                    return false;
                }
            }

            state = State::Completed;
            return true;
        }

        /// <summary>手动补偿已经成功的步骤（用于超时、外部取消等场景）。</summary>
        /// <returns>本次实际执行的补偿步骤数。</returns>
        SizeType Compensate()
        {
            if (state == State::NotStarted || state == State::Compensated || state == State::Running)
            {
                return 0;
            }
            const SizeType count = executed;
            if (state == State::Completed)
            {
                // 已完成的事务被强制撤销：把全部步骤补偿掉
                executed = 0;
                state = State::Failed;
                CompensateRange(count);
                state = State::Compensated;
                return count;
            }
            state = State::Failed;
            CompensateRange(count);
            state = State::Compensated;
            return count;
        }

        /// <summary>步骤总数。</summary>
        /// <returns>步骤数。</returns>
        [[nodiscard]] SizeType StepCount() const noexcept { return steps.Count(); }

        /// <summary>已成功执行的步骤数。</summary>
        /// <returns>步骤数。</returns>
        [[nodiscard]] SizeType ExecutedCount() const noexcept { return executed; }

        /// <summary>失败步骤下标，-1 表示没有失败。</summary>
        /// <returns>下标或 -1。</returns>
        [[nodiscard]] Int64 FailedStepIndex() const noexcept { return failedIndex; }

        /// <summary>失败步骤名，没有失败时为空串。</summary>
        /// <returns>名字。</returns>
        [[nodiscard]] const String& FailedStepName() const noexcept { return failedName; }

        /// <summary>当前状态。</summary>
        /// <returns>状态。</returns>
        [[nodiscard]] State GetState() const noexcept { return state; }

        /// <summary>补偿失败的次数（补偿动作本身抛异常的次数）。</summary>
        /// <returns>次数。</returns>
        [[nodiscard]] SizeType CompensationFailureCount() const noexcept
        {
            return compensationFailures;
        }

        /// <summary>设置补偿失败回调。</summary>
        /// <param name="handler">回调，参数为步骤下标与异常。</param>
        void SetCompensationFailureHandler(CompensationFailureHandler handler)
        {
            failureHandler = std::move(handler);
        }
    };
}  // namespace ASL::Transactions
