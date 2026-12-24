// ASL/Collections/SmallMapKernels.h
// 定容开放寻址整型映射内核
#ifndef ASL_COLLECTIONS_SMALLMAPKERNELS_H
#define ASL_COLLECTIONS_SMALLMAPKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>定容开放寻址整型映射内核内核。</summary>
    class SmallMapKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SmallMapKernels() = delete;
        /// <summary>整型键雪崩混合。</summary>
        /// <param name="key">原始键。</param>
        /// <returns>混合值。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 key) noexcept
        {
            UInt64 x = key + 0x9E3779B97F4A7C15ull;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            return x ^ (x >> 31);
        }
        /// <summary>插入或更新键值对（空键用 used 标志判定）。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="capacity">容量（2 的幂）。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="used">可选占用标记数组。</param>
        /// <returns>写入成功返回 true，表满返回 false。</returns>
        static bool Put(UInt64* keys, Int32* values, SizeType capacity, UInt64 key, Int32 value, bool* used = nullptr)
        {
            if (capacity == 0 || (capacity & (capacity - 1)) != 0) { return false; }
            const SizeType mask = capacity - 1;
            SizeType slot = static_cast<SizeType>(Mix(key)) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                const SizeType idx = (slot + probe) & mask;
                if (used != nullptr)
                {
                    if (!used[idx]) { used[idx] = true; keys[idx] = key; values[idx] = value; return true; }
                    if (keys[idx] == key) { values[idx] = value; return true; }
                }
                else
                {
                    if (keys[idx] == 0xFFFFFFFFFFFFFFFFull || keys[idx] == key)
                    {
                        keys[idx] = key; values[idx] = value; return true;
                    }
                }
            }
            return false;
        }
        /// <summary>查找键对应值。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <param name="used">可选占用标记数组。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Get(const UInt64* keys, const Int32* values, SizeType capacity, UInt64 key, Int32& value, const bool* used = nullptr) noexcept
        {
            if (capacity == 0 || (capacity & (capacity - 1)) != 0) { return false; }
            const SizeType mask = capacity - 1;
            SizeType slot = static_cast<SizeType>(Mix(key)) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                const SizeType idx = (slot + probe) & mask;
                if (used != nullptr)
                {
                    if (!used[idx]) { return false; }
                    if (keys[idx] == key) { value = values[idx]; return true; }
                }
                else
                {
                    if (keys[idx] == 0xFFFFFFFFFFFFFFFFull) { return false; }
                    if (keys[idx] == key) { value = values[idx]; return true; }
                }
            }
            return false;
        }
        /// <summary>删除键（开放寻址回填占位）。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="key">键。</param>
        /// <param name="used">可选占用标记数组。</param>
        /// <returns>存在并删除返回 true。</returns>
        static bool Erase(UInt64* keys, SizeType capacity, UInt64 key, bool* used = nullptr) noexcept
        {
            if (capacity == 0 || (capacity & (capacity - 1)) != 0) { return false; }
            const SizeType mask = capacity - 1;
            SizeType slot = static_cast<SizeType>(Mix(key)) & mask;
            for (SizeType probe = 0; probe < capacity; ++probe)
            {
                const SizeType idx = (slot + probe) & mask;
                if (used != nullptr)
                {
                    if (!used[idx]) { return false; }
                    if (keys[idx] == key) { used[idx] = false; return true; }
                }
                else
                {
                    if (keys[idx] == 0xFFFFFFFFFFFFFFFFull) { return false; }
                    if (keys[idx] == key) { keys[idx] = 0xFFFFFFFFFFFFFFFFull; return true; }
                }
            }
            return false;
        }
    };
}
#endif  // ASL_COLLECTIONS_SMALLMAPKERNELS_H
