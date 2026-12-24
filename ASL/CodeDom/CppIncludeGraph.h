// ASL/CodeDom/CppIncludeGraph.h
// C++ 头文件引用关系提取工具
#ifndef ASL_CODEDOM_CPPINCLUDEGRAPH_H
#define ASL_CODEDOM_CPPINCLUDEGRAPH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>C++ 头文件引用关系提取工具内核。</summary>
    class CppIncludeGraph final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CppIncludeGraph() = delete;
        /// <summary>解析 #include 行目标与括号类型。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="target">输出包含路径。</param>
        /// <param name="system">输出是否为尖括号形式。</param>
        /// <returns>是合法 include 行返回 true。</returns>
        static bool ParseInclude(StringView line, StringView& target, bool& system)
        {
            SizeType i = 0;
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            if (!line.SubView(i).StartsWith(StringView("#include"))) { return false; }
            i += 8;
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            if (i >= line.Length()) { return false; }
            const char open = line[i];
            const char close = (open == '<') ? '>' : (open == '"') ? '"' : '\0';
            if (close == '\0') { return false; }
            system = (open == '<');
            const SizeType start = ++i;
            while (i < line.Length() && line[i] != close && line[i] != '\n') { ++i; }
            if (i >= line.Length() || i == start) { return false; }
            target = line.SubView(start, i - start);
            return true;
        }
        /// <summary>提取文本中所有 include 目标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="targets">输出目标数组。</param>
        /// <param name="systemFlags">输出系统头文件标记。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>include 数，容量不足返回 0。</returns>
        static SizeType Scan(StringView text, StringView* targets, bool* systemFlags, SizeType capacity)
        {
            SizeType count = 0, cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType end = cursor;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                StringView target; bool system = false;
                if (ParseInclude(text.SubView(cursor, end - cursor), target, system))
                {
                    if (count >= capacity) { return 0; }
                    targets[count] = target; systemFlags[count] = system; ++count;
                }
                cursor = (end < text.Length()) ? end + 1 : end;
            }
            return count;
        }
    };
}
#endif  // ASL_CODEDOM_CPPINCLUDEGRAPH_H
