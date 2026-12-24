// ASL/Net/UrlPathNormalize.h
// URL 路径点段规范化
#ifndef ASL_NET_URLPATHNORMALIZE_H
#define ASL_NET_URLPATHNORMALIZE_H
#include "../Core/Types.h"
#include "../String.h"
#include <vector>
namespace ASL::Net
{
    /// <summary>URL 路径点段规范化工具。</summary>
    class UrlPathNormalize final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPathNormalize() = delete;
        /// <summary>按 RFC 3986 移除点段并折叠重复斜杠。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Normalize(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            if (path.IsEmpty()) { return 0; }
            const bool absolute = path[0] == '/';
            const bool trailing = path[path.Length() - 1] == '/' ||
                EndsWithSegment(path, StringView(".")) || EndsWithSegment(path, StringView(".."));
            std::vector<StringView> segments;
            SizeType index = 0;
            const SizeType pathLength = path.Length();
            while (index < pathLength)
            {
                while (index < path.Length() && path[index] == '/') { ++index; }
                if (index >= path.Length()) { break; }
                const SizeType start = index;
                while (index < path.Length() && path[index] != '/') { ++index; }
                const StringView segment = path.SubView(start, index - start);
                if (segment == StringView(".")) { continue; }
                if (segment == StringView(".."))
                {
                    if (!segments.empty()) { segments.pop_back(); }
                    continue;
                }
                segments.push_back(segment);
            }
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < segments.size(); ++i)
            {
                if (i > 0) { output.PushBack('/'); }
                for (SizeType k = 0; k < segments[i].Length(); ++k) { output.PushBack(segments[i][k]); }
            }
            if (trailing && !output.IsEmpty() && output[output.Length() - 1] != '/') { output.PushBack('/'); }
            if (output.IsEmpty() && absolute) { output.PushBack('/'); }
            return output.Length();
        }
        /// <summary>判断路径是否以斜杠开头。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>绝对路径返回 true。</returns>
        [[nodiscard]] static bool IsAbsolute(StringView path) noexcept
        {
            return !path.IsEmpty() && path[0] == '/';
        }
        /// <summary>统计非空段数量。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>段数量。</returns>
        [[nodiscard]] static SizeType SegmentCount(StringView path) noexcept
        {
            SizeType count = 0, index = 0;
            const SizeType pathLength = path.Length();
            while (index < pathLength)
            {
                while (index < path.Length() && path[index] == '/') { ++index; }
                if (index >= path.Length()) { break; }
                ++count;
                while (index < path.Length() && path[index] != '/') { ++index; }
            }
            return count;
        }
        /// <summary>判断路径是否含 '.' 或 '..' 段。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>含点段返回 true。</returns>
        [[nodiscard]] static bool HasDotSegments(StringView path) noexcept
        {
            SizeType index = 0;
            const SizeType pathLength = path.Length();
            while (index < pathLength)
            {
                while (index < path.Length() && path[index] == '/') { ++index; }
                const SizeType start = index;
                while (index < path.Length() && path[index] != '/') { ++index; }
                const StringView segment = path.SubView(start, index - start);
                if (segment == StringView(".") || segment == StringView("..")) { return true; }
            }
            return false;
        }
        /// <summary>提取路径最后一个非空段。</summary>
        /// <param name="path">输入路径。</param>
        /// <returns>末段视图。</returns>
        [[nodiscard]] static StringView FileName(StringView path) noexcept
        {
            SizeType end = path.Length();
            while (end > 0 && path[end - 1] == '/') { --end; }
            SizeType start = end;
            while (start > 0 && path[start - 1] != '/') { --start; }
            return path.SubView(start, end - start);
        }
    private:
        /// <summary>判断路径末尾是否为指定段。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="segment">目标段。</param>
        /// <returns>以该段结尾返回 true。</returns>
        [[nodiscard]] static bool EndsWithSegment(StringView path, StringView segment) noexcept
        {
            if (path.Length() < segment.Length()) { return false; }
            const SizeType start = path.Length() - segment.Length();
            if (start > 0 && path[start - 1] != '/') { return false; }
            const SizeType segmentLength = segment.Length();
            for (SizeType i = 0; i < segmentLength; ++i)
            {
                if (path[start + i] != segment[i]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_NET_URLPATHNORMALIZE_H
