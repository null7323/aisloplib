// ASL/IO/PathSegments.h
// 词法路径分段：按 / 与 \ 切分并忽略空段与 "." 段
#ifndef ASL_IO_PATHSEGMENTS_H
#define ASL_IO_PATHSEGMENTS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径分段工具。</summary>
    class PathSegments final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathSegments() = delete;
        /// <summary>提取路径中的非空非点段。</summary>
        /// <param name="path">路径视图。</param>
        /// <param name="segments">输出段列表（先清空）。</param>
        /// <returns>段数量。</returns>
        static SizeType Split(StringView path, Collections::List<String>& segments)
        {
            segments.Clear();
            segments.Reserve(path.Length());
            SizeType pos = 0;
            const SizeType pathLength = path.Length();
            while (pos < pathLength)
            {
                while (pos < path.Length() && (path[pos] == '/' || path[pos] == '\\')) { ++pos; }
                if (pos >= path.Length()) { break; }
                SizeType end = pos;
                while (end < path.Length() && path[end] != '/' && path[end] != '\\') { ++end; }
                const StringView part = path.SubString(pos, end - pos);
                if (!(part.Length() == 1 && part[0] == '.'))
                {
                    String copy;
                    for (SizeType i = 0; i < part.Length(); ++i) { copy.PushBack(part[i]); }
                    segments.PushBack(copy);
                }
                pos = end;
            }
            return segments.Count();
        }
    };
}
#endif  // ASL_IO_PATHSEGMENTS_H
