// ============================================================================
//  ASL/Scripting/StringInternFast.h
//  脚本名称字符串驻留：FNV 哈希 + 外部视图数组去重与删除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  脚本编译器与名称表会反复遇到相同的标识符、文件名与属性键。每次都按
//  完整字符串比较会放大 O(n²) 成本；本文件在调用方提供的视图与哈希数组
//  上缓存 FNV 哈希，先比哈希再比内容，重复名称直接返回原 ID，新名称追加
//  到表尾，容量用尽或空指针时返回哨兵值且不修改表。
// ============================================================================
#ifndef ASL_SCRIPTING_STRINGINTERNFAST_H
#define ASL_SCRIPTING_STRINGINTERNFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Scripting
{
    /// <summary>基于外部数组的字符串驻留工具。</summary>
    class StringInternFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StringInternFast() = delete;

        /// <summary>计算字符串视图的 32 位 FNV-1a 哈希。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>哈希值；空视图返回偏移基数。</returns>
        [[nodiscard]] static UInt32 Hash(StringView text) noexcept
        {
            UInt32 state = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                state ^= static_cast<UInt32>(static_cast<unsigned char>(text[i]));
                state *= 16777619u;
            }
            return state;
        }

        /// <summary>在驻留表中查找文本。</summary>
        /// <param name="entries">已驻留字符串视图数组。</param>
        /// <param name="hashes">对应的哈希数组。</param>
        /// <param name="count">已驻留项数。</param>
        /// <param name="key">查找文本。</param>
        /// <param name="hash">预先计算的 key 哈希（可用 Hash 获得）。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType Find(const StringView* entries,
                                             const UInt32* hashes,
                                             SizeType count, StringView key,
                                             UInt32 hash) noexcept
        {
            if (entries == nullptr || hashes == nullptr) { return count; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == hash && entries[i] == key) { return i; }
            }
            return count;
        }

        /// <summary>查找或追加字符串，返回稳定驻留下标。</summary>
        /// <param name="entries">字符串视图数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="count">当前项数，追加成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="key">待驻留文本。</param>
        /// <returns>驻留下标；表满或参数非法时返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Intern(StringView* entries, UInt32* hashes,
                                               SizeType& count, SizeType capacity,
                                               StringView key)
        {
            if (entries == nullptr || hashes == nullptr || count >= capacity)
            {
                return count;
            }
            const UInt32 hash = Hash(key);
            const SizeType existing = Find(entries, hashes, count, key, hash);
            if (existing < count) { return existing; }
            entries[count] = key;
            hashes[count] = hash;
            const SizeType id = count;
            ++count;
            return id;
        }

        /// <summary>按下标删除驻留项并前移后续元素。</summary>
        /// <param name="entries">字符串视图数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="count">当前项数，成功时减 1。</param>
        /// <param name="index">待删除下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool RemoveAt(StringView* entries, UInt32* hashes,
                                             SizeType& count,
                                             SizeType index) noexcept
        {
            if (entries == nullptr || hashes == nullptr || index >= count)
            {
                return false;
            }
            for (SizeType i = index; i + 1 < count; ++i)
            {
                entries[i] = entries[i + 1];
                hashes[i] = hashes[i + 1];
            }
            --count;
            return true;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_STRINGINTERNFAST_H
