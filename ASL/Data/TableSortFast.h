// ============================================================================
//  ASL/Data/TableSortFast.h
//  表格行索引排序与排名：稳定归并 + 排序索引回填稠密秩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  表格视图按列排序时不应搬移整行数据，而只重排行索引；CSV 数值列与
//  文本列又常需要并列排名。本文件在调用方提供的 order/scratch 数组上
//  对行索引做稳定归并排序（等值保持原始行序），并可直接把排序结果转成
//  0 基稠密排名，所有比较只访问单列值数组。
// ============================================================================
#ifndef ASL_DATA_TABLESORTFAST_H
#define ASL_DATA_TABLESORTFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>单列值的行索引排序与稠密排名工具。</summary>
    class TableSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableSortFast() = delete;

        /// <summary>按 Int64 列值升序稳定排序行索引。</summary>
        /// <param name="values">列值数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="order">输出行索引数组，长度 rowCount。</param>
        /// <param name="scratch">归并工作区，长度 rowCount。</param>
        /// <returns>成功返回 true；行数大于 0 且空指针返回 false。</returns>
        [[nodiscard]] static bool SortByInt64(const Int64* values, SizeType rowCount,
                                                SizeType* order,
                                                SizeType* scratch) noexcept
        {
            if (rowCount == 0) { return true; }
            if (values == nullptr || order == nullptr || scratch == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < rowCount; ++i) { order[i] = i; }
            for (SizeType width = 1; width < rowCount; width *= 2)
            {
                const SizeType block = width * 2;
                for (SizeType left = 0; left < rowCount; left += block)
                {
                    SizeType middle = left + width;
                    if (middle > rowCount) { middle = rowCount; }
                    SizeType right = left + block;
                    if (right > rowCount) { right = rowCount; }
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType out = left;
                    while (i < middle && j < right)
                    {
                        if (values[order[j]] < values[order[i]])
                        {
                            scratch[out++] = order[j++];
                        }
                        else
                        {
                            scratch[out++] = order[i++];
                        }
                    }
                    while (i < middle) { scratch[out++] = order[i++]; }
                    while (j < right) { scratch[out++] = order[j++]; }
                }
                for (SizeType i = 0; i < rowCount; ++i) { order[i] = scratch[i]; }
            }
            return true;
        }

        /// <summary>按字符串视图列值字典序升序稳定排序行索引。</summary>
        /// <param name="values">列值视图数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="order">输出行索引数组，长度 rowCount。</param>
        /// <param name="scratch">归并工作区，长度 rowCount。</param>
        /// <returns>成功返回 true；行数大于 0 且空指针返回 false。</returns>
        [[nodiscard]] static bool SortByString(const StringView* values,
                                                 SizeType rowCount,
                                                 SizeType* order,
                                                 SizeType* scratch) noexcept
        {
            if (rowCount == 0) { return true; }
            if (values == nullptr || order == nullptr || scratch == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < rowCount; ++i) { order[i] = i; }
            for (SizeType width = 1; width < rowCount; width *= 2)
            {
                const SizeType block = width * 2;
                for (SizeType left = 0; left < rowCount; left += block)
                {
                    SizeType middle = left + width;
                    if (middle > rowCount) { middle = rowCount; }
                    SizeType right = left + block;
                    if (right > rowCount) { right = rowCount; }
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType out = left;
                    while (i < middle && j < right)
                    {
                        if (LessView(values[order[j]], values[order[i]]))
                        {
                            scratch[out++] = order[j++];
                        }
                        else
                        {
                            scratch[out++] = order[i++];
                        }
                    }
                    while (i < middle) { scratch[out++] = order[i++]; }
                    while (j < right) { scratch[out++] = order[j++]; }
                }
                for (SizeType i = 0; i < rowCount; ++i) { order[i] = scratch[i]; }
            }
            return true;
        }

        /// <summary>按 Int64 列值计算每行的 0 基稠密排名。</summary>
        /// <param name="values">列值数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="order">排序输出索引数组，长度 rowCount。</param>
        /// <param name="scratch">归并工作区，长度 rowCount。</param>
        /// <param name="ranks">输出排名数组，长度 rowCount。</param>
        /// <returns>不同值组数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType RankInt64(const Int64* values,
                                                  SizeType rowCount,
                                                  SizeType* order,
                                                  SizeType* scratch,
                                                  UInt32* ranks) noexcept
        {
            if (rowCount == 0) { return 0; }
            if (values == nullptr || order == nullptr || scratch == nullptr ||
                ranks == nullptr)
            {
                return 0;
            }
            if (!SortByInt64(values, rowCount, order, scratch)) { return 0; }
            UInt32 group = 0;
            ranks[order[0]] = 0;
            for (SizeType i = 1; i < rowCount; ++i)
            {
                if (values[order[i]] != values[order[i - 1]]) { ++group; }
                ranks[order[i]] = group;
            }
            return static_cast<SizeType>(group + 1);
        }

    private:
        [[nodiscard]] static bool LessView(StringView left,
                                             StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b; }
            }
            return left.Length() < right.Length();
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_TABLESORTFAST_H
