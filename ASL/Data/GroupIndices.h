// ASL/Data/GroupIndices.h
// 键值分组编号工具
#ifndef ASL_DATA_GROUPINDICES_H
#define ASL_DATA_GROUPINDICES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>键值分组编号工具工具。</summary>
    class GroupIndices final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GroupIndices() = delete;
        /// <summary>为每个键分配按首次出现顺序递增的组号。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="groupIds">输出组号数组。</param>
        /// <returns>不同组的数量；参数非法返回 0。</returns>
        static SizeType Assign(const Int32* keys, SizeType count, Int32* groupIds)
        {
            if ((count > 0 && keys == nullptr) || groupIds == nullptr) { return 0; }
            if (count == 0) { return 0; }
            SizeType capacity = 16;
            while (capacity < count * 2) { capacity *= 2; }
            Int32* tableKeys = new Int32[capacity];
            UInt32* tableIds = new UInt32[capacity];
            for (SizeType i = 0; i < capacity; ++i) { tableIds[i] = 0xFFFFFFFFu; }
            const SizeType mask = capacity - 1;
            SizeType groups = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 key = static_cast<UInt32>(keys[i]);
                SizeType slot = (key * 2654435761u) & mask;
                while (tableIds[slot] != 0xFFFFFFFFu)
                {
                    if (tableKeys[slot] == keys[i]) { break; }
                    slot = (slot + 1) & mask;
                }
                if (tableIds[slot] == 0xFFFFFFFFu)
                {
                    tableKeys[slot] = keys[i];
                    tableIds[slot] = static_cast<UInt32>(groups);
                    groupIds[i] = static_cast<Int32>(groups);
                    ++groups;
                }
                else { groupIds[i] = static_cast<Int32>(tableIds[slot]); }
            }
            delete[] tableKeys;
            delete[] tableIds;
            return groups;
        }
        /// <summary>统计不同键的数量。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>不同键数量。</returns>
        [[nodiscard]] static SizeType CountDistinct(const Int32* keys, SizeType count)
        {
            if (count == 0 || keys == nullptr) { return 0; }
            Int32* ids = new Int32[count];
            const SizeType groups = Assign(keys, count, ids);
            delete[] ids;
            return groups;
        }
        /// <summary>输出每个组首次出现的下标。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="firstIndices">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>组数；容量不足返回 0。</returns>
        static SizeType FirstIndexPerGroup(const Int32* keys, SizeType count,
                                           SizeType* firstIndices, SizeType capacity)
        {
            if (count == 0 || keys == nullptr || firstIndices == nullptr) { return 0; }
            Int32* ids = new Int32[count];
            const SizeType groups = Assign(keys, count, ids);
            if (groups > capacity) { delete[] ids; return 0; }
            for (SizeType i = 0; i < groups; ++i) { firstIndices[i] = 0; }
            UInt8* seen = new UInt8[groups];
            for (SizeType i = 0; i < groups; ++i) { seen[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType id = static_cast<SizeType>(ids[i]);
                if (seen[id] == 0) { firstIndices[id] = i; seen[id] = 1; }
            }
            delete[] seen;
            delete[] ids;
            return groups;
        }
        /// <summary>校验组号是否连续且与键一致。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="groupIds">组号数组。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool Validate(const Int32* keys, SizeType count, const Int32* groupIds)
        {
            if (count == 0) { return true; }
            if (keys == nullptr || groupIds == nullptr) { return false; }
            Int32* expected = new Int32[count];
            (void)Assign(keys, count, expected);
            bool ok = true;
            for (SizeType i = 0; i < count; ++i)
            {
                if (expected[i] != groupIds[i]) { ok = false; break; }
            }
            delete[] expected;
            return ok;
        }
    };
}
#endif  // ASL_DATA_GROUPINDICES_H
