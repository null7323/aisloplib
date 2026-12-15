#pragma once

// ============================================================================
//  ASL/Threading/Thread.h
//  Thread —— 线程封装
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 语义贴近 .NET 的 Thread：构造时给出工作函数，Start 启动，Join 等待。
//     默认构造的线程需要先 SetBody 才能 Start。
//  2. Join 支持超时：内部用一个"完成标志 + 条件变量"实现，
//     不需要轮询，也不会因为超时就把线程 detach 掉。
//  3. 线程不可拷贝、不可移动：线程句柄与栈上的状态绑定，
//     允许移动只会让所有权模棱两可。
//  4. 底层使用 std::thread：C++ 标准库已经把各平台的差异处理干净了，
//     这里只需补上"超时 Join / 存活判断 / 命名"这些标准库没有的能力。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Time/TimeSpan.h"

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

namespace ASL::Threading
{
    /// <summary>类型 <c>Thread</c>：职责与用法见下列公开成员。</summary>
    class Thread
    {
    public:
        /// <summary>工作函数类型</summary>
        using Body = Delegate<void()>;

    private:
        /// <summary>线程完成状态：Join 超时依赖它，不能用 std::thread::joinable 代替</summary>
        struct CompletionState
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            std::mutex mutex;
            /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
            std::condition_variable condition;
            /// <summary>保存 <c>finished</c> 的状态；类型与取值范围见声明。</summary>
            bool finished = false;
        };

        /// <summary>保存 <c>worker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread worker;
        /// <summary>保存 <c>body</c> 的状态；类型与取值范围见声明。</summary>
        Body body;
        /// <summary>保存 <c>threadName</c> 的状态；类型与取值范围见声明。</summary>
        String threadName;
        /// <summary>保存 <c>completion</c> 的状态；类型与取值范围见声明。</summary>
        CompletionState* completion;

        /// <summary>提供 <c>RunAndSignal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RunAndSignal()
        {
            if (body)
            {
                body();
            }

            if (completion != nullptr)
            {
                std::lock_guard<std::mutex> lock(completion->mutex);
                completion->finished = true;
                completion->condition.notify_all();
            }
        }

    public:
        /// <summary>提供 <c>Thread</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Thread() noexcept
            : completion(nullptr)
        {}

        /// <summary>提供 <c>Thread</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="work">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Thread(Body work) noexcept
            : body(std::move(work))
            , completion(nullptr)
        {}

        template <typename Callable,
                  typename = std::enable_if_t<!std::is_same_v<std::decay_t<Callable>, Thread>>>
        /// <summary>提供 <c>Thread</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="callable">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Thread(Callable&& callable) noexcept
            : body(std::forward<Callable>(callable))
            , completion(nullptr)
        {}

        /// <summary>提供 <c>~Thread</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Thread()
        {
            if (worker.joinable())
            {
                // 析构时仍在运行：这里选择等待而不是 std::terminate，
                // 以免调用方忘记 Join 时直接崩溃；需要"放弃等待"请显式 Detach。
                worker.join();
            }
            delete completion;
        }

        /// <summary>构造 <c>Thread</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Thread&amp;</c>。</param>
        Thread(const Thread&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Thread& operator=(const Thread&) = delete;
        /// <summary>构造 <c>Thread</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Thread&amp;&amp;</c>。</param>
        Thread(Thread&&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Thread& operator=(Thread&&) = delete;

        // --------------------------------------------------------------------
        // 配置
        // --------------------------------------------------------------------
        /// <summary>设置 <c>SetBody</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="work">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBody(Body work) noexcept
        {
            body = std::move(work);
        }

        /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetName(const String& name)
        {
            threadName = name;
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return threadName;
        }

        // --------------------------------------------------------------------
        // 生命周期
        // --------------------------------------------------------------------
        /// <summary>启动线程；已在运行或未设置工作函数时返回 false</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Start()
        {
            if (worker.joinable() || !body)
            {
                return false;
            }

            if (completion == nullptr)
            {
                completion = new CompletionState();
            }
            {
                std::lock_guard<std::mutex> lock(completion->mutex);
                completion->finished = false;
            }

            worker = std::thread([this]() { RunAndSignal(); });
            return true;
        }

        /// <summary>等待线程结束（无限期）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Join()
        {
            if (!worker.joinable())
            {
                return false;
            }
            worker.join();
            return true;
        }

        /// <summary>等待线程结束；超时返回 false（线程继续运行，之后仍可再次 Join）</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Join(const Time::TimeSpan& timeout)
        {
            if (!worker.joinable())
            {
                return false;
            }
            if (completion == nullptr)
            {
                worker.join();
                return true;
            }

            std::unique_lock<std::mutex> lock(completion->mutex);
            bool finished = completion->condition.wait_for(
                lock, std::chrono::nanoseconds(timeout.Ticks() * 100),
                [this]() { return completion->finished; });
            lock.unlock();

            if (!finished)
            {
                return false;
            }
            worker.join();
            return true;
        }

        /// <summary>放弃等待所有权（线程继续独立运行）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Detach()
        {
            if (worker.joinable())
            {
                worker.detach();
            }
        }

        /// <summary>判断 <c>IsStarted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsStarted() const noexcept
        {
            return worker.joinable();
        }

        /// <summary>线程是否仍在运行</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAlive() const noexcept
        {
            if (!worker.joinable())
            {
                return false;
            }
            if (completion == nullptr)
            {
                return true;
            }
            std::lock_guard<std::mutex> lock(completion->mutex);
            return !completion->finished;
        }

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] std::thread::id Id() const noexcept
        {
            return worker.get_id();
        }

        // --------------------------------------------------------------------
        // 静态工具
        // --------------------------------------------------------------------
        /// <summary>
        /// 让出当前时间片。
        /// 注意：Windows 的 &lt;windows.h&gt; 把 Yield 定义成了宏，因此这里叫 YieldThread。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void YieldThread() noexcept
        {
            std::this_thread::yield();
        }

        /// <summary>当前线程休眠</summary>
        /// <param name="duration">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Sleep(const Time::TimeSpan& duration)
        {
            if (duration.Ticks() <= 0)
            {
                return;
            }
            std::this_thread::sleep_for(std::chrono::nanoseconds(duration.Ticks() * 100));
        }

        /// <summary>提供 <c>SleepMilliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SleepMilliseconds(Int64 milliseconds)
        {
            Sleep(Time::TimeSpan::FromMilliseconds(milliseconds));
        }

        /// <summary>逻辑核心数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType HardwareConcurrency() noexcept
        {
            unsigned int count = std::thread::hardware_concurrency();
            return count == 0 ? 1 : static_cast<SizeType>(count);
        }

        /// <summary>当前线程的标识（可用于日志 / 调试）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 CurrentId() noexcept
        {
            return static_cast<UInt64>(std::hash<std::thread::id>()(std::this_thread::get_id()));
        }
    };
}  // namespace ASL::Threading
