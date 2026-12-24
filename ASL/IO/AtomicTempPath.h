// ASL/IO/AtomicTempPath.h
// 原子写入临时路径生成工具
#ifndef ASL_IO_ATOMICTEMPPATH_H
#define ASL_IO_ATOMICTEMPPATH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>原子写入临时路径生成工具内核。</summary>
    class AtomicTempPath final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AtomicTempPath() = delete;
        /// <summary>为目标路径生成同目录临时路径（追加 .tmp）。</summary>
        /// <param name="target">目标路径。</param>
        /// <param name="temporary">输出临时路径（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType ForTarget(StringView target, String& temporary)
        {
            temporary.Clear();
            temporary.Reserve(target.Length());
            const SizeType targetLength = target.Length();
            for (SizeType i = 0; i < targetLength; ++i) { temporary.PushBack(target[i]); }
            for (SizeType i = 0; i < 4; ++i) { temporary.PushBack('.'); }
            temporary.PushBack('t'); temporary.PushBack('m'); temporary.PushBack('p');
            return temporary.Length();
        }
        /// <summary>生成带十六进制标记的唯一临时路径。</summary>
        /// <param name="target">目标路径。</param>
        /// <param name="tag">标记值。</param>
        /// <param name="temporary">输出临时路径（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType WithTag(StringView target, UInt64 tag, String& temporary)
        {
            static const char hex[] = "0123456789abcdef";
            temporary.Clear();
            temporary.Reserve(target.Length());
            const SizeType targetLength = target.Length();
            for (SizeType i = 0; i < targetLength; ++i) { temporary.PushBack(target[i]); }
            temporary.PushBack('.');
            char digits[16]; SizeType n = 0;
            UInt64 v = tag;
            do { digits[n++] = hex[v & 0xFu]; v >>= 4; } while (v != 0);
            for (SizeType i = 0; i < 12 - n; ++i) { temporary.PushBack('0'); }
            while (n > 0) { temporary.PushBack(digits[--n]); }
            temporary.PushBack('.'); temporary.PushBack('t'); temporary.PushBack('m'); temporary.PushBack('p');
            return temporary.Length();
        }
        /// <summary>判断路径是否以 .tmp 结尾。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>是临时路径返回 true。</returns>
        [[nodiscard]] static bool IsTempName(StringView path) noexcept
        {
            return path.Length() >= 4 &&
                   path[path.Length() - 4] == '.' &&
                   path[path.Length() - 3] == 't' &&
                   path[path.Length() - 2] == 'm' &&
                   path[path.Length() - 1] == 'p';
        }
    };
}
#endif  // ASL_IO_ATOMICTEMPPATH_H
