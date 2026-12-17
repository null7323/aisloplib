// ============================================================================
//  ASL/Formats/PlyMesh.h
//  PLY 网格 ASCII 读写（顶点 x/y/z + 多边形面 vertex_indices）
//
//    * 仅支持 format ascii 1.0；vertex 元素必须含 x/y/z 浮点属性；
//    * face 元素必须含 list 形式的 vertex_indices，元素数 >= 3 且索引不越界；
//    * 其它元素/属性按声明计数跳过，注释与 obj_info 忽略；
//    * 写出顶点坐标 %.9g，面以 "k i0 i1 ..." 形式输出。
// ============================================================================
#ifndef ASL_FORMATS_PLYMESH_H
#define ASL_FORMATS_PLYMESH_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <cstdio>
#include <cstdlib>

namespace ASL::Formats
{
    /// <summary>PLY 顶点。</summary>
    struct PlyVertex final
    {
        /// <summary>X 坐标。</summary>
        double X = 0.0;
        /// <summary>Y 坐标。</summary>
        double Y = 0.0;
        /// <summary>Z 坐标。</summary>
        double Z = 0.0;
    };

    /// <summary>PLY 网格。</summary>
    struct PlyMesh final
    {
        /// <summary>顶点列表。</summary>
        Collections::List<PlyVertex> Vertices;
        /// <summary>面的顶点索引列表（每个面至少 3 个）。</summary>
        Collections::List<Collections::List<Int32>> Faces;
    };

    /// <summary>PLY ASCII 读写器。</summary>
    class Ply final
    {
    public:
        /// <summary>解析 PLY ASCII 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, PlyMesh& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            PlyMesh mesh;
            SizeType pos = 0;
            bool sawPly = false, sawFormat = false, sawEnd = false, sawVertex = false, sawFace = false;
            bool faceHasList = false;
            Int32 vertexCount = -1, faceCount = -1;
            SizeType vertexProps = 0;
            SizeType xIndex = InvalidIndex, yIndex = InvalidIndex, zIndex = InvalidIndex;
            String line;
            while (NextLine(text, pos, line))
            {
                String trimmed = Trim(line);
                if (trimmed.IsEmpty()) { continue; }
                if (!sawPly)
                {
                    if (trimmed != String("ply")) { return Fail(error, "missing ply header"); }
                    sawPly = true;
                    continue;
                }
                if (!sawFormat)
                {
                    if (!trimmed.StartsWith(StringView("format "))) { return Fail(error, "missing format line"); }
                    if (!trimmed.Contains(StringView("ascii"))) { return Fail(error, "binary PLY unsupported"); }
                    sawFormat = true;
                    continue;
                }
                if (trimmed == String("end_header")) { sawEnd = true; break; }
                if (trimmed.StartsWith(StringView("comment")) ||
                    trimmed.StartsWith(StringView("obj_info"))) { continue; }
                if (trimmed.StartsWith(StringView("element ")))
                {
                    Collections::List<String> parts;
                    Split(trimmed, ' ', parts);
                    if (parts.Count() != 3) { return Fail(error, "invalid element line"); }
                    Int32 count = 0;
                    if (!ParseInt(StringView(parts[2]), count) || count < 0)
                    {
                        return Fail(error, "invalid element count");
                    }
                    if (parts[1] == String("vertex"))
                    {
                        sawVertex = true; vertexCount = count; vertexProps = 0;
                    }
                    else if (parts[1] == String("face"))
                    {
                        sawFace = true; faceCount = count;
                    }
                }
                else if (trimmed.StartsWith(StringView("property ")))
                {
                    Collections::List<String> parts;
                    Split(trimmed, ' ', parts);
                    if (parts.Count() < 3) { return Fail(error, "invalid property line"); }
                    if (parts[1] == String("list"))
                    {
                        if (parts.Count() != 5) { return Fail(error, "invalid list property"); }
                        if (sawFace && parts[4] == String("vertex_indices"))
                        {
                            faceHasList = true;
                        }
                    }
                    else if (sawVertex && !sawFace)
                    {
                        if (parts[2] == String("x")) { xIndex = vertexProps; }
                        else if (parts[2] == String("y")) { yIndex = vertexProps; }
                        else if (parts[2] == String("z")) { zIndex = vertexProps; }
                        ++vertexProps;
                    }
                }
                else
                {
                    return Fail(error, "unknown header directive");
                }
            }
            if (!sawPly || !sawFormat || !sawEnd) { return Fail(error, "incomplete header"); }
            if (!sawVertex || vertexCount < 0) { return Fail(error, "missing vertex element"); }
            if (xIndex == InvalidIndex || yIndex == InvalidIndex || zIndex == InvalidIndex)
            {
                return Fail(error, "vertex requires x/y/z properties");
            }
            if (sawFace && (faceCount < 0 || !faceHasList))
            {
                return Fail(error, "face requires vertex_indices list");
            }
            if (!sawFace) { faceCount = 0; }
            for (Int32 i = 0; i < vertexCount; ++i)
            {
                if (!NextLine(text, pos, line)) { return Fail(error, "not enough vertices"); }
                Collections::List<String> parts;
                Split(Trim(line), ' ', parts);
                if (parts.Count() != vertexProps) { return Fail(error, "vertex property count mismatch"); }
                PlyVertex vertex;
                if (!ParseDouble(StringView(parts[xIndex]), vertex.X) ||
                    !ParseDouble(StringView(parts[yIndex]), vertex.Y) ||
                    !ParseDouble(StringView(parts[zIndex]), vertex.Z))
                {
                    return Fail(error, "invalid vertex coordinate");
                }
                mesh.Vertices.PushBack(vertex);
            }
            for (Int32 i = 0; i < faceCount; ++i)
            {
                if (!NextLine(text, pos, line)) { return Fail(error, "not enough faces"); }
                Collections::List<String> parts;
                Split(Trim(line), ' ', parts);
                if (parts.IsEmpty()) { return Fail(error, "empty face line"); }
                Int32 count = 0;
                if (!ParseInt(StringView(parts[0]), count) || count < 3 ||
                    static_cast<SizeType>(count) + 1 != parts.Count())
                {
                    return Fail(error, "invalid face vertex count");
                }
                Collections::List<Int32> face;
                for (Int32 k = 0; k < count; ++k)
                {
                    Int32 index = 0;
                    if (!ParseInt(StringView(parts[static_cast<SizeType>(k) + 1]), index) ||
                        index < 0 || index >= vertexCount)
                    {
                        return Fail(error, "face index out of range");
                    }
                    face.PushBack(index);
                }
                mesh.Faces.PushBack(std::move(face));
            }
            while (NextLine(text, pos, line))
            {
                if (!Trim(line).IsEmpty()) { return Fail(error, "trailing content after data"); }
            }
            output = std::move(mesh);
            return true;
        }

        /// <summary>写出 PLY ASCII 文本。</summary>
        /// <param name="mesh">网格。</param>
        /// <returns>PLY 文本；面索引非法时返回空串。</returns>
        [[nodiscard]] static String Write(const PlyMesh& mesh)
        {
            for (const auto& face : mesh.Faces)
            {
                if (face.Count() < 3) { return String(); }
                for (Int32 index : face)
                {
                    if (index < 0 || static_cast<SizeType>(index) >= mesh.Vertices.Count())
                    {
                        return String();
                    }
                }
            }
            String out("ply\nformat ascii 1.0\nelement vertex ");
            AppendInt(out, static_cast<Int32>(mesh.Vertices.Count()));
            out.Append(String("\nproperty float x\nproperty float y\nproperty float z\n"
                              "element face "));
            AppendInt(out, static_cast<Int32>(mesh.Faces.Count()));
            out.Append(String("\nproperty list uchar int vertex_indices\nend_header\n"));
            for (const PlyVertex& vertex : mesh.Vertices)
            {
                AppendDouble(out, vertex.X); out.PushBack(' ');
                AppendDouble(out, vertex.Y); out.PushBack(' ');
                AppendDouble(out, vertex.Z); out.PushBack('\n');
            }
            for (const auto& face : mesh.Faces)
            {
                AppendInt(out, static_cast<Int32>(face.Count()));
                for (Int32 index : face)
                {
                    out.PushBack(' ');
                    AppendInt(out, index);
                }
                out.PushBack('\n');
            }
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool NextLine(StringView text, SizeType& pos, String& line)
        {
            if (pos >= text.Length()) { return false; }
            SizeType end = pos;
            while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
            line = String(text.Data() + pos, end - pos);
            if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                text[end + 1] == '\n') { pos = end + 2; }
            else if (end < text.Length()) { pos = end + 1; }
            else { pos = text.Length(); }
            return true;
        }

        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType left = 0, right = text.Length();
            while (left < right && (text[left] == ' ' || text[left] == '\t')) { ++left; }
            while (right > left && (text[right - 1] == ' ' || text[right - 1] == '\t')) { --right; }
            return String(text.Data() + left, right - left);
        }

        static void Split(const String& text, char separator, Collections::List<String>& out)
        {
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != separator) { ++end; }
                if (end > start || start < text.Length())
                {
                    out.PushBack(String(text.Data() + start, end - start));
                }
                if (end >= text.Length()) { break; }
                start = end + 1;
            }
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& value)
        {
            if (text.IsEmpty() || text.Length() > 10) { return false; }
            SizeType index = 0;
            bool negative = false;
            if (text[0] == '-') { negative = true; index = 1; }
            if (index >= text.Length()) { return false; }
            Int64 result = 0;
            for (; index < text.Length(); ++index)
            {
                if (text[index] < '0' || text[index] > '9') { return false; }
                result = result * 10 + (text[index] - '0');
            }
            value = static_cast<Int32>(negative ? -result : result);
            return true;
        }

        [[nodiscard]] static bool ParseDouble(StringView text, double& value)
        {
            if (text.IsEmpty() || text.Length() > 63) { return false; }
            char buffer[64];
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (!((ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == '+' ||
                      ch == 'e' || ch == 'E')) { return false; }
                buffer[i] = ch;
            }
            buffer[text.Length()] = '\0';
            char* end = nullptr;
            const double parsed = std::strtod(buffer, &end);
            if (end != buffer + text.Length()) { return false; }
            value = parsed;
            return true;
        }

        static void AppendInt(String& out, Int32 value)
        {
            char buffer[16]; int len = 0;
            const bool negative = value < 32 ? false : false;
            (void)negative;
            unsigned int number = static_cast<unsigned int>(value);
            if (number == 0) { buffer[len++] = '0'; }
            while (number > 0) { buffer[len++] = static_cast<char>('0' + number % 10); number /= 10; }
            while (len > 0) { out.PushBack(buffer[--len]); }
        }

        static void AppendDouble(String& out, double value)
        {
            char buffer[48];
            std::snprintf(buffer, sizeof(buffer), "%.9g", value);
            out.Append(String(buffer));
        }
    };
}  // namespace ASL::Formats
#endif
