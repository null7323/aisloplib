#pragma once

// ============================================================================
//  ASL/Formats/ObjModel.h
//  Wavefront OBJ 几何解析与格式化
//
//  背景
//  --------------------------------------------------------------------------
//  OBJ 是逐行文本格式：v 顶点、vt 纹理坐标、vn 法线、f 面（角点写作
//  v、v/vt、v//vn、v/vt/vn），g/o 分组，其余为材质、平滑组等指令。
//  索引从 1 开始，负数表示相对当前已声明数量的倒数。本模块只保留几何、
//  分组与面，不含材质库、曲线或自由曲面。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 顶点/纹理坐标/法线/面数量各上限 100 万，每组 10000 个，面最多 1024 角；
//  * 正索引必须落在已声明范围内，负索引按“当前数量 + 索引”解析；
//  * 面至少 3 个角点；索引 0、空顶点段、越界、非数字全部拒绝；
//  * mtllib/usemtl/s/l/p 指令忽略；未知指令拒绝；
//  * 所有浮点必须有限；格式化输出 1 基索引与 %.9g。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>顶点。</summary>
    struct ObjVertex final
    {
        /// <summary>X。</summary>
        float X = 0.0f;
        /// <summary>Y。</summary>
        float Y = 0.0f;
        /// <summary>Z。</summary>
        float Z = 0.0f;
    };

    /// <summary>纹理坐标。</summary>
    struct ObjTexCoord final
    {
        /// <summary>U。</summary>
        float U = 0.0f;
        /// <summary>V。</summary>
        float V = 0.0f;
    };

    /// <summary>法线。</summary>
    struct ObjNormal final
    {
        /// <summary>X。</summary>
        float X = 0.0f;
        /// <summary>Y。</summary>
        float Y = 0.0f;
        /// <summary>Z。</summary>
        float Z = 0.0f;
    };

    /// <summary>面的一个角点（0 基，-1 表示缺省）。</summary>
    struct ObjCorner final
    {
        /// <summary>顶点下标。</summary>
        Int32 Vertex = 0;
        /// <summary>纹理坐标下标。</summary>
        Int32 TexCoord = -1;
        /// <summary>法线下标。</summary>
        Int32 Normal = -1;
    };

    /// <summary>一个面。</summary>
    struct ObjFace final
    {
        /// <summary>角点（至少 3 个）。</summary>
        std::vector<ObjCorner> Corners;
    };

    /// <summary>一个分组。</summary>
    struct ObjGroup final
    {
        /// <summary>名称（可为空）。</summary>
        std::string Name;
        /// <summary>面。</summary>
        std::vector<ObjFace> Faces;
    };

    /// <summary>OBJ 模型。</summary>
    struct ObjModel final
    {
        /// <summary>顶点。</summary>
        std::vector<ObjVertex> Vertices;
        /// <summary>纹理坐标。</summary>
        std::vector<ObjTexCoord> TexCoords;
        /// <summary>法线。</summary>
        std::vector<ObjNormal> Normals;
        /// <summary>分组（无 g 指令时可能只有一个空名分组）。</summary>
        std::vector<ObjGroup> Groups;
    };

    /// <summary>OBJ 解析与格式化。</summary>
    class ObjCodec final
    {
    public:
        /// <summary>数组数量上限。</summary>
        static constexpr SizeType MaximumElements = 1000000;
        /// <summary>分组数量上限。</summary>
        static constexpr SizeType MaximumGroups = 10000;
        /// <summary>单个面的角点上限。</summary>
        static constexpr SizeType MaximumCorners = 1024;

        /// <summary>构造 <c>ObjCodec</c>：按参数初始化实例。</summary>
        ObjCodec() = delete;

        /// <summary>解析 OBJ 文本。</summary>
        /// <param name="text">文本内容。</param>
        /// <param name="model">输出；失败时保持原值。</param>
        /// <returns>语法、索引与浮点都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const std::string& text,
                                        ObjModel& model)
        {
            ObjModel parsed;
            SizeType position = 0;
            while (position < text.size())
            {
                const SizeType lineStart = position;
                while (position < text.size() && text[position] != '\n')
                {
                    ++position;
                }
                SizeType lineEnd = position;
                if (position < text.size())
                {
                    ++position;
                }
                if (lineEnd > lineStart && text[lineEnd - 1] == '\r')
                {
                    --lineEnd;
                }
                const std::string line =
                    Trim(text.substr(lineStart, lineEnd - lineStart));
                if (line.empty() || line[0] == '#')
                {
                    continue;
                }
                const SizeType keywordEnd = line.find_first_of(" \t");
                const std::string keyword =
                    line.substr(0, keywordEnd == std::string::npos
                                       ? line.size()
                                       : keywordEnd);
                const std::string rest =
                    keywordEnd == std::string::npos
                        ? std::string()
                        : Trim(line.substr(keywordEnd));
                if (keyword == "v")
                {
                    float values[4] = {};
                    SizeType count = 0;
                    if (!ParseFloatList(rest, values, 4, count) || count < 3
                        || parsed.Vertices.size() >= MaximumElements)
                    {
                        return false;
                    }
                    parsed.Vertices.push_back(
                        ObjVertex{values[0], values[1], values[2]});
                }
                else if (keyword == "vt")
                {
                    float values[3] = {0.0f, 0.0f, 0.0f};
                    SizeType count = 0;
                    if (!ParseFloatList(rest, values, 3, count) || count < 1
                        || parsed.TexCoords.size() >= MaximumElements)
                    {
                        return false;
                    }
                    parsed.TexCoords.push_back(ObjTexCoord{values[0], values[1]});
                }
                else if (keyword == "vn")
                {
                    float values[3] = {};
                    SizeType count = 0;
                    if (!ParseFloatList(rest, values, 3, count) || count != 3
                        || parsed.Normals.size() >= MaximumElements)
                    {
                        return false;
                    }
                    parsed.Normals.push_back(
                        ObjNormal{values[0], values[1], values[2]});
                }
                else if (keyword == "g" || keyword == "o")
                {
                    if (parsed.Groups.size() >= MaximumGroups)
                    {
                        return false;
                    }
                    ObjGroup group;
                    group.Name = rest;
                    parsed.Groups.push_back(std::move(group));
                }
                else if (keyword == "f")
                {
                    if (parsed.Groups.empty())
                    {
                        parsed.Groups.push_back(ObjGroup{});
                    }
                    ObjGroup& group = parsed.Groups.back();
                    if (group.Faces.size() >= MaximumElements)
                    {
                        return false;
                    }
                    ObjFace face;
                    if (!ParseFace(rest, parsed, face))
                    {
                        return false;
                    }
                    group.Faces.push_back(std::move(face));
                }
                else if (keyword == "mtllib" || keyword == "usemtl"
                         || keyword == "s" || keyword == "l"
                         || keyword == "p")
                {
                    continue;
                }
                else
                {
                    return false;
                }
            }
            model = std::move(parsed);
            return true;
        }

        /// <summary>格式化 OBJ 文本。</summary>
        /// <param name="model">模型。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>索引、浮点与分组名都合法时返回 true。</returns>
        [[nodiscard]] static bool Format(const ObjModel& model,
                                         std::string& output)
        {
            output.clear();
            if (model.Vertices.size() > MaximumElements
                || model.TexCoords.size() > MaximumElements
                || model.Normals.size() > MaximumElements
                || model.Groups.size() > MaximumGroups)
            {
                return false;
            }
            std::string text;
            char buffer[160];
            for (const ObjVertex& vertex : model.Vertices)
            {
                if (!IsFinite(vertex.X) || !IsFinite(vertex.Y)
                    || !IsFinite(vertex.Z))
                {
                    return false;
                }
                std::snprintf(buffer, sizeof(buffer), "v %.9g %.9g %.9g\n",
                              vertex.X, vertex.Y, vertex.Z);
                text += buffer;
            }
            for (const ObjTexCoord& texCoord : model.TexCoords)
            {
                if (!IsFinite(texCoord.U) || !IsFinite(texCoord.V))
                {
                    return false;
                }
                std::snprintf(buffer, sizeof(buffer), "vt %.9g %.9g\n",
                              texCoord.U, texCoord.V);
                text += buffer;
            }
            for (const ObjNormal& normal : model.Normals)
            {
                if (!IsFinite(normal.X) || !IsFinite(normal.Y)
                    || !IsFinite(normal.Z))
                {
                    return false;
                }
                std::snprintf(buffer, sizeof(buffer), "vn %.9g %.9g %.9g\n",
                              normal.X, normal.Y, normal.Z);
                text += buffer;
            }
            for (const ObjGroup& group : model.Groups)
            {
                if (group.Name.find('\n') != std::string::npos
                    || group.Name.find('\r') != std::string::npos)
                {
                    return false;
                }
                text += "g";
                if (!group.Name.empty())
                {
                    text.push_back(' ');
                    text += group.Name;
                }
                text.push_back('\n');
                for (const ObjFace& face : group.Faces)
                {
                    if (face.Corners.size() < 3
                        || face.Corners.size() > MaximumCorners)
                    {
                        return false;
                    }
                    text += "f";
                    for (const ObjCorner& corner : face.Corners)
                    {
                        if (corner.Vertex < 0
                            || static_cast<SizeType>(corner.Vertex)
                                   >= model.Vertices.size()
                            || corner.TexCoord < -1
                            || (corner.TexCoord >= 0
                                && static_cast<SizeType>(corner.TexCoord)
                                       >= model.TexCoords.size())
                            || corner.Normal < -1
                            || (corner.Normal >= 0
                                && static_cast<SizeType>(corner.Normal)
                                       >= model.Normals.size()))
                        {
                            return false;
                        }
                        text.push_back(' ');
                        text += std::to_string(corner.Vertex + 1);
                        if (corner.TexCoord >= 0 || corner.Normal >= 0)
                        {
                            text.push_back('/');
                            if (corner.TexCoord >= 0)
                            {
                                text += std::to_string(corner.TexCoord + 1);
                            }
                            if (corner.Normal >= 0)
                            {
                                text.push_back('/');
                                text += std::to_string(corner.Normal + 1);
                            }
                        }
                    }
                    text.push_back('\n');
                }
            }
            output = std::move(text);
            return true;
        }

    private:
        /// <summary>解析面。</summary>
        [[nodiscard]] static bool ParseFace(const std::string& text,
                                            const ObjModel& model,
                                            ObjFace& face)
        {
            SizeType position = 0;
            while (position < text.size())
            {
                while (position < text.size()
                       && (text[position] == ' ' || text[position] == '\t'))
                {
                    ++position;
                }
                if (position >= text.size())
                {
                    break;
                }
                const SizeType start = position;
                while (position < text.size() && text[position] != ' '
                       && text[position] != '\t')
                {
                    ++position;
                }
                if (face.Corners.size() >= MaximumCorners)
                {
                    return false;
                }
                ObjCorner corner;
                if (!ParseCorner(text.substr(start, position - start), model,
                                 corner))
                {
                    return false;
                }
                face.Corners.push_back(corner);
            }
            return face.Corners.size() >= 3;
        }

        /// <summary>解析一个角点 v[/vt][/vn]。</summary>
        [[nodiscard]] static bool ParseCorner(const std::string& text,
                                              const ObjModel& model,
                                              ObjCorner& corner)
        {
            const SizeType first = text.find('/');
            if (first == std::string::npos)
            {
                return Resolve(text, model.Vertices.size(), corner.Vertex);
            }
            if (!Resolve(text.substr(0, first), model.Vertices.size(),
                         corner.Vertex))
            {
                return false;
            }
            const SizeType second = text.find('/', first + 1);
            if (second == std::string::npos)
            {
                const std::string tex = text.substr(first + 1);
                if (tex.empty())
                {
                    corner.TexCoord = -1;
                    return true;
                }
                return Resolve(tex, model.TexCoords.size(), corner.TexCoord);
            }
            const std::string tex = text.substr(first + 1, second - first - 1);
            if (!tex.empty()
                && !Resolve(tex, model.TexCoords.size(), corner.TexCoord))
            {
                return false;
            }
            if (text.find('/', second + 1) != std::string::npos)
            {
                return false;
            }
            const std::string normal = text.substr(second + 1);
            if (normal.empty())
            {
                corner.Normal = -1;
                return true;
            }
            return Resolve(normal, model.Normals.size(), corner.Normal);
        }

        /// <summary>解析索引并按 1 基/负相对规则转换。</summary>
        [[nodiscard]] static bool Resolve(const std::string& text,
                                          SizeType count, Int32& index)
        {
            if (text.empty())
            {
                return false;
            }
            Int64 value = 0;
            SizeType position = 0;
            bool negative = false;
            if (text[0] == '-')
            {
                negative = true;
                position = 1;
            }
            if (position >= text.size())
            {
                return false;
            }
            for (; position < text.size(); ++position)
            {
                const char character = text[position];
                if (character < '0' || character > '9')
                {
                    return false;
                }
                value = value * 10 + static_cast<Int64>(character - '0');
                if (value > 1000000000)
                {
                    return false;
                }
            }
            if (negative)
            {
                value = -value;
            }
            if (value == 0)
            {
                return false;
            }
            const Int64 resolved =
                value > 0 ? value - 1 : static_cast<Int64>(count) + value;
            if (resolved < 0 || resolved >= static_cast<Int64>(count))
            {
                return false;
            }
            index = static_cast<Int32>(resolved);
            return true;
        }

        /// <summary>解析一段浮点列表，返回个数。</summary>
        [[nodiscard]] static bool ParseFloatList(const std::string& text,
                                                 float* values,
                                                 SizeType maximum,
                                                 SizeType& count)
        {
            count = 0;
            const char* cursor = text.c_str();
            while (true)
            {
                while (*cursor == ' ' || *cursor == '\t')
                {
                    ++cursor;
                }
                if (*cursor == '\0')
                {
                    break;
                }
                if (count >= maximum)
                {
                    return false;
                }
                char* end = nullptr;
                const float value = std::strtof(cursor, &end);
                if (end == cursor || !IsFinite(value))
                {
                    return false;
                }
                values[count++] = value;
                cursor = end;
            }
            return true;
        }

        /// <summary>去掉首尾空白。</summary>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType start = 0;
            while (start < text.size()
                   && (text[start] == ' ' || text[start] == '\t'))
            {
                ++start;
            }
            SizeType end = text.size();
            while (end > start
                   && (text[end - 1] == ' ' || text[end - 1] == '\t'))
            {
                --end;
            }
            return text.substr(start, end - start);
        }

        /// <summary>浮点是否有限。</summary>
        [[nodiscard]] static bool IsFinite(float value) noexcept
        {
            return value == value && value <= 3.402823466e+38f
                   && value >= -3.402823466e+38f;
        }
    };
}  // namespace ASL::Formats
