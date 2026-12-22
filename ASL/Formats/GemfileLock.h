// ASL/Formats/GemfileLock.h
// Ruby 包管理器锁文件 Gemfile.lock
#ifndef ASL_FORMATS_GEMFILELOCK_H
#define ASL_FORMATS_GEMFILELOCK_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Gemfile.lock 摘要。</summary>
    struct GemfileLockFields
    {
        /// <summary>GEM 段下的 gem 条数。</summary>
        SizeType GemCount = 0;
        /// <summary>首个 gem 名称。</summary>
        String FirstGem;
        /// <summary>首个 gem 的版本。</summary>
        String FirstVersion;
        /// <summary>是否出现 GEM 段。</summary>
        bool HasGemSection = false;
    };

    /// <summary>Gemfile.lock 解析器。</summary>
    /// <remarks>
    /// 文件按顶格的段名分行（GEM、PLATFORMS、DEPENDENCIES 等）。GEM 段里以 4 个
    /// 空格缩进、形如 "名称 (1.2.3)" 的行是 gem 条目；6 空格缩进的是该 gem 的依赖，
    /// 2 空格缩进的是 remote: 与 specs: 说明，都不计入条数。
    /// </remarks>
    class GemfileLock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GemfileLock() = delete;
        /// <summary>解析 Gemfile.lock 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>找到 GEM 段且至少有一个 gem 时返回 true。</returns>
        static bool Parse(StringView text, GemfileLockFields& fields)
        {
            GemfileLockFields result;
            bool inGem = false;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView raw = lines[index].TrimEnd();
                const StringView line = raw.Trim();
                if (line.IsEmpty()) { continue; }
                if (CountIndent(raw) == 0)
                {
                    inGem = line.StartsWith(StringView("GEM"));
                    if (inGem) { result.HasGemSection = true; }
                    continue;
                }
                if (!inGem) { continue; }
                if (CountIndent(raw) != 4) { continue; }
                const SizeType open = line.IndexOf('(');
                const SizeType close = line.IndexOf(')');
                if (open == StringView::NPos || close == StringView::NPos) { continue; }
                if (close <= open + 1) { continue; }
                if (result.GemCount == 0)
                {
                    result.FirstGem = String(line.SubString(0, open).Trim());
                    result.FirstVersion = String(line.SubString(open + 1, close - open - 1).Trim());
                }
                ++result.GemCount;
            }
            fields = std::move(result);
            return fields.HasGemSection && fields.GemCount > 0;
        }
        /// <summary>统计行首空格数。</summary>
        /// <param name="line">文本行。</param>
        /// <returns>行首空格个数（制表符按 1 计）。</returns>
        static SizeType CountIndent(StringView line) noexcept
        {
            SizeType count = 0;
            while (count < line.Length() && (line[count] == ' ' || line[count] == '\t')) { ++count; }
            return count;
        }
        /// <summary>判断是否解析到 gem。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>gem 条数非零时返回 true。</returns>
        [[nodiscard]] static bool HasGems(const GemfileLockFields& fields) noexcept
        {
            return fields.GemCount != 0;
        }
    };
}
#endif  // ASL_FORMATS_GEMFILELOCK_H
