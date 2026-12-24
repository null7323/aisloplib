// ASL/Formats/SitemapUrlSet.h
// sitemap.xml 的 urlset / sitemapindex 判定与 loc 计数
#ifndef ASL_FORMATS_SITEMAPURLSET_H
#define ASL_FORMATS_SITEMAPURLSET_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>站点地图字段。</summary>
    struct SitemapUrlSetInfo
    {
        /// <summary>是否为 sitemapindex 索引文件。</summary>
        bool IsSitemapIndex = false;
        /// <summary>loc 元素条数。</summary>
        SizeType LocCount = 0;
    };

    /// <summary>站点地图解析器。</summary>
    class SitemapUrlSet final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SitemapUrlSet() = delete;
        /// <summary>判定类型并统计 loc。</summary>
        /// <param name="xml">XML 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>loc 元素条数。</returns>
        static SizeType Parse(StringView xml, SitemapUrlSetInfo& info)
        {
            if (xml.IsEmpty())
            {
                info = SitemapUrlSetInfo();
                return 0;
            }
            SitemapUrlSetInfo result;
            result.IsSitemapIndex = xml.Contains(StringView("<sitemapindex"));
            result.LocCount = CountOccurrences(xml, StringView("<loc>"));
            info = std::move(result);
            return info.LocCount;
        }
        /// <summary>判断是否为 urlset 文件。</summary>
        /// <param name="xml">XML 文本。</param>
        /// <returns>出现 urlset 根元素时返回 true。</returns>
        [[nodiscard]] static bool IsUrlSet(StringView xml) noexcept
        {
            return xml.Contains(StringView("<urlset"));
        }
        /// <summary>统计子串出现次数。</summary>
        /// <param name="xml">XML 文本。</param>
        /// <param name="pattern">子串。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountOccurrences(StringView xml, StringView pattern) noexcept
        {
            if (pattern.IsEmpty()) { return 0; }
            SizeType count = 0;
            SizeType start = 0;
            const SizeType xmlLength = xml.Length();
            while (start < xmlLength)
            {
                const SizeType at = xml.IndexOf(pattern, start);
                if (at == StringView::NPos) { break; }
                ++count;
                start = at + pattern.Length();
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_SITEMAPURLSET_H
