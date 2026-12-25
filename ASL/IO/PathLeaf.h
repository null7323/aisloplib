// ASL/IO/PathLeaf.h
// 提取路径最后一段工具
#ifndef ASL_IO_PATHLEAF_H
#define ASL_IO_PATHLEAF_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>提取路径最后一段工具。</summary>
    class PathLeaf final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathLeaf() = delete;
        /// <summary>提取路径最后一段（零拷贝视图）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>结果视图。</returns>
        [[nodiscard]] static StringView Apply(StringView path) noexcept
        {
                if (path.IsEmpty()) { return StringView(); }
                SizeType end = path.Length();
                while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
                SizeType start = end;
                while (start > 0 && path[start - 1] != '/' && path[start - 1] != '\\') { --start; }
                StringView leaf(path.Data() + start, end - start);
                return leaf;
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
#endif  // ASL_IO_PATHLEAF_H
