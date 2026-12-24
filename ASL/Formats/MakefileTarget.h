// ASL/Formats/MakefileTarget.h
// Makefile 规则目标
#ifndef ASL_FORMATS_MAKEFILETARGET_H
#define ASL_FORMATS_MAKEFILETARGET_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Makefile 目标摘要。</summary>
    struct MakefileFields
    {
        /// <summary>规则目标数（不含 .PHONY 里的伪目标）。</summary>
        SizeType TargetCount = 0;
        /// <summary>首个目标名。</summary>
        String FirstTarget;
        /// <summary>是否出现 .PHONY 声明。</summary>
        bool HasPhony = false;
        /// <summary>.PHONY 里声明的伪目标数。</summary>
        SizeType PhonyCount = 0;
    };

    /// <summary>Makefile 规则行解析器：跳过命令行、注释、赋值与 .PHONY 声明。</summary>
    class MakefileTarget final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MakefileTarget() = delete;
        /// <summary>解析 Makefile 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>至少识别到一个规则目标时返回 true。</returns>
        static bool Parse(StringView text, MakefileFields& fields)
        {
            MakefileFields result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView raw = lines[index].TrimEnd();
                if (raw.IsEmpty() || raw[0] == '\t') { continue; }
                const StringView line = raw.Trim();
                if (line[0] == '#') { continue; }
                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { continue; }
                if (colon + 1 < line.Length() && line[colon + 1] == '=') { continue; }
                const StringView target = line.SubString(0, colon).Trim();
                if (!IsTargetName(target)) { continue; }
                if (target.StartsWith(StringView(".PHONY")))
                {
                    result.HasPhony = true;
                    result.PhonyCount += CountWords(line.SubString(colon + 1));
                    continue;
                }
                ++result.TargetCount;
                if (result.FirstTarget.IsEmpty()) { result.FirstTarget = String(FirstWord(target)); }
            }
            fields = std::move(result);
            return fields.TargetCount > 0;
        }
        /// <summary>判断目标名是否可用。</summary>
        /// <param name="target">冒号前的文本。</param>
        /// <returns>非空且不含赋值、展开、注释符号时返回 true。</returns>
        [[nodiscard]] static bool IsTargetName(StringView target) noexcept
        {
            if (target.IsEmpty()) { return false; }
            const SizeType targetLength = target.Length();
            for (SizeType index = 0; index < targetLength; ++index)
            {
                const char ch = target[index];
                if (ch == '=' || ch == '$' || ch == '(' || ch == ')' || ch == '{' || ch == '}' || ch == '#') { return false; }
            }
            return true;
        }
        /// <summary>统计空白分隔的单词数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>单词个数。</returns>
        static SizeType CountWords(StringView text) noexcept
        {
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] == ' ' || text[index] == '\t') { continue; }
                ++count;
                while (index < text.Length() && text[index] != ' ' && text[index] != '\t') { ++index; }
            }
            return count;
        }
    private:
        static StringView FirstWord(StringView text) noexcept
        {
            const SizeType end = text.IndexOf(' ');
            return end == StringView::NPos ? text : text.SubString(0, end);
        }
    };
}
#endif  // ASL_FORMATS_MAKEFILETARGET_H
