// ============================================================================
//  ASL/Net/HeaderTableFast.h
//  HTTP 头名表快速路径：ASCII 忽略大小写哈希查找、更新与删除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 头名大小写不敏感，常规实现每次请求都会构造小写副本再查表。
//  本文件在调用方提供的头名/哈希/值数组上缓存小写 FNV 哈希，比较时
//  逐字节忽略 ASCII 大小写，Upsert 同键覆盖并返回稳定下标，零分配。
// ============================================================================
#ifndef ASL_NET_HEADERTABLEFAST_H
#define ASL_NET_HEADERTABLEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>大小写不敏感 HTTP 头名表操作工具。</summary>
    class HeaderTableFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderTableFast() = delete;

        /// <summary>把 ASCII 大写字母折叠为小写。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>小写字符；非 ASCII 大写原样返回。</returns>
        [[nodiscard]] static char LowerAscii(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
        }

        /// <summary>计算头名的大小写不敏感哈希。</summary>
        /// <param name="name">头名。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 Hash(StringView name) noexcept
        {
            UInt32 state = 2166136261u;
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                state ^= static_cast<UInt32>(
                    static_cast<unsigned char>(LowerAscii(name[i])));
                state *= 16777619u;
            }
            return state;
        }

        /// <summary>判断两个头名是否忽略 ASCII 大小写相等。</summary>
        /// <param name="left">左头名。</param>
        /// <param name="right">右头名。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                if (LowerAscii(left[i]) != LowerAscii(right[i])) { return false; }
            }
            return true;
        }

        /// <summary>按大小写不敏感方式查找头名下标。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="hashes">对应哈希数组。</param>
        /// <param name="count">表项数。</param>
        /// <param name="name">待查找头名。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType Find(const StringView* names,
                                             const UInt32* hashes,
                                             SizeType count,
                                             StringView name) noexcept
        {
            if (names == nullptr || hashes == nullptr) { return count; }
            const UInt32 target = Hash(name);
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == target &&
                    EqualsIgnoreCase(names[i], name))
                {
                    return i;
                }
            }
            return count;
        }

        /// <summary>按大小写不敏感方式设置或追加头。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，追加成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        /// <returns>写入下标；表满或空指针返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Upsert(StringView* names, UInt32* hashes,
                                               UInt64* values, SizeType& count,
                                               SizeType capacity,
                                               StringView name, UInt64 value)
        {
            if (names == nullptr || hashes == nullptr || values == nullptr ||
                count >= capacity)
            {
                return count;
            }
            const SizeType existing = Find(names, hashes, count, name);
            if (existing < count)
            {
                values[existing] = value;
                return existing;
            }
            names[count] = name;
            hashes[count] = Hash(name);
            values[count] = value;
            const SizeType id = count;
            ++count;
            return id;
        }

        /// <summary>按下标删除头并前移后续元素。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，成功时减 1。</param>
        /// <param name="index">目标下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool RemoveAt(StringView* names, UInt32* hashes,
                                             UInt64* values, SizeType& count,
                                             SizeType index) noexcept
        {
            if (names == nullptr || hashes == nullptr || values == nullptr ||
                index >= count)
            {
                return false;
            }
            for (SizeType i = index; i + 1 < count; ++i)
            {
                names[i] = names[i + 1];
                hashes[i] = hashes[i + 1];
                values[i] = values[i + 1];
            }
            --count;
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HEADERTABLEFAST_H
