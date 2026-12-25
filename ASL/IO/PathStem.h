// ASL/IO/PathStem.h
// 提取最后一段去扩展名工具
#ifndef ASL_IO_PATHSTEM_H
#define ASL_IO_PATHSTEM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>提取最后一段去扩展名工具。</summary>
    class PathStem final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathStem() = delete;
        /// <summary>提取最后一段去扩展名（零拷贝视图）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>结果视图。</returns>
        [[nodiscard]] static StringView Apply(StringView path) noexcept
        {
                if (path.IsEmpty()) { return StringView(); }
                SizeType end = path.Length();
                while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
                SizeType start = end;
                while (start > 0 && path[start - 1] != '/' && path[start - 1] != '\\') { --start; }
                const StringView leaf(path.Data() + start, end - start);
                SizeType dot = leaf.Length();
                while (dot > 0 && leaf[dot - 1] != '.') { --dot; }
                if (dot == 0) { return leaf; }
                return leaf.SubView(0, dot - 1);
        }
        /// <summary>判定最后一段是否含扩展名。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>含点号且不在首位返回 true。</returns>
        [[nodiscard]] static bool HasExtension(StringView path) noexcept
        {
                if (path.IsEmpty()) { return false; }
                SizeType end = path.Length();
                while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
                SizeType start = end;
                while (start > 0 && path[start - 1] != '/' && path[start - 1] != '\\') { --start; }
                for (SizeType i = start + 1; i < end; ++i) { if (path[i] == '.') { return true; } }
                return false;
        }
    };
}
#endif  // ASL_IO_PATHSTEM_H
