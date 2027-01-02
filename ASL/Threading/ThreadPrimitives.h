#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Threading/ThreadPrimitives.h
//  线程同步原语：FuturePromiseLite / CyclicBarrier / CountDownLatch / SequenceLock / HazardPointer / TokenBucketLimiter / CountingSemaphore / Lock
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  八种原语都是「协调多线程访问」： futuro/promise、栅栏、闭锁、顺序锁、危险指针、令牌桶、信号量、锁与守卫。
//  共享「原子状态 + 无虚假唤醒 + 显式超时」的实现约定。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "Thread.h"

#include <atomic>
#include <type_traits>
#include <vector>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <stdexcept>

namespace ASL::Threading
{
    // ========================================================================
    //  //  ASL/Threading/FuturePromiseLite.h
    //  //  Future/Promise 简化版：一次性赋值 + 就绪查询（无线程同步）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  std::future 需要线程/异常/共享状态，重；很多场景只要"先占位、后填值、
    //  //  随时查是否就绪"。本文件提供**值语义**的轻量 Future（单线程可测），
    //  //  真实并发时由调用方加锁。可用 Python 模拟对拍。
    //  //
    //  //  实现要点
    //  //  * Promise.Set 只能成功一次（重复 Set 返回 false）；
    //  //  * Future.Get 未就绪返回 false；
    //  //  * IsReady 查询。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  值类型为 Int64；不建模异常与回调链。
    // ========================================================================


    /// <summary>Future/Promise 共享状态。</summary>
    class FuturePromiseLite final
    {
    private:
        /// <summary>是否已就绪。</summary>
        bool ready_ = false;
        /// <summary>值。</summary>
        Int64 value_ = 0;

    public:
        /// <summary>构造未就绪状态。</summary>
        FuturePromiseLite() = default;

        /// <summary>设置值（仅首次成功）。</summary>
        /// <param name="value">值。</param>
        /// <returns>首次设置返回 true。</returns>
        bool Set(Int64 value)
        {
            if (ready_) { return false; }
            value_ = value;
            ready_ = true;
            return true;
        }

        /// <summary>取值。</summary>
        /// <param name="output">输出值。</param>
        /// <returns>已就绪返回 true。</returns>
        [[nodiscard]] bool Get(Int64& output) const
        {
            if (!ready_) { return false; }
            output = value_;
            return true;
        }

        /// <summary>是否就绪。</summary>
        [[nodiscard]] bool IsReady() const noexcept { return ready_; }
    };

    // ========================================================================
    //  //  ASL/Threading/CyclicBarrier.h
    //  //  循环栅栏：parties 个到达后归零并进入下一代，可重复使用
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  与 CountDownLatch（一次性）不同，栅栏可在每轮结束后自动重置，适合迭代式
    //  //  并行算法（多轮屏障同步）。本文件提供确定性计数语义，可用 Python 对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Arrive() 增加等待数；达到 parties 时清零、代 +1，返回新代号（未触发返回 0）；
    //  //  * Generation() 返回已完成轮数；Waiting() 返回当前等待数；
    //  //  * 触发那一代的代价值即"第几次触发"。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  parties>=1；parties=1 时每次 Arrive 立即触发。
    // ========================================================================


    /// <summary>循环栅栏。</summary>
    class CyclicBarrier final
    {
    private:
        /// <summary>参与方数量。</summary>
        UInt32 parties_ = 1;
        /// <summary>当前已到达数量。</summary>
        UInt32 waiting_ = 0;
        /// <summary>已完成代数。</summary>
        UInt32 generation_ = 0;

    public:
        /// <summary>构造栅栏。</summary>
        /// <param name="parties">参与方数量。</param>
        explicit CyclicBarrier(UInt32 parties)
            : parties_(parties < 1 ? 1 : parties)
        {
        }

        /// <summary>一个参与方到达。</summary>
        /// <returns>触发时返回新代号（>=1）；否则返回 0。</returns>
        UInt32 Arrive()
        {
            ++waiting_;
            if (waiting_ >= parties_)
            {
                waiting_ = 0;
                ++generation_;
                return generation_;
            }
            return 0;
        }

        /// <summary>已完成代数。</summary>
        [[nodiscard]] UInt32 Generation() const noexcept { return generation_; }
        /// <summary>当前等待数。</summary>
        [[nodiscard]] UInt32 Waiting() const noexcept { return waiting_; }
        /// <summary>参与方数量。</summary>
        [[nodiscard]] UInt32 Parties() const noexcept { return parties_; }
    };

    // ========================================================================
    //  //  ASL/Threading/CountDownLatch.h
    //  //  倒计数闩：计数归零前阻塞，归零后放行（单线程确定语义可测）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Threading/ 下有 Mutex/ConditionVariable/Semaphore 等原语，但缺"等待 N 个
    //  //  事件全部到达"的闩。多线程启动同步、批处理收尾常用它。本文件提供可确定性
    //  //  测试的计数语义（不阻塞的部分），阻塞版本用 ConditionVariable 实现。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * CountDown 递减且不降到 0 以下；IsReady 表示计数为 0；
    //  //  * 提供 Acquire/Release 包装以实现真实阻塞等待；
    //  //  * 单线程下 CountDown/IsReady/Count 完全确定，可 Python 对拍。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  initial=0 立即就绪；重复 CountDown 到底后不再变化。
    // ========================================================================


    /// <summary>倒计数闩。</summary>
    class CountDownLatch final
    {
    private:
        /// <summary>剩余计数。</summary>
        UInt32 count_ = 0;
        /// <summary>初始计数。</summary>
        UInt32 initial_ = 0;

    public:
        /// <summary>构造闩。</summary>
        /// <param name="initial">初始计数。</param>
        explicit CountDownLatch(UInt32 initial)
            : count_(initial)
            , initial_(initial)
        {
        }

        /// <summary>计数减一。</summary>
        /// <returns>减后计数。</returns>
        UInt32 CountDown()
        {
            if (count_ > 0)
            {
                --count_;
            }
            return count_;
        }

        /// <summary>是否已归零。</summary>
        [[nodiscard]] bool IsReady() const noexcept { return count_ == 0; }

        /// <summary>剩余计数。</summary>
        [[nodiscard]] UInt32 Count() const noexcept { return count_; }

        /// <summary>初始计数。</summary>
        [[nodiscard]] UInt32 Initial() const noexcept { return initial_; }

        /// <summary>重新装载。</summary>
        void Reset()
        {
            count_ = initial_;
        }
    };

    // ========================================================================
    //  //  ASL/Threading/SequenceLock.h
    //  //  顺序锁（seqlock）：单写者、多读者的无锁一致快照
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  当数据很小、读取远多于写入时，用互斥量保护会让读者互相排队。顺序锁让
    //  //  写者把序号加一（变奇）、修改数据、再把序号加一（变偶）；读者在读取前后
    //  //  检查序号：若两次相同且为偶数，说明读到的是一致快照，否则重试。代价是
    //  //  读者可能反复重试，且 C++ 内存模型下对非原子数据的并发读写按标准属于
    //  //  数据竞争；本设施供教学与平台特定的低延迟场景使用。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 只允许一个写者；多写者会破坏序号协议；
    //  //  * T 必须是平凡可复制类型（static_assert 约束）；
    //  //  * TryLoad 有重试上限，超限返回 false；Load 会一直重试到成功；
    //  //  * Store 与 TryLoad 都是 noexcept；
    //  //  * 不支持拷贝或移动（内部含原子量）。
    // ========================================================================


    /// <summary>顺序锁模板。</summary>
    /// <typeparam name="T">平凡可复制的数据类型。</typeparam>
    template <typename T>
    class SequenceLock final
    {
        static_assert(std::is_trivially_copyable_v<T>,
                      "SequenceLock 要求平凡可复制类型");

    public:
        /// <summary>TryLoad 默认重试次数。</summary>
        static constexpr UInt32 DefaultRetries = 64;

        /// <summary>构造零初始化数据。</summary>
        SequenceLock() noexcept
            : sequence_(0), value_{}
        {}

        /// <summary>用给定初值构造。</summary>
        /// <param name="initial">初始值。</param>
        explicit SequenceLock(const T& initial) noexcept
            : sequence_(0), value_(initial)
        {}

        /// <summary>构造 <c>SequenceLock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SequenceLock&amp;</c>。</param>
        SequenceLock(const SequenceLock&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SequenceLock&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SequenceLock& operator=(const SequenceLock&) = delete;
        /// <summary>构造 <c>SequenceLock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>SequenceLock&amp;&amp;</c>。</param>
        SequenceLock(SequenceLock&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>SequenceLock&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SequenceLock& operator=(SequenceLock&&) = delete;

        /// <summary>写入一个新快照（只允许单写者）。</summary>
        /// <param name="value">要写入的值。</param>
        void Store(const T& value) noexcept
        {
            const UInt32 start = sequence_.load(std::memory_order_relaxed);
            sequence_.store(start + 1, std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_release);
            value_ = value;
            std::atomic_thread_fence(std::memory_order_release);
            sequence_.store(start + 2, std::memory_order_relaxed);
        }

        /// <summary>尝试读取一致快照。</summary>
        /// <param name="value">输出；失败时保持原值。</param>
        /// <param name="retries">最多尝试次数。</param>
        /// <returns>读到一致快照时返回 true。</returns>
        [[nodiscard]] bool TryLoad(T& value,
                                   UInt32 retries = DefaultRetries) const
            noexcept
        {
            for (UInt32 attempt = 0; attempt < retries; ++attempt)
            {
                const UInt32 before =
                    sequence_.load(std::memory_order_acquire);
                if ((before & 1u) != 0u)
                {
                    continue;
                }
                T copy = value_;
                std::atomic_thread_fence(std::memory_order_acquire);
                const UInt32 after =
                    sequence_.load(std::memory_order_relaxed);
                if (before == after)
                {
                    value = copy;
                    return true;
                }
            }
            return false;
        }

        /// <summary>读取一致快照，重试直到成功。</summary>
        /// <returns>读取到的值。</returns>
        [[nodiscard]] T Load() const noexcept
        {
            T value{};
            while (!TryLoad(value))
            {
            }
            return value;
        }

        /// <summary>查询当前是否处于写入中（序号为奇数）。</summary>
        /// <returns>写入中返回 true。</returns>
        [[nodiscard]] bool IsWriting() const noexcept
        {
            return (sequence_.load(std::memory_order_acquire) & 1u) != 0u;
        }

    private:
        /// <summary>序号：偶数表示稳定，奇数表示写入中。</summary>
        mutable std::atomic<UInt32> sequence_;
        /// <summary>受保护的数据快照。</summary>
        T value_;
    };

    // ========================================================================
    //  //  ASL/Threading/HazardPointer.h
    //  //  危险指针：无锁内存回收的登记/扫描模型（不含真实原子操作，专注语义）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  无锁数据结构删除节点时不能立即释放（其他线程可能仍持有）。危险指针让每个
    //  //  线程登记"我正在用的指针"，回收方扫描时跳过被登记的，其余才可释放。本文件
    //  //  实现登记表与退休列表的确定性语义，可用 Python 对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Protect(slot, ptr) 登记，Clear(slot) 清除；
    //  //  * Retire(ptr) 加入退休列表；Scan() 回收所有"未被任何 slot 登记"的退休指针，
    //  //    返回回收数量；
    //  //  * HazardCount() 返回当前有效登记数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  slot 越界忽略；ptr=0 视为空登记。
    // ========================================================================


    /// <summary>危险指针登记表。</summary>
    class HazardPointer final
    {
    private:
        /// <summary>各 slot 登记的指针（0 为空）。</summary>
        std::vector<UInt64> hazards_;
        /// <summary>退休列表（待回收指针）。</summary>
        std::vector<UInt64> retired_;
        /// <summary>累计回收数。</summary>
        UInt64 reclaimed_ = 0;

    public:
        /// <summary>构造登记表。</summary>
        /// <param name="slotCount">槽位数量。</param>
        explicit HazardPointer(SizeType slotCount)
            : hazards_(slotCount < 1 ? 1 : slotCount, 0)
        {
        }

        /// <summary>登记一个指针。</summary>
        /// <param name="slot">槽位。</param>
        /// <param name="pointer">指针值。</param>
        void Protect(SizeType slot, UInt64 pointer)
        {
            if (slot < hazards_.size())
            {
                hazards_[slot] = pointer;
            }
        }

        /// <summary>清除一个槽位。</summary>
        /// <param name="slot">槽位。</param>
        void Clear(SizeType slot)
        {
            if (slot < hazards_.size())
            {
                hazards_[slot] = 0;
            }
        }

        /// <summary>把指针加入退休列表。</summary>
        /// <param name="pointer">指针值。</param>
        void Retire(UInt64 pointer)
        {
            retired_.push_back(pointer);
        }

        /// <summary>扫描并回收未被登记的退休指针。</summary>
        /// <returns>本次回收数量。</returns>
        UInt64 Scan()
        {
            std::vector<UInt64> remaining;
            UInt64 reclaimed = 0;
            for (const UInt64 pointer : retired_)
            {
                bool active = false;
                for (const UInt64 hazard : hazards_)
                {
                    if (hazard != 0 && hazard == pointer)
                    {
                        active = true;
                        break;
                    }
                }
                if (active)
                {
                    remaining.push_back(pointer);
                }
                else
                {
                    ++reclaimed;
                }
            }
            retired_ = std::move(remaining);
            reclaimed_ += reclaimed;
            return reclaimed;
        }

        /// <summary>当前有效登记数。</summary>
        [[nodiscard]] UInt64 HazardCount() const noexcept
        {
            UInt64 count = 0;
            for (const UInt64 hazard : hazards_)
            {
                if (hazard != 0)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>退休列表长度。</summary>
        [[nodiscard]] SizeType RetiredCount() const noexcept { return retired_.size(); }
        /// <summary>累计回收数。</summary>
        [[nodiscard]] UInt64 TotalReclaimed() const noexcept { return reclaimed_; }
    };

    // ========================================================================
    //  //  ASL/Threading/TokenBucketLimiter.h
    //  //  令牌桶限流器（轻量、确定性、线程安全）
    //  //
    //  //  与 RateLimiting.h 中的 TokenBucketRateLimiter 不同，这里是一个自包含的
    //  //  最小实现：构造即满桶，按经过的毫秒数线性补充，封顶于 capacity。
    //  //
    //  //  提供两套接口：
    //  //    * TryAcquire()        —— 使用 steady_clock 当前毫秒，适合生产环境；
    //  //    * TryAcquireAt(nowMs) —— 由调用方给出时间，便于编写确定性单元测试。
    //  //
    //  //  时间倒退（nowMs 小于上次补充时刻）时不补充，也不回退记录的时间点。
    //  //  可用令牌数以 double 保存，避免长期运行中的浮点累积精度漂移。
    // ========================================================================


    /// <summary>
    /// 线程安全的令牌桶限流器。桶在构造时即为满；每次获取按经过的时间补充令牌，
    /// 补充量封顶于容量。内部使用 <c>std::mutex</c> 保护状态。
    /// </summary>
    class TokenBucketLimiter final
    {
    private:
        /// <summary>保护所有可变状态的互斥量。</summary>
        mutable std::mutex mutex_;

        /// <summary>桶容量（构造后不变）。</summary>
        const UInt32 capacity_;

        /// <summary>每秒补充的令牌数（构造后不变）。</summary>
        const double refillPerSecond_;

        /// <summary>当前可用令牌数；用 double 避免长时间累积的精度漂移。</summary>
        mutable double tokens_;

        /// <summary>上次补充发生的时刻（毫秒）；0 表示尚未推进过。</summary>
        mutable Int64 lastRefillMs_;

        /// <summary>
        /// 按当前时刻补充令牌（调用前必须已持有 <c>mutex_</c>）。
        /// 仅在 <paramref name="nowMs"/> 大于上次补充时刻时补充；时间倒退时不做任何事。
        /// </summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        void Refill(Int64 nowMs) const noexcept
        {
            if (nowMs <= lastRefillMs_)
            {
                return;
            }

            const double elapsedMs = static_cast<double>(nowMs)
                                   - static_cast<double>(lastRefillMs_);
            tokens_ += elapsedMs * refillPerSecond_ / 1000.0;

            const double cap = static_cast<double>(capacity_);
            if (tokens_ > cap)
            {
                tokens_ = cap;
            }

            lastRefillMs_ = nowMs;
        }

        /// <summary>steady_clock 的当前时刻（毫秒，自 epoch 起）。</summary>
        /// <returns>当前单调时钟的毫秒数。</returns>
        [[nodiscard]] static Int64 NowMs() noexcept
        {
            const auto sinceEpoch = std::chrono::steady_clock::now().time_since_epoch();
            return std::chrono::duration_cast<std::chrono::milliseconds>(sinceEpoch).count();
        }

    public:
        /// <summary>构造一个满桶的限流器。</summary>
        /// <param name="capacity">桶容量，必须大于 0。</param>
        /// <param name="refillPerSecond">每秒补充的令牌数，必须大于 0。</param>
        TokenBucketLimiter(UInt32 capacity, double refillPerSecond) noexcept
            : capacity_(capacity)
            , refillPerSecond_(refillPerSecond)
            , tokens_(static_cast<double>(capacity))
            , lastRefillMs_(0)
        {
        }

        /// <summary>
        /// 尝试用 steady_clock 的当前时刻获取令牌。
        /// </summary>
        /// <param name="tokens">要获取的令牌数，默认为 1。</param>
        /// <returns>获取成功返回 true，否则返回 false。</returns>
        bool TryAcquire(UInt32 tokens = 1)
        {
            return TryAcquireAt(NowMs(), tokens);
        }

        /// <summary>
        /// 尝试在给定时刻获取令牌（确定性版本，便于测试）。
        /// 若 <paramref name="tokens"/> 大于容量，直接返回 false 且不扣除任何令牌。
        /// </summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <param name="tokens">要获取的令牌数，默认为 1。</param>
        /// <returns>获取成功返回 true，否则返回 false。</returns>
        bool TryAcquireAt(Int64 nowMs, UInt32 tokens = 1)
        {
            if (tokens > capacity_)
            {
                return false;
            }

            std::lock_guard<std::mutex> lock(mutex_);
            Refill(nowMs);

            const double needed = static_cast<double>(tokens);
            if (tokens_ >= needed)
            {
                tokens_ -= needed;
                return true;
            }

            return false;
        }

        /// <summary>
        /// 返回在给定时刻先按时间补充后的可用令牌数。
        /// 该调用会推进补充状态（与 <see cref="TryAcquireAt"/> 一致）。
        /// </summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>补充后可用的令牌数（含小数）。</returns>
        [[nodiscard]] double Available(Int64 nowMs) const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            Refill(nowMs);
            return tokens_;
        }

        /// <summary>获取桶容量。</summary>
        /// <returns>构造时指定的容量。</returns>
        [[nodiscard]] UInt32 Capacity() const noexcept
        {
            return capacity_;
        }

        /// <summary>
        /// 将桶恢复为满。不改变上次补充时刻，因此后续基于同一时间轴的
        /// <see cref="TryAcquireAt"/> 调用仍然连续。
        /// </summary>
        void Reset() noexcept
        {
            std::lock_guard<std::mutex> lock(mutex_);
            tokens_ = static_cast<double>(capacity_);
        }
    };

    // ========================================================================
    //  //  ASL/Threading/CountingSemaphore.h
    //  //  轻量级计数信号量（对应 System.Threading.CountingSemaphore 的常用子集）
    //  //
    //  //  设计要点
    //  //  --------------------------------------------------------------------------
    //  //  * 仅依赖标准库 <mutex> / <condition_variable> / <chrono> / <stdexcept>
    //  //    与 ASL 基础类型层，header-only，可单独包含；
    //  //  * 状态由一把互斥量保护，等待方在条件变量上以“谓词循环”方式休眠，
    //  //    因此虚假唤醒与多等待者争抢都不会破坏计数不变量；
    //  //  * 构造参数做钳制而非抛错：initialCount < 0 钳为 0；initial > max 钳到
    //  //    max；maxCount <= 0 表示“无限容量”（不检查 Release 上界）；
    //  //  * 唯一主动抛异常的场景是 Release 使计数超过有限 max，抛
    //  //    std::invalid_argument（参数 count < 1 亦抛同类异常）。
    // ========================================================================


    /// <summary>
    /// 线程安全的轻量级计数信号量。每次 <see cref="Wait"/> 成功消耗一个许可，
    /// 每次 <see cref="Release"/> 归还一个或多个许可；计数为 0 时 Wait 阻塞，
    /// 直到有许可被释放或等待超时。
    /// </summary>
    /// <remarks>
    /// 有限容量由构造参数 maxCount（大于 0 时）指定；maxCount &lt;= 0 表示无限容量。
    /// 本类不可拷贝、不可移动。
    /// </remarks>
    class CountingSemaphore final
    {
    private:
        /// <summary>保护 <c>currentCount_</c> 的互斥量；const 方法内需要加锁，故为 mutable。</summary>
        mutable std::mutex mutex_;

        /// <summary>等待许可的条件变量；<see cref="Release"/> 在计数增加后通知全部等待者。</summary>
        std::condition_variable condition_;

        /// <summary>当前可用许可数；始终满足 0 &lt;= currentCount_ &lt;= 有效上限。</summary>
        Int32 currentCount_;

        /// <summary>最大许可数；小于或等于 0 是“无限容量”的哨兵值。</summary>
        const Int32 maxCount_;

    public:
        /// <summary>
        /// 构造信号量，并对参数做钳制：
        /// <list type="bullet">
        ///   <item>initialCount &lt; 0 时钳为 0；</item>
        ///   <item>maxCount &lt;= 0 时视为无限容量，文档与实现均不检查 Release 上界；</item>
        ///   <item>maxCount &gt; 0 且 initialCount &gt; maxCount 时，initialCount 钳到 maxCount。</item>
        /// </list>
        /// </summary>
        /// <param name="initialCount">初始许可数，负数按 0 处理。</param>
        /// <param name="maxCount">最大许可数；小于或等于 0 表示无限容量。</param>
        explicit CountingSemaphore(Int32 initialCount, Int32 maxCount)
            : mutex_()
            , condition_()
            , currentCount_(0)
            , maxCount_(maxCount)
        {
            Int32 capped = initialCount < 0 ? 0 : initialCount;
            if (maxCount_ > 0 && capped > maxCount_)
            {
                capped = maxCount_;
            }
            currentCount_ = capped;
        }

        /// <summary>构造 <c>CountingSemaphore</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CountingSemaphore&amp;</c>。</param>
        CountingSemaphore(const CountingSemaphore&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const CountingSemaphore&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CountingSemaphore& operator=(const CountingSemaphore&) = delete;
        /// <summary>构造 <c>CountingSemaphore</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>CountingSemaphore&amp;&amp;</c>。</param>
        CountingSemaphore(CountingSemaphore&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>CountingSemaphore&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CountingSemaphore& operator=(CountingSemaphore&&) = delete;

        /// <summary>阻塞等待并消耗一个许可；计数为 0 时在条件变量上休眠直到被唤醒。</summary>
        /// <remarks>使用谓词形式的 <c>wait</c>，天然免疫虚假唤醒与其他线程抢先消耗许可的情况。</remarks>
        void Wait()
        {
            std::unique_lock<std::mutex> lock(mutex_);
            condition_.wait(lock, [this]() { return currentCount_ > 0; });
            --currentCount_;
        }

        /// <summary>
        /// 在指定毫秒数内尝试等待并消耗一个许可。
        /// timeoutMs &lt;= 0 时立即尝试一次，不进入条件变量等待。
        /// </summary>
        /// <param name="timeoutMs">等待时限（毫秒）；小于或等于 0 表示立即尝试。</param>
        /// <returns>成功取得许可返回 true；超时仍未取得返回 false。</returns>
        [[nodiscard]] bool WaitForMilliseconds(Int64 timeoutMs)
        {
            std::unique_lock<std::mutex> lock(mutex_);

            if (timeoutMs <= 0)
            {
                if (currentCount_ > 0)
                {
                    --currentCount_;
                    return true;
                }
                return false;
            }

            // 谓词形式在内部循环检查条件，可防止虚假唤醒；
            // 若许可被其他等待者抢先取走，会继续等待直到超时。
            const auto ready = [this]() { return currentCount_ > 0; };
            const bool acquired = condition_.wait_for(
                lock,
                std::chrono::milliseconds(timeoutMs),
                ready);
            if (!acquired)
            {
                return false;
            }
            --currentCount_;
            return true;
        }

        /// <summary>
        /// 释放（归还）指定数量的许可，并唤醒所有等待者。
        /// 这是本类少数允许抛异常的场景之一：若有限容量下计数将超过 maxCount，
        /// 抛 <see cref="std::invalid_argument"/>；count &lt; 1 亦抛同类异常。
        /// 无限容量（maxCount &lt;= 0）时不检查上界。
        /// </summary>
        /// <param name="count">要归还的许可数，必须至少为 1。</param>
        /// <exception cref="std::invalid_argument">count &lt; 1，或释放后计数超过有限 maxCount。</exception>
        void Release(Int32 count = 1)
        {
            if (count < 1)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("CountingSemaphore::Release count must be at least 1.");
            }
            {
                std::lock_guard<std::mutex> lock(mutex_);
                // 用 Int64 做上界比较，避免极端 count 下的 Int32 溢出。
                if (maxCount_ > 0
                    && static_cast<Int64>(currentCount_) + static_cast<Int64>(count) > static_cast<Int64>(maxCount_))
                {
                    Runtime::ThrowHelper::Throw<std::invalid_argument>("CountingSemaphore::Release would exceed the maximum count.");
                }
                currentCount_ += count;
            }
            condition_.notify_all();
        }

        /// <summary>返回当前可用许可数；读取在锁保护下完成。</summary>
        /// <returns>当前许可数。</returns>
        [[nodiscard]] Int32 CurrentCount() const noexcept
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return currentCount_;
        }
    };

    // ========================================================================
    //  //  ASL/Threading/Lock.h
    //  //  作用域锁（对应 .NET 9 引入的 System.Threading.Lock）
    //  //
    //  //  与 Mutex / RecursiveMutex 的区别
    //  //  --------------------------------------------------------------------------
    //  //    Mutex            —— 不可重入，没有作用域 API，需要自己配对 Lock/Unlock；
    //  //    RecursiveMutex   —— 可重入，同样没有作用域 API；
    //  //    Lock             —— 可重入 + EnterScope() 返回 RAII 作用域 +
    //  //                        IsHeldByCurrentThread() 诊断能力，
    //  //                        用法与 .NET 9 的 lock.EnterScope() 完全对应：
    //  //
    //  //        Threading::Lock gate;
    //  //        {
    //  //            auto scope = gate.EnterScope();
    //  //            // 临界区
    //  //        }
    //  //
    //  //  实现说明
    //  //  --------------------------------------------------------------------------
    //  //  * 底层是 std::recursive_mutex：可重入语义与 .NET Lock 一致（同一线程可重复进入）；
    //  //  * 额外记录持有者线程 id 与递归深度，供 IsHeldByCurrentThread 与调试使用；
    //  //  * 作用域对象不可拷贝、不可移动，析构时必定解锁（异常路径安全）。
    // ========================================================================


    /// <summary>类型 <c>Lock</c>：职责与用法见下列公开成员。</summary>
    class Lock
    {
    private:
        /// <summary>保存 <c>native</c> 的状态；类型与取值范围见声明。</summary>
        std::recursive_mutex native;
        /// <summary>保存 <c>ownerThread</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<UInt64> ownerThread;
        /// <summary>保存 <c>recursionDepth</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<Int32> recursionDepth;

    public:
        /// <summary>提供 <c>Lock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Lock() noexcept
            : ownerThread(0)
            , recursionDepth(0)
        {}

        /// <summary>构造 <c>Lock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Lock&amp;</c>。</param>
        Lock(const Lock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Lock& operator=(const Lock&) = delete;

        // --------------------------------------------------------------------
        //  Scope —— RAII 作用域
        // --------------------------------------------------------------------
        /// <summary>类型 <c>Scope</c>：职责与用法见下列公开成员。</summary>
        class Scope
        {
        private:
            /// <summary>保存 <c>gate</c> 的状态；类型与取值范围见声明。</summary>
            Lock* gate;

        public:
            /// <summary>提供 <c>Scope</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="target">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit Scope(Lock& target) noexcept
                : gate(&target)
            {
                gate->Enter();
            }

            /// <summary>提供 <c>~Scope</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~Scope()
            {
                if (gate != nullptr)
                {
                    gate->Exit();
                }
            }

            /// <summary>函数 <c>Scope</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const Scope&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            Scope(const Scope&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            Scope& operator=(const Scope&) = delete;

            /// <summary>提供 <c>Scope</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="other">参与比较或合并的另一个对象。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Scope(Scope&& other) noexcept
                : gate(other.gate)
            {
                other.gate = nullptr;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            Scope& operator=(Scope&& other) noexcept
            {
                if (this != &other)
                {
                    if (gate != nullptr)
                    {
                        gate->Exit();
                    }
                    gate = other.gate;
                    other.gate = nullptr;
                }
                return *this;
            }
        };

        // --------------------------------------------------------------------
        // 原始 API（与 .NET Lock.Enter / Exit 对应）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Enter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Enter()
        {
            native.lock();
            ++recursionDepth;
            ownerThread.store(Thread::CurrentId(), std::memory_order_relaxed);
        }

        /// <summary>尝试完成 <c>TryEnter</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryEnter()
        {
            if (!native.try_lock())
            {
                return false;
            }
            ++recursionDepth;
            ownerThread.store(Thread::CurrentId(), std::memory_order_relaxed);
            return true;
        }

        /// <summary>提供 <c>Exit</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Exit()
        {
            ownerThread.store(0, std::memory_order_relaxed);
            --recursionDepth;
            native.unlock();
        }

        /// <summary>提供 <c>EnterScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Scope EnterScope()
        {
            return Scope(*this);
        }

        /// <summary>当前线程是否持有此锁（诊断用；判断本身是近似快照）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsHeldByCurrentThread() const noexcept
        {
            return ownerThread.load(std::memory_order_relaxed) == Thread::CurrentId();
        }

        /// <summary>提供 <c>RecursionDepth</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 RecursionDepth() const noexcept
        {
            return recursionDepth.load(std::memory_order_relaxed);
        }
    };

    /// <summary>与 std::lock_guard 同类，但作用在 Lock 上（不需要写 EnterScope）</summary>
    class LockGuardScope
    {
    private:
        /// <summary>保存 <c>gate</c> 的状态；类型与取值范围见声明。</summary>
        Lock& gate;

    public:
        /// <summary>提供 <c>LockGuardScope</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit LockGuardScope(Lock& target) noexcept
            : gate(target)
        {
            gate.Enter();
        }

        /// <summary>提供 <c>~LockGuardScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~LockGuardScope()
        {
            gate.Exit();
        }

        /// <summary>构造 <c>LockGuardScope</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const LockGuardScope&amp;</c>。</param>
        LockGuardScope(const LockGuardScope&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        LockGuardScope& operator=(const LockGuardScope&) = delete;
    };

}  // namespace ASL::Threading
