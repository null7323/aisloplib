// ============================================================================
//  ASL/Net/UrlPathJoinFast.h
//  URL 路径合并与点段消除（RFC 3986 风格词法解析，不处理查询串）
// ============================================================================
#ifndef ASL_NET_URLPATHJOINFAST_H
#define ASL_NET_URLPATHJOINFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>URL 路径拼接与点段（. / ..）消除。</summary>
    class UrlPathJoinFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPathJoinFast() = delete;

        /// <summary>消除路径中的 "." 与 ".." 段并规范斜杠。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出路径（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType RemoveDotSegments(StringView path, String& output)
        {
            output.Clear();
            const SizeType length = path.Length();
            if (length == 0) { return 0; }
            const bool leadingSlash = path[0] == '/';
            Collections::List<StringView> segments;
            SizeType position = 0;
            while (position < length)
            {
                while (position < length && path[position] == '/') { ++position; }
                if (position >= length) { break; }
                SizeType end = position;
                while (end < length && path[end] != '/') { ++end; }
                const StringView segment = path.SubString(position, end - position);
                if (segment == StringView("."))
                {
                    // 当前目录段直接丢弃
                }
                else if (segment == StringView(".."))
                {
                    if (!segments.IsEmpty() &&
                        segments[segments.Count() - 1] != StringView(".."))
                    {
                        segments.RemoveAt(segments.Count() - 1);
                    }
                    else if (!leadingSlash)
                    {
                        segments.PushBack(segment);
                    }
                }
                else
                {
                    segments.PushBack(segment);
                }
                position = end;
            }
            bool trailingSlash = path[length - 1] == '/';
            if (length >= 2 && path[length - 2] == '/' && path[length - 1] == '.')
            {
                trailingSlash = true;
            }
            if (length >= 3 && path[length - 3] == '/' &&
                path[length - 2] == '.' && path[length - 1] == '.')
            {
                trailingSlash = true;
            }
            if (leadingSlash) { output.PushBack('/'); }
            for (SizeType index = 0; index < segments.Count(); ++index)
            {
                if (index != 0) { output.PushBack('/'); }
                const StringView segment = segments[index];
                for (SizeType i = 0; i < segment.Length(); ++i)
                {
                    output.PushBack(segment[i]);
                }
            }
            if (trailingSlash && !output.IsEmpty() &&
                output[output.Length() - 1] != '/')
            {
                output.PushBack('/');
            }
            if (output.IsEmpty() && leadingSlash) { output.PushBack('/'); }
            return output.Length();
        }

        /// <summary>按相对引用解析路径（忽略引用的查询串与片段）。</summary>
        /// <param name="basePath">基础路径（目录或文件路径）。</param>
        /// <param name="reference">相对/绝对路径引用。</param>
        /// <param name="output">解析结果（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Resolve(StringView basePath, StringView reference,
                                String& output)
        {
            output.Clear();
            SizeType referenceEnd = reference.Length();
            for (SizeType index = 0; index < reference.Length(); ++index)
            {
                if (reference[index] == '?' || reference[index] == '#')
                {
                    referenceEnd = index;
                    break;
                }
            }
            const StringView path = reference.SubString(0, referenceEnd);
            if (path.IsEmpty())
            {
                return RemoveDotSegments(basePath, output);
            }
            if (path[0] == '/')
            {
                return RemoveDotSegments(path, output);
            }
            SizeType lastSlash = InvalidIndex;
            for (SizeType index = 0; index < basePath.Length(); ++index)
            {
                if (basePath[index] == '/') { lastSlash = index; }
            }
            String merged;
            if (lastSlash != InvalidIndex)
            {
                merged.Append(basePath.SubString(0, lastSlash + 1));
            }
            merged.Append(path);
            return RemoveDotSegments(StringView(merged), output);
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_URLPATHJOINFAST_H
