// ASL/IO/FileExtIs.h
// 扩展名大小写不敏感匹配
#ifndef ASL_IO_FILEEXTIS_H
#define ASL_IO_FILEEXTIS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>扩展名大小写不敏感匹配工具。</summary>
    class FileExtIs final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileExtIs() = delete;
        /// <summary>判断路径扩展名是否与给定扩展名一致（忽略大小写与前导点）。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="extension">目标扩展名，可带前导点。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView path, StringView extension)
        {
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
            SizeType extStart = 0;
            if (!extension.IsEmpty() && extension[0] == '.') { extStart = 1; }
            if (dot + 1 + (extension.Length() - extStart) != path.Length()) { return false; }
            for (SizeType i = extStart; i < extension.Length(); ++i)
            {
                if (Lower(extension[i]) != Lower(path[dot + 1 + (i - extStart)])) { return false; }
            }
            return true;
        }
    private:
        /// <summary>把 ASCII 大写字母转为小写。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }
    };
}
#endif  // ASL_IO_FILEEXTIS_H
