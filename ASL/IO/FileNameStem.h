// ASL/IO/FileNameStem.h
// 文件名主干提取
#ifndef ASL_IO_FILENAMESTEM_H
#define ASL_IO_FILENAMESTEM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>文件名主干提取工具。</summary>
    class FileNameStem final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileNameStem() = delete;
        /// <summary>提取路径末段中去掉最后一个扩展名后的主干。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出主干（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Extract(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            SizeType start = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (path[i] == '/' || path[i] == '\\') { start = i + 1; }
            }
            SizeType end = path.Length();
            for (SizeType i = path.Length(); i > start + 1; --i)
            {
                if (path[i - 1] == '.') { end = i - 1; break; }
            }
            for (SizeType i = start; i < end; ++i) { output.PushBack(path[i]); }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_FILENAMESTEM_H
