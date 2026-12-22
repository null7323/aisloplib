// ASL/IO/PathNormalizeSlashes.h
// 路径分隔符归一化
#ifndef ASL_IO_PATHNORMALIZESLASHES_H
#define ASL_IO_PATHNORMALIZESLASHES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径分隔符归一化工具。</summary>
    class PathNormalizeSlashes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathNormalizeSlashes() = delete;
        /// <summary>把反斜杠统一为正斜杠并折叠重复分隔符。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView path, String& output)
        {
            output.Clear();
            bool previousSlash = false;
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                char ch = path[i];
                if (ch == '\\') { ch = '/'; }
                if (ch == '/')
                {
                    if (previousSlash) { continue; }
                    previousSlash = true;
                    output.PushBack('/');
                    continue;
                }
                previousSlash = false;
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_PATHNORMALIZESLASHES_H
