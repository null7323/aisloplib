// ASL/Formats/PnpmLockYaml.h
// pnpm 锁文件 pnpm-lock.yaml
#ifndef ASL_FORMATS_PNPMLOCKYAML_H
#define ASL_FORMATS_PNPMLOCKYAML_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>pnpm-lock.yaml 摘要。</summary>
    struct PnpmLockFields
    {
        /// <summary>lockfileVersion 的值，如 6.0。</summary>
        String LockfileVersion;
        /// <summary>是否出现顶层 importers: 键。</summary>
        bool HasImporters = false;
        /// <summary>是否出现顶层 packages: 键。</summary>
        bool HasPackages = false;
        /// <summary>顶层键总数。</summary>
        SizeType TopLevelKeyCount = 0;
    };

    /// <summary>pnpm-lock.yaml 解析器。</summary>
    /// <remarks>
    /// YAML 的顶格键没有缩进，值为 "键: 值" 或 "键:" 后接缩进块。这里只关心
    /// lockfileVersion 的值以及 importers / packages 两个顶层键是否存在，
    /// 因此按顶格行判断，缩进行一律跳过。
    /// </remarks>
    class PnpmLockYaml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PnpmLockYaml() = delete;
        /// <summary>解析 pnpm-lock.yaml 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>版本号存在且出现 importers 或 packages 键时返回 true。</returns>
        static bool Parse(StringView text, PnpmLockFields& fields)
        {
            PnpmLockFields result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].TrimEnd();
                if (line.IsEmpty()) { continue; }
                if (line[0] == ' ' || line[0] == '\t') { continue; }
                if (line[0] == '#') { continue; }
                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { continue; }
                const StringView key = line.SubString(0, colon).Trim();
                if (key.IsEmpty()) { continue; }
                ++result.TopLevelKeyCount;
                if (key == "lockfileVersion")
                {
                    result.LockfileVersion = String(line.SubString(colon + 1).Trim().Trim('\''));
                }
                else if (key == "importers") { result.HasImporters = true; }
                else if (key == "packages") { result.HasPackages = true; }
            }
            fields = std::move(result);
            return !fields.LockfileVersion.IsEmpty() && (fields.HasImporters || fields.HasPackages);
        }
        /// <summary>判断是否 pnpm v6 格式。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>版本号以 6 开头时返回 true。</returns>
        [[nodiscard]] static bool IsVersion6(const PnpmLockFields& fields) noexcept
        {
            return !fields.LockfileVersion.IsEmpty() && fields.LockfileVersion[0] == '6';
        }
    };
}
#endif  // ASL_FORMATS_PNPMLOCKYAML_H
