// ASL/IO/PathMatchKernels.h
// 通配符与路径匹配内核
#ifndef ASL_IO_PATHMATCHKERNELS_H
#define ASL_IO_PATHMATCHKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>通配符与路径匹配内核工具。</summary>
    class PathMatchKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathMatchKernels() = delete;
        /// <summary>通配符匹配，支持 '*'（任意序列）与 '?'（单字符）。</summary>
        /// <param name="pattern">模式串。</param>
        /// <param name="text">目标文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool GlobMatch(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0, t = 0, star = InvalidIndex, mark = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length() && (pattern[p] == '?' || pattern[p] == text[t]))
                {
                    ++p;
                    ++t;
                }
                else if (p < pattern.Length() && pattern[p] == '*')
                {
                    star = p++;
                    mark = t;
                }
                else if (star != InvalidIndex)
                {
                    p = star + 1;
                    t = ++mark;
                }
                else { return false; }
            }
            while (p < pattern.Length() && pattern[p] == '*') { ++p; }
            return p == pattern.Length();
        }
        /// <summary>判断路径扩展名是否匹配（忽略大小写与前导点）。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="extension">目标扩展名，可带前导点。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesExtension(StringView path, StringView extension) noexcept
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
            SizeType extStart = (!extension.IsEmpty() && extension[0] == '.') ? 1 : 0;
            if (dot + 1 + (extension.Length() - extStart) != path.Length()) { return false; }
            for (SizeType i = extStart; i < extension.Length(); ++i)
            {
                if (Lower(extension[i]) != Lower(path[dot + 1 + (i - extStart)])) { return false; }
            }
            return true;
        }
        /// <summary>判断末段名称是否为隐藏文件（以点开头且长度大于 1）。</summary>
        /// <param name="name">文件或路径名。</param>
        /// <returns>隐藏返回 true。</returns>
        [[nodiscard]] static bool IsHidden(StringView name) noexcept
        {
            const StringView base = LastSegment(name);
            return base.Length() > 1 && base[0] == '.';
        }
        /// <summary>返回末段文件名去掉扩展名后的长度。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>主干长度。</returns>
        [[nodiscard]] static SizeType StemLength(StringView path) noexcept
        {
            const StringView base = LastSegment(path);
            if (base.IsEmpty()) { return 0; }
            for (SizeType i = base.Length(); i > 1; --i)
            {
                if (base[i - 1] == '.') { return i - 1; }
            }
            return base.Length();
        }
        /// <summary>把反斜杠统一为正斜杠并折叠重复分隔符。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType NormalizeSeparators(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            bool previousSlash = false;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                char ch = path[i];
                if (ch == '\\') { ch = '/'; }
                if (ch == '/')
                {
                    if (previousSlash) { continue; }
                    previousSlash = true;
                }
                else { previousSlash = false; }
                output.PushBack(ch);
            }
            return output.Length();
        }
    private:
        /// <summary>取路径末段（忽略末尾分隔符）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>末段视图。</returns>
        [[nodiscard]] static StringView LastSegment(StringView path) noexcept
        {
            SizeType end = path.Length();
            while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
            SizeType start = end;
            while (start > 0 && path[start - 1] != '/' && path[start - 1] != '\\') { --start; }
            return path.SubView(start, end - start);
        }
        /// <summary>ASCII 大小写折叠。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }
    };
}
#endif  // ASL_IO_PATHMATCHKERNELS_H
