// ASL/Formats/PurlSpec.h
// Package URL（purl）规范
#ifndef ASL_FORMATS_PURLSPEC_H
#define ASL_FORMATS_PURLSPEC_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>purl 字段。</summary>
    struct PurlSpecInfo
    {
        /// <summary>包类型（小写，如 npm、pypi、maven）。</summary>
        String Type;
        /// <summary>命名空间（可能为空，多段用 / 连接）。</summary>
        String Namespace;
        /// <summary>包名（必填）。</summary>
        String Name;
        /// <summary>版本（@ 之后）。</summary>
        String Version;
        /// <summary>限定符原文（? 之后）。</summary>
        String Qualifiers;
        /// <summary>子路径（# 之后）。</summary>
        String Subpath;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>purl 解析器。</summary>
    /// <remarks>
    /// 形如 pkg:type/namespace/name@version?qualifiers#subpath。
    /// 类型与命名空间按规范转小写，包名保留原大小写；本解析器不做百分号解码。
    /// 路径里第一段是类型，最后一段是包名，中间的段拼回命名空间。
    /// </remarks>
    class PurlSpec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PurlSpec() = delete;

        /// <summary>判断文本是否带 pkg: 前缀（大小写不敏感）。</summary>
        /// <param name="purl">purl 文本。</param>
        /// <returns>带前缀返回 true。</returns>
        static bool HasScheme(StringView purl) noexcept
        {
            if (purl.Length() < 4) { return false; }
            const char p = purl.Data()[0];
            const char k = purl.Data()[1];
            const char g = purl.Data()[2];
            if (p != 'p' && p != 'P') { return false; }
            if (k != 'k' && k != 'K') { return false; }
            if (g != 'g' && g != 'G') { return false; }
            return purl.Data()[3] == ':';
        }

        /// <summary>解析 purl。</summary>
        /// <param name="purl">purl 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>类型与包名都存在返回 true。</returns>
        static bool Parse(StringView purl, PurlSpecInfo& info)
        {
            if (!HasScheme(purl)) { return false; }
            StringView rest = purl.SubString(4);
            PurlSpecInfo result;
            const SizeType hash = rest.IndexOf('#');
            if (hash != StringView::NPos)
            {
                result.Subpath = String(rest.SubString(hash + 1));
                rest = rest.SubString(0, hash);
            }
            const SizeType question = rest.IndexOf('?');
            if (question != StringView::NPos)
            {
                result.Qualifiers = String(rest.SubString(question + 1));
                rest = rest.SubString(0, question);
            }
            const SizeType at = rest.LastIndexOf('@');
            if (at != StringView::NPos)
            {
                result.Version = String(rest.SubString(at + 1));
                rest = rest.SubString(0, at);
            }
            const Collections::List<StringView> segments = rest.Split('/');
            if (segments.Count() < 2) { return false; }
            if (segments[0].IsEmpty() || segments[segments.Count() - 1].IsEmpty()) { return false; }
            result.Type = String(segments[0]).ToLowerInvariant();
            result.Name = String(segments[segments.Count() - 1]);
            for (SizeType index = 1; index + 1 < segments.Count(); ++index)
            {
                if (segments[index].IsEmpty()) { return false; }
                if (!result.Namespace.IsEmpty()) { result.Namespace.PushBack('/'); }
                result.Namespace.Append(String(segments[index]).ToLowerInvariant());
            }
            if (result.Type.IsEmpty() || result.Name.IsEmpty()) { return false; }
            result.IsValid = true;
            info = std::move(result);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_PURLSPEC_H
