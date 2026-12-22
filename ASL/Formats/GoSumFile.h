// ASL/Formats/GoSumFile.h
// Go 模块校验文件 go.sum
#ifndef ASL_FORMATS_GOSUMFILE_H
#define ASL_FORMATS_GOSUMFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>go.sum 摘要。</summary>
    struct GoSumFields
    {
        /// <summary>条目数（每个模块版本一行）。</summary>
        SizeType EntryCount = 0;
        /// <summary>首个模块路径。</summary>
        String FirstModule;
        /// <summary>首个模块版本。</summary>
        String FirstVersion;
        /// <summary>首个模块的校验和。</summary>
        String FirstHash;
    };

    /// <summary>go.sum 解析器。</summary>
    /// <remarks>
    /// 每行由空格分成三列：模块路径、版本、校验和。模块路径可以带 /go.mod 后缀
    /// 表示只校验其 go.mod 文件；以 # 开头的注释行与空行不计入条目数。
    /// </remarks>
    class GoSumFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GoSumFile() = delete;
        /// <summary>解析 go.sum 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>合法条目数。</returns>
        static SizeType Parse(StringView text, GoSumFields& fields)
        {
            GoSumFields result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (line[0] == '#') { continue; }
                const Collections::List<StringView> parts = line.Split(' ');
                if (parts.Count() != 3) { continue; }
                if (parts[0].IsEmpty() || parts[1].IsEmpty()) { continue; }
                if (result.EntryCount == 0)
                {
                    result.FirstModule = String(parts[0]);
                    result.FirstVersion = String(parts[1]);
                    result.FirstHash = String(parts[2]);
                }
                ++result.EntryCount;
            }
            fields = std::move(result);
            return fields.EntryCount;
        }
        /// <summary>判断条目是否只针对 go.mod。</summary>
        /// <param name="module">模块路径</param>
        /// <returns>路径以 /go.mod 结尾时返回 true。</returns>
        [[nodiscard]] static bool IsGoModEntry(StringView module) noexcept
        {
            return module.EndsWith(StringView("/go.mod"));
        }
        /// <summary>判断校验和是否带 h1: 前缀。</summary>
        /// <param name="hash">校验和文本。</param>
        /// <returns>以 h1: 开头时返回 true。</returns>
        [[nodiscard]] static bool IsChecksum(StringView hash) noexcept
        {
            return hash.StartsWith(StringView("h1:"));
        }
    };
}
#endif  // ASL_FORMATS_GOSUMFILE_H
