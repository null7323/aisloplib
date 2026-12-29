// ASL/Net/UrlPathCombine.h
// URL 路径拼接与点段规范化工具
#ifndef ASL_NET_URLPATHCOMBINE_H
#define ASL_NET_URLPATHCOMBINE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>URL 路径拼接与点段规范化工具。</summary>
    class UrlPathCombine final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlPathCombine() = delete;

        /// <summary>按 RFC3986 remove_dot_segments 规范化路径。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>规范化后的路径。</returns>
        [[nodiscard]] static String Normalize(StringView path) noexcept
        {
            Collections::List<StringView> segments;
            SizeType start = 0;
            const bool leading = !path.IsEmpty() && path[0] == '/';
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i != path.Length() && path[i] != '/') { continue; }
                const StringView seg = path.SubView(start, i - start);
                if (seg == StringView(".."))
                {
                    if (!segments.IsEmpty() && segments[segments.Count() - 1] != StringView("..")) { segments.RemoveAt(segments.Count() - 1); }
                    else if (!leading) { segments.Add(seg); }
                }
                else if (seg != StringView(".") && !seg.IsEmpty()) { segments.Add(seg); }
                start = i + 1;
            }
            StringBuilder out;
            if (leading) { out.Append('/'); }
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                if (i > 0) { out.Append('/'); }
                out.Append(segments[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>以 base 为基准拼接相对路径并规范化。</summary>
        /// <param name="base">基础路径。</param>
        /// <param name="child">相对路径。</param>
        /// <returns>拼接后的规范路径。</returns>
        [[nodiscard]] static String Join(StringView base, StringView child) noexcept
        {
            if (child.IsEmpty()) { return Normalize(base); }
            if (child[0] == '/') { return Normalize(child); }
            SizeType cut = base.Length();
            while (cut > 0 && base[cut - 1] != '/') { --cut; }
            return Normalize(String(base.SubView(0, cut)) + String(child));
        }

        /// <summary>检测路径中是否存在会越过根目录的上行段。</summary>
        /// <param name="path">待检测路径。</param>
        /// <returns>存在越界上行段返回 true。</returns>
        [[nodiscard]] static bool HasTraversal(StringView path) noexcept
        {
            Int32 depth = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i != path.Length() && path[i] != '/') { continue; }
                const StringView seg = path.SubView(start, i - start);
                if (seg == StringView("..")) { --depth; if (depth < 0) { return true; } }
                else if (seg != StringView(".") && !seg.IsEmpty()) { ++depth; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断路径是否以斜杠结尾。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>以斜杠结尾返回 true。</returns>
        [[nodiscard]] static bool EndsWithSlash(StringView path) noexcept
        {
            return !path.IsEmpty() && path[path.Length() - 1] == '/';
        }

        /// <summary>统计规范化路径中的非空路径段数。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>路径段数量。</returns>
        [[nodiscard]] static SizeType SegmentCount(StringView path) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= path.Length(); ++i)
            {
                if (i != path.Length() && path[i] != '/') { continue; }
                const StringView seg = path.SubView(start, i - start);
                if (!seg.IsEmpty() && seg != StringView(".") && seg != StringView("..")) { ++count; }
                start = i + 1;
            }
            return count;
        }

    };
}
#endif  // ASL_NET_URLPATHCOMBINE_H
