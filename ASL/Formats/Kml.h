// ============================================================================
//  ASL/Formats/Kml.h
//  KML 2.2 轻量读写：Document / Placemark / Point / LineString / Polygon
//
//    * 坐标串 "lon,lat[,alt]" 以空白分隔，至少含经纬度；
//    * Point 必须 1 个点，LineString 至少 2 个点，Polygon 首尾必须闭合；
//    * 支持 XML 声明、注释、CDATA、命名空间前缀与实体解码；
//    * 写出时坐标用 %.15g，保留可往返精度。
// ============================================================================
#ifndef ASL_FORMATS_KML_H
#define ASL_FORMATS_KML_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <cstdio>
#include <cstdlib>

namespace ASL::Formats
{
    /// <summary>KML 坐标点。</summary>
    struct KmlPoint final
    {
        /// <summary>经度。</summary>
        double Longitude = 0.0;
        /// <summary>纬度。</summary>
        double Latitude = 0.0;
        /// <summary>海拔（可选）。</summary>
        double Altitude = 0.0;
        /// <summary>是否给出海拔。</summary>
        bool HasAltitude = false;
    };

    /// <summary>KML 地标。</summary>
    struct KmlPlacemark final
    {
        /// <summary>名称。</summary>
        String Name;
        /// <summary>描述。</summary>
        String Description;
        /// <summary>几何类型：Point / LineString / Polygon。</summary>
        String GeometryType;
        /// <summary>几何坐标序列。</summary>
        Collections::List<KmlPoint> Coordinates;
    };

    /// <summary>KML 文档。</summary>
    struct KmlDocument final
    {
        /// <summary>文档名称。</summary>
        String Name;
        /// <summary>地标列表。</summary>
        Collections::List<KmlPlacemark> Placemarks;
    };

    /// <summary>KML 读写器。</summary>
    class Kml final
    {
    public:
        /// <summary>解析 KML 文本。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, KmlDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            KmlDocument result;
            Collections::List<String> stack;
            String buffer;
            bool sawRoot = false;
            bool inPlacemark = false;
            bool inGeometry = false;
            SizeType pos = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                if (text[pos] != '<')
                {
                    SizeType end = pos;
                    while (end < text.Length() && text[end] != '<') { ++end; }
                    buffer.Append(Decode(StringView(text.Data() + pos, end - pos)));
                    pos = end;
                    continue;
                }
                if (Starts(text, pos, "<!--"))
                {
                    const SizeType close = Find(text, pos + 4, "-->");
                    if (close == InvalidIndex) { return Fail(error, "unterminated comment"); }
                    pos = close + 3;
                    continue;
                }
                if (Starts(text, pos, "<![CDATA["))
                {
                    const SizeType close = Find(text, pos + 9, "]]>");
                    if (close == InvalidIndex) { return Fail(error, "unterminated CDATA"); }
                    buffer.Append(StringView(text.Data() + pos + 9, close - pos - 9));
                    pos = close + 3;
                    continue;
                }
                const SizeType close = FindTagEnd(text, pos + 1);
                if (close == InvalidIndex) { return Fail(error, "unterminated tag"); }
                SizeType cursor = pos + 1;
                const bool closing = cursor < close && text[cursor] == '/';
                if (closing) { ++cursor; }
                if (cursor >= close || text[cursor] == '!' || text[cursor] == '?')
                {
                    pos = close + 1;
                    continue;
                }
                SizeType nameEnd = cursor;
                while (nameEnd < close && text[nameEnd] != ' ' && text[nameEnd] != '\t' &&
                       text[nameEnd] != '\r' && text[nameEnd] != '\n' && text[nameEnd] != '/')
                {
                    ++nameEnd;
                }
                String name = LowerLocal(StringView(text.Data() + cursor, nameEnd - cursor));
                if (name.IsEmpty()) { return Fail(error, "empty tag"); }
                const bool selfClosing = text[close - 1] == '/';
                if (closing)
                {
                    if (stack.IsEmpty() || stack[stack.Count() - 1] != name)
                    {
                        return Fail(error, "mismatched closing tag");
                    }
                    const SizeType parent = stack.Count() >= 2 ? stack.Count() - 2 : 0;
                    if (stack.Count() >= 2 && stack[parent] == String("name"))
                    {
                        // 不会发生：name 不包含子元素
                    }
                    if (stack.Count() >= 2 && inPlacemark && name == String("name") &&
                        stack[parent] != String("placemark"))
                    {
                        // nested name, ignored
                    }
                    else if (name == String("name") && stack.Count() >= 2)
                    {
                        if (stack[parent] == String("placemark"))
                        {
                            result.Placemarks[result.Placemarks.Count() - 1].Name = buffer;
                        }
                        else if (inPlacemark)
                        {
                            buffer = String();
                        }
                        else
                        {
                            result.Name = buffer;
                        }
                    }
                    else if (name == String("description") && inPlacemark &&
                             stack[parent] == String("placemark"))
                    {
                        result.Placemarks[result.Placemarks.Count() - 1].Description = buffer;
                    }
                    else if (name == String("coordinates") && inPlacemark)
                    {
                        KmlPlacemark& mark = result.Placemarks[result.Placemarks.Count() - 1];
                        if (mark.GeometryType.IsEmpty() || !inGeometry)
                        {
                            return Fail(error, "coordinates outside geometry");
                        }
                        if (!ParseCoordinates(buffer, mark.Coordinates))
                        {
                            return Fail(error, "invalid coordinates");
                        }
                    }
                    else if (name == String("point") || name == String("linestring") ||
                             name == String("polygon"))
                    {
                        inGeometry = false;
                    }
                    else if (name == String("placemark"))
                    {
                        inPlacemark = false;
                        if (result.Placemarks.IsEmpty())
                        {
                            return Fail(error, "placemark state corrupted");
                        }
                        KmlPlacemark& mark = result.Placemarks[result.Placemarks.Count() - 1];
                        if (!Validate(mark))
                        {
                            return Fail(error, "invalid geometry for placemark");
                        }
                    }
                    stack.PopBack();
                    buffer = String();
                }
                else
                {
                    if (stack.IsEmpty())
                    {
                        if (name != String("kml")) { return Fail(error, "root element must be kml"); }
                        sawRoot = true;
                    }
                    if (name == String("placemark"))
                    {
                        if (inPlacemark) { return Fail(error, "nested placemark"); }
                        result.Placemarks.PushBack(KmlPlacemark());
                        inPlacemark = true;
                    }
                    else if (inPlacemark &&
                             (name == String("point") || name == String("linestring") ||
                              name == String("polygon")))
                    {
                        if (inGeometry) { return Fail(error, "nested geometry"); }
                        KmlPlacemark& mark = result.Placemarks[result.Placemarks.Count() - 1];
                        if (!mark.GeometryType.IsEmpty())
                        {
                            return Fail(error, "multiple geometries in placemark");
                        }
                        mark.GeometryType = name == String("point") ? String("Point")
                                           : (name == String("linestring")
                                                  ? String("LineString") : String("Polygon"));
                        inGeometry = true;
                    }
                    if (!selfClosing) { stack.PushBack(name); }
                    buffer = String();
                }
                pos = close + 1;
            }
            if (!stack.IsEmpty()) { return Fail(error, "unclosed element"); }
            if (!sawRoot) { return Fail(error, "missing kml root"); }
            output = result;
            return true;
        }

        /// <summary>写出 KML 文本。</summary>
        /// <param name="document">KML 文档。</param>
        /// <returns>KML 文本；几何非法时返回空串。</returns>
        [[nodiscard]] static String Write(const KmlDocument& document)
        {
            String out("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                       "<kml xmlns=\"http://www.opengis.net/kml/2.2\"><Document>\n");
            if (!document.Name.IsEmpty())
            {
                out.Append(String("<name>")); out.Append(Escape(document.Name));
                out.Append(String("</name>\n"));
            }
            for (const KmlPlacemark& mark : document.Placemarks)
            {
                if (!Validate(mark)) { return String(); }
                out.Append(String("<Placemark>\n"));
                if (!mark.Name.IsEmpty())
                {
                    out.Append(String("<name>")); out.Append(Escape(mark.Name));
                    out.Append(String("</name>\n"));
                }
                if (!mark.Description.IsEmpty())
                {
                    out.Append(String("<description>")); out.Append(Escape(mark.Description));
                    out.Append(String("</description>\n"));
                }
                out.Append(String("<")); out.Append(mark.GeometryType);
                out.Append(String("><coordinates>"));
                for (SizeType index = 0; index < mark.Coordinates.Count(); ++index)
                {
                    if (index != 0) { out.Append(String(" ")); }
                    const KmlPoint& point = mark.Coordinates[index];
                    AppendNumber(out, point.Longitude);
                    out.Append(String(","));
                    AppendNumber(out, point.Latitude);
                    if (point.HasAltitude)
                    {
                        out.Append(String(","));
                        AppendNumber(out, point.Altitude);
                    }
                }
                out.Append(String("</coordinates></")); out.Append(mark.GeometryType);
                out.Append(String(">\n</Placemark>\n"));
            }
            out.Append(String("</Document></kml>\n"));
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool Validate(const KmlPlacemark& mark)
        {
            if (mark.GeometryType == String("Point")) { return mark.Coordinates.Count() == 1; }
            if (mark.GeometryType == String("LineString"))
            {
                return mark.Coordinates.Count() >= 2;
            }
            if (mark.GeometryType == String("Polygon"))
            {
                if (mark.Coordinates.Count() < 4) { return false; }
                const KmlPoint& first = mark.Coordinates[0];
                const KmlPoint& last = mark.Coordinates[mark.Coordinates.Count() - 1];
                return first.Longitude == last.Longitude && first.Latitude == last.Latitude;
            }
            return false;
        }

        [[nodiscard]] static bool Starts(StringView text, SizeType pos, const char* token)
        {
            SizeType i = 0;
            while (token[i] != '\0')
            {
                if (pos + i >= text.Length() || text[pos + i] != token[i]) { return false; }
                ++i;
            }
            return true;
        }

        [[nodiscard]] static SizeType Find(StringView text, SizeType start,
                                           const char* token)
        {
            SizeType length = 0;
            while (token[length] != '\0') { ++length; }
            for (SizeType pos = start; pos + length <= text.Length(); ++pos)
            {
                if (Starts(text, pos, token)) { return pos; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static SizeType FindTagEnd(StringView text, SizeType start)
        {
            char quote = 0;
            for (SizeType pos = start; pos < text.Length(); ++pos)
            {
                const char ch = text[pos];
                if (quote != 0)
                {
                    if (ch == quote) { quote = 0; }
                }
                else if (ch == '"' || ch == '\'') { quote = ch; }
                else if (ch == '>') { return pos; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static String LowerLocal(StringView raw)
        {
            const SizeType colon = raw.IndexOf(':');
            const StringView local = colon == InvalidIndex
                                         ? raw
                                         : StringView(raw.Data() + colon + 1,
                                                      raw.Length() - colon - 1);
            String out;
            for (SizeType index = 0; index < local.Length(); ++index)
            {
                char ch = local[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
                    ch == '_' || ch == '-')
                {
                    out.PushBack(ch);
                }
            }
            return out;
        }

        [[nodiscard]] static String Decode(StringView text)
        {
            String out;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] != '&') { out.PushBack(text[index]); continue; }
                const SizeType semi = text.IndexOf(';', index + 1);
                if (semi == InvalidIndex || semi - index > 10)
                {
                    out.PushBack('&');
                    continue;
                }
                const StringView name(text.Data() + index + 1, semi - index - 1);
                char ch = 0;
                if (name == StringView("amp")) { ch = '&'; }
                else if (name == StringView("lt")) { ch = '<'; }
                else if (name == StringView("gt")) { ch = '>'; }
                else if (name == StringView("quot")) { ch = '"'; }
                else if (name == StringView("apos")) { ch = '\''; }
                if (ch != 0) { out.PushBack(ch); index = semi; }
                else { out.PushBack('&'); }
            }
            return out;
        }

        [[nodiscard]] static String Escape(StringView text)
        {
            String out;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                switch (text[index])
                {
                case '&': out.Append(String("&amp;")); break;
                case '<': out.Append(String("&lt;")); break;
                case '>': out.Append(String("&gt;")); break;
                case '"': out.Append(String("&quot;")); break;
                case '\'': out.Append(String("&apos;")); break;
                default: out.PushBack(text[index]); break;
                }
            }
            return out;
        }

        [[nodiscard]] static bool ParseCoordinates(StringView text,
                                                   Collections::List<KmlPoint>& output)
        {
            Collections::List<KmlPoint> points;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                while (index < text.Length() &&
                       (text[index] == ' ' || text[index] == '\t' ||
                        text[index] == '\r' || text[index] == '\n'))
                {
                    ++index;
                }
                if (index >= text.Length()) { break; }
                SizeType end = index;
                while (end < text.Length() && text[end] != ' ' && text[end] != '\t' &&
                       text[end] != '\r' && text[end] != '\n')
                {
                    ++end;
                }
                const StringView token(text.Data() + index, end - index);
                SizeType comma1 = token.IndexOf(',');
                if (comma1 == InvalidIndex) { return false; }
                SizeType comma2 = token.IndexOf(',', comma1 + 1);
                double lon = 0.0, lat = 0.0, alt = 0.0;
                if (!ParseDouble(StringView(token.Data(), comma1), lon)) { return false; }
                if (comma2 == InvalidIndex)
                {
                    if (!ParseDouble(StringView(token.Data() + comma1 + 1,
                                                token.Length() - comma1 - 1), lat))
                    {
                        return false;
                    }
                }
                else
                {
                    if (!ParseDouble(StringView(token.Data() + comma1 + 1,
                                                comma2 - comma1 - 1), lat) ||
                        !ParseDouble(StringView(token.Data() + comma2 + 1,
                                                token.Length() - comma2 - 1), alt))
                    {
                        return false;
                    }
                }
                KmlPoint point;
                point.Longitude = lon;
                point.Latitude = lat;
                point.Altitude = alt;
                point.HasAltitude = comma2 != InvalidIndex;
                points.PushBack(point);
                index = end;
            }
            if (points.IsEmpty()) { return false; }
            output = points;
            return true;
        }

        [[nodiscard]] static bool ParseDouble(StringView text, double& output)
        {
            if (text.IsEmpty() || text.Length() > 63) { return false; }
            char buffer[64];
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (!((ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == '+' ||
                      ch == 'e' || ch == 'E'))
                {
                    return false;
                }
                buffer[i] = ch;
            }
            buffer[text.Length()] = '\0';
            char* end = nullptr;
            const double value = std::strtod(buffer, &end);
            if (end != buffer + text.Length()) { return false; }
            output = value;
            return true;
        }

        static void AppendNumber(String& out, double value)
        {
            char buffer[48];
            std::snprintf(buffer, sizeof(buffer), "%.15g", value);
            out.Append(String(buffer));
        }
    };
}  // namespace ASL::Formats
#endif
