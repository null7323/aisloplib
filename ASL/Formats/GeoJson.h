// ============================================================================
//  ASL/Formats/GeoJson.h
//  GeoJSON（RFC 7946）子集读写：FeatureCollection / Feature / 7 种几何。
//
//    * 坐标与 properties 以 JsonValue 原样保留，确保自定义字段往返无损；
//    * 几何支持 Point/MultiPoint/LineString/MultiLineString/Polygon/
//      MultiPolygon/GeometryCollection（可递归嵌套）；
//    * 也接受顶层单个 Feature 或裸几何对象；
//    * 提供坐标点计数与经纬度包围盒计算；
//    * 结构非法（缺 type、坐标不是数组、不支持的几何类型）返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_GEOJSON_H
#define ASL_FORMATS_GEOJSON_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Serialization/Json.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>一个 GeoJSON 几何对象。</summary>
    struct GeoGeometry
    {
        /// <summary>几何类型（Point/LineString/…；空表示 null 几何）。</summary>
        String Type;
        /// <summary>原始 coordinates（Point 起为坐标数组）。</summary>
        Serialization::JsonValue Coordinates;
        /// <summary>GeometryCollection 的子几何。</summary>
        Collections::List<GeoGeometry> Geometries;

        /// <summary>是否非空几何。</summary>
        /// <returns>Type 非空返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return !Type.IsEmpty(); }
    };

    /// <summary>一个 GeoJSON Feature。</summary>
    struct GeoFeature
    {
        /// <summary>可选 id（数字按十进制文本保存）。</summary>
        String Id;
        /// <summary>properties（原样保留；缺省为空对象）。</summary>
        Serialization::JsonValue Properties;
        /// <summary>几何（Type 为空表示 null 几何）。</summary>
        GeoGeometry Geometry;
    };

    /// <summary>GeoJSON 文档（含多个 Feature）。</summary>
    struct GeoDocument
    {
        /// <summary>要素列表。</summary>
        Collections::List<GeoFeature> Features;
        /// <summary>可选顶层 bbox。</summary>
        Serialization::JsonValue BoundingBox;
        /// <summary>是否带 bbox。</summary>
        bool HasBoundingBox = false;
    };

    /// <summary>GeoJSON 编解码器。</summary>
    class GeoJson final
    {
    public:
        /// <summary>判断类型名是否为受支持的几何类型。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>受支持返回 true。</returns>
        static bool IsSupportedType(StringView type)
        {
            return type == StringView("Point") || type == StringView("MultiPoint") ||
                   type == StringView("LineString") || type == StringView("MultiLineString") ||
                   type == StringView("Polygon") || type == StringView("MultiPolygon") ||
                   type == StringView("GeometryCollection");
        }

        /// <summary>解析 GeoJSON 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, GeoDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonValue root;
            if (!Serialization::JsonValue::TryParse(String(text), root, error)) { return false; }
            if (!root.IsObject())
            {
                SetError(error, "顶层必须是对象");
                return false;
            }
            const Serialization::JsonValue* type = root.Find("type");
            if (type == nullptr || !type->IsString())
            {
                SetError(error, "缺少 type");
                return false;
            }
            const String typeName = type->AsString();
            GeoDocument parsed;
            if (typeName == String("FeatureCollection"))
            {
                const Serialization::JsonValue* features = root.Find("features");
                if (features == nullptr || !features->IsArray())
                {
                    SetError(error, "features 必须是数组");
                    return false;
                }
                for (SizeType index = 0; index < features->Count(); ++index)
                {
                    GeoFeature feature;
                    if (!ParseFeature((*features)[index], feature, error)) { return false; }
                    parsed.Features.PushBack(std::move(feature));
                }
            }
            else if (typeName == String("Feature"))
            {
                GeoFeature feature;
                if (!ParseFeature(root, feature, error)) { return false; }
                parsed.Features.PushBack(std::move(feature));
            }
            else if (IsSupportedType(StringView(typeName)))
            {
                GeoFeature feature;
                if (!ParseGeometry(root, feature.Geometry, error)) { return false; }
                feature.Properties = Serialization::JsonValue::MakeObject();
                parsed.Features.PushBack(std::move(feature));
            }
            else
            {
                SetError(error, "不支持的顶层 type");
                return false;
            }
            if (const Serialization::JsonValue* bbox = root.Find("bbox"))
            {
                if (!bbox->IsArray())
                {
                    SetError(error, "bbox 必须是数组");
                    return false;
                }
                parsed.BoundingBox = *bbox;
                parsed.HasBoundingBox = true;
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>解析一个 Feature 对象。</summary>
        /// <param name="value">JSON 值。</param>
        /// <param name="feature">输出要素。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseFeature(const Serialization::JsonValue& value, GeoFeature& feature,
                                 String* error = nullptr)
        {
            if (!value.IsObject())
            {
                SetError(error, "Feature 必须是对象");
                return false;
            }
            GeoFeature parsed;
            parsed.Properties = Serialization::JsonValue::MakeObject();
            if (const Serialization::JsonValue* id = value.Find("id"))
            {
                if (id->IsString()) { parsed.Id = id->AsString(); }
                else if (id->IsNumber())
                {
                    if (id->IsIntegerValue())
                    {
                        parsed.Id = NumberToText(id->AsInteger());
                    }
                    else
                    {
                        parsed.Id = StringValueToText(*id);
                    }
                }
            }
            if (const Serialization::JsonValue* properties = value.Find("properties"))
            {
                parsed.Properties = *properties;
            }
            if (const Serialization::JsonValue* geometry = value.Find("geometry"))
            {
                if (!geometry->IsNull() && !ParseGeometry(*geometry, parsed.Geometry, error))
                {
                    return false;
                }
            }
            feature = std::move(parsed);
            return true;
        }

        /// <summary>解析一个几何对象。</summary>
        /// <param name="value">JSON 值。</param>
        /// <param name="geometry">输出几何。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseGeometry(const Serialization::JsonValue& value, GeoGeometry& geometry,
                                  String* error = nullptr)
        {
            if (!value.IsObject())
            {
                SetError(error, "几何必须是对象");
                return false;
            }
            const Serialization::JsonValue* type = value.Find("type");
            if (type == nullptr || !type->IsString())
            {
                SetError(error, "几何缺少 type");
                return false;
            }
            const String typeName = type->AsString();
            if (!IsSupportedType(StringView(typeName)))
            {
                SetError(error, "不支持的几何类型");
                return false;
            }
            GeoGeometry parsed;
            parsed.Type = typeName;
            if (typeName == String("GeometryCollection"))
            {
                const Serialization::JsonValue* children = value.Find("geometries");
                if (children == nullptr || !children->IsArray())
                {
                    SetError(error, "geometries 必须是数组");
                    return false;
                }
                for (SizeType index = 0; index < children->Count(); ++index)
                {
                    GeoGeometry child;
                    if (!ParseGeometry((*children)[index], child, error)) { return false; }
                    parsed.Geometries.PushBack(std::move(child));
                }
            }
            else
            {
                const Serialization::JsonValue* coordinates = value.Find("coordinates");
                if (coordinates == nullptr)
                {
                    SetError(error, "几何缺少 coordinates");
                    return false;
                }
                if (!coordinates->IsArray())
                {
                    SetError(error, "coordinates 必须是数组");
                    return false;
                }
                parsed.Coordinates = *coordinates;
            }
            geometry = std::move(parsed);
            return true;
        }

        /// <summary>生成 JSON 值。</summary>
        /// <param name="document">文档。</param>
        /// <returns>FeatureCollection 对象。</returns>
        static Serialization::JsonValue ToJson(const GeoDocument& document)
        {
            using Serialization::JsonValue;
            JsonValue root = JsonValue::MakeObject();
            root.Set("type", JsonValue(String("FeatureCollection")));
            JsonValue features = JsonValue::MakeArray();
            for (SizeType index = 0; index < document.Features.Count(); ++index)
            {
                const GeoFeature& feature = document.Features[index];
                JsonValue item = JsonValue::MakeObject();
                item.Set("type", JsonValue(String("Feature")));
                if (!feature.Id.IsEmpty()) { item.Set("id", JsonValue(feature.Id)); }
                item.Set("properties", feature.Properties.IsNull()
                                          ? JsonValue(nullptr)
                                          : feature.Properties);
                item.Set("geometry", GeometryToJson(feature.Geometry));
                features.Add(std::move(item));
            }
            root.Set("features", std::move(features));
            if (document.HasBoundingBox)
            {
                root.Set("bbox", document.BoundingBox);
            }
            return root;
        }

        /// <summary>生成文本。</summary>
        /// <param name="document">文档。</param>
        /// <param name="pretty">是否缩进输出。</param>
        /// <returns>JSON 文本。</returns>
        static String Write(const GeoDocument& document, bool pretty = false)
        {
            return ToJson(document).ToText(pretty, 2);
        }

        /// <summary>统计几何中的坐标点数量。</summary>
        /// <param name="geometry">几何。</param>
        /// <returns>点数（null 几何为 0）。</returns>
        static Int32 PointCount(const GeoGeometry& geometry)
        {
            if (geometry.Type == String("GeometryCollection"))
            {
                Int32 total = 0;
                for (SizeType index = 0; index < geometry.Geometries.Count(); ++index)
                {
                    total += PointCount(geometry.Geometries[index]);
                }
                return total;
            }
            return CountPositions(geometry.Coordinates);
        }

        /// <summary>统计文档中所有坐标点数量。</summary>
        /// <param name="document">文档。</param>
        /// <returns>点数。</returns>
        static Int32 PointCount(const GeoDocument& document)
        {
            Int32 total = 0;
            for (SizeType index = 0; index < document.Features.Count(); ++index)
            {
                total += PointCount(document.Features[index].Geometry);
            }
            return total;
        }

        /// <summary>计算经纬度包围盒。</summary>
        /// <param name="document">文档。</param>
        /// <param name="minLongitude">输出最小经度。</param>
        /// <param name="minLatitude">输出最小纬度。</param>
        /// <param name="maxLongitude">输出最大经度。</param>
        /// <param name="maxLatitude">输出最大纬度。</param>
        /// <returns>至少有一个点返回 true。</returns>
        static bool ComputeBounds(const GeoDocument& document, double& minLongitude,
                                  double& minLatitude, double& maxLongitude,
                                  double& maxLatitude)
        {
            bool seen = false;
            for (SizeType index = 0; index < document.Features.Count(); ++index)
            {
                AccumulateBounds(document.Features[index].Geometry, seen, minLongitude,
                                 minLatitude, maxLongitude, maxLatitude);
            }
            return seen;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>整数转十进制文本。</summary>
        /// <param name="value">数值。</param>
        /// <returns>文本。</returns>
        static String NumberToText(Int64 value)
        {
            const bool negative = value < 0;
            UInt64 magnitude = negative ? static_cast<UInt64>(-(value + 1)) + 1u
                                        : static_cast<UInt64>(value);
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + magnitude % 10u);
                magnitude /= 10u;
            } while (magnitude != 0 && length < 24);
            String text;
            if (negative) { text.PushBack('-'); }
            while (length > 0) { text.PushBack(buffer[--length]); }
            return text;
        }

        /// <summary>浮点数字值转文本（复用 JSON 写出器保证可往返）。</summary>
        /// <param name="value">JSON 数字。</param>
        /// <returns>文本。</returns>
        static String StringValueToText(const Serialization::JsonValue& value)
        {
            return value.ToText(false);
        }

        /// <summary>几何转 JSON。</summary>
        /// <param name="geometry">几何。</param>
        /// <returns>JSON 值（null 几何返回 null）。</returns>
        static Serialization::JsonValue GeometryToJson(const GeoGeometry& geometry)
        {
            using Serialization::JsonValue;
            if (!geometry.IsValid()) { return JsonValue(nullptr); }
            JsonValue node = JsonValue::MakeObject();
            node.Set("type", JsonValue(geometry.Type));
            if (geometry.Type == String("GeometryCollection"))
            {
                JsonValue children = JsonValue::MakeArray();
                for (SizeType index = 0; index < geometry.Geometries.Count(); ++index)
                {
                    children.Add(GeometryToJson(geometry.Geometries[index]));
                }
                node.Set("geometries", std::move(children));
            }
            else
            {
                node.Set("coordinates", geometry.Coordinates);
            }
            return node;
        }

        /// <summary>递归统计坐标位置数量。</summary>
        /// <param name="value">坐标 JSON。</param>
        /// <returns>位置数量。</returns>
        static Int32 CountPositions(const Serialization::JsonValue& value)
        {
            if (!value.IsArray() || value.Count() == 0) { return 0; }
            if (value[0].IsNumber()) { return 1; }
            Int32 total = 0;
            for (SizeType index = 0; index < value.Count(); ++index)
            {
                total += CountPositions(value[index]);
            }
            return total;
        }

        /// <summary>递归累加包围盒。</summary>
        /// <param name="geometry">几何。</param>
        /// <param name="seen">是否已有点。</param>
        /// <param name="minLongitude">最小经度。</param>
        /// <param name="minLatitude">最小纬度。</param>
        /// <param name="maxLongitude">最大经度。</param>
        /// <param name="maxLatitude">最大纬度。</param>
        static void AccumulateBounds(const GeoGeometry& geometry, bool& seen,
                                     double& minLongitude, double& minLatitude,
                                     double& maxLongitude, double& maxLatitude)
        {
            if (geometry.Type == String("GeometryCollection"))
            {
                for (SizeType index = 0; index < geometry.Geometries.Count(); ++index)
                {
                    AccumulateBounds(geometry.Geometries[index], seen, minLongitude,
                                     minLatitude, maxLongitude, maxLatitude);
                }
                return;
            }
            AccumulateValue(geometry.Coordinates, seen, minLongitude, minLatitude,
                            maxLongitude, maxLatitude);
        }

        /// <summary>递归遍历坐标数组累加包围盒。</summary>
        /// <param name="value">坐标 JSON。</param>
        /// <param name="seen">是否已有点。</param>
        /// <param name="minLongitude">最小经度。</param>
        /// <param name="minLatitude">最小纬度。</param>
        /// <param name="maxLongitude">最大经度。</param>
        /// <param name="maxLatitude">最大纬度。</param>
        static void AccumulateValue(const Serialization::JsonValue& value, bool& seen,
                                    double& minLongitude, double& minLatitude,
                                    double& maxLongitude, double& maxLatitude)
        {
            if (!value.IsArray() || value.Count() == 0) { return; }
            if (value[0].IsNumber())
            {
                const double longitude = value[0].AsNumber();
                const double latitude = value.Count() > 1 ? value[1].AsNumber() : 0.0;
                if (!seen)
                {
                    seen = true;
                    minLongitude = maxLongitude = longitude;
                    minLatitude = maxLatitude = latitude;
                    return;
                }
                if (longitude < minLongitude) { minLongitude = longitude; }
                if (longitude > maxLongitude) { maxLongitude = longitude; }
                if (latitude < minLatitude) { minLatitude = latitude; }
                if (latitude > maxLatitude) { maxLatitude = latitude; }
                return;
            }
            for (SizeType index = 0; index < value.Count(); ++index)
            {
                AccumulateValue(value[index], seen, minLongitude, minLatitude,
                                maxLongitude, maxLatitude);
            }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_GEOJSON_H
