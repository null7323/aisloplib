// ASL/Scripting/ExecutionBudget.h
// 脚本执行步数预算：消耗、剩余与耗尽判定
#ifndef ASL_SCRIPTING_EXECUTIONBUDGET_H
#define ASL_SCRIPTING_EXECUTIONBUDGET_H
#include "../Core/Types.h"
namespace ASL::Scripting
{
    /// <summary>执行步数预算计数器。</summary>
    class ExecutionBudget final
    {
    public:
        /// <summary>构造零预算</summary>
        ExecutionBudget() = default;
        /// <summary>重置预算总额与剩余。</summary>
        /// <param name="limit">总步数上限。</param>
        void Reset(SizeType limit) noexcept { limit_ = limit; remaining_ = limit; }
        /// <summary>消耗步数。</summary>
        /// <param name="cost">本次消耗步数。</param>
        /// <returns>预算足够并扣除返回 true；不足不扣除。</returns>
        [[nodiscard]] bool Consume(SizeType cost) noexcept
        {
            if (cost > remaining_) { return false; }
            remaining_ -= cost;
            return true;
        }
        /// <summary>剩余步数。</summary>
        /// <returns>剩余额度。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept { return remaining_; }
        /// <summary>总步数上限。</summary>
        /// <returns>初始额度。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return limit_; }
        /// <summary>是否已耗尽。</summary>
        /// <returns>剩余为 0 返回 true。</returns>
        [[nodiscard]] bool Exhausted() const noexcept { return remaining_ == 0; }
    private:
        SizeType limit_ = 0;
        SizeType remaining_ = 0;
    };
}
#endif  // ASL_SCRIPTING_EXECUTIONBUDGET_H
