// ASL/Collections/RingIndex.h
// 环形下标推进
#ifndef ASL_COLLECTIONS_RINGINDEX_H
#define ASL_COLLECTIONS_RINGINDEX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>环形下标推进工具。</summary>
    class RingIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RingIndex() = delete;
        /// <summary>在指定大小的环上推进下标，避免加法溢出。</summary>
        /// <param name="index">当前下标，可大于 size。</param>
        /// <param name="delta">前进步数。</param>
        /// <param name="size">环大小，需大于 0。</param>
        /// <returns>推进后的新下标；size 为 0 返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Advance(SizeType index, SizeType delta, SizeType size)
        {
            if (size == 0) { return InvalidIndex; }
            const SizeType base = index % size;
            const SizeType step = delta % size;
            return base >= size - step ? base - (size - step) : base + step;
        }
    };
}
#endif  // ASL_COLLECTIONS_RINGINDEX_H
