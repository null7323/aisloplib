// ASL/Formats/OciManifest.h
// OCI 镜像清单 JSON 的关键字段扫描
#ifndef ASL_FORMATS_OCIMANIFEST_H
#define ASL_FORMATS_OCIMANIFEST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OCI 镜像清单字段。</summary>
    struct OciManifestInfo
    {
        /// <summary>schemaVersion 数值。</summary>
        SizeType SchemaVersion = 0;
        /// <summary>mediaType 字符串。</summary>
        String MediaType;
        /// <summary>层数，按 layers 里的 digest 键计数。</summary>
        SizeType LayerCount = 0;
        /// <summary>mediaType 是否表示索引（image.index）。</summary>
        bool IsIndex = false;
    };

    /// <summary>OCI 镜像清单解析器。</summary>
    /// <remarks>
    /// 只做字符串扫描，不引入 JSON 解析器：先定位 schemaVersion 键取数字，
    /// 再取第一个 mediaType 的字符串值，最后按 digest 键统计层数。
    /// </remarks>
    class OciManifest final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OciManifest() = delete;
        /// <summary>扫描清单文本。</summary>
        /// <param name="text">清单 JSON 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>找到 schemaVersion 键时返回 true。</returns>
        static bool Parse(StringView text, OciManifestInfo& info)
        {
            if (text.IsEmpty()) { return false; }
            const StringView schemaKey = StringView("\"schemaVersion\"");
            const SizeType schemaAt = text.IndexOf(schemaKey);
            if (schemaAt == StringView::NPos) { return false; }
            OciManifestInfo result;
            result.SchemaVersion = ReadNumber(text.SubView(schemaAt + schemaKey.Length()));
            result.MediaType = String(ReadString(text, StringView("\"mediaType\"")));
            result.IsIndex = result.MediaType.Contains(StringView("image.index"));
            result.LayerCount = CountKey(text, StringView("\"digest\""));
            info = std::move(result);
            return true;
        }
        /// <summary>取键后面第一个字符串值。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="key">含引号的键文本。</param>
        /// <returns>字符串值；未找到返回空视图。</returns>
        static StringView ReadString(StringView text, StringView key)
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
        /// <summary>统计键出现的次数。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="key">含引号的键文本。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountKey(StringView text, StringView key)
        {
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType at = text.IndexOf(key, start);
                if (at == StringView::NPos) { break; }
                ++count;
                start = at + key.Length();
            }
            return count;
        }
    private:
        /// <summary>取文本中第一个连续数字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值；没有数字返回 0。</returns>
        static SizeType ReadNumber(StringView text) noexcept
        {
            SizeType index = 0;
            while (index < text.Length() && (text[index] < '0' || text[index] > '9')) { ++index; }
            SizeType value = 0;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                value = value * 10 + static_cast<SizeType>(text[index] - '0');
                ++index;
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_OCIMANIFEST_H
