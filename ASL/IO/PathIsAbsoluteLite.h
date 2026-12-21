// ASL/IO/PathIsAbsoluteLite.h
// 绝对路径判定
#ifndef ASL_IO_PATHISABSOLUTELITE_H
#define ASL_IO_PATHISABSOLUTELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>绝对路径判定工具。</summary>
    class PathIsAbsoluteLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathIsAbsoluteLite() = delete;
        /// <summary>判断路径是否以分隔符或盘符加分隔符开头。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>为绝对路径返回 true。</returns>
        [[nodiscard]] static bool IsAbsolute(StringView path)
        {
            if (path.IsEmpty()) { return false; }
            if (path[0] == '/' || path[0] == '\\') { return true; }
            if (path.Length() >= 3)
            {
                const char drive = path[0];
                const bool letter = (drive >= 'a' && drive <= 'z') || (drive >= 'A' && drive <= 'Z');
                if (letter && path[1] == ':' && (path[2] == '/' || path[2] == '\\')) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_IO_PATHISABSOLUTELITE_H
