#pragma once

/// <summary>
/// ASL/Agent/AgentSession.h —— 多轮对话的会话状态（header-only）。
///
/// AgentLoop::Run 每次返回的是"一轮"的完整 Messages 轨迹；AgentSession 在其上
/// 增加"跨轮"语义：把历史消息留在同一个容器里、按上限裁剪、并可导出/恢复为
/// JSON 快照，便于把一次多轮对话原样存档、在别处复现与调试。
///
/// 设计约定：
///   1. 系统提示以"首条 role == system 的消息"为唯一真相源，不额外存一份字段，
///      这样 Trim 与 JSON 恢复后 SystemPrompt() 仍然自洽。
///   2. messages_ 始终保存完整轨迹（含 system 消息）；JSON 快照里的 messages
///      数组同样是完整轨迹，system 字段只是同一内容的可读副本。
///   3. ToolCallId 随快照往返；ToolCalls 属于协议旁路数据，刻意不序列化。
///
/// 仅依赖 Core/Types.h、String.h、Collections/List.h、Serialization/Json.h 与
/// Agent/AiClients.h（以及标准库 &lt;utility&gt;）。
/// </summary>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "AiClients.h"

#include <utility>

namespace ASL::Agent
{
    /// <summary>
    /// 会话状态：跨轮保留历史、按上限裁剪、JSON 快照/恢复。
    /// 不持有任何外部资源，拷贝即得到独立的会话副本。
    /// </summary>
    class AgentSession final
    {
    public:
        /// <summary>构造空会话（Messages 为空，SystemPrompt 为空）。</summary>
        AgentSession() noexcept = default;

        /// <summary>构造带系统提示的会话（插入一条 role=system 的消息）。</summary>
        /// <param name="systemPrompt">系统提示词。</param>
        explicit AgentSession(StringView systemPrompt)
        {
            SetSystemPrompt(systemPrompt);
        }

        /// <summary>
        /// 设置系统提示：更新首条 system 消息的 Content；不存在则插入为第一条。
        /// 已有 system 消息时消息条数不变，也不会重复制造系统消息。
        /// </summary>
        /// <param name="prompt">新的系统提示词。</param>
        void SetSystemPrompt(StringView prompt)
        {
            const SizeType index = SystemMessageIndex();
            if (index != ASL::InvalidIndex)
            {
                messages_[index].Content = String(prompt);
                return;
            }

            AiChatMessage message;
            message.Role = String("system");
            message.Content = String(prompt);
            messages_.Insert(messages_.Begin(), std::move(message));
        }

        /// <summary>取系统提示（首条 system 消息的 Content）；没有则返回空串。</summary>
        /// <returns>系统提示词。</returns>
        [[nodiscard]] String SystemPrompt() const noexcept
        {
            const SizeType index = SystemMessageIndex();
            if (index != ASL::InvalidIndex)
            {
                return messages_[index].Content;
            }
            return String();
        }

        /// <summary>追加一条完整消息（保留 ToolCallId / ToolCalls）。</summary>
        /// <param name="message">待追加的消息。</param>
        void Append(const AiChatMessage& message)
        {
            messages_.Add(message);
        }

        /// <summary>按角色与内容追加一条消息（ToolCallId 为空）。</summary>
        /// <param name="role">角色文本。</param>
        /// <param name="content">内容文本。</param>
        void Append(StringView role, StringView content)
        {
            AiChatMessage message;
            message.Role = String(role);
            message.Content = String(content);
            messages_.Add(std::move(message));
        }

        /// <summary>当前完整消息轨迹（含 system 消息）的只读引用。</summary>
        /// <returns>消息列表。</returns>
        [[nodiscard]] const Collections::List<AiChatMessage>& Messages() const noexcept
        {
            return messages_;
        }

        /// <summary>当前消息条数（含 system 消息）。</summary>
        /// <returns>条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return messages_.Count();
        }

        /// <summary>
        /// 裁剪历史：保留 system 消息 + 最近 maxMessages 条非 system 消息。
        /// maxMessages=0 时只剩 system（没有 system 时则清空）。其余更早的消息
        /// 按原顺序丢弃；保留下来的消息顺序不变。额外的 system 消息（如果有）
        /// 不参与"最近 maxMessages"计数，也不被保留，确保至多一条 system。
        /// </summary>
        /// <param name="maxMessages">保留的非 system 消息上限。</param>
        void Trim(SizeType maxMessages)
        {
            const SizeType systemIndex = SystemMessageIndex();
            Collections::List<AiChatMessage> trimmed;
            trimmed.Reserve((systemIndex != ASL::InvalidIndex ? 1u : 0u) +
                            (maxMessages < messages_.Count() ? maxMessages : messages_.Count()));

            if (systemIndex != ASL::InvalidIndex)
            {
                trimmed.Add(messages_[systemIndex]);
            }

            /// <summary>先数非 system 消息总数，算出需要跳过的最老条目数。</summary>
            SizeType otherCount = 0;
            for (SizeType index = 0; index < messages_.Count(); ++index)
            {
                if (index != systemIndex)
                {
                    ++otherCount;
                }
            }
            const SizeType skip = otherCount > maxMessages ? otherCount - maxMessages : 0;

            /// <summary>按原顺序追加窗口内的非 system 消息。</summary>
            SizeType seen = 0;
            for (SizeType index = 0; index < messages_.Count(); ++index)
            {
                if (index == systemIndex)
                {
                    continue;
                }
                if (seen >= skip)
                {
                    trimmed.Add(messages_[index]);
                }
                ++seen;
            }

            messages_.Swap(trimmed);
        }

        /// <summary>
        /// 生成快照：{"system":"...","messages":[{"role":...,"content":...,
        /// "tool_call_id":...}]}。messages 数组是完整轨迹（含 system 消息），
        /// system 字段是同一提示词的可读副本。ToolCalls 刻意不序列化——它属于
        /// assistant 携带的协议旁路数据，会话快照只需可回放的文本轨迹与
        /// tool_call_id；恢复后 ToolCalls 为空 JsonValue（null）。
        /// </summary>
        /// <returns>快照 JSON（对象）。</returns>
        [[nodiscard]] Serialization::JsonValue ToJson() const
        {
            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();
            root.Set("system", Serialization::JsonValue(SystemPrompt()));

            Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
            const SizeType messages_Count = messages_.Count();
            for (SizeType index = 0; index < messages_Count; ++index)
            {
                const AiChatMessage& message = messages_[index];
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("role", Serialization::JsonValue(message.Role));
                entry.Set("content", Serialization::JsonValue(message.Content));
                /// <remarks>tool_call_id 原样保留，供恢复后的 tool 消息继续发给兼容 API。</remarks>
                entry.Set("tool_call_id", Serialization::JsonValue(message.ToolCallId));
                array.Add(entry);
            }
            root.Set("messages", array);
            return root;
        }

        /// <summary>
        /// 从快照恢复。严格校验：json 必须是对象，必须含 messages 数组，且每条
        /// 消息必须是含字符串 role 与字符串 content 的对象（tool_call_id 可选，
        /// 出现时须为字符串）。任何校验失败都返回 false 且不触碰 result；
        /// system 字段不单独解析，SystemPrompt() 由恢复出的 system 消息派生。
        /// </summary>
        /// <param name="json">快照 JSON。</param>
        /// <param name="result">恢复目标；仅成功时被写入。</param>
        /// <returns>成功为 true，否则为 false。</returns>
        [[nodiscard]] static bool TryFromJson(const Serialization::JsonValue& json,
                                              AgentSession& result)
        {
            if (!json.IsObject())
            {
                return false;
            }

            const Serialization::JsonValue* messagesJson = json.Find("messages");
            if (messagesJson == nullptr || !messagesJson->IsArray())
            {
                return false;
            }

            /// <summary>先解析到临时列表，全部通过后再赋给 result，避免写脏。</summary>
            Collections::List<AiChatMessage> parsed;
            for (SizeType index = 0; index < messagesJson->Count(); ++index)
            {
                const Serialization::JsonValue& entry = (*messagesJson)[index];
                if (!entry.IsObject())
                {
                    return false;
                }
                const Serialization::JsonValue* role = entry.Find("role");
                const Serialization::JsonValue* content = entry.Find("content");
                if (role == nullptr || content == nullptr ||
                    !role->IsString() || !content->IsString())
                {
                    return false;
                }

                AiChatMessage message;
                message.Role = role->AsString();
                message.Content = content->AsString();
                const Serialization::JsonValue* toolCallId = entry.Find("tool_call_id");
                if (toolCallId != nullptr && toolCallId->IsString())
                {
                    message.ToolCallId = toolCallId->AsString();
                }
                parsed.Add(std::move(message));
            }

            result.messages_.Swap(parsed);
            return true;
        }

        /// <summary>清空会话（消息数归零，SystemPrompt 随之为空）。</summary>
        void Clear() noexcept
        {
            messages_.Clear();
        }

    private:
        /// <summary>查找首条 system 消息的下标。</summary>
        /// <returns>找到返回下标，否则返回 ASL::InvalidIndex。</returns>
        [[nodiscard]] SizeType SystemMessageIndex() const noexcept
        {
            for (SizeType index = 0; index < messages_.Count(); ++index)
            {
                if (messages_[index].Role == String("system"))
                {
                    return index;
                }
            }
            return ASL::InvalidIndex;
        }

        /// <summary>完整消息轨迹；首条 system 消息（若存在）即系统提示。</summary>
        Collections::List<AiChatMessage> messages_;
    };
}
