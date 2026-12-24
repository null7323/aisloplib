// ASL/IO/PathExtension.h
// 路径扩展名提取
#ifndef ASL_IO_PATHEXTENSION_H
#define ASL_IO_PATHEXTENSION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径扩展名提取工具。</summary>
    class PathExtension final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathExtension() = delete;
        /// <summary>提取路径末段最后一个点之后的扩展名（不含点），忽略点文件。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出扩展名（先清空）。</param>
        /// <returns>存在非空扩展名返回 true。</returns>
        [[nodiscard]] static bool Extract(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            SizeType start = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (path[i] == '/' || path[i] == '\\') { start = i + 1; }
            }
            SizeType dot = InvalidIndex;
            for (SizeType i = path.Length(); i > start + 1; --i)
            {
                if (path[i - 1] == '.') { dot = i - 1; break; }
            }
            if (dot == InvalidIndex || dot + 1 >= path.Length()) { return false; }
            for (SizeType i = dot + 1; i < path.Length(); ++i) { output.PushBack(path[i]); }
            return true;
        }
    };
}
#endif  // ASL_IO_PATHEXTENSION_H
