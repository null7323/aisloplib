// ============================================================================
//  ASL/Dynamic/VariantKeyFast.h
//  动态对象键表快速路径：哈希+键比较的去重查找、更新与删除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  ExpandoObject 与动态属性包常以字符串键映射到 UInt64 值槽。逐项
//  重新哈希与线性比较在频繁读写时开销明显；本文件在调用方提供的键、
//  哈希、值三数组上缓存 32 位 FNV 哈希，Upsert 先查再追加，容量耗尽
//  或空指针时返回哨兵且不修改表。
// ============================================================================
#ifndef ASL_DYNAMIC_VARIANTKEYFAST_H
#define ASL_DYNAMIC_VARIANTKEYFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Dynamic
{
    /// <summary>字符串键到 UInt64 值槽的查找与更新工具。</summary>
    class VariantKeyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantKeyFast() = delete;

        /// <summary>计算属性键的 32 位 FNV-1a 哈希。</summary>
        /// <param name="key">属性键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt32 Hash(StringView key) noexcept
        {
            UInt32 state = 2166136261u;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                state ^= static_cast<UInt32>(static_cast<unsigned char>(key[i]));
                state *= 16777619u;
            }
            return state;
        }

        /// <summary>按键查找值槽下标。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="count">表项数。</param>
        /// <param name="key">目标键。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType Find(const StringView* keys,
                                             const UInt32* hashes,
                                             SizeType count,
                                             StringView key) noexcept
        {
            if (keys == nullptr || hashes == nullptr) { return count; }
            const UInt32 target = Hash(key);
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == target && keys[i] == key) { return i; }
            }
            return count;
        }

        /// <summary>按键读取值。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">表项数。</param>
        /// <param name="key">目标键。</param>
        /// <param name="value">成功时写入值。</param>
        /// <returns>找到返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool TryGet(const StringView* keys,
                                           const UInt32* hashes,
                                           const UInt64* values,
                                           SizeType count, StringView key,
                                           UInt64& value) noexcept
        {
            if (values == nullptr) { return false; }
            const SizeType index = Find(keys, hashes, count, key);
            if (index >= count) { return false; }
            value = values[index];
            return true;
        }

        /// <summary>设置键对应的值；键不存在时尝试追加新项。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，追加成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="key">属性键。</param>
        /// <param name="value">待写入值。</param>
        /// <returns>写入下标；表满或参数非法时返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Upsert(StringView* keys, UInt32* hashes,
                                               UInt64* values, SizeType& count,
                                               SizeType capacity, StringView key,
                                               UInt64 value)
        {
            if (keys == nullptr || hashes == nullptr || values == nullptr ||
                count >= capacity)
            {
                return count;
            }
            const UInt32 hash = Hash(key);
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == hash && keys[i] == key)
                {
                    values[i] = value;
                    return i;
                }
            }
            keys[count] = key;
            hashes[count] = hash;
            values[count] = value;
            const SizeType id = count;
            ++count;
            return id;
        }

        /// <summary>按下标删除键并前移后续元素。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，成功时减 1。</param>
        /// <param name="index">待删除下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool RemoveAt(StringView* keys, UInt32* hashes,
                                             UInt64* values, SizeType& count,
                                             SizeType index) noexcept
        {
            if (keys == nullptr || hashes == nullptr || values == nullptr ||
                index >= count)
            {
                return false;
            }
            for (SizeType i = index; i + 1 < count; ++i)
            {
                keys[i] = keys[i + 1];
                hashes[i] = hashes[i + 1];
                values[i] = values[i + 1];
            }
            --count;
            return true;
        }
    };
}  // namespace ASL::Dynamic

#endif  // ASL_DYNAMIC_VARIANTKEYFAST_H
