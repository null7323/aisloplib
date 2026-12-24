// ASL/IO/ParentSegment.h
// 父路径提取
#ifndef ASL_IO_PARENTSEGMENT_H
#define ASL_IO_PARENTSEGMENT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>父路径提取工具。</summary>
    class ParentSegment final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ParentSegment() = delete;
        /// <summary>提取去除最后一段后的父路径，保留原有分隔符。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出父路径（先清空）。</param>
        /// <returns>存在父路径返回 true，根段或无分隔符返回 false。</returns>
        [[nodiscard]] static bool Extract(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            if (path.Length() < 2) { return false; }
            SizeType cut = InvalidIndex;
            for (SizeType i = path.Length(); i > 0; --i)
            {
                if (path[i - 1] == '/' || path[i - 1] == '\\') { cut = i - 1; break; }
            }
            if (cut == InvalidIndex || cut == 0) { return false; }
            SizeType end = cut;
            if (end > 1 && (path[end - 1] == '/' || path[end - 1] == '\\')) { --end; }
            for (SizeType i = 0; i < end; ++i) { output.PushBack(path[i]); }
            return !output.IsEmpty();
        }
    };
}
#endif  // ASL_IO_PARENTSEGMENT_H
