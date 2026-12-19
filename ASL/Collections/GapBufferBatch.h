// ============================================================================
//  ASL/Collections/GapBufferBatch.h
//  GapBuffer 批量编辑封装：定位插入 / 区间删除 / 替换 / 跨 gap 查找
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Collections/GapBuffer 的编辑语义是"先 SetCursor 再 Insert/Delete"，
//  单次调用足够直观，但批量编辑场景（编辑器一次替换一个选区、日志缓冲一次
//  拼接多段）会让调用方重复写"切游标—改—再切回来"的样板，而且忘记检查
//  返回的删除数量。本文件把这些组合动作收敛成四个函数，并补上**跨 gap 的
//  只读查找**（GapBuffer 本身没有查找能力）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 位置一律按逻辑下标解释，越界由 GapBuffer 自身的 SetCursor 语义裁到末尾；
//  * Replace 先删后插，返回实际删除的元素数；
//  * 查找只做逐元素比较（不分配临时缓冲），适合中小缓冲；超大缓冲应先 ToList。
// ============================================================================
#ifndef ASL_COLLECTIONS_GAPBUFFERBATCH_H
#define ASL_COLLECTIONS_GAPBUFFERBATCH_H

#include "../Core/Types.h"
#include "GapBuffer.h"

namespace ASL::Collections
{
    /// <summary>GapBuffer 批量编辑工具。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class GapBufferBatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GapBufferBatch() = delete;

        /// <summary>在指定位置插入一段元素。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="position">逻辑下标。</param>
        /// <param name="data">源数据（count 非零时不可为空）。</param>
        /// <param name="count">元素个数。</param>
        static void Insert(GapBuffer<T>& buffer, SizeType position, const T* data,
                           SizeType count)
        {
            if (count == 0) { return; }
            buffer.SetCursor(position);
            buffer.Insert(data, count);
        }

        /// <summary>删除指定位置起的一段元素。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="position">逻辑下标。</param>
        /// <param name="count">希望删除的元素个数。</param>
        /// <returns>实际删除的元素个数。</returns>
        static SizeType Delete(GapBuffer<T>& buffer, SizeType position, SizeType count)
        {
            if (count == 0) { return 0; }
            buffer.SetCursor(position);
            return buffer.Delete(count);
        }

        /// <summary>用一段元素替换指定区间。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="position">起始逻辑下标。</param>
        /// <param name="removeCount">要删除的元素个数。</param>
        /// <param name="data">新数据（count 非零时不可为空）。</param>
        /// <param name="count">新数据元素个数。</param>
        /// <returns>实际删除的元素个数。</returns>
        static SizeType Replace(GapBuffer<T>& buffer, SizeType position, SizeType removeCount,
                                const T* data, SizeType count)
        {
            buffer.SetCursor(position);
            const SizeType removed = removeCount == 0 ? 0 : buffer.Delete(removeCount);
            if (count != 0) { buffer.Insert(data, count); }
            return removed;
        }

        /// <summary>查找单个元素的首次出现。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="value">目标元素。</param>
        /// <param name="start">起始逻辑下标。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindChar(const GapBuffer<T>& buffer, T value,
                                               SizeType start = 0)
        {
            const SizeType total = buffer.Count();
            for (SizeType index = start; index < total; ++index)
            {
                if (buffer[index] == value) { return index; }
            }
            return InvalidIndex;
        }

        /// <summary>查找一段序列的首次出现。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="pattern">模式数据。</param>
        /// <param name="count">模式长度。</param>
        /// <param name="start">起始逻辑下标。</param>
        /// <returns>起始下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const GapBuffer<T>& buffer, const T* pattern,
                                           SizeType count, SizeType start = 0)
        {
            const SizeType total = buffer.Count();
            if (count == 0 || total < count) { return InvalidIndex; }
            for (SizeType index = start; index + count <= total; ++index)
            {
                SizeType matched = 0;
                while (matched < count && buffer[index + matched] == pattern[matched])
                {
                    ++matched;
                }
                if (matched == count) { return index; }
            }
            return InvalidIndex;
        }

        /// <summary>统计某元素出现次数。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="value">目标元素。</param>
        /// <returns>次数。</returns>
        [[nodiscard]] static SizeType Count(const GapBuffer<T>& buffer, T value)
        {
            const SizeType total = buffer.Count();
            SizeType occurrences = 0;
            for (SizeType index = 0; index < total; ++index)
            {
                if (buffer[index] == value) { ++occurrences; }
            }
            return occurrences;
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_GAPBUFFERBATCH_H
