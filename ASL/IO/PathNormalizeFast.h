// ============================================================================
//  ASL/IO/PathNormalizeFast.h
//  词法路径规范化：折叠分隔符与点段、处理 .. 回退、保留绝对/相对语义
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置里的相对路径、归档条目与日志路径常含有重复斜杠、./ 与 a/../。
//  若直接拼接到文件系统，既产生不稳定字符串又可能留下目录穿越段。本文件
//  只做词法规范化：统一 '/'、去掉 '.'、在可回退时消去 '..'（相对路径
//  开头无法回退的 '..' 保留），并附带文件名、扩展名与绝对路径判定。
// ============================================================================
#ifndef ASL_IO_PATHNORMALIZEFAST_H
#define ASL_IO_PATHNORMALIZEFAST_H

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::IO
{
    /// <summary>POSIX 风格词法路径规范化与组成部分提取工具。</summary>
    class PathNormalizeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathNormalizeFast() = delete;

        /// <summary>判断路径是否以分隔符开头（绝对路径）。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>以 '/' 或 '\\' 开头返回 true。</returns>
        [[nodiscard]] static bool IsAbsolute(StringView path) noexcept
        {
            if (path.IsEmpty()) { return false; }
            return IsSeparator(path[0]);
        }

        /// <summary>规范化路径文本（'\\' 视为分隔符，输出统一用 '/'）。</summary>
        /// <param name="path">原始路径。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Normalize(StringView path, String& output)
        {
            output.Clear();
            if (path.IsEmpty())
            {
                output.PushBack('.');
                return 1;
            }
            const bool absolute = IsSeparator(path[0]);
            Collections::List<StringView> parts;
            SizeType pos = 0;
            const SizeType length = path.Length();
            while (pos < length)
            {
                while (pos < length && IsSeparator(path[pos])) { ++pos; }
                if (pos >= length) { break; }
                const SizeType start = pos;
                while (pos < length && !IsSeparator(path[pos])) { ++pos; }
                const StringView segment = path.SubView(start, pos - start);
                if (segment == StringView(".")) { continue; }
                if (segment == StringView(".."))
                {
                    if (parts.Count() > 0 &&
                        !(parts[parts.Count() - 1] == StringView("..")))
                    {
                        parts.PopBack();
                    }
                    else if (!absolute)
                    {
                        parts.PushBack(segment);
                    }
                    continue;
                }
                parts.PushBack(segment);
            }
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                if (i != 0) { output.PushBack('/'); }
                const StringView part = parts[i];
                output.Reserve(output.Length() + part.Length());
                for (SizeType j = 0; j < part.Length(); ++j)
                {
                    output.PushBack(part[j]);
                }
            }
            if (output.IsEmpty()) { output.PushBack('.'); }
            return output.Length();
        }

        /// <summary>提取最后一个分隔符之后的文件名词。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>文件名视图；尾部为分隔符或空路径时为空。</returns>
        [[nodiscard]] static StringView FileName(StringView path) noexcept
        {
            SizeType lastSeparator = static_cast<SizeType>(-1);
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (IsSeparator(path[i])) { lastSeparator = i; }
            }
            if (lastSeparator == static_cast<SizeType>(-1)) { return path; }
            const SizeType start = lastSeparator + 1;
            return path.SubView(start, path.Length() - start);
        }

        /// <summary>提取文件名最后一个点开始的扩展名（含点）。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>扩展名视图；无扩展名或以点开头的隐藏文件返回空。</returns>
        [[nodiscard]] static StringView Extension(StringView path) noexcept
        {
            SizeType baseStart = 0;
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (IsSeparator(path[i])) { baseStart = i + 1; }
            }
            SizeType dot = static_cast<SizeType>(-1);
            for (SizeType i = baseStart; i < path.Length(); ++i)
            {
                if (path[i] == '.') { dot = i; }
            }
            if (dot == static_cast<SizeType>(-1) || dot == baseStart)
            {
                return StringView();
            }
            return path.SubView(dot, path.Length() - dot);
        }

    private:
        [[nodiscard]] static bool IsSeparator(char ch) noexcept
        {
            return ch == '/' || ch == '\\';
        }
    };
}  // namespace ASL::IO

#endif  // ASL_IO_PATHNORMALIZEFAST_H
