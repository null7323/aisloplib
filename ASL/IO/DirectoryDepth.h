// ASL/IO/DirectoryDepth.h
// 路径层级深度工具
#ifndef ASL_IO_DIRECTORYDEPTH_H
#define ASL_IO_DIRECTORYDEPTH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径层级深度工具内核。</summary>
    class DirectoryDepth final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DirectoryDepth() = delete;
        /// <summary>统计路径目录层级数（忽略根斜杠，尾部斜杠计一层）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>层级数。</returns>
        [[nodiscard]] static SizeType Of(StringView path) noexcept
        {
            SizeType depth = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (path[i] != '/' && path[i] != '\\') { continue; }
                if (i == 0) { continue; }
                if (i + 1 == path.Length()) { ++depth; break; }
                if (path[i - 1] != '/' && path[i - 1] != '\\') { ++depth; }
            }
            return depth;
        }
        /// <summary>逐段判断 path 是否位于 base 目录内。</summary>
        /// <param name="base">基准目录。</param>
        /// <param name="path">待查路径。</param>
        /// <returns>位于其内返回 true。</returns>
        [[nodiscard]] static bool IsWithin(StringView base, StringView path) noexcept
        {
            SizeType b = 0, p = 0;
            while (b < base.Length() || p < path.Length())
            {
                SizeType be = b, pe = p;
                while (be < base.Length() && base[be] != '/' && base[be] != '\\') { ++be; }
                while (pe < path.Length() && path[pe] != '/' && path[pe] != '\\') { ++pe; }
                const StringView bs = base.SubView(b, be - b);
                const StringView ps = path.SubView(p, pe - p);
                if (bs != ps) { return false; }
                b = (be < base.Length()) ? be + 1 : be;
                p = (pe < path.Length()) ? pe + 1 : pe;
                while (b < base.Length() && (base[b] == '/' || base[b] == '\\')) { ++b; }
                while (p < path.Length() && (path[p] == '/' || path[p] == '\\')) { ++p; }
                if (b >= base.Length()) { return p < path.Length(); }
            }
            return false;
        }
    };
}
#endif  // ASL_IO_DIRECTORYDEPTH_H
