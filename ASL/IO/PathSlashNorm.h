// ASL/IO/PathSlashNorm.h
// 统一路径分隔符工具
#ifndef ASL_IO_PATHSLASHNORM_H
#define ASL_IO_PATHSLASHNORM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>统一路径分隔符工具。</summary>
    class PathSlashNorm final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathSlashNorm() = delete;
        /// <summary>把路径中的反斜杠原地替换为正斜杠。</summary>
        /// <param name="path">待修改路径。</param>
        /// <returns>无返回值。</returns>
        static void Normalize(String& path) noexcept
        {
                for (SizeType i = 0; i < path.Length(); ++i)
                {
                    if (path[i] == '\\') { path[i] = '/'; }
                }
        }
        /// <summary>返回统一为正向斜杠的新路径。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>归一化后的字符串。</returns>
        [[nodiscard]] static String CopyNormalized(StringView path) noexcept
        {
                String result(path);
                Normalize(result);
                return result;
        }
        /// <summary>统计任意方向分隔符个数。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>分隔符个数。</returns>
        [[nodiscard]] static SizeType CountSlashes(StringView path) noexcept
        {
                SizeType count = 0;
                for (SizeType i = 0; i < path.Length(); ++i)
                {
                    if (path[i] == '/' || path[i] == '\\') { ++count; }
                }
                return count;
        }
        /// <summary>判定路径是否含反斜杠。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>存在反斜杠返回 true。</returns>
        [[nodiscard]] static bool HasBackslash(StringView path) noexcept
        {
                for (SizeType i = 0; i < path.Length(); ++i) { if (path[i] == '\\') { return true; } }
                return false;
        }
    };
}
#endif  // ASL_IO_PATHSLASHNORM_H
