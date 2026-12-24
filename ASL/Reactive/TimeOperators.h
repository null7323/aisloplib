#pragma once

// ============================================================================
//  ASL/Reactive/TimeOperators.h
//  时间相关操作符（节流 / 防抖 / 延迟 / 采样 / 超时 / 重试 / 回放 / 时间戳）
//
//  为什么需要虚拟时间
//  --------------------------------------------------------------------------
//  Observable.h 与 Operators.h 全是同步组合子：值在 OnNext 调用栈里直接往下游
//  走，没有调度器、没有定时器。一旦引入"等 100 毫秒再看"这类语义，测试就必须
//  依赖真实时钟与 sleep，结果是既慢又不稳定。本头因此把时间抽象成可注入的
//  <c>VirtualTimeScheduler</c>：
//
//    * 调度器只有一个整数时钟 <c>NowMs()</c>，**没有任何线程**，也不会读系统时钟；
//    * 只有显式调用 <c>AdvanceBy</c> / <c>RunUntilIdle</c> 时间才会前进，
//      因此"t=0 推 1、t=50 推 2"这种用例可以逐毫秒精确断言；
//    * 所有定时行为（窗口关闭、防抖到期、延迟转发、周期采样、超时判定、
//      重试退避）都表现为"向调度器登记一个到期时间"，没有隐藏的计时来源。
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    Throttle            → 本例的 ThrottleSource（窗口内只放行第一个）
//    Throttle(TimeSpan)  → Rx.NET 的 Throttle 是"取窗口内最后一个"，
//                          本例刻意采用更直观的"首个放行"语义，见类注释
//    Sample / Delay / Timeout / Retry / Replay / Timestamp 语义与 Rx.NET 同名操作符一致
//
//  线程与生命周期契约
//  --------------------------------------------------------------------------
//  * 全部组件单线程、非线程安全：同一个调度器只允许一个线程推进，Subject
//    的 OnNext 与 AdvanceBy 不允许并发；
//  * <c>VirtualTimeScheduler</c> 必须比挂在它上面的订阅活得久；订阅句柄
//    （<c>Subscription</c>）必须在下游观察者退订之后、调度器销毁之前释放；
//  * 退订后残留的定时项不会回调业务代码：定时动作只持有一张"存活票据"，
//    退订时票据被置为失效，动作到期后变成空操作（见 <c>TimeDetail::Ticket</c>）；
//  * 除容器分配外不抛异常：构造函数把负的时长参数夹到 0，非法参数不会变成
//    运行期异常，只会退化成语义上最接近的行为（详见各操作符注释）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "Observable.h"

#include <utility>

namespace ASL::Reactive
{
    // ========================================================================
    //  Timestamped<T>
    // ========================================================================
    /// <summary>把元素值与其"被观察到时的虚拟时刻"打包成一个可拷贝的小结构。</summary>
    /// <typeparam name="T">被包装的元素类型，必须可默认构造且可拷贝。</typeparam>
    /// <remarks>
    /// 时刻单位是毫秒，取值来自注入的 <c>VirtualTimeScheduler::NowMs()</c>，
    /// 而不是系统时钟；因此同一段用例重复执行会得到完全相同的时间戳。
    /// 没有调度器就没有可比较的时间轴，所以 <c>TimeOperators::Timestamp</c>
    /// 要求调用方显式传入调度器，不提供"用系统时钟兜底"的重载。
    /// </remarks>
    template <typename T>
    struct Timestamped
    {
        /// <summary>原始元素值；默认初始化为 <c>T{}</c>，便于放进列表或数组。</summary>
        T Value{};
        /// <summary>该值到达时间戳操作符时调度器的读数，单位毫秒。</summary>
        Int64 TimestampMs = 0;
    };

    // ========================================================================
    //  VirtualTimeScheduler —— 手动推进的虚拟时钟 + 定时任务队列
    // ========================================================================
    /// <summary>可手动推进的虚拟时钟：登记到期回调，由调用方决定时间何时前进。</summary>
    /// <remarks>
    /// <para>
    /// 时间语义：时钟是单个 <c>Int64</c> 毫秒计数，只有 <c>AdvanceBy</c> 与
    /// <c>RunUntilIdle</c> 会修改它；<c>Schedule(delay, action)</c> 的到期时间是
    /// <c>NowMs() + delay</c>，<c>delay</c> 为负时按 0 处理（即"当前这一轮"）。
    /// </para>
    /// <para>
    /// 确定性顺序：所有待办项按 (到期时间, 登记序号) 升序执行，登记序号单调
    /// 递增，因此同一时刻登记的多个项严格按登记顺序（FIFO）执行，不依赖容器
    /// 布局或堆实现。
    /// </para>
    /// <para>
    /// 重入语义：回调执行期间可以继续 <c>Schedule</c> / <c>Cancel</c>。若新登记
    /// 项的到期时间不晚于"本轮推进的目标时刻"，它会在本次
    /// <c>AdvanceBy</c> / <c>RunUntilIdle</c> 内继续被取出执行；这既是定时器
    /// 自我续期的实现方式（采样、周期重试），也意味着回调里 <c>Schedule(0, …)</c>
    /// 会立即在同一轮内递归执行——需要"下一轮"语义时请给正的延迟。
    /// </para>
    /// <para>
    /// 句柄契约：<c>Schedule</c> 返回的句柄在 <c>Clear</c> 之后不会被复用
    /// （编号继续单调递增），因此陈旧的句柄不会误取消新任务；
    /// <c>Cancel</c> 对不存在或已执行的句柄返回 false。
    /// </para>
    /// </remarks>
    class VirtualTimeScheduler final
    {
    private:
        /// <summary>一个待办项：句柄用于取消，序号保证同刻 FIFO。</summary>
        struct Item
        {
            /// <summary>调用方持有的取消句柄。</summary>
            UInt64 handle = 0;
            /// <summary>绝对到期时刻，单位毫秒。</summary>
            Int64 dueMs = 0;
            /// <summary>登记序号，用于同刻时的稳定排序。</summary>
            UInt64 sequence = 0;
            /// <summary>到期后执行的闭包；执行前先从队列摘除。</summary>
            Delegate<void()> action;
        };

        /// <summary>"不设上限"的到期时刻，用于 <c>RunUntilIdle</c>。</summary>
        static constexpr Int64 NoDeadline = 0x7FFFFFFFFFFFFFFFLL;

        /// <summary>当前虚拟时刻，单位毫秒，单调不减。</summary>
        Int64 nowMs = 0;
        /// <summary>下一个句柄编号，只增不减。</summary>
        UInt64 nextHandle = 1;
        /// <summary>下一个登记序号，只增不减。</summary>
        UInt64 nextSequence = 1;
        /// <summary>待办队列；顺序不保证，取出时线性扫描最小项。</summary>
        Collections::List<Item> items;

        /// <summary>找出到期时间不晚于 <paramref name="limitMs"/> 的最优项下标，无则 -1。</summary>
        /// <param name="limitMs">本轮推进允许执行的最后时刻（含）。</param>
        /// <returns>最优项在队列中的下标；没有可执行项时返回 -1。</returns>
        [[nodiscard]] Int32 NextDueIndex(Int64 limitMs) const
        {
            Int32 best = -1;
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                const Item& candidate = items[i];
                if (candidate.dueMs > limitMs)
                {
                    continue;
                }
                if (best < 0)
                {
                    best = static_cast<Int32>(i);
                    continue;
                }
                const Item& current = items[static_cast<SizeType>(best)];
                if (candidate.dueMs < current.dueMs ||
                    (candidate.dueMs == current.dueMs && candidate.sequence < current.sequence))
                {
                    best = static_cast<Int32>(i);
                }
            }
            return best;
        }

        /// <summary>取出一项并执行；执行前先把时钟推到该项的到期时刻。</summary>
        /// <param name="limitMs">允许执行的最后时刻（含）。</param>
        /// <returns>真的执行了一项返回 true；没有可执行项返回 false。</returns>
        /// <remarks>
        /// 闭包在出队后的局部 <c>Item</c> 里执行，因此回调里即使
        /// <c>Clear()</c> 或继续 <c>Cancel</c> 也不会让正在执行的闭包提前析构。
        /// </remarks>
        bool RunOne(Int64 limitMs)
        {
            const Int32 index = NextDueIndex(limitMs);
            if (index < 0)
            {
                return false;
            }
            Item item = std::move(items[static_cast<SizeType>(index)]);
            items.RemoveAt(index);
            if (item.dueMs > nowMs)
            {
                nowMs = item.dueMs;
            }
            if (item.action)
            {
                item.action();
            }
            return true;
        }

    public:
        /// <summary>构造一个停在 t=0、队列为空的调度器。</summary>
        VirtualTimeScheduler() = default;

        /// <summary>构造 <c>VirtualTimeScheduler</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const VirtualTimeScheduler&amp;</c>。</param>
        VirtualTimeScheduler(const VirtualTimeScheduler&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const VirtualTimeScheduler&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        VirtualTimeScheduler& operator=(const VirtualTimeScheduler&) = delete;

        /// <summary>当前虚拟时刻，单位毫秒；初始为 0，只会因推进而增大。</summary>
        /// <returns>单调不减的毫秒计数。</returns>
        [[nodiscard]] Int64 NowMs() const noexcept { return nowMs; }

        /// <summary>登记一个在 <paramref name="delayMs"/> 之后执行的回调。</summary>
        /// <param name="delayMs">相对当前时刻的延迟，单位毫秒；负值按 0 处理。</param>
        /// <param name="action">到期时执行的闭包；空闭包也会占位并计入执行数。</param>
        /// <returns>取消句柄，可交给 <c>Cancel</c>；句柄不会重复。</returns>
        /// <remarks>
        /// 只登记不执行：时间不会自己前进，必须由调用方推进。到期时刻相同
        /// 的项按登记顺序执行，因此"同一毫秒内的多步操作"完全可预测。
        /// </remarks>
        UInt64 Schedule(Int64 delayMs, Delegate<void()> action)
        {
            Item item;
            item.handle = nextHandle++;
            item.dueMs = nowMs + (delayMs < 0 ? 0 : delayMs);
            item.sequence = nextSequence++;
            item.action = std::move(action);
            items.PushBack(std::move(item));
            return item.handle;
        }

        /// <summary>撤销一个尚未执行的登记项。</summary>
        /// <param name="handle"><c>Schedule</c> 返回的句柄。</param>
        /// <returns>撤销成功返回 true；句柄不存在或已执行返回 false。</returns>
        /// <remarks>
        /// 可以安全地在任何回调里调用；撤销会立刻释放闭包捕获的资源。
        /// </remarks>
        bool Cancel(UInt64 handle)
        {
            if (handle == 0)
            {
                return false;
            }
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (items[i].handle == handle)
                {
                    items.RemoveAt(static_cast<Int32>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>把时钟向前推进，并按到期顺序执行期间到期的全部项。</summary>
        /// <param name="deltaMs">推进的毫秒数；负值按 0 处理（等价于只执行当前到期项）。</param>
        /// <returns>本轮实际执行的回调个数（含回调里新登记且已到期的项）。</returns>
        /// <remarks>
        /// <para>
        /// 目标的到期时间严格大于 <c>now + deltaMs</c> 的项会被留下；本轮结束时
        /// 时钟一定停在 <c>now + deltaMs</c>，即使中途没有执行任何项。
        /// </para>
        /// <para>
        /// 执行回调期间时钟停在该项的到期时刻，因此回调里 <c>NowMs()</c> 读到的是
        /// "这一段被推进到的时间"，而不是推进结束时间——时间戳、采样都能据此对齐。
        /// </para>
        /// </remarks>
        SizeType AdvanceBy(Int64 deltaMs)
        {
            if (deltaMs < 0)
            {
                deltaMs = 0;
            }
            const Int64 target = nowMs + deltaMs;
            SizeType executed = 0;
            while (RunOne(target))
            {
                ++executed;
            }
            nowMs = target;
            return executed;
        }

        /// <summary>连续推进直到队列为空，用于"把定时行为一次性跑完"的测试。</summary>
        /// <param name="maxSteps">最多执行的回调个数，防止自我续期的定时器造成死循环。</param>
        /// <returns>实际执行的回调个数；达到 <paramref name="maxSteps"/> 时提前返回。</returns>
        /// <remarks>
        /// 每次执行后都检查步数上限，因此上限是"执行次数"而不是"时间跨度"。
        /// 返回时队列可能仍有剩余项（被上限截断），可以用 <c>PendingCount</c> 判断。
        /// </remarks>
        SizeType RunUntilIdle(SizeType maxSteps = 100000)
        {
            SizeType executed = 0;
            while (executed < maxSteps && !items.IsEmpty())
            {
                if (!RunOne(NoDeadline))
                {
                    break;
                }
                ++executed;
            }
            return executed;
        }

        /// <summary>尚未执行的登记项数量。</summary>
        /// <returns>队列长度；已取消或已执行的项不计入。</returns>
        [[nodiscard]] SizeType PendingCount() const noexcept { return items.Count(); }

        /// <summary>丢弃全部待办项并把时钟归零，用于复用同一个调度器跑下一段用例。</summary>
        /// <remarks>
        /// 被丢弃的闭包在调用内析构，它们捕获的订阅状态随之释放；已经发出的句柄
        /// 全部失效。句柄与序号计数**不**归零，避免旧句柄误伤新登记项。
        /// </remarks>
        void Clear()
        {
            items.Clear();
            nowMs = 0;
        }
    };

    // ========================================================================
    //  TimeDetail —— 时间操作符内部共用的存活票据
    // ========================================================================
    namespace TimeDetail
    {
        /// <summary>定时回调与订阅状态之间的"存活票据"。</summary>
        /// <remarks>
        /// 调度器里的闭包只捕获票据与一个裸指针，不持有观察者状态的强引用，
        /// 因此不会出现"状态持有自己的 shared_ptr"这种自引用环。退订时
        /// <c>Expire</c> 把票据置为失效并撤销尚未执行的定时项；万一某个定时项
        /// 仍被执行（例如已经在执行中），闭包看到失效票据就直接返回，
        /// 不会触碰已析构的状态对象。
        /// </remarks>
        struct Ticket
        {
            /// <summary>状态对象是否还活着；失效后定时闭包一律变成空操作。</summary>
            bool alive = true;
            /// <summary>当前挂着的单次定时项句柄，0 表示没有。</summary>
            UInt64 timer = 0;
            /// <summary>票据所属的调度器；为 nullptr 时不会尝试撤销定时项。</summary>
            VirtualTimeScheduler* scheduler = nullptr;

            /// <summary>撤销尚未执行的定时项，但保持票据有效。</summary>
            void CancelTimer()
            {
                if (scheduler != nullptr && timer != 0)
                {
                    scheduler->Cancel(timer);
                    timer = 0;
                }
            }

            /// <summary>标记状态对象已失效，并撤销它的定时项。</summary>
            void Expire()
            {
                alive = false;
                CancelTimer();
            }
        };

        /// <summary>为某个调度器创建一张有效票据。</summary>
        /// <param name="scheduler">票据绑定的虚拟时钟。</param>
        /// <returns>持有该调度器指针的新票据。</returns>
        [[nodiscard]] inline Memory::SharedPointer<Ticket> MakeTicket(VirtualTimeScheduler& scheduler)
        {
            Memory::SharedPointer<Ticket> ticket = Memory::MakeShared<Ticket>();
            ticket->scheduler = &scheduler;
            return ticket;
        }
    }  // namespace TimeDetail

    // ========================================================================
    //  ThrottleSource<T> —— 节流：窗口内只放行第一个
    // ========================================================================
    /// <summary>节流操作符：放行一个元素后开一个 <c>windowMs</c> 宽的窗口，窗口内的元素全部丢弃。</summary>
    /// <typeparam name="T">元素类型，必须可拷贝。</typeparam>
    /// <remarks>
    /// <para>
    /// 时间语义：第一个元素到达时**立即**向下游转发（不等待、不缓冲），随后向
    /// 调度器登记 <c>windowMs</c> 的到期项；该项到期后窗口关闭，下一个元素才能
    /// 通过。因此 t=0/50/120/130 推 1/2/3/4（窗口 100）时，1 通过并开窗
    /// [0,100)，2 落在窗口内被丢弃，3 在窗口关闭后通过并开窗 [120,220)，
    /// 4 再次被丢弃 —— 下游收到 1、3。
    /// </para>
    /// <para>
    /// 订阅时机：每次 <c>Subscribe</c> 都创建独立的窗口状态，因此同一个
    /// <c>ThrottleSource</c> 可以同时被多个观察者订阅且互不干扰。
    /// </para>
    /// <para>
    /// 退订时机：退订时窗口状态被标记失效并撤销未到期的定时项；此后上游再推值
    /// 也不会回调下游。若下游在 <c>OnNext</c> 里退订，本次回调之后不会再开窗。
    /// </para>
    /// <para>
    /// 失败语义：错误与完成都立即透传并关闭窗口；完成后不再接受元素。
    /// <c>windowMs</c> 为负时按 0 处理（窗口立即关闭，退化为直通）。
    /// </para>
    /// </remarks>
    template <typename T>
    class ThrottleSource final : public IObservable<T>
    {
    private:
        /// <summary>上游流；调用方必须保证它比本对象活得久。</summary>
        IObservable<T>& source;
        /// <summary>驱动窗口的虚拟时钟；必须比订阅活得久。</summary>
        VirtualTimeScheduler& scheduler;
        /// <summary>窗口宽度，单位毫秒，已夹到非负。</summary>
        Int64 windowMs;

    public:
        /// <summary>构造节流操作符。</summary>
        /// <param name="sourceStream">上游流，按引用持有，不参与生命周期管理。</param>
        /// <param name="timeScheduler">虚拟时钟，窗口到期由它推进。</param>
        /// <param name="window">窗口宽度，单位毫秒；负值按 0 处理。</param>
        ThrottleSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 window)
            : source(sourceStream)
            , scheduler(timeScheduler)
            , windowMs(window < 0 ? 0 : window)
        {}

        /// <summary>创建节流操作符的工厂，返回类型与 <c>Operators</c> 的其它组合子一致。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟。</param>
        /// <param name="window">窗口宽度，单位毫秒。</param>
        /// <returns>新的可观察对象，由调用方持有。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(
            IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 window)
        {
            return Memory::MakeUnique<ThrottleSource<T>>(sourceStream, timeScheduler, window);
        }

        /// <summary>订阅上游并安装节流窗口。</summary>
        /// <param name="observer">下游观察者；由调用方保证其寿命覆盖订阅期。</param>
        /// <returns>订阅句柄，析构即退订并撤销待到期窗口。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            struct Gate final : public IObserver<T>
            {
                /// <summary>下游观察者，节流通过时直接转发。</summary>
                IObserver<T>& downstream;
                /// <summary>窗口计时使用的虚拟时钟。</summary>
                VirtualTimeScheduler& scheduler;
                /// <summary>窗口宽度，单位毫秒。</summary>
                Int64 windowMs;
                /// <summary>存活票据；失效后一切回调都变成空操作。</summary>
                Memory::SharedPointer<TimeDetail::Ticket> ticket;
                /// <summary>自我强引用：回调期间下游退订也不会析构本对象。</summary>
                /// <remarks>
                /// 下游完全可以在 <c>OnNext</c> 里退订自己，退订会把订阅句柄持有的
                /// 唯一引用释放掉。若没有这层自引用，本对象会在回调栈上被析构，
                /// 回调返回后继续访问成员就是悬空读。自引用由退订路径断开，
                /// 因此不会变成永久泄漏。
                /// </remarks>
                Memory::SharedPointer<Gate> self;
                /// <summary>窗口是否打开（打开期间的元素被丢弃）。</summary>
                bool windowOpen = false;
                /// <summary>是否已经进入终态（完成或出错）。</summary>
                bool finished = false;

                /// <summary>绑定下游与时钟；票据在构造时建立，避免回调期空指针。</summary>
                Gate(IObserver<T>& target, VirtualTimeScheduler& timeScheduler, Int64 window)
                    : downstream(target)
                    , scheduler(timeScheduler)
                    , windowMs(window)
                    , ticket(TimeDetail::MakeTicket(timeScheduler))
                {}

                /// <summary>析构即让票据失效，撤销未执行的窗口定时项。</summary>
                ~Gate() override { ticket->Expire(); }

                /// <summary>退订时调用：置终态并撤销窗口定时项，不触碰下游。</summary>
                void Dispose()
                {
                    finished = true;
                    ticket->Expire();
                }

                /// <summary>立即转发元素并开启一个新窗口。</summary>
                /// <param name="value">上游元素。</param>
                void OnNext(const T& value) override
                {
                    const Memory::SharedPointer<Gate> keepAlive = self;
                    if (!keepAlive || finished || !ticket->alive || windowOpen)
                    {
                        return;
                    }
                    downstream.OnNext(value);
                    // 下游可能在 OnNext 里退订，此时不该再往调度器里塞东西
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    windowOpen = true;
                    Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                    local->CancelTimer();
                    local->timer = scheduler.Schedule(windowMs, [this, local]() {
                        local->timer = 0;
                        if (local->alive)
                        {
                            windowOpen = false;
                        }
                    });
                }

                /// <summary>透传错误并终止，同时撤销窗口定时项。</summary>
                /// <param name="error">上游异常。</param>
                void OnError(const Runtime::Exception& error) override
                {
                    if (finished)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    downstream.OnError(error);
                }

                /// <summary>透传完成并终止，同时撤销窗口定时项。</summary>
                void OnCompleted() override
                {
                    if (finished)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    downstream.OnCompleted();
                }
            };

            Memory::SharedPointer<Gate> gate = Memory::MakeShared<Gate>(observer, scheduler, windowMs);
            gate->self = gate;
            Memory::SharedPointer<Subscription> link =
                Memory::MakeShared<Subscription>(source.Subscribe(*gate));
            return Subscription([gate, link]() {
                gate->Dispose();
                link->Unsubscribe();
                // 断开自引用：放在回调之外，避免在成员函数里析构自身
                Memory::SharedPointer<Gate> release = std::move(gate->self);
                (void)release;
            });
        }
    };

    // ========================================================================
    //  DebounceSource<T> —— 防抖：静默 periodMs 之后才放行最后一个
    // ========================================================================
    /// <summary>防抖操作符：每次新元素都重置计时器，静默满 <c>periodMs</c> 才转发最新值。</summary>
    /// <typeparam name="T">元素类型，必须可默认构造且可拷贝。</typeparam>
    /// <remarks>
    /// <para>
    /// 时间语义：元素到达时只记录下来（不转发）并向调度器登记
    /// <c>periodMs</c> 的到期项；期间若来了新元素，旧到期项被撤销、重新计时。
    /// 到期项真正执行时才把"最新的那一个"转发出去，因此快速连续的值只留最后一个。
    /// 例如 t=0/50/120 推 1/2/3（周期 100）时，计时器依次被重置到 100/150/220，
    /// 只有 t=220 的那次到期生效，下游收到 3。
    /// </para>
    /// <para>
    /// 终止语义：源 <c>OnCompleted</c> 时若有未决值，**立即**转发该值再转发完成，
    /// 不等待剩余静默期（与 .NET 的 Throttle/Debounce 一致），随后撤销定时项；
    /// 源 <c>OnError</c> 则丢弃未决值直接透传错误。
    /// </para>
    /// <para>
    /// 退订时机：退订会撤销未到期的定时项并让状态失效，未决值随之丢弃。
    /// <c>periodMs</c> 为负时按 0 处理（等价于直通，但通过定时项执行，
    /// 仍需要一次时间推进才会发出）。
    /// </para>
    /// </remarks>
    template <typename T>
    class DebounceSource final : public IObservable<T>
    {
    private:
        /// <summary>上游流；按引用持有。</summary>
        IObservable<T>& source;
        /// <summary>虚拟时钟。</summary>
        VirtualTimeScheduler& scheduler;
        /// <summary>静默期长度，单位毫秒，已夹到非负。</summary>
        Int64 periodMs;

    public:
        /// <summary>构造防抖操作符。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟，决定静默期何时结束。</param>
        /// <param name="period">静默期长度，单位毫秒；负值按 0 处理。</param>
        DebounceSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 period)
            : source(sourceStream)
            , scheduler(timeScheduler)
            , periodMs(period < 0 ? 0 : period)
        {}

        /// <summary>创建防抖操作符的工厂。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟。</param>
        /// <param name="period">静默期长度，单位毫秒。</param>
        /// <returns>新的可观察对象。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(
            IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 period)
        {
            return Memory::MakeUnique<DebounceSource<T>>(sourceStream, timeScheduler, period);
        }

        /// <summary>订阅上游并安装防抖计时器。</summary>
        /// <param name="observer">下游观察者。</param>
        /// <returns>订阅句柄，析构即撤销未到期的定时项。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            struct Gate final : public IObserver<T>
            {
                /// <summary>下游观察者。</summary>
                IObserver<T>& downstream;
                /// <summary>虚拟时钟。</summary>
                VirtualTimeScheduler& scheduler;
                /// <summary>静默期长度。</summary>
                Int64 periodMs;
                /// <summary>存活票据。</summary>
                Memory::SharedPointer<TimeDetail::Ticket> ticket;
                /// <summary>自我强引用：转发未决值时下游退订也不会析构本对象。</summary>
                Memory::SharedPointer<Gate> self;
                /// <summary>尚未放行的最新值；<c>hasPending</c> 为假时无意义。</summary>
                T pending{};
                /// <summary>是否存在未决值。</summary>
                bool hasPending = false;
                /// <summary>是否已经进入终态。</summary>
                bool finished = false;

                /// <summary>绑定下游与时钟，同时建立存活票据。</summary>
                Gate(IObserver<T>& target, VirtualTimeScheduler& timeScheduler, Int64 period)
                    : downstream(target)
                    , scheduler(timeScheduler)
                    , periodMs(period)
                    , ticket(TimeDetail::MakeTicket(timeScheduler))
                {}

                /// <summary>析构即撤销未到期的定时项。</summary>
                ~Gate() override { ticket->Expire(); }

                /// <summary>退订时调用：置终态、丢弃未决值并撤销定时项。</summary>
                void Dispose()
                {
                    finished = true;
                    hasPending = false;
                    ticket->Expire();
                }

                /// <summary>把未决值转发出去；没有未决值时什么也不做。</summary>
                void Flush()
                {
                    if (!hasPending || finished || !ticket->alive)
                    {
                        return;
                    }
                    hasPending = false;
                    const T snapshot = pending;
                    downstream.OnNext(snapshot);
                }

                /// <summary>记录最新值并重置静默期。</summary>
                /// <param name="value">上游元素。</param>
                void OnNext(const T& value) override
                {
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    pending = value;
                    hasPending = true;
                    Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                    local->CancelTimer();
                    local->timer = scheduler.Schedule(periodMs, [this, local]() {
                        local->timer = 0;
                        if (local->alive)
                        {
                            Flush();
                        }
                    });
                }

                /// <summary>丢弃未决值并透传错误。</summary>
                /// <param name="error">上游异常。</param>
                void OnError(const Runtime::Exception& error) override
                {
                    if (finished)
                    {
                        return;
                    }
                    finished = true;
                    hasPending = false;
                    ticket->Expire();
                    downstream.OnError(error);
                }

                /// <summary>先立即放行未决值，再透传完成。</summary>
                void OnCompleted() override
                {
                    const Memory::SharedPointer<Gate> keepAlive = self;
                    if (!keepAlive || finished)
                    {
                        return;
                    }
                    Flush();
                    // Flush 期间下游可能退订
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    finished = true;
                    hasPending = false;
                    ticket->Expire();
                    downstream.OnCompleted();
                }
            };

            Memory::SharedPointer<Gate> gate = Memory::MakeShared<Gate>(observer, scheduler, periodMs);
            gate->self = gate;
            Memory::SharedPointer<Subscription> link =
                Memory::MakeShared<Subscription>(source.Subscribe(*gate));
            return Subscription([gate, link]() {
                gate->Dispose();
                link->Unsubscribe();
                Memory::SharedPointer<Gate> release = std::move(gate->self);
                (void)release;
            });
        }
    };

    // ========================================================================
    //  DelaySource<T> —— 延迟转发，保持相对顺序
    // ========================================================================
    /// <summary>延迟操作符：把每个元素与完成信号都后移 <c>delayMs</c> 再转发。</summary>
    /// <typeparam name="T">元素类型，必须可拷贝（延迟期间要保存一份副本）。</typeparam>
    /// <remarks>
    /// <para>
    /// 时间语义：收到元素时立刻向调度器登记 <c>delayMs</c> 的到期项并把值拷贝进去；
    /// 下游只在到期项执行时看到它。由于调度器按 (到期时间, 登记序号) 排序，
    /// 同一时刻到期的多个延迟值严格保持上游的先后顺序，不会重排。
    /// </para>
    /// <para>
    /// 因此 t=0 连续推 1/2/3 后，下游在 t&lt;100 时一个值都收不到；
    /// <c>AdvanceBy(100)</c> 一次性执行三个到期项，下游按 1、2、3 顺序收到。
    /// </para>
    /// <para>
    /// 终止语义：完成信号同样延迟 <c>delayMs</c>，且它的登记序号晚于所有已登记的
    /// 值，所以"值先到、完成后到"的顺序天然保持。错误信号**不**延迟，立即透传
    /// （与 Rx.NET 的 Delay 一致），此时尚未到期的值被丢弃。
    /// </para>
    /// <para>
    /// 退订时机：退订让票据失效并撤销最后一次登记的定时项；残留的到期项在被
    /// 调度到时会看到失效票据而直接返回，不会回调已销毁的状态。
    /// </para>
    /// </remarks>
    template <typename T>
    class DelaySource final : public IObservable<T>
    {
    private:
        /// <summary>上游流；按引用持有。</summary>
        IObservable<T>& source;
        /// <summary>虚拟时钟。</summary>
        VirtualTimeScheduler& scheduler;
        /// <summary>延迟时长，单位毫秒，已夹到非负。</summary>
        Int64 delayMs;

    public:
        /// <summary>构造延迟操作符。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟，负责把到期项放到未来执行。</param>
        /// <param name="delay">延迟时长，单位毫秒；负值按 0 处理（仍需一次推进才转发）。</param>
        DelaySource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 delay)
            : source(sourceStream)
            , scheduler(timeScheduler)
            , delayMs(delay < 0 ? 0 : delay)
        {}

        /// <summary>创建延迟操作符的工厂。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟。</param>
        /// <param name="delay">延迟时长，单位毫秒。</param>
        /// <returns>新的可观察对象。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(
            IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 delay)
        {
            return Memory::MakeUnique<DelaySource<T>>(sourceStream, timeScheduler, delay);
        }

        /// <summary>订阅上游，把所有信号登记到延迟队列。</summary>
        /// <param name="observer">下游观察者。</param>
        /// <returns>订阅句柄，析构即让残留的延迟项变成空操作。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            struct Gate final : public IObserver<T>
            {
                /// <summary>下游观察者。</summary>
                IObserver<T>& downstream;
                /// <summary>虚拟时钟。</summary>
                VirtualTimeScheduler& scheduler;
                /// <summary>延迟时长。</summary>
                Int64 delayMs;
                /// <summary>存活票据。</summary>
                Memory::SharedPointer<TimeDetail::Ticket> ticket;
                /// <summary>是否已停止接受上游信号（完成或出错之后）。</summary>
                bool inputClosed = false;
                /// <summary>是否已经向下游发过错误，用于丢弃残余的延迟值。</summary>
                bool failed = false;

                /// <summary>绑定下游与时钟，同时建立存活票据。</summary>
                Gate(IObserver<T>& target, VirtualTimeScheduler& timeScheduler, Int64 delay)
                    : downstream(target)
                    , scheduler(timeScheduler)
                    , delayMs(delay)
                    , ticket(TimeDetail::MakeTicket(timeScheduler))
                {}

                /// <summary>析构即让残留的到期项变成空操作。</summary>
                ~Gate() override { ticket->Expire(); }

                /// <summary>把值延迟 <c>delayMs</c> 后转发。</summary>
                /// <param name="value">上游元素，会被拷贝进到期项。</param>
                void OnNext(const T& value) override
                {
                    if (inputClosed || !ticket->alive)
                    {
                        return;
                    }
                    Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                    const T payload = value;
                    scheduler.Schedule(delayMs, [this, local, payload]() {
                        if (local->alive && !failed)
                        {
                            downstream.OnNext(payload);
                        }
                    });
                }

                /// <summary>错误立即透传，不再输出尚未到期的值。</summary>
                /// <param name="error">上游异常。</param>
                void OnError(const Runtime::Exception& error) override
                {
                    if (inputClosed)
                    {
                        return;
                    }
                    inputClosed = true;
                    failed = true;
                    downstream.OnError(error);
                }

                /// <summary>把完成信号同样延迟 <c>delayMs</c> 后转发。</summary>
                void OnCompleted() override
                {
                    if (inputClosed)
                    {
                        return;
                    }
                    inputClosed = true;
                    Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                    scheduler.Schedule(delayMs, [this, local]() {
                        if (local->alive)
                        {
                            local->alive = false;
                            downstream.OnCompleted();
                        }
                    });
                }
            };

            Memory::SharedPointer<Gate> gate = Memory::MakeShared<Gate>(observer, scheduler, delayMs);
            Memory::SharedPointer<Subscription> link =
                Memory::MakeShared<Subscription>(source.Subscribe(*gate));
            return Subscription([gate, link]() {
                gate->inputClosed = true;
                gate->ticket->Expire();
                link->Unsubscribe();
            });
        }
    };

    // ========================================================================
    //  SampleSource<T> —— 周期性采样
    // ========================================================================
    /// <summary>采样操作符：每隔 <c>intervalMs</c> 取"自上次采样以来最新的值"，无新值则不发。</summary>
    /// <typeparam name="T">元素类型，必须可默认构造且可拷贝。</typeparam>
    /// <remarks>
    /// <para>
    /// 时间语义：订阅时即登记第一个采样点 <c>now + intervalMs</c>，以后每个采样点
    /// 结束后再登记下一个（自我续期的周期定时器）。采样点若发现"距上次采样后
    /// 没有新元素"，就一个值都不发；有则只发最新的那一个，中间值被丢弃。
    /// </para>
    /// <para>
    /// 因此区间 0..300 毫秒、间隔 100 时恰好有 100/200/300 三个采样点；若每个
    /// 采样点之前都推过值，下游就收到 3 个值，<c>Emitted()</c> 返回 3。
    /// </para>
    /// <para>
    /// 计数语义：<c>Emitted()</c> 统计本对象累计发出的采样值个数，每次
    /// <c>Subscribe</c> 开始时清零；多个订阅共享同一个计数器，便于测试断言。
    /// </para>
    /// <para>
    /// 终止语义：源完成时如果有未采样的新值，先把它发出再完成（否则最后一个值
    /// 会永久丢失）；源出错则直接透传错误并撤销周期定时器。
    /// <c>intervalMs</c> 小于等于 0 时按 1 毫秒处理，避免自我续期变成同一时刻的死循环。
    /// </para>
    /// </remarks>
    template <typename T>
    class SampleSource final : public IObservable<T>
    {
    private:
        /// <summary>上游流；按引用持有。</summary>
        IObservable<T>& source;
        /// <summary>虚拟时钟。</summary>
        VirtualTimeScheduler& scheduler;
        /// <summary>采样间隔，单位毫秒，已夹到至少 1。</summary>
        Int64 intervalMs;
        /// <summary>与订阅状态共享的已发出计数。</summary>
        Memory::SharedPointer<UInt64> emitted;

    public:
        /// <summary>构造采样操作符。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟，决定采样点。</param>
        /// <param name="interval">采样间隔，单位毫秒；小于等于 0 时按 1 处理。</param>
        SampleSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 interval)
            : source(sourceStream)
            , scheduler(timeScheduler)
            , intervalMs(interval <= 0 ? 1 : interval)
            , emitted(Memory::MakeShared<UInt64>(0))
        {}

        /// <summary>创建采样操作符的工厂。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟。</param>
        /// <param name="interval">采样间隔，单位毫秒。</param>
        /// <returns>新的可观察对象。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(
            IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 interval)
        {
            return Memory::MakeUnique<SampleSource<T>>(sourceStream, timeScheduler, interval);
        }

        /// <summary>已经发出的采样值个数，供测试做精确断言。</summary>
        /// <returns>自最近一次 <c>Subscribe</c> 以来的累计值。</returns>
        [[nodiscard]] UInt64 Emitted() const noexcept { return *emitted; }

        /// <summary>订阅上游并启动周期采样。</summary>
        /// <param name="observer">下游观察者。</param>
        /// <returns>订阅句柄，析构即撤销下一次采样点。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            struct Gate final : public IObserver<T>
            {
                /// <summary>下游观察者。</summary>
                IObserver<T>& downstream;
                /// <summary>虚拟时钟。</summary>
                VirtualTimeScheduler& scheduler;
                /// <summary>采样间隔。</summary>
                Int64 intervalMs;
                /// <summary>与宿主对象共享的已发出计数。</summary>
                Memory::SharedPointer<UInt64> emitted;
                /// <summary>存活票据。</summary>
                Memory::SharedPointer<TimeDetail::Ticket> ticket;
                /// <summary>自我强引用：采样点里下游退订也不会析构本对象。</summary>
                Memory::SharedPointer<Gate> self;
                /// <summary>自上次采样以来的最新值。</summary>
                T latest{};
                /// <summary>自上次采样以来是否出现过新值。</summary>
                bool hasValue = false;
                /// <summary>是否已经进入终态。</summary>
                bool finished = false;

                /// <summary>绑定下游、时钟与计数器，并建立存活票据。</summary>
                Gate(IObserver<T>& target, VirtualTimeScheduler& timeScheduler, Int64 interval,
                     Memory::SharedPointer<UInt64> counter)
                    : downstream(target)
                    , scheduler(timeScheduler)
                    , intervalMs(interval)
                    , emitted(std::move(counter))
                    , ticket(TimeDetail::MakeTicket(timeScheduler))
                {}

                /// <summary>析构即撤销下一次采样点。</summary>
                ~Gate() override { ticket->Expire(); }

                /// <summary>退订时调用：置终态并撤销下一次采样点。</summary>
                void Dispose()
                {
                    finished = true;
                    ticket->Expire();
                }

                /// <summary>只记录最新值，不向下游转发。</summary>
                /// <param name="value">上游元素。</param>
                void OnNext(const T& value) override
                {
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    latest = value;
                    hasValue = true;
                }

                /// <summary>登记下一个采样点；状态失效后不再续期。</summary>
                void Arm()
                {
                    Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                    if (!local->alive || finished)
                    {
                        return;
                    }
                    local->CancelTimer();
                    local->timer = scheduler.Schedule(intervalMs, [this, local]() {
                        local->timer = 0;
                        if (local->alive)
                        {
                            Tick();
                        }
                    });
                }

                /// <summary>一个采样点：有新值就发出最新值并计数，然后续期。</summary>
                void Tick()
                {
                    const Memory::SharedPointer<Gate> keepAlive = self;
                    if (!keepAlive || finished)
                    {
                        return;
                    }
                    if (hasValue)
                    {
                        hasValue = false;
                        const T snapshot = latest;
                        *emitted = *emitted + 1;
                        downstream.OnNext(snapshot);
                    }
                    Arm();
                }

                /// <summary>透传错误并撤销周期定时器。</summary>
                /// <param name="error">上游异常。</param>
                void OnError(const Runtime::Exception& error) override
                {
                    if (finished)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    downstream.OnError(error);
                }

                /// <summary>先把未采样的新值发出，再透传完成。</summary>
                void OnCompleted() override
                {
                    const Memory::SharedPointer<Gate> keepAlive = self;
                    if (!keepAlive || finished)
                    {
                        return;
                    }
                    if (hasValue)
                    {
                        hasValue = false;
                        const T snapshot = latest;
                        *emitted = *emitted + 1;
                        downstream.OnNext(snapshot);
                    }
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    downstream.OnCompleted();
                }
            };

            *emitted = 0;
            Memory::SharedPointer<Gate> gate =
                Memory::MakeShared<Gate>(observer, scheduler, intervalMs, emitted);
            gate->self = gate;
            Memory::SharedPointer<Subscription> link =
                Memory::MakeShared<Subscription>(source.Subscribe(*gate));
            gate->Arm();
            return Subscription([gate, link]() {
                gate->Dispose();
                link->Unsubscribe();
                Memory::SharedPointer<Gate> release = std::move(gate->self);
                (void)release;
            });
        }
    };

    // ========================================================================
    //  TimeoutSource<T> —— 超时转错误
    // ========================================================================
    /// <summary>超时操作符：连续 <c>timeoutMs</c> 毫秒没有新元素就以错误终止整条流。</summary>
    /// <typeparam name="T">元素类型，必须可拷贝（转发时按引用传，无需额外约束）。</typeparam>
    /// <remarks>
    /// <para>
    /// 时间语义：订阅时立即登记 <c>now + timeoutMs</c> 的到期项；每收到一个元素就
    /// 撤销旧项并重新登记，因此它度量的是"相邻两次元素的间隔"而不是整条流的时长。
    /// 到期项执行时说明这段时间内没有元素，于是向下游发
    /// <c>Runtime::TimeoutException</c> 并**主动退订上游**，之后不再有任何信号。
    /// </para>
    /// <para>
    /// 失败语义：超时是终态，只能出现一次；上游自己的错误优先（若错误先到，
    /// 定时项被撤销，不会再补一个超时错误）。完整消息里带上超时毫秒数，便于定位。
    /// </para>
    /// <para>
    /// 退订时机：下游退订时撤销定时项并退订上游；超时触发时同样先退订上游
    /// 再回调下游，保证下游的 <c>OnError</c> 里不会再收到值。
    /// <c>timeoutMs</c> 为负时按 0 处理（下一次推进时间即超时）。
    /// </para>
    /// </remarks>
    template <typename T>
    class TimeoutSource final : public IObservable<T>
    {
    private:
        /// <summary>上游流；按引用持有。</summary>
        IObservable<T>& source;
        /// <summary>虚拟时钟。</summary>
        VirtualTimeScheduler& scheduler;
        /// <summary>超时阈值，单位毫秒，已夹到非负。</summary>
        Int64 timeoutMs;

    public:
        /// <summary>构造超时操作符。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟，决定何时判定超时。</param>
        /// <param name="timeout">允许的最大静默间隔，单位毫秒；负值按 0 处理。</param>
        TimeoutSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 timeout)
            : source(sourceStream)
            , scheduler(timeScheduler)
            , timeoutMs(timeout < 0 ? 0 : timeout)
        {}

        /// <summary>创建超时操作符的工厂。</summary>
        /// <param name="sourceStream">上游流。</param>
        /// <param name="timeScheduler">虚拟时钟。</param>
        /// <param name="timeout">允许的最大静默间隔，单位毫秒。</param>
        /// <returns>新的可观察对象。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(
            IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 timeout)
        {
            return Memory::MakeUnique<TimeoutSource<T>>(sourceStream, timeScheduler, timeout);
        }

        /// <summary>订阅上游并启动静默计时。</summary>
        /// <param name="observer">下游观察者。</param>
        /// <returns>订阅句柄，析构即撤销计时并退订上游。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            struct Gate final : public IObserver<T>
            {
                /// <summary>下游观察者。</summary>
                IObserver<T>& downstream;
                /// <summary>虚拟时钟。</summary>
                VirtualTimeScheduler& scheduler;
                /// <summary>超时阈值。</summary>
                Int64 timeoutMs;
                /// <summary>存活票据。</summary>
                Memory::SharedPointer<TimeDetail::Ticket> ticket;
                /// <summary>自我强引用：转发元素后下游退订也不会析构本对象。</summary>
                Memory::SharedPointer<Gate> self;
                /// <summary>上游订阅句柄；超时后用它主动退订。</summary>
                Memory::SharedPointer<Subscription> upstream;
                /// <summary>是否已经进入终态。</summary>
                bool finished = false;

                /// <summary>绑定下游与时钟，同时建立存活票据。</summary>
                Gate(IObserver<T>& target, VirtualTimeScheduler& timeScheduler, Int64 timeout)
                    : downstream(target)
                    , scheduler(timeScheduler)
                    , timeoutMs(timeout)
                    , ticket(TimeDetail::MakeTicket(timeScheduler))
                {}

                /// <summary>析构即撤销静默计时。</summary>
                ~Gate() override { ticket->Expire(); }

                /// <summary>退订时调用：置终态并撤销静默计时。</summary>
                void Dispose()
                {
                    finished = true;
                    ticket->Expire();
                }

                /// <summary>重置静默计时；每次收到元素都调用。</summary>
                void Arm()
                {
                    Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                    if (!local->alive || finished)
                    {
                        return;
                    }
                    local->CancelTimer();
                    local->timer = scheduler.Schedule(timeoutMs, [this, local]() {
                        local->timer = 0;
                        if (local->alive)
                        {
                            Fire();
                        }
                    });
                }

                /// <summary>静默超时：先退订上游，再以 <c>TimeoutException</c> 终止下游。</summary>
                void Fire()
                {
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    if (upstream)
                    {
                        upstream->Unsubscribe();
                    }
                    const Runtime::TimeoutException error(
                        String("Reactive timeout: no element within the configured interval"));
                    downstream.OnError(error);
                }

                /// <summary>转发元素并重置静默计时。</summary>
                /// <param name="value">上游元素。</param>
                void OnNext(const T& value) override
                {
                    const Memory::SharedPointer<Gate> keepAlive = self;
                    if (!keepAlive || finished || !ticket->alive)
                    {
                        return;
                    }
                    downstream.OnNext(value);
                    if (finished || !ticket->alive)
                    {
                        return;
                    }
                    Arm();
                }

                /// <summary>上游错误优先于超时：先撤销计时再透传。</summary>
                /// <param name="error">上游异常。</param>
                void OnError(const Runtime::Exception& error) override
                {
                    if (finished)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    downstream.OnError(error);
                }

                /// <summary>透传完成并撤销计时。</summary>
                void OnCompleted() override
                {
                    if (finished)
                    {
                        return;
                    }
                    finished = true;
                    ticket->Expire();
                    downstream.OnCompleted();
                }
            };

            Memory::SharedPointer<Gate> gate = Memory::MakeShared<Gate>(observer, scheduler, timeoutMs);
            gate->self = gate;
            Memory::SharedPointer<Subscription> link =
                Memory::MakeShared<Subscription>(source.Subscribe(*gate));
            gate->upstream = link;
            gate->Arm();
            return Subscription([gate, link]() {
                gate->Dispose();
                link->Unsubscribe();
                Memory::SharedPointer<Gate> release = std::move(gate->self);
                (void)release;
            });
        }
    };

    // ========================================================================
    //  RetrySource<T> —— 出错后延迟重订阅
    // ========================================================================
    /// <summary>重试操作符：源出错时丢弃错误，延迟 <c>retryDelayMs</c> 后用一个全新的源重订阅。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <remarks>
    /// <para>
    /// 计数语义：<c>Attempts()</c> 是"当前订阅已发起的订阅次数"，首次订阅即 1。
    /// <c>maxRetries</c> 是允许的**额外**次数，因此 <c>maxRetries = 2</c> 时最多
    /// 订阅 3 次（首次 + 2 次重试）；第 3 次仍失败就把该错误透传给下游。
    /// </para>
    /// <para>
    /// 时间语义：每次重试都通过调度器登记 <c>retryDelayMs</c> 的到期项，
    /// **即使延迟为 0 也不会同步递归重订阅**——重试发生在下一次时间推进时。
    /// 这样既避免"源在订阅里同步失败"导致的无限递归，也让重试时刻完全可断言。
    /// </para>
    /// <para>
    /// 源的生命周期：每次重试都由工厂创建新的可观察对象，旧的先退订再销毁，
    /// 因此每个源实例只被使用一次；工厂返回空指针时视为配置错误，立即以
    /// <c>Runtime::InvalidOperationException</c> 终止。
    /// </para>
    /// <para>
    /// 退订时机：下游退订会撤销待执行的重试定时项并退订当前源；此后工厂不会再
    /// 被调用，<c>Attempts()</c> 保持退订时的读数。中途成功完成或最终透传错误
    /// 也会撤销定时项，不会出现"完成后又重订阅"。
    /// </para>
    /// </remarks>
    template <typename T>
    class RetrySource final : public IObservable<T>
    {
    public:
        /// <summary>源工厂：每次调用都要返回一个尚未被订阅的全新流。</summary>
        using SourceFactory = Delegate<Memory::UniquePointer<IObservable<T>>()>;

    private:
        /// <summary>订阅之间共享的重试状态，同时充当上游观察者。</summary>
        struct Core final : public IObserver<T>
        {
            /// <summary>下游观察者；退订后置空，防止残留回调。</summary>
            IObserver<T>* downstream = nullptr;
            /// <summary>虚拟时钟；决定重试时刻。</summary>
            VirtualTimeScheduler* scheduler = nullptr;
            /// <summary>源工厂。</summary>
            SourceFactory factory;
            /// <summary>允许的额外订阅次数。</summary>
            UInt32 maxRetries = 0;
            /// <summary>重试退避时长，单位毫秒。</summary>
            Int64 retryDelayMs = 0;
            /// <summary>已发起的订阅次数，首次为 1。</summary>
            UInt32 attempts = 0;
            /// <summary>是否已经进入终态（完成、透传错误或退订）。</summary>
            bool finished = false;
            /// <summary>存活票据，用于让待执行的重试项失效。</summary>
            Memory::SharedPointer<TimeDetail::Ticket> ticket;
            /// <summary>当前源的订阅句柄。</summary>
            Memory::SharedPointer<Subscription> link;
            /// <summary>当前源的持有者；订阅期间必须保证源对象存活。</summary>
            Memory::SharedPointer<Memory::UniquePointer<IObservable<T>>> holder;

            /// <summary>保存工厂与重试参数；<c>scheduler</c> 指针由 <c>Subscribe</c> 填入。</summary>
            /// <param name="sourceFactory">生成新源的工厂。</param>
            /// <param name="timeScheduler">虚拟时钟。</param>
            /// <param name="retries">允许的额外订阅次数。</param>
            /// <param name="delay">重试退避时长，单位毫秒；负值按 0 处理。</param>
            Core(SourceFactory sourceFactory, VirtualTimeScheduler& timeScheduler, UInt32 retries, Int64 delay)
                : scheduler(&timeScheduler)
                , factory(std::move(sourceFactory))
                , maxRetries(retries)
                , retryDelayMs(delay < 0 ? 0 : delay)
            {}

            /// <summary>创建新源并订阅；这是唯一提升 <c>attempts</c> 的地方。</summary>
            void StartAttempt()
            {
                if (finished || ticket == nullptr || !ticket->alive)
                {
                    return;
                }
                ++attempts;
                Memory::UniquePointer<IObservable<T>> created = factory();
                if (!created)
                {
                    finished = true;
                    if (downstream != nullptr)
                    {
                        downstream->OnError(Runtime::InvalidOperationException(
                            String("Retry factory returned no observable")));
                    }
                    return;
                }
                if (link)
                {
                    link->Unsubscribe();
                    link.Reset();
                }
                holder = Memory::MakeShared<Memory::UniquePointer<IObservable<T>>>(std::move(created));
                Memory::SharedPointer<Subscription> next =
                    Memory::MakeShared<Subscription>((*holder)->Subscribe(*this));
                link = std::move(next);
            }

            /// <summary>转发值；终态之后一律丢弃。</summary>
            /// <param name="value">上游元素。</param>
            void OnNext(const T& value) override
            {
                if (finished || downstream == nullptr || !ticket->alive)
                {
                    return;
                }
                downstream->OnNext(value);
            }

            /// <summary>还有额度就排队重试，额度用尽则把错误透传给下游。</summary>
            /// <param name="error">上游异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (finished || !ticket->alive)
                {
                    return;
                }
                if (attempts > maxRetries)
                {
                    finished = true;
                    ticket->Expire();
                    if (downstream != nullptr)
                    {
                        downstream->OnError(error);
                    }
                    return;
                }
                Memory::SharedPointer<TimeDetail::Ticket> local = ticket;
                local->CancelTimer();
                local->timer = scheduler->Schedule(retryDelayMs, [this, local]() {
                    local->timer = 0;
                    if (local->alive)
                    {
                        StartAttempt();
                    }
                });
            }

            /// <summary>源正常完成即整条流完成，不再重试。</summary>
            void OnCompleted() override
            {
                if (finished || !ticket->alive)
                {
                    return;
                }
                finished = true;
                ticket->Expire();
                if (downstream != nullptr)
                {
                    downstream->OnCompleted();
                }
            }
        };

        /// <summary>跨订阅共享的重试状态；<c>Attempts()</c> 直接读它。</summary>
        Memory::SharedPointer<Core> core;

    public:
        /// <summary>构造重试操作符。</summary>
        /// <param name="sourceFactory">生成新源的工厂，必须能重复调用。</param>
        /// <param name="timeScheduler">虚拟时钟，决定重试时刻。</param>
        /// <param name="maxRetries">允许的额外订阅次数；0 表示出错即终止。</param>
        /// <param name="retryDelayMs">两次订阅之间的退避时长，单位毫秒。</param>
        RetrySource(SourceFactory sourceFactory, VirtualTimeScheduler& timeScheduler, UInt32 maxRetries,
                    Int64 retryDelayMs)
            : core(Memory::MakeShared<Core>(std::move(sourceFactory), timeScheduler, maxRetries, retryDelayMs))
        {}

        /// <summary>创建重试操作符的工厂。</summary>
        /// <param name="sourceFactory">生成新源的工厂。</param>
        /// <param name="timeScheduler">虚拟时钟。</param>
        /// <param name="maxRetries">允许的额外订阅次数。</param>
        /// <param name="retryDelayMs">退避时长，单位毫秒。</param>
        /// <returns>新的可观察对象。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(
            SourceFactory sourceFactory, VirtualTimeScheduler& timeScheduler, UInt32 maxRetries,
            Int64 retryDelayMs)
        {
            return Memory::MakeUnique<RetrySource<T>>(
                std::move(sourceFactory), timeScheduler, maxRetries, retryDelayMs);
        }

        /// <summary>当前订阅已经发起的订阅次数（首次订阅即为 1），供测试断言。</summary>
        /// <returns>已发起的订阅次数；退订后保持最后读数。</returns>
        [[nodiscard]] UInt32 Attempts() const noexcept { return core->attempts; }

        /// <summary>订阅第一个源，并接管后续的重试流程。</summary>
        /// <param name="observer">下游观察者。</param>
        /// <returns>订阅句柄，析构即撤销待执行的重试并退订当前源。</returns>
        /// <remarks>
        /// 本对象同一时刻只服务一个订阅：第二次 <c>Subscribe</c> 会重置计数并覆盖
        /// 第一个订阅的下游。需要多路并行时请为每路各自创建一个 <c>RetrySource</c>。
        /// </remarks>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            core->downstream = &observer;
            core->finished = false;
            core->attempts = 0;
            core->ticket = TimeDetail::MakeTicket(*core->scheduler);
            core->StartAttempt();
            Memory::SharedPointer<Core> shared = core;
            return Subscription([shared]() {
                shared->finished = true;
                shared->downstream = nullptr;
                if (shared->ticket)
                {
                    shared->ticket->Expire();
                }
                if (shared->link)
                {
                    shared->link->Unsubscribe();
                }
            });
        }
    };

    // ========================================================================
    //  ReplaySubject<T> —— 带缓冲的回放主题
    // ========================================================================
    /// <summary>记住最近若干个元素的主题：新订阅者先按序收到缓冲区内容，再收到后续的实时值。</summary>
    /// <typeparam name="T">元素类型，必须可默认构造且可拷贝。</typeparam>
    /// <remarks>
    /// <para>
    /// 缓冲语义：容量为 <c>bufferSize</c>，满了淘汰最旧的一个；容量为 0 时按 1
    /// 处理（至少保留最新值），因此"完全不留历史"请用普通 <c>Subject</c>。
    /// </para>
    /// <para>
    /// 时间窗口：<c>scheduler</c> 非空且 <c>windowMs &gt; 0</c> 时，一条记录在
    /// 缓冲区里待满 <c>windowMs</c> 毫秒即视为过期。淘汰是**惰性**的——只在
    /// <c>OnNext</c>、<c>Subscribe</c> 与 <c>BufferedCount</c> 被调用时清理，
    /// 因为本模块没有后台线程，也没有内部定时器；时间只由调度器推进。
    /// </para>
    /// <para>
    /// 回放时机：<c>Subscribe</c> 先把观察者登记进订阅表，再把缓冲区快照逐条
    /// 回放，因此在回放期间上游若继续推值，新值排在这批快照之后到达，不会丢失
    /// （下游可能看到"实时值紧接在快照之后"，但不会漏值）。
    /// </para>
    /// <para>
    /// 终止语义：主题完成/出错后，新订阅者先收完缓冲区快照，再立即收到同样的
    /// 终止信号；之后的 <c>OnNext</c> 一律忽略。错误在订阅时会以
    /// <c>Runtime::InvalidOperationException</c> 复现消息（与 <c>Subject</c> 一致），
    /// 因为 <c>Exception</c> 持有消息字符串，可以跨订阅重建。
    /// </para>
    /// <para>
    /// 线程模型：与整个时间模块一致，非线程安全；订阅表不设互斥量，要求所有
    /// 调用来自同一线程。
    /// </para>
    /// </remarks>
    template <typename T>
    class ReplaySubject final : public IObservable<T>, public IObserver<T>
    {
    public:
        /// <summary>元素类型，便于下游泛型代码取用。</summary>
        using ValueType = T;

    private:
        /// <summary>缓冲区里的一条记录：值 + 写入时的虚拟时刻。</summary>
        struct Snapshot
        {
            /// <summary>记录的值。</summary>
            T value{};
            /// <summary>写入时的虚拟毫秒数。</summary>
            Int64 timestampMs = 0;
        };

        /// <summary>订阅表项：句柄用于退订，观察者按裸指针保存。</summary>
        struct Entry
        {
            /// <summary>订阅句柄编号。</summary>
            UInt64 id = 0;
            /// <summary>下游观察者，必须比订阅活得久。</summary>
            IObserver<T>* observer = nullptr;
        };

        /// <summary>最多保留的记录条数，至少为 1。</summary>
        SizeType capacity;
        /// <summary>时间窗口使用的调度器；为 nullptr 表示不做时间淘汰。</summary>
        VirtualTimeScheduler* scheduler = nullptr;
        /// <summary>记录的有效期，单位毫秒；小于等于 0 表示永不过期。</summary>
        Int64 windowMs = 0;
        /// <summary>历史缓冲；惰性清理，故声明为 mutable 以支持 const 查询。</summary>
        mutable Collections::List<Snapshot> buffer;
        /// <summary>当前订阅者。</summary>
        Collections::List<Entry> observers;
        /// <summary>下一个订阅句柄编号。</summary>
        UInt64 nextId = 1;
        /// <summary>是否已经终止（完成或出错）。</summary>
        bool stopped = false;
        /// <summary>终止原因是否是错误。</summary>
        bool faulted = false;
        /// <summary>错误消息，用于给迟到的订阅者复现同样的错误。</summary>
        String faultMessage;

        /// <summary>淘汰已经超过 <c>windowMs</c> 的记录；没有调度器或窗口时什么也不做。</summary>
        void EvictExpired() const
        {
            if (scheduler == nullptr || windowMs <= 0)
            {
                return;
            }
            const Int64 now = scheduler->NowMs();
            while (!buffer.IsEmpty() && now - buffer[0].timestampMs >= windowMs)
            {
                buffer.RemoveAt(0);
            }
        }

        /// <summary>摘除一个订阅；句柄不存在时静默返回。</summary>
        /// <param name="id">订阅句柄编号。</param>
        void Remove(UInt64 id) noexcept
        {
            for (SizeType i = 0; i < observers.Count(); ++i)
            {
                if (observers[i].id == id)
                {
                    observers.RemoveAt(static_cast<Int32>(i));
                    return;
                }
            }
        }

    public:
        /// <summary>构造回放主题。</summary>
        /// <param name="bufferSize">最多保留的元素个数；0 按 1 处理。</param>
        /// <param name="timeScheduler">可选的虚拟时钟；只有同时给出正的 <c>windowMs</c> 才会按时间淘汰。</param>
        /// <param name="window">记录有效期，单位毫秒；小于等于 0 表示只按条数淘汰。</param>
        explicit ReplaySubject(SizeType bufferSize, VirtualTimeScheduler* timeScheduler = nullptr,
                               Int64 window = 0)
            : capacity(bufferSize == 0 ? 1 : bufferSize)
            , scheduler(timeScheduler)
            , windowMs(window)
        {}

        /// <summary>缓冲区里当前有效的记录条数（会先清理过期项）。</summary>
        /// <returns>不超过 <c>bufferSize</c> 的记录数。</returns>
        [[nodiscard]] SizeType BufferedCount() const noexcept
        {
            EvictExpired();
            return buffer.Count();
        }

        /// <summary>当前订阅者数量，不含已经终止的情况。</summary>
        /// <returns>订阅表长度。</returns>
        [[nodiscard]] SizeType ObserverCount() const noexcept { return observers.Count(); }

        /// <summary>主题是否已经终止（完成或出错）。</summary>
        /// <returns>已终止返回 true。</returns>
        [[nodiscard]] bool IsStopped() const noexcept { return stopped; }

        /// <summary>把值写入缓冲并转发给所有当前订阅者。</summary>
        /// <param name="value">上游元素，会先拷贝进缓冲区。</param>
        void OnNext(const T& value) override
        {
            if (stopped)
            {
                return;
            }
            Snapshot record;
            record.value = value;
            record.timestampMs = scheduler == nullptr ? 0 : scheduler->NowMs();
            buffer.PushBack(std::move(record));
            while (buffer.Count() > capacity)
            {
                buffer.RemoveAt(0);
            }
            EvictExpired();
            const Collections::List<Entry> snapshot = observers;
            for (const Entry& entry : snapshot)
            {
                entry.observer->OnNext(value);
            }
        }

        /// <summary>以错误终止主题，并把错误转发给当前订阅者。</summary>
        /// <param name="error">错误原因，其消息会被保存以便复现给迟到的订阅者。</param>
        void OnError(const Runtime::Exception& error) override
        {
            if (stopped)
            {
                return;
            }
            stopped = true;
            faulted = true;
            faultMessage = String(error.Message());
            const Collections::List<Entry> snapshot = observers;
            observers.Clear();
            for (const Entry& entry : snapshot)
            {
                entry.observer->OnError(error);
            }
        }

        /// <summary>正常完成主题，并把完成信号转发给当前订阅者。</summary>
        void OnCompleted() override
        {
            if (stopped)
            {
                return;
            }
            stopped = true;
            faulted = false;
            const Collections::List<Entry> snapshot = observers;
            observers.Clear();
            for (const Entry& entry : snapshot)
            {
                entry.observer->OnCompleted();
            }
        }

        /// <summary>订阅：先回放缓冲区快照，再接收后续实时值。</summary>
        /// <param name="observer">下游观察者，必须比返回的订阅句柄活得久。</param>
        /// <returns>订阅句柄；若主题已终止，返回空句柄（终止信号已同步发出）。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            EvictExpired();
            const Collections::List<Snapshot> replay = buffer;
            const bool alreadyStopped = stopped;
            const bool wasFaulted = faulted;
            const String message = faultMessage;

            UInt64 id = 0;
            if (!alreadyStopped)
            {
                id = nextId++;
                Entry entry;
                entry.id = id;
                entry.observer = &observer;
                observers.PushBack(entry);
            }

            for (const Snapshot& record : replay)
            {
                observer.OnNext(record.value);
            }

            if (alreadyStopped)
            {
                if (wasFaulted)
                {
                    observer.OnError(Runtime::InvalidOperationException(message));
                }
                else
                {
                    observer.OnCompleted();
                }
                return Subscription();
            }
            return Subscription([this, id]() { Remove(id); });
        }
    };

    // ========================================================================
    //  TimeOperators —— 时间操作符工厂
    // ========================================================================
    /// <summary>时间相关操作符的静态工厂，返回风格与 <c>Operators</c> 一致。</summary>
    /// <remarks>
    /// 全部工厂都要求调用方显式给出 <c>VirtualTimeScheduler</c>：本模块不读系统时钟，
    /// 时间只在调用方推进调度器时前进。返回的可观察对象持有上游与调度器的引用，
    /// 三者寿命需满足"调度器不短于订阅、订阅不短于下游观察者"。
    /// </remarks>
    struct TimeOperators
    {
        /// <summary>节流：窗口内只放行第一个元素，其余丢弃。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">上游流。</param>
        /// <param name="scheduler">虚拟时钟。</param>
        /// <param name="windowMs">窗口宽度，单位毫秒；负值按 0 处理。</param>
        /// <returns>节流后的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Throttle(
            IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 windowMs)
        {
            return ThrottleSource<T>::Create(source, scheduler, windowMs);
        }

        /// <summary>防抖：静默满 <paramref name="periodMs"/> 后只发出最新的那个元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">上游流。</param>
        /// <param name="scheduler">虚拟时钟。</param>
        /// <param name="periodMs">静默期长度，单位毫秒；负值按 0 处理。</param>
        /// <returns>防抖后的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Debounce(
            IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 periodMs)
        {
            return DebounceSource<T>::Create(source, scheduler, periodMs);
        }

        /// <summary>延迟：所有元素与完成信号后移 <paramref name="delayMs"/>，顺序不变。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">上游流。</param>
        /// <param name="scheduler">虚拟时钟。</param>
        /// <param name="delayMs">延迟时长，单位毫秒；负值按 0 处理。</param>
        /// <returns>延迟后的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Delay(
            IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 delayMs)
        {
            return DelaySource<T>::Create(source, scheduler, delayMs);
        }

        /// <summary>采样：每隔 <paramref name="intervalMs"/> 发出期间最新的值，无新值则不发出。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">上游流。</param>
        /// <param name="scheduler">虚拟时钟。</param>
        /// <param name="intervalMs">采样间隔，单位毫秒；小于等于 0 时按 1 处理。</param>
        /// <returns>采样后的流；需要计数时直接用 <c>SampleSource</c> 的 <c>Emitted()</c>。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Sample(
            IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 intervalMs)
        {
            return SampleSource<T>::Create(source, scheduler, intervalMs);
        }

        /// <summary>超时：静默超过 <paramref name="timeoutMs"/> 就以 <c>TimeoutException</c> 终止。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">上游流。</param>
        /// <param name="scheduler">虚拟时钟。</param>
        /// <param name="timeoutMs">允许的最大静默间隔，单位毫秒；负值按 0 处理。</param>
        /// <returns>带超时保护的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Timeout(
            IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 timeoutMs)
        {
            return TimeoutSource<T>::Create(source, scheduler, timeoutMs);
        }

        /// <summary>重试：出错后延迟重订阅新源，最多 <paramref name="maxRetries"/> 次。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="sourceFactory">返回全新源的工厂，会被重复调用。</param>
        /// <param name="scheduler">虚拟时钟，决定重试时刻。</param>
        /// <param name="maxRetries">允许的额外订阅次数。</param>
        /// <param name="retryDelayMs">退避时长，单位毫秒。</param>
        /// <returns>带回退重试的流；需要计数时直接用 <c>RetrySource</c> 的 <c>Attempts()</c>。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Retry(
            typename RetrySource<T>::SourceFactory sourceFactory, VirtualTimeScheduler& scheduler,
            UInt32 maxRetries, Int64 retryDelayMs)
        {
            return RetrySource<T>::Create(std::move(sourceFactory), scheduler, maxRetries, retryDelayMs);
        }

        /// <summary>时间戳：把每个元素包装成"值 + 到达时的虚拟毫秒数"。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">上游流。</param>
        /// <param name="scheduler">虚拟时钟，时间戳直接取它的 <c>NowMs()</c>。</param>
        /// <returns>元素为 <c>Timestamped&lt;T&gt;</c> 的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<Timestamped<T>>> Timestamp(
            IObservable<T>& source, VirtualTimeScheduler& scheduler)
        {
            struct Stamper final : public IObserver<T>
            {
                /// <summary>下游观察者，收到的是包装后的元素。</summary>
                IObserver<Timestamped<T>>& downstream;
                /// <summary>读取时间戳用的虚拟时钟。</summary>
                VirtualTimeScheduler& scheduler;

                /// <summary>绑定下游与时钟。</summary>
                /// <param name="target">下游观察者。</param>
                /// <param name="timeScheduler">虚拟时钟。</param>
                Stamper(IObserver<Timestamped<T>>& target, VirtualTimeScheduler& timeScheduler)
                    : downstream(target)
                    , scheduler(timeScheduler)
                {}

                /// <summary>给元素打上当前虚拟时刻后转发。</summary>
                /// <param name="value">上游元素。</param>
                void OnNext(const T& value) override
                {
                    Timestamped<T> stamped;
                    stamped.Value = value;
                    stamped.TimestampMs = scheduler.NowMs();
                    downstream.OnNext(stamped);
                }

                /// <summary>透传错误。</summary>
                /// <param name="error">上游异常。</param>
                void OnError(const Runtime::Exception& error) override { downstream.OnError(error); }

                /// <summary>透传完成。</summary>
                void OnCompleted() override { downstream.OnCompleted(); }
            };

            return Memory::MakeUnique<AnonymousObservable<Timestamped<T>>>(
                [&source, &scheduler](IObserver<Timestamped<T>>& observer) -> Subscription {
                    Memory::SharedPointer<Stamper> inner = Memory::MakeShared<Stamper>(observer, scheduler);
                    Memory::SharedPointer<Subscription> link =
                        Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                    return Subscription([link, inner]() { link->Unsubscribe(); });
                });
        }
    };
}  // namespace ASL::Reactive
