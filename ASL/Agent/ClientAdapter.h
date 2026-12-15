#pragma once

// ============================================================================
//  ASL/Agent/ClientAdapter.h —— 把现有 AI 客户端一行适配成 AgentLoop::ChatFunction
//
//    AgentLoop 的 ChatFunction 是
//        Delegate<AiChatResult(const Collections::List<AiChatMessage>&)>
//    而 OpenAiClient / GrokClient / AnthropicClient / GeminiClient 各自暴露
//    Chat(messages) / Chat(messages, model)。过去要把它们塞进 AgentLoop，调用方
//    必须手写一遍捕获用的 lambda；本头文件把这段样板收敛成 From(...) 一处。
//
//  所有权约定：适配器绝不拷贝客户端（HttpClient 不可便宜拷贝），lambda 只按
//  引用捕获传入的对象；因此适配器不拥有客户端，调用方必须保证在 ChatFunction
//  被使用期间 client 始终存活，否则委托内的引用悬空。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Delegate.h"
#include "../String.h"
#include "../Collections/List.h"
#include "AiClients.h"
#include "AgentLoop.h"
#include "ToolRegistry.h"

#include <concepts>

namespace ASL::Agent
{
    /// <summary>
    /// 把带 Chat 方法的 AI 客户端转换成 AgentLoop::ChatFunction 的无状态适配器。
    /// 所有方法都是静态的；适配器本身不持有任何客户端状态。
    /// </summary>
    class ClientAdapter final
    {
    public:
        /// <summary>
        /// 从任意提供 Chat(const List&lt;AiChatMessage&gt;&amp;) 的客户端生成 ChatFunction。
        /// 返回类型必须是 AiChatResult（或可隐式转换为它），否则 requires 约束不满足，
        /// 会在编译期给出“没有匹配的 From”这一清楚错误。
        /// </summary>
        /// <typeparam name="TClient">客户端类型；须具有单参数 Chat 成员。</typeparam>
        /// <param name="client">客户端实例；按引用捕获，调用方负责保持其存活，适配器不拥有客户端。</param>
        /// <returns>调用 client.Chat(messages) 的 ChatFunction。</returns>
        template <typename TClient>
        [[nodiscard]] static AgentLoop::ChatFunction From(TClient& client)
            requires requires(TClient& candidate, const Collections::List<AiChatMessage>& messages)
            {
                { candidate.Chat(messages) } -> std::convertible_to<AiChatResult>;
            }
        {
            // 只按引用捕获 client：禁止拷贝（HttpClient 不可便宜拷贝），且适配器
            // 不拥有客户端——调用方负责保证 client 的生命周期覆盖委托的使用期。
            return AgentLoop::ChatFunction(
                [&client](const Collections::List<AiChatMessage>& messages) -> AiChatResult
                {
                    return client.Chat(messages);
                });
        }

        /// <summary>
        /// 从任意提供 Chat(const List&lt;AiChatMessage&gt;&amp;, const String&amp;) 的客户端生成
        /// ChatFunction，并在每次调用时传入显式模型标识。
        /// </summary>
        /// <typeparam name="TClient">客户端类型；须具有带模型参数的 Chat 成员。</typeparam>
        /// <param name="client">客户端实例；按引用捕获，调用方负责保持其存活，适配器不拥有客户端。</param>
        /// <param name="model">模型标识；按值捕获到委托中，避免临时字符串造成悬空引用。</param>
        /// <returns>调用 client.Chat(messages, model) 的 ChatFunction。</returns>
        template <typename TClient>
        [[nodiscard]] static AgentLoop::ChatFunction From(TClient& client, const String& model)
            requires requires(TClient& candidate,
                              const Collections::List<AiChatMessage>& messages,
                              const String& candidateModel)
            {
                { candidate.Chat(messages, candidateModel) } -> std::convertible_to<AiChatResult>;
            }
        {
            // client 按引用捕获：不拷贝客户端、不拥有客户端，调用方负责保持其存活。
            // model 按值捕获：调用方常写 From(client, String("gpt-4o"))，若按引用
            // 捕获会在 From 返回后留下悬空引用，故此处复制一份廉价的 String。
            return AgentLoop::ChatFunction(
                [&client, model](const Collections::List<AiChatMessage>& messages) -> AiChatResult
                {
                    return client.Chat(messages, model);
                });
        }

        /// <summary>
        /// 从支持 ChatWithTools 的客户端生成 ChatFunction：每次调用时把
        /// registry 当前的 ToolsJson() 一并发给模型，形成真正的在线工具闭环。
        /// </summary>
        /// <remarks>
        /// registry 与 client 都按引用捕获：这样在 AgentClient 构造之后继续
        /// Register 新工具，下一轮请求会立刻带上，不需要重建适配器。
        /// </remarks>
        /// <typeparam name="TClient">须具有 ChatWithTools(messages, tools, model) 成员。</typeparam>
        /// <param name="client">客户端实例；调用方负责其生命周期。</param>
        /// <param name="registry">工具注册表；调用方负责其生命周期。</param>
        /// <param name="model">模型标识；空表示用客户端默认模型。</param>
        /// <returns>调用 client.ChatWithTools(messages, registry.ToolsJson(), model) 的委托。</returns>
        template <typename TClient>
        [[nodiscard]] static AgentLoop::ChatFunction FromToolClient(
            TClient& client, ToolRegistry& registry, const String& model = String())
            requires requires(TClient& candidate,
                              const Collections::List<AiChatMessage>& messages,
                              const Serialization::JsonValue& tools,
                              const String& candidateModel)
            {
                { candidate.ChatWithTools(messages, tools, candidateModel) }
                    -> std::convertible_to<AiChatResult>;
            }
        {
            return AgentLoop::ChatFunction(
                [&client, &registry, model](const Collections::List<AiChatMessage>& messages)
                    -> AiChatResult
                {
                    return client.ChatWithTools(messages, registry.ToolsJson(), model);
                });
        }
    };
}  // namespace ASL::Agent
