// ============================================================================
//  ASL/CodeDom/CodeNamespaceFast.h
//  点分命名空间词法：段校验、按序号提取、段数统计与拼接
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  多语言代码生成器需要反复校验与拆分 A.B.C 形式的命名空间。每次按 '.'
//  构造子串会产生临时对象且容易遗漏空段；本文件直接在视图上识别合法
//  标识符段，提供 IsValid、CountSegments、SegmentAt 与 Join，零分配。
// ============================================================================
#ifndef ASL_CODEDOM_CODENAMESPACEFAST_H
#define ASL_CODEDOM_CODENAMESPACEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>点分命名空间校验与分段工具。</summary>
    class CodeNamespaceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeNamespaceFast() = delete;

        /// <summary>判断段是否为合法标识符（字母或下划线开头）。</summary>
        /// <param name="segment">段视图。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidSegment(StringView segment) noexcept
        {
            if (segment.IsEmpty() || !IsStart(segment[0])) { return false; }
            for (SizeType i = 1; i < segment.Length(); ++i)
            {
                if (!IsPart(segment[i])) { return false; }
            }
            return true;
        }

        /// <summary>判断点分命名空间是否合法。</summary>
        /// <param name="ns">命名空间视图；空串视为全局命名空间。</param>
        /// <returns>所有段均合法返回 true；含空段或非法字符返回 false。</returns>
        [[nodiscard]] static bool IsValid(StringView ns) noexcept
        {
            if (ns.IsEmpty()) { return true; }
            if (ns[0] == '.' || ns[ns.Length() - 1] == '.') { return false; }
            SizeType start = 0;
            for (SizeType i = 0; i <= ns.Length(); ++i)
            {
                if (i == ns.Length() || ns[i] == '.')
                {
                    if (!IsValidSegment(ns.SubView(start, i - start)))
                    {
                        return false;
                    }
                    start = i + 1;
                }
            }
            return true;
        }

        /// <summary>统计命名空间段数。</summary>
        /// <param name="ns">命名空间视图。</param>
        /// <returns>段数；空串返回 0。</returns>
        [[nodiscard]] static SizeType CountSegments(StringView ns) noexcept
        {
            if (ns.IsEmpty()) { return 0; }
            SizeType count = 1;
            for (SizeType i = 0; i < ns.Length(); ++i)
            {
                if (ns[i] == '.') { ++count; }
            }
            return count;
        }

        /// <summary>提取指定序号的命名空间段视图。</summary>
        /// <param name="ns">命名空间视图。</param>
        /// <param name="index">0 基段序号。</param>
        /// <param name="segment">成功时写入段视图。</param>
        /// <returns>序号有效返回 true。</returns>
        [[nodiscard]] static bool SegmentAt(StringView ns, SizeType index,
                                              StringView& segment) noexcept
        {
            if (ns.IsEmpty()) { return false; }
            SizeType current = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= ns.Length(); ++i)
            {
                if (i == ns.Length() || ns[i] == '.')
                {
                    if (current == index)
                    {
                        segment = ns.SubView(start, i - start);
                        return true;
                    }
                    ++current;
                    start = i + 1;
                }
            }
            return false;
        }

        /// <summary>用点连接命名空间段数组。</summary>
        /// <param name="segments">段数组。</param>
        /// <param name="count">段个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Join(const StringView* segments,
                                             SizeType count, String& output)
        {
            output.Clear();
            if (segments == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack('.'); }
                output.Reserve(output.Length() + segments[i].Length());
                for (SizeType j = 0; j < segments[i].Length(); ++j)
                {
                    output.PushBack(segments[i][j]);
                }
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static bool IsStart(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                   ch == '_';
        }

        [[nodiscard]] static bool IsPart(char ch) noexcept
        {
            return IsStart(ch) || (ch >= '0' && ch <= '9');
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_CODENAMESPACEFAST_H
