// ASL/Formats/GradleDependencies.h
// build.gradle 依赖坐标
#ifndef ASL_FORMATS_GRADLEDEPENDENCIES_H
#define ASL_FORMATS_GRADLEDEPENDENCIES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Gradle 依赖坐标。</summary>
    struct GradleDependency
    {
        /// <summary>配置名（implementation / api / testImplementation 等）。</summary>
        String Configuration;
        /// <summary>group。</summary>
        String Group;
        /// <summary>artifact。</summary>
        String Artifact;
        /// <summary>version（可能为空）。</summary>
        String Version;
    };

    /// <summary>build.gradle 依赖提取器。</summary>
    class GradleDependencies final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GradleDependencies() = delete;
        /// <summary>提取所有字符串形式的依赖。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="dependencies">输出依赖（先清空）。</param>
        /// <returns>依赖个数。</returns>
        static SizeType Parse(StringView text, Collections::List<GradleDependency>& dependencies)
        {
            dependencies.Clear();
            dependencies.Reserve(text.Length());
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
                if (trimmed.Length() == 0 || trimmed.StartsWith(StringView("//"))) { continue; }
                const SizeType quote = trimmed.IndexOf(StringView("\""));
                const SizeType singleQuote = trimmed.IndexOf(StringView("'"));
                SizeType open = quote;
                char quoteChar = '"';
                if (singleQuote != InvalidIndex && (quote == InvalidIndex || singleQuote < quote))
                {
                    open = singleQuote;
                    quoteChar = '\'';
                }
                if (open == InvalidIndex) { continue; }
                const char closeNeedle[2] = {quoteChar, 0};
                const SizeType closeQuote = trimmed.SubString(open + 1).IndexOf(StringView(closeNeedle, 1));
                if (closeQuote == InvalidIndex) { continue; }
                const StringView coordinate = trimmed.SubString(open + 1, closeQuote);
                if (coordinate.IndexOf(StringView(":")) == InvalidIndex) { continue; }
                GradleDependency dependency;
                const StringView head = trimmed.SubString(0, open).Trim();
                SizeType space = 0;
                while (space < head.Length() && head.Data()[space] != ' ' && head.Data()[space] != '(')
                {
                    ++space;
                }
                dependency.Configuration = head.SubString(0, space).ToString();
                SizeType first = 0;
                while (first < coordinate.Length() && coordinate.Data()[first] != ':') { ++first; }
                dependency.Group = coordinate.SubString(0, first).ToString();
                SizeType second = first + 1;
                while (second < coordinate.Length() && coordinate.Data()[second] != ':') { ++second; }
                dependency.Artifact = coordinate.SubString(first + 1, second - first - 1).ToString();
                if (second < coordinate.Length())
                {
                    dependency.Version = coordinate.SubString(second + 1).ToString();
                }
                dependencies.PushBack(std::move(dependency));
            }
            return dependencies.Count();
        }
        /// <summary>按 artifact 查找依赖。</summary>
        /// <param name="dependencies">依赖列表。</param>
        /// <param name="artifact">构件名。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const GradleDependency* Find(
            const Collections::List<GradleDependency>& dependencies, StringView artifact)
        {
            for (SizeType index = 0; index < dependencies.Count(); ++index)
            {
                if (dependencies[index].Artifact == String(artifact)) { return &dependencies[index]; }
            }
            return nullptr;
        }
    };
}
#endif  // ASL_FORMATS_GRADLEDEPENDENCIES_H
