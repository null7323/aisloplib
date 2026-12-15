#pragma once

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::IO
{
    /// <summary>
    /// 流式行尾追踪器：在任意切分的数据块上增量识别以 '\n' 或 "\r\n" 分隔的行，
    /// 仅保留最近 <c>capacity</c> 行（不含行尾换行符），并统计累计出现的行数。
    /// 末尾不带换行的残缺行同样计为一行，并在 <see cref="Lines"/> 中返回。
    /// </summary>
    /// <remarks>
    /// <para>所有对外方法均非线程安全。</para>
    /// <para>大块输入按「查找换行符 + 整段追加」处理，不逐字符拷贝。</para>
    /// <para><c>capacity</c> 为 0 时不保留任何行，但 <see cref="TotalLinesSeen"/> 仍持续计数。</para>
    /// </remarks>
    class LineTail final
    {
    private:
        /// <summary>保留窗口大小；0 表示不保留任何行。</summary>
        SizeType capacity;

        /// <summary>已由换行符收尾的行总数。</summary>
        SizeType finishedCount;

        /// <summary>最近若干条已收尾的行，长度恒不超过 <c>capacity</c>。</summary>
        Collections::List<String> finishedLines;

        /// <summary>当前尚未遇到换行符的残缺行内容；跨块缓冲以正确处理被切分的 CRLF。</summary>
        String pending;

        /// <summary>将 <c>pending</c> 作为一条完整行收尾，剥离末尾属于 CRLF 的 '\r'，并更新计数与保留窗口。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CommitLine()
        {
            StringView view = pending;
            if (!view.IsEmpty() && view.Back() == '\r')
            {
                view = view.SubView(0, view.Length() - 1);
            }
            ++finishedCount;
            if (capacity == 0)
            {
                pending.Clear();
                return;
            }
            finishedLines.Add(String(view.Data(), view.Length()));
            pending.Clear();
            while (finishedLines.Count() > capacity)
            {
                finishedLines.RemoveAt(0);
            }
        }

    public:
        /// <summary>构造一个最多保留 <paramref name="capacity"/> 行的追踪器。</summary>
        /// <param name="capacity">保留窗口大小；0 表示不保留任何行但仍统计行数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit LineTail(SizeType capacity)
            : capacity(capacity)
            , finishedCount(0)
        {}

        /// <summary>喂入一块数据；切分位置任意，可跨块拼接行内容与 CRLF。</summary>
        /// <param name="chunk">输入数据视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Feed(StringView chunk)
        {
            SizeType start = 0;
            const SizeType length = chunk.Length();
            while (start < length)
            {
                const StringView rest = chunk.SubView(start);
                const SizeType relative = rest.IndexOf('\n');
                if (relative == StringView::NPos)
                {
                    pending.Append(rest.Data(), rest.Length());
                    break;
                }
                const StringView segment = rest.SubView(0, relative);
                pending.Append(segment.Data(), segment.Length());
                CommitLine();
                start += relative + 1;
            }
        }

        /// <summary>返回最近 <c>capacity</c> 行，按时间先后排列，且不含行尾换行符。</summary>
        /// <returns>行的列表；<c>capacity</c> 为 0 或无输入时为空。</returns>
        [[nodiscard]] Collections::List<String> Lines() const
        {
            Collections::List<String> result;
            if (capacity == 0)
            {
                return result;
            }
            for (const String& line : finishedLines)
            {
                result.Add(line);
            }
            if (!pending.IsEmpty())
            {
                result.Add(String(pending.Data(), pending.Length()));
            }
            while (result.Count() > capacity)
            {
                result.RemoveAt(0);
            }
            return result;
        }

        /// <summary>返回累计收尾的行数，外加当前残缺行（若非空）所代表的一条。</summary>
        /// <returns>累计行数。</returns>
        [[nodiscard]] SizeType TotalLinesSeen() const noexcept
        {
            return finishedCount + (pending.IsEmpty() ? SizeType(0) : SizeType(1));
        }

        /// <summary>清空保留的行、残缺行与累计计数，使对象回到初始状态。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            finishedLines.Clear();
            pending.Clear();
            finishedCount = 0;
        }
    };
}
