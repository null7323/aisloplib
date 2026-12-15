#pragma once

// ============================================================================
//  ASL/Agent/AgentLoop.h
//  LLM tool-calling 多轮循环（header-only）
//
//    * AgentOptions —— 轮数上限 / 系统提示 / 工具失败处置策略
//    * AgentResult  —— 最终答案、轮数、工具调用数、终止标志与完整消息轨迹
//    * AgentLoop    —— 驱动 chat ↔ tool 交替执行的状态机
//
//  为什么这样设计就能离线测试
//  --------------------------------------------------------------------------
//  1. 网络依赖被抽成注入的 ChatFunction 委托。AgentLoop 自身不构造
//     OpenAiClient / GrokClient，也不发起任何 HTTP 请求；调用方既能把真实
//     客户端的 Chat 绑定进来，也能注入返回固定 AiChatResult 的 lambda。
//     于是"多轮 / 空回复 / 抛异常"等分支无需假服务器、无需联网即可覆盖。
//  2. 工具依赖被抽成注入的 ToolRegistry 引用。注册表由调用方构造并注册
//     handler；测试里放一个计数器 handler 或抛异常的 handler，就能断言
//     "调用了几次"与"失败如何传播"，同样不触碰任何外部系统。
//  3. 完整对话写进 AgentResult.Messages。断言 role 序列即可验证协议顺序
//     （assistant 的 tool_calls 必须先于对应的 tool 回复），而不必抓包或
//     依赖日志副作用。
//  4. 终止原因都落在 AgentResult 的标志位上（ReachedMaxTurns / Failed /
//     Error），调用方与测试用同一套字段判断，避免用异常类型做控制流。
//
//  仅依赖 Core/Types.h、Core/Delegate.h、String.h、Collections/List.h、
//  Serialization/Json.h、Agent/AiClients.h、Agent/ToolRegistry.h 与标准库。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Delegate.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "AiClients.h"
#include "ToolRegistry.h"

#include <exception>
#include <future>
#include <utility>
#include <vector>

namespace ASL::Agent
{
    /// <summary>
    /// 循环配置。之所以把轮数、系统提示、失败策略都放进一个值对象，是为了
    /// 让同一个 AgentLoop 实例在不同测试场景里只需换一份配置，而不用改代码。
    /// </summary>
    struct AgentOptions final
    {
        /// <summary>最大对话轮数；到达即终止，避免失控的 tool 往返。</summary>
        UInt32 MaxTurns = 8;

        /// <summary>系统提示词；为空时不追加 system 消息。</summary>
        String SystemPrompt = String("You are a helpful assistant.");

        /// <summary>
        /// true=工具失败立即终止循环；false=把错误文本当作一条 tool 消息
        /// 反馈给模型，让它有机会自我纠正（后者更适合离线多轮测试）。
        /// </summary>
        bool StopOnToolError = false;

        /// <summary>
        /// 同一轮里多个 tool_calls 是否并发执行（false=按序逐个执行，默认）。
        /// 开启后每轮的每个调用各起一个线程（std::async），调用通常只有个位数，
        /// 线程开销可接受。注意两点约定：
        /// 1. 工具处理器必须线程安全——TryExecute 对注册表只读，但 handler
        ///    是用户代码，注册表保证不了它的并发安全；
        /// 2. StopOnToolError=true 时语义与串行略有差别：并行下**所有**调用
        ///    都会执行完毕（副作用都发生），然后按调用顺序检查结果、遇到首个
        ///    失败才终止并返回；串行下失败之后的调用根本不会启动。
        /// 无论开关与否，tool 消息都严格按调用顺序追加到轨迹——并行的完成
        /// 顺序不会打乱协议顺序。
        /// </summary>
        bool ParallelToolExecution = false;
    };

    /// <summary>
    /// 一次运行的完整产物。Messages 保留全部轨迹不是为了业务展示，而是为了
    /// 测试能直接断言 role 序列——这是验证 tool-calling 协议顺序最省事的手段。
    /// </summary>
    struct AgentResult final
    {
        /// <summary>最终答案（成功/到达上限时取最后一轮 result.Content）。</summary>
        String FinalAnswer;

        /// <summary>实际执行的 chat 轮数。</summary>
        UInt32 Turns = 0;

        /// <summary>尝试执行的工具调用次数（含失败与抛异常的调用）。</summary>
        SizeType ToolCallCount = 0;

        /// <summary>本轮各次 chat 返回的输入 token 累计（未知计 0）。</summary>
        Int64 PromptTokens = 0;

        /// <summary>本轮各次 chat 返回的输出 token 累计（未知计 0）。</summary>
        Int64 CompletionTokens = 0;

        /// <summary>是否因达到 MaxTurns 而终止。</summary>
        bool ReachedMaxTurns = false;

        /// <summary>是否异常终止（chat 抛错，或 StopOnToolError 下工具失败）。</summary>
        bool Failed = false;

        /// <summary>失败原因（来自 std::exception::what() 或工具错误文本）。</summary>
        String Error;

        /// <summary>
        /// 完整对话轨迹（system / user / assistant / tool ...）。
        /// 保留它使离线测试能逐条核对，而不是靠 mock 的副作用间接推断。
        /// </summary>
        Collections::List<AiChatMessage> Messages;
    };

    /// <summary>
    /// tool-calling 循环驱动器。它是纯编排层：唯一的两个外部依赖分别是注入的
    /// ChatFunction 与传入的 ToolRegistry，因此可以在没有任何网络与真实工具的
    /// 情况下完成全部逻辑测试。
    /// </summary>
    class AgentLoop final
    {
    public:
        /// <summary>
        /// chat 委托类型。用 Delegate 而非直接持有客户端，是为了让 mock lambda
        /// 能原样注入——这是"可离线测试"这一设计目标的核心接缝。
        /// </summary>
        using ChatFunction = Delegate<AiChatResult(const Collections::List<AiChatMessage>&)>;

        /// <summary>
        /// 构造循环。registry 与 chat 都由调用方提供，本类不拥有、也不创建它们。
        /// </summary>
        /// <param name="registry">工具注册表（调用方负责注册 handler）。</param>
        /// <param name="chat">聊天委托，可注入真客户端或 mock lambda。</param>
        /// <param name="options">循环配置。</param>
        AgentLoop(ToolRegistry& registry, ChatFunction chat, AgentOptions options = {})
            : registry_(registry)
            , chat_(std::move(chat))
            , options_(std::move(options))
        {}

        /// <summary>
        /// 执行 tool-calling 循环。算法：
        ///   1. messages = [system?, user]；
        ///   2. 每轮 chat(messages)，Turns++，先追加 assistant 消息；
        ///   3. 解析 result.Raw 的 tool_calls：
        ///      - 有调用：逐个 TryExecute（ParallelToolExecution=true 且多于
        ///        一个调用时并发执行），tool 消息仍按调用顺序追加，继续下一轮；
        ///      - 无调用：FinalAnswer = result.Content，成功返回；
        ///   4. Turns >= MaxTurns 时置 ReachedMaxTurns 并返回最后内容；
        ///   5. chat 抛异常 → Failed=true、Error=e.what()；
        ///   6. StopOnToolError 下工具失败 → Failed=true 返回。
        /// 整个函数不发网络请求：ChatFunction 由调用方注入。
        /// </summary>
        /// <param name="userPrompt">用户输入文本。</param>
        /// <returns>包含答案与完整轨迹的 AgentResult。</returns>
        [[nodiscard]] AgentResult Run(const String& userPrompt)
        {
            AgentResult result;
            Collections::List<AiChatMessage>& messages = result.Messages;

            // 系统提示可缺省：缺省时不制造一条空 system 消息，免得污染
            // 测试断言的 role 序列，也不浪费一次 token 预算。
            if (!options_.SystemPrompt.IsEmpty())
            {
                AppendMessage(messages, String("system"), options_.SystemPrompt);
            }
            AppendMessage(messages, String("user"), userPrompt);

            try
            {
                for (;;)
                {
                    // 唯一的"网络"接缝：注入的委托。mock 可在不同轮次返回
                    // 不同结果，从而在一个测试里覆盖多轮与终止分支。
                    const AiChatResult chatResult = chat_(messages);
                    ++result.Turns;
                    if (chatResult.PromptTokens > 0)
                    {
                        result.PromptTokens += chatResult.PromptTokens;
                    }
                    if (chatResult.CompletionTokens > 0)
                    {
                        result.CompletionTokens += chatResult.CompletionTokens;
                    }

                    // assistant 消息先落轨迹：OpenAI 协议要求带 tool_calls 的
                    // assistant 回复排在对应 tool 结果之前，顺序写反会导致真
                    // 客户端拒绝请求；先追加也让测试断言顺序变得确定。
                    AppendMessage(messages, String("assistant"), chatResult.Content);
                    result.FinalAnswer = chatResult.Content;

                    // 上限检查放在工具执行之前：既然已经决定停，就不该再产生
                    // 任何工具副作用。测试用 MaxTurns=2 断言 Turns==2 与
                    // ReachedMaxTurns=true 正是依赖这个顺序。
                    if (result.Turns >= options_.MaxTurns)
                    {
                        result.ReachedMaxTurns = true;
                        return result;
                    }

                    const auto toolCalls = ToolRegistry::ParseToolCalls(chatResult.Raw);
                    bool hasToolCall = false;

                    // 单个调用结果的结构：executed=TryExecute 返回值，
                    // handlerThrew=处理器抛异常。两者分别记录，是为了
                    // StopOnToolError=false 时能把 what() 原文作为 tool 消息
                    // 反馈，让模型看到具体异常信息。
                    struct ToolOutcome final
                    {
                        bool Executed = false;
                        bool HandlerThrew = false;
                        String Text;
                    };

                    if (options_.ParallelToolExecution && toolCalls.Count() > 1)
                    {
                        // 并行路径：本轮全部调用各起一个线程并发执行，
                        // 完成后按调用顺序回放结果——消息顺序与串行完全一致，
                        // 只是墙钟时间从 Σ耗时 变成 max耗时。
                        std::vector<std::future<ToolOutcome>> futures;
                        futures.reserve(toolCalls.Count());
                        for (const auto& call : toolCalls)
                        {
                            futures.push_back(std::async(std::launch::async,
                                [this, &call]() -> ToolOutcome
                                {
                                    ToolOutcome outcome;
                                    try
                                    {
                                        outcome.Executed = registry_.TryExecute(
                                            call.Name, call.Arguments, outcome.Text);
                                    }
                                    catch (const std::exception& error)
                                    {
                                        outcome.HandlerThrew = true;
                                        outcome.Text = String(error.what());
                                    }
                                    return outcome;
                                }));
                        }

                        for (SizeType index = 0; index < toolCalls.Count(); ++index)
                        {
                            hasToolCall = true;
                            ++result.ToolCallCount;
                            const ToolOutcome outcome = futures[index].get();
                            const String& toolName = toolCalls[index].Name;

                            if (!outcome.Executed || outcome.HandlerThrew)
                            {
                                const String errorText = FailureText(toolName, outcome.Text);
                                if (options_.StopOnToolError)
                                {
                                    result.Failed = true;
                                    result.Error = errorText;
                                    return result;
                                }
                                // 失败也作为 tool 结果回灌，继续下一轮。
                                AppendMessage(messages, String("tool"), errorText);
                            }
                            else
                            {
                                AppendMessage(messages, String("tool"), outcome.Text);
                            }
                        }
                    }
                    else
                    {
                        for (const auto& call : toolCalls)
                        {
                            hasToolCall = true;
                            ++result.ToolCallCount;
                            const String& toolName = call.Name;

                            String toolText;
                            bool executed = false;
                            bool handlerThrew = false;
                            try
                            {
                                executed = registry_.TryExecute(call.Name, call.Arguments, toolText);
                            }
                            catch (const std::exception& error)
                            {
                                // handler 抛错与返回 false 都算工具失败。
                                handlerThrew = true;
                                toolText = String(error.what());
                            }

                            if (!executed || handlerThrew)
                            {
                                const String errorText = FailureText(toolName, toolText);
                                if (options_.StopOnToolError)
                                {
                                    result.Failed = true;
                                    result.Error = errorText;
                                    return result;
                                }
                                // 失败也作为 tool 结果回灌，继续下一轮。
                                AppendMessage(messages, String("tool"), errorText);
                            }
                            else
                            {
                                AppendMessage(messages, String("tool"), toolText);
                            }
                        }
                    }

                    // 本轮没有任何工具请求：模型已给出最终答案。
                    if (!hasToolCall)
                    {
                        return result;
                    }
                }
            }
            catch (const std::exception& error)
            {
                // 只兜底 chat(...) 的异常：工具异常已在内层就地消化，因此这里
                // 的 Failed 语义稳定对应"聊天调用失败"，便于测试精确断言。
                result.Failed = true;
                result.Error = String(error.what());
                return result;
            }
            catch (...)
            {
                // 第三方 SDK / 装饰器（如 RetryChat 原样重抛）可能抛非
                // std::exception 对象。AgentLoop 的契约是"失败以结果标志表达"，
                // 不能让它击穿到调用方，否则 Failed 永远保持 false。
                result.Failed = true;
                result.Error = String("unknown chat exception");
                return result;
            }
        }

    private:
        /// <summary>追加一条消息的小助手，避免循环里重复构造 AiChatMessage。</summary>
        /// <param name="messages">目标轨迹。</param>
        /// <param name="role">角色文本。</param>
        /// <param name="content">内容文本。</param>
        static void AppendMessage(Collections::List<AiChatMessage>& messages,
                                  const String& role, const String& content)
        {
            AiChatMessage message;
            message.Role = role;
            message.Content = content;
            messages.Add(std::move(message));
        }

        /// <summary>
        /// 生成工具失败文本：handler 给了具体信息就原样用，否则补一个带工具名的
        /// 兜底串，保证回灌给模型的 tool 消息永远非空、可诊断。
        /// </summary>
        /// <param name="toolName">工具名。</param>
        /// <param name="detail">原始错误文本（可能为空）。</param>
        /// <returns>非空错误文本。</returns>
        [[nodiscard]] static String FailureText(const String& toolName, const String& detail)
        {
            if (!detail.IsEmpty())
            {
                return detail;
            }
            return String("Tool '") + toolName + String("' failed.");
        }

        ToolRegistry& registry_;
        ChatFunction chat_;
        AgentOptions options_;
    };
}  // namespace ASL::Agent
