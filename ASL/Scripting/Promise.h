#pragma once

// ============================================================================
//  ASL/Scripting/Promise.h
//  Promise —— Promises/A+ 子集（第 141 轮）：一次性状态机 + then/catch
//  链式派生，回调经 ScriptEventLoop 微任务按序派发。
//
//  覆盖范围（A+ 规范的子集，刻意不做的见文件尾注记）
//  --------------------------------------------------------------------------
//  * 状态机：Pending → Fulfilled / Rejected，**先 settle 者胜**（重复
//    Resolve/Reject 是无副作用 no-op）；
//  * Then(onFulfilled, onRejected)：注册回调并返回**派生 Promise**（链式）；
//    回调经事件循环微任务异步调用——即使 Promise 已 settle，注册也走微任务
//    （A+ 2.2.4：onFulfilled/onRejected 不得在本轮调用栈里同步执行）；
//  * 回调返回值 resolve 派生 Promise；回调抛 C++ 异常 → 派生 Promise reject
//    （异常文本作为 rejection 原因）；
//  * 空回调穿透（A+ 2.2.7.3/2.2.7.4）：Then(undefined-ish) 时 fulfilled
//    值 / rejection 原因原样传给派生 Promise；
//  * catch = 只给 onRejected 的 Then。
//
//  刻意不做
//  --------------------------------------------------------------------------
//  * **thenable adoption**（A+ 2.3.3）：ScriptValue 无法持有 Promise 对象，
//    "resolve 一个 Promise"的递归采纳没有载体——resolve 一个 Promise 值
//    会把它当普通值直传；
//  * Promise.all / race / any（组合子）——等有多 Promise 编排的真实需求再加；
//  * 线程安全：事件循环是单线程模型，Promise 随之单线程使用。
//
//  生命周期
//  --------------------------------------------------------------------------
//  派生 Promise 由父 Promise 持有（shared_ptr），微任务回调捕获 shared_ptr
//  ——父/派生链在微任务待执行期间被销毁也不会 UAF（回调持有的子链会活到
//  回调跑完）。顶层 Promise（构造产物）由调用方持有。
// ============================================================================

#include "EventLoop.h"

#include <exception>
#include <functional>
#include <memory>
#include <utility>

namespace ASL::Scripting
{
    /// <summary>Promise 状态。</summary>
    enum class PromiseState : UInt8
    {
        /// <summary>等待 settle。</summary>
        Pending = 0,
        /// <summary>已成功（Result() 是兑现值）。</summary>
        Fulfilled = 1,
        /// <summary>已拒绝（Result() 是拒绝原因）。</summary>
        Rejected = 2,
    };

    /// <summary>
    /// 一次性 Promise：settle → 微任务派发回调 → 派生 Promise 传递结果。
    /// </summary>
    /// <remarks>
    /// 回调是宿主侧 <c>std::function</c>（入参为兑现值/拒绝原因，返回值
    /// resolve 派生链）——**不是**脚本函数值：脚本回调需要经 VM 调用，
    /// 而在微任务的宿主回调里再入 VM 属于嵌套 Invoke，本头不做。需要脚本
    /// 参与时，让宿主把脚本侧结果写成值再喂给 Promise。
    /// </remarks>
    class Promise final
    {
    public:
        /// <summary>回调类型：入参为兑现值/拒绝原因，返回值 resolve 派生链。</summary>
        using Handler = std::function<ScriptValue(const ScriptValue&)>;

        /// <summary>构造一个 Pending 的 Promise。</summary>
        /// <param name="loop">事件循环（回调经其微任务派发；引用须活得比
        /// 本 Promise 及其派生链长）。</param>
        explicit Promise(ScriptEventLoop& loop)
            : loop_(loop)
        {
        }

        /// <summary>构造一个已兑现的 Promise。</summary>
        /// <param name="loop">事件循环。</param>
        /// <param name="value">兑现值。</param>
        /// <returns>状态为 Fulfilled 的 Promise。</returns>
        [[nodiscard]] static Promise Resolved(ScriptEventLoop& loop, ScriptValue value)
        {
            Promise promise(loop);
            promise.Resolve(std::move(value));
            return promise;
        }

        /// <summary>构造一个已拒绝的 Promise。</summary>
        /// <param name="loop">事件循环。</param>
        /// <param name="reason">拒绝原因。</param>
        /// <returns>状态为 Rejected 的 Promise。</returns>
        [[nodiscard]] static Promise Rejected(ScriptEventLoop& loop, ScriptValue reason)
        {
            Promise promise(loop);
            promise.Reject(std::move(reason));
            return promise;
        }

        /// <summary>构造 <c>Promise</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Promise&amp;</c>。</param>
        Promise(const Promise&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Promise&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Promise& operator=(const Promise&) = delete;
        // 仅允许移动构造；loop_ 是引用，Promise 不可重新绑定事件循环。
        /// <summary>构造 <c>Promise</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Promise&amp;&amp;</c>。</param>
        Promise(Promise&&) = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Promise&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Promise& operator=(Promise&&) = delete;

        /// <summary>兑现（Pending → Fulfilled；已 settle 时为 no-op）。</summary>
        /// <param name="value">兑现值。</param>
        void Resolve(ScriptValue value)
        {
            Settle(std::move(value), true);
        }

        /// <summary>拒绝（Pending → Rejected；已 settle 时为 no-op）。</summary>
        /// <param name="reason">拒绝原因。</param>
        void Reject(ScriptValue reason)
        {
            Settle(std::move(reason), false);
        }

        /// <summary>注册回调并返回派生 Promise（链式传递结果）。</summary>
        /// <param name="onFulfilled">兑现回调（空 = 穿透兑现值）。</param>
        /// <param name="onRejected">拒绝回调（空 = 穿透拒绝原因）。</param>
        /// <returns>派生 Promise 的引用（由本 Promise 持有，随本链销毁）。</returns>
        /// <remarks>
        /// 无论当时是否已 settle，回调都经**微任务**异步调用（A+ 2.2.4）。
        /// 回调内再 Resolve/Reject 其它 Promise、入队微任务都合法（同一
        /// Pump 内按序处理，受事件循环上限约束）。
        /// </remarks>
        Promise& Then(Handler onFulfilled, Handler onRejected)
        {
            auto child = std::make_shared<Promise>(loop_);
            if (state_ == PromiseState::Pending)
            {
                reactions_.push_back(Reaction{child, std::move(onFulfilled),
                                              std::move(onRejected)});
            }
            else
            {
                ScheduleReaction(child, std::move(onFulfilled), std::move(onRejected));
            }
            children_.push_back(std::move(child));
            return *children_.back();
        }

        /// <summary>只处理拒绝的便捷形态（等价 Then(nullptr, onRejected)）。</summary>
        /// <param name="onRejected">拒绝回调。</param>
        /// <returns>派生 Promise 的引用。</returns>
        Promise& Catch(Handler onRejected)
        {
            return Then(Handler(), std::move(onRejected));
        }

        /// <summary>当前状态。</summary>
        [[nodiscard]] PromiseState GetState() const noexcept
        {
            return state_;
        }

        /// <summary>兑现值（Fulfilled）或拒绝原因（Rejected）；Pending 时为 Undefined。</summary>
        [[nodiscard]] const ScriptValue& Result() const noexcept
        {
            return result_;
        }

    private:
        /// <summary>一条 then 反应：派生链 + 两个回调（可空 = 穿透）。</summary>
        struct Reaction final
        {
            /// <summary>派生 Promise（shared 所有权在本 Promise 的 children_）。</summary>
            std::shared_ptr<Promise> Child;
            /// <summary>兑现回调（空 = 穿透）。</summary>
            Handler OnFulfilled;
            /// <summary>拒绝回调（空 = 穿透）。</summary>
            Handler OnRejected;
        };

        /// <summary>settle：先 settle 者胜；随后为每条反应排一个微任务。</summary>
        void Settle(ScriptValue value, bool fulfilled)
        {
            if (state_ != PromiseState::Pending)
            {
                return;  // A+ 2.1.2/2.1.3：状态与值不可再变
            }
            state_ = fulfilled ? PromiseState::Fulfilled : PromiseState::Rejected;
            result_ = std::move(value);
            for (Reaction& reaction : reactions_)
            {
                ScheduleReaction(reaction.Child, std::move(reaction.OnFulfilled),
                                 std::move(reaction.OnRejected));
            }
            reactions_.clear();
        }

        /// <summary>为一条反应入队微任务（回调体是纯 C++，不进 VM）。</summary>
        void ScheduleReaction(const std::shared_ptr<Promise>& child,
                              Handler onFulfilled, Handler onRejected)
        {
            const bool fulfilled = state_ == PromiseState::Fulfilled;
            const ScriptValue argument = result_;
            // 回调体捕获 shared 的 child：父链先于微任务销毁也安全
            auto native = [child, argument, fulfilled,
                           onFulfilled = std::move(onFulfilled),
                           onRejected = std::move(onRejected)](
                              ScriptRuntime&, const ScriptValue*, SizeType) -> ScriptValue {
                if (fulfilled)
                {
                    if (onFulfilled)
                    {
                        RunHandler(child, onFulfilled, argument);
                    }
                    else
                    {
                        child->Resolve(argument);  // A+ 2.2.7.3 穿透
                    }
                }
                else
                {
                    if (onRejected)
                    {
                        RunHandler(child, onRejected, argument);
                    }
                    else
                    {
                        child->Reject(argument);  // A+ 2.2.7.4 穿透
                    }
                }
                return ScriptValue::Undefined();
            };
            loop_.QueueMicrotask(loop_.Engine().Runtime().CreateHostFunction(
                std::move(native)));
        }

        /// <summary>执行单个回调并把结果传给派生 Promise；异常转拒绝。</summary>
        static void RunHandler(const std::shared_ptr<Promise>& child,
                               const Handler& handler, const ScriptValue& argument)
        {
            try
            {
                ScriptValue produced = handler(argument);
                child->Resolve(std::move(produced));
            }
            catch (const std::exception& e)
            {
                child->Reject(ScriptValue::Text(std::string("handler threw: ") + e.what()));
            }
            catch (...)
            {
                child->Reject(ScriptValue::Text(std::string("handler threw unknown exception")));
            }
        }

        /// <summary>事件循环（回调派发与微任务队列）。</summary>
        ScriptEventLoop& loop_;
        /// <summary>状态机。</summary>
        PromiseState state_ = PromiseState::Pending;
        /// <summary>兑现值 / 拒绝原因。</summary>
        ScriptValue result_;
        /// <summary>Pending 期间登记的反应。</summary>
        std::vector<Reaction> reactions_;
        /// <summary>派生链（shared 所有权；微任务回调也持有 shared）。</summary>
        std::vector<std::shared_ptr<Promise>> children_;
    };
}  // namespace ASL::Scripting
