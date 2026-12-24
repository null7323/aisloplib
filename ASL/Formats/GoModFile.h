// ASL/Formats/GoModFile.h
// go.mod 模块与依赖
#ifndef ASL_FORMATS_GOMODFILE_H
#define ASL_FORMATS_GOMODFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>go.mod 依赖项。</summary>
    struct GoModuleRequirement
    {
        /// <summary>模块路径。</summary>
        String Path;
        /// <summary>版本。</summary>
        String Version;
        /// <summary>是否 indirect 依赖。</summary>
        bool Indirect = false;
    };

    /// <summary>go.mod 摘要。</summary>
    struct GoModFile
    {
        /// <summary>module 路径。</summary>
        String Module;
        /// <summary>go 版本。</summary>
        String GoVersion;
        /// <summary>依赖列表。</summary>
        Collections::List<GoModuleRequirement> Requires;

        /// <summary>解析 go.mod 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <returns>解析结果。</returns>
        static GoModFile Parse(StringView text)
        {
            GoModFile result;
            bool inRequireBlock = false;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                StringView trimmed = line.Trim();
                if (trimmed.Length() == 0 || trimmed.Data()[0] == '/') { continue; }
                if (inRequireBlock)
                {
                    if (trimmed.Data()[0] == ')')
                    {
                        inRequireBlock = false;
                        continue;
                    }
                    PushRequirement(trimmed, result.Requires);
                    continue;
                }
                if (trimmed.StartsWith(StringView("module ")))
                {
                    result.Module = trimmed.SubString(7).Trim().ToString();
                }
                else if (trimmed.StartsWith(StringView("go ")))
                {
                    result.GoVersion = trimmed.SubString(3).Trim().ToString();
                }
                else if (trimmed.StartsWith(StringView("require (")))
                {
                    inRequireBlock = true;
                }
                else if (trimmed.StartsWith(StringView("require ")))
                {
                    PushRequirement(trimmed.SubString(8).Trim(), result.Requires);
                }
            }
            return result;
        }
    private:
        /// <summary>解析单条 require。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="requires">输出列表。</param>
        static void PushRequirement(StringView line, Collections::List<GoModuleRequirement>& requirements)
        {
            SizeType space = 0;
            while (space < line.Length() && line.Data()[space] != ' ' && line.Data()[space] != '\t')
            {
                ++space;
            }
            if (space >= line.Length()) { return; }
            GoModuleRequirement requirement;
            requirement.Path = line.SubString(0, space).ToString();
            const StringView rest = line.SubString(space).Trim();
            SizeType versionEnd = 0;
            while (versionEnd < rest.Length() && rest.Data()[versionEnd] != ' '
                   && rest.Data()[versionEnd] != '\t')
            {
                ++versionEnd;
            }
            requirement.Version = rest.SubString(0, versionEnd).ToString();
            requirement.Indirect = rest.SubString(versionEnd).IndexOf(StringView("indirect"))
                != InvalidIndex;
            if (!requirement.Path.IsEmpty()) { requirements.PushBack(std::move(requirement)); }
        }
    };
}
#endif  // ASL_FORMATS_GOMODFILE_H
