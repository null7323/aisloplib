// ============================================================================
//  ASL/IO/PathTreeFast.h
//  路径树词法：段深度、父路径、共同祖先与包含关系
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  虚拟文件系统、归档浏览器与沙箱校验需要判断路径层级、父目录以及
//  某路径是否位于根目录之内。调用操作系统 API 既慢又依赖文件是否存在；
//  本文件只做词法段分析，统一 '/' 与 '\\'，可安全用于未落地路径。
// ============================================================================
#ifndef ASL_IO_PATHTREEFAST_H
#define ASL_IO_PATHTREEFAST_H

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::IO
{
    /// <summary>路径层级、父路径与祖先关系词法工具。</summary>
    class PathTreeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathTreeFast() = delete;

        /// <summary>统计路径中的有效段数（忽略分隔符与点段）。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数；根路径返回 0。</returns>
        [[nodiscard]] static SizeType Depth(StringView path) noexcept
        {
            SizeType depth = 0;
            SizeType pos = 0;
            while (pos < path.Length())
            {
                while (pos < path.Length() && IsSep(path[pos])) { ++pos; }
                if (pos >= path.Length()) { break; }
                const SizeType start = pos;
                while (pos < path.Length() && !IsSep(path[pos])) { ++pos; }
                const StringView seg = path.SubView(start, pos - start);
                if (seg != StringView(".")) { ++depth; }
            }
            return depth;
        }

        /// <summary>提取父路径（词法，不检查文件系统）。</summary>
        /// <param name="path">路径文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>父路径字节数；根路径返回 "/"，无父段返回 "."。</returns>
        [[nodiscard]] static SizeType Parent(StringView path, String& output)
        {
            output.Clear();
            const bool absolute = !path.IsEmpty() && IsSep(path[0]);
            Collections::List<StringView> parts;
            Split(path, parts);
            if (parts.Count() <= 1)
            {
                output.PushBack(absolute ? '/' : '.');
                return output.Length();
            }
            parts.PopBack();
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                if (i != 0) { output.PushBack('/'); }
                Append(output, parts[i]);
            }
            return output.Length();
        }

        /// <summary>计算两条路径的最长公共祖先段。</summary>
        /// <param name="left">第一条路径。</param>
        /// <param name="right">第二条路径。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>祖先路径字节数；无公共段返回 "/" 或 "."。</returns>
        [[nodiscard]] static SizeType CommonAncestor(StringView left,
                                                       StringView right,
                                                       String& output)
        {
            output.Clear();
            const bool absolute = (!left.IsEmpty() && IsSep(left[0])) &&
                                  (!right.IsEmpty() && IsSep(right[0]));
            Collections::List<StringView> a;
            Collections::List<StringView> b;
            Split(left, a);
            Split(right, b);
            SizeType common = 0;
            const SizeType limit = a.Count() < b.Count() ? a.Count() : b.Count();
            while (common < limit && a[common] == b[common]) { ++common; }
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < common; ++i)
            {
                if (i != 0) { output.PushBack('/'); }
                Append(output, a[i]);
            }
            if (output.IsEmpty()) { output.PushBack('.'); }
            return output.Length();
        }

        /// <summary>判断 path 是否在 ancestor 之下（按完整段匹配）。</summary>
        /// <param name="ancestor">祖先路径。</param>
        /// <param name="path">待检查路径。</param>
        /// <returns>path 的段序列以 ancestor 开头返回 true；根祖先匹配任意路径。</returns>
        [[nodiscard]] static bool IsWithin(StringView ancestor,
                                             StringView path) noexcept
        {
            Collections::List<StringView> a;
            Collections::List<StringView> b;
            Split(ancestor, a);
            Split(path, b);
            if (a.Count() > b.Count()) { return false; }
            for (SizeType i = 0; i < a.Count(); ++i)
            {
                if (a[i] != b[i]) { return false; }
            }
            return true;
        }

    private:
        [[nodiscard]] static bool IsSep(char ch) noexcept
        {
            return ch == '/' || ch == '\\';
        }

        static void Split(StringView path, Collections::List<StringView>& parts)
        {
            SizeType pos = 0;
            const SizeType length = path.Length();
            while (pos < length)
            {
                while (pos < length && IsSep(path[pos])) { ++pos; }
                if (pos >= length) { break; }
                const SizeType start = pos;
                while (pos < length && !IsSep(path[pos])) { ++pos; }
                const StringView seg = path.SubView(start, pos - start);
                if (seg != StringView(".")) { parts.PushBack(seg); }
            }
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(text[i]);
            }
        }
    };
}  // namespace ASL::IO

#endif  // ASL_IO_PATHTREEFAST_H
