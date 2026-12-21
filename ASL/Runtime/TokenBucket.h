// ASL/Runtime/TokenBucket.h
// 令牌桶限流
#ifndef ASL_RUNTIME_TOKENBUCKET_H
#define ASL_RUNTIME_TOKENBUCKET_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>令牌桶限流工具。</summary>
    class TokenBucket final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TokenBucket() = delete;
        /// <summary>按时间步补充令牌并尝试扣减请求数量。</summary>
        /// <param name="tokens">当前令牌数引用。</param>
        /// <param name="capacity">桶容量。</param>
        /// <param name="refillPerTick">每个时间步补充量。</param>
        /// <param name="lastTick">上次刷新时刻引用。</param>
        /// <param name="now">当前时刻。</param>
        /// <param name="request">本次请求令牌数。</param>
        /// <returns>令牌足够并成功扣减返回 true。</returns>
        [[nodiscard]] static bool Consume(UInt32& tokens, UInt32 capacity, UInt32 refillPerTick,
                                          UInt32& lastTick, UInt32 now, UInt32 request)
        {
            if (now > lastTick)
            {
                const UInt32 elapsed = now - lastTick;
                UInt32 add = elapsed * refillPerTick;
                if (capacity >= tokens && add > capacity - tokens) { add = capacity - tokens; }
                tokens = (tokens > capacity - add) ? capacity : tokens + add;
                lastTick = now;
            }
            if (request > tokens) { return false; }
            tokens -= request;
            return true;
        }
    };
}
#endif  // ASL_RUNTIME_TOKENBUCKET_H
