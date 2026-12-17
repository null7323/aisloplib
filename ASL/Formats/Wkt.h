// ============================================================================
//  ASL/Formats/Wkt.h
//  WKT（Well-Known Text）几何文本读写，几何模型复用 GeoJSON 的 GeoGeometry。
//
//    * 支持 POINT/LINESTRING/POLYGON/MULTIPOINT/MULTILINESTRING/MULTIPOLYGON/
//      GEOMETRYCOLLECTION，可带 Z/M/ZM 维度标记与 SRID=前缀；
//    * 支持 EMPTY 空几何；MULTIPOINT 同时接受 (x y) 与 ((x y)) 两种写法；
//    * 写出为规范大写形式，数字用 %.15g；
//    * 结构非法（缺括号、坐标缺失、未知类型、尾部多余）返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_WKT_H
#define ASL_FORMATS_WKT_H

#include "../Core/Types.h"
#include "../String.h"
#include "../Serialization/Json.h"
#include "GeoJson.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace ASL::Formats
{
    /// <summary>WKT 编解码器。</summary>
    class Wkt final
    {
    public:
        /// <summary>解析 WKT 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="geometry">输出几何；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, GeoGeometry& geometry, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            StringView body = text.Trim();
            // SRID=xxxx;
            if (body.StartsWith(StringView("SRID=")) || body.StartsWith(StringView("srid=")))
            {
                const SizeType semicolon = body.IndexOf(';');
                if (semicolon == InvalidIndex)
                {
                    SetError(error, "SRID 缺少分号");
                    return false;
                }
                body = body.SubString(semicolon + 1).Trim();
            }
            Parser parser;
            parser.text = body;
            parser.error = error;
            GeoGeometry parsed;
            if (!ParseGeometry(parser, parsed)) { return false; }
            SkipSpace(parser);
            if (parser.position != parser.text.Length())
            {
                SetError(error, "尾部存在多余内容");
                return false;
            }
            geometry = std::move(parsed);
            return true;
        }

        /// <summary>生成 WKT 文本。</summary>
        /// <param name="geometry">几何。</param>
        /// <returns>WKT 文本；不支持的类型返回空串。</returns>
        static String Write(const GeoGeometry& geometry)
        {
            if (!geometry.IsValid()) { return String(); }
            const String& type = geometry.Type;
            if (type == String("GeometryCollection"))
            {
                String text("GEOMETRYCOLLECTION (");
                for (SizeType index = 0; index < geometry.Geometries.Count(); ++index)
                {
                    if (index > 0) { text.Append(", "); }
                    const String child = Write(geometry.Geometries[index]);
                    if (child.IsEmpty()) { return String(); }
                    text.Append(child);
                }
                text.PushBack(')');
                return text;
            }
            Int32 depth = 0;
            if (type == String("Point")) { depth = 0; }
            else if (type == String("LineString") || type == String("MultiPoint")) { depth = 1; }
            else if (type == String("Polygon") || type == String("MultiLineString")) { depth = 2; }
            else if (type == String("MultiPolygon")) { depth = 3; }
            else { return String(); }
            const String upper = ToUpper(type);
            if (!geometry.Coordinates.IsArray()) { return String(); }
            if (geometry.Coordinates.Count() == 0)
            {
                return upper + String(" EMPTY");
            }
            String text = upper;
            text.PushBack(' ');
            if (type == String("Point"))
            {
                text.PushBack('(');
                AppendCoordinate(text, geometry.Coordinates);
                text.PushBack(')');
                return text;
            }
            if (type == String("MultiPoint"))
            {
                // 规范形式：((x y), (x y))
                text.PushBack('(');
                for (SizeType index = 0; index < geometry.Coordinates.Count(); ++index)
                {
                    if (index > 0) { text.Append(", "); }
                    text.PushBack('(');
                    AppendCoordinate(text, geometry.Coordinates[index]);
                    text.PushBack(')');
                }
                text.PushBack(')');
                return text;
            }
            AppendCoordinates(text, geometry.Coordinates, depth);
            return text;
        }

    private:
        /// <summary>解析游标。</summary>
        struct Parser
        {
            /// <summary>输入文本。</summary>
            StringView text;
            /// <summary>当前位置。</summary>
            SizeType position = 0;
            /// <summary>错误输出。</summary>
            String* error = nullptr;
        };

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>把大写 WKT 关键字映射为 GeoJSON 类型名。</summary>
        /// <param name="upper">大写关键字。</param>
        /// <returns>类型名；不支持返回空串。</returns>
        static String CanonicalType(const String& upper)
        {
            if (upper == String("POINT")) { return String("Point"); }
            if (upper == String("MULTIPOINT")) { return String("MultiPoint"); }
            if (upper == String("LINESTRING")) { return String("LineString"); }
            if (upper == String("MULTILINESTRING")) { return String("MultiLineString"); }
            if (upper == String("POLYGON")) { return String("Polygon"); }
            if (upper == String("MULTIPOLYGON")) { return String("MultiPolygon"); }
            if (upper == String("GEOMETRYCOLLECTION"))
            {
                return String("GeometryCollection");
            }
            return String();
        }

        /// <summary>类型名转大写。</summary>
        /// <param name="value">类型名。</param>
        /// <returns>大写文本。</returns>
        static String ToUpper(const String& value)
        {
            return value.ToUpper();
        }

        /// <summary>跳过空白。</summary>
        /// <param name="parser">游标。</param>
        static void SkipSpace(Parser& parser)
        {
            while (parser.position < parser.text.Length())
            {
                const char c = parser.text.Data()[parser.position];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { ++parser.position; }
                else { break; }
            }
        }

        /// <summary>是否位于指定字符。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="c">字符。</param>
        /// <returns>匹配返回 true。</returns>
        static bool Peek(Parser& parser, char c)
        {
            SkipSpace(parser);
            return parser.position < parser.text.Length() &&
                   parser.text.Data()[parser.position] == c;
        }

        /// <summary>消费指定字符。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="c">字符。</param>
        /// <param name="message">失败说明。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool Expect(Parser& parser, char c, const char* message, String* error)
        {
            SkipSpace(parser);
            if (parser.position >= parser.text.Length() ||
                parser.text.Data()[parser.position] != c)
            {
                SetError(error, message);
                return false;
            }
            ++parser.position;
            return true;
        }

        /// <summary>读取标识符（字母）。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="word">输出文本（大写）。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadWord(Parser& parser, String& word)
        {
            SkipSpace(parser);
            const SizeType start = parser.position;
            while (parser.position < parser.text.Length())
            {
                const char c = parser.text.Data()[parser.position];
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) { ++parser.position; }
                else { break; }
            }
            if (parser.position == start) { return false; }
            word = String(parser.text.Data() + start, parser.position - start).ToUpper();
            return true;
        }

        /// <summary>读取一个数。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="value">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadNumber(Parser& parser, double& value, String* error)
        {
            SkipSpace(parser);
            const SizeType start = parser.position;
            if (parser.position < parser.text.Length() &&
                (parser.text.Data()[parser.position] == '-' ||
                 parser.text.Data()[parser.position] == '+'))
            {
                ++parser.position;
            }
            bool sawDigit = false;
            while (parser.position < parser.text.Length())
            {
                const char c = parser.text.Data()[parser.position];
                if (c >= '0' && c <= '9') { sawDigit = true; ++parser.position; continue; }
                if (c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-')
                {
                    ++parser.position;
                    continue;
                }
                break;
            }
            if (!sawDigit)
            {
                SetError(error, "坐标不是数字");
                return false;
            }
            const String buffer(parser.text.Data() + start, parser.position - start);
            char* end = nullptr;
            const double parsed = std::strtod(buffer.CStr(), &end);
            if (end == nullptr || *end != '\0' || !std::isfinite(parsed))
            {
                SetError(error, "坐标不是数字");
                return false;
            }
            value = parsed;
            return true;
        }

        /// <summary>读取一个坐标（x y [z...]），返回 Json 数组。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="coordinate">输出坐标数组。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadCoordinate(Parser& parser, Serialization::JsonValue& coordinate,
                                   String* error)
        {
            Serialization::JsonValue values = Serialization::JsonValue::MakeArray();
            double value = 0.0;
            if (!ReadNumber(parser, value, error)) { return false; }
            values.Add(Serialization::JsonValue(value));
            SkipSpace(parser);
            if (parser.position >= parser.text.Length() ||
                parser.text.Data()[parser.position] == ')' ||
                parser.text.Data()[parser.position] == ',')
            {
                SetError(error, "坐标维数不足");
                return false;
            }
            if (!ReadNumber(parser, value, error)) { return false; }
            values.Add(Serialization::JsonValue(value));
            // 可选第三（及更多）维
            while (true)
            {
                SkipSpace(parser);
                if (parser.position >= parser.text.Length()) { break; }
                const char c = parser.text.Data()[parser.position];
                if (c == ')' || c == ',') { break; }
                if (!ReadNumber(parser, value, error)) { return false; }
                values.Add(Serialization::JsonValue(value));
            }
            coordinate = std::move(values);
            return true;
        }

        /// <summary>读取坐标序列（不含外层括号）。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadCoordinates(Parser& parser, Serialization::JsonValue& output,
                                    String* error)
        {
            Serialization::JsonValue list = Serialization::JsonValue::MakeArray();
            while (true)
            {
                Serialization::JsonValue coordinate;
                if (!ReadCoordinate(parser, coordinate, error)) { return false; }
                list.Add(std::move(coordinate));
                if (Peek(parser, ',')) { ++parser.position; continue; }
                break;
            }
            output = std::move(list);
            return true;
        }

        /// <summary>读取 ( ... ) 包裹的坐标列表。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadRing(Parser& parser, Serialization::JsonValue& output, String* error)
        {
            if (!Expect(parser, '(', "缺少 '('", error)) { return false; }
            if (!ReadCoordinates(parser, output, error)) { return false; }
            return Expect(parser, ')', "缺少 ')'", error);
        }

        /// <summary>读取逗号分隔的括号组列表。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadRingList(Parser& parser, Serialization::JsonValue& output,
                                 String* error)
        {
            if (!Expect(parser, '(', "缺少 '('", error)) { return false; }
            Serialization::JsonValue list = Serialization::JsonValue::MakeArray();
            while (true)
            {
                Serialization::JsonValue ring;
                if (!ReadRing(parser, ring, error)) { return false; }
                list.Add(std::move(ring));
                if (Peek(parser, ',')) { ++parser.position; continue; }
                break;
            }
            output = std::move(list);
            return Expect(parser, ')', "缺少 ')'", error);
        }

        /// <summary>读取 MULTIPOINT（允许 (x y) 或 ((x y))）。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadMultiPoint(Parser& parser, Serialization::JsonValue& output,
                                   String* error)
        {
            if (!Expect(parser, '(', "缺少 '('", error)) { return false; }
            Serialization::JsonValue list = Serialization::JsonValue::MakeArray();
            while (true)
            {
                Serialization::JsonValue coordinate;
                if (Peek(parser, '('))
                {
                    if (!Expect(parser, '(', "缺少 '('", error)) { return false; }
                    if (!ReadCoordinate(parser, coordinate, error)) { return false; }
                    if (!Expect(parser, ')', "缺少 ')'", error)) { return false; }
                }
                else if (!ReadCoordinate(parser, coordinate, error))
                {
                    return false;
                }
                list.Add(std::move(coordinate));
                if (Peek(parser, ',')) { ++parser.position; continue; }
                break;
            }
            output = std::move(list);
            return Expect(parser, ')', "缺少 ')'", error);
        }

        /// <summary>读取一个几何（类型 + 可选维度 + 几何体）。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="geometry">输出几何。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseGeometry(Parser& parser, GeoGeometry& geometry)
        {
            String type;
            if (!ReadWord(parser, type))
            {
                SetError(parser.error, "缺少几何类型");
                return false;
            }
            type = CanonicalType(type);
            if (type.IsEmpty())
            {
                SetError(parser.error, "不支持的几何类型");
                return false;
            }
            GeoGeometry parsed;
            parsed.Type = type;
            // 可选的 Z / M / ZM 维度标记，或 EMPTY 空几何
            while (true)
            {
                const SizeType saved = parser.position;
                String word;
                if (!ReadWord(parser, word))
                {
                    parser.position = saved;
                    break;
                }
                if (word == String("Z") || word == String("M") || word == String("ZM"))
                {
                    continue;
                }
                if (word == String("EMPTY"))
                {
                    if (type != String("GeometryCollection"))
                    {
                        parsed.Coordinates = Serialization::JsonValue::MakeArray();
                    }
                    geometry = std::move(parsed);
                    return true;
                }
                parser.position = saved;
                break;
            }

            Serialization::JsonValue coordinates;
            if (type == String("GeometryCollection"))
            {
                if (!Expect(parser, '(', "缺少 '('", parser.error)) { return false; }
                while (true)
                {
                    GeoGeometry child;
                    if (!ParseGeometry(parser, child)) { return false; }
                    parsed.Geometries.PushBack(std::move(child));
                    if (Peek(parser, ',')) { ++parser.position; continue; }
                    break;
                }
                if (!Expect(parser, ')', "缺少 ')'", parser.error)) { return false; }
                geometry = std::move(parsed);
                return true;
            }
            if (type == String("Point"))
            {
                if (!Expect(parser, '(', "缺少 '('", parser.error)) { return false; }
                if (!ReadCoordinate(parser, coordinates, parser.error)) { return false; }
                if (!Expect(parser, ')', "缺少 ')'", parser.error)) { return false; }
            }
            else if (type == String("LineString"))
            {
                if (!ReadRing(parser, coordinates, parser.error)) { return false; }
            }
            else if (type == String("Polygon") || type == String("MultiLineString"))
            {
                if (!ReadRingList(parser, coordinates, parser.error)) { return false; }
            }
            else if (type == String("MultiPoint"))
            {
                if (!ReadMultiPoint(parser, coordinates, parser.error)) { return false; }
            }
            else
            {
                // MULTIPOLYGON (((c...)), ((c...)))
                if (!Expect(parser, '(', "缺少 '('", parser.error)) { return false; }
                Serialization::JsonValue polygons = Serialization::JsonValue::MakeArray();
                while (true)
                {
                    Serialization::JsonValue polygon;
                    if (!ReadRingList(parser, polygon, parser.error)) { return false; }
                    polygons.Add(std::move(polygon));
                    if (Peek(parser, ',')) { ++parser.position; continue; }
                    break;
                }
                if (!Expect(parser, ')', "缺少 ')'", parser.error)) { return false; }
                coordinates = std::move(polygons);
            }
            parsed.Coordinates = std::move(coordinates);
            geometry = std::move(parsed);
            return true;
        }

        /// <summary>追加一个坐标。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="coordinate">坐标数组。</param>
        static void AppendCoordinate(String& text, const Serialization::JsonValue& coordinate)
        {
            if (!coordinate.IsArray()) { return; }
            for (SizeType index = 0; index < coordinate.Count(); ++index)
            {
                if (index > 0) { text.PushBack(' '); }
                text.Append(FormatNumber(coordinate[index].AsNumber()));
            }
        }

        /// <summary>按嵌套深度追加坐标（0 = 单坐标）。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">坐标 JSON。</param>
        /// <param name="depth">剩余嵌套深度。</param>
        static void AppendCoordinates(String& text, const Serialization::JsonValue& value,
                                      Int32 depth)
        {
            if (depth <= 0)
            {
                AppendCoordinate(text, value);
                return;
            }
            text.PushBack('(');
            for (SizeType index = 0; index < value.Count(); ++index)
            {
                if (index > 0) { text.Append(", "); }
                AppendCoordinates(text, value[index], depth - 1);
            }
            text.PushBack(')');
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

#endif  // ASL_FORMATS_WKT_H
