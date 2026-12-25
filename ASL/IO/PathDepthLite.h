// ASL/IO/PathDepthLite.h
// 统计路径分隔层级工具
#ifndef ASL_IO_PATHDEPTHLITE_H
#define ASL_IO_PATHDEPTHLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>统计路径分隔层级工具。</summary>
    class PathDepthLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathDepthLite() = delete;
        /// <summary>统计路径中的目录层级数（忽略首尾斜杠）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>层级数。</returns>
        [[nodiscard]] static SizeType Apply(StringView path) noexcept
        {
                SizeType depth = 0;
                for (SizeType i = 0; i < path.Length(); ++i)
                {
                    if (path[i] != '/' && path[i] != '\\') { continue; }
                    if (i > 0 && i + 1 < path.Length() && path[i - 1] != '/' && path[i - 1] != '\\') { ++depth; }
                }
                return depth;
        }
        /// <summary>判定路径是否为根路径。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>以分隔符开头返回 true。</returns>
        [[nodiscard]] static bool IsRooted(StringView path) noexcept
        {
            return !path.IsEmpty() && (path[0] == '/' || path[0] == '\\');
        }
        /// <summary>统计路径分隔符个数。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>分隔符数量。</returns>
        [[nodiscard]] static SizeType SeparatorCount(StringView path) noexcept
        {
                SizeType count = 0;
                for (SizeType i = 0; i < path.Length(); ++i)
                {
                    if (path[i] == '/' || path[i] == '\\') { ++count; }
                }
                return count;
        }
        /// <summary>取父目录视图（零拷贝，不含末尾分隔符）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>父目录视图。</returns>
        [[nodiscard]] static StringView Parent(StringView path) noexcept
        {
                SizeType end = path.Length();
                while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
                while (end > 0 && path[end - 1] != '/' && path[end - 1] != '\\') { --end; }
                while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
                return path.SubView(0, end);
        }
    };
}
#endif  // ASL_IO_PATHDEPTHLITE_H
