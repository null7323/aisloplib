#pragma once

/// <summary>
/// ASL/Agent/RetryChat.h —— 给 ChatFunction 套一层指数退避重试（header-only）。
/// </summary>
/// <remarks>
/// 在线调用 LLM 时会遇到瞬时网络错误与 429 限流：这类失败通常只持续很短时间，
/// 立刻重发往往就能成功。本模块把"重试"这件事做成 <c>ChatFunction</c> 的装饰器，
/// 而不是塞进 <c>AgentLoop</c> 或具体客户端里，原因是：
///   1. AgentLoop 只认 <c>Delegate&lt;AiChatResult(const List&lt;AiChatMessage&gt;&amp;)&gt;</c>，
///      装饰器输出同类型，因此可以零改动地串进现有装配代码；
///   2. 真实客户端、mock lambda、另一层装饰器都能被包装，重试策略与"怎么发请求"
///      彻底解耦；
///   3. 退避参数是一个值对象，测试可把 <c>UseSleep</c> 关掉，从而在毫秒内验证
///      "重试了几次、最后一次异常是否原样抛出"，无需真的等待。
/// 仅依赖 Core/Types.h、String.h、Collections/List.h、Agent/AiClients.h、
/// Agent/AgentLoop.h 与标准库 &lt;thread&gt;、&lt;chrono&gt;、&lt;utility&gt;。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "AiClients.h"
#include "AgentLoop.h"

#include <chrono>
#include <thread>
#include <utility>

namespace ASL::Agent
{
    /// <summary>
    /// ChatFunction 的重试装饰器。语义刻意做得很窄：只在"抛异常"时重试，
    /// 成功即返回，连续失败到上限后把最后一次的异常原样抛给调用方。
    /// </summary>
    /// <remarks>
    /// 不把"返回空 Content / 5xx 字段"也当失败，是因为 <c>AiChatResult</c> 里
    /// 没有可靠的失败标志位：错误只能由客户端以异常形式表达（
    /// <c>AiRequestException</c> 等）。因此 <c>catch (...)</c> 覆盖的就是全部
    /// 可重试失败，而"业务上不理想的正常响应"交给上层判断。
    /// </remarks>
    class RetryChat final
    {
    public:
        /// <summary>退避参数。全部为值语义，可安全复制进包装后的委托。</summary>
        struct Options final
        {
            /// <summary>
            /// 显式默认构造：成员默认值不能直接用于同一类体内的默认实参
            /// （clang 报 "default member initializer needed within definition of
            /// enclosing class"），因此用初始化列表提供等价默认值。
            /// </summary>
            Options() noexcept
                : MaxAttempts(3)
                , BaseDelayMs(200)
                , MaxDelayMs(5000)
                , UseSleep(true)
            {}

            /// <summary>
            /// 总尝试次数（含首次）。0 与 1 都等价于"只调用一次、不重试"，
            /// 这样配置里写 0 表示"关闭重试"时不会意外地一次都不调用。
            /// </summary>
            UInt32 MaxAttempts = 3;

            /// <summary>退避基数：第 attempt 次失败后等待 BaseDelayMs * 2^(attempt-1)。</summary>
            UInt32 BaseDelayMs = 200;

            /// <summary>单次等待上限，防止指数增长把线程睡死。</summary>
            UInt32 MaxDelayMs = 5000;

            /// <summary>
            /// 是否真的等待。置 false 时仍按 DelayFor 计数但不 sleep，
            /// 让测试能在毫秒级跑完多次重试。
            /// </summary>
            bool UseSleep = true;
        };

        /// <summary>
        /// 包装 chat：失败（抛异常）时按指数退避重试，最后一次仍失败则原样抛出。
        /// </summary>
        /// <param name="chat">被包装的聊天委托（可为真客户端绑定或 mock lambda）。</param>
        /// <param name="options">重试与退避参数，按值捕获进返回的委托。</param>
        /// <returns>与入参同签名的新委托，可复制/移动，可直接赋给 AgentLoop::ChatFunction。</returns>
        /// <remarks>
        /// 返回的 lambda 按值持有 <paramref name="chat"/> 与 <paramref name="options"/>，
        /// 因此原对象析构后包装仍然有效；代价是一次委托复制，相对于一次网络往返
        /// 可以忽略。
        /// </remarks>
        [[nodiscard]] static AgentLoop::ChatFunction Wrap(AgentLoop::ChatFunction chat,
                                                          Options options = {})
        {
            return AgentLoop::ChatFunction(
                [chat = std::move(chat), options](const Collections::List<AiChatMessage>& messages)
                    -> AiChatResult
                {
                    // 归一化放在调用时做：Options 是可复制的值对象，调用方可能
                    // 直接传 MaxAttempts=0，这里统一收敛到"至少尝试一次"。
                    const UInt32 maxAttempts = options.MaxAttempts <= 1 ? 1 : options.MaxAttempts;

                    for (UInt32 attempt = 1;; ++attempt)
                    {
                        try
                        {
                            // 成功立即返回：重试层不缓存、不改写结果。
                            return chat(messages);
                        }
                        catch (...)
                        {
                            // 最后一次仍失败：既不 sleep，也不包装异常（不换成
                            // 自定义类型），直接原样重抛，让调用方看到原始错误文本。
                            if (attempt >= maxAttempts)
                            {
                                throw;
                            }

                            if (options.UseSleep)
                            {
                                const UInt32 delay = DelayFor(attempt, options);
                                if (delay > 0)
                                {
                                    SleepMilliseconds(delay);
                                }
                            }
                        }
                    }
                });
        }

        /// <summary>
        /// 计算第 attempt 次失败后的等待毫秒数（attempt 从 1 开始，封顶 MaxDelayMs）。
        /// </summary>
        /// <param name="attempt">失败序号，1 表示首次失败后；0 也按 1 处理。</param>
        /// <param name="options">退避参数。</param>
        /// <returns>等待毫秒数；BaseDelayMs 或 MaxDelayMs 为 0 时返回 0。</returns>
        [[nodiscard]] static UInt32 DelayFor(UInt32 attempt, const Options& options) noexcept
        {
            if (attempt == 0)
            {
                attempt = 1;
            }

            const UInt64 base = options.BaseDelayMs;
            const UInt64 cap = options.MaxDelayMs;
            if (base == 0 || cap == 0)
            {
                return 0;
            }

            // 用 64 位累加再封顶：32 位直接左移在 attempt 较大时会回绕成很小
            // 的值，反而把退避"重置"成短延迟。
            UInt64 delay = base;
            for (UInt32 step = 1; step < attempt; ++step)
            {
                if (delay >= cap)
                {
                    return static_cast<UInt32>(cap);
                }
                delay *= 2;
            }

            return static_cast<UInt32>(delay < cap ? delay : cap);
        }

    private:
        /// <summary>
        /// 睡指定毫秒。库内本有 <c>Threading::Thread::SleepMilliseconds</c>，但引用
        /// 它需要额外包含 Threading/Thread.h，会突破本模块声明的依赖集（Core/Types.h、
        /// String.h、Collections/List.h、AiClients.h、AgentLoop.h + 标准库），
        /// 因此这里直接用标准库 <c>std::this_thread::sleep_for</c>，行为等价。
        /// </summary>
        /// <param name="milliseconds">等待毫秒数（调用方已保证非 0）。</param>
        static void SleepMilliseconds(UInt32 milliseconds)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
        }
    };
}  // namespace ASL::Agent
