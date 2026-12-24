// ASL/IO/FileNameOnly.h
// 路径末段文件名提取
#ifndef ASL_IO_FILENAMEONLY_H
#define ASL_IO_FILENAMEONLY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径末段文件名提取工具。</summary>
    class FileNameOnly final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileNameOnly() = delete;
        /// <summary>提取路径最后一段（含扩展名），忽略末尾分隔符。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Extract(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            if (path.IsEmpty()) { return 0; }
            SizeType end = path.Length();
            while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
            if (end == 0) { return 0; }
            SizeType start = end;
            while (start > 0 && path[start - 1] != '/' && path[start - 1] != '\\') { --start; }
            for (SizeType i = start; i < end; ++i) { output.PushBack(path[i]); }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_FILENAMEONLY_H
