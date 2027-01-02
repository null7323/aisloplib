#pragma once

// ============================================================================
//  ASL/Threading/RateLimiting.h
//  限流器（对应 System.Threading.RateLimiting）
//
//  四种策略
//  --------------------------------------------------------------------------
//    ConcurrencyLimiter     —— 同时最多 N 个许可（信号量语义，最常用）
//    TokenBucketRateLimiter —— 令牌桶：桶容量固定，每周期补充 TokensPerPeriod
//    FixedWindowRateLimiter —— 固定窗口：每个时间窗内最多 N 次，到点清零
//    SlidingWindowRateLimiter —— 滑动窗口：把窗口切成若干段，逐段过期
//
//  使用方式（与 .NET 一致）
//  --------------------------------------------------------------------------
//      Threading::ConcurrencyLimiter limiter(4);
//      auto lease = limiter.Acquire();          // 立即尝试，不排队
//      if (lease->IsAcquired()) { ...; }        // lease 析构时自动归还
//
//      auto asyncLease = limiter.AcquireAsync().Result();   // 排队等待
//
//  实现说明
//  --------------------------------------------------------------------------
//  * 许可的归还在 RateLimitLease 析构时完成 —— 这就是为什么必须让 lease
//    离开作用域，否则名额会被永久占住；
//  * 排队由每个限流器内部的一个后台线程驱动：它按固定间隔（或策略给出的
//    下次可用时间）尝试兑现队首请求，兑现后通过 TaskCompletionSource 唤醒
//    等待者。相比"一个等待者一个线程"，这样在大量等待时也不会线程爆炸；
//  * 令牌桶 / 固定窗口的补充是按需惰性计算的（用单调时钟推进），
//    因此即使没有后台线程也不会"忘记补充"。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeSpan.h"
#include "CancellationToken.h"
#include "TaskExtensions.h"

#include <atomic>
#include <chrono>
#include <functional>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace ASL::Threading
{
    // ========================================================================
    //  RateLimitLease
    // ========================================================================
    /// <summary>类型 <c>RateLimitLease</c>：职责与用法见下列公开成员。</summary>
    class RateLimitLease
    {
    public:
        /// <summary>虚析构：派生租约在析构里归还名额，因此租约必须由智能指针或栈对象持有，不能只留裸指针。</summary>
        virtual ~RateLimitLease() = default;

        /// <summary>是否真的拿到了许可</summary>
        /// <returns>true 表示许可已授予、调用方可以继续；false 表示被拒绝（配额不足、取消、队列满或限流器已释放）。</returns>
        /// <remarks>无锁且 noexcept，可在任意线程反复调用；失败租约恒返回 false，成功租约恒返回 true，值在生命周期内不变。</remarks>
        [[nodiscard]] virtual bool IsAcquired() const noexcept = 0;

        /// <summary>附加信息（例如拒绝原因、重试时间），没有则返回 false</summary>
        /// <param name="name">元数据键名，区分大小写；内置实现只识别 <c>Reason</c>。</param>
        /// <param name="value">命中时写入元数据值；未命中时保持调用方传入的原值，不会被清空。</param>
        /// <returns>true 表示该键存在且已写入 <paramref name="value"/>；基类默认实现恒返回 false。</returns>
        [[nodiscard]] virtual bool TryGetMetadata(const String& name, String& value) const
        {
            (void)name;
            (void)value;
            return false;
        }

        /// <summary>本租约提供哪些元数据键名，供上层枚举（例如日志里打印全部拒绝原因）。</summary>
        /// <returns>键名列表；基类默认返回空列表，失败租约返回只含 <c>Reason</c> 的列表。返回值按值传递，调用方可自由修改。</returns>
        [[nodiscard]] virtual Collections::List<String> MetadataNames() const
        {
            return Collections::List<String>();
        }
    };

    // ========================================================================
    //  RateLimiterStatistics
    // ========================================================================
    /// <summary>类型 <c>RateLimiterStatistics</c>：职责与用法见下列公开成员。</summary>
    struct RateLimiterStatistics
    {
        /// <summary>当前剩余可用许可数；含义随策略变化：并发=剩余名额，令牌桶=桶内令牌，固定窗口=窗口剩余，滑动窗口=总额度减已用。</summary>
        Int64 CurrentAvailablePermits;
        /// <summary>当前排队等待的请求个数（快照值，读取后可能立刻变化）。</summary>
        Int64 CurrentQueuedCount;
        /// <summary>累计成功授予的租约次数；按"次"计，一次申请多个许可也只加 1。</summary>
        Int64 TotalSuccessfulLeases;
        /// <summary>累计因配额不足而被 TryAcquireCore 拒绝的次数；取消、队列满、释放不计入。</summary>
        Int64 TotalFailedLeases;

        /// <summary>全字段清零的默认构造，通常在 GetStatistics 里先造一份再逐字段填充。</summary>
        RateLimiterStatistics() noexcept
            : CurrentAvailablePermits(0)
            , CurrentQueuedCount(0)
            , TotalSuccessfulLeases(0)
            , TotalFailedLeases(0)
        {}
    };

    namespace Implementation
    {
        /// <summary>单调时钟（不受系统时间调整影响）</summary>
        using RateLimitClock = std::chrono::steady_clock;

        /// <summary>取单调时钟的当前时刻，用于计算补充周期与窗口推进。</summary>
        /// <returns>steady_clock 时间点；只能与本进程内其它时间点相减，不能换算成日历时间。</returns>
        [[nodiscard]] inline RateLimitClock::time_point Now() noexcept
        {
            return RateLimitClock::now();
        }

        /// <summary>把本库的 TimeSpan（100 ns 为 1 tick，与 .NET 一致）换算成 std::chrono::nanoseconds。</summary>
        /// <param name="span">时长，允许为 0 或负数；换算不做溢出检查，极端值会回绕。</param>
        /// <returns>等价的纳秒时长，1 tick = 100 ns。</returns>
        [[nodiscard]] inline std::chrono::nanoseconds ToNanoseconds(Time::TimeSpan span) noexcept
        {
            return std::chrono::nanoseconds(span.Ticks() * 100);
        }

        /// <summary>已经放弃的许可：IsAcquired() 恒为 false</summary>
        class FailedLease final : public RateLimitLease
        {
        private:
            /// <summary>拒绝原因文本，默认 <c>Rate limit exceeded</c>；构造时写入，之后不变，通过 <c>Reason</c> 元数据暴露。</summary>
            String reason;

        public:
            /// <summary>用内置原因 <c>Rate limit exceeded</c> 构造失败租约，供 Acquire 的快速失败路径使用。</summary>
            FailedLease()
                : reason("Rate limit exceeded")
            {}

            /// <summary>用自定义原因构造失败租约，原因可通过 <c>Reason</c> 元数据读回，便于区分取消 / 队列满 / 已释放。</summary>
            /// <param name="text">拒绝原因文本；即使为空串，<c>Reason</c> 键依然存在（TryGetMetadata 返回 true）。</param>
            explicit FailedLease(const String& text)
                : reason(text)
            {}

            /// <summary>表示"没有拿到许可"：无归还动作，析构不触碰任何限流器状态。</summary>
            /// <returns>恒为 false。</returns>
            [[nodiscard]] bool IsAcquired() const noexcept override
            {
                return false;
            }

            /// <summary>读取拒绝原因，键名固定为 <c>Reason</c>。</summary>
            /// <param name="name">键名；只有与 <c>Reason</c> 完全相等（区分大小写）才会命中。</param>
            /// <param name="value">命中时写入原因文本；未命中时不动 <paramref name="value"/>。</param>
            /// <returns>true 表示 name 为 <c>Reason</c>；其它键一律返回 false。</returns>
            [[nodiscard]] bool TryGetMetadata(const String& name, String& value) const override
            {
                if (name == String("Reason"))
                {
                    value = reason;
                    return true;
                }
                return false;
            }

            /// <summary>枚举元数据键，固定只有一个 <c>Reason</c>。</summary>
            /// <returns>每次调用新建的列表，调用方可自由修改而不影响租约。</returns>
            [[nodiscard]] Collections::List<String> MetadataNames() const override
            {
                Collections::List<String> names;
                names.PushBack(String("Reason"));
                return names;
            }
        };

        /// <summary>真正拿到许可的租约：析构时通过 release 回调归还名额</summary>
        class PermitLease final : public RateLimitLease
        {
        private:
            /// <summary>归还回调，参数为要归还的许可个数；由所属限流器在成功获取时注入。</summary>
            Delegate<void(Int32)> release;
            /// <summary>本租约占用的许可个数，析构时原样回传给 release；&lt;= 0 时析构不回调。</summary>
            Int32 permitCount;

        public:
            /// <summary>登记归还回调与许可个数；构造完成即视为"已持有许可"，析构时自动归还。</summary>
            /// <param name="releaseCallback">析构时调用的归还函数，参数为许可个数；空委托表示不归还（仅用于测试或永不过期的许可）。</param>
            /// <param name="permits">占用的许可个数，通常 &gt;= 1；&lt;= 0 时析构不做任何事。</param>
            PermitLease(Delegate<void(Int32)> releaseCallback, Int32 permits)
                : release(std::move(releaseCallback))
                , permitCount(permits)
            {}

            /// <summary>析构时把 permitCount 个许可交还给限流器，这是许可归还的唯一时机（RAII）。</summary>
            ~PermitLease() override
            {
                if (release && permitCount > 0)
                {
                    release(permitCount);
                }
            }

            /// <summary>禁止拷贝：两份持有同一批许可会在析构时重复归还，破坏计数。</summary>
            PermitLease(const PermitLease&) = delete;
            /// <summary>禁止拷贝赋值：同样是为了避免重复归还与回调被覆盖。</summary>
            PermitLease& operator=(const PermitLease&) = delete;

            /// <summary>成功租约的标识。</summary>
            /// <returns>恒为 true；租约一旦构造出来就代表许可已扣减。</returns>
            [[nodiscard]] bool IsAcquired() const noexcept override
            {
                return true;
            }

            /// <summary>本租约占用的许可个数，用于统计或按份额归还。</summary>
            /// <returns>构造时传入的 permits 原值。</returns>
            [[nodiscard]] Int32 PermitCount() const noexcept
            {
                return permitCount;
            }
        };

        /// <summary>构造一个带原因的失败租约，并包装成共享指针返回（内部 make_shared，一次分配）。</summary>
        /// <param name="reason">拒绝原因，写入租约的 <c>Reason</c> 元数据，例如 "Queue full" / "Canceled" / "Disposed"。</param>
        /// <returns>新分配的失败租约，IsAcquired() 为 false；调用方无需手动释放。</returns>
        [[nodiscard]] inline Memory::SharedPointer<RateLimitLease> MakeFailedLease(const String& reason)
        {
            return Memory::MakeShared<FailedLease>(reason);
        }

        /// <summary>排队中的一个请求</summary>
        struct PendingRequest
        {
            /// <summary>该请求申请的许可个数，兑现时原样传给 TryAcquireCore。</summary>
            Int32 Permits;
            /// <summary>取消标记：由 CancellationToken 的回调置位，工作线程看到后以 "Canceled" 失败租约兑现。</summary>
            bool Canceled;
            /// <summary>完成源：工作线程通过它把租约（或失败租约）交给等待者，重复置结果会被忽略。</summary>
            TaskCompletionSource<Memory::SharedPointer<RateLimitLease>> Completion;

            /// <summary>创建排队请求：取消标记初始为 false，完成源保持默认构造状态。</summary>
            /// <param name="permits">申请的许可个数，队列不做合法性校验（由 TryAcquireCore 在兑现时校验）。</param>
            explicit PendingRequest(Int32 permits)
                : Permits(permits)
                , Canceled(false)
            {}
        };
    }  // namespace Implementation

    // ========================================================================
    //  RateLimiter
    // ========================================================================
    /// <summary>类型 <c>RateLimiter</c>：职责与用法见下列公开成员。</summary>
    class RateLimiter
    {
    private:
        /// <summary>保护排队队列与停止标志的互斥量；mutable 以便 const 成员函数（QueuedCount / IsStopping）加锁。</summary>
        mutable std::mutex queueMutex;
        /// <summary>排队状态变化（入队、许可归还、释放）时唤醒工作线程的条件变量，与 queueMutex 配套使用。</summary>
        std::condition_variable queueSignal;
        /// <summary>FIFO 等待队列；元素为共享指针，使取消回调与工作线程能同时引用同一个请求。</summary>
        Collections::List<Memory::SharedPointer<Implementation::PendingRequest>> pending;
        /// <summary>后台工作线程，首次出现需要排队的请求时才创建（见 EnsureWorker）。</summary>
        std::thread worker;
        /// <summary>停止标志：置位后工作线程退出，后续获取操作抛 ObjectDisposedException。</summary>
        std::atomic<bool> stopping;
        /// <summary>工作线程是否已启动；只在持 queueMutex 时读写，避免重复创建线程。</summary>
        bool workerStarted;
        /// <summary>排队上限，单位是个；0 表示不限，超过时 AcquireAsync 立即以 "Queue full" 失败。</summary>
        SizeType queueLimit;

    protected:
        /// <summary>初始化排队基础设施；派生类在构造时传入队列上限，此时还没有工作线程。</summary>
        /// <param name="maximumQueueLength">最大排队请求数，单位是个；0 表示不限制。</param>
        RateLimiter(SizeType maximumQueueLength)
            : stopping(false)
            , workerStarted(false)
            , queueLimit(maximumQueueLength)
        {}

        /// <summary>尝试立即获取许可；返回 false 表示当前不可用（不会抛异常）</summary>
        /// <param name="permitCount">申请的许可个数，各实现要求 &gt;= 1，否则抛 ArgumentOutOfRangeException。</param>
        /// <param name="lease">成功时写入新租约；失败时保持调用方原值（可能是空指针）。</param>
        /// <returns>true 表示许可已扣减并写出 <paramref name="lease"/>；false 表示配额不足，未做任何扣减。</returns>
        /// <remarks>
        /// "不抛异常"仅指配额不足的情况：permitCount 非法或限流器已释放时仍会抛异常。
        /// 派生类实现必须自行加锁；可在内部做惰性补充（令牌桶/窗口类），因此失败返回后后台线程会稍后重试。
        /// </remarks>
        [[nodiscard]] virtual bool TryAcquireCore(Int32 permitCount,
                                                  Memory::SharedPointer<RateLimitLease>& lease) = 0;

        /// <summary>队列里没有任何请求时，后台线程的轮询间隔</summary>
        /// <returns>轮询周期，基类默认 5 ms；派生类按策略覆盖（并发 2 ms，令牌桶与窗口类按到期时刻计算，夹在 1~1000 ms）。</returns>
        [[nodiscard]] virtual Time::TimeSpan PollInterval() const
        {
            return Time::TimeSpan::FromMilliseconds(5);
        }

        /// <summary>由派生类在状态变化（归还许可）时调用，唤醒排队线程</summary>
        /// <remarks>可在任意线程调用；只做 notify_all，不加锁（配合 queueSignal 的谓词等待使用）。</remarks>
        void SignalQueue()
        {
            queueSignal.notify_all();
        }

        /// <summary>当前排队请求数的快照。</summary>
        /// <returns>加锁读取的队列长度；返回后数值可能立刻变化，只适合展示与统计。</returns>
        [[nodiscard]] SizeType QueuedCount() const
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            return pending.Count();
        }

    public:
        /// <summary>析构时调用 Dispose()：join 工作线程并把剩余排队请求以失败租约结束，避免线程泄漏。</summary>
        virtual ~RateLimiter()
        {
            Dispose();
        }

        /// <summary>禁止拷贝：内部持有线程、互斥量与条件变量，复制没有意义。</summary>
        RateLimiter(const RateLimiter&) = delete;
        /// <summary>禁止拷贝赋值，理由同拷贝构造。</summary>
        RateLimiter& operator=(const RateLimiter&) = delete;

        /// <summary>立即尝试，不排队：拿不到就返回 IsAcquired() == false 的租约</summary>
        /// <param name="permitCount">申请的许可个数，默认 1；非正值由各策略抛 ArgumentOutOfRangeException。</param>
        /// <returns>
        /// 成功时返回 PermitLease（IsAcquired() 为 true，析构即归还）；
        /// 失败时返回带 <c>Rate limit exceeded</c> 原因的失败租约。永不返回空指针。
        /// </returns>
        /// <remarks>单次尝试，不做等待与重试；需要排队请用 AcquireAsync。限流器已释放时抛 ObjectDisposedException。</remarks>
        [[nodiscard]] Memory::SharedPointer<RateLimitLease> Acquire(Int32 permitCount = 1)
        {
            Memory::SharedPointer<RateLimitLease> lease;
            if (TryAcquireCore(permitCount, lease))
            {
                return lease;
            }
            return Implementation::MakeFailedLease(String("Rate limit exceeded"));
        }

        /// <summary>与 Acquire 同义（.NET 里 AttemptAcquire 强调的是"不等待"）</summary>
        /// <param name="permitCount">申请的许可个数，默认 1。</param>
        /// <returns>与 <c>Acquire(permitCount)</c> 完全相同的租约（成功或失败）。</returns>
        [[nodiscard]] Memory::SharedPointer<RateLimitLease> AttemptAcquire(Int32 permitCount = 1)
        {
            return Acquire(permitCount);
        }

        /// <summary>排队等待许可；返回的 Task 完成时给出租约（取消时给出失败租约）</summary>
        /// <param name="permitCount">申请的许可个数，默认 1；非正值在真正尝试时抛 ArgumentOutOfRangeException。</param>
        /// <param name="token">取消令牌；已取消则立即返回原因为 <c>Canceled</c> 的失败租约，排队中被取消则在轮到时以同样原因兑现。</param>
        /// <returns>可能已完成的 Task；结果为租约（IsAcquired() 指示成功与否），失败原因可能是 <c>Canceled</c>、<c>Queue full</c> 或 <c>Rate limit exceeded</c>，永不返回空指针。</returns>
        /// <remarks>
        /// 此刻就能拿到许可时不入队，直接返回已完成的 Task。
        /// 队列长度达到 QueueLimit（&gt; 0）时立即以 "Queue full" 失败，调用方不会被阻塞。
        /// 取消只置位标记、由工作线程回收，避免跨线程删除正在被使用的队列元素；因此取消到兑现之间有一个轮询周期的延迟。
        /// </remarks>
        [[nodiscard]] Task<Memory::SharedPointer<RateLimitLease>> AcquireAsync(
            Int32 permitCount = 1, CancellationToken token = CancellationToken())
        {
            Memory::SharedPointer<RateLimitLease> immediate;
            if (TryAcquireCore(permitCount, immediate))
            {
                TaskCompletionSource<Memory::SharedPointer<RateLimitLease>> completed;
                completed.SetResult(immediate);
                return completed.GetTask();
            }

            TaskCompletionSource<Memory::SharedPointer<RateLimitLease>> source;
            if (token.IsCancellationRequested())
            {
                source.SetResult(Implementation::MakeFailedLease(String("Canceled")));
                return source.GetTask();
            }

            auto request = Memory::MakeShared<Implementation::PendingRequest>(permitCount);
            request->Completion = source;

            {
                std::lock_guard<std::mutex> lock(queueMutex);
                if (queueLimit > 0 && pending.Count() >= queueLimit)
                {
                    source.SetResult(Implementation::MakeFailedLease(String("Queue full")));
                    return source.GetTask();
                }
                pending.PushBack(request);
            }

            // 取消时只打标记，由工作线程负责清理，避免跨线程删除正在使用的元素
            auto sharedRequest = request;
            if (token.CanBeCanceled())
            {
                token.Register([sharedRequest]() mutable
                {
                    sharedRequest->Canceled = true;
                });
            }

            EnsureWorker();
            queueSignal.notify_all();
            return source.GetTask();
        }

        /// <summary>语义等同于 AcquireAsync（本库不区分同步/异步两条路径）</summary>
        /// <param name="permitCount">申请的许可个数，默认 1。</param>
        /// <param name="token">取消令牌，语义与 AcquireAsync 相同。</param>
        /// <returns>与 <c>AcquireAsync(permitCount, token)</c> 相同的 Task。</returns>
        [[nodiscard]] Task<Memory::SharedPointer<RateLimitLease>> WaitAndAcquireAsync(
            Int32 permitCount = 1, CancellationToken token = CancellationToken())
        {
            return AcquireAsync(permitCount, token);
        }

        /// <summary>取统计快照；基类只填排队数，各策略覆盖后补充许可数与成功/失败计数。</summary>
        /// <returns>新建的统计结构，各字段为加锁读取的瞬时值，彼此之间不保证严格一致。</returns>
        [[nodiscard]] virtual RateLimiterStatistics GetStatistics() const
        {
            RateLimiterStatistics statistics;
            statistics.CurrentQueuedCount = static_cast<Int64>(QueuedCount());
            return statistics;
        }

        /// <summary>释放内部线程与排队请求（之后调用 Acquire 会抛 ObjectDisposedException）</summary>
        /// <remarks>
        /// 幂等：已释放时直接返回。顺序为置 stopping → 唤醒并 join 工作线程 → 剩余请求以 "Disposed" 失败租约兑现。
        /// 之后不会再新建工作线程。注意不可在工作线程的回调里调用本函数（join 自己 → 死锁）。
        /// </remarks>
        void Dispose()
        {
            {
                std::lock_guard<std::mutex> lock(queueMutex);
                if (stopping)
                {
                    return;
                }
                stopping = true;
            }
            queueSignal.notify_all();
            if (workerStarted && worker.joinable())
            {
                worker.join();
            }

            Collections::List<Memory::SharedPointer<Implementation::PendingRequest>> abandoned;
            {
                std::lock_guard<std::mutex> lock(queueMutex);
                abandoned.Swap(pending);
            }
            for (const Memory::SharedPointer<Implementation::PendingRequest>& request : abandoned)
            {
                request->Completion.TrySetResult(Implementation::MakeFailedLease(String("Disposed")));
            }
        }

    protected:
        /// <summary>是否已进入释放流程。</summary>
        /// <returns>持锁读取的停止标志；与 StoppingFlag 不同，这里能保证与队列操作处于同一临界区。</returns>
        [[nodiscard]] bool IsStopping() const
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            return stopping;
        }

        /// <summary>供派生类在 TryAcquireCore 里检查释放状态</summary>
        /// <returns>原子读取（acquire 语义）的停止标志；无锁，适合每次获取许可时的快速判断。</returns>
        [[nodiscard]] bool StoppingFlag() const noexcept
        {
            return stopping.load(std::memory_order_acquire);
        }

    private:
        /// <summary>惰性启动后台工作线程，只启动一次；持 queueMutex 创建，避免并发路径重复建线程。</summary>
        void EnsureWorker()
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (workerStarted)
            {
                return;
            }
            workerStarted = true;
            worker = std::thread([this]() { WorkerLoop(); });
        }

        /// <summary>
        /// 后台线程主循环：队列空时阻塞等待；有请求时按严格 FIFO 逐个尝试兑现，
        /// 队首拿不到就停住本轮，随后按 PollInterval 定时重试（各策略在 TryAcquireCore 里做惰性补充）。
        /// </summary>
        /// <remarks>
        /// 兑现（TrySetResult）在锁外执行，避免唤醒的线程或回调在持锁时重入限流器；
        /// 严格 FIFO 意味着大请求会挡住后面的小请求，这是为了避免饿死而故意做的取舍。
        /// </remarks>
        void WorkerLoop()
        {
            while (true)
            {
                Collections::List<std::pair<Memory::SharedPointer<Implementation::PendingRequest>,
                                            Memory::SharedPointer<RateLimitLease>>> satisfied;

                {
                    std::unique_lock<std::mutex> lock(queueMutex);
                    if (stopping)
                    {
                        return;
                    }
                    if (pending.IsEmpty())
                    {
                        queueSignal.wait(lock, [this]() { return stopping || !pending.IsEmpty(); });
                        continue;
                    }

                    // 严格 FIFO：队首拿不到就等，避免小请求饿死大请求
                    while (!pending.IsEmpty() && !stopping)
                    {
                        Memory::SharedPointer<Implementation::PendingRequest> head = pending[0];
                        if (head->Canceled)
                        {
                            pending.Erase(pending.Begin());
                            satisfied.PushBack(std::make_pair(
                                head, Implementation::MakeFailedLease(String("Canceled"))));
                            continue;
                        }
                        Memory::SharedPointer<RateLimitLease> lease;
                        if (!TryAcquireCore(head->Permits, lease))
                        {
                            break;
                        }
                        pending.Erase(pending.Begin());
                        satisfied.PushBack(std::make_pair(head, lease));
                    }
                }

                for (const auto& pair : satisfied)
                {
                    pair.first->Completion.TrySetResult(pair.second);
                }

                // 还有排队请求就按策略间隔重试（TryAcquireCore 内部会做惰性补充）
                std::unique_lock<std::mutex> lock(queueMutex);
                if (stopping)
                {
                    return;
                }
                if (!pending.IsEmpty())
                {
                    queueSignal.wait_for(lock, Implementation::ToNanoseconds(PollInterval()),
                                         [this]() { return stopping.load(std::memory_order_acquire); });
                }
            }
        }
    };

    // ========================================================================
    //  ConcurrencyLimiter
    // ========================================================================
    /// <summary>类型 <c>ConcurrencyLimiterOptions</c>：职责与用法见下列公开成员。</summary>
    struct ConcurrencyLimiterOptions
    {
        /// <summary>同时允许持有的许可总数（并发度上限），必须 &gt;= 1。</summary>
        Int32 PermitLimit;
        /// <summary>排队上限，单位是个；0 表示不限。</summary>
        SizeType QueueLimit;

        /// <summary>构造选项，两个字段都带默认值（1 个许可、不排队）。</summary>
        /// <param name="permitLimit">同时允许的最大许可数；真正校验发生在 ConcurrencyLimiter 构造时（&lt;= 0 抛异常）。</param>
        /// <param name="queueLimit">排队上限，0 表示不限。</param>
        explicit ConcurrencyLimiterOptions(Int32 permitLimit = 1, SizeType queueLimit = 0) noexcept
            : PermitLimit(permitLimit)
            , QueueLimit(queueLimit)
        {}
    };

    /// <summary>类型 <c>ConcurrencyLimiter</c>：职责与用法见下列公开成员。</summary>
    class ConcurrencyLimiter final : public RateLimiter
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保护下面四个计数的互斥量（单锁，临界区很短）。</summary>
            std::mutex mutex;
            /// <summary>剩余许可数：获取时减少，租约析构归还时增加。</summary>
            Int32 available;
            /// <summary>许可上限，构造后不变。</summary>
            Int32 permitLimit;
            /// <summary>累计成功授予次数。</summary>
            Int64 successful;
            /// <summary>累计因许可不足而拒绝的次数。</summary>
            Int64 failed;
        };

        /// <summary>共享状态；用 SharedPointer 是因为租约的归还回调可能比限流器活得更久，必须保证状态不被提前销毁。</summary>
        Memory::SharedPointer<State> state;

    public:
        /// <summary>按选项创建并发限流器：许可池初始为满（PermitLimit 个），计数清零。</summary>
        /// <param name="options">选项；<c>PermitLimit &lt;= 0</c> 时抛 ArgumentOutOfRangeException，QueueLimit 原样透传。</param>
        explicit ConcurrencyLimiter(const ConcurrencyLimiterOptions& options)
            : RateLimiter(options.QueueLimit)
            , state(Memory::MakeShared<State>())
        {
            if (options.PermitLimit <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("PermitLimit");
            }
            state->available = options.PermitLimit;
            state->permitLimit = options.PermitLimit;
            state->successful = 0;
            state->failed = 0;
        }

        /// <summary>便捷构造：直接给出许可上限与排队上限，等价于先造 options 再委托。</summary>
        /// <param name="permitLimit">同时允许的最大许可数，必须 &gt; 0，否则抛 ArgumentOutOfRangeException。</param>
        /// <param name="queueLimit">排队上限，0 表示不限。</param>
        explicit ConcurrencyLimiter(Int32 permitLimit, SizeType queueLimit = 0)
            : ConcurrencyLimiter(ConcurrencyLimiterOptions(permitLimit, queueLimit))
        {}

        /// <summary>许可上限（即最大并发度）。</summary>
        /// <returns>构造时指定的 PermitLimit，之后不变；无锁读取。</returns>
        [[nodiscard]] Int32 PermitLimit() const noexcept
        {
            return state->permitLimit;
        }

        /// <summary>取并发限流器的统计快照（基类排队数 + 剩余许可 + 成功/失败计数）。</summary>
        /// <returns>各字段在同一把状态锁内读取，因此相互一致；排队数仍来自独立的队列锁。</returns>
        [[nodiscard]] RateLimiterStatistics GetStatistics() const override
        {
            RateLimiterStatistics statistics = RateLimiter::GetStatistics();
            std::lock_guard<std::mutex> lock(state->mutex);
            statistics.CurrentAvailablePermits = state->available;
            statistics.TotalSuccessfulLeases = state->successful;
            statistics.TotalFailedLeases = state->failed;
            return statistics;
        }

    protected:
        /// <summary>从剩余许可里扣减 permitCount；不足则记一次失败并返回 false（不等待、不抛配额异常）。</summary>
        /// <param name="permitCount">申请的许可个数；&lt;= 0 抛 ArgumentOutOfRangeException。</param>
        /// <param name="lease">成功时写入带归还回调的 PermitLease；失败时不动。</param>
        /// <returns>true 表示已扣减；false 表示剩余许可不足。限流器已释放时抛 ObjectDisposedException。</returns>
        /// <remarks>归还回调通过 SharedPointer 复制 state，因此租约即使晚于限流器析构也不会访问已释放内存。</remarks>
        [[nodiscard]] bool TryAcquireCore(Int32 permitCount,
                                          Memory::SharedPointer<RateLimitLease>& lease) override
        {
            if (permitCount <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("permitCount");
            }
            if (StoppingFlag())
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("ConcurrencyLimiter");
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (state->available < permitCount)
                {
                    ++state->failed;
                    return false;
                }
                state->available -= permitCount;
                ++state->successful;
            }

            Memory::SharedPointer<State> shared = state;
            lease = Memory::MakeShared<Implementation::PermitLease>(
                [shared](Int32 permits)
                {
                    {
                        std::lock_guard<std::mutex> lock(shared->mutex);
                        shared->available += permits;
                    }
                },
                permitCount);
            SignalQueue();
            return true;
        }

        /// <summary>轮询间隔：许可只会在租约释放时回补，因此固定 2 ms 轮询即可，无需按时间计算。</summary>
        /// <returns>固定 2 ms 的时间跨度。</returns>
        [[nodiscard]] Time::TimeSpan PollInterval() const override
        {
            // 许可只会在租约释放时回来，因此用固定间隔轮询即可
            return Time::TimeSpan::FromMilliseconds(2);
        }
    };

    // ========================================================================
    //  TokenBucketRateLimiter
    // ========================================================================
    /// <summary>类型 <c>TokenBucketRateLimiterOptions</c>：职责与用法见下列公开成员。</summary>
    struct TokenBucketRateLimiterOptions
    {
        /// <summary>桶容量上限，同时也是初始令牌数；必须 &gt; 0。</summary>
        Int32 TokenLimit;
        /// <summary>每个补充周期新增的令牌数；必须 &gt; 0。</summary>
        Int32 TokensPerPeriod;
        /// <summary>补充周期；构造选项时 &lt;= 0 会被替换成 1 秒，避免除零与无意义的无限补充。</summary>
        Time::TimeSpan ReplenishmentPeriod;
        /// <summary>排队上限，0 表示不限。</summary>
        SizeType QueueLimit;
        /// <summary>是否按时间自动补充令牌；false 时由调用方按自己的节奏调 Replenish()。</summary>
        bool AutoReplenishment;

        /// <summary>构造令牌桶选项；周期非正时兜底为 1 秒，其余参数原样保存（合法性在限流器构造时校验）。</summary>
        /// <param name="tokenLimit">桶容量与初始令牌数，默认 1。</param>
        /// <param name="tokensPerPeriod">每周期补充的令牌数，默认 1。</param>
        /// <param name="replenishmentPeriod">补充周期；为 0 或负数时改用 1 秒。</param>
        /// <param name="queueLimit">排队上限，0 表示不限。</param>
        /// <param name="autoReplenishment">true（默认）按时间自动补充。</param>
        explicit TokenBucketRateLimiterOptions(Int32 tokenLimit = 1, Int32 tokensPerPeriod = 1,
                                               Time::TimeSpan replenishmentPeriod = Time::TimeSpan(),
                                               SizeType queueLimit = 0,
                                               bool autoReplenishment = true) noexcept
            : TokenLimit(tokenLimit)
            , TokensPerPeriod(tokensPerPeriod)
            , ReplenishmentPeriod(replenishmentPeriod.Ticks() > 0 ? replenishmentPeriod
                                                                  : Time::TimeSpan::FromSeconds(1))
            , QueueLimit(queueLimit)
            , AutoReplenishment(autoReplenishment)
        {}
    };

    /// <summary>类型 <c>TokenBucketRateLimiter</c>：职责与用法见下列公开成员。</summary>
    class TokenBucketRateLimiter final : public RateLimiter
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保护令牌数与统计计数的互斥量。</summary>
            std::mutex mutex;
            /// <summary>当前桶内令牌数，范围 [0, tokenLimit]。</summary>
            Int32 tokens;
            /// <summary>桶容量上限，构造后不变。</summary>
            Int32 tokenLimit;
            /// <summary>每个周期补充的令牌数。</summary>
            Int32 tokensPerPeriod;
            /// <summary>补充周期（纳秒）；&lt;= 0 时视为不补充。</summary>
            std::chrono::nanoseconds period;
            /// <summary>是否按时间自动补充；false 时只有 Replenish() 能增加令牌。</summary>
            bool autoReplenishment;
            /// <summary>上一次补充的时刻（单调时钟），惰性补充据此计算经过了多少个完整周期。</summary>
            Implementation::RateLimitClock::time_point lastReplenish;
            /// <summary>累计成功授予次数。</summary>
            Int64 successful;
            /// <summary>累计因令牌不足而拒绝的次数。</summary>
            Int64 failed;
        };

        /// <summary>共享状态；租约的归还回调持有它的副本，保证限流器析构后回调仍安全。</summary>
        Memory::SharedPointer<State> state;

        /// <summary>惰性补充：把"上次补充到现在"经过的完整周期数一次性补齐</summary>
        /// <remarks>
        /// 调用方必须已持 state-&gt;mutex。补充量 = 完整周期数 × TokensPerPeriod，结果封顶 TokenLimit；
        /// 不足一个周期的零头不累计到下次（lastReplenish 只前进整数个周期）。AutoReplenishment 为 false 时直接返回。
        /// </remarks>
        void ReplenishLocked()
        {
            if (!state->autoReplenishment || state->period.count() <= 0)
            {
                return;
            }
            auto now = Implementation::Now();
            auto elapsed = now - state->lastReplenish;
            if (elapsed < state->period)
            {
                return;
            }
            Int64 periods = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count() /
                            state->period.count();
            if (periods <= 0)
            {
                return;
            }
            Int64 added = periods * state->tokensPerPeriod;
            Int64 updated = static_cast<Int64>(state->tokens) + added;
            state->tokens = static_cast<Int32>(updated > state->tokenLimit ? state->tokenLimit : updated);
            state->lastReplenish += state->period * periods;
        }

    public:
        /// <summary>按选项创建令牌桶：桶初始为满（TokenLimit 个令牌），补充基线时刻取构造时刻。</summary>
        /// <param name="options">选项；TokenLimit 或 TokensPerPeriod 非正时抛 ArgumentOutOfRangeException，周期已在选项构造里兜底。</param>
        explicit TokenBucketRateLimiter(const TokenBucketRateLimiterOptions& options)
            : RateLimiter(options.QueueLimit)
            , state(Memory::MakeShared<State>())
        {
            if (options.TokenLimit <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("TokenLimit");
            }
            if (options.TokensPerPeriod <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("TokensPerPeriod");
            }
            state->tokens = options.TokenLimit;
            state->tokenLimit = options.TokenLimit;
            state->tokensPerPeriod = options.TokensPerPeriod;
            state->period = Implementation::ToNanoseconds(options.ReplenishmentPeriod);
            state->autoReplenishment = options.AutoReplenishment;
            state->lastReplenish = Implementation::Now();
            state->successful = 0;
            state->failed = 0;
        }

        /// <summary>便捷构造：直接给出桶容量、每周期补充量与周期，等价于先造 options 再委托。</summary>
        /// <param name="tokenLimit">桶容量与初始令牌数，必须 &gt; 0。</param>
        /// <param name="tokensPerPeriod">每周期补充量，必须 &gt; 0。</param>
        /// <param name="period">补充周期；非正值由选项构造函数替换为 1 秒。</param>
        TokenBucketRateLimiter(Int32 tokenLimit, Int32 tokensPerPeriod, Time::TimeSpan period)
            : TokenBucketRateLimiter(TokenBucketRateLimiterOptions(tokenLimit, tokensPerPeriod, period))
        {}

        /// <summary>
        /// 手动补充：AutoReplenishment = false 时由调用方按自己的节奏调用，
        /// 每次补 TokensPerPeriod 个令牌（不超过桶容量）
        /// </summary>
        /// <remarks>
        /// 线程安全（内部加锁），补充后唤醒排队线程；与自动补充互不干扰——AutoReplenishment 为 true 时调用它同样有效。
        /// 每次调用只加一份 TokensPerPeriod，不按经过的时间折算（要按时间折算就依赖自动补充）。
        /// </remarks>
        void Replenish()
        {
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                Int64 updated = static_cast<Int64>(state->tokens) + state->tokensPerPeriod;
                state->tokens = static_cast<Int32>(updated > state->tokenLimit ? state->tokenLimit
                                                                               : updated);
                state->lastReplenish = Implementation::Now();
            }
            SignalQueue();
        }

        /// <summary>取令牌桶统计快照。</summary>
        /// <returns>CurrentAvailablePermits 为桶内令牌数，但不会触发惰性补充，因此可能比"此刻真实可用"偏少。</returns>
        [[nodiscard]] RateLimiterStatistics GetStatistics() const override
        {
            RateLimiterStatistics statistics = RateLimiter::GetStatistics();
            std::lock_guard<std::mutex> lock(state->mutex);
            statistics.CurrentAvailablePermits = state->tokens;
            statistics.TotalSuccessfulLeases = state->successful;
            statistics.TotalFailedLeases = state->failed;
            return statistics;
        }

    protected:
        /// <summary>先做惰性补充，再从桶里扣减令牌；令牌不足则记一次失败并返回 false。</summary>
        /// <param name="permitCount">申请的令牌数；&lt;= 0 抛 ArgumentOutOfRangeException。</param>
        /// <param name="lease">成功时写入 PermitLease；其归还回调把令牌加回桶内（封顶 TokenLimit）。</param>
        /// <returns>true 表示扣减成功；false 表示桶内令牌不足。已释放时抛 ObjectDisposedException。</returns>
        /// <remarks>归还的令牌同样受 TokenLimit 约束，因此晚归还不会让桶"超发"。</remarks>
        [[nodiscard]] bool TryAcquireCore(Int32 permitCount,
                                          Memory::SharedPointer<RateLimitLease>& lease) override
        {
            if (permitCount <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("permitCount");
            }
            if (StoppingFlag())
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("TokenBucketRateLimiter");
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                ReplenishLocked();
                if (state->tokens < permitCount)
                {
                    ++state->failed;
                    return false;
                }
                state->tokens -= permitCount;
                ++state->successful;
            }

            Memory::SharedPointer<State> shared = state;
            lease = Memory::MakeShared<Implementation::PermitLease>(
                [shared](Int32 permits)
                {
                    std::lock_guard<std::mutex> lock(shared->mutex);
                    Int64 updated = static_cast<Int64>(shared->tokens) + permits;
                    shared->tokens = static_cast<Int32>(updated > shared->tokenLimit ? shared->tokenLimit
                                                                                     : updated);
                },
                permitCount);
            SignalQueue();
            return true;
        }

        /// <summary>轮询间隔：等到下一个补充点再试，避免在桶空时无意义空转。</summary>
        /// <returns>距下次补充的毫秒数，夹在 [1, 1000] ms；已过补充点则返回 1 ms（下一次尝试会先做惰性补充）。</returns>
        /// <remarks>会临时持 state-&gt;mutex 读取 lastReplenish 与 period，但不修改状态。</remarks>
        [[nodiscard]] Time::TimeSpan PollInterval() const override
        {
            // 等到下一个补充点再试，避免无意义的空转
            std::lock_guard<std::mutex> lock(state->mutex);
            auto now = Implementation::Now();
            auto due = state->lastReplenish + state->period;
            if (due <= now)
            {
                return Time::TimeSpan::FromMilliseconds(1);
            }
            auto remaining = std::chrono::duration_cast<std::chrono::nanoseconds>(due - now).count();
            Int64 milliseconds = remaining / 1000000;
            if (milliseconds < 1)
            {
                milliseconds = 1;
            }
            if (milliseconds > 1000)
            {
                milliseconds = 1000;
            }
            return Time::TimeSpan::FromMilliseconds(milliseconds);
        }
    };

    // ========================================================================
    //  FixedWindowRateLimiter
    // ========================================================================
    /// <summary>类型 <c>FixedWindowRateLimiterOptions</c>：职责与用法见下列公开成员。</summary>
    struct FixedWindowRateLimiterOptions
    {
        /// <summary>每个固定窗口内允许的许可数；必须 &gt; 0。</summary>
        Int32 PermitLimit;
        /// <summary>窗口长度；构造选项时 &lt;= 0 会被替换成 1 分钟。</summary>
        Time::TimeSpan Window;
        /// <summary>排队上限，0 表示不限。</summary>
        SizeType QueueLimit;
        /// <summary>是否按时间自动推进窗口；false 时需调用 AdvanceWindow() 手动清零。</summary>
        bool AutoReplenishment;

        /// <summary>构造固定窗口选项；窗口非正时兜底为 1 分钟，其余参数原样保存。</summary>
        /// <param name="permitLimit">每个窗口内的许可数，默认 1。</param>
        /// <param name="window">窗口长度；为 0 或负数时改用 1 分钟。</param>
        /// <param name="queueLimit">排队上限，0 表示不限。</param>
        /// <param name="autoReplenishment">true（默认）按时间自动推进窗口。</param>
        explicit FixedWindowRateLimiterOptions(Int32 permitLimit = 1,
                                               Time::TimeSpan window = Time::TimeSpan(),
                                               SizeType queueLimit = 0,
                                               bool autoReplenishment = true) noexcept
            : PermitLimit(permitLimit)
            , Window(window.Ticks() > 0 ? window : Time::TimeSpan::FromMinutes(1))
            , QueueLimit(queueLimit)
            , AutoReplenishment(autoReplenishment)
        {}
    };

    /// <summary>类型 <c>FixedWindowRateLimiter</c>：职责与用法见下列公开成员。</summary>
    class FixedWindowRateLimiter final : public RateLimiter
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保护配额、窗口起点与统计计数的互斥量。</summary>
            std::mutex mutex;
            /// <summary>本窗口内剩余许可数，范围 [0, permitLimit]；窗口推进时重置为 permitLimit。</summary>
            Int32 remaining;
            /// <summary>每窗口许可上限，构造后不变。</summary>
            Int32 permitLimit;
            /// <summary>窗口长度（纳秒）；&lt;= 0 时视为不推进窗口。</summary>
            std::chrono::nanoseconds window;
            /// <summary>是否按时间自动推进窗口；false 时只有 AdvanceWindow() 能重置。</summary>
            bool autoReplenishment;
            /// <summary>当前窗口的起点（单调时钟），用于判断是否跨窗口。</summary>
            Implementation::RateLimitClock::time_point windowStart;
            /// <summary>累计成功授予次数。</summary>
            Int64 successful;
            /// <summary>累计因窗口配额耗尽而拒绝的次数。</summary>
            Int64 failed;
        };

        /// <summary>共享状态；租约的归还回调持有它的副本（尽管固定窗口的归还回调是空操作）。</summary>
        Memory::SharedPointer<State> state;

        /// <summary>若已跨过窗口边界，把窗口起点推进到当前窗口并重置剩余配额；未跨界时什么也不做。</summary>
        /// <remarks>
        /// 调用方必须已持 state-&gt;mutex。一次跳跃多个窗口时直接把起点推到位（不逐窗循环），
        /// 因此长时间空闲后第一次获取会看到满配额，而不是累积的欠账。
        /// </remarks>
        void AdvanceWindowLocked()
        {
            if (!state->autoReplenishment || state->window.count() <= 0)
            {
                return;
            }
            auto now = Implementation::Now();
            if (now - state->windowStart < state->window)
            {
                return;
            }
            Int64 windows = std::chrono::duration_cast<std::chrono::nanoseconds>(now - state->windowStart)
                                .count() /
                            state->window.count();
            state->windowStart += state->window * windows;
            state->remaining = state->permitLimit;
        }

    public:
        /// <summary>按选项创建固定窗口限流器：窗口从构造时刻开始计时，配额初始为满。</summary>
        /// <param name="options">选项；PermitLimit 非正时抛 ArgumentOutOfRangeException，窗口长度已在选项构造里兜底。</param>
        explicit FixedWindowRateLimiter(const FixedWindowRateLimiterOptions& options)
            : RateLimiter(options.QueueLimit)
            , state(Memory::MakeShared<State>())
        {
            if (options.PermitLimit <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("PermitLimit");
            }
            state->remaining = options.PermitLimit;
            state->permitLimit = options.PermitLimit;
            state->window = Implementation::ToNanoseconds(options.Window);
            state->autoReplenishment = options.AutoReplenishment;
            state->windowStart = Implementation::Now();
            state->successful = 0;
            state->failed = 0;
        }

        /// <summary>便捷构造：直接给出每窗口配额与窗口长度，等价于先造 options 再委托。</summary>
        /// <param name="permitLimit">每窗口许可数，必须 &gt; 0。</param>
        /// <param name="window">窗口长度；非正值由选项构造函数替换为 1 分钟。</param>
        FixedWindowRateLimiter(Int32 permitLimit, Time::TimeSpan window)
            : FixedWindowRateLimiter(FixedWindowRateLimiterOptions(permitLimit, window))
        {}

        /// <summary>手动推进窗口：AutoReplenishment = false 时由调用方驱动</summary>
        /// <remarks>线程安全；把剩余配额重置为 PermitLimit、窗口起点设为当前时刻，并唤醒排队线程。无条件执行，不判断是否真的跨界。</remarks>
        void AdvanceWindow()
        {
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->remaining = state->permitLimit;
                state->windowStart = Implementation::Now();
            }
            SignalQueue();
        }

        /// <summary>取固定窗口统计快照。</summary>
        /// <returns>CurrentAvailablePermits 为窗口内剩余配额；已跨界但尚未被获取路径推进时，它仍是旧窗口的值。</returns>
        [[nodiscard]] RateLimiterStatistics GetStatistics() const override
        {
            RateLimiterStatistics statistics = RateLimiter::GetStatistics();
            std::lock_guard<std::mutex> lock(state->mutex);
            statistics.CurrentAvailablePermits = state->remaining;
            statistics.TotalSuccessfulLeases = state->successful;
            statistics.TotalFailedLeases = state->failed;
            return statistics;
        }

    protected:
        /// <summary>先推进窗口，再从本窗口配额里扣减；配额不足则记一次失败并返回 false。</summary>
        /// <param name="permitCount">申请的许可数；&lt;= 0 抛 ArgumentOutOfRangeException。</param>
        /// <param name="lease">成功时写入 PermitLease；其归还回调是空操作（固定窗口按时间恢复，不按归还恢复）。</param>
        /// <returns>true 表示扣减成功；false 表示本窗口配额不足。已释放时抛 ObjectDisposedException。</returns>
        /// <remarks>与并发限流器不同，这里"提前归还"不会让配额回来，只能等下一个窗口——这是固定窗口算法的定义。</remarks>
        [[nodiscard]] bool TryAcquireCore(Int32 permitCount,
                                          Memory::SharedPointer<RateLimitLease>& lease) override
        {
            if (permitCount <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("permitCount");
            }
            if (StoppingFlag())
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("FixedWindowRateLimiter");
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                AdvanceWindowLocked();
                if (state->remaining < permitCount)
                {
                    ++state->failed;
                    return false;
                }
                state->remaining -= permitCount;
                ++state->successful;
            }

            Memory::SharedPointer<State> shared = state;
            lease = Memory::MakeShared<Implementation::PermitLease>(
                [shared](Int32 permits)
                {
                    // 固定窗口的许可是"用掉就没有"，归还只影响统计，不影响窗口内配额
                    (void)permits;
                    (void)shared;
                },
                permitCount);
            SignalQueue();
            return true;
        }

        /// <summary>轮询间隔：等到本轮窗口结束再试，避免在配额耗尽时无意义空转。</summary>
        /// <returns>距窗口结束的毫秒数，夹在 [1, 1000] ms；窗口已过期则返回 1 ms（下一次尝试会推进窗口）。</returns>
        [[nodiscard]] Time::TimeSpan PollInterval() const override
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            auto now = Implementation::Now();
            auto due = state->windowStart + state->window;
            if (due <= now)
            {
                return Time::TimeSpan::FromMilliseconds(1);
            }
            Int64 milliseconds =
                std::chrono::duration_cast<std::chrono::nanoseconds>(due - now).count() / 1000000;
            if (milliseconds < 1)
            {
                milliseconds = 1;
            }
            if (milliseconds > 1000)
            {
                milliseconds = 1000;
            }
            return Time::TimeSpan::FromMilliseconds(milliseconds);
        }
    };

    // ========================================================================
    //  SlidingWindowRateLimiter
    // ========================================================================
    /// <summary>类型 <c>SlidingWindowRateLimiterOptions</c>：职责与用法见下列公开成员。</summary>
    struct SlidingWindowRateLimiterOptions
    {
        /// <summary>整个窗口（所有段合计）允许的许可数；必须 &gt; 0。</summary>
        Int32 PermitLimit;
        /// <summary>窗口总长度；构造选项时 &lt;= 0 会被替换成 1 分钟。</summary>
        Time::TimeSpan Window;
        /// <summary>窗口划分的段数；必须 &gt; 0，每段时长 = Window / SegmentsPerWindow，段越多越平滑但状态越大。</summary>
        Int32 SegmentsPerWindow;
        /// <summary>排队上限，0 表示不限。</summary>
        SizeType QueueLimit;
        /// <summary>是否按时间自动滑动；false 时窗口不会前进（需外部驱动，当前无公开的推进接口）。</summary>
        bool AutoReplenishment;

        /// <summary>构造滑动窗口选项；窗口非正时兜底为 1 分钟，段数原样保存（合法性在限流器构造时校验）。</summary>
        /// <param name="permitLimit">整窗口许可总数，默认 1。</param>
        /// <param name="window">窗口总长度；为 0 或负数时改用 1 分钟。</param>
        /// <param name="segmentsPerWindow">段数，默认 2；必须 &gt; 0。</param>
        /// <param name="queueLimit">排队上限，0 表示不限。</param>
        /// <param name="autoReplenishment">true（默认）按时间自动滑动。</param>
        explicit SlidingWindowRateLimiterOptions(Int32 permitLimit = 1,
                                                 Time::TimeSpan window = Time::TimeSpan(),
                                                 Int32 segmentsPerWindow = 2,
                                                 SizeType queueLimit = 0,
                                                 bool autoReplenishment = true) noexcept
            : PermitLimit(permitLimit)
            , Window(window.Ticks() > 0 ? window : Time::TimeSpan::FromMinutes(1))
            , SegmentsPerWindow(segmentsPerWindow)
            , QueueLimit(queueLimit)
            , AutoReplenishment(autoReplenishment)
        {}
    };

    /// <summary>滑动窗口：把窗口切成 N 段，每段到期后归还该段的配额</summary>
    class SlidingWindowRateLimiter final : public RateLimiter
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保护配额数组（usedPerSegment）与统计计数的互斥量。</summary>
            std::mutex mutex;
            Collections::List<Int32> usedPerSegment;    ///< 每段已用配额
            /// <summary>整窗口许可总数，构造后不变。</summary>
            Int32 permitLimit;
            /// <summary>段数，等于 usedPerSegment 的长度；构造后不变。</summary>
            Int32 segments;
            /// <summary>每段时长（纳秒）= Window / 段数；&lt;= 0 时不会推进。</summary>
            std::chrono::nanoseconds segmentDuration;
            /// <summary>是否按时间自动滑动；false 时段永不过期，配额只在构造时有效。</summary>
            bool autoReplenishment;
            /// <summary>当前时间段（队尾那一段）的起点，用于计算已滑过多少段。</summary>
            Implementation::RateLimitClock::time_point currentSegmentStart;
            /// <summary>累计成功授予次数。</summary>
            Int64 successful;
            /// <summary>累计因窗口内配额耗尽而拒绝的次数。</summary>
            Int64 failed;
        };

        /// <summary>共享状态；租约的归还回调持有它的副本（滑动窗口的归还回调是空操作）。</summary>
        Memory::SharedPointer<State> state;

        /// <summary>推进到当前时间段，并把已经滑出窗口的段清零</summary>
        /// <remarks>
        /// 调用方必须已持 state-&gt;mutex。滑过 1 段以上时逐段环形淘汰：队首（最老那段）删除、队尾补 0；
        /// 若一次滑过整窗口以上，则直接把所有段清零并一次跳到位。AutoReplenishment 为 false 时直接返回。
        /// </remarks>
        void AdvanceSegmentsLocked()
        {
            if (!state->autoReplenishment)
            {
                return;
            }
            auto now = Implementation::Now();
            auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(now -
                                                                               state->currentSegmentStart)
                               .count();
            if (elapsed < state->segmentDuration.count())
            {
                return;
            }
            Int64 advanced = elapsed / state->segmentDuration.count();
            if (advanced >= state->segments)
            {
                const SizeType segmentCount = state->usedPerSegment.Count();
                for (SizeType i = 0; i < segmentCount; ++i)
                {
                    state->usedPerSegment[i] = 0;
                }
                state->currentSegmentStart += state->segmentDuration * advanced;
                return;
            }
            for (Int64 step = 0; step < advanced; ++step)
            {
                // 环形推进：把最老的段移到队尾并清零
                Int32 recycled = state->usedPerSegment[0];
                (void)recycled;
                state->usedPerSegment.Erase(state->usedPerSegment.Begin());
                state->usedPerSegment.PushBack(0);
            }
            state->currentSegmentStart += state->segmentDuration * advanced;
        }

        /// <summary>窗口内剩余可用配额 = PermitLimit 减去各段已用之和。</summary>
        /// <returns>剩余配额，正常情况下落在 [0, PermitLimit]；调用方必须已持 state-&gt;mutex。</returns>
        /// <remarks>复杂度 O(段数)，段数由构造参数决定，通常为个位数。</remarks>
        [[nodiscard]] Int32 AvailableLocked() const
        {
            Int32 used = 0;
            for (SizeType i = 0; i < state->usedPerSegment.Count(); ++i)
            {
                used += state->usedPerSegment[i];
            }
            return state->permitLimit - used;
        }

    public:
        /// <summary>按选项创建滑动窗口限流器：段数组全零（配额满），当前段从构造时刻开始。</summary>
        /// <param name="options">选项；PermitLimit 或 SegmentsPerWindow 非正时抛 ArgumentOutOfRangeException。</param>
        explicit SlidingWindowRateLimiter(const SlidingWindowRateLimiterOptions& options)
            : RateLimiter(options.QueueLimit)
            , state(Memory::MakeShared<State>())
        {
            if (options.PermitLimit <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("PermitLimit");
            }
            if (options.SegmentsPerWindow <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("SegmentsPerWindow");
            }
            state->permitLimit = options.PermitLimit;
            state->segments = options.SegmentsPerWindow;
            state->segmentDuration = Implementation::ToNanoseconds(options.Window) / state->segments;
            state->autoReplenishment = options.AutoReplenishment;
            state->currentSegmentStart = Implementation::Now();
            state->successful = 0;
            state->failed = 0;
            for (Int32 i = 0; i < state->segments; ++i)
            {
                state->usedPerSegment.PushBack(0);
            }
        }

        /// <summary>便捷构造：直接给出整窗口配额、窗口长度与段数，等价于先造 options 再委托。</summary>
        /// <param name="permitLimit">整窗口许可总数，必须 &gt; 0。</param>
        /// <param name="window">窗口总长度；非正值由选项构造函数替换为 1 分钟。</param>
        /// <param name="segments">段数，默认 2；必须 &gt; 0，否则构造时抛 ArgumentOutOfRangeException。</param>
        SlidingWindowRateLimiter(Int32 permitLimit, Time::TimeSpan window, Int32 segments = 2)
            : SlidingWindowRateLimiter(SlidingWindowRateLimiterOptions(permitLimit, window, segments))
        {}

        /// <summary>取滑动窗口统计快照。</summary>
        /// <returns>CurrentAvailablePermits 为各段配额之和的余额；读取时不推进段，因此可能比"此刻真实可用"偏少。</returns>
        [[nodiscard]] RateLimiterStatistics GetStatistics() const override
        {
            RateLimiterStatistics statistics = RateLimiter::GetStatistics();
            std::lock_guard<std::mutex> lock(state->mutex);
            statistics.CurrentAvailablePermits = AvailableLocked();
            statistics.TotalSuccessfulLeases = state->successful;
            statistics.TotalFailedLeases = state->failed;
            return statistics;
        }

    protected:
        /// <summary>先推进段，再从整窗口余额里扣减，并把用量记到当前段（队尾）。</summary>
        /// <param name="permitCount">申请的许可数；&lt;= 0 抛 ArgumentOutOfRangeException。</param>
        /// <param name="lease">成功时写入 PermitLease；其归还回调是空操作（配额按时间段过期，不按归还恢复）。</param>
        /// <returns>true 表示扣减成功；false 表示当前窗口余额不足。已释放时抛 ObjectDisposedException。</returns>
        /// <remarks>单次申请的许可全部记在同一段里，因此"大请求"会集中在申请时刻所在的段，过期时一起释放。</remarks>
        [[nodiscard]] bool TryAcquireCore(Int32 permitCount,
                                          Memory::SharedPointer<RateLimitLease>& lease) override
        {
            if (permitCount <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("permitCount");
            }
            if (StoppingFlag())
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("SlidingWindowRateLimiter");
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                AdvanceSegmentsLocked();
                if (AvailableLocked() < permitCount)
                {
                    ++state->failed;
                    return false;
                }
                // 记在当前段（队尾）
                state->usedPerSegment[state->usedPerSegment.Count() - 1] += permitCount;
                ++state->successful;
            }

            Memory::SharedPointer<State> shared = state;
            lease = Memory::MakeShared<Implementation::PermitLease>(
                [shared](Int32 permits)
                {
                    (void)permits;
                    (void)shared;   // 滑动窗口按时间回收，不按归还回收
                },
                permitCount);
            SignalQueue();
            return true;
        }

        /// <summary>轮询间隔：等到当前段结束再试，届时有旧段过期、余额可能回升。</summary>
        /// <returns>距当前段结束的毫秒数，夹在 [1, 1000] ms；段已过期则返回 1 ms（下一次尝试会先推进段）。</returns>
        [[nodiscard]] Time::TimeSpan PollInterval() const override
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            auto due = state->currentSegmentStart + state->segmentDuration;
            auto now = Implementation::Now();
            if (due <= now)
            {
                return Time::TimeSpan::FromMilliseconds(1);
            }
            Int64 milliseconds =
                std::chrono::duration_cast<std::chrono::nanoseconds>(due - now).count() / 1000000;
            if (milliseconds < 1)
            {
                milliseconds = 1;
            }
            if (milliseconds > 1000)
            {
                milliseconds = 1000;
            }
            return Time::TimeSpan::FromMilliseconds(milliseconds);
        }
    };
}  // namespace ASL::Threading
