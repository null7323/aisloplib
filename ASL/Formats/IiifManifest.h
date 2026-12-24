// ASL/Formats/IiifManifest.h
// IIIF Presentation 清单类型与画布计数
#ifndef ASL_FORMATS_IIIFMANIFEST_H
#define ASL_FORMATS_IIIFMANIFEST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>IIIF 清单字段。</summary>
    struct IiifManifestInfo
    {
        /// <summary>类型，取 Manifest 或 Collection。</summary>
        String Type;
        /// <summary>序列条数，按 sc:Sequence 标记计数。</summary>
        SizeType SequenceCount = 0;
        /// <summary>画布条数，按 sc:Canvas 标记计数。</summary>
        SizeType ItemCount = 0;
        /// <summary>是否为集合类型。</summary>
        bool IsCollection = false;
    };

    /// <summary>IIIF 清单解析器。</summary>
    /// <remarks>
    /// 只做字符串扫描：先看文本里出现 Collection 还是 Manifest，
    /// 再按 sc:Sequence 与 sc:Canvas 标记统计序列与画布条数。
    /// </remarks>
    class IiifManifest final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IiifManifest() = delete;
        /// <summary>扫描清单文本。</summary>
        /// <param name="text">JSON-LD 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>识别出 Manifest 或 Collection 时返回 true。</returns>
        static bool Parse(StringView text, IiifManifestInfo& info)
        {
            if (text.IsEmpty()) { return false; }
            IiifManifestInfo result;
            result.IsCollection = text.Contains(StringView("Collection"));
            if (result.IsCollection)
            {
                result.Type = String(StringView("Collection"));
            }
            else if (text.Contains(StringView("Manifest")))
            {
                result.Type = String(StringView("Manifest"));
            }
            result.SequenceCount = CountOccurrences(text, StringView("sc:Sequence"));
            result.ItemCount = CountOccurrences(text, StringView("sc:Canvas"));
            const bool recognized = !result.Type.IsEmpty();
            info = std::move(result);
            return recognized;
        }
        /// <summary>统计子串出现次数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">子串。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountOccurrences(StringView text, StringView pattern) noexcept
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
    };
}
#endif  // ASL_FORMATS_IIIFMANIFEST_H
