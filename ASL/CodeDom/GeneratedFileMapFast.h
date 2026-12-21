// ============================================================================
//  ASL/CodeDom/GeneratedFileMapFast.h
//  增量代码生成文件指纹表：有序路径二分查找、插入与变更统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  增量生成器按输出路径记录源码指纹，以跳过未变化文件。逐文件线性
//  搜索指纹表是 O(n²)；本文件把 Path/Hash 条目按路径升序维护在调用方
//  数组中，提供二分查找、有序插入/更新及与上一轮指纹表的差异计数，
//  全部零分配。
// ============================================================================
#ifndef ASL_CODEDOM_GENERATEDFILEMAPFAST_H
#define ASL_CODEDOM_GENERATEDFILEMAPFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>单个生成文件的路径与内容指纹。</summary>
    struct GeneratedFileEntry
    {
        /// <summary>输出路径视图。</summary>
        StringView Path;
        /// <summary>内容指纹（如 FNV-1a 64 位）。</summary>
        UInt64 Hash = 0;
    };

    /// <summary>有序生成文件指纹表查询与更新工具。</summary>
    class GeneratedFileMapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GeneratedFileMapFast() = delete;

        /// <summary>比较两个路径的无符号字节序。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 ComparePath(StringView left,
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

        /// <summary>判断指纹表是否按路径升序。</summary>
        /// <param name="entries">指纹表。</param>
        /// <param name="count">条目数。</param>
        /// <returns>升序或空表返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const GeneratedFileEntry* entries,
                                             SizeType count) noexcept
        {
            if (entries == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (ComparePath(entries[i - 1].Path, entries[i].Path) > 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>按路径二分查找指纹。</summary>
        /// <param name="entries">升序指纹表。</param>
        /// <param name="count">条目数。</param>
        /// <param name="path">目标路径。</param>
        /// <param name="hash">成功时写入指纹。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Find(const GeneratedFileEntry* entries,
                                         SizeType count, StringView path,
                                         UInt64& hash) noexcept
        {
            if (entries == nullptr || count == 0) { return false; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                const Int32 cmp = ComparePath(entries[mid].Path, path);
                if (cmp < 0) { low = mid + 1; }
                else { high = mid; }
            }
            if (low < count && ComparePath(entries[low].Path, path) == 0)
            {
                hash = entries[low].Hash;
                return true;
            }
            return false;
        }

        /// <summary>更新已有路径指纹或按序插入新路径。</summary>
        /// <param name="entries">升序指纹表数组。</param>
        /// <param name="count">当前条目数，插入成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="path">文件路径。</param>
        /// <param name="hash">新指纹。</param>
        /// <returns>写入下标；表满或参数非法时返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Upsert(GeneratedFileEntry* entries,
                                               SizeType& count,
                                               SizeType capacity,
                                               StringView path,
                                               UInt64 hash) noexcept
        {
            if (entries == nullptr || count >= capacity) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                const Int32 cmp = ComparePath(entries[mid].Path, path);
                if (cmp < 0) { low = mid + 1; }
                else { high = mid; }
            }
            if (low < count && ComparePath(entries[low].Path, path) == 0)
            {
                entries[low].Hash = hash;
                return low;
            }
            for (SizeType i = count; i > low; --i) { entries[i] = entries[i - 1]; }
            entries[low].Path = path;
            entries[low].Hash = hash;
            ++count;
            return low;
        }

        /// <summary>统计新指纹表中新增或指纹变化的文件数。</summary>
        /// <param name="oldEntries">上一轮升序指纹表。</param>
        /// <param name="oldCount">上一轮条目数。</param>
        /// <param name="newEntries">本轮升序指纹表。</param>
        /// <param name="newCount">本轮条目数。</param>
        /// <returns>需要重新生成的文件数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType ChangedCount(
            const GeneratedFileEntry* oldEntries, SizeType oldCount,
            const GeneratedFileEntry* newEntries, SizeType newCount) noexcept
        {
            if (newEntries == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < newCount; ++i)
            {
                UInt64 previous = 0;
                if (oldCount == 0 ||
                    !Find(oldEntries, oldCount, newEntries[i].Path, previous) ||
                    previous != newEntries[i].Hash)
                {
                    ++changed;
                }
            }
            return changed;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_GENERATEDFILEMAPFAST_H
