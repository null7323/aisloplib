// ASL/Collections/SmallMapLinear.h
// 小容量线性探测映射
#ifndef ASL_COLLECTIONS_SMALLLINEARMAP_H
#define ASL_COLLECTIONS_SMALLLINEARMAP_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>无分配的线性探测映射（键 UInt32，值 Int32）。</summary>
    /// <remarks>
    /// 容量取 2 的幂，使用 0xFFFFFFFF 作为空槽标记；表由调用方提供，
    /// 适合"一次请求内最多几十个键"的场景，避免建立完整 Dictionary。
    /// </remarks>
    class SmallMapLinear final
    {
    public:
        /// <summary>空槽标记。</summary>
        static constexpr UInt32 EmptyKey = 0xFFFFFFFFu;
        /// <summary>静态类，禁止实例化。</summary>
        SmallMapLinear() = delete;
        /// <summary>清空表。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="capacity">容量（2 的幂）。</param>
        static void Clear(UInt32* keys, SizeType capacity) noexcept
        {
            if (keys == nullptr) { return; }
            for (SizeType i = 0; i < capacity; ++i) { keys[i] = EmptyKey; }
        }
        /// <summary>插入或覆盖。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="capacity">容量（2 的幂）。</param>
        /// <param name="key">键（不能为 0xFFFFFFFF）。</param>
        /// <param name="value">值。</param>
        /// <returns>插入成功或覆盖已有键返回 true；表满返回 false。</returns>
        static bool Set(UInt32* keys, Int32* values, SizeType capacity, UInt32 key, Int32 value) noexcept
        {
            if (keys == nullptr || values == nullptr || capacity == 0 || key == EmptyKey) { return false; }
            const SizeType mask = capacity - 1;
            SizeType slot = static_cast<SizeType>(key) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                if (keys[slot] == key)
                {
                    values[slot] = value;
                    return true;
                }
                if (keys[slot] == EmptyKey)
                {
                    keys[slot] = key;
                    values[slot] = value;
                    return true;
                }
                slot = (slot + 1) & mask;
            }
            return false;
        }
        /// <summary>查找键。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Get(const UInt32* keys, const Int32* values, SizeType capacity,
                                      UInt32 key, Int32& value) noexcept
        {
            if (keys == nullptr || values == nullptr || capacity == 0) { return false; }
            const SizeType mask = capacity - 1;
            SizeType slot = static_cast<SizeType>(key) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                if (keys[slot] == key)
                {
                    value = values[slot];
                    return true;
                }
                if (keys[slot] == EmptyKey) { return false; }
                slot = (slot + 1) & mask;
            }
            return false;
        }
        /// <summary>统计已用槽数。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType Count(const UInt32* keys, SizeType capacity) noexcept
        {
            if (keys == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < capacity; ++i)
            {
                total += keys[i] != EmptyKey ? 1u : 0u;
            }
            return total;
        }
        /// <summary>删除键（后移填补，保持探测链完整）。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true。</returns>
        static bool Erase(UInt32* keys, Int32* values, SizeType capacity, UInt32 key) noexcept
        {
            if (keys == nullptr || values == nullptr || capacity == 0) { return false; }
            const SizeType mask = capacity - 1;
            SizeType slot = static_cast<SizeType>(key) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                if (keys[slot] == key) { break; }
                if (keys[slot] == EmptyKey) { return false; }
                slot = (slot + 1) & mask;
                if (probe + 1 == capacity) { return false; }
            }
            SizeType hole = slot;
            SizeType next = (hole + 1) & mask;
            while (keys[next] != EmptyKey)
            {
                const SizeType home = static_cast<SizeType>(keys[next]) & mask;
                const bool movable = (hole <= next) ? (home <= hole || home > next)
                                                    : (home <= hole && home > next);
                if (movable)
                {
                    keys[hole] = keys[next];
                    values[hole] = values[next];
                    hole = next;
                }
                next = (next + 1) & mask;
            }
            keys[hole] = EmptyKey;
            values[hole] = 0;
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_SMALLLINEARMAP_H
