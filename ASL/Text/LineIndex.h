// ============================================================================
//  ASL/Text/LineIndex.h
//  行号索引：一次扫描记录行首偏移，之后按偏移/行号二分定位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志查看器、代码编辑器、报错定位都需要反复回答两个问题：
//  "第 N 行从哪个字节开始？"和"第 K 个字节属于第几行？"。如果每次都从头扫
//  换行符，就是 O(文本长度) 的重复劳动。本文件把换行扫描做一次，留下
//  **行首偏移数组**，之后两个问题都退化为二分查找，复杂度 O(log n)。
//
//  约定
//  --------------------------------------------------------------------------
//  * 同时识别 LF、CRLF、CR（旧 Mac）三种换行，CRLF 只算一次；
//  * 空文本视为 **0 行**；"a" 视为 1 行；"a\n" 视为 1 行（末尾换行不产生空行）；
//  * LineStart/LineEnd/Line 越界返回 InvalidIndex / 空视图；
//  * Line() 返回指向调用方文本的视图，文本必须在视图生命周期内保持有效。
// ============================================================================
#ifndef ASL_TEXT_LINEINDEX_H
#define ASL_TEXT_LINEINDEX_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>行号索引。</summary>
    class LineIndex final
    {
    public:
        /// <summary>清空索引。</summary>
        void Clear() noexcept { starts.Clear(); }

        /// <summary>扫描文本并建立行首索引。</summary>
        /// <param name="text">文本。</param>
        void Build(StringView text)
        {
            starts.Clear();
            if (text.Length() == 0) { return; }
            starts.PushBack(0);
            SizeType position = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                const char c = text[position];
                if (c == '\r')
                {
                    ++position;
                    if (position < text.Length() && text[position] == '\n') { ++position; }
                    starts.PushBack(position);
                    continue;
                }
                if (c == '\n')
                {
                    ++position;
                    starts.PushBack(position);
                    continue;
                }
                ++position;
            }
            // 末尾换行不产生额外空行：最后一个行首等于文本长度时去掉
            if (starts.Count() > 1 && starts[starts.Count() - 1] == text.Length())
            {
                starts.PopBack();
            }
        }

        /// <summary>行数。</summary>
        /// <returns>行数（空文本为 0）。</returns>
        [[nodiscard]] SizeType LineCount() const noexcept { return starts.Count(); }

        /// <summary>行首偏移表。</summary>
        /// <returns>行首偏移列表。</returns>
        [[nodiscard]] const Collections::List<SizeType>& Starts() const noexcept
        {
            return starts;
        }

        /// <summary>第 N 行的起始字节偏移。</summary>
        /// <param name="line">行号（0 起）。</param>
        /// <returns>偏移；越界返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType LineStart(SizeType line) const noexcept
        {
            if (line >= starts.Count()) { return InvalidIndex; }
            return starts[line];
        }

        /// <summary>第 N 行的结束偏移（不含换行符）。</summary>
        /// <param name="line">行号（0 起）。</param>
        /// <param name="text">构建索引时的文本。</param>
        /// <returns>结束偏移；越界返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType LineEnd(SizeType line, StringView text) const noexcept
        {
            if (line >= starts.Count()) { return InvalidIndex; }
            SizeType end = line + 1 < starts.Count() ? starts[line + 1] : text.Length();
            // 回退换行符
            if (end > starts[line] && end <= text.Length())
            {
                if (text[end - 1] == '\n')
                {
                    --end;
                    if (end > starts[line] && text[end - 1] == '\r') { --end; }
                }
                else if (text[end - 1] == '\r')
                {
                    --end;
                }
            }
            return end;
        }

        /// <summary>第 N 行的视图（不含换行符）。</summary>
        /// <param name="line">行号（0 起）。</param>
        /// <param name="text">构建索引时的文本。</param>
        /// <returns>行视图；越界返回空视图。</returns>
        [[nodiscard]] StringView Line(SizeType line, StringView text) const noexcept
        {
            const SizeType start = LineStart(line);
            if (start == InvalidIndex) { return StringView(); }
            const SizeType end = LineEnd(line, text);
            if (end == InvalidIndex || end < start) { return StringView(); }
            return StringView(text.Data() + start, end - start);
        }

        /// <summary>字节偏移落在第几行（二分查找）。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <returns>行号；空索引返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType FindLine(SizeType offset) const noexcept
        {
            if (starts.IsEmpty()) { return InvalidIndex; }
            SizeType low = 0;
            SizeType high = starts.Count();
            while (low + 1 < high)
            {
                const SizeType middle = (low + high) / 2;
                if (starts[middle] <= offset) { low = middle; }
                else { high = middle; }
            }
            return low;
        }

        /// <summary>字节偏移在该行内的列号。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <returns>列号；越界返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType Column(SizeType offset) const noexcept
        {
            const SizeType line = FindLine(offset);
            if (line == InvalidIndex) { return InvalidIndex; }
            return offset - starts[line];
        }

    private:
        /// <summary>行首偏移。</summary>
        Collections::List<SizeType> starts;
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_LINEINDEX_H
