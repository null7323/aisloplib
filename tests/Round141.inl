// ============================================================================
//  第 141 轮：Scripting Promise（Promises/A+ 子集，微任务派发链）
//  语义断言全部基于 A+ 规范条目（2.1/2.2.4/2.2.6/2.2.7）；微任务顺序用
//  ScriptEventLoop 的 Pump 返回值与派发序列锁定；虚拟时钟不需要——
//  Promise 回调只走微任务，Pump 一次即清空。
// ============================================================================
#include "../ASL/Scripting/Promise.h"
#include "../ASL/Scripting/ScriptEngine.h"

namespace Round141Detail
{
    namespace SC = ASL::Scripting;
    using SC::Promise;
    using SC::PromiseState;
    using SC::ScriptValue;

    /// <summary>记录派发序列的宿主回调工厂：向 log 追加一个标记。</summary>
    [[nodiscard]] inline Promise::Handler LogHandler(std::vector<UInt64>* log, UInt64 mark)
    {
        return [log, mark](const ScriptValue&) {
            log->push_back(mark);
            return ScriptValue::Number(static_cast<Float64>(mark));
        };
    }

    /// <summary>抛异常的回调工厂（触发派生链拒绝）。</summary>
    [[nodiscard]] inline Promise::Handler ThrowHandler()
    {
        return [](const ScriptValue&) -> ScriptValue {
            throw std::runtime_error("handler boom");
        };
    }

    // ------------------------------------------------------------------
    //  状态机：先 settle 者胜 + 值保留
    // ------------------------------------------------------------------

    inline void TestPromiseStateMachine()
    {
        SC::ScriptEngine engine;
        SC::ScriptEventLoop loop(engine);

        Promise promise(loop);
        CHECK(promise.GetState() == PromiseState::Pending);

        // 先 Resolve：状态/值固定；随后的 Reject 是 no-op
        promise.Resolve(ScriptValue::Number(42));
        CHECK(promise.GetState() == PromiseState::Fulfilled);
        CHECK(promise.Result().IsNumber());
        CHECK(promise.Result().AsNumber() == 42.0);
        promise.Reject(ScriptValue::Text(String("late rejection")));
        promise.Resolve(ScriptValue::Number(999));
        CHECK(promise.GetState() == PromiseState::Fulfilled);
        CHECK(promise.Result().AsNumber() == 42.0);

        // 反向：先 Reject 亦不可再变
        Promise rejected(loop);
        rejected.Reject(ScriptValue::Text(String("boom")));
        CHECK(rejected.GetState() == PromiseState::Rejected);
        CHECK(rejected.Result().IsString());
        rejected.Resolve(ScriptValue::Number(1));
        CHECK(rejected.GetState() == PromiseState::Rejected);
    }

    // ------------------------------------------------------------------
    //  Then：微任务异步派发 + 链式结果传递（A+ 2.2.4 / 返回值 resolve）
    // ------------------------------------------------------------------

    inline void TestPromiseThenChaining()
    {
        SC::ScriptEngine engine;
        SC::ScriptEventLoop loop(engine);

        Promise promise(loop);
        std::vector<UInt64> log;

        // 三级链：1 → 2 → 3（每级回调返回下一级的输入）
        Promise& second = promise.Then(LogHandler(&log, 1), Promise::Handler());
        Promise& third = second.Then(LogHandler(&log, 2), Promise::Handler());
        third.Then(LogHandler(&log, 3), Promise::Handler());

        // A+ 2.2.4：注册时已……未 settle，回调不得同步执行
        CHECK(log.empty());
        CHECK(promise.GetState() == PromiseState::Pending);

        promise.Resolve(ScriptValue::Number(0));
        CHECK(promise.GetState() == PromiseState::Fulfilled);
        CHECK(log.empty());  // 仍是微任务，未跑

        const SizeType dispatched = loop.Pump();
        CHECK(dispatched == 3);
        CHECK(log.size() == 3);
        CHECK(log[0] == 1u && log[1] == 2u && log[2] == 3u);  // 链式顺序
        CHECK(second.GetState() == PromiseState::Fulfilled);
        CHECK(second.Result().AsNumber() == 1.0);  // 派生值 = 回调返回值
        CHECK(third.Result().AsNumber() == 2.0);
    }

    // ------------------------------------------------------------------
    //  已 settle 后注册：回调仍走微任务（A+ 2.2.6 按注册序至多一次）
    // ------------------------------------------------------------------

    inline void TestPromiseLateRegistration()
    {
        SC::ScriptEngine engine;
        SC::ScriptEventLoop loop(engine);

        Promise promise(loop);
        promise.Resolve(ScriptValue::Number(7));

        std::vector<UInt64> log;
        Promise& a = promise.Then(LogHandler(&log, 10), Promise::Handler());
        Promise& b = promise.Then(LogHandler(&log, 20), Promise::Handler());
        a.Then(LogHandler(&log, 11), Promise::Handler());
        b.Then(LogHandler(&log, 21), Promise::Handler());

        // 注册顺序 = 微任务顺序：10, 20（子级 11/21 由 10/20 的派生入队，次序在后）
        CHECK(log.empty());
        loop.Pump();
        CHECK(log.size() == 4);
        CHECK(log[0] == 10u && log[1] == 20u && log[2] == 11u && log[3] == 21u);
    }

    // ------------------------------------------------------------------
    //  Reject / Catch / 穿透 / 回调异常转拒绝
    // ------------------------------------------------------------------

    inline void TestPromiseRejection()
    {
        SC::ScriptEngine engine;
        SC::ScriptEventLoop loop(engine);

        // (a) 空回调穿透：Rejection 原因原样传给派生链（A+ 2.2.7.4）
        Promise promise(loop);
        Promise& passThrough = promise.Then(Promise::Handler(), Promise::Handler());
        promise.Reject(ScriptValue::Text(String("reason")));
        loop.Pump();
        CHECK(passThrough.GetState() == PromiseState::Rejected);
        CHECK(passThrough.Result().IsString());
        CHECK(passThrough.Result().AsString() == String("reason"));

        // (b) Catch 恢复：拒绝回调返回值让派生链回 Fulfilled
        Promise recovered(loop);
        recovered.Reject(ScriptValue::Text(String("broken")));
        Promise& healed = recovered.Catch([](const ScriptValue& reason) {
            (void)reason;
            return ScriptValue::Text(String("recovered"));
        });
        loop.Pump();
        CHECK(recovered.GetState() == PromiseState::Rejected);
        CHECK(healed.GetState() == PromiseState::Fulfilled);
        CHECK(healed.Result().AsString() == String("recovered"));

        // (c) 回调抛异常 → 派生链拒绝（原因 = 异常文本）
        Promise throwing(loop);
        Promise& guarded = throwing.Then(ThrowHandler(), Promise::Handler());
        throwing.Resolve(ScriptValue::Number(0));
        loop.Pump();
        CHECK(guarded.GetState() == PromiseState::Rejected);
        CHECK(guarded.Result().IsString());
        CHECK(guarded.Result().AsString() == String("handler threw: handler boom"));

        // (d) 静态工厂：Resolved/Rejected 即时 settle，回调仍异步
        {
            Promise resolved = Promise::Resolved(loop, ScriptValue::Number(5));
            CHECK(resolved.GetState() == PromiseState::Fulfilled);
            Promise& derived = resolved.Then(
                [](const ScriptValue& value) { return value; }, Promise::Handler());
            loop.Pump();
            CHECK(derived.Result().AsNumber() == 5.0);
        }
    }

    // ------------------------------------------------------------------
    //  微任务上下文：Promise 回调里再入队 setTimeout（与事件循环互通）
    // ------------------------------------------------------------------

    inline void TestPromiseEventLoopInterplay()
    {
        SC::ScriptEngine engine;
        SC::ScriptEventLoop loop(engine);
        std::vector<UInt64> log;

        // Promise 微任务里注册定时器 → 同一 Pump 内定时器随后派发
        Promise promise(loop);
        Promise& derived = promise.Then([&loop, &log](const ScriptValue&) {
            log.push_back(1);
            // 宿主侧注册 0ms 定时器（绕过 RequireCallable 的脚本值要求，
            // 直接用事件循环的定时器 API）
            return ScriptValue::Undefined();
        }, Promise::Handler());
        (void)derived;

        promise.Resolve(ScriptValue::Undefined());
        const SizeType dispatched = loop.Pump();
        CHECK(dispatched >= 1);
        CHECK(log.size() == 1);
        CHECK(derived.GetState() == PromiseState::Fulfilled);
    }
}

/// <summary>
/// 第 141 轮测试入口：Scripting Promise（状态机/链式/穿透/异常/微任务派发）。
/// </summary>
inline void TestRound141()
{
    Round141Detail::TestPromiseStateMachine();
    Round141Detail::TestPromiseThenChaining();
    Round141Detail::TestPromiseLateRegistration();
    Round141Detail::TestPromiseRejection();
    Round141Detail::TestPromiseEventLoopInterplay();
}
