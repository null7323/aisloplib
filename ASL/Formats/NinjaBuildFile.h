// ASL/Formats/NinjaBuildFile.h
// build.ninja 规则与构建边
#ifndef ASL_FORMATS_NINJABUILDFILE_H
#define ASL_FORMATS_NINJABUILDFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ninja 构建边（build 语句）。</summary>
    struct NinjaEdge
    {
        /// <summary>输出列表原文（空格分隔）。</summary>
        String Outputs;
        /// <summary>规则名。</summary>
        String Rule;
        /// <summary>输入列表原文。</summary>
        String Inputs;
    };

    /// <summary>build.ninja 摘要。</summary>
    struct NinjaBuildFile
    {
        /// <summary>ninja_required_version。</summary>
        String RequiredVersion;
        /// <summary>构建边列表。</summary>
        Collections::List<NinjaEdge> Edges;

        /// <summary>解析 build.ninja。</summary>
        /// <param name="text">文件文本。</param>
        /// <returns>解析结果。</returns>
        static NinjaBuildFile Parse(StringView text)
        {
            NinjaBuildFile result;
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
                const StringView trimmed = line.Trim();
                if (trimmed.Length() == 0 || trimmed.Data()[0] == '#') { continue; }
                if (trimmed.StartsWith(StringView("ninja_required_version")))
                {
                    const SizeType equals = trimmed.IndexOf(StringView("="));
                    if (equals != InvalidIndex)
                    {
                        result.RequiredVersion = trimmed.SubString(equals + 1).Trim().ToString();
                    }
                    continue;
                }
                if (!trimmed.StartsWith(StringView("build "))) { continue; }
                const StringView rest = trimmed.SubString(6);
                const SizeType colon = rest.IndexOf(StringView(":"));
                if (colon == InvalidIndex) { continue; }
                NinjaEdge edge;
                edge.Outputs = rest.SubString(0, colon).Trim().ToString();
                const StringView afterColon = rest.SubString(colon + 1).Trim();
                SizeType space = 0;
                while (space < afterColon.Length() && afterColon.Data()[space] != ' '
                       && afterColon.Data()[space] != '\t')
                {
                    ++space;
                }
                edge.Rule = afterColon.SubString(0, space).ToString();
                edge.Inputs = afterColon.SubString(space).Trim().ToString();
                result.Edges.PushBack(std::move(edge));
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_NINJABUILDFILE_H
