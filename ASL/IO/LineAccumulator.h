// ASL/IO/LineAccumulator.h
// 增量字节分块按行切分（支持 CRLF 跨分块与末尾残留）
#ifndef ASL_IO_LINEACCUMULATOR_H
#define ASL_IO_LINEACCUMULATOR_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>分块输入行累加器。</summary>
    class LineAccumulator final
    {
    public:
        /// <summary>构造空累加器。</summary>
        LineAccumulator() = default;

        /// <summary>喂入一段字节，提取其中完整行。</summary>
        /// <param name="chunk">输入字节。</param>
        /// <param name="lines">输出行列表（先清空，不含换行符）。</param>
        /// <returns>输出完整行数。</returns>
        SizeType Feed(StringView chunk, Collections::List<String>& lines)
        {
            lines.Clear();
            lines.Reserve(chunk.Length());
            const SizeType chunkLength = chunk.Length();
            for (SizeType i = 0; i < chunkLength; ++i)
            {
                const char ch = chunk[i];
                if (ch == '\n')
                {
                    if (!pending_.IsEmpty() && pending_[pending_.Length() - 1] == '\r')
                    {
                        String line;
                        for (SizeType j = 0; j + 1 < pending_.Length(); ++j)
                        {
                            line.PushBack(pending_[j]);
                        }
                        lines.PushBack(std::move(line));
                    }
                    else
                    {
                        lines.PushBack(pending_);
                    }
                    pending_.Clear();
                }
                else
                {
                    pending_.PushBack(ch);
                }
            }
            return lines.Count();
        }

        /// <summary>取出尚未换行的残留文本。</summary>
        /// <param name="last">输出残留文本（先清空）。</param>
        /// <returns>残留非空返回 true。</returns>
        [[nodiscard]] bool Flush(String& last)
        {
            last.Clear();
            if (pending_.IsEmpty()) { return false; }
            for (SizeType i = 0; i < pending_.Length(); ++i) { last.PushBack(pending_[i]); }
            pending_.Clear();
            return !last.IsEmpty();
        }

        /// <summary>是否存在未完成行。</summary>
        /// <returns>有残留返回 true。</returns>
        [[nodiscard]] bool HasPending() const noexcept { return !pending_.IsEmpty(); }

        /// <summary>清空状态。</summary>
        void Reset() noexcept { pending_.Clear(); }

    private:
        String pending_;
    };
}  // namespace ASL::IO

#endif  // ASL_IO_LINEACCUMULATOR_H
