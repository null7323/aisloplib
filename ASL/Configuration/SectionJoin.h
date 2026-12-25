// ASL/Configuration/SectionJoin.h
// 配置节路径拼接
#ifndef ASL_CONFIGURATION_SECTIONJOIN_H
#define ASL_CONFIGURATION_SECTIONJOIN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Configuration
{
    /// <summary>配置节路径拼接。</summary>
    class SectionJoin final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SectionJoin() = delete;
        /// <summary>把节名与键名拼成 section.key 路径。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <returns>配置路径。</returns>
        [[nodiscard]] static String Join(StringView section, StringView key) noexcept
        {
                String result(section);
                if (!result.IsEmpty()) { result.PushBack('.'); }
                result.Append(key);
                return result;
        }
        /// <summary>取配置路径父节（最后一个点号之前）。</summary>
        /// <param name="path">配置路径。</param>
        /// <returns>父节视图。</returns>
        [[nodiscard]] static StringView Parent(StringView path) noexcept
        {
                for (SizeType i = path.Length(); i > 0; --i)
                {
                    if (path[i - 1] == '.') { return path.SubView(0, i - 1); }
                }
                return StringView();
        }
        /// <summary>取配置路径最后一段。</summary>
        /// <param name="path">配置路径。</param>
        /// <returns>末段视图。</returns>
        [[nodiscard]] static StringView Leaf(StringView path) noexcept
        {
                for (SizeType i = path.Length(); i > 0; --i)
                {
                    if (path[i - 1] == '.') { return path.SubView(i); }
                }
                return path;
        }
        /// <summary>统计配置路径的点分隔层级（空路径返回 0）。</summary>
        /// <param name="path">配置路径。</param>
        /// <returns>层级数。</returns>
        [[nodiscard]] static SizeType Depth(StringView path) noexcept
        {
                if (path.IsEmpty()) { return 0; }
                SizeType depth = 1;
                for (SizeType i = 0; i < path.Length(); ++i) { if (path[i] == '.') { ++depth; } }
                return depth;
        }
    };
}
#endif  // ASL_CONFIGURATION_SECTIONJOIN_H
