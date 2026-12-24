// ASL/IO/PathScanKernels.h
// 路径扫描内核
#ifndef ASL_IO_PATHSCANKERNELS_H
#define ASL_IO_PATHSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径扫描内核工具。</summary>
    class PathScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathScanKernels() = delete;
        /// <summary>提取扩展名（不含点），点文件不算扩展名。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>扩展名视图；不存在返回空视图。</returns>
        [[nodiscard]] static StringView FindExtension(StringView path) noexcept
        {
            SizeType start = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (IsSeparator(path[i])) { start = i + 1; }
            }
            SizeType dot = InvalidIndex;
            for (SizeType i = path.Length(); i > start + 1; --i)
            {
                if (path[i - 1] == '.') { dot = i - 1; break; }
            }
            if (dot == InvalidIndex || dot + 1 >= path.Length()) { return StringView(); }
            return path.SubView(dot + 1);
        }
        /// <summary>提取路径末段名称（忽略末尾分隔符）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>末段视图。</returns>
        [[nodiscard]] static StringView BaseName(StringView path) noexcept
        {
            SizeType end = path.Length();
            while (end > 0 && IsSeparator(path[end - 1])) { --end; }
            SizeType start = end;
            while (start > 0 && !IsSeparator(path[start - 1])) { --start; }
            return path.SubView(start, end - start);
        }
        /// <summary>提取目录部分（不含最后一段与分隔符）。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>目录视图；无分隔符返回空视图。</returns>
        [[nodiscard]] static StringView DirName(StringView path) noexcept
        {
            SizeType end = path.Length();
            while (end > 0 && IsSeparator(path[end - 1])) { --end; }
            SizeType separator = InvalidIndex;
            for (SizeType i = end; i > 0; --i)
            {
                if (IsSeparator(path[i - 1])) { separator = i - 1; break; }
            }
            if (separator == InvalidIndex) { return StringView(); }
            while (separator > 0 && IsSeparator(path[separator - 1])) { --separator; }
            return path.SubView(0, separator);
        }
        /// <summary>拼接两段路径，自动补一个正斜杠。</summary>
        /// <param name="left">左段。</param>
        /// <param name="right">右段。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Join(StringView left, StringView right, String& output)
        {
            output.Clear();
            output.Reserve(left.Length());
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i) { output.PushBack(left[i]); }
            if (!left.IsEmpty() && !right.IsEmpty() && !IsSeparator(left[left.Length() - 1]) &&
                !IsSeparator(right[0])) { output.PushBack('/'); }
            const SizeType rightLength = right.Length();
            for (SizeType i = 0; i < rightLength; ++i) { output.PushBack(right[i]); }
            return output.Length();
        }
        /// <summary>判断路径是否以分隔符结尾。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>以分隔符结尾返回 true。</returns>
        [[nodiscard]] static bool HasTrailingSeparator(StringView path) noexcept
        {
            return !path.IsEmpty() && IsSeparator(path[path.Length() - 1]);
        }
    private:
        /// <summary>是否为路径分隔符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是分隔符返回 true。</returns>
        [[nodiscard]] static bool IsSeparator(char ch) noexcept
        {
            return ch == '/' || ch == '\\';
        }
    };
}
#endif  // ASL_IO_PATHSCANKERNELS_H
