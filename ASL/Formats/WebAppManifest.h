// ASL/Formats/WebAppManifest.h
// Web App Manifest（manifest.webmanifest）
#ifndef ASL_FORMATS_WEBAPPMANIFEST_H
#define ASL_FORMATS_WEBAPPMANIFEST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>图标项。</summary>
    struct WebAppIcon
    {
        /// <summary>图标地址。</summary>
        String Source;
        /// <summary>尺寸（如 192x192）。</summary>
        String Sizes;
        /// <summary>类型（如 image/png）。</summary>
        String Type;
    };

    /// <summary>Web App Manifest 摘要。</summary>
    struct WebAppManifest
    {
        /// <summary>name。</summary>
        String Name;
        /// <summary>short_name。</summary>
        String ShortName;
        /// <summary>start_url。</summary>
        String StartUrl;
        /// <summary>display（standalone / fullscreen / minimal-ui / browser）。</summary>
        String Display;
        /// <summary>theme_color。</summary>
        String ThemeColor;
        /// <summary>background_color。</summary>
        String BackgroundColor;
        /// <summary>图标列表。</summary>
        Collections::List<WebAppIcon> Icons;

        /// <summary>解析 manifest JSON。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="manifest">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, WebAppManifest& manifest, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {}, error))
            {
                return false;
            }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsObject())
            {
                if (error != nullptr) { *error = String("根必须是对象"); }
                return false;
            }
            WebAppManifest result;
            Serialization::JsonElement element;
            if (root.TryGetProperty("name", element)) { result.Name = element.GetString(); }
            if (root.TryGetProperty("short_name", element))
            {
                result.ShortName = element.GetString();
            }
            if (root.TryGetProperty("start_url", element))
            {
                result.StartUrl = element.GetString();
            }
            if (root.TryGetProperty("display", element)) { result.Display = element.GetString(); }
            if (root.TryGetProperty("theme_color", element))
            {
                result.ThemeColor = element.GetString();
            }
            if (root.TryGetProperty("background_color", element))
            {
                result.BackgroundColor = element.GetString();
            }
            if (root.TryGetProperty("icons", element) && element.IsArray())
            {
                const Collections::List<Serialization::JsonElement> icons = element.EnumerateArray();
                for (SizeType index = 0; index < icons.Count(); ++index)
                {
                    WebAppIcon icon;
                    Serialization::JsonElement field;
                    if (icons[index].TryGetProperty("src", field)) { icon.Source = field.GetString(); }
                    if (icons[index].TryGetProperty("sizes", field)) { icon.Sizes = field.GetString(); }
                    if (icons[index].TryGetProperty("type", field)) { icon.Type = field.GetString(); }
                    result.Icons.PushBack(std::move(icon));
                }
            }
            manifest = std::move(result);
            return true;
        }
        /// <summary>是否满足可安装的最基本条件（name/short_name 与 start_url）。</summary>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] bool IsInstallable() const
        {
            return (!Name.IsEmpty() || !ShortName.IsEmpty()) && !StartUrl.IsEmpty();
        }
    };
}
#endif  // ASL_FORMATS_WEBAPPMANIFEST_H
