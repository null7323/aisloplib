// ASL/IO/PathSegmentScan.h
// 路径段零拷贝扫描
#ifndef ASL_IO_PATHSEGMENTSCAN_H
#define ASL_IO_PATHSEGMENTSCAN_H
#include "../Core/Types.h"
namespace ASL::IO
{
    /// <summary>路径段扫描（归一化重复分隔符与 . / ..）。</summary>
    /// <remarks>
    /// 输出为段偏移数组，调用方可以据此原地折叠路径；
    /// ".." 段通过弹出上一个普通段处理，整个过程不分配内存。
    /// </remarks>
    class PathSegmentScan final
    {
    public:
        /// <summary>段位置。</summary>
        struct Segment
        {
            /// <summary>段起始偏移。</summary>
            SizeType Offset = 0;
            /// <summary>段长度。</summary>
            SizeType Length = 0;
        };
        /// <summary>静态类，禁止实例化。</summary>
        PathSegmentScan() = delete;
        /// <summary>扫描路径中的有效段（跳过空段与 "."，处理 ".."）。</summary>
        /// <param name="path">路径文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="segments">输出段数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>有效段个数。</returns>
        static SizeType Scan(const char* path, SizeType length, Segment* segments,
                             SizeType capacity) noexcept
        {
            if (path == nullptr || segments == nullptr || capacity == 0) { return 0; }
            SizeType total = 0;
            SizeType index = 0;
            while (index < length)
            {
                while (index < length && (path[index] == '/' || path[index] == '\\')) { ++index; }
                if (index >= length) { break; }
                const SizeType begin = index;
                while (index < length && path[index] != '/' && path[index] != '\\') { ++index; }
                const SizeType size = index - begin;
                if (size == 1 && path[begin] == '.') { continue; }
                if (size == 2 && path[begin] == '.' && path[begin + 1] == '.')
                {
                    if (total > 0) { --total; }
                    continue;
                }
                if (total >= capacity) { break; }
                segments[total].Offset = begin;
                segments[total].Length = size;
                ++total;
            }
            return total;
        }
        /// <summary>统计路径分段深度（等价于 Scan 的段数）。</summary>
        /// <param name="path">路径文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>深度。</returns>
        [[nodiscard]] static SizeType Depth(const char* path, SizeType length) noexcept
        {
            if (path == nullptr) { return 0; }
            SizeType depth = 0;
            SizeType index = 0;
            while (index < length)
            {
                while (index < length && (path[index] == '/' || path[index] == '\\')) { ++index; }
                if (index >= length) { break; }
                const SizeType begin = index;
                while (index < length && path[index] != '/' && path[index] != '\\') { ++index; }
                const SizeType size = index - begin;
                if (size == 1 && path[begin] == '.') { continue; }
                if (size == 2 && path[begin] == '.' && path[begin + 1] == '.')
                {
                    if (depth > 0) { --depth; }
                    continue;
                }
                ++depth;
            }
            return depth;
        }
        /// <summary>判断路径是否包含父目录跳转。</summary>
        /// <param name="path">路径文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>含有 ".." 段返回 true。</returns>
        [[nodiscard]] static bool HasParentReference(const char* path, SizeType length) noexcept
        {
            if (path == nullptr) { return false; }
            for (SizeType i = 0; i + 1 < length; ++i)
            {
                if (path[i] != '.') { continue; }
                if (path[i + 1] != '.') { continue; }
                const bool leftBoundary = i == 0 || path[i - 1] == '/' || path[i - 1] == '\\';
                const bool rightBoundary = i + 2 >= length || path[i + 2] == '/'
                    || path[i + 2] == '\\';
                if (leftBoundary && rightBoundary) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_IO_PATHSEGMENTSCAN_H
