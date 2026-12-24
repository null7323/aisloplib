// ASL/IO/PathCompareFast.h
// 路径比较与哈希
#ifndef ASL_IO_PATHCOMPAREFAST_H
#define ASL_IO_PATHCOMPAREFAST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径比较（大小写不敏感、分隔符归一）。</summary>
    /// <remarks>
    /// Windows 路径常见反斜杠与正斜杠混用、盘符大小写不一；
    /// 比较时把 '\\' 视为 '/'、字母折叠为小写，避免先规范化再比较的分配。
    /// </remarks>
    class PathCompareFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathCompareFast() = delete;
        /// <summary>比较两个路径是否等价。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <returns>等价返回 true。</returns>
        [[nodiscard]] static bool Equals(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                if (Normalize(left.Data()[i]) != Normalize(right.Data()[i])) { return false; }
            }
            return true;
        }
        /// <summary>路径哈希（与 Equals 一致的等价类）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 Hash(StringView path) noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                hash ^= static_cast<Byte>(Normalize(path.Data()[i]));
                hash *= 1099511628211ull;
            }
            return hash;
        }
        /// <summary>比较两个路径的字典序（按归一化字符）。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <returns>左小返回 -1，相等返回 0，左大返回 1。</returns>
        [[nodiscard]] static int Compare(StringView left, StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length() ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const char a = Normalize(left.Data()[i]);
                const char b = Normalize(right.Data()[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }
    private:
        /// <summary>字符归一化（分隔符与大小写）。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>归一化字符。</returns>
        [[nodiscard]] static char Normalize(char ch) noexcept
        {
            if (ch == '\\') { return '/'; }
            if (ch >= 'A' && ch <= 'Z') { return static_cast<char>(ch - 'A' + 'a'); }
            return ch;
        }
    };
}
#endif  // ASL_IO_PATHCOMPAREFAST_H
