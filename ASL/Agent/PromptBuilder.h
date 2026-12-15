#pragma once

// ============================================================================
//  ASL/Agent/PromptBuilder.h
//  LLM 提示词构造小工具（header-only）
//
//    * Render        —— {{name}} 模板变量替换（未知变量原样保留）
//    * Build         —— 构造 [system, user] 两条消息（system 为空则省略）
//    * Append        —— 追加一条任意角色的消息，便于多轮构造
//    * ToTranscript  —— 把对话拼成单个可读文本（调试用）
//    * Truncate      —— 按字符数截断，尾部追加 "..."
//
//  仅依赖 Core/Types.h、String.h、Collections/List.h、AiClients.h 与标准库。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "AiClients.h"

#include <utility>

namespace ASL::Agent
{
    /// <summary>提示词模板与聊天消息的构造辅助（全静态、无状态）。</summary>
    class PromptBuilder final
    {
    public:
        /// <summary>
        /// 模板变量替换：把 <c>{{name}}</c> 形态的占位符替换为同名变量的值。
        /// 支持同一变量多次出现；变量名不含 '}'；未知变量保留 <c>{{...}}</c> 原样。
        /// </summary>
        /// <param name="templateText">模板文本。</param>
        /// <param name="variables">变量名到值的映射。</param>
        /// <returns>替换后的文本。</returns>
        [[nodiscard]] static String Render(StringView templateText,
                                           const Collections::List<std::pair<String, String>>& variables)
        {
            const SizeType length = templateText.Length();
            String result;
            SizeType cursor = 0;

            while (cursor < length)
            {
                const SizeType open = FindMarker(templateText, '{', '{', cursor);
                if (open == NPos)
                {
                    result.Append(templateText.Data() + cursor, length - cursor);
                    break;
                }

                // 复制占位符之前的普通文本
                result.Append(templateText.Data() + cursor, open - cursor);

                const SizeType close = FindMarker(templateText, '}', '}', open + 2);
                if (close == NPos)
                {
                    // 没有闭合标记：剩余部分按原样保留
                    result.Append(templateText.Data() + open, length - open);
                    break;
                }

                const SizeType nameStart = open + 2;
                const SizeType nameLength = close - nameStart;
                StringView name = templateText.SubView(nameStart, nameLength);

                bool replaced = false;
                for (SizeType index = 0; index < variables.Count(); ++index)
                {
                    const auto& variable = variables[index];
                    StringView key = variable.first;
                    if (key == name)
                    {
                        result.Append(variable.second.Data(), variable.second.Length());
                        replaced = true;
                        break;
                    }
                }

                if (!replaced)
                {
                    // 未知变量：保留 {{name}} 原文
                    result.Append(templateText.Data() + open, close + 2 - open);
                }

                cursor = close + 2;
            }

            return result;
        }

        /// <summary>
        /// 构造 [system, user] 两条消息；system 为空时省略该条，仅返回 user 一条。
        /// </summary>
        /// <param name="systemPrompt">系统提示词（可为空）。</param>
        /// <param name="userPrompt">用户提示词。</param>
        /// <returns>消息列表。</returns>
        [[nodiscard]] static Collections::List<AiChatMessage> Build(StringView systemPrompt,
                                                                    StringView userPrompt)
        {
            Collections::List<AiChatMessage> messages;

            if (!systemPrompt.IsEmpty())
            {
                AiChatMessage systemMessage;
                systemMessage.Role = String("system");
                systemMessage.Content = String(systemPrompt);
                messages.Add(systemMessage);
            }

            AiChatMessage userMessage;
            userMessage.Role = String("user");
            userMessage.Content = String(userPrompt);
            messages.Add(userMessage);

            return messages;
        }

        /// <summary>在已有消息列表末尾追加一条消息（role 允许任意字符串）。</summary>
        /// <param name="messages">目标消息列表。</param>
        /// <param name="role">角色（system / user / assistant / tool 等）。</param>
        /// <param name="content">消息内容。</param>
        static void Append(Collections::List<AiChatMessage>& messages,
                           StringView role, StringView content)
        {
            AiChatMessage message;
            message.Role = String(role);
            message.Content = String(content);
            messages.Add(message);
        }

        /// <summary>把对话拼成单个可读文本，每行形如 "role: content\n"。</summary>
        /// <param name="messages">消息列表。</param>
        /// <returns>可读文本。</returns>
        [[nodiscard]] static String ToTranscript(const Collections::List<AiChatMessage>& messages)
        {
            String transcript;
            for (SizeType index = 0; index < messages.Count(); ++index)
            {
                const AiChatMessage& message = messages[index];
                transcript.Append(message.Role.Data(), message.Role.Length());
                transcript.Append(": ");
                transcript.Append(message.Content.Data(), message.Content.Length());
                transcript.Append('\n');
            }
            return transcript;
        }

        /// <summary>
        /// 截断过长文本（按字符数），尾部追加 "..."。maxChars 为 0 时返回空串；
        /// 文本长度不超过 maxChars 时原样返回。
        /// </summary>
        /// <param name="text">源文本。</param>
        /// <param name="maxChars">保留的最大字符数。</param>
        /// <returns>截断后的文本。</returns>
        [[nodiscard]] static String Truncate(StringView text, SizeType maxChars)
        {
            if (maxChars == 0) { return String(); }

            const SizeType length = text.Length();
            if (length <= maxChars) { return String(text); }

            String result;
            result.Append(text.Data(), maxChars);
            result.Append("...");
            return result;
        }

    private:
        /// <summary>无效下标常量（ SizeType 最大值 ）。</summary>
        static constexpr SizeType NPos = static_cast<SizeType>(-1);

        /// <summary>从 from 起查找相邻的两个字符标记，未找到返回 NPos。</summary>
        /// <param name="text">待扫描视图。</param>
        /// <param name="first">第一个字符。</param>
        /// <param name="second">第二个字符。</param>
        /// <param name="from">起始下标。</param>
        /// <returns>匹配位置或 NPos。</returns>
        static SizeType FindMarker(StringView text, char first, char second, SizeType from) noexcept
        {
            const SizeType length = text.Length();
            for (SizeType index = from; index + 1 < length; ++index)
            {
                if (text[index] == first && text[index + 1] == second) { return index; }
            }
            return NPos;
        }
    };
}
