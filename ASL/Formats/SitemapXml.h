// ============================================================================
//  ASL/Formats/SitemapXml.h
//  sitemap.xml 站点地图读写（URL 集合子集）
//
//    * 解析 <urlset> 内 <url> 的 loc/lastmod/changefreq/priority；
//    * 忽略 XML 声明与注释，保留命名空间；
//    * 写出规范 XML；缺 urlset/loc 或未闭合标签报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SITEMAPXML_H
#define ASL_FORMATS_SITEMAPXML_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>站点地图 URL 条目。</summary>
    struct SitemapUrl final
    {
        /// <summary>页面 URL（&lt;loc&gt;）。</summary>
        String Location;
        /// <summary>最后修改日期（可空）。</summary>
        String LastMod;
        /// <summary>更新频率（可空）。</summary>
        String ChangeFreq;
        /// <summary>优先级（可空）。</summary>
        String Priority;
    };

    /// <summary>站点地图文档。</summary>
    struct SitemapDocument final
    {
        /// <summary>xmlns 属性（可空）。</summary>
        String Xmlns;
        /// <summary>URL 条目列表。</summary>
        Collections::List<SitemapUrl> Urls;
    };

    /// <summary>sitemap.xml 解析与写出。</summary>
    class SitemapXml final
    {
    public:
        /// <summary>解析站点地图文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SitemapDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const SizeType open = text.IndexOf("<urlset");
            const SizeType close = text.LastIndexOf("</urlset>");
            if (open == InvalidIndex || close == InvalidIndex || close < open)
            {
                return Fail(error, "missing <urlset>");
            }
            const StringView root = StringView(text.Data() + open, close - open);
            const SizeType headEnd = root.IndexOf('>');
            if (headEnd == InvalidIndex) { return Fail(error, "unclosed <urlset>"); }
            const StringView attrs(root.Data() + 7, headEnd - 7);
            SitemapDocument document;
            const SizeType xmlns = attrs.IndexOf("xmlns=\"");
            if (xmlns != InvalidIndex)
            {
                const SizeType start = xmlns + 7;
                const SizeType end = attrs.IndexOf('"', start);
                if (end == InvalidIndex) { return Fail(error, "unclosed xmlns"); }
                document.Xmlns = String(StringView(attrs.Data() + start, end - start));
            }
            SizeType cursor = headEnd + 1;
            while (true)
            {
                const SizeType uOpen = root.IndexOf("<url>", cursor);
                if (uOpen == InvalidIndex) { break; }
                const SizeType uClose = root.IndexOf("</url>", uOpen + 5);
                if (uClose == InvalidIndex) { return Fail(error, "unclosed <url>"); }
                const StringView block(root.Data() + uOpen + 5, uClose - uOpen - 5);
                SitemapUrl url;
                if (!Extract(block, "loc", url.Location) || url.Location.IsEmpty())
                {
                    return Fail(error, "missing <loc>");
                }
                (void)Extract(block, "lastmod", url.LastMod);
                (void)Extract(block, "changefreq", url.ChangeFreq);
                (void)Extract(block, "priority", url.Priority);
                document.Urls.PushBack(std::move(url));
                cursor = uClose + 6;
            }
            if (document.Urls.Count() == 0) { return Fail(error, "no <url> entries"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 sitemap.xml 文本。</summary>
        /// <param name="document">站点地图文档。</param>
        /// <returns>XML 文本；URL 非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SitemapDocument& document)
        {
            if (document.Urls.Count() == 0) { return String(); }
            String output("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<urlset");
            if (!document.Xmlns.IsEmpty())
            {
                output.Append(String(" xmlns=\""));
                output.Append(document.Xmlns);
                output.PushBack('"');
            }
            output.Append(String(">\n"));
            for (const SitemapUrl& url : document.Urls)
            {
                if (url.Location.IsEmpty()) { return String(); }
                output.Append(String("  <url>\n    <loc>"));
                output.Append(Escape(url.Location));
                output.Append(String("</loc>\n"));
                if (!url.LastMod.IsEmpty())
                {
                    output.Append(String("    <lastmod>"));
                    output.Append(Escape(url.LastMod));
                    output.Append(String("</lastmod>\n"));
                }
                if (!url.ChangeFreq.IsEmpty())
                {
                    output.Append(String("    <changefreq>"));
                    output.Append(Escape(url.ChangeFreq));
                    output.Append(String("</changefreq>\n"));
                }
                if (!url.Priority.IsEmpty())
                {
                    output.Append(String("    <priority>"));
                    output.Append(Escape(url.Priority));
                    output.Append(String("</priority>\n"));
                }
                output.Append(String("  </url>\n"));
            }
            output.Append(String("</urlset>\n"));
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool Extract(StringView block, const char* tag, String& value)
        {
            String open("<");
            open.Append(String(tag));
            open.PushBack('>');
            String close("</");
            close.Append(String(tag));
            close.PushBack('>');
            const SizeType start = block.IndexOf(StringView(open));
            if (start == InvalidIndex) { return false; }
            const SizeType bodyStart = start + open.Length();
            const SizeType end = block.IndexOf(StringView(close), bodyStart);
            if (end == InvalidIndex) { return false; }
            value = Unescape(StringView(block.Data() + bodyStart, end - bodyStart));
            return true;
        }

        [[nodiscard]] static String Unescape(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '&' && text.SubView(i).StartsWith(StringView("&amp;")))
                {
                    output.PushBack('&'); i += 4; continue;
                }
                if (text[i] == '&' && text.SubView(i).StartsWith(StringView("&lt;")))
                {
                    output.PushBack('<'); i += 3; continue;
                }
                if (text[i] == '&' && text.SubView(i).StartsWith(StringView("&gt;")))
                {
                    output.PushBack('>'); i += 3; continue;
                }
                if (text[i] == '&' && text.SubView(i).StartsWith(StringView("&quot;")))
                {
                    output.PushBack('"'); i += 5; continue;
                }
                output.PushBack(text[i]);
            }
            return output;
        }

        [[nodiscard]] static String Escape(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '&') { output.Append(String("&amp;")); }
                else if (ch == '<') { output.Append(String("&lt;")); }
                else if (ch == '>') { output.Append(String("&gt;")); }
                else { output.PushBack(ch); }
            }
            return output;
        }
    };
}  // namespace ASL::Formats
#endif
