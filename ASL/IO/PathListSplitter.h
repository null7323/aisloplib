// ASL/IO/PathListSplitter.h
// PATH 风格路径列表拆分
#ifndef ASL_IO_PATHLISTSPLITTER_H
#define ASL_IO_PATHLISTSPLITTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>PATH 风格路径列表拆分工具。</summary>
    class PathListSplitter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathListSplitter() = delete;
        /// <summary>拆分 PATH 列表为路径段列表。</summary>
        /// <param name="text">路径列表文本。</param>
        /// <param name="windowsSeparator">true 用分号分隔，false 用冒号分隔。</param>
        /// <param name="entries">输出段列表（先清空）。</param>
        /// <returns>段数量。</returns>
        static SizeType Split(StringView text, bool windowsSeparator, Collections::List<String>& entries)
        {
            entries.Clear();
            entries.Reserve(text.Length());
            const char separator = windowsSeparator ? ';' : ':';
            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text[end] != separator) { ++end; }
                if (end > index)
                {
                    String entry;
                    for (SizeType k = index; k < end; ++k) { entry.PushBack(text[k]); }
                    entries.PushBack(entry);
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            return entries.Count();
        }
        /// <summary>统计非空路径段数量。</summary>
        /// <param name="text">路径列表文本。</param>
        /// <param name="windowsSeparator">是否使用分号。</param>
        /// <returns>非空段数量。</returns>
        [[nodiscard]] static SizeType Count(StringView text, bool windowsSeparator) noexcept
        {
            const char separator = windowsSeparator ? ';' : ':';
            SizeType count = 0, index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text[end] != separator) { ++end; }
                if (end > index) { ++count; }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            return count;
        }
        /// <summary>判断路径列表是否包含指定段。</summary>
        /// <param name="text">路径列表文本。</param>
        /// <param name="entry">目标路径段。</param>
        /// <param name="windowsSeparator">是否使用分号。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(StringView text, StringView entry,
                                             bool windowsSeparator) noexcept
        {
            const char separator = windowsSeparator ? ';' : ':';
            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text[end] != separator) { ++end; }
                if (text.SubView(index, end - index) == entry) { return true; }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            return false;
        }
        /// <summary>拼接路径段为 PATH 列表文本。</summary>
        /// <param name="entries">路径段数组。</param>
        /// <param name="count">段数量。</param>
        /// <param name="windowsSeparator">是否使用分号。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Join(const StringView* entries, SizeType count, bool windowsSeparator,
                             String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (entries == nullptr) { return 0; }
            const char separator = windowsSeparator ? ';' : ':';
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0) { output.PushBack(separator); }
                for (SizeType k = 0; k < entries[i].Length(); ++k) { output.PushBack(entries[i][k]); }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_PATHLISTSPLITTER_H
