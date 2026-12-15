#pragma once

// ============================================================================
//  ASL/Agent/AgentClient.h
//  Agent 高层门面（header-only）
//
//    * AgentClient —— 把 ToolRegistry + ChatFunction + AgentOptions + AgentLoop
//                    + TokenBudget + AgentSession 收拢成"几行就能跑一次对话"的入口
//
//  为什么这样组合更好用
//  --------------------------------------------------------------------------
//  1. 组合代价从"调用方自己拼装六个部件"降为"构造 + 可选配置 + Run/Ask"。
//     常见场景里用户只关心"给个提示词、拿回答案"，不该被迫先了解 AgentLoop
//     的委托接缝、TokenBudget 的 0=无限约定、AgentSession 的跨轮语义。
//  2. 底层仍保持可注入、可离线测试：门面只是把 AgentLoop 依赖的 ChatFunction
//     与 ToolRegistry 当作自己的成员持有，并没有绕开那两条接缝。mock lambda
//     依旧能原样传入，测试不需要真网络、真工具。
//  3. 一次 Run 之后，用量与会话轨迹会被"顺手"记进 Budget 与 Session——这两件
//     事调用方几乎总是要做，却极易忘记（或不清楚该用哪条数据）。门面把它变成
//     默认行为，并用 keepSession_ 提供关停开关，兼顾需要纯净会话的场景。
//  4. fluent setter 让配置读起来像一句声明式句子（System(...).MaxTurns(...)
//     .TokenLimit(...)），避免构造出 AgentOptions 后再逐字段改写的样板代码。
//  5. FromClient 把"任意带 Chat(messages) 的客户端"到 ChatFunction 的适配
//     收敛到 ClientAdapter::From 一处，用户不必手写 BindMember/lambda 胶水。
//
//  仅依赖本目录已有头（AgentLoop / ToolRegistry / TokenBudget / AgentSession /
//  ClientAdapter）与 Core/Types.h、String.h 及标准库 <utility>。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "AgentLoop.h"
#include "ToolRegistry.h"
#include "TokenBudget.h"
#include "AgentSession.h"
#include "ClientAdapter.h"
#include "BuiltinTools.h"
#include "AgentMetrics.h"

#include <chrono>

#include <utility>

namespace ASL::Agent
{
    /// <summary>
    /// Agent 门面：持有工具注册表、聊天委托、循环配置、预算与会话，对外只暴露
    /// "配置 + Run/Ask"两件事。所有底层部件都可通过引用访问器取出做精细控制，
    /// 因此门面是"便捷入口"而非"能力天花板"。
    /// </summary>
    class AgentClient final
    {
    public:
        /// <summary>
        /// 聊天委托类型直接复用 AgentLoop 的定义：这样 mock lambda 与真客户端
        /// 适配出来的委托都能原样注入，门面自身不引入新的接缝。
        /// </summary>
        using ChatFunction = AgentLoop::ChatFunction;

        /// <summary>
        /// 以给定的聊天委托构造门面。显式构造避免把任意 Delegate 误隐式转成门面；
        /// 配置走后面的 fluent setter，保持构造参数最小。
        /// </summary>
        /// <param name="chat">聊天委托（真客户端适配体或 mock lambda）。</param>
        explicit AgentClient(ChatFunction chat)
            : chat_(std::move(chat))
        {}

        /// <summary>
        /// 使用外部工具注册表构造：适用于"客户端适配时就要把同一份 registry
        /// 传给 ChatWithTools"的在线闭环场景，避免门面内部 registry 与请求体
        /// 使用的 registry 不是同一个对象。
        /// </summary>
        /// <param name="registry">外部注册表；调用方负责其生命周期。</param>
        /// <param name="chat">聊天委托。</param>
        AgentClient(ToolRegistry& registry, ChatFunction chat)
            : registryPtr_(&registry)
            , chat_(std::move(chat))
        {}

        /// <summary>
        /// 从任意 LLM 客户端构造：只要 TClient 提供 Chat(messages) 方法即可。
        /// 适配逻辑交给 ClientAdapter::From，门面不重复绑定代码，也不要求客户端
        /// 继承某个基类（鸭子类型），因此第三方客户端无需改动就能接入。
        /// </summary>
        /// <param name="client">带 Chat(messages) 方法的客户端（须活得比门面久）。</param>
        /// <returns>已绑定该客户端的门面。</returns>
        template <typename TClient>
        [[nodiscard]] static AgentClient FromClient(TClient& client)
        {
            return AgentClient(ClientAdapter::From(client));
        }

        /// <summary>
        /// 从支持 ChatWithTools 的客户端构造**在线工具闭环**门面：与本门面共享
        /// 同一份外部 registry，每次 chat 都会把 registry 当前 ToolsJson() 发给模型，
        /// 因此构造后继续 Register 的新工具也会立刻生效。
        /// </summary>
        /// <param name="client">带 ChatWithTools(messages, tools, model) 的客户端。</param>
        /// <param name="registry">工具注册表；须活得比门面久。</param>
        /// <returns>已绑定客户端与共享 registry 的门面。</returns>
        template <typename TClient>
        [[nodiscard]] static AgentClient FromToolClient(TClient& client, ToolRegistry& registry)
        {
            return AgentClient(registry, ClientAdapter::FromToolClient(client, registry));
        }

        /// <summary>
        /// 设置系统提示词：直接写进 AgentOptions，使每次 Run 的 AgentLoop 都带上
        /// 同一条 system 消息。链式返回 *this，便于一句完成多项配置。
        /// </summary>
        /// <param name="prompt">系统提示词。</param>
        /// <returns>*this，支持链式调用。</returns>
        AgentClient& System(StringView prompt) noexcept
        {
            options_.SystemPrompt = String(prompt);
            return *this;
        }

        /// <summary>
        /// 设置最大对话轮数：透传给 AgentOptions，防止失控的 tool 往返。
        /// </summary>
        /// <param name="turns">轮数上限。</param>
        /// <returns>*this，支持链式调用。</returns>
        AgentClient& MaxTurns(UInt32 turns) noexcept
        {
            options_.MaxTurns = turns;
            return *this;
        }

        /// <summary>
        /// 设置 token 预算上限：0（或负数）表示无限制，符合 TokenBudget 的约定；
        /// 门面默认不设限，因此不调用本方法时不会意外截断长对话。
        /// </summary>
        /// <param name="maxTokens">预算上限；非正数表示无限制。</param>
        /// <returns>*this，支持链式调用。</returns>
        AgentClient& TokenLimit(Int64 maxTokens) noexcept
        {
            budget_.Configure(maxTokens);
            return *this;
        }

        /// <summary>
        /// 设置工具失败处置策略：透传给 AgentOptions，决定工具失败是立即终止
        /// 还是把错误文本回灌给模型自我纠正。
        /// </summary>
        /// <param name="value">true=失败即停；false=回灌错误文本继续。</param>
        /// <returns>*this，支持链式调用。</returns>
        AgentClient& StopOnToolError(bool value) noexcept
        {
            options_.StopOnToolError = value;
            return *this;
        }

        /// <summary>
        /// 是否把每次 Run 的结果记入会话。默认 true，让多轮对话自动累积历史；
        /// 需要"一次一问、互不干扰"的场景可置 false。
        /// </summary>
        /// <param name="value">是否保留会话。</param>
        /// <returns>*this，支持链式调用。</returns>
        AgentClient& KeepSession(bool value) noexcept
        {
            keepSession_ = value;
            return *this;
        }

        /// <summary>
        /// 注册全部内置基础工具（calculate / text_stats / json_query / current_time）。
        /// 这是"先跑起来"的最短路径：不需要自己写 schema 与 handler。
        /// </summary>
        /// <returns>成功注册的工具数量；重名项跳过。</returns>
        SizeType UseBuiltinTools()
        {
            return BuiltinTools::RegisterAll(Tools());
        }

        /// <summary>
        /// 暴露工具注册表：注册 handler 后既供 AgentLoop 执行，也用于生成
        /// ToolsJson 交给请求体。返回引用，便于链式注册。
        /// </summary>
        /// <returns>内部工具注册表。</returns>
        [[nodiscard]] ToolRegistry& Tools() noexcept
        {
            return registryPtr_ != nullptr ? *registryPtr_ : registry_;
        }

        /// <summary>
        /// 暴露预算：Run 之后累计用量已自动记录，这里可读回总数或再调用
        /// Estimate/CanSpend 做精细控制。
        /// </summary>
        /// <returns>内部预算对象。</returns>
        [[nodiscard]] TokenBudget& Budget() noexcept
        {
            return budget_;
        }

        /// <summary>
        /// 暴露会话：可读取跨轮轨迹、导出 JSON 快照或手动 Trim/SetSystemPrompt。
        /// </summary>
        /// <returns>内部会话对象。</returns>
        [[nodiscard]] AgentSession& Session() noexcept
        {
            return session_;
        }

        /// <summary>
        /// 暴露运行指标：每次 Run 的轮数/工具调用/token/耗时都会自动记入，
        /// 便于在 UI 或日志里展示"这次跑得怎么样"而不必自己计时。
        /// </summary>
        /// <returns>内部指标对象。</returns>
        [[nodiscard]] AgentMetrics& Metrics() noexcept
        {
            return metrics_;
        }

        /// <summary>
        /// 最近一次 Run 的完整结果（含最终答案、轮数、token 计数、标志位与消息
        /// 轨迹）。门面保留它，省得调用方自己保存 Run 的返回值。
        /// </summary>
        /// <returns>最近一次的 AgentResult 常量引用。</returns>
        [[nodiscard]] const AgentResult& LastResult() const noexcept
        {
            return lastResult_;
        }

        /// <summary>
        /// 运行一次对话。三步：① 用当前 registry_/chat_/options_ 构造 AgentLoop
        /// 并 Run；② 把结果的 token 计数记入 budget_（未知计 0）；③ keepSession_
        /// 为真时把消息轨迹逐条 Append 到 session_。对调用方而言，"跑一次"和
        /// "记账 + 留痕"合成一个动作，不会漏做后两步。
        /// </summary>
        /// <param name="prompt">用户输入文本。</param>
        /// <returns>本次运行的完整 AgentResult。</returns>
        [[nodiscard]] AgentResult Run(StringView prompt)
        {
            const auto started = std::chrono::steady_clock::now();
            lastResult_ = AgentLoop(Tools(), chat_, options_).Run(String(prompt));
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started).count();
            metrics_.Record(lastResult_, static_cast<Int64>(elapsed));

            /// <remarks>AgentResult 的计数只会是 >=0（AgentLoop 已过滤未知值），这里再
            /// 夹紧一次以落实"未知计 0"的语义；Record 自身也忽略非正数。</remarks>
            AiChatResult usage;
            usage.PromptTokens = lastResult_.PromptTokens > 0 ? lastResult_.PromptTokens : 0;
            usage.CompletionTokens = lastResult_.CompletionTokens > 0 ? lastResult_.CompletionTokens : 0;
            static_cast<void>(budget_.Record(usage));

            if (keepSession_)
            {
                const Collections::List<AiChatMessage>& messages = lastResult_.Messages;
                /// <remarks>AgentLoop 每次都会把 system 放在轨迹首位；若整条 Append 会在
                /// 多次 Run 间反复插入同一条 system，故跳过首条 system 消息。</remarks>
                SizeType start = 0;
                if (messages.Count() > 0 && messages[0].Role == String("system"))
                {
                    start = 1;
                }
                for (SizeType index = start; index < messages.Count(); ++index)
                {
                    session_.Append(messages[index]);
                }
            }

            return lastResult_;
        }

        /// <summary>
        /// 只要最终答案文本的便捷入口：本质就是 Run(prompt).FinalAnswer。
        /// "问一句、拿答案"这种最常见用法不必再解构 AgentResult。
        /// </summary>
        /// <param name="prompt">用户输入文本。</param>
        /// <returns>最终答案文本。</returns>
        [[nodiscard]] String Ask(StringView prompt)
        {
            return Run(prompt).FinalAnswer;
        }

    private:
        /// <summary>工具注册表；门面持有它，AgentLoop 只借用引用。</summary>
        ToolRegistry registry_;
        /// <summary>外部注册表（FromToolClient 用）；非空时 Tools() 返回它。</summary>
        ToolRegistry* registryPtr_ = nullptr;
        /// <summary>聊天委托；由构造参数或 FromClient 适配而来。</summary>
        ChatFunction chat_;
        /// <summary>循环配置；fluent setter 改的就是它。</summary>
        AgentOptions options_;
        /// <summary>token 预算；每次 Run 自动记账，默认无限制。</summary>
        TokenBudget budget_;
        /// <summary>跨轮会话；每次 Run 自动留痕（可由 keepSession_ 关闭）。</summary>
        AgentSession session_;
        /// <summary>运行指标；每次 Run 自动记录耗时与用量。</summary>
        AgentMetrics metrics_;
        /// <summary>是否把结果写入会话，默认开启。</summary>
        bool keepSession_ = true;
        /// <summary>最近一次 Run 的结果，供 LastResult() 读取。</summary>
        AgentResult lastResult_;
    };
}  // namespace ASL::Agent
