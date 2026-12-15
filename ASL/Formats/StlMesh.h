#pragma once

// ============================================================================
//  ASL/Formats/StlMesh.h
//  STL 三角网格（二进制与 ASCII）解析与写出
//
//  背景
//  --------------------------------------------------------------------------
//  二进制 STL：80 字节任意头、小端 32 位三角形数、每个三角形 50 字节
//  （法线 3 个 float、三个顶点各 3 个 float、2 字节属性）。
//  ASCII STL：solid / facet normal / outer loop / 三个 vertex / endloop /
//  endfacet / endsolid。本模块只处理几何与属性，不含法线重算或网格修复。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 自动识别：字节数恰为 84 + 50*数量时按二进制解析，否则按 ASCII；
//  * 二进制数量上限 100 万，头部名称取到首个 NUL 并去掉尾部空白；
//  * ASCII 每个 facet 必须恰有 3 个 vertex，关键字大小写不敏感；
//  * 所有浮点必须有限（拒绝 nan/inf）；属性仅二进制保留；
//  * 写出二进制时 80 字节头用空格补齐；ASCII 名称不得含换行。
// ============================================================================

#include "../Core/Types.h"

#include <bit>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 STL 三角形。</summary>
    struct StlTriangle final
    {
        /// <summary>法线。</summary>
        float Normal[3] = {0.0f, 0.0f, 0.0f};
        /// <summary>三个顶点。</summary>
        float Vertices[3][3] = {};
        /// <summary>属性字节（仅二进制）。</summary>
        UInt16 Attribute = 0;
    };

    /// <summary>一个 STL 网格。</summary>
    struct StlMesh final
    {
        /// <summary>头部/实体名称。</summary>
        std::string Name;
        /// <summary>三角形。</summary>
        std::vector<StlTriangle> Triangles;
    };

    /// <summary>STL 解析与写出。</summary>
    class StlCodec final
    {
    public:
        /// <summary>二进制头长度。</summary>
        static constexpr SizeType BinaryHeaderSize = 80;
        /// <summary>单个三角形字节数。</summary>
        static constexpr SizeType TriangleSize = 50;
        /// <summary>三角形数量上限。</summary>
        static constexpr SizeType MaximumTriangles = 1000000;

        /// <summary>构造 <c>StlCodec</c>：按参数初始化实例。</summary>
        StlCodec() = delete;

        /// <summary>自动识别并解析 STL。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="mesh">输出；失败时保持原值。</param>
        /// <returns>结构、数量与浮点都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        StlMesh& mesh)
        {
            if (data == nullptr || size < 8)
            {
                return false;
            }
            if (size >= BinaryHeaderSize + 4)
            {
                const UInt32 count = ReadUInt32(data + BinaryHeaderSize);
                const UInt64 expected =
                    static_cast<UInt64>(BinaryHeaderSize) + 4
                    + static_cast<UInt64>(count) * TriangleSize;
                if (count <= MaximumTriangles && expected == size)
                {
                    return ParseBinary(data, size, mesh);
                }
            }
            std::string text(reinterpret_cast<const char*>(data), size);
            return ParseAscii(text, mesh);
        }

        /// <summary>解析 ASCII STL 文本。</summary>
        /// <param name="text">文本内容。</param>
        /// <param name="mesh">输出；失败时保持原值。</param>
        /// <returns>语法与浮点都合法时返回 true。</returns>
        [[nodiscard]] static bool ParseAscii(const std::string& text,
                                             StlMesh& mesh)
        {
            std::vector<StlTriangle> triangles;
            std::string name;
            SizeType position = 0;
            bool ended = false;
            StlTriangle current;
            SizeType vertices = 0;
            bool inFacet = false;
            bool normalRead = false;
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
                if (line.empty())
                {
                    continue;
                }
                const std::string keyword = FirstWord(line);
                if (KeywordIs(keyword, "solid") && !inFacet && triangles.empty())
                {
                    name = Trim(line.substr(keyword.size()));
                    continue;
                }
                if (KeywordIs(keyword, "facet"))
                {
                    if (inFacet)
                    {
                        return false;
                    }
                    float values[3] = {};
                    const std::string rest =
                        Trim(line.substr(keyword.size()));
                    const std::string kind = FirstWord(rest);
                    if (!KeywordIs(kind, "normal")
                        || !ParseFloats(rest.substr(kind.size()), values, 3))
                    {
                        return false;
                    }
                    current = StlTriangle{};
                    for (SizeType index = 0; index < 3; ++index)
                    {
                        current.Normal[index] = values[index];
                    }
                    vertices = 0;
                    inFacet = true;
                    normalRead = true;
                    continue;
                }
                if (KeywordIs(keyword, "outer") || KeywordIs(keyword, "endloop"))
                {
                    continue;
                }
                if (KeywordIs(keyword, "vertex"))
                {
                    if (!inFacet || vertices >= 3
                        || !ParseFloats(line.substr(keyword.size()),
                                        current.Vertices[vertices], 3))
                    {
                        return false;
                    }
                    ++vertices;
                    continue;
                }
                if (KeywordIs(keyword, "endfacet"))
                {
                    if (!inFacet || vertices != 3 || !normalRead)
                    {
                        return false;
                    }
                    if (triangles.size() >= MaximumTriangles)
                    {
                        return false;
                    }
                    triangles.push_back(current);
                    inFacet = false;
                    normalRead = false;
                    continue;
                }
                if (KeywordIs(keyword, "endsolid"))
                {
                    if (inFacet)
                    {
                        return false;
                    }
                    ended = true;
                    break;
                }
                return false;
            }
            if (inFacet || !ended)
            {
                return false;
            }
            StlMesh parsed;
            parsed.Name = name;
            parsed.Triangles = std::move(triangles);
            mesh = std::move(parsed);
            return true;
        }

        /// <summary>解析二进制 STL。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="mesh">输出；失败时保持原值。</param>
        /// <returns>数量、长度与浮点都合法时返回 true。</returns>
        [[nodiscard]] static bool ParseBinary(const UInt8* data, SizeType size,
                                              StlMesh& mesh)
        {
            if (data == nullptr || size < BinaryHeaderSize + 4)
            {
                return false;
            }
            const UInt32 count = ReadUInt32(data + BinaryHeaderSize);
            if (count > MaximumTriangles
                || static_cast<UInt64>(BinaryHeaderSize) + 4
                       + static_cast<UInt64>(count) * TriangleSize
                       != size)
            {
                return false;
            }
            StlMesh parsed;
            SizeType nameLength = 0;
            while (nameLength < BinaryHeaderSize
                   && data[nameLength] != 0)
            {
                ++nameLength;
            }
            parsed.Name = Trim(std::string(
                reinterpret_cast<const char*>(data), nameLength));
            parsed.Triangles.reserve(count);
            SizeType offset = BinaryHeaderSize + 4;
            for (SizeType index = 0; index < count; ++index)
            {
                StlTriangle triangle;
                float* normal = triangle.Normal;
                for (SizeType component = 0; component < 3; ++component)
                {
                    normal[component] = ReadFloat(data + offset);
                    if (!IsFinite(normal[component]))
                    {
                        return false;
                    }
                    offset += 4;
                }
                for (SizeType vertex = 0; vertex < 3; ++vertex)
                {
                    for (SizeType component = 0; component < 3; ++component)
                    {
                        triangle.Vertices[vertex][component] =
                            ReadFloat(data + offset);
                        if (!IsFinite(triangle.Vertices[vertex][component]))
                        {
                            return false;
                        }
                        offset += 4;
                    }
                }
                triangle.Attribute = ReadUInt16(data + offset);
                offset += 2;
                parsed.Triangles.push_back(triangle);
            }
            mesh = std::move(parsed);
            return true;
        }

        /// <summary>写出二进制 STL。</summary>
        /// <param name="mesh">网格；名称最长 80 字节。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>数量、浮点与名称都合法时返回 true。</returns>
        [[nodiscard]] static bool WriteBinary(const StlMesh& mesh,
                                              std::vector<UInt8>& output)
        {
            output.clear();
            if (mesh.Triangles.size() > MaximumTriangles)
            {
                return false;
            }
            for (const StlTriangle& triangle : mesh.Triangles)
            {
                for (SizeType index = 0; index < 3; ++index)
                {
                    if (!IsFinite(triangle.Normal[index]))
                    {
                        return false;
                    }
                    for (SizeType component = 0; component < 3; ++component)
                    {
                        if (!IsFinite(triangle.Vertices[index][component]))
                        {
                            return false;
                        }
                    }
                }
            }
            output.assign(BinaryHeaderSize, ' ');
            const SizeType nameLength = mesh.Name.size() < BinaryHeaderSize
                                            ? mesh.Name.size()
                                            : BinaryHeaderSize;
            for (SizeType index = 0; index < nameLength; ++index)
            {
                output[index] = static_cast<UInt8>(mesh.Name[index]);
            }
            AppendUInt32(output,
                         static_cast<UInt32>(mesh.Triangles.size()));
            for (const StlTriangle& triangle : mesh.Triangles)
            {
                for (SizeType index = 0; index < 3; ++index)
                {
                    AppendFloat(output, triangle.Normal[index]);
                }
                for (SizeType vertex = 0; vertex < 3; ++vertex)
                {
                    for (SizeType component = 0; component < 3; ++component)
                    {
                        AppendFloat(output,
                                    triangle.Vertices[vertex][component]);
                    }
                }
                output.push_back(
                    static_cast<UInt8>(triangle.Attribute & 0xFF));
                output.push_back(
                    static_cast<UInt8>(triangle.Attribute >> 8));
            }
            return true;
        }

        /// <summary>写出 ASCII STL。</summary>
        /// <param name="mesh">网格。</param>
        /// <param name="output">输出文本（覆盖旧内容）。</param>
        /// <returns>名称与浮点都合法时返回 true。</returns>
        [[nodiscard]] static bool WriteAscii(const StlMesh& mesh,
                                             std::string& output)
        {
            output.clear();
            if (mesh.Triangles.size() > MaximumTriangles
                || mesh.Name.find('\n') != std::string::npos
                || mesh.Name.find('\r') != std::string::npos)
            {
                return false;
            }
            std::string text;
            text += "solid";
            if (!mesh.Name.empty())
            {
                text.push_back(' ');
                text += mesh.Name;
            }
            text += "\r\n";
            char buffer[96];
            for (const StlTriangle& triangle : mesh.Triangles)
            {
                if (!IsFinite(triangle.Normal[0])
                    || !IsFinite(triangle.Normal[1])
                    || !IsFinite(triangle.Normal[2]))
                {
                    return false;
                }
                std::snprintf(buffer, sizeof(buffer),
                              "  facet normal %.9g %.9g %.9g\r\n",
                              triangle.Normal[0], triangle.Normal[1],
                              triangle.Normal[2]);
                text += buffer;
                text += "    outer loop\r\n";
                for (SizeType vertex = 0; vertex < 3; ++vertex)
                {
                    for (SizeType component = 0; component < 3; ++component)
                    {
                        if (!IsFinite(triangle.Vertices[vertex][component]))
                        {
                            return false;
                        }
                    }
                    std::snprintf(buffer, sizeof(buffer),
                                  "      vertex %.9g %.9g %.9g\r\n",
                                  triangle.Vertices[vertex][0],
                                  triangle.Vertices[vertex][1],
                                  triangle.Vertices[vertex][2]);
                    text += buffer;
                }
                text += "    endloop\r\n";
                text += "  endfacet\r\n";
            }
            text += "endsolid";
            if (!mesh.Name.empty())
            {
                text.push_back(' ');
                text += mesh.Name;
            }
            text += "\r\n";
            output = std::move(text);
            return true;
        }

    private:
        /// <summary>浮点是否有限。</summary>
        [[nodiscard]] static bool IsFinite(float value) noexcept
        {
            return value == value && value <= 3.402823466e+38f
                   && value >= -3.402823466e+38f;
        }

        /// <summary>解析指定数量的浮点，要求恰好吃掉整段。</summary>
        [[nodiscard]] static bool ParseFloats(const std::string& text,
                                              float* values, SizeType count)
        {
            const char* cursor = text.c_str();
            for (SizeType index = 0; index < count; ++index)
            {
                while (*cursor == ' ' || *cursor == '\t')
                {
                    ++cursor;
                }
                char* end = nullptr;
                const float value = std::strtof(cursor, &end);
                if (end == cursor || !IsFinite(value))
                {
                    return false;
                }
                values[index] = value;
                cursor = end;
            }
            while (*cursor == ' ' || *cursor == '\t')
            {
                ++cursor;
            }
            return *cursor == '\0';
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

        /// <summary>取首个单词。</summary>
        [[nodiscard]] static std::string FirstWord(const std::string& text)
        {
            SizeType end = 0;
            while (end < text.size() && text[end] != ' ' && text[end] != '\t')
            {
                ++end;
            }
            return text.substr(0, end);
        }

        /// <summary>ASCII 关键字比较（大小写不敏感）。</summary>
        [[nodiscard]] static bool KeywordIs(const std::string& word,
                                            const char* keyword) noexcept
        {
            SizeType index = 0;
            for (; index < word.size(); ++index)
            {
                if (keyword[index] == '\0')
                {
                    return false;
                }
                char left = word[index];
                char right = keyword[index];
                if (left >= 'A' && left <= 'Z')
                {
                    left = static_cast<char>(left - 'A' + 'a');
                }
                if (right >= 'A' && right <= 'Z')
                {
                    right = static_cast<char>(right - 'A' + 'a');
                }
                if (left != right)
                {
                    return false;
                }
            }
            return keyword[index] == '\0';
        }

        /// <summary>读小端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>(data[0]
                                       | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>读小端 float。</summary>
        [[nodiscard]] static float ReadFloat(const UInt8* data) noexcept
        {
            return std::bit_cast<float>(ReadUInt32(data));
        }

        /// <summary>追加小端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 24));
        }

        /// <summary>追加小端 float。</summary>
        static void AppendFloat(std::vector<UInt8>& output, float value)
        {
            AppendUInt32(output, std::bit_cast<UInt32>(value));
        }
    };
}  // namespace ASL::Formats
