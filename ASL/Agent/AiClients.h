#pragma once

// ============================================================================
//  ASL/Agent/AiClients.h
//  主流 LLM API 的统一薄封装（基于 ASL::Net::HttpClient）
//
//    * AiChatMessage  —— { role, content }
//    * AiChatResult   —— 统一的回复结构（文本 + 用途计数 + 原始 JSON）
//    * OpenAiClient   —— api.openai.com/v1/chat/completions
//    * GrokClient     —— api.x.ai/v1/chat/completions（OpenAI 兼容）
//    * AnthropicClient —— api.anthropic.com/v1/messages（x-api-key 头）
//    * GeminiClient   —— generativelanguage.googleapis.com generateContent
//                        （key 查询参数）
//
//  统一入口 Chat(messages) → AiChatResult；异常语义：HTTP 非 2xx 抛
//  AiRequestException（message 含状态码与响应正文），网络错误沿
//  HttpRequestException 透传。baseUrl 可指向环回假服务器做离线测试；
//  代理经由底层 HttpClient 的 SetProxy 支持。
// ============================================================================

#include "../Net/Http/HttpClient.h"
// ChatStreaming 用 SSE 解析器逐段解 OpenAI delta；头文件必须自带该依赖，
// 否则只在"先包含 SseParser.h"的 TU 里才能编译（历史第 36 轮遗漏）。
#include "SseParser.h"
#include "ToolRegistry.h"
#include "../Serialization/Json.h"
#include "../Serialization/Json/JsonNode.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include <cmath>
#include <limits>

namespace ASL::Agent
{
    using namespace ASL::Net::Http;
    /// <summary>别名 <c>ASL::Net::Uri</c>：等价于声明中的目标类型。</summary>
    using ASL::Net::Uri;   // 迁到 ASL::Agent 后不再自动继承 ASL::Net 的名字查找
    /// <summary>一条聊天消息（角色 + 内容）。</summary>
    struct AiChatMessage
    {
        /// <summary>角色（system / user / assistant）。</summary>
        String Role;
        /// <summary>内容文本。</summary>
        String Content;
        /// <summary>tool 角色消息对应的 tool_call_id（发给 OpenAI 兼容 API 时使用）。</summary>
        String ToolCallId;
        /// <summary>assistant 角色消息携带的 tool_calls 数组（可选，默认 null）。</summary>
        Serialization::JsonValue ToolCalls;
    };

    /// <summary>统一的聊天回复。</summary>
    struct AiChatResult
    {
        /// <summary>助手回复文本。</summary>
        String Content;
        /// <summary>模型标识（响应中的 model 字段）。</summary>
        String Model;
        /// <summary>完成原因（finish_reason / stop_reason 等；原样保留）。</summary>
        String FinishReason;
        /// <summary>输入 token 计数（API 未提供时为 -1）。</summary>
        Int64 PromptTokens = -1;
        /// <summary>输出 token 计数（API 未提供时为 -1）。</summary>
        Int64 CompletionTokens = -1;
        /// <summary>原始响应 JSON（完整保留以便上层自行解析）。</summary>
        Serialization::JsonValue Raw;
    };

    /// <summary>AI 请求异常（非 2xx 响应）。</summary>
    class AiRequestException final : public Runtime::Exception
    {
    public:
        /// <summary>提供 <c>AiRequestException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="message">错误描述（含状态码与响应正文）。</param>
        explicit AiRequestException(const String& message)
            : Runtime::Exception(message)
        {}
    };

    /// <summary>各客户端共享的构造与请求骨架。</summary>
    namespace Implementation
    {
        /// <summary>读响应正文为文本（前向声明）。</summary>
        /// <param name="response">HTTP 响应。</param>
        /// <returns>正文文本。</returns>
        [[nodiscard]] String ResponseBodyText(const HttpResponseMessage& response);

        /// <summary>
        /// 构造 OpenAI 兼容 chat/completions 请求体。
        /// </summary>
        /// <remarks>
        /// Chat 与 ChatWithTools 共用同一份消息序列化，避免两处漂移：
        /// tool 消息必须带 tool_call_id，带 tool_calls 的 assistant 消息必须原样回传，
        /// 否则真实 API 会拒绝多轮工具调用。
        /// </remarks>
        [[nodiscard]] inline Serialization::JsonValue BuildOpenAiBody(
            const Collections::List<AiChatMessage>& messages,
            const String& model,
            const Serialization::JsonValue& tools,
            bool stream,
            Int32 maxTokens,
            double temperature)
        {
            Serialization::JsonValue body = Serialization::JsonValue::MakeObject();
            body.Set("model", Serialization::JsonValue(model));
            Serialization::JsonValue messageArray = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("role", Serialization::JsonValue(messages[index].Role));
                entry.Set("content", Serialization::JsonValue(messages[index].Content));
                if (!messages[index].ToolCallId.IsEmpty())
                {
                    entry.Set("tool_call_id", Serialization::JsonValue(messages[index].ToolCallId));
                }
                if (messages[index].ToolCalls.IsArray() && messages[index].ToolCalls.Count() > 0)
                {
                    entry.Set("tool_calls", messages[index].ToolCalls);
                }
                messageArray.Add(std::move(entry));
            }
            body.Set("messages", std::move(messageArray));
            if (tools.IsArray() && tools.Count() > 0)
            {
                body.Set("tools", tools);
                body.Set("tool_choice", Serialization::JsonValue(String("auto")));
            }
            if (stream)
            {
                body.Set("stream", Serialization::JsonValue(true));
            }
            if (maxTokens > 0)
            {
                body.Set("max_tokens", Serialization::JsonValue(static_cast<Int64>(maxTokens)));
            }
            if (!std::isnan(temperature))
            {
                body.Set("temperature", Serialization::JsonValue(temperature));
            }
            return body;
        }

        /// <summary>把 HttpResponseMessage 转成 AiChatResult，并抽取 OpenAI
        /// 兼容形状（choices[0].message.content + usage）。</summary>
        /// <param name="response">HTTP 响应。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] inline AiChatResult ParseOpenAiShape(const HttpResponseMessage& response)
        {
            const String body = ResponseBodyText(response);
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(body, parsed) || !parsed.IsObject())
            {
                Runtime::ThrowHelper::Throw<AiRequestException>(
                    String("AI response is not valid JSON (status ") +
                    Serialization::JsonValue(static_cast<Int64>(response.StatusCode)).ToText() +
                    String("): ") + body);
            }
            AiChatResult result;
            result.Raw = parsed;
            result.Model = parsed.Get("model").AsString();
            const Serialization::JsonValue choices = parsed.Get("choices");
            if (choices.IsArray() && choices.Count() > 0)
            {
                result.Content = choices[0].Get("message").Get("content").AsString();
                result.FinishReason = choices[0].Get("finish_reason").AsString();
            }
            const Serialization::JsonValue usage = parsed.Get("usage");
            if (usage.IsObject())
            {
                if (usage.Contains("prompt_tokens"))
                {
                    result.PromptTokens = usage.Get("prompt_tokens").AsInteger();
                }
                if (usage.Contains("completion_tokens"))
                {
                    result.CompletionTokens = usage.Get("completion_tokens").AsInteger();
                }
            }
            return result;
        }

        /// <summary>读响应正文为文本。</summary>
        /// <param name="response">HTTP 响应。</param>
        /// <returns>正文文本。</returns>
        [[nodiscard]] inline String ResponseBodyText(const HttpResponseMessage& response)
        {
            if (response.Content == nullptr)
            {
                return String();
            }
            Collections::List<Byte> bytes;
            if (!response.Content->TryGetBytes(bytes))
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
        }

        /// <summary>校验 2xx；非 2xx 抛 AiRequestException。</summary>
        /// <param name="response">HTTP 响应。</param>
        inline void EnsureSuccess(const HttpResponseMessage& response)
        {
            if (response.StatusCode < 200 || response.StatusCode >= 300)
            {
                Runtime::ThrowHelper::Throw<AiRequestException>(
                    String("AI request failed (status ") +
                    Serialization::JsonValue(static_cast<Int64>(response.StatusCode)).ToText() +
                    String("): ") + ResponseBodyText(response));
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  OpenAI / Grok —— chat/completions 形状（两家协议一致）
    // ========================================================================

    /// <summary>OpenAI Chat Completions 客户端。</summary>
    class OpenAiClient final
    {
    public:
        /// <summary>API 密钥（Bearer 头）。</summary>
        String ApiKey;
        /// <summary>默认模型（每次调用可覆盖）。</summary>
        String Model = String("gpt-4o-mini");
        /// <summary>API 基址（默认官方；测试指向环回假服务器）。</summary>
        String BaseUrl = String("https://api.openai.com/v1");
        /// <summary>max_tokens（0 = 不发送）。</summary>
        Int32 MaxTokens = 0;
        /// <summary>温度（NaN = 不发送）。</summary>
        double Temperature = std::numeric_limits<double>::quiet_NaN();
        /// <summary>底层 HTTP 客户端（可配置超时/代理）。</summary>
        HttpClient Client;

        /// <summary>对话补全。</summary>
        /// <param name="messages">消息列表。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
        {
            return Chat(messages, Model);
        }

        /// <summary>对话补全（显式模型）。</summary>
        /// <param name="messages">消息列表。</param>
        /// <param name="model">模型标识。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] AiChatResult Chat(const Collections::List<AiChatMessage>& messages,
                                        const String& model)
        {
            const Serialization::JsonValue body = Implementation::BuildOpenAiBody(
                messages, model, Serialization::JsonValue(), false, MaxTokens, Temperature);

            HttpRequestMessage request(HttpMethod::Post(), Uri(BaseUrl + String("/chat/completions")));
            request.Headers.Add(String("Authorization"), String("Bearer ") + ApiKey);
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Content = Memory::MakeShared<StringContent>(ToJsonCompact(body));

            const HttpResponseMessage response = Client.Send(request);
            Implementation::EnsureSuccess(response);
            return Implementation::ParseOpenAiShape(response);
        }

        /// <summary>带工具定义的对话补全（OpenAI function calling）。</summary>
        /// <param name="messages">消息列表（含 assistant tool_calls / tool 结果）。</param>
        /// <param name="tools">ToolRegistry::ToolsJson() 或 ToolSchema::ToolsArray 的结果。</param>
        /// <param name="model">模型标识（空 = 用默认模型）。</param>
        /// <returns>统一回复；tool_calls 保留在 Raw 中供 ToolRegistry::ParseToolCalls 解析。</returns>
        [[nodiscard]] AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages,
                                                 const Serialization::JsonValue& tools,
                                                 const String& model = String())
        {
            const Serialization::JsonValue body = Implementation::BuildOpenAiBody(
                messages, model.IsEmpty() ? Model : model, tools, false, MaxTokens, Temperature);

            HttpRequestMessage request(HttpMethod::Post(), Uri(BaseUrl + String("/chat/completions")));
            request.Headers.Add(String("Authorization"), String("Bearer ") + ApiKey);
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Content = Memory::MakeShared<StringContent>(ToJsonCompact(body));

            const HttpResponseMessage response = Client.Send(request);
            Implementation::EnsureSuccess(response);
            return Implementation::ParseOpenAiShape(response);
        }

        /// <summary>流式对话补全（SSE，stream=true）。</summary>
        /// <param name="messages">消息列表。</param>
        /// <param name="onDelta">
        /// 增量回调：每解析出一个内容片段调用一次（实时送达，不等流结束）。
        /// </param>
        /// <param name="model">模型标识（空 = 用默认模型）。</param>
        /// <returns>拼接后的统一回复（Content 为全量文本；token 计数通常缺省）。</returns>
        /// <remarks>
        /// 协议：响应是 text/event-stream，每帧 data 为 choices[0].delta 的
        /// JSON（见 SseParser::ParseOpenAiStreamDelta），data == "[DONE]" 结束。
        /// 传输层用 HttpClient::SendStreaming 逐段消费——回调在传输过程中
        /// 就会陆续触发。非 2xx 时错误正文（通常是 JSON）不进 SSE 解析，
        /// 直接抛 AiRequestException。原始字节在内存里保留 ≤1 MiB 用于
        /// 错误诊断与回放，超出只影响诊断不影响流式回调。
        /// </remarks>
        [[nodiscard]] AiChatResult ChatStream(const Collections::List<AiChatMessage>& messages,
                                              const std::function<void(const String&)>& onDelta,
                                              const String& model = String())
        {
            const Serialization::JsonValue body = Implementation::BuildOpenAiBody(
                messages, model.IsEmpty() ? Model : model, Serialization::JsonValue(),
                true, MaxTokens, Temperature);

            HttpRequestMessage request(HttpMethod::Post(), Uri(BaseUrl + String("/chat/completions")));
            request.Headers.Add(String("Authorization"), String("Bearer ") + ApiKey);
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Headers.Add(String("Accept"), String("text/event-stream"));
            request.Content = Memory::MakeShared<StringContent>(ToJsonCompact(body));

            SseEventStream events;
            AiChatResult result;
            bool sawDone = false;

            // 注意：接收器**不能**捕获 SendStreaming 正在初始化的 response
            //（sink 在 response 构造完成前运行，读取它是 UB）。SendOnce 已保证
            // 只把 2xx 正文交给接收器；非 2xx 错误正文缓冲进 Content，
            // 返回后用 EnsureSuccess 统一抛出。
            const HttpResponseMessage response = Client.SendStreaming(request,
                [&events, &result, &onDelta, &sawDone]
                (const Byte* data, SizeType length) -> bool
                {
                    if (data == nullptr || length == 0)
                    {
                        return true;
                    }
                    events.Feed(data, length);
                    SseEvent event;
                    while (events.TryNext(event))
                    {
                        if (event.Data == String("[DONE]"))
                        {
                            sawDone = true;
                            return false;   // 正常结束，中止读取
                        }
                        const String delta = SseEventStream::ParseOpenAiStreamDelta(event.Data);
                        if (!delta.IsEmpty())
                        {
                            result.Content = result.Content + delta;
                            if (onDelta != nullptr)
                            {
                                onDelta(delta);
                            }
                        }
                    }
                    return true;
                });

            Implementation::EnsureSuccess(response);
            result.Model = model.IsEmpty() ? Model : model;
            (void)sawDone;
            return result;
        }

    private:
        /// <summary>JsonValue → 紧凑 JSON 文本。</summary>
        /// <param name="value">值。</param>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] static String ToJsonCompact(const Serialization::JsonValue& value)
        {
            return value.ToText(false, 0);
        }
    };

    /// <summary>Grok 客户端（x.ai 的 OpenAI 兼容协议）。</summary>
    class GrokClient final
    {
    public:
        /// <summary>API 密钥。</summary>
        String ApiKey;
        /// <summary>默认模型。</summary>
        String Model = String("grok-3-mini");
        /// <summary>API 基址。</summary>
        String BaseUrl = String("https://api.x.ai/v1");
        /// <summary>max_tokens。</summary>
        Int32 MaxTokens = 0;
        /// <summary>温度。</summary>
        double Temperature = std::numeric_limits<double>::quiet_NaN();
        /// <summary>底层 HTTP 客户端。</summary>
        HttpClient Client;

        /// <summary>对话补全。</summary>
        /// <param name="messages">消息列表。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
        {
            OpenAiClient compatible;
            compatible.ApiKey = ApiKey;
            compatible.Model = Model;
            compatible.BaseUrl = BaseUrl;
            compatible.MaxTokens = MaxTokens;
            compatible.Temperature = Temperature;
            compatible.Client = Client;
            return compatible.Chat(messages);
        }

        /// <summary>带工具定义的对话补全（x.ai 与 OpenAI 协议兼容）。</summary>
        /// <param name="messages">消息列表。</param>
        /// <param name="tools">工具定义数组。</param>
        /// <param name="model">模型标识（空 = 用默认模型）。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages,
                                                 const Serialization::JsonValue& tools,
                                                 const String& model = String())
        {
            OpenAiClient compatible;
            compatible.ApiKey = ApiKey;
            compatible.Model = Model;
            compatible.BaseUrl = BaseUrl;
            compatible.MaxTokens = MaxTokens;
            compatible.Temperature = Temperature;
            compatible.Client = Client;
            return compatible.ChatWithTools(messages, tools, model);
        }
    };

    // ========================================================================
    //  Anthropic —— messages 协议
    // ========================================================================

    /// <summary>Anthropic Messages 客户端。</summary>
    class AnthropicClient final
    {
    public:
        /// <summary>API 密钥（x-api-key 头）。</summary>
        String ApiKey;
        /// <summary>默认模型。</summary>
        String Model = String("claude-sonnet-4-5");
        /// <summary>API 基址。</summary>
        String BaseUrl = String("https://api.anthropic.com/v1");
        /// <summary>协议版本头。</summary>
        String Version = String("2023-06-01");
        /// <summary>max_tokens（Anthropic 必填；默认 1024）。</summary>
        Int32 MaxTokens = 1024;
        /// <summary>温度。</summary>
        double Temperature = std::numeric_limits<double>::quiet_NaN();
        /// <summary>system 提示（可选）。</summary>
        String SystemPrompt;
        /// <summary>底层 HTTP 客户端。</summary>
        HttpClient Client;

        /// <summary>
        /// 待回传的 tool_use 调用（id/name/args）：ChatWithTools 返回时填充，
        /// 序列化轨迹时按 FIFO 消费——用于把 assistant 的 tool_use 块与
        /// tool 消息的 tool_result 块精确配对。
        /// </summary>
        Collections::List<ToolCall> pendingToolCalls_;

        /// <summary>对话补全（messages 只含 user/assistant；system 单独传）。</summary>
        /// <param name="messages">消息列表。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
        {
            Serialization::JsonValue body = Serialization::JsonValue::MakeObject();
            body.Set("model", Serialization::JsonValue(Model));
            body.Set("max_tokens", Serialization::JsonValue(static_cast<Int64>(MaxTokens)));
            if (!SystemPrompt.IsEmpty())
            {
                body.Set("system", Serialization::JsonValue(SystemPrompt));
            }
            if (!std::isnan(Temperature))
            {
                body.Set("temperature", Serialization::JsonValue(Temperature));
            }
            Serialization::JsonValue messageArray = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                // Anthropic 的 messages 只接受 user / assistant
                if (messages[index].Role == String("system"))
                {
                    continue;
                }
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("role", Serialization::JsonValue(messages[index].Role));
                entry.Set("content", Serialization::JsonValue(messages[index].Content));
                messageArray.Add(std::move(entry));
            }
            body.Set("messages", std::move(messageArray));

            HttpRequestMessage request(HttpMethod::Post(), Uri(BaseUrl + String("/messages")));
            request.Headers.Add(String("x-api-key"), ApiKey);
            request.Headers.Add(String("anthropic-version"), Version);
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Content = Memory::MakeShared<StringContent>(SerializeBody(body));

            const HttpResponseMessage response = Client.Send(request);
            Implementation::EnsureSuccess(response);
            const String responseBody = Implementation::ResponseBodyText(response);
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(responseBody, parsed) || !parsed.IsObject())
            {
                Runtime::ThrowHelper::Throw<AiRequestException>(
                    String("AI response is not valid JSON: ") + responseBody);
            }
            AiChatResult result;
            result.Raw = parsed;
            result.Model = parsed.Get("model").AsString();
            // content 是块数组：取 type=text 的首块
            const Serialization::JsonValue contentBlocks = parsed.Get("content");
            if (contentBlocks.IsArray() && contentBlocks.Count() > 0)
            {
                result.Content = contentBlocks[0].Get("text").AsString();
            }
            const Serialization::JsonValue stopReason = parsed.Get("stop_reason");
            if (stopReason.IsString())
            {
                result.FinishReason = stopReason.AsString();
            }
            const Serialization::JsonValue usage = parsed.Get("usage");
            if (usage.IsObject())
            {
                if (usage.Contains("input_tokens"))
                {
                    result.PromptTokens = usage.Get("input_tokens").AsInteger();
                }
                if (usage.Contains("output_tokens"))
                {
                    result.CompletionTokens = usage.Get("output_tokens").AsInteger();
                }
            }
            return result;
        }

        /// <summary>
        /// 工具调用对话（Anthropic Messages 协议）。tools 为
        /// ToolRegistry::ToolsJsonAnthropic() 的结果（{"name","description",
        /// "input_schema"} 数组）。
        /// </summary>
        /// <param name="messages">消息轨迹（AgentLoop 的 user/assistant/tool 序列）。</param>
        /// <param name="tools">Anthropic 形状的工具定义数组。</param>
        /// <param name="model">模型标识（空 = 用默认模型）。</param>
        /// <returns>统一回复。**Raw 已归一化为 OpenAI 形状**：
        /// content 里的 tool_use 块合成为 choices[0].message.tool_calls
        /// （arguments 是 JSON 文本），text 块拼成 message.content；
        /// AgentLoop::Run 因此无需任何改动即可驱动 Anthropic 工具循环。</returns>
        /// <remarks>
        /// 协议适配要点（第 73 轮）：Anthropic 的 tool 结果以 user 消息里
        /// type=="tool_result" 块回传（OpenAI 是独立的 role=="tool" 消息）；
        /// AgentLoop 的轨迹只有文本内容，未保留 tool_use id，因此本轮把
        /// tool 结果作为带前缀的纯文本 user 消息回传（"Tool &lt;name&gt; result: ..."）
        /// ——单轮工具调用可正常闭环；需要精确 tool_result 块的多轮嵌套调用
        /// 是已登记的后续工作。
        /// </remarks>
        [[nodiscard]] AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages,
                                                 const Serialization::JsonValue& tools,
                                                 const String& model = String())
        {
            const String effectiveModel = model.IsEmpty() ? Model : model;
            Serialization::JsonValue body = Serialization::JsonValue::MakeObject();
            body.Set("model", Serialization::JsonValue(effectiveModel));
            body.Set("max_tokens", Serialization::JsonValue(static_cast<Int64>(MaxTokens)));
            if (!SystemPrompt.IsEmpty())
            {
                body.Set("system", Serialization::JsonValue(SystemPrompt));
            }
            if (!std::isnan(Temperature))
            {
                body.Set("temperature", Serialization::JsonValue(Temperature));
            }
            body.Set("tools", tools);

            // 轨迹 → Anthropic messages：system 消息提取到独立的 system 参数；
            // assistant 后随 tool 消息时按 pendingToolCalls_ 精确重建
            // tool_use / tool_result 块（协议精确的多轮工具往返）。
            Serialization::JsonValue messageArray = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                const AiChatMessage& message = messages[index];
                if (message.Role == String("system"))
                {
                    // Anthropic 的 system 是顶层参数而非消息：从轨迹里取出
                    body.Set("system", Serialization::JsonValue(message.Content));
                    continue;
                }

                if (message.Role == String("assistant"))
                {
                    // 数后续连续 tool 消息的数量：决定要回放几个 tool_use 块
                    SizeType followingTools = 0;
                    while (index + 1 + followingTools < messages.Count() &&
                           messages[index + 1 + followingTools].Role == String("tool"))
                    {
                        ++followingTools;
                    }

                    Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                    entry.Set("role", Serialization::JsonValue(String("assistant")));

                    if (followingTools > 0 && pendingToolCalls_.Count() > 0)
                    {
                        // content = [text?, tool_use...]：块数组形式
                        Serialization::JsonValue content = Serialization::JsonValue::MakeArray();
                        if (!message.Content.IsEmpty())
                        {
                            Serialization::JsonValue textBlock =
                                Serialization::JsonValue::MakeObject();
                            textBlock.Set("type", Serialization::JsonValue(String("text")));
                            textBlock.Set("text", Serialization::JsonValue(message.Content));
                            content.Add(std::move(textBlock));
                        }
                        const SizeType replay = std::min(
                            followingTools, pendingToolCalls_.Count());
                        for (SizeType k = 0; k < replay; ++k)
                        {
                            const ToolCall& call = pendingToolCalls_[k];
                            Serialization::JsonValue block =
                                Serialization::JsonValue::MakeObject();
                            block.Set("type", Serialization::JsonValue(String("tool_use")));
                            block.Set("id", Serialization::JsonValue(call.Id));
                            block.Set("name", Serialization::JsonValue(call.Name));
                            block.Set("input", call.Arguments);
                            content.Add(std::move(block));
                        }
                        entry.Set("content", std::move(content));
                        messageArray.Add(std::move(entry));
                        continue;
                    }

                    entry.Set("content", Serialization::JsonValue(message.Content));
                    messageArray.Add(std::move(entry));
                    continue;
                }

                if (message.Role == String("tool"))
                {
                    // tool_result 块：FIFO 弹出对应的 tool_use
                    Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                    entry.Set("role", Serialization::JsonValue(String("user")));
                    Serialization::JsonValue content = Serialization::JsonValue::MakeArray();
                    Serialization::JsonValue block = Serialization::JsonValue::MakeObject();
                    block.Set("type", Serialization::JsonValue(String("tool_result")));
                    if (pendingToolCalls_.Count() > 0)
                    {
                        block.Set("tool_use_id",
                                  Serialization::JsonValue(pendingToolCalls_[0].Id));
                        pendingToolCalls_.Erase(pendingToolCalls_.Begin());
                    }
                    block.Set("content", Serialization::JsonValue(message.Content));
                    content.Add(std::move(block));
                    entry.Set("content", std::move(content));
                    messageArray.Add(std::move(entry));
                    continue;
                }

                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("role", Serialization::JsonValue(message.Role));
                entry.Set("content", Serialization::JsonValue(message.Content));
                messageArray.Add(std::move(entry));
            }
            body.Set("messages", std::move(messageArray));

            HttpRequestMessage request(HttpMethod::Post(), Uri(BaseUrl + String("/messages")));
            request.Headers.Add(String("x-api-key"), ApiKey);
            request.Headers.Add(String("anthropic-version"), Version);
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Content = Memory::MakeShared<StringContent>(SerializeBody(body));

            const HttpResponseMessage response = Client.Send(request);
            Implementation::EnsureSuccess(response);
            const String responseBody = Implementation::ResponseBodyText(response);
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(responseBody, parsed) || !parsed.IsObject())
            {
                Runtime::ThrowHelper::Throw<AiRequestException>(
                    String("AI response is not valid JSON: ") + responseBody);
            }

            // 解析 content 块：text 拼接为文本，tool_use 交给协议归一
            String textContent;
            const Serialization::JsonValue contentBlocks = parsed.Get("content");
            if (contentBlocks.IsArray())
            {
                for (SizeType index = 0; index < contentBlocks.Count(); ++index)
                {
                    const Serialization::JsonValue& block = contentBlocks[index];
                    if (block.Get("type").AsString() == String("text"))
                    {
                        if (!textContent.IsEmpty())
                        {
                            textContent = textContent + String("\n");
                        }
                        textContent = textContent + block.Get("text").AsString();
                    }
                }
            }
            const String stopReason = parsed.Get("stop_reason").AsString();

            // 协议归一：把 Anthropic 响应转换为 OpenAI 形状的 Raw，让
            // ToolRegistry::ParseToolCalls 与 AgentLoop::Run 零改动工作。
            Serialization::JsonValue normalized = Serialization::JsonValue::MakeObject();
            Serialization::JsonValue choices = Serialization::JsonValue::MakeArray();
            Serialization::JsonValue choice = Serialization::JsonValue::MakeObject();
            Serialization::JsonValue message = Serialization::JsonValue::MakeObject();
            message.Set("role", Serialization::JsonValue(String("assistant")));
            message.Set("content", Serialization::JsonValue(textContent));
            const Collections::List<ToolCall> toolUses = ToolRegistry::ParseToolUseBlocks(parsed);
            // 状态机：本轮有 tool_use → 记录待回传（下一轮序列化轨迹时精确
            // 重建 tool_use/tool_result 块）；无 tool_use（最终答案）→ 清空。
            pendingToolCalls_.Clear();
            for (SizeType index = 0; index < toolUses.Count(); ++index)
            {
                pendingToolCalls_.Add(toolUses[index]);
            }
            if (toolUses.Count() > 0)
            {
                Serialization::JsonValue toolCalls = Serialization::JsonValue::MakeArray();
                for (SizeType index = 0; index < toolUses.Count(); ++index)
                {
                    Serialization::JsonValue call = Serialization::JsonValue::MakeObject();
                    call.Set("id", Serialization::JsonValue(toolUses[index].Id));
                    call.Set("type", Serialization::JsonValue(String("function")));
                    Serialization::JsonValue function = Serialization::JsonValue::MakeObject();
                    function.Set("name", Serialization::JsonValue(toolUses[index].Name));
                    function.Set("arguments", Serialization::JsonValue(
                        toolUses[index].Arguments.ToText(false, 0)));
                    call.Set("function", std::move(function));
                    toolCalls.Add(std::move(call));
                }
                message.Set("tool_calls", std::move(toolCalls));
            }
            choice.Set("message", std::move(message));
            choices.Add(std::move(choice));
            normalized.Set("choices", std::move(choices));
            if (!stopReason.IsEmpty())
            {
                normalized.Set("anthropic_stop_reason", Serialization::JsonValue(stopReason));
            }

            AiChatResult result;
            result.Raw = std::move(normalized);
            result.Content = textContent;
            result.Model = parsed.Get("model").AsString();
            result.FinishReason = stopReason;
            const Serialization::JsonValue usage = parsed.Get("usage");
            if (usage.IsObject())
            {
                if (usage.Contains("input_tokens"))
                {
                    result.PromptTokens = usage.Get("input_tokens").AsInteger();
                }
                if (usage.Contains("output_tokens"))
                {
                    result.CompletionTokens = usage.Get("output_tokens").AsInteger();
                }
            }
            return result;
        }

    private:
        /// <summary>JsonValue → JSON 文本。</summary>
        /// <param name="body">值。</param>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] static String SerializeBody(const Serialization::JsonValue& body)
        {
            return body.ToText(false, 0);
        }
    };

    // ========================================================================
    //  Gemini —— generateContent 协议
    // ========================================================================

    /// <summary>Gemini 客户端（generateContent，key 查询参数鉴权）。</summary>
    class GeminiClient final
    {
    public:
        /// <summary>API 密钥（key 查询参数）。</summary>
        String ApiKey;
        /// <summary>默认模型。</summary>
        String Model = String("gemini-2.0-flash");
        /// <summary>API 基址。</summary>
        String BaseUrl = String("https://generativelanguage.googleapis.com/v1beta");
        /// <summary>温度。</summary>
        double Temperature = std::numeric_limits<double>::quiet_NaN();
        /// <summary>system 指令（可选）。</summary>
        String SystemInstruction;
        /// <summary>底层 HTTP 客户端。</summary>
        HttpClient Client;

        /// <summary>
        /// 待回传的 functionCall 调用（name/args）：ChatWithTools 返回时填充，
        /// 序列化轨迹时按 FIFO 消费——用于把 model 消息的 functionCall 块与
        /// tool 消息的 functionResponse 块精确配对。
        /// </summary>
        Collections::List<ToolCall> pendingFunctionCalls_;

        /// <summary>对话补全。</summary>
        /// <param name="messages">消息列表（role: user/model）。</param>
        /// <returns>统一回复。</returns>
        [[nodiscard]] AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
        {
            Serialization::JsonValue body = Serialization::JsonValue::MakeObject();
            if (!SystemInstruction.IsEmpty())
            {
                Serialization::JsonValue instruction = Serialization::JsonValue::MakeObject();
                Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                Serialization::JsonValue textPart = Serialization::JsonValue::MakeObject();
                textPart.Set("text", Serialization::JsonValue(SystemInstruction));
                parts.Add(std::move(textPart));
                instruction.Set("parts", std::move(parts));
                body.Set("systemInstruction", std::move(instruction));
            }
            if (!std::isnan(Temperature))
            {
                Serialization::JsonValue generation = Serialization::JsonValue::MakeObject();
                generation.Set("temperature", Serialization::JsonValue(Temperature));
                body.Set("generationConfig", std::move(generation));
            }
            Serialization::JsonValue contentArray = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                String role = messages[index].Role;
                if (role == String("assistant"))
                {
                    role = String("model");
                }
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("role", Serialization::JsonValue(role));
                Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                Serialization::JsonValue textPart = Serialization::JsonValue::MakeObject();
                textPart.Set("text", Serialization::JsonValue(messages[index].Content));
                parts.Add(std::move(textPart));
                entry.Set("parts", std::move(parts));
                contentArray.Add(std::move(entry));
            }
            body.Set("contents", std::move(contentArray));

            const String url = BaseUrl + String("/models/") + Model + String(":generateContent?key=") +
                               ApiKey;
            HttpRequestMessage request(HttpMethod::Post(), Uri(url));
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Content = Memory::MakeShared<StringContent>(body.ToText(false, 0));

            const HttpResponseMessage response = Client.Send(request);
            Implementation::EnsureSuccess(response);
            const String responseBody = Implementation::ResponseBodyText(response);
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(responseBody, parsed) || !parsed.IsObject())
            {
                Runtime::ThrowHelper::Throw<AiRequestException>(
                    String("AI response is not valid JSON: ") + responseBody);
            }
            AiChatResult result;
            result.Raw = parsed;
            result.Model = parsed.Get("modelVersion").AsString();
            const Serialization::JsonValue candidates = parsed.Get("candidates");
            if (candidates.IsArray() && candidates.Count() > 0)
            {
                result.Content = candidates[0].Get("content").Get("parts")[0].Get("text").AsString();
                result.FinishReason = candidates[0].Get("finishReason").AsString();
            }
            const Serialization::JsonValue usage = parsed.Get("usageMetadata");
            if (usage.IsObject())
            {
                if (usage.Contains("promptTokenCount"))
                {
                    result.PromptTokens = usage.Get("promptTokenCount").AsInteger();
                }
                if (usage.Contains("candidatesTokenCount"))
                {
                    result.CompletionTokens = usage.Get("candidatesTokenCount").AsInteger();
                }
            }
            return result;
        }
        /// <summary>
        /// 工具调用对话（Gemini generateContent 协议）。tools 为
        /// ToolRegistry::ToolsJsonGemini() 的结果。
        /// </summary>
        /// <param name="messages">消息轨迹（AgentLoop 的 user/assistant/tool 序列）。</param>
        /// <param name="tools">Gemini 形状的工具定义数组。</param>
        /// <param name="model">模型标识（空 = 用默认模型）。</param>
        /// <returns>统一回复。**Raw 已归一化为 OpenAI 形状**：
        /// candidates[0].content.parts 里的 functionCall 合成为
        /// choices[0].message.tool_calls；text part 拼成 message.content；
        /// AgentLoop::Run 零改动即可驱动 Gemini 工具循环。</returns>
        /// <remarks>
        /// 协议适配要点（第 74 轮）：Gemini 的 tool 结果以 user 消息里
        /// functionResponse 块回传（OpenAI 是独立的 role=="tool" 消息）；
        /// functionResponse 需要 name，但 AgentLoop 轨迹只有结果文本——本轮
        /// 把 tool 结果作为带工具名前缀的纯文本 user 消息回传（"Tool result
        /// for &lt;name&gt;: ..."），name 从轨迹里该消息之前的 assistant
        /// functionCall 中恢复。需要精确 functionResponse 块的多轮嵌套是
        /// 已登记的后续工作。
        /// </remarks>
        [[nodiscard]] AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages,
                                                 const Serialization::JsonValue& tools,
                                                 const String& model = String())
        {
            const String effectiveModel = model.IsEmpty() ? Model : model;
            Serialization::JsonValue body = Serialization::JsonValue::MakeObject();
            if (!std::isnan(Temperature))
            {
                Serialization::JsonValue generation = Serialization::JsonValue::MakeObject();
                generation.Set("temperature", Serialization::JsonValue(Temperature));
                body.Set("generationConfig", std::move(generation));
            }
            body.Set("tools", tools);

            // systemInstruction：从轨迹的 system 消息提取（Gemini 要求独立传）；
            // model 消息后随 tool 消息时按 pendingFunctionCalls_ 精确重建
            // functionCall / functionResponse 块（协议精确的多轮工具往返）。
            Serialization::JsonValue contentArray = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                const AiChatMessage& message = messages[index];
                if (message.Role == String("system"))
                {
                    Serialization::JsonValue instruction = Serialization::JsonValue::MakeObject();
                    Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                    Serialization::JsonValue textPart = Serialization::JsonValue::MakeObject();
                    textPart.Set("text", Serialization::JsonValue(message.Content));
                    parts.Add(std::move(textPart));
                    instruction.Set("parts", std::move(parts));
                    body.Set("systemInstruction", std::move(instruction));
                    continue;
                }

                if (message.Role == String("assistant"))
                {
                    SizeType followingTools = 0;
                    while (index + 1 + followingTools < messages.Count() &&
                           messages[index + 1 + followingTools].Role == String("tool"))
                    {
                        ++followingTools;
                    }

                    String role = String("model");
                    Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                    entry.Set("role", Serialization::JsonValue(role));

                    if (followingTools > 0 && pendingFunctionCalls_.Count() > 0)
                    {
                        // parts = [text?, functionCall...]：块数组形式
                        Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                        if (!message.Content.IsEmpty())
                        {
                            Serialization::JsonValue textPart =
                                Serialization::JsonValue::MakeObject();
                            textPart.Set("text", Serialization::JsonValue(message.Content));
                            parts.Add(std::move(textPart));
                        }
                        const SizeType replay = std::min(
                            followingTools, pendingFunctionCalls_.Count());
                        for (SizeType k = 0; k < replay; ++k)
                        {
                            const ToolCall& call = pendingFunctionCalls_[k];
                            Serialization::JsonValue callPart =
                                Serialization::JsonValue::MakeObject();
                            Serialization::JsonValue functionCall =
                                Serialization::JsonValue::MakeObject();
                            functionCall.Set("name", Serialization::JsonValue(call.Name));
                            functionCall.Set("args", call.Arguments);
                            callPart.Set("functionCall", std::move(functionCall));
                            parts.Add(std::move(callPart));
                        }
                        entry.Set("parts", std::move(parts));
                        contentArray.Add(std::move(entry));
                        continue;
                    }

                    Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                    Serialization::JsonValue textPart = Serialization::JsonValue::MakeObject();
                    textPart.Set("text", Serialization::JsonValue(message.Content));
                    parts.Add(std::move(textPart));
                    entry.Set("parts", std::move(parts));
                    contentArray.Add(std::move(entry));
                    continue;
                }

                if (message.Role == String("tool"))
                {
                    // functionResponse 块：FIFO 弹出对应的 functionCall
                    Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                    entry.Set("role", Serialization::JsonValue(String("user")));
                    Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                    Serialization::JsonValue responsePart = Serialization::JsonValue::MakeObject();
                    Serialization::JsonValue functionResponse =
                        Serialization::JsonValue::MakeObject();
                    if (pendingFunctionCalls_.Count() > 0)
                    {
                        functionResponse.Set("name",
                                             Serialization::JsonValue(pendingFunctionCalls_[0].Name));
                        pendingFunctionCalls_.Erase(pendingFunctionCalls_.Begin());
                    }
                    Serialization::JsonValue responseValue = Serialization::JsonValue::MakeObject();
                    responseValue.Set("result", Serialization::JsonValue(message.Content));
                    functionResponse.Set("response", std::move(responseValue));
                    responsePart.Set("functionResponse", std::move(functionResponse));
                    parts.Add(std::move(responsePart));
                    entry.Set("parts", std::move(parts));
                    contentArray.Add(std::move(entry));
                    continue;
                }

                String role = message.Role == String("assistant") ? String("model")
                                                                  : String("user");
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("role", Serialization::JsonValue(role));
                Serialization::JsonValue parts = Serialization::JsonValue::MakeArray();
                Serialization::JsonValue textPart = Serialization::JsonValue::MakeObject();
                textPart.Set("text", Serialization::JsonValue(message.Content));
                parts.Add(std::move(textPart));
                entry.Set("parts", std::move(parts));
                contentArray.Add(std::move(entry));
            }
            body.Set("contents", std::move(contentArray));

            const String url = BaseUrl + String("/models/") + effectiveModel +
                               String(":generateContent?key=") + ApiKey;
            HttpRequestMessage request(HttpMethod::Post(), Uri(url));
            request.Headers.Add(String("Content-Type"), String("application/json"));
            request.Content = Memory::MakeShared<StringContent>(body.ToText(false, 0));

            const HttpResponseMessage response = Client.Send(request);
            Implementation::EnsureSuccess(response);
            const String responseBody = Implementation::ResponseBodyText(response);
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(responseBody, parsed) || !parsed.IsObject())
            {
                Runtime::ThrowHelper::Throw<AiRequestException>(
                    String("AI response is not valid JSON: ") + responseBody);
            }

            // 解析 candidates[0].content.parts：text 与 functionCall
            String textContent;
            Serialization::JsonValue candidates = parsed.Get("candidates");
            if (candidates.IsArray() && candidates.Count() > 0)
            {
                const Serialization::JsonValue parts =
                    candidates[0].Get("content").Get("parts");
                if (parts.IsArray())
                {
                    for (SizeType index = 0; index < parts.Count(); ++index)
                    {
                        const Serialization::JsonValue text =
                            parts[index].Get("text");
                        if (text.IsString())
                        {
                            textContent = textContent + text.AsString();
                        }
                    }
                }
            }
            const Serialization::JsonValue finishReason =
                candidates.Count() > 0
                    ? candidates[0].Get("finishReason")
                    : Serialization::JsonValue();

            // 协议归一：把 Gemini 响应转换为 OpenAI 形状的 Raw
            const Collections::List<ToolCall> functionCalls =
                ToolRegistry::ParseFunctionCalls(parsed);
            // 状态机：本轮有 functionCall → 记录待回传；无 → 清空。
            pendingFunctionCalls_.Clear();
            for (SizeType index = 0; index < functionCalls.Count(); ++index)
            {
                pendingFunctionCalls_.Add(functionCalls[index]);
            }
            Serialization::JsonValue normalized = Serialization::JsonValue::MakeObject();
            Serialization::JsonValue choices = Serialization::JsonValue::MakeArray();
            Serialization::JsonValue choice = Serialization::JsonValue::MakeObject();
            Serialization::JsonValue message = Serialization::JsonValue::MakeObject();
            message.Set("role", Serialization::JsonValue(String("assistant")));
            message.Set("content", Serialization::JsonValue(textContent));
            if (functionCalls.Count() > 0)
            {
                Serialization::JsonValue toolCalls = Serialization::JsonValue::MakeArray();
                for (SizeType index = 0; index < functionCalls.Count(); ++index)
                {
                    Serialization::JsonValue call = Serialization::JsonValue::MakeObject();
                    call.Set("id", Serialization::JsonValue(static_cast<UInt64>(index)));
                    call.Set("type", Serialization::JsonValue(String("function")));
                    Serialization::JsonValue function = Serialization::JsonValue::MakeObject();
                    function.Set("name", Serialization::JsonValue(functionCalls[index].Name));
                    function.Set("arguments", Serialization::JsonValue(
                        functionCalls[index].Arguments.ToText(false, 0)));
                    call.Set("function", std::move(function));
                    toolCalls.Add(std::move(call));
                }
                message.Set("tool_calls", std::move(toolCalls));
            }
            choice.Set("message", std::move(message));
            choices.Add(std::move(choice));
            normalized.Set("choices", std::move(choices));

            AiChatResult result;
            result.Raw = std::move(normalized);
            result.Content = textContent;
            result.Model = effectiveModel;
            if (finishReason.IsString())
            {
                result.FinishReason = finishReason.AsString();
            }
            const Serialization::JsonValue usageMetadata = parsed.Get("usageMetadata");
            if (usageMetadata.IsObject())
            {
                if (usageMetadata.Contains("promptTokenCount"))
                {
                    result.PromptTokens = usageMetadata.Get("promptTokenCount").AsInteger();
                }
                if (usageMetadata.Contains("candidatesTokenCount"))
                {
                    result.CompletionTokens =
                        usageMetadata.Get("candidatesTokenCount").AsInteger();
                }
            }
            return result;
        }
    };
}  // namespace ASL::Agent
