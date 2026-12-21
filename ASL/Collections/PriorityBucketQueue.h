// ASL/Collections/PriorityBucketQueue.h
// 优先级桶计数队列
#ifndef ASL_COLLECTIONS_PRIORITYBUCKETQUEUE_H
#define ASL_COLLECTIONS_PRIORITYBUCKETQUEUE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>优先级桶计数队列工具。</summary>
    class PriorityBucketQueue final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PriorityBucketQueue() = delete;
        /// <summary>在桶计数数组中入队一个整数优先级。</summary>
        /// <param name="counts">各优先级桶的计数数组。</param>
        /// <param name="bucketCount">桶数量。</param>
        /// <param name="priority">优先级下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool Push(UInt32* counts, SizeType bucketCount, UInt32 priority)
        {
            if (priority >= bucketCount) { return false; }
            ++counts[priority];
            return true;
        }
        /// <summary>从最高优先级非空桶中出队一个元素。</summary>
        /// <param name="counts">各优先级桶的计数数组。</param>
        /// <param name="bucketCount">桶数量。</param>
        /// <param name="priority">输出出队优先级。</param>
        /// <returns>队列非空返回 true。</returns>
        [[nodiscard]] static bool Pop(UInt32* counts, SizeType bucketCount, UInt32& priority)
        {
            for (SizeType i = bucketCount; i > 0; --i)
            {
                if (counts[i - 1] > 0)
                {
                    --counts[i - 1];
                    priority = static_cast<UInt32>(i - 1);
                    return true;
                }
            }
            return false;
        }
    };
}
#endif  // ASL_COLLECTIONS_PRIORITYBUCKETQUEUE_H
