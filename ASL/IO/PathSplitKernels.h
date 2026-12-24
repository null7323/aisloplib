// ASL/IO/PathSplitKernels.h
// 路径目录名与扩展名拆分内核
#ifndef ASL_IO_PATHSPLITKERNELS_H
#define ASL_IO_PATHSPLITKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径目录名与扩展名拆分内核内核。</summary>
    class PathSplitKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathSplitKernels() = delete;
        /// <summary>拆分末尾文件名的主干与扩展名。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="stem">输出主干视图。</param>
        /// <param name="ext">输出扩展名视图（含点）。</param>
        /// <returns>无返回值。</returns>
        static void SplitNameExt(StringView path, StringView& stem, StringView& ext) noexcept
        {
            SizeType start = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (path[i] == '/' || path[i] == '\\') { start = i + 1; }
            }
            SizeType dot = path.Length();
            for (SizeType i = path.Length(); i > start; --i)
            {
                if (path[i - 1] == '.') { dot = i - 1; break; }
            }
            if (dot == start) { dot = path.Length(); }
            stem = path.SubView(start, dot - start);
            ext = path.SubView(dot);
        }
        /// <summary>按最后一个斜杠拆分目录与文件名。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="dir">输出目录视图（含斜杠或为空）。</param>
        /// <param name="file">输出文件名视图。</param>
        /// <returns>无返回值。</returns>
        static void SplitDirFile(StringView path, StringView& dir, StringView& file) noexcept
        {
            SizeType split = path.Length();
            for (SizeType i = path.Length(); i > 0; --i)
            {
                if (path[i - 1] == '/' || path[i - 1] == '\\') { split = i - 1; break; }
            }
            if (split < path.Length()) { dir = path.SubView(0, split + 1); file = path.SubView(split + 1); }
            else { dir = path.SubView(0, 0); file = path; }
        }
        /// <summary>判断是否以斜杠结尾。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>以斜杠结尾返回 true。</returns>
        [[nodiscard]] static bool HasTrailingSlash(StringView path) noexcept
        {
            return !path.IsEmpty() && (path[path.Length() - 1] == '/' || path[path.Length() - 1] == '\\');
        }
    };
}
#endif  // ASL_IO_PATHSPLITKERNELS_H
