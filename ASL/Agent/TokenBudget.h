#pragma once

/// <summary>
/// ASL/Agent/TokenBudget.h —— 聊天 token 用量累计与预算闸口（header-only）。
/// </summary>
/// <remarks>
/// Record 累计每次 Chat 的 prompt / completion 用量；Remaining 与 CanSpend
/// 在下一步之前判定是否还能继续；Estimate 在无 usage 字段时做粗略估算。
/// 仅依赖 Core/Types.h、String.h、AiClients.h。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "AiClients.h"

namespace ASL::Agent
{
    /// <summary>累计 Chat 的 token 用量，并在超出预算时拒绝下一步。</summary>
    /// <remarks>
    /// 上限为 0（构造/配置时把负数也归一化为 0）表示无限制：此时
    /// <c>Remaining()</c> 恒为 -1，<c>CanSpend()</c> 对任意值返回 true。
    /// 计数只在 <c>Record()</c> 时累加；API 未提供的计数（-1）按 0 计。
    /// </remarks>
    class TokenBudget final
    {
    public:
        /// <summary>默认构造：无预算上限，计数清零。</summary>
        TokenBudget() noexcept = default;

        /// <summary>以给定上限构造（0 或负数表示无限制）。</summary>
        /// <param name="maxTokens">token 预算上限；非正数归一化为无限制。</param>
        explicit TokenBudget(Int64 maxTokens) noexcept
        {
            Configure(maxTokens);
        }

        /// <summary>重设预算上限，不清除已累计的计数。</summary>
        /// <param name="maxTokens">token 预算上限；0 或负数表示无限制。</param>
        void Configure(Int64 maxTokens) noexcept
        {
            maxTokens_ = maxTokens > 0 ? maxTokens : 0;
        }

        /// <summary>当前预算上限；0 表示无限制。</summary>
        /// <returns>预算上限。</returns>
        [[nodiscard]] Int64 MaxTokens() const noexcept
        {
            return maxTokens_;
        }

        /// <summary>累计的输入 token 数。</summary>
        /// <returns>输入 token 数。</returns>
        [[nodiscard]] Int64 PromptTokens() const noexcept
        {
            return promptTokens_;
        }

        /// <summary>累计的输出 token 数。</summary>
        /// <returns>输出 token 数。</returns>
        [[nodiscard]] Int64 CompletionTokens() const noexcept
        {
            return completionTokens_;
        }

        /// <summary>累计总 token 数（输入 + 输出）。</summary>
        /// <returns>总 token 数。</returns>
        [[nodiscard]] Int64 TotalTokens() const noexcept
        {
            return promptTokens_ + completionTokens_;
        }

        /// <summary>剩余可用 token 数；无限制返回 -1，超限后可为负。</summary>
        /// <returns>剩余额度。</returns>
        [[nodiscard]] Int64 Remaining() const noexcept
        {
            return maxTokens_ == 0 ? -1 : maxTokens_ - TotalTokens();
        }

        /// <summary>
        /// 记录一次 Chat 用量；未知字段（-1）按 0 计。超出预算时仍照常累加，
        /// 但返回 false，调用方可据此停止循环。
        /// </summary>
        /// <param name="result">一次 Chat 的返回结果。</param>
        /// <returns>本次之后仍在预算内为 true；已超预算为 false。</returns>
        [[nodiscard]] bool Record(const AiChatResult& result)
        {
            if (result.PromptTokens > 0)
            {
                promptTokens_ += result.PromptTokens;
            }
            if (result.CompletionTokens > 0)
            {
                completionTokens_ += result.CompletionTokens;
            }
            return CanSpend(0);
        }

        /// <summary>判断给定估算量能否在剩余额度内支出。</summary>
        /// <param name="estimate">预计要消耗的 token 数。</param>
        /// <returns>无限制，或 estimate 不超过剩余额度时为 true。</returns>
        [[nodiscard]] bool CanSpend(Int64 estimate) const noexcept
        {
            return maxTokens_ == 0 || estimate <= Remaining();
        }

        /// <summary>清空累计计数，保留当前预算配置。</summary>
        void Reset() noexcept
        {
            promptTokens_ = 0;
            completionTokens_ = 0;
        }

        /// <summary>
        /// 粗略估算文本 token 数：每 4 个 ASCII 字符约 1 token；
        /// 每个非 ASCII 码点（CJK 等）按 1 token 计。
        /// </summary>
        /// <remarks>
        /// 非 ASCII 码点按 UTF-8 续字节跳过，保证「你好」这类三字节汉字
        /// 每字只计 1 token，而不是按字节数计。
        /// </remarks>
        /// <param name="text">待估算文本（UTF-8）。</param>
        /// <returns>估算 token 数；空文本为 0。</returns>
        [[nodiscard]] static Int64 Estimate(StringView text) noexcept
        {
            const char* const data = text.Data();
            const SizeType length = text.Length();

            Int64 tokens = 0;
            Int64 asciiChars = 0;
            SizeType index = 0;
            while (index < length)
            {
                const unsigned char leading = static_cast<unsigned char>(data[index]);
                if (leading < 0x80)
                {
                    ++asciiChars;
                    ++index;
                    continue;
                }

                ++tokens;
                ++index;
                while (index < length &&
                       (static_cast<unsigned char>(data[index]) & 0xC0) == 0x80)
                {
                    ++index;
                }
            }
            return tokens + asciiChars / 4;
        }

    private:
        /// <summary>预算上限，0 表示无限制。</summary>
        Int64 maxTokens_ = 0;
        /// <summary>累计输入 token 数。</summary>
        Int64 promptTokens_ = 0;
        /// <summary>累计输出 token 数。</summary>
        Int64 completionTokens_ = 0;
    };
}  // namespace ASL::Agent
