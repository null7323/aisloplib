// ============================================================================
//  ASL/Formats/Gpx.h
//  GPX 1.1 轨迹文件读写（wpt / rte / trk 三类点位与轨迹）。
//
//    * 点位保留纬度/经度/海拔与 ele/time/name/cmt/desc 文本字段；
//    * 轨迹支持多段 trkseg，每段独立点位序列；
//    * 命名空间按本地名匹配（忽略前缀），兼容带/不带 xmlns 的文件；
//    * 纬度经度必须是合法十进制数，缺失或非法返回 false 且不修改输出；
//    * 写出固定为 GPX 1.1 命名空间，数值使用 %.15g 保证可往返。
// ============================================================================
#ifndef ASL_FORMATS_GPX_H
#define ASL_FORMATS_GPX_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace ASL::Formats
{
    /// <summary>一个 GPX 点位（wpt/rtept/trkpt 共用）。</summary>
    struct GpxPoint
    {
        /// <summary>纬度。</summary>
        double Latitude = 0.0;
        /// <summary>经度。</summary>
        double Longitude = 0.0;
        /// <summary>海拔（米）。</summary>
        double Elevation = 0.0;
        /// <summary>是否带 ele。</summary>
        bool HasElevation = false;
        /// <summary>时间（原样保留）。</summary>
        String Time;
        /// <summary>名称。</summary>
        String Name;
        /// <summary>备注。</summary>
        String Comment;
        /// <summary>描述。</summary>
        String Description;
    };

    /// <summary>轨迹段。</summary>
    struct GpxTrackSegment
    {
        /// <summary>段内点位。</summary>
        Collections::List<GpxPoint> Points;
    };

    /// <summary>轨迹（可含多段）。</summary>
    struct GpxTrack
    {
        /// <summary>名称。</summary>
        String Name;
        /// <summary>类型（如 running/cycling）。</summary>
        String Type;
        /// <summary>轨迹段。</summary>
        Collections::List<GpxTrackSegment> Segments;

        /// <summary>点位总数。</summary>
        /// <returns>所有段的点数之和。</returns>
        [[nodiscard]] Int32 PointCount() const
        {
            Int32 total = 0;
            const SizeType SegmentsCount = Segments.Count();
            for (SizeType index = 0; index < SegmentsCount; ++index)
            {
                total += static_cast<Int32>(Segments[index].Points.Count());
            }
            return total;
        }
    };

    /// <summary>路线。</summary>
    struct GpxRoute
    {
        /// <summary>名称。</summary>
        String Name;
        /// <summary>路线点位。</summary>
        Collections::List<GpxPoint> Points;
    };

    /// <summary>一份 GPX 文档。</summary>
    struct GpxDocument
    {
        /// <summary>版本（默认 1.1）。</summary>
        String Version = String("1.1");
        /// <summary>生成器。</summary>
        String Creator = String("ASL");
        /// <summary>文档名称（metadata/name）。</summary>
        String Name;
        /// <summary>独立航点。</summary>
        Collections::List<GpxPoint> Waypoints;
        /// <summary>路线。</summary>
        Collections::List<GpxRoute> Routes;
        /// <summary>轨迹。</summary>
        Collections::List<GpxTrack> Tracks;

        /// <summary>全部点位数量（航点 + 路线点 + 轨迹点）。</summary>
        /// <returns>点数。</returns>
        [[nodiscard]] Int32 PointCount() const
        {
            Int32 total = static_cast<Int32>(Waypoints.Count());
            const SizeType RoutesCount = Routes.Count();
            for (SizeType index = 0; index < RoutesCount; ++index)
            {
                total += static_cast<Int32>(Routes[index].Points.Count());
            }
            const SizeType TracksCount = Tracks.Count();
            for (SizeType index = 0; index < TracksCount; ++index)
            {
                total += Tracks[index].PointCount();
            }
            return total;
        }
    };

    /// <summary>GPX 编解码器。</summary>
    class Gpx final
    {
    public:
        /// <summary>解析 GPX 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, GpxDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Xml::Linq::XElement root;
            try
            {
                root = Xml::Linq::XElement::Parse(String(text));
            }
            catch (...)
            {
                SetError(error, "XML 解析失败");
                return false;
            }
            if (!EqualsLocal(root.Name(), StringView("gpx")))
            {
                SetError(error, "根元素必须是 gpx");
                return false;
            }
            GpxDocument parsed;
            String attributeValue;
            if (TryGetAttribute(root, StringView("version"), attributeValue))
            {
                parsed.Version = attributeValue;
            }
            if (TryGetAttribute(root, StringView("creator"), attributeValue))
            {
                parsed.Creator = attributeValue;
            }
            const Collections::List<Xml::Linq::XElement>& children = root.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const Xml::Linq::XElement& child = children[index];
                if (EqualsLocal(child.Name(), StringView("wpt")))
                {
                    GpxPoint point;
                    if (!ParsePoint(child, point, error)) { return false; }
                    parsed.Waypoints.PushBack(std::move(point));
                }
                else if (EqualsLocal(child.Name(), StringView("rte")))
                {
                    GpxRoute route;
                    if (!ParseRoute(child, route, error)) { return false; }
                    parsed.Routes.PushBack(std::move(route));
                }
                else if (EqualsLocal(child.Name(), StringView("trk")))
                {
                    GpxTrack track;
                    if (!ParseTrack(child, track, error)) { return false; }
                    parsed.Tracks.PushBack(std::move(track));
                }
                else if (EqualsLocal(child.Name(), StringView("metadata")))
                {
                    if (const Xml::Linq::XElement* name = FindChild(child, StringView("name")))
                    {
                        parsed.Name = name->Value();
                    }
                }
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>生成 GPX 文本（含 XML 声明与缩进）。</summary>
        /// <param name="document">文档。</param>
        /// <returns>GPX 文本。</returns>
        static String Write(const GpxDocument& document)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            XElement root(XName::Get(String("gpx")));
            root.SetAttributeValue(String("version"),
                                   document.Version.IsEmpty() ? String("1.1")
                                                              : document.Version);
            root.SetAttributeValue(String("creator"),
                                   document.Creator.IsEmpty() ? String("ASL")
                                                              : document.Creator);
            root.SetAttributeValue(String("xmlns"),
                                   String("http://www.topografix.com/GPX/1/1"));
            if (!document.Name.IsEmpty())
            {
                XElement metadata(XName::Get(String("metadata")));
                metadata.Add(XElement(XName::Get(String("name")), document.Name));
                root.Add(metadata);
            }
            for (SizeType index = 0; index < document.Waypoints.Count(); ++index)
            {
                root.Add(PointToElement(String("wpt"), document.Waypoints[index]));
            }
            for (SizeType index = 0; index < document.Routes.Count(); ++index)
            {
                const GpxRoute& route = document.Routes[index];
                XElement node(XName::Get(String("rte")));
                if (!route.Name.IsEmpty())
                {
                    node.Add(XElement(XName::Get(String("name")), route.Name));
                }
                for (SizeType pointIndex = 0; pointIndex < route.Points.Count(); ++pointIndex)
                {
                    node.Add(PointToElement(String("rtept"), route.Points[pointIndex]));
                }
                root.Add(node);
            }
            for (SizeType index = 0; index < document.Tracks.Count(); ++index)
            {
                const GpxTrack& track = document.Tracks[index];
                XElement node(XName::Get(String("trk")));
                if (!track.Name.IsEmpty())
                {
                    node.Add(XElement(XName::Get(String("name")), track.Name));
                }
                if (!track.Type.IsEmpty())
                {
                    node.Add(XElement(XName::Get(String("type")), track.Type));
                }
                for (SizeType segmentIndex = 0; segmentIndex < track.Segments.Count();
                     ++segmentIndex)
                {
                    XElement segment(XName::Get(String("trkseg")));
                    const GpxTrackSegment& data = track.Segments[segmentIndex];
                    for (SizeType pointIndex = 0; pointIndex < data.Points.Count(); ++pointIndex)
                    {
                        segment.Add(PointToElement(String("trkpt"), data.Points[pointIndex]));
                    }
                    node.Add(segment);
                }
                root.Add(node);
            }
            String text("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
            text.Append(root.ToIndentedString());
            text.PushBack('\n');
            return text;
        }

        /// <summary>解析十进制坐标（要求整串都是数字且有限）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseCoordinate(StringView text, double& value) noexcept
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            const String buffer(trimmed);
            char* end = nullptr;
            const double parsed = std::strtod(buffer.CStr(), &end);
            if (end == buffer.CStr()) { return false; }
            if (end != nullptr && *end != '\0') { return false; }
            if (!std::isfinite(parsed)) { return false; }
            value = parsed;
            return true;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>比较本地名（忽略前缀与命名空间）。</summary>
        /// <param name="name">元素名。</param>
        /// <param name="local">期望本地名。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            const SizeType colon = text.LastIndexOf(':');
            const StringView candidate(colon == InvalidIndex
                                           ? StringView(text)
                                           : StringView(text.Data() + colon + 1,
                                                        text.Length() - colon - 1));
            return candidate == local;
        }

        /// <summary>按本地名查找第一个子元素。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="local">本地名。</param>
        /// <returns>子元素指针；不存在返回 nullptr。</returns>
        static const Xml::Linq::XElement* FindChild(const Xml::Linq::XElement& parent,
                                                    StringView local)
        {
            const Collections::List<Xml::Linq::XElement>& children = parent.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (EqualsLocal(children[index].Name(), local)) { return &children[index]; }
            }
            return nullptr;
        }

        /// <summary>取子元素文本（不存在返回空串）。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="local">本地名。</param>
        /// <returns>文本。</returns>
        static String ChildText(const Xml::Linq::XElement& parent, StringView local)
        {
            const Xml::Linq::XElement* child = FindChild(parent, local);
            return child == nullptr ? String() : child->Value();
        }

        /// <summary>按本地名取属性值。</summary>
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

        /// <summary>解析一个点位元素。</summary>
        /// <param name="element">元素。</param>
        /// <param name="point">输出点位。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParsePoint(const Xml::Linq::XElement& element, GpxPoint& point,
                               String* error)
        {
            String latitudeText;
            String longitudeText;
            if (!TryGetAttribute(element, StringView("lat"), latitudeText) ||
                !TryGetAttribute(element, StringView("lon"), longitudeText))
            {
                SetError(error, "点位缺少 lat/lon");
                return false;
            }
            GpxPoint parsed;
            if (!TryParseCoordinate(StringView(latitudeText), parsed.Latitude) ||
                !TryParseCoordinate(StringView(longitudeText), parsed.Longitude))
            {
                SetError(error, "点位坐标非法");
                return false;
            }
            const String elevation = ChildText(element, StringView("ele"));
            if (!elevation.IsEmpty())
            {
                if (!TryParseCoordinate(StringView(elevation), parsed.Elevation))
                {
                    SetError(error, "海拔非法");
                    return false;
                }
                parsed.HasElevation = true;
            }
            parsed.Time = ChildText(element, StringView("time"));
            parsed.Name = ChildText(element, StringView("name"));
            parsed.Comment = ChildText(element, StringView("cmt"));
            parsed.Description = ChildText(element, StringView("desc"));
            point = std::move(parsed);
            return true;
        }

        /// <summary>解析路线元素。</summary>
        /// <param name="element">元素。</param>
        /// <param name="route">输出路线。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseRoute(const Xml::Linq::XElement& element, GpxRoute& route,
                               String* error)
        {
            GpxRoute parsed;
            parsed.Name = ChildText(element, StringView("name"));
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("rtept"))) { continue; }
                GpxPoint point;
                if (!ParsePoint(children[index], point, error)) { return false; }
                parsed.Points.PushBack(std::move(point));
            }
            route = std::move(parsed);
            return true;
        }

        /// <summary>解析轨迹元素。</summary>
        /// <param name="element">元素。</param>
        /// <param name="track">输出轨迹。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseTrack(const Xml::Linq::XElement& element, GpxTrack& track,
                               String* error)
        {
            GpxTrack parsed;
            parsed.Name = ChildText(element, StringView("name"));
            parsed.Type = ChildText(element, StringView("type"));
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("trkseg"))) { continue; }
                GpxTrackSegment segment;
                const Collections::List<Xml::Linq::XElement>& points =
                    children[index].Elements();
                for (SizeType pointIndex = 0; pointIndex < points.Count(); ++pointIndex)
                {
                    if (!EqualsLocal(points[pointIndex].Name(), StringView("trkpt")))
                    {
                        continue;
                    }
                    GpxPoint point;
                    if (!ParsePoint(points[pointIndex], point, error)) { return false; }
                    segment.Points.PushBack(std::move(point));
                }
                parsed.Segments.PushBack(std::move(segment));
            }
            track = std::move(parsed);
            return true;
        }

        /// <summary>点位转元素。</summary>
        /// <param name="tag">元素名。</param>
        /// <param name="point">点位。</param>
        /// <returns>元素。</returns>
        static Xml::Linq::XElement PointToElement(const String& tag, const GpxPoint& point)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            XElement element(XName::Get(tag));
            element.SetAttributeValue(String("lat"), FormatNumber(point.Latitude));
            element.SetAttributeValue(String("lon"), FormatNumber(point.Longitude));
            if (point.HasElevation)
            {
                element.Add(XElement(XName::Get(String("ele")),
                                     FormatNumber(point.Elevation)));
            }
            if (!point.Time.IsEmpty())
            {
                element.Add(XElement(XName::Get(String("time")), point.Time));
            }
            if (!point.Name.IsEmpty())
            {
                element.Add(XElement(XName::Get(String("name")), point.Name));
            }
            if (!point.Comment.IsEmpty())
            {
                element.Add(XElement(XName::Get(String("cmt")), point.Comment));
            }
            if (!point.Description.IsEmpty())
            {
                element.Add(XElement(XName::Get(String("desc")), point.Description));
            }
            return element;
        }

        /// <summary>以 %.15g 输出浮点数。</summary>
        /// <param name="value">数值。</param>
        /// <returns>文本。</returns>
        static String FormatNumber(double value)
        {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "%.15g", value);
            return String(buffer);
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_GPX_H
