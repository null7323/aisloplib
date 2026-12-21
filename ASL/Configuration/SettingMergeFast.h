// ============================================================================
//  ASL/Configuration/SettingMergeFast.h
//  分层配置合并：有序键值表查找、覆盖合并与变更计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  默认配置与环境/用户覆盖常按升序键表保存。逐项线性搜索与临时字典会
//  带来 O(n²) 或分配开销；本文件用二分查找与双指针归并生成生效配置，
//  同键时覆盖层优先，并统计新增或被改动的配置项数量。
// ============================================================================
#ifndef ASL_CONFIGURATION_SETTINGMERGEFAST_H
#define ASL_CONFIGURATION_SETTINGMERGEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Configuration
{
    /// <summary>有序配置键值表的查询与分层合并工具。</summary>
    class SettingMergeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SettingMergeFast() = delete;

        /// <summary>在升序配置表中二分查找键。</summary>
        /// <param name="keys">升序键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="key">目标键。</param>
        /// <param name="value">成功时写入值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Lookup(const StringView* keys,
                                           const UInt64* values,
                                           SizeType count, StringView key,
                                           UInt64& value) noexcept
        {
            if (keys == nullptr || values == nullptr || count == 0)
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                const Int32 cmp = Compare(keys[mid], key);
                if (cmp < 0) { low = mid + 1; }
                else { high = mid; }
            }
            if (low < count && Compare(keys[low], key) == 0)
            {
                value = values[low];
                return true;
            }
            return false;
        }

        /// <summary>合并默认层与覆盖层（覆盖层优先）。</summary>
        /// <param name="baseKeys">默认层升序键数组。</param>
        /// <param name="baseValues">默认层值数组。</param>
        /// <param name="baseCount">默认层条目数。</param>
        /// <param name="overrideKeys">覆盖层升序键数组。</param>
        /// <param name="overrideValues">覆盖层值数组。</param>
        /// <param name="overrideCount">覆盖层条目数。</param>
        /// <param name="outKeys">输出升序键数组。</param>
        /// <param name="outValues">输出值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出条目数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Merge(
            const StringView* baseKeys, const UInt64* baseValues,
            SizeType baseCount, const StringView* overrideKeys,
            const UInt64* overrideValues, SizeType overrideCount,
            StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
        {
            if (outKeys == nullptr || outValues == nullptr || capacity == 0 ||
                (baseCount > 0 &&
                 (baseKeys == nullptr || baseValues == nullptr)) ||
                (overrideCount > 0 &&
                 (overrideKeys == nullptr || overrideValues == nullptr)))
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while ((i < baseCount || j < overrideCount) && written < capacity)
            {
                Int32 cmp = 1;
                if (i < baseCount && j < overrideCount)
                {
                    cmp = Compare(baseKeys[i], overrideKeys[j]);
                }
                else if (i >= baseCount)
                {
                    cmp = 1;
                }
                else
                {
                    cmp = -1;
                }
                if (cmp < 0)
                {
                    outKeys[written] = baseKeys[i];
                    outValues[written] = baseValues[i];
                    ++i;
                }
                else if (cmp > 0)
                {
                    outKeys[written] = overrideKeys[j];
                    outValues[written] = overrideValues[j];
                    ++j;
                }
                else
                {
                    outKeys[written] = overrideKeys[j];
                    outValues[written] = overrideValues[j];
                    ++i;
                    ++j;
                }
                ++written;
            }
            return written;
        }

        /// <summary>统计覆盖层带来的新增或值变更项数。</summary>
        /// <param name="baseKeys">默认层升序键数组。</param>
        /// <param name="baseValues">默认层值数组。</param>
        /// <param name="baseCount">默认层条目数。</param>
        /// <param name="overrideKeys">覆盖层升序键数组。</param>
        /// <param name="overrideValues">覆盖层值数组。</param>
        /// <param name="overrideCount">覆盖层条目数。</param>
        /// <returns>新增或改写的配置项数。</returns>
        [[nodiscard]] static SizeType CountOverrides(
            const StringView* baseKeys, const UInt64* baseValues,
            SizeType baseCount, const StringView* overrideKeys,
            const UInt64* overrideValues, SizeType overrideCount) noexcept
        {
            if (overrideKeys == nullptr || overrideValues == nullptr)
            {
                return 0;
            }
            SizeType changes = 0;
            for (SizeType j = 0; j < overrideCount; ++j)
            {
                UInt64 existing = 0;
                if (!Lookup(baseKeys, baseValues, baseCount, overrideKeys[j],
                            existing) ||
                    existing != overrideValues[j])
                {
                    ++changes;
                }
            }
            return changes;
        }

    private:
        [[nodiscard]] static Int32 Compare(StringView left,
                                             StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }
    };
}  // namespace ASL::Configuration

#endif  // ASL_CONFIGURATION_SETTINGMERGEFAST_H
