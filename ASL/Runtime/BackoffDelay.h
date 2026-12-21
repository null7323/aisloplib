// ASL/Runtime/BackoffDelay.h
// 指数退避延时
#ifndef ASL_RUNTIME_BACKOFFDELAY_H
#define ASL_RUNTIME_BACKOFFDELAY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>指数退避延时工具。</summary>
    class BackoffDelay final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BackoffDelay() = delete;
        /// <summary>按重试次数计算有上限的指数退避毫秒数。</summary>
        /// <param name="attempt">重试次数（从 0 开始）。</param>
        /// <param name="baseMillis">基础延时毫秒数。</param>
        /// <param name="maxMillis">最大延时毫秒数。</param>
        /// <returns>退避延时毫秒数；baseMillis 为 0 时返回 0。</returns>
        [[nodiscard]] static UInt32 Compute(UInt32 attempt, UInt32 baseMillis, UInt32 maxMillis)
        {
            if (baseMillis == 0) { return 0; }
            UInt32 delay = baseMillis;
            for (UInt32 i = 0; i < attempt; ++i)
            {
                if (delay >= maxMillis) { return maxMillis; }
                delay = (delay > maxMillis / 2) ? maxMillis : delay * 2;
            }
            return delay > maxMillis ? maxMillis : delay;
        }
    };
}
#endif  // ASL_RUNTIME_BACKOFFDELAY_H
