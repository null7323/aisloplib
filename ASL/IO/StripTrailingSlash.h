// ASL/IO/StripTrailingSlash.h
// 去除末尾路径分隔符
#ifndef ASL_IO_STRIPTRAILINGSLASH_H
#define ASL_IO_STRIPTRAILINGSLASH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>去除末尾路径分隔符工具。</summary>
    class StripTrailingSlash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StripTrailingSlash() = delete;
        /// <summary>删除路径末尾多余的分隔符，保留根路径单字符。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i) { output.PushBack(path[i]); }
            while (output.Length() > 1)
            {
                const char last = output[output.Length() - 1];
                if (last != '/' && last != '\\') { break; }
                output.Resize(output.Length() - 1);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_STRIPTRAILINGSLASH_H
