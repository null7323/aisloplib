// ASL/Runtime/Backoff.h
// 指数退避延迟：2^attempt * base 并钳制到上限
#ifndef ASL_RUNTIME_BACKOFF_H
#define ASL_RUNTIME_BACKOFF_H

#include "../Core/Types.h"

namespace ASL::Runtime
{
    /// <summary>指数退避计算工具。</summary>
    class Backoff final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Backoff() = delete;

        /// <summary>计算第 attempt 次重试的延迟毫秒数。</summary>
        /// <param name="attempt">从 0 开始的重试序号。</param>
        /// <param name="baseMs">首次基础延迟。</param>
        /// <param name="maxMs">延迟上限。</param>
        /// <returns>延迟毫秒数。</returns>
        [[nodiscard]] static UInt64 Delay(SizeType attempt, UInt64 baseMs,
                                            UInt64 maxMs) noexcept
        {
            if (baseMs == 0 || maxMs == 0) { return 0; }
            UInt64 value = baseMs;
            for (SizeType i = 0; i < attempt; ++i)
            {
                if (value >= maxMs) { return maxMs; }
                if (value > maxMs / 2) { return maxMs; }
                value *= 2;
            }
            return value < maxMs ? value : maxMs;
        }
    };
}  // namespace ASL::Runtime

#endif  // ASL_RUNTIME_BACKOFF_H
