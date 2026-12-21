// ASL/IO/PathDepth.h
// 路径层级深度
#ifndef ASL_IO_PATHDEPTH_H
#define ASL_IO_PATHDEPTH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径层级深度工具。</summary>
    class PathDepth final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathDepth() = delete;
        /// <summary>统计路径中的有效层级数，忽略空段与单点段。</summary>
        /// <param name="path">路径文本，斜杠与反斜杠均视为分隔符。</param>
        /// <returns>有效路径段个数。</returns>
        [[nodiscard]] static SizeType Count(StringView path)
        {
            SizeType depth = 0, start = 0;
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i == path.Length() || path[i] == '/' || path[i] == '\\')
                {
                    if (i > start && !(i - start == 1 && path[start] == '.')) { ++depth; }
                    start = i + 1;
                }
            }
            return depth;
        }
    };
}
#endif  // ASL_IO_PATHDEPTH_H
