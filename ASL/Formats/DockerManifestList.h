// ASL/Formats/DockerManifestList.h
// Docker manifest list / image index 判定与条目计数
#ifndef ASL_FORMATS_DOCKERMANIFESTLIST_H
#define ASL_FORMATS_DOCKERMANIFESTLIST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Docker 清单列表字段。</summary>
    struct DockerManifestListInfo
    {
        /// <summary>mediaType 字符串。</summary>
        String MediaType;
        /// <summary>manifests 条目数，按 digest 键计数。</summary>
        SizeType ManifestCount = 0;
        /// <summary>是否为清单列表（manifest.list 或 image.index）。</summary>
        bool IsManifestList = false;
    };

    /// <summary>Docker 清单列表解析器。</summary>
    class DockerManifestList final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DockerManifestList() = delete;
        /// <summary>扫描清单列表文本。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>找到 mediaType 时返回 true。</returns>
        static bool Parse(StringView text, DockerManifestListInfo& info)
        {
            const StringView media = FindStringValue(text, StringView("\"mediaType\""));
            if (media.IsEmpty()) { return false; }
            DockerManifestListInfo result;
            result.MediaType = String(media);
            result.IsManifestList = IsListMediaType(media);
            result.ManifestCount = CountOccurrences(text, StringView("\"digest\""));
            info = std::move(result);
            return true;
        }
        /// <summary>判断 mediaType 是否为清单列表类型。</summary>
        /// <param name="mediaType">mediaType 文本。</param>
        /// <returns>含 manifest.list 或 image.index 时返回 true。</returns>
        [[nodiscard]] static bool IsListMediaType(StringView mediaType) noexcept
        {
            return mediaType.Contains(StringView("manifest.list"))
                || mediaType.Contains(StringView("image.index"));
        }
        /// <summary>统计子串出现次数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">子串。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountOccurrences(StringView text, StringView pattern) noexcept
        {
            if (pattern.IsEmpty()) { return 0; }
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType at = text.IndexOf(pattern, start);
                if (at == StringView::NPos) { break; }
                ++count;
                start = at + pattern.Length();
            }
            return count;
        }
    private:
        /// <summary>取键后面第一个字符串值。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="key">含引号的键文本。</param>
        /// <returns>字符串值；未找到返回空视图。</returns>
        static StringView FindStringValue(StringView text, StringView key) noexcept
        {
            const SizeType at = text.IndexOf(key);
            if (at == StringView::NPos) { return StringView(); }
            SizeType index = at + key.Length();
            while (index < text.Length() && text[index] != '"') { ++index; }
            if (index >= text.Length()) { return StringView(); }
            const SizeType start = index + 1;
            index = start;
            while (index < text.Length() && text[index] != '"') { ++index; }
            return text.SubView(start, index - start);
        }
    };
}
#endif  // ASL_FORMATS_DOCKERMANIFESTLIST_H
