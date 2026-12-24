// ASL/CodeDom/PreprocessorDirective.h
// 预处理指令行解析
#ifndef ASL_CODEDOM_PREPROCESSORDIRECTIVE_H
#define ASL_CODEDOM_PREPROCESSORDIRECTIVE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>预处理指令行解析工具。</summary>
    class PreprocessorDirective final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PreprocessorDirective() = delete;
        /// <summary>预处理指令解析结果。</summary>
        struct Info
        {
            /// <summary>指令名视图（不含 #）。</summary>
            StringView Directive;
            /// <summary>指令参数视图（已裁剪）。</summary>
            StringView Argument;
            /// <summary>是否为尖括号包含路径。</summary>
            bool IsAngled = false;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>解析单行预处理指令。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>合法指令返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, Info& info) noexcept
        {
            info = Info();
            SizeType index = 0;
            while (index < line.Length() && (line[index] == ' ' || line[index] == '\t')) { ++index; }
            if (index >= line.Length() || line[index] != '#') { return false; }
            ++index;
            while (index < line.Length() && (line[index] == ' ' || line[index] == '\t')) { ++index; }
            const SizeType start = index;
            while (index < line.Length() && ((line[index] >= 'a' && line[index] <= 'z') ||
                                              (line[index] >= 'A' && line[index] <= 'Z'))) { ++index; }
            if (index == start) { return false; }
            info.Directive = line.SubView(start, index - start);
            SizeType argEnd = line.Length();
            while (argEnd > index && (line[argEnd - 1] == ' ' || line[argEnd - 1] == '\t' ||
                                       line[argEnd - 1] == '\r')) { --argEnd; }
            while (index < argEnd && (line[index] == ' ' || line[index] == '\t')) { ++index; }
            info.Argument = line.SubView(index, argEnd - index);
            info.IsAngled = info.Argument.Length() >= 2 && info.Argument[0] == '<' &&
                            info.Argument[info.Argument.Length() - 1] == '>';
            info.Valid = true;
            return true;
        }
        /// <summary>提取 #include 的路径并判断是否尖括号形式。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="path">输出路径（先清空）。</param>
        /// <param name="angled">输出是否尖括号。</param>
        /// <returns>合法 include 返回 true。</returns>
        [[nodiscard]] static bool IncludePath(StringView line, String& path, bool& angled)
        {
            path.Clear();
            path.Reserve(line.Length());
            angled = false;
            Info info;
            if (!Parse(line, info) || info.Directive != StringView("include")) { return false; }
            const StringView argument = info.Argument;
            if (argument.Length() >= 3 && argument[0] == '"' &&
                argument[argument.Length() - 1] == '"')
            {
                for (SizeType i = 1; i + 1 < argument.Length(); ++i) { path.PushBack(argument[i]); }
                return true;
            }
            if (argument.Length() >= 3 && argument[0] == '<' &&
                argument[argument.Length() - 1] == '>')
            {
                angled = true;
                for (SizeType i = 1; i + 1 < argument.Length(); ++i) { path.PushBack(argument[i]); }
                return true;
            }
            return false;
        }
        /// <summary>提取 #define 的宏名与替换文本。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="name">输出宏名视图。</param>
        /// <param name="value">输出替换文本视图（可为空）。</param>
        /// <returns>合法 define 返回 true。</returns>
        [[nodiscard]] static bool DefineName(StringView line, StringView& name, StringView& value) noexcept
        {
            name = StringView();
            value = StringView();
            Info info;
            if (!Parse(line, info) || info.Directive != StringView("define")) { return false; }
            const StringView argument = info.Argument;
            if (argument.IsEmpty()) { return false; }
            SizeType end = 0;
            while (end < argument.Length() && argument[end] != ' ' && argument[end] != '\t' &&
                   argument[end] != '(') { ++end; }
            if (end == 0) { return false; }
            name = argument.SubView(0, end);
            while (end < argument.Length() && (argument[end] == ' ' || argument[end] == '\t')) { ++end; }
            value = argument.SubView(end);
            return true;
        }
        /// <summary>判断行是否为指定名称的预处理指令。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="directive">指令名（不含 #）。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool IsDirective(StringView line, StringView directive) noexcept
        {
            Info info;
            return Parse(line, info) && info.Directive == directive;
        }
    };
}
#endif  // ASL_CODEDOM_PREPROCESSORDIRECTIVE_H
