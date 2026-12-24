// ASL/IO/FileExtensionLower.h
// 提取文件扩展名并转小写（不含点，忽略隐藏文件名前导点）
#ifndef ASL_IO_FILEEXTENSIONLOWER_H
#define ASL_IO_FILEEXTENSIONLOWER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>小写扩展名提取工具。</summary>
    class FileExtensionLower final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileExtensionLower() = delete;
        /// <summary>提取小写扩展名。</summary>
        /// <param name="path">文件路径。</param>
        /// <param name="extension">输出扩展名（不含点，小写）。</param>
        /// <returns>存在非空扩展名返回 true。</returns>
        [[nodiscard]] static bool Extract(StringView path, String& extension)
        {
            extension.Clear();
            extension.Reserve(path.Length());
            SizeType nameStart = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (path[i] == '/' || path[i] == '\\') { nameStart = i + 1; }
            }
            SizeType dot = InvalidIndex;
            for (SizeType i = nameStart; i < path.Length(); ++i)
            {
                if (path[i] == '.') { dot = i; }
            }
            if (dot == InvalidIndex || dot == nameStart || dot + 1 >= path.Length()) { return false; }
            for (SizeType i = dot + 1; i < path.Length(); ++i)
            {
                char ch = path[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                extension.PushBack(ch);
            }
            return true;
        }
    };
}
#endif  // ASL_IO_FILEEXTENSIONLOWER_H
