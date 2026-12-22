// ASL/Formats/CycloneDxJson.h
// CycloneDX SBOM JSON
#ifndef ASL_FORMATS_CYCLONEDXJSON_H
#define ASL_FORMATS_CYCLONEDXJSON_H
#include "../Core/Types.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CycloneDX SBOM 字段。</summary>
    struct CycloneDxJsonInfo
    {
        /// <summary>bomFormat，应为 CycloneDX。</summary>
        String BomFormat;
        /// <summary>specVersion，如 1.5。</summary>
        String SpecVersion;
        /// <summary>serialNumber（urn:uuid:...）。</summary>
        String SerialNumber;
        /// <summary>components 数组长度。</summary>
        SizeType ComponentCount = 0;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>CycloneDX SBOM 解析器。</summary>
    /// <remarks>
    /// 只读取根对象的 bomFormat、specVersion、serialNumber 与 components 长度，
    /// 不展开依赖图与漏洞信息。bomFormat 缺失或不是 CycloneDX 时判为非法。
    /// </remarks>
    class CycloneDxJson final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CycloneDxJson() = delete;

        /// <summary>解析 SBOM JSON。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>根为 CycloneDX 对象返回 true。</returns>
        static bool Parse(StringView text, CycloneDxJsonInfo& info)
        {
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {})) { return false; }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsObject()) { return false; }
            Serialization::JsonElement element;
            CycloneDxJsonInfo result;
            if (root.TryGetProperty("bomFormat", element)) { result.BomFormat = element.GetString(); }
            if (root.TryGetProperty("specVersion", element)) { result.SpecVersion = element.GetString(); }
            if (root.TryGetProperty("serialNumber", element)) { result.SerialNumber = element.GetString(); }
            if (!SameIgnoreCase(result.BomFormat, "cyclonedx")) { return false; }
            if (root.TryGetProperty("components", element) && element.IsArray())
            {
                result.ComponentCount = element.GetArrayLength();
            }
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>判断 specVersion 是否是已知规格版本。</summary>
        /// <param name="version">版本文本。</param>
        /// <returns>1.2 至 1.6 之一返回 true。</returns>
        static bool IsSupportedVersion(StringView version)
        {
            return version == StringView("1.2") || version == StringView("1.3")
                || version == StringView("1.4") || version == StringView("1.5")
                || version == StringView("1.6");
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="text">待比较文本。</param>
        /// <param name="pattern">目标文本。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        static bool SameIgnoreCase(const String& text, const char* pattern) noexcept
        {
            SizeType index = 0;
            for (; index < text.Length(); ++index)
            {
                if (pattern[index] == '\0') { return false; }
                char left = text.Data()[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left + 32); }
                if (left != pattern[index]) { return false; }
            }
            return pattern[index] == '\0';
        }
    };
}
#endif  // ASL_FORMATS_CYCLONEDXJSON_H
