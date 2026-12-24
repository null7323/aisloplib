// ASL/Scripting/BreakpointSet.h
// 调试断点行集合：有序增删、切换与查找下一个断点
#ifndef ASL_SCRIPTING_BREAKPOINTSET_H
#define ASL_SCRIPTING_BREAKPOINTSET_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Scripting
{
    /// <summary>有序断点行号集合。</summary>
    class BreakpointSet final
    {
    public:
        /// <summary>添加断点行。</summary>
        /// <param name="line">行号。</param>
        /// <returns>新添加返回 true；已存在返回 false。</returns>
        [[nodiscard]] bool Insert(Int32 line)
        {
            SizeType position = 0;
            while (position < lines_.Count() && lines_[position] < line) { ++position; }
            if (position < lines_.Count() && lines_[position] == line) { return false; }
            lines_.Insert(position, line);
            return true;
        }

        /// <summary>移除断点行。</summary>
        /// <param name="line">行号。</param>
        /// <returns>存在并移除返回 true。</returns>
        [[nodiscard]] bool Remove(Int32 line)
        {
            const SizeType position = IndexOf(line);
            if (position == InvalidIndex) { return false; }
            lines_.RemoveAt(position);
            return true;
        }

        /// <summary>切换断点行。</summary>
        /// <param name="line">行号。</param>
        /// <returns>切换后处于启用状态返回 true。</returns>
        [[nodiscard]] bool Toggle(Int32 line)
        {
            const SizeType position = IndexOf(line);
            if (position != InvalidIndex)
            {
                lines_.RemoveAt(position);
                return false;
            }
            (void)Insert(line);
            return true;
        }

        /// <summary>判断行是否设置断点。</summary>
        /// <param name="line">行号。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int32 line) const noexcept
        {
            return IndexOf(line) != InvalidIndex;
        }

        /// <summary>查找大于等于给定行的下一个断点。</summary>
        /// <param name="line">起始行。</param>
        /// <param name="foundLine">输出断点行。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool NextAtOrAfter(Int32 line, Int32& foundLine) const noexcept
        {
            const SizeType lines_Count = lines_.Count();
            for (SizeType i = 0; i < lines_Count; ++i)
            {
                if (lines_[i] >= line)
                {
                    foundLine = lines_[i];
                    return true;
                }
            }
            return false;
        }

        /// <summary>断点数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return lines_.Count(); }

        /// <summary>清空断点。</summary>
        void Clear() noexcept { lines_.Clear(); }

    private:
        /// <summary>查找行下标。</summary>
        /// <param name="line">行号。</param>
        /// <returns>下标或 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOf(Int32 line) const noexcept
        {
            SizeType low = 0;
            SizeType high = lines_.Count();
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (lines_[mid] < line) { low = mid + 1; }
                else { high = mid; }
            }
            return (low < lines_.Count() && lines_[low] == line) ? low : InvalidIndex;
        }

        Collections::List<Int32> lines_;
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_BREAKPOINTSET_H
