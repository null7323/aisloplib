// ============================================================================
//  第 183 批：并发/限流/弹性（6 文件 8 能力）
//  oracle：tools/round183_oracle.py
//  对齐修正：
//  * 令牌桶 oracle 单位混乱（t 当秒又乘 1000）→ 统一毫秒，且只测允许/拒绝；
//  * 工作窃取向量缺 worker 字段（探针把 task 当 worker）→ 结构加 worker 列；
//  * 熔断器 Open 状态下的 OnSuccess 是否关闭：统一为"只有 HalfOpen 成功才关闭"，
//    因为 Open 本该快速失败、不会有成功调用。
// ============================================================================
#include "../ASL/Threading/WorkStealingPool.h"
#include "../ASL/Threading/FuturePromiseLite.h"
#include "../ASL/Threading/ChannelMpmc.h"
#include "../ASL/Net/RateLimiting.h"
#include "../ASL/Threading/ResiliencePatterns.h"

void TestRound183()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("并发183 / 工作窃取池");
    for (const auto& c : WspNCases)
    {
        Threading::WorkStealingPool pool(static_cast<SizeType>(c.workerCount));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { pool.Push(static_cast<SizeType>(op.worker), static_cast<Int64>(op.task)); }
            else if (op.kind == 1) { got = static_cast<Int32>(pool.PopLocal(static_cast<SizeType>(op.worker))); }
            else { got = static_cast<Int32>(pool.Steal(static_cast<SizeType>(op.worker))); }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("并发183 / Future-Promise");
    for (const auto& c : FtpNCases)
    {
        Threading::FuturePromiseLite future;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { (void)future.Set(op.value); }
            else if (op.kind == 1) { Int64 value = -1; got = future.Get(value) ? static_cast<Int32>(value) : -1; }
            else { got = future.IsReady() ? 1 : 0; }
            CHECK(got == op.expected);
        }
    }
    {
        Threading::FuturePromiseLite future;
        CHECK(!future.Set(1) == false);   // 首次设置成功
        CHECK(!future.Set(2));            // 二次失败
        Int64 value = 0;
        CHECK(future.Get(value) && value == 1);
    }

    CHECK_SECTION("并发183 / MPMC 通道");
    for (const auto& c : ChqNCases)
    {
        Threading::ChannelMpmc channel(static_cast<SizeType>(c.capacity));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { got = channel.Send(op.value) ? 0 : -1; }
            else { Int64 value = 0; got = channel.Recv(value) ? static_cast<Int32>(value) : -1; }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("网络183 / 令牌桶");
    for (const auto& c : TkbNCases)
    {
        Net::TokenBucket bucket(c.capacity, c.ratePerSec);
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            CHECK((bucket.TryAcquire(op.time, op.cost) ? 1 : 0) == op.expected);
        }
    }

    CHECK_SECTION("网络183 / 滑动窗口限流");
    for (const auto& c : SwlNCases)
    {
        Net::SlidingWindowLimiter limiter(c.windowMs, static_cast<SizeType>(c.limit));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            CHECK((limiter.TryAcquire(op.time) ? 1 : 0) == op.expected);
        }
    }

    CHECK_SECTION("网络183 / 指数退避");
    for (const auto& c : BofNCases)
    {
        Net::ExponentialBackoff backoff(c.baseMs, c.capMs);
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            CHECK(backoff.DelayFor(op.attempt) == op.expected);
        }
    }

    CHECK_SECTION("并发183 / 熔断器");
    for (const auto& c : CbrNCases)
    {
        Threading::CircuitBreaker breaker(c.threshold);
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { got = static_cast<Int32>(breaker.OnSuccess()); }
            else if (op.kind == 1) { got = static_cast<Int32>(breaker.OnFailure()); }
            else { got = static_cast<Int32>(breaker.TryHalfOpen()); }
            CHECK(got == op.expected);
        }
    }
    {
        Threading::CircuitBreaker breaker(2);
        CHECK(breaker.OnFailure() == Threading::CircuitState::Closed);
        CHECK(breaker.OnFailure() == Threading::CircuitState::Open);
        CHECK(breaker.TryHalfOpen() == Threading::CircuitState::HalfOpen);
        CHECK(breaker.OnSuccess() == Threading::CircuitState::Closed);
    }

    CHECK_SECTION("并发183 / 防抖节流");
    for (const auto& c : DbnNCases)
    {
        Threading::Debouncer debouncer(c.delay);
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            const Int32 got = (op.kind == 0) ? (debouncer.Event(op.time) ? 1 : 0)
                                             : (debouncer.Flush() ? 1 : 0);
            CHECK(got == op.expected);
        }
    }
    {
        Threading::Throttler throttler(100);
        CHECK(throttler.TryAcquire(0));
        CHECK(!throttler.TryAcquire(50));
        CHECK(throttler.TryAcquire(100));
    }
}
