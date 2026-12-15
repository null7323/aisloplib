#pragma once

// ============================================================================
//  ASL/Agent/RequestBuilder.h
//  OpenAI 兼容 chat/completions 请求体构造（header-only）
//
//    * Options  —— 模型 / 温度 / max_tokens / stream / tool_choice 选项
//    * Build    —— 把消息列表（可选工具定义）序列化成请求体 JSON
//
//  仅依赖 Core/Types.h、String.h、Collections/List.h、Serialization/Json.h
//  与 AiClients.h。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "AiClients.h"

namespace ASL::Agent
{
    /// <summary>
    /// 把消息与工具定义序列化成 OpenAI 兼容请求体的构造器（全静态、无状态）。
    /// </summary>
    class RequestBuilder final
    {
    public:
        /// <summary>请求体可选项。</summary>
        struct Options final
        {
            /// <summary>模型标识。</summary>
            String Model;

            /// <summary>采样温度。</summary>
            Float64 Temperature;

            /// <summary>最大生成 token 数；0 表示不写 max_tokens。</summary>
            UInt32 MaxTokens;

            /// <summary>是否流式返回；该字段恒写入请求体。</summary>
            bool Stream;

            /// <summary>
            /// 工具选择策略：auto / none / required 字符串，或形如
            /// <c>{"type":"function","function":{...}}</c> 的 JSON 对象字符串。
            /// </summary>
            String ToolChoice;

            /// <summary>以默认值构造选项。</summary>
            Options()
                : Model(String("gpt-4o-mini"))
                , Temperature(0.7)
                , MaxTokens(0)
                , Stream(false)
                , ToolChoice(String("auto"))
            {}
        };

        /// <summary>
        /// 构造带工具定义的请求体。tools 为数组且非空时才写 tools 与 tool_choice。
        /// </summary>
        /// <param name="messages">消息列表。</param>
        /// <param name="tools">工具定义数组（ToolRegistry::ToolsJson() 的结果）。</param>
        /// <param name="options">请求选项。</param>
        /// <returns>请求体 JSON 对象。</returns>
        [[nodiscard]] static Serialization::JsonValue Build(
            const Collections::List<AiChatMessage>& messages,
            const Serialization::JsonValue& tools,
            const Options& options = {})
        {
            Serialization::JsonValue body = Serialization::JsonValue::MakeObject();

            body.Set("model", Serialization::JsonValue(options.Model));
            body.Set("temperature", Serialization::JsonValue(options.Temperature));
            if (options.MaxTokens > 0)
            {
                body.Set("max_tokens",
                         Serialization::JsonValue(static_cast<Int64>(options.MaxTokens)));
            }
            body.Set("stream", Serialization::JsonValue(options.Stream));

            Serialization::JsonValue messagesJson = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                const AiChatMessage& message = messages[index];
                Serialization::JsonValue item = Serialization::JsonValue::MakeObject();
                item.Set("role", Serialization::JsonValue(message.Role));
                item.Set("content", Serialization::JsonValue(message.Content));
                if (!message.ToolCallId.IsEmpty())
                {
                    item.Set("tool_call_id", Serialization::JsonValue(message.ToolCallId));
                }
                if (message.ToolCalls.IsArray() && message.ToolCalls.Count() > 0)
                {
                    item.Set("tool_calls", message.ToolCalls);
                }
                messagesJson.Add(item);
            }
            body.Set("messages", messagesJson);

            if (tools.IsArray() && tools.Count() > 0)
            {
                body.Set("tools", tools);
                body.Set("tool_choice", ToToolChoice(options.ToolChoice));
            }

            return body;
        }

        /// <summary>构造不含 tools / tool_choice 的请求体。</summary>
        /// <param name="messages">消息列表。</param>
        /// <param name="options">请求选项。</param>
        /// <returns>请求体 JSON 对象。</returns>
        [[nodiscard]] static Serialization::JsonValue Build(
            const Collections::List<AiChatMessage>& messages,
            const Options& options = {})
        {
            return Build(messages, Serialization::JsonValue(), options);
        }

    private:
        /// <summary>
        /// 将 ToolChoice 转成 JSON：可解析为对象时按对象写入，否则按普通字符串写入。
        /// </summary>
        /// <param name="toolChoice">策略文本。</param>
        /// <returns>tool_choice 字段的 JSON 值。</returns>
        [[nodiscard]] static Serialization::JsonValue ToToolChoice(const String& toolChoice)
        {
            Serialization::JsonValue parsed;
            if (Serialization::JsonValue::TryParse(toolChoice, parsed) && parsed.IsObject())
            {
                return parsed;
            }
            return Serialization::JsonValue(toolChoice);
        }
    };
}  // namespace ASL::Agent
