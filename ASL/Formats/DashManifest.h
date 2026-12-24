// ASL/Formats/DashManifest.h
// MPEG-DASH MPD 清单
#ifndef ASL_FORMATS_DASHMANIFEST_H
#define ASL_FORMATS_DASHMANIFEST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>DASH 表示（Representation）摘要。</summary>
    struct DashRepresentation
    {
        /// <summary>表示 ID。</summary>
        String Id;
        /// <summary>带宽（bit/s）。</summary>
        UInt64 Bandwidth = 0;
        /// <summary>编码（如 avc1.4d401f）。</summary>
        String Codecs;
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
    };

    /// <summary>MPD 摘要。</summary>
    struct DashManifest
    {
        /// <summary>type（static / dynamic）。</summary>
        String Type;
        /// <summary>mediaPresentationDuration。</summary>
        String Duration;
        /// <summary>minBufferTime。</summary>
        String MinBufferTime;
        /// <summary>时段（Period）数量。</summary>
        SizeType PeriodCount = 0;
        /// <summary>表示列表。</summary>
        Collections::List<DashRepresentation> Representations;
    };

    /// <summary>DASH MPD 解析器。</summary>
    class DashManifestParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DashManifestParser() = delete;
        /// <summary>解析 MPD。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="manifest">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, DashManifest& manifest, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Xml::Linq::XElement root;
            try
            {
                root = Xml::Linq::XElement::Parse(String(text));
            }
            catch (...)
            {
                if (error != nullptr) { *error = String("XML 解析失败"); }
                return false;
            }
            if (!EqualsLocal(root.Name(), StringView("MPD")))
            {
                if (error != nullptr) { *error = String("根元素必须是 MPD"); }
                return false;
            }
            DashManifest result;
            String attribute;
            if (TryGetAttribute(root, StringView("type"), attribute)) { result.Type = attribute; }
            if (TryGetAttribute(root, StringView("mediaPresentationDuration"), attribute))
            {
                result.Duration = attribute;
            }
            if (TryGetAttribute(root, StringView("minBufferTime"), attribute))
            {
                result.MinBufferTime = attribute;
            }
            Collect(root, result);
            manifest = std::move(result);
            return true;
        }
        /// <summary>最高带宽表示。</summary>
        /// <param name="manifest">清单。</param>
        /// <returns>最高带宽的表示指针；空清单返回 nullptr。</returns>
        [[nodiscard]] static const DashRepresentation* BestRepresentation(
            const DashManifest& manifest) noexcept
        {
            if (manifest.Representations.Count() == 0) { return nullptr; }
            const DashRepresentation* best = &manifest.Representations[0];
            for (SizeType index = 1; index < manifest.Representations.Count(); ++index)
            {
                if (manifest.Representations[index].Bandwidth > best->Bandwidth)
                {
                    best = &manifest.Representations[index];
                }
            }
            return best;
        }
    private:
        /// <summary>递归收集 Period 与 Representation。</summary>
        /// <param name="element">当前元素。</param>
        /// <param name="manifest">输出清单。</param>
        static void Collect(const Xml::Linq::XElement& element, DashManifest& manifest)
        {
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (EqualsLocal(children[index].Name(), StringView("Period")))
                {
                    ++manifest.PeriodCount;
                }
                else if (EqualsLocal(children[index].Name(), StringView("Representation")))
                {
                    DashRepresentation representation;
                    String attribute;
                    if (TryGetAttribute(children[index], StringView("id"), attribute))
                    {
                        representation.Id = attribute;
                    }
                    if (TryGetAttribute(children[index], StringView("bandwidth"), attribute))
                    {
                        representation.Bandwidth = ParseUInt(attribute);
                    }
                    if (TryGetAttribute(children[index], StringView("codecs"), attribute))
                    {
                        representation.Codecs = attribute;
                    }
                    if (TryGetAttribute(children[index], StringView("width"), attribute))
                    {
                        representation.Width = static_cast<UInt32>(ParseUInt(attribute));
                    }
                    if (TryGetAttribute(children[index], StringView("height"), attribute))
                    {
                        representation.Height = static_cast<UInt32>(ParseUInt(attribute));
                    }
                    manifest.Representations.PushBack(std::move(representation));
                }
                Collect(children[index], manifest);
            }
        }
        /// <summary>比较本地名（大小写不敏感）。</summary>
        /// <param name="name">元素名。</param>
        /// <param name="local">期望本地名。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            if (text.Length() != local.Length()) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                char left = text[index];
                char right = local.Data()[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
                if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right - 'A' + 'a'); }
                if (left != right) { return false; }
            }
            return true;
        }
        /// <summary>按本地名取属性。</summary>
        /// <param name="element">元素。</param>
        /// <param name="local">本地名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在返回 true。</returns>
        static bool TryGetAttribute(const Xml::Linq::XElement& element, StringView local,
                                    String& value)
        {
            const Collections::List<Xml::Linq::XAttribute>& attributes = element.Attributes();
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                if (EqualsLocal(attributes[index].Name(), local))
                {
                    value = attributes[index].Value();
                    return true;
                }
            }
            return false;
        }
        /// <summary>解析无符号整数（忽略非数字）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ParseUInt(const String& text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_DASHMANIFEST_H
