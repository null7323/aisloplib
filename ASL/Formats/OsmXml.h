#pragma once

// ============================================================================
//  ASL/Formats/OsmXml.h
//  OpenStreetMap XML（.osm）读写：node / way / relation 与标签
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>OSM 键值标签。</summary>
    struct OsmTag
    {
        /// <summary>键名。</summary>
        String Key;
        /// <summary>值。</summary>
        String Value;
    };

    /// <summary>OSM 节点。</summary>
    struct OsmNode
    {
        /// <summary>节点 ID。</summary>
        String Id;
        /// <summary>纬度。</summary>
        double Latitude = 0.0;
        /// <summary>经度。</summary>
        double Longitude = 0.0;
        /// <summary>标签列表。</summary>
        Collections::List<OsmTag> Tags;
    };

    /// <summary>OSM 路径。</summary>
    struct OsmWay
    {
        /// <summary>路径 ID。</summary>
        String Id;
        /// <summary>引用的节点 ID 列表。</summary>
        Collections::List<String> Nodes;
        /// <summary>标签列表。</summary>
        Collections::List<OsmTag> Tags;
    };

    /// <summary>OSM 关系成员。</summary>
    struct OsmMember
    {
        /// <summary>成员类型（node/way/relation）。</summary>
        String Type;
        /// <summary>成员引用 ID。</summary>
        String Ref;
        /// <summary>成员角色。</summary>
        String Role;
    };

    /// <summary>OSM 关系。</summary>
    struct OsmRelation
    {
        /// <summary>关系 ID。</summary>
        String Id;
        /// <summary>成员列表。</summary>
        Collections::List<OsmMember> Members;
        /// <summary>标签列表。</summary>
        Collections::List<OsmTag> Tags;
    };

    /// <summary>OSM XML 文档。</summary>
    struct OsmDocument
    {
        /// <summary>OSM API 版本。</summary>
        String Version = String("0.6");
        /// <summary>生成器名称。</summary>
        String Generator;
        /// <summary>节点列表。</summary>
        Collections::List<OsmNode> Nodes;
        /// <summary>路径列表。</summary>
        Collections::List<OsmWay> Ways;
        /// <summary>关系列表。</summary>
        Collections::List<OsmRelation> Relations;
    };

    /// <summary>OSM XML 编解码器。</summary>
    class OsmXml final
    {
    public:
        /// <summary>解析 OSM XML；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, OsmDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            OsmDocument document;
            SizeType pos = 0;
            int current = 0; // 0=root, 1=node, 2=way, 3=relation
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
                if (tagText.StartsWith(StringView("?")) ||
                    tagText.StartsWith(StringView("!")) || tagText.IsEmpty())
                {
                    continue;
                }
                const bool closing = tagText[0] == '/';
                const StringView name = closing ? tagText.SubView(1).Trim() : tagText;
                if (closing)
                {
                    if (name == StringView("node") || name == StringView("way") ||
                        name == StringView("relation"))
                    {
                        current = 0;
                    }
                    else if (name == StringView("osm"))
                    {
                        break;
                    }
                    continue;
                }
                const SizeType space = name.IndexOf(' ');
                const StringView element = space == InvalidIndex
                    ? name : name.SubView(0, space);
                const StringView attributes = space == InvalidIndex
                    ? StringView() : name.SubView(space + 1);
                if (element.Equals(StringView("osm")))
                {
                    String value;
                    if (!ReadAttribute(attributes, StringView("version"), value) ||
                        value.IsEmpty())
                    {
                        return Fail(error, "missing osm version");
                    }
                    document.Version = value;
                    if (ReadAttribute(attributes, StringView("generator"), value))
                    {
                        document.Generator = value;
                    }
                }
                else if (element.Equals(StringView("node")))
                {
                    OsmNode node;
                    if (!ReadAttribute(attributes, StringView("id"), node.Id))
                    {
                        return Fail(error, "node missing id");
                    }
                    String lat;
                    String lon;
                    if (!ReadAttribute(attributes, StringView("lat"), lat) ||
                        !ReadAttribute(attributes, StringView("lon"), lon) ||
                        !ParseDouble(lat, node.Latitude) || !ParseDouble(lon, node.Longitude))
                    {
                        return Fail(error, "invalid node coordinates");
                    }
                    document.Nodes.PushBack(std::move(node));
                    current = selfClosing ? 0 : 1;
                }
                else if (element.Equals(StringView("way")))
                {
                    OsmWay way;
                    if (!ReadAttribute(attributes, StringView("id"), way.Id))
                    {
                        return Fail(error, "way missing id");
                    }
                    document.Ways.PushBack(std::move(way));
                    current = selfClosing ? 0 : 2;
                }
                else if (element.Equals(StringView("relation")))
                {
                    OsmRelation relation;
                    if (!ReadAttribute(attributes, StringView("id"), relation.Id))
                    {
                        return Fail(error, "relation missing id");
                    }
                    document.Relations.PushBack(std::move(relation));
                    current = selfClosing ? 0 : 3;
                }
                else if (element.Equals(StringView("tag")))
                {
                    OsmTag tag;
                    if (!ReadAttribute(attributes, StringView("k"), tag.Key) ||
                        !ReadAttribute(attributes, StringView("v"), tag.Value) ||
                        tag.Key.IsEmpty())
                    {
                        return Fail(error, "invalid tag");
                    }
                    if (current == 1 && !document.Nodes.IsEmpty())
                    {
                        document.Nodes.Back().Tags.PushBack(std::move(tag));
                    }
                    else if (current == 2 && !document.Ways.IsEmpty())
                    {
                        document.Ways.Back().Tags.PushBack(std::move(tag));
                    }
                    else if (current == 3 && !document.Relations.IsEmpty())
                    {
                        document.Relations.Back().Tags.PushBack(std::move(tag));
                    }
                    else
                    {
                        return Fail(error, "tag outside element");
                    }
                }
                else if (element.Equals(StringView("nd")))
                {
                    String ref;
                    if (current != 2 || document.Ways.IsEmpty() ||
                        !ReadAttribute(attributes, StringView("ref"), ref) || ref.IsEmpty())
                    {
                        return Fail(error, "invalid nd");
                    }
                    document.Ways.Back().Nodes.PushBack(ref);
                }
                else if (element.Equals(StringView("member")))
                {
                    OsmMember member;
                    if (current != 3 || !ReadAttribute(attributes, StringView("type"), member.Type) ||
                        !ReadAttribute(attributes, StringView("ref"), member.Ref))
                    {
                        return Fail(error, "invalid member");
                    }
                    (void)ReadAttribute(attributes, StringView("role"), member.Role);
                    document.Relations.Back().Members.PushBack(std::move(member));
                }
                else if (element.Equals(StringView("bounds")))
                {
                    // 边界框不保留，仅校验属性格式。
                    String value;
                    if (!ReadAttribute(attributes, StringView("minlat"), value) ||
                        !ReadAttribute(attributes, StringView("maxlon"), value))
                    {
                        return Fail(error, "invalid bounds");
                    }
                }
                else if (element.Equals(StringView("note")) || element.Equals(StringView("meta")))
                {
                    // 忽略元信息元素。
                }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 OSM XML；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const OsmDocument& document)
        {
            if (document.Version.IsEmpty()) { return String(); }
            String output;
            output.Append(String("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"));
            output.Append(String("<osm version=\"") + Escape(document.Version));
            if (!document.Generator.IsEmpty())
            {
                output.Append(String("\" generator=\"") + Escape(document.Generator));
            }
            output.Append(String("\">\n"));
            for (SizeType i = 0; i < document.Nodes.Count(); ++i)
            {
                const OsmNode& node = document.Nodes[i];
                if (node.Id.IsEmpty()) { return String(); }
                output.Append(String("  <node id=\"") + Escape(node.Id) +
                              String("\" lat=\"") + Real(node.Latitude) +
                              String("\" lon=\"") + Real(node.Longitude) + String("\""));
                if (node.Tags.IsEmpty())
                {
                    output.Append(String(" />\n"));
                }
                else
                {
                    output.Append(String(">\n"));
                    for (SizeType k = 0; k < node.Tags.Count(); ++k)
                    {
                        output.Append(String("    <tag k=\"") + Escape(node.Tags[k].Key) +
                                      String("\" v=\"") + Escape(node.Tags[k].Value) +
                                      String("\" />\n"));
                    }
                    output.Append(String("  </node>\n"));
                }
            }
            for (SizeType i = 0; i < document.Ways.Count(); ++i)
            {
                const OsmWay& way = document.Ways[i];
                if (way.Id.IsEmpty()) { return String(); }
                output.Append(String("  <way id=\"") + Escape(way.Id) + String("\">\n"));
                for (SizeType k = 0; k < way.Nodes.Count(); ++k)
                {
                    if (way.Nodes[k].IsEmpty()) { return String(); }
                    output.Append(String("    <nd ref=\"") + Escape(way.Nodes[k]) +
                                  String("\" />\n"));
                }
                for (SizeType k = 0; k < way.Tags.Count(); ++k)
                {
                    output.Append(String("    <tag k=\"") + Escape(way.Tags[k].Key) +
                                  String("\" v=\"") + Escape(way.Tags[k].Value) +
                                  String("\" />\n"));
                }
                output.Append(String("  </way>\n"));
            }
            for (SizeType i = 0; i < document.Relations.Count(); ++i)
            {
                const OsmRelation& relation = document.Relations[i];
                if (relation.Id.IsEmpty()) { return String(); }
                output.Append(String("  <relation id=\"") + Escape(relation.Id) + String("\">\n"));
                for (SizeType k = 0; k < relation.Members.Count(); ++k)
                {
                    const OsmMember& member = relation.Members[k];
                    if (member.Type.IsEmpty() || member.Ref.IsEmpty()) { return String(); }
                    output.Append(String("    <member type=\"") + Escape(member.Type) +
                                  String("\" ref=\"") + Escape(member.Ref) +
                                  String("\" role=\"") + Escape(member.Role) + String("\" />\n"));
                }
                for (SizeType k = 0; k < relation.Tags.Count(); ++k)
                {
                    output.Append(String("    <tag k=\"") + Escape(relation.Tags[k].Key) +
                                  String("\" v=\"") + Escape(relation.Tags[k].Value) +
                                  String("\" />\n"));
                }
                output.Append(String("  </relation>\n"));
            }
            output.Append(String("</osm>\n"));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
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
                    if (text.SubView(i).StartsWith(StringView("&apos;")))
                    {
                        result.PushBack('\''); i += 6; continue;
                    }
                }
                result.PushBack(text[i++]);
            }
            return result;
        }

        [[nodiscard]] static bool ReadAttribute(StringView attributes, StringView key,
                                                String& output)
        {
            const StringView needle(key);
            SizeType pos = 0;
            const SizeType attributesLength = attributes.Length();
            while (pos < attributesLength)
            {
                const SizeType equals = attributes.IndexOf('=', pos);
                if (equals == InvalidIndex) { return false; }
                SizeType nameStart = equals;
                while (nameStart > pos && attributes[nameStart - 1] != ' ') { --nameStart; }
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
                if (name.Equals(needle))
                {
                    output = Unescape(attributes.SubView(valueStart, valueEnd - valueStart));
                    return true;
                }
                pos = valueEnd + 1;
            }
            return false;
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

        [[nodiscard]] static String Real(double value)
        {
            const bool negative = value < 0.0;
            if (negative) { value = -value; }
            UInt64 whole = static_cast<UInt64>(value);
            UInt64 fraction = static_cast<UInt64>((value - static_cast<double>(whole)) * 1000000.0 + 0.5);
            if (fraction >= 1000000ULL)
            {
                fraction -= 1000000ULL;
                ++whole;
            }
            String text = String(std::to_string(whole).c_str());
            if (negative) { text = String("-") + text; }
            if (fraction == 0) { return text; }
            String digits = String(std::to_string(fraction).c_str());
            while (digits.Length() < 6) { digits = String("0") + digits; }
            while (digits.EndsWith(StringView("0")))
            {
                digits = digits.SubString(0, digits.Length() - 1);
            }
            return text + String(".") + digits;
        }
    };
}  // namespace ASL::Formats
