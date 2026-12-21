// ASL/Collections/RoundRobinSelector.h
// 轮询游标
#ifndef ASL_COLLECTIONS_ROUNDROBINSELECTOR_H
#define ASL_COLLECTIONS_ROUNDROBINSELECTOR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>轮询游标工具。</summary>
    class RoundRobinSelector final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RoundRobinSelector() = delete;
        /// <summary>返回当前游标并将其循环推进到下一位置。</summary>
        /// <param name="cursor">游标引用，函数内取模更新。</param>
        /// <param name="count">可选总数。</param>
        /// <returns>count 为 0 时返回 InvalidIndex，否则返回推进前的下标。</returns>
        [[nodiscard]] static SizeType Next(SizeType& cursor, SizeType count)
        {
            if (count == 0) { return InvalidIndex; }
            const SizeType chosen = cursor % count;
            cursor = (chosen + 1) % count;
            return chosen;
        }
    };
}
#endif  // ASL_COLLECTIONS_ROUNDROBINSELECTOR_H
