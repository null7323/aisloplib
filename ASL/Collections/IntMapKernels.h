// ASL/Collections/IntMapKernels.h
// 开放寻址整型映射内核
#ifndef ASL_COLLECTIONS_INTMAPKERNELS_H
#define ASL_COLLECTIONS_INTMAPKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>开放寻址整型映射内核工具。</summary>
    class IntMapKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IntMapKernels() = delete;
        /// <summary>对 32 位整数键做混洗哈希。</summary>
        /// <param name="key">输入键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static SizeType Hash(Int32 key) noexcept
        {
            UInt64 x = static_cast<UInt32>(key);
            x ^= x >> 16;
            x *= 0x7FEB352Du;
            x ^= x >> 15;
            x *= 0x846CA68Bu;
            x ^= x >> 16;
            return static_cast<SizeType>(x);
        }
        /// <summary>插入或更新键值对（状态：0 空、1 占用、2 墓碑）。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="states">槽状态数组。</param>
        /// <param name="capacity">槽容量（2 的幂）。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="inserted">输出是否为新插入。</param>
        /// <returns>操作合法返回 true；表满返回 false。</returns>
        [[nodiscard]] static bool Insert(Int32* keys, Int32* values, UInt8* states,
                                         SizeType capacity, Int32 key, Int32 value,
                                         bool& inserted) noexcept
        {
            inserted = false;
            if (keys == nullptr || values == nullptr || states == nullptr ||
                !IsPowerOfTwo(capacity)) { return false; }
            const SizeType mask = capacity - 1;
            const SizeType start = Hash(key) & mask;
            SizeType tombstone = InvalidIndex;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                const SizeType slot = (start + probe) & mask;
                if (states[slot] == 0)
                {
                    const SizeType target = tombstone != InvalidIndex ? tombstone : slot;
                    keys[target] = key;
                    values[target] = value;
                    states[target] = 1;
                    inserted = true;
                    return true;
                }
                if (states[slot] == 1 && keys[slot] == key)
                {
                    values[slot] = value;
                    return true;
                }
                if (states[slot] == 2 && tombstone == InvalidIndex) { tombstone = slot; }
            }
            if (tombstone != InvalidIndex)
            {
                keys[tombstone] = key;
                values[tombstone] = value;
                states[tombstone] = 1;
                inserted = true;
                return true;
            }
            return false;
        }
        /// <summary>按键查询值。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="states">槽状态数组。</param>
        /// <param name="capacity">槽容量（2 的幂）。</param>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Lookup(const Int32* keys, const Int32* values,
                                         const UInt8* states, SizeType capacity,
                                         Int32 key, Int32& value) noexcept
        {
            if (keys == nullptr || values == nullptr || states == nullptr ||
                !IsPowerOfTwo(capacity)) { return false; }
            const SizeType mask = capacity - 1;
            const SizeType start = Hash(key) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                const SizeType slot = (start + probe) & mask;
                if (states[slot] == 0) { return false; }
                if (states[slot] == 1 && keys[slot] == key)
                {
                    value = values[slot];
                    return true;
                }
            }
            return false;
        }
        /// <summary>按键删除（写入墓碑状态）。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="states">槽状态数组。</param>
        /// <param name="capacity">槽容量（2 的幂）。</param>
        /// <param name="key">键。</param>
        /// <returns>存在并删除返回 true。</returns>
        [[nodiscard]] static bool Erase(const Int32* keys, UInt8* states, SizeType capacity,
                                        Int32 key) noexcept
        {
            if (keys == nullptr || states == nullptr || !IsPowerOfTwo(capacity)) { return false; }
            const SizeType mask = capacity - 1;
            const SizeType start = Hash(key) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                const SizeType slot = (start + probe) & mask;
                if (states[slot] == 0) { return false; }
                if (states[slot] == 1 && keys[slot] == key)
                {
                    states[slot] = 2;
                    return true;
                }
            }
            return false;
        }
        /// <summary>统计占用槽数量。</summary>
        /// <param name="states">槽状态数组。</param>
        /// <param name="capacity">槽容量。</param>
        /// <returns>占用数量。</returns>
        [[nodiscard]] static SizeType CountUsed(const UInt8* states, SizeType capacity) noexcept
        {
            if (states == nullptr) { return 0; }
            SizeType used = 0;
            for (SizeType i = 0; i < capacity; ++i) { if (states[i] == 1) { ++used; } }
            return used;
        }
    private:
        /// <summary>判断容量是否为正的 2 的幂。</summary>
        /// <param name="capacity">容量。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(SizeType capacity) noexcept
        {
            return capacity != 0 && (capacity & (capacity - 1)) == 0;
        }
    };
}
#endif  // ASL_COLLECTIONS_INTMAPKERNELS_H
