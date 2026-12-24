#pragma once

// ============================================================================
//  ASL/Formats/TmxMap.h
//  Tiled TMX 地图读写：map / tileset / layer / objectgroup / data(csv)
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法地图返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>TMX 图块集。</summary>
    struct TmxTileset
    {
        /// <summary>首个全局图块 ID。</summary>
        UInt32 FirstGid = 1;
        /// <summary>图块集名称。</summary>
        String Name;
        /// <summary>图块宽（像素）。</summary>
        UInt32 TileWidth = 16;
        /// <summary>图块高（像素）。</summary>
        UInt32 TileHeight = 16;
        /// <summary>图块总数。</summary>
        UInt32 TileCount = 0;
        /// <summary>图块列数。</summary>
        UInt32 Columns = 0;
        /// <summary>外部图块集路径（内嵌时为空）。</summary>
        String Source;
        /// <summary>图像源路径（内嵌图块集的 image 元素）。</summary>
        String ImageSource;
    };

    /// <summary>TMX 图层。</summary>
    struct TmxLayer
    {
        /// <summary>图层 ID。</summary>
        UInt32 Id = 1;
        /// <summary>图层名。</summary>
        String Name;
        /// <summary>图块列数。</summary>
        UInt32 Width = 0;
        /// <summary>图块行数。</summary>
        UInt32 Height = 0;
        /// <summary>CSV 解码后的 GID 列表（长度 = Width * Height）。</summary>
        Collections::List<UInt32> Data;
    };

    /// <summary>TMX 地图对象。</summary>
    struct TmxObject
    {
        /// <summary>对象 ID。</summary>
        UInt32 Id = 1;
        /// <summary>对象名。</summary>
        String Name;
        /// <summary>对象类型。</summary>
        String Type;
        /// <summary>X 坐标。</summary>
        double X = 0.0;
        /// <summary>Y 坐标。</summary>
        double Y = 0.0;
        /// <summary>宽。</summary>
        double Width = 0.0;
        /// <summary>高。</summary>
        double Height = 0.0;
    };

    /// <summary>TMX 对象组。</summary>
    struct TmxObjectGroup
    {
        /// <summary>对象组 ID。</summary>
        UInt32 Id = 1;
        /// <summary>对象组名。</summary>
        String Name;
        /// <summary>对象列表。</summary>
        Collections::List<TmxObject> Objects;
    };

    /// <summary>TMX 地图文档。</summary>
    struct TmxMapDocument
    {
        /// <summary>TMX 版本。</summary>
        String Version = String("1.10");
        /// <summary>朝向（orthogonal 等）。</summary>
        String Orientation = String("orthogonal");
        /// <summary>地图宽（图块数）。</summary>
        UInt32 Width = 0;
        /// <summary>地图高（图块数）。</summary>
        UInt32 Height = 0;
        /// <summary>图块宽（像素）。</summary>
        UInt32 TileWidth = 16;
        /// <summary>图块高（像素）。</summary>
        UInt32 TileHeight = 16;
        /// <summary>图块集列表。</summary>
        Collections::List<TmxTileset> Tilesets;
        /// <summary>图层列表。</summary>
        Collections::List<TmxLayer> Layers;
        /// <summary>对象组列表。</summary>
        Collections::List<TmxObjectGroup> ObjectGroups;
    };

    /// <summary>Tiled TMX 编解码器。</summary>
    class TmxMap final
    {
    public:
        /// <summary>解析 TMX XML；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, TmxMapDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            TmxMapDocument document;
            int current = 0; // 1=layer, 2=objectgroup, 3=object, 4=data
            SizeType pos = 0;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                const SizeType open = input.IndexOf('<', pos);
                if (open == InvalidIndex) { break; }
                const SizeType close = input.IndexOf('>', open);
                if (close == InvalidIndex) { return Fail(error, "unclosed tag"); }
                const bool selfClosing = close > open + 1 && input[close - 1] == '/';
                const StringView tagText = input.SubView(open + 1,
                    close - open - 1 - (selfClosing ? 1 : 0)).Trim();
                pos = close + 1;
                if (tagText.IsEmpty() || tagText[0] == '?' || tagText[0] == '!')
                {
                    continue;
                }
                const bool closing = tagText[0] == '/';
                const StringView body = closing ? tagText.SubView(1).Trim() : tagText;
                const SizeType space = body.IndexOf(' ');
                const StringView element = space == InvalidIndex ? body : body.SubView(0, space);
                const StringView attributes = space == InvalidIndex
                    ? StringView() : body.SubView(space + 1);
                if (closing)
                {
                    if (element.Equals(StringView("layer")) || element.Equals(StringView("objectgroup")) ||
                        element.Equals(StringView("object")) || element.Equals(StringView("data")))
                    {
                        if (element.Equals(StringView("data"))) { current = 1; }
                        else if (element.Equals(StringView("object"))) { current = 2; }
                        else { current = 0; }
                    }
                    continue;
                }
                if (element.Equals(StringView("map")))
                {
                    if (!ReadAttribute(attributes, StringView("width"), document.Width) ||
                        !ReadAttribute(attributes, StringView("height"), document.Height) ||
                        !ReadAttribute(attributes, StringView("tilewidth"), document.TileWidth) ||
                        !ReadAttribute(attributes, StringView("tileheight"), document.TileHeight))
                    {
                        return Fail(error, "invalid map attributes");
                    }
                    String value;
                    if (ReadAttribute(attributes, StringView("version"), value))
                    {
                        document.Version = value;
                    }
                    if (ReadAttribute(attributes, StringView("orientation"), value))
                    {
                        document.Orientation = value;
                    }
                    if (document.Width == 0 || document.Height == 0 ||
                        document.TileWidth == 0 || document.TileHeight == 0)
                    {
                        return Fail(error, "invalid map size");
                    }
                }
                else if (element.Equals(StringView("tileset")))
                {
                    TmxTileset tileset;
                    if (!ReadAttribute(attributes, StringView("firstgid"), tileset.FirstGid))
                    {
                        return Fail(error, "tileset missing firstgid");
                    }
                    String name;
                    if (!ReadAttribute(attributes, StringView("name"), name))
                    {
                        name = String();
                    }
                    tileset.Name = name;
                    String value;
                    if (ReadAttribute(attributes, StringView("source"), value))
                    {
                        tileset.Source = value;
                    }
                    (void)ReadAttribute(attributes, StringView("tilewidth"), tileset.TileWidth);
                    (void)ReadAttribute(attributes, StringView("tileheight"), tileset.TileHeight);
                    (void)ReadAttribute(attributes, StringView("tilecount"), tileset.TileCount);
                    (void)ReadAttribute(attributes, StringView("columns"), tileset.Columns);
                    document.Tilesets.PushBack(std::move(tileset));
                }
                else if (element.Equals(StringView("layer")))
                {
                    TmxLayer layer;
                    if (!ReadAttribute(attributes, StringView("id"), layer.Id) ||
                        !ReadAttribute(attributes, StringView("name"), layer.Name) ||
                        !ReadAttribute(attributes, StringView("width"), layer.Width) ||
                        !ReadAttribute(attributes, StringView("height"), layer.Height))
                    {
                        return Fail(error, "invalid layer attributes");
                    }
                    document.Layers.PushBack(std::move(layer));
                    current = selfClosing ? 0 : 1;
                }
                else if (element.Equals(StringView("data")))
                {
                    if (document.Layers.IsEmpty() || current != 1)
                    {
                        return Fail(error, "data outside layer");
                    }
                    if (!selfClosing)
                    {
                        const SizeType endTag = input.IndexOf(StringView("</data>"), pos);
                        if (endTag == InvalidIndex) { return Fail(error, "unclosed data"); }
                        const StringView bodyText = input.SubView(pos, endTag - pos);
                        if (!ParseCsv(bodyText, document.Layers.Back().Data, error))
                        {
                            return false;
                        }
                        pos = endTag + 7;
                    }
                    current = 1;
                }
                else if (element.Equals(StringView("objectgroup")))
                {
                    TmxObjectGroup group;
                    if (!ReadAttribute(attributes, StringView("id"), group.Id) ||
                        !ReadAttribute(attributes, StringView("name"), group.Name))
                    {
                        return Fail(error, "invalid objectgroup");
                    }
                    document.ObjectGroups.PushBack(std::move(group));
                    current = selfClosing ? 0 : 2;
                }
                else if (element.Equals(StringView("object")))
                {
                    if (document.ObjectGroups.IsEmpty() || current != 2)
                    {
                        return Fail(error, "object outside objectgroup");
                    }
                    TmxObject object;
                    if (!ReadAttribute(attributes, StringView("id"), object.Id) ||
                        !ReadAttribute(attributes, StringView("x"), object.X) ||
                        !ReadAttribute(attributes, StringView("y"), object.Y))
                    {
                        return Fail(error, "invalid object");
                    }
                    String value;
                    if (ReadAttribute(attributes, StringView("name"), value)) { object.Name = value; }
                    if (ReadAttribute(attributes, StringView("type"), value)) { object.Type = value; }
                    (void)ReadAttribute(attributes, StringView("width"), object.Width);
                    (void)ReadAttribute(attributes, StringView("height"), object.Height);
                    document.ObjectGroups.Back().Objects.PushBack(std::move(object));
                    current = selfClosing ? 2 : 3;
                }
                else if (element.Equals(StringView("image")))
                {
                    String source;
                    if (ReadAttribute(attributes, StringView("source"), source) &&
                        !document.Tilesets.IsEmpty())
                    {
                        document.Tilesets.Back().ImageSource = source;
                    }
                }
            }
            if (document.Width == 0 || document.Height == 0)
            {
                return Fail(error, "missing map element");
            }
            for (SizeType i = 0; i < document.Layers.Count(); ++i)
            {
                const TmxLayer& layer = document.Layers[i];
                if (layer.Width > 0 && layer.Height > 0 &&
                    layer.Data.Count() != static_cast<SizeType>(layer.Width) * layer.Height)
                {
                    return Fail(error, "layer data size mismatch");
                }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 TMX XML；非法地图返回空串。</summary>
        [[nodiscard]] static String Write(const TmxMapDocument& document)
        {
            if (document.Width == 0 || document.Height == 0 ||
                document.TileWidth == 0 || document.TileHeight == 0)
            {
                return String();
            }
            String output;
            output.Append(String("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"));
            output.Append(String("<map version=\"") + Escape(document.Version) +
                          String("\" orientation=\"") + Escape(document.Orientation) +
                          String("\" width=\"") + U(document.Width) +
                          String("\" height=\"") + U(document.Height) +
                          String("\" tilewidth=\"") + U(document.TileWidth) +
                          String("\" tileheight=\"") + U(document.TileHeight) +
                          String("\">\n"));
            for (SizeType i = 0; i < document.Tilesets.Count(); ++i)
            {
                const TmxTileset& tileset = document.Tilesets[i];
                output.Append(String(" <tileset firstgid=\"") + U(tileset.FirstGid));
                if (!tileset.Source.IsEmpty())
                {
                    output.Append(String("\" name=\"") + Escape(tileset.Name) +
                                  String("\" source=\"") + Escape(tileset.Source) + String("\" />\n"));
                    continue;
                }
                output.Append(String("\" name=\"") + Escape(tileset.Name) +
                              String("\" tilewidth=\"") + U(tileset.TileWidth) +
                              String("\" tileheight=\"") + U(tileset.TileHeight) +
                              String("\" tilecount=\"") + U(tileset.TileCount) +
                              String("\" columns=\"") + U(tileset.Columns) + String("\">\n"));
                if (!tileset.ImageSource.IsEmpty())
                {
                    output.Append(String("  <image source=\"") + Escape(tileset.ImageSource) +
                                  String("\" />\n"));
                }
                output.Append(String(" </tileset>\n"));
            }
            for (SizeType i = 0; i < document.Layers.Count(); ++i)
            {
                const TmxLayer& layer = document.Layers[i];
                if (layer.Name.IsEmpty()) { return String(); }
                output.Append(String(" <layer id=\"") + U(layer.Id) +
                              String("\" name=\"") + Escape(layer.Name) +
                              String("\" width=\"") + U(layer.Width) +
                              String("\" height=\"") + U(layer.Height) + String("\">\n"));
                output.Append(String("  <data encoding=\"csv\">\n"));
                for (SizeType k = 0; k < layer.Data.Count(); ++k)
                {
                    if (k % layer.Width == 0) { output.Append(String("   ")); }
                    output.Append(U(layer.Data[k]));
                    if (k + 1 < layer.Data.Count()) { output.PushBack(','); }
                    if (k % layer.Width == layer.Width - 1)
                    {
                        output.Append(String("\n"));
                    }
                }
                output.Append(String("  </data>\n"));
                output.Append(String(" </layer>\n"));
            }
            for (SizeType i = 0; i < document.ObjectGroups.Count(); ++i)
            {
                const TmxObjectGroup& group = document.ObjectGroups[i];
                if (group.Name.IsEmpty()) { return String(); }
                output.Append(String(" <objectgroup id=\"") + U(group.Id) +
                              String("\" name=\"") + Escape(group.Name) + String("\">\n"));
                for (SizeType k = 0; k < group.Objects.Count(); ++k)
                {
                    const TmxObject& object = group.Objects[k];
                    output.Append(String("  <object id=\"") + U(object.Id) +
                                  String("\" name=\"") + Escape(object.Name) +
                                  String("\" type=\"") + Escape(object.Type) +
                                  String("\" x=\"") + Real(object.X) +
                                  String("\" y=\"") + Real(object.Y) +
                                  String("\" width=\"") + Real(object.Width) +
                                  String("\" height=\"") + Real(object.Height) +
                                  String("\" />\n"));
                }
                output.Append(String(" </objectgroup>\n"));
            }
            output.Append(String("</map>\n"));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static String U(UInt32 value)
        {
            return String(std::to_string(value).c_str());
        }

        [[nodiscard]] static String Escape(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '&') { result.Append(String("&amp;")); }
                else if (ch == '<') { result.Append(String("&lt;")); }
                else if (ch == '>') { result.Append(String("&gt;")); }
                else if (ch == '"') { result.Append(String("&quot;")); }
                else { result.PushBack(ch); }
            }
            return result;
        }

        [[nodiscard]] static String Real(double value)
        {
            const bool negative = value < 0.0;
            if (negative) { value = -value; }
            UInt64 whole = static_cast<UInt64>(value);
            UInt64 fraction = static_cast<UInt64>((value - static_cast<double>(whole)) * 1000.0 + 0.5);
            if (fraction >= 1000ULL)
            {
                fraction -= 1000ULL;
                ++whole;
            }
            String text = String(std::to_string(whole).c_str());
            if (negative) { text = String("-") + text; }
            if (fraction == 0) { return text; }
            String digits = String(std::to_string(fraction).c_str());
            while (digits.Length() < 3) { digits = String("0") + digits; }
            while (digits.EndsWith(StringView("0")))
            {
                digits = digits.SubString(0, digits.Length() - 1);
            }
            return text + String(".") + digits;
        }

        [[nodiscard]] static bool ReadAttribute(StringView attributes, StringView key,
                                                String& output)
        {
            SizeType pos = 0;
            const SizeType attributesLength = attributes.Length();
            while (pos < attributesLength)
            {
                const SizeType equals = attributes.IndexOf('=', pos);
                if (equals == InvalidIndex) { return false; }
                SizeType nameStart = equals;
                while (nameStart > pos && attributes[nameStart - 1] != ' ' &&
                       attributes[nameStart - 1] != '\t')
                {
                    --nameStart;
                }
                const StringView name = attributes.SubView(nameStart, equals - nameStart).Trim();
                if (equals + 1 >= attributes.Length()) { return false; }
                const char quote = attributes[equals + 1];
                if (quote != '"' && quote != '\'') { return false; }
                const SizeType valueStart = equals + 2;
                SizeType valueEnd = valueStart;
                while (valueEnd < attributes.Length() && attributes[valueEnd] != quote)
                {
                    ++valueEnd;
                }
                if (valueEnd >= attributes.Length()) { return false; }
                if (name.Equals(key))
                {
                    output = Unescape(attributes.SubView(valueStart, valueEnd - valueStart));
                    return true;
                }
                pos = valueEnd + 1;
            }
            return false;
        }

        [[nodiscard]] static bool ReadAttribute(StringView attributes, StringView key,
                                                UInt32& output)
        {
            String text;
            if (!ReadAttribute(attributes, key, text) || text.IsEmpty()) { return false; }
            UInt32 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(text[i] - '0');
            }
            output = value;
            return true;
        }

        [[nodiscard]] static bool ReadAttribute(StringView attributes, StringView key,
                                                double& output)
        {
            String text;
            if (!ReadAttribute(attributes, key, text)) { return false; }
            if (!ParseDouble(text, output)) { return false; }
            return true;
        }

        [[nodiscard]] static String Unescape(StringView text)
        {
            String result;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (text[i] == '&')
                {
                    if (text.SubView(i).StartsWith(StringView("&amp;")))
                    {
                        result.PushBack('&'); i += 5; continue;
                    }
                    if (text.SubView(i).StartsWith(StringView("&lt;")))
                    {
                        result.PushBack('<'); i += 4; continue;
                    }
                    if (text.SubView(i).StartsWith(StringView("&gt;")))
                    {
                        result.PushBack('>'); i += 4; continue;
                    }
                    if (text.SubView(i).StartsWith(StringView("&quot;")))
                    {
                        result.PushBack('"'); i += 6; continue;
                    }
                }
                result.PushBack(text[i++]);
            }
            return result;
        }

        [[nodiscard]] static bool ParseDouble(StringView text, double& value)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[i] == '-' || text[i] == '+') { negative = text[i] == '-'; ++i; }
            double result = 0.0;
            bool digits = false;
            while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
            {
                result = result * 10.0 + (text[i] - '0');
                ++i;
                digits = true;
            }
            if (i < text.Length() && text[i] == '.')
            {
                ++i;
                double scale = 0.1;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    result += (text[i] - '0') * scale;
                    scale *= 0.1;
                    ++i;
                    digits = true;
                }
            }
            if (!digits || i != text.Length()) { return false; }
            value = negative ? -result : result;
            return true;
        }

        [[nodiscard]] static bool ParseCsv(StringView text, Collections::List<UInt32>& output,
                                           String* error)
        {
            SizeType pos = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                while (pos < text.Length() &&
                       (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r' ||
                        text[pos] == '\t'))
                {
                    ++pos;
                }
                if (pos >= text.Length()) { break; }
                if (text[pos] == ',')
                {
                    ++pos;
                    continue;
                }
                UInt32 value = 0;
                bool digit = false;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                {
                    value = value * 10 + static_cast<UInt32>(text[pos] - '0');
                    ++pos;
                    digit = true;
                }
                if (!digit) { return Fail(error, "invalid CSV data"); }
                output.PushBack(value);
                while (pos < text.Length() &&
                       (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r' ||
                        text[pos] == '\t'))
                {
                    ++pos;
                }
                if (pos < text.Length())
                {
                    if (text[pos] != ',') { return Fail(error, "invalid CSV separator"); }
                    ++pos;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Formats
