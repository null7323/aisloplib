// ============================================================================
//  第 359 批：STL / OBJ / ELF（3 文件 / 11 能力）
//  oracle：STL 用逐字节拼出的二进制三角形与标准 ASCII solid；OBJ 用
//  含 v/vt/vn、负索引与多分组的文本；ELF 用手工 ELF64 节表/符号表与
//  ELF32 大端头。
// ============================================================================
#include "../ASL/Formats/StlMesh.h"
#include "../ASL/Formats/ObjModel.h"
#include "../ASL/Formats/ElfFile.h"

#include <bit>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

static void TestRound359()
{
    using ASL::SizeType;
    using ASL::Formats::StlCodec;
    using ASL::Formats::StlMesh;
    using ASL::Formats::StlTriangle;
    using ASL::Formats::ObjCodec;
    using ASL::Formats::ObjModel;
    using ASL::Formats::ElfCodec;
    using ASL::Formats::ElfFile;

    CHECK_SECTION("本体359 / STL 二进制手工三角形");
    {
        const auto appendFloat = [](std::vector<UInt8>& out, float value)
        {
            const UInt32 bits = std::bit_cast<UInt32>(value);
            out.push_back(static_cast<UInt8>(bits & 0xFF));
            out.push_back(static_cast<UInt8>((bits >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((bits >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(bits >> 24));
        };
        std::vector<UInt8> file(80, ' ');
        const std::string name = "binary test";
        for (SizeType index = 0; index < name.size(); ++index)
        {
            file[index] = static_cast<UInt8>(name[index]);
        }
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        appendUInt32(file, 1);
        appendFloat(file, 0.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 1.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 1.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 0.0f);
        appendFloat(file, 1.0f);
        appendFloat(file, 0.0f);
        file.push_back(0x34);
        file.push_back(0x12);
        CHECK(file.size() == 134);

        StlMesh mesh;
        CHECK(StlCodec::Parse(file.data(), file.size(), mesh));
        CHECK(mesh.Name == "binary test");
        CHECK(mesh.Triangles.size() == 1);
        CHECK(mesh.Triangles[0].Normal[2] == 1.0f);
        CHECK(mesh.Triangles[0].Vertices[1][0] == 1.0f);
        CHECK(mesh.Triangles[0].Vertices[2][1] == 1.0f);
        CHECK(mesh.Triangles[0].Attribute == 0x1234);

        std::vector<UInt8> written;
        CHECK(StlCodec::WriteBinary(mesh, written));
        CHECK(written == file);
    }

    CHECK_SECTION("本体359 / STL ASCII 与格式化");
    {
        const std::string text =
            "solid ascii\r\n"
            "  facet normal 0 0 1\r\n"
            "    outer loop\r\n"
            "      vertex 0 0 0\r\n"
            "      vertex 2 0 0\r\n"
            "      vertex 0 2 0\r\n"
            "    endloop\r\n"
            "  endfacet\r\n"
            "endsolid ascii\r\n";
        StlMesh mesh;
        CHECK(StlCodec::ParseAscii(text, mesh));
        CHECK(mesh.Name == "ascii");
        CHECK(mesh.Triangles.size() == 1);
        CHECK(mesh.Triangles[0].Vertices[1][0] == 2.0f);
        CHECK(mesh.Triangles[0].Vertices[2][1] == 2.0f);

        std::string formatted;
        CHECK(StlCodec::WriteAscii(mesh, formatted));
        StlMesh again;
        CHECK(StlCodec::ParseAscii(formatted, again));
        CHECK(again.Triangles.size() == 1);
        CHECK(again.Triangles[0].Vertices[1][0] == 2.0f);

        StlMesh empty;
        empty.Name = "empty";
        CHECK(StlCodec::WriteAscii(empty, formatted));
        StlMesh parsedEmpty;
        CHECK(StlCodec::ParseAscii(formatted, parsedEmpty));
        CHECK(parsedEmpty.Triangles.empty());
        CHECK(parsedEmpty.Name == "empty");

        const std::string upper =
            "SOLID up\n"
            "FACET NORMAL 0 0 1\n"
            "VERTEX 0 0 0\n"
            "VERTEX 1 0 0\n"
            "VERTEX 0 1 0\n"
            "ENDFACET\n"
            "ENDSOLID up\n";
        CHECK(StlCodec::ParseAscii(upper, again));
        CHECK(again.Triangles.size() == 1);
    }

    CHECK_SECTION("本体359 / STL 非法输入");
    {
        StlMesh mesh;
        const char* invalid[] = {
            "solid x\nfacet normal 0 0 1\nvertex 0 0 0\nvertex 1 0 0\n"
            "endfacet\nendsolid x\n",
            "solid x\nfacet normal 0 0 1\nvertex 0 0 0\nvertex 1 0 0\n"
            "vertex 0 1 0\nendsolid x\n",
            "solid x\nfacet normal 0 0 1\nvertex a 0 0\nvertex 1 0 0\n"
            "vertex 0 1 0\nendfacet\nendsolid x\n",
            "solid x\nfacet normal nan 0 1\nvertex 0 0 0\nvertex 1 0 0\n"
            "vertex 0 1 0\nendfacet\nendsolid x\n",
            "solid x\nbogus\nendsolid x\n",
            "facet normal 0 0 1\nvertex 0 0 0\nvertex 1 0 0\n"
            "vertex 0 1 0\nendfacet\n"};
        for (const char* text : invalid)
        {
            CHECK(!StlCodec::ParseAscii(text, mesh));
        }

        std::vector<UInt8> truncated(133, 0);
        CHECK(!StlCodec::ParseBinary(truncated.data(), truncated.size(),
                                     mesh));
        std::vector<UInt8> huge(84, 0);
        huge[80] = 0x41;
        huge[81] = 0x42;
        huge[82] = 0x0F;
        CHECK(!StlCodec::ParseBinary(huge.data(), huge.size(), mesh));

        StlTriangle triangle;
        StlMesh invalidMesh;
        triangle.Normal[0] = std::numeric_limits<float>::infinity();
        invalidMesh.Triangles.push_back(triangle);
        std::vector<UInt8> bytes;
        CHECK(!StlCodec::WriteBinary(invalidMesh, bytes));
        std::string text;
        invalidMesh.Name = "bad\nname";
        invalidMesh.Triangles.clear();
        CHECK(!StlCodec::WriteAscii(invalidMesh, text));
    }

    CHECK_SECTION("本体359 / OBJ 解析与分组");
    {
        const std::string text =
            "# comment\n"
            "mtllib scene.mtl\n"
            "v 0 0 0\n"
            "v 1 0 0\n"
            "v 0 1 0\n"
            "v 1 1 0\n"
            "vt 0 0\n"
            "vt 1 0\n"
            "vt 1 1\n"
            "vn 0 0 1\n"
            "g first\n"
            "usemtl mat\n"
            "f 1/1/1 2/2/1 4/3/1\n"
            "f 1 2 3\n"
            "g second\n"
            "o child\n"
            "f -4 -2 -1\n";
        ObjModel model;
        CHECK(ObjCodec::Parse(text, model));
        CHECK(model.Vertices.size() == 4);
        CHECK(model.TexCoords.size() == 3);
        CHECK(model.Normals.size() == 1);
        CHECK(model.Groups.size() == 3);
        CHECK(model.Groups[0].Name == "first");
        CHECK(model.Groups[0].Faces.size() == 2);
        CHECK(model.Groups[1].Name == "second");
        CHECK(model.Groups[1].Faces.empty());
        CHECK(model.Groups[2].Name == "child");
        CHECK(model.Groups[2].Faces.size() == 1);
        const auto& firstFace = model.Groups[0].Faces[0];
        CHECK(firstFace.Corners.size() == 3);
        CHECK(firstFace.Corners[0].Vertex == 0);
        CHECK(firstFace.Corners[0].TexCoord == 0);
        CHECK(firstFace.Corners[0].Normal == 0);
        CHECK(firstFace.Corners[2].Vertex == 3);
        const auto& plainFace = model.Groups[0].Faces[1];
        CHECK(plainFace.Corners[1].TexCoord == -1);
        CHECK(plainFace.Corners[1].Normal == -1);
        const auto& negativeFace = model.Groups[2].Faces[0];
        CHECK(negativeFace.Corners[0].Vertex == 0);
        CHECK(negativeFace.Corners[1].Vertex == 2);
        CHECK(negativeFace.Corners[2].Vertex == 3);

        std::string formatted;
        CHECK(ObjCodec::Format(model, formatted));
        ObjModel again;
        CHECK(ObjCodec::Parse(formatted, again));
        CHECK(again.Vertices.size() == 4);
        CHECK(again.Groups.size() == 3);
        CHECK(again.Groups[0].Faces.size() == 2);
        CHECK(again.Groups[2].Faces[0].Corners[2].Vertex == 3);
    }

    CHECK_SECTION("本体359 / OBJ 非法输入");
    {
        ObjModel model;
        const char* invalid[] = {
            "v 1 2\n",
            "v 1 2 3 4 5\n",
            "vt\n",
            "vn 0 0\n",
            "v 0 0 0\nf 1 2\n",
            "v 0 0 0\nf 0 1 2\n",
            "v 0 0 0\nf 1 2 9\n",
            "v 0 0 0\nf -2 -1 1\n",
            "v nan 0 0\n",
            "v 0 0 0\nbogus command\n"};
        for (const char* text : invalid)
        {
            CHECK(!ObjCodec::Parse(text, model));
        }
        CHECK(ObjCodec::Parse("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n",
                              model));

        std::string formatted;
        ObjModel output;
        output.Groups.push_back({});
        output.Groups[0].Faces.push_back({{{0, -1, -1},
                                           {1, -1, -1}}});
        CHECK(!ObjCodec::Format(output, formatted));
        output.Groups[0].Faces[0].Corners.push_back({2, -1, -1});
        output.Vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
        CHECK(ObjCodec::Format(output, formatted));
        output.Groups[0].Faces[0].Corners[0].Vertex = -1;
        CHECK(!ObjCodec::Format(output, formatted));
        output.Groups[0].Faces[0].Corners[0].Vertex = 0;
        output.Groups[0].Faces[0].Corners[0].TexCoord = 0;
        CHECK(!ObjCodec::Format(output, formatted));
        output.Groups[0].Faces[0].Corners[0].TexCoord = -1;
        output.Groups[0].Name = "bad\nname";
        CHECK(!ObjCodec::Format(output, formatted));
    }

    CHECK_SECTION("本体359 / ELF64 节表与符号表");
    {
        const auto writeUInt16 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt16 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>(value >> 8);
        };
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        const auto writeUInt64 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt64 value)
        {
            for (SizeType index = 0; index < 8; ++index)
            {
                out[offset + index] =
                    static_cast<UInt8>((value >> (index * 8)) & 0xFF);
            }
        };
        std::vector<UInt8> file(376, 0);
        file[0] = 0x7F;
        file[1] = 'E';
        file[2] = 'L';
        file[3] = 'F';
        file[4] = 2;
        file[5] = 1;
        file[6] = 1;
        writeUInt16(file, 16, 2);
        writeUInt16(file, 18, 62);
        writeUInt32(file, 20, 1);
        writeUInt64(file, 24, 0x401000);
        writeUInt64(file, 40, 120);
        writeUInt16(file, 52, 64);
        writeUInt16(file, 54, 56);
        writeUInt16(file, 58, 64);
        writeUInt16(file, 60, 4);
        writeUInt16(file, 62, 1);
        const std::string shstrtab = std::string("\0.shstrtab\0.strtab\0.symtab\0", 27);
        for (SizeType index = 0; index < shstrtab.size(); ++index)
        {
            file[64 + index] = static_cast<UInt8>(shstrtab[index]);
        }
        const std::string strtab = std::string("\0foo\0", 5);
        for (SizeType index = 0; index < strtab.size(); ++index)
        {
            file[91 + index] = static_cast<UInt8>(strtab[index]);
        }
        writeUInt32(file, 96, 1);
        file[100] = 0x12;
        writeUInt64(file, 104, 0x401000);
        writeUInt64(file, 112, 4);
        const SizeType sht = 120;
        writeUInt32(file, sht + 64, 1);
        writeUInt32(file, sht + 64 + 4, 3);
        writeUInt64(file, sht + 64 + 24, 64);
        writeUInt64(file, sht + 64 + 32, 27);
        writeUInt64(file, sht + 64 + 48, 1);
        writeUInt32(file, sht + 128, 11);
        writeUInt32(file, sht + 128 + 4, 3);
        writeUInt64(file, sht + 128 + 24, 91);
        writeUInt64(file, sht + 128 + 32, 5);
        writeUInt64(file, sht + 128 + 48, 1);
        writeUInt32(file, sht + 192, 19);
        writeUInt32(file, sht + 192 + 4, 2);
        writeUInt64(file, sht + 192 + 24, 96);
        writeUInt64(file, sht + 192 + 32, 24);
        writeUInt32(file, sht + 192 + 40, 2);
        writeUInt32(file, sht + 192 + 44, 1);
        writeUInt64(file, sht + 192 + 48, 8);
        writeUInt64(file, sht + 192 + 56, 24);

        ElfFile parsed;
        CHECK(ElfCodec::Parse(file.data(), file.size(), parsed));
        CHECK(parsed.Is64 && !parsed.BigEndian);
        CHECK(parsed.Type == 2 && parsed.Machine == 62);
        CHECK(parsed.Entry == 0x401000);
        CHECK(parsed.Sections.size() == 4);
        CHECK(parsed.Sections[1].Name == ".shstrtab");
        CHECK(parsed.Sections[2].Name == ".strtab");
        CHECK(parsed.Sections[3].Name == ".symtab");
        CHECK(parsed.Sections[3].Link == 2);
        CHECK(parsed.Symbols.size() == 1);
        CHECK(parsed.Symbols[0].Name == "foo");
        CHECK(parsed.Symbols[0].Value == 0x401000);
        CHECK(parsed.Symbols[0].Size == 4);
        CHECK(parsed.Symbols[0].Info == 0x12);
    }

    CHECK_SECTION("本体359 / ELF32 大端头与小端节表");
    {
        const auto writeUInt16Be = [](std::vector<UInt8>& out, SizeType offset,
                                      UInt16 value)
        {
            out[offset] = static_cast<UInt8>(value >> 8);
            out[offset + 1] = static_cast<UInt8>(value & 0xFF);
        };
        const auto writeUInt32Be = [](std::vector<UInt8>& out, SizeType offset,
                                      UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value >> 24);
            out[offset + 1] = static_cast<UInt8>(value >> 16);
            out[offset + 2] = static_cast<UInt8>(value >> 8);
            out[offset + 3] = static_cast<UInt8>(value & 0xFF);
        };
        std::vector<UInt8> header(52, 0);
        header[0] = 0x7F;
        header[1] = 'E';
        header[2] = 'L';
        header[3] = 'F';
        header[4] = 1;
        header[5] = 2;
        header[6] = 1;
        writeUInt16Be(header, 16, 2);
        writeUInt16Be(header, 18, 8);
        writeUInt32Be(header, 20, 1);
        writeUInt32Be(header, 24, 0x00400000);
        writeUInt16Be(header, 40, 52);
        writeUInt16Be(header, 42, 32);
        writeUInt16Be(header, 46, 40);
        ElfFile parsed;
        CHECK(ElfCodec::Parse(header.data(), header.size(), parsed));
        CHECK(!parsed.Is64 && parsed.BigEndian);
        CHECK(parsed.Type == 2 && parsed.Machine == 8);
        CHECK(parsed.Entry == 0x00400000);
        CHECK(parsed.Sections.empty());
        CHECK(parsed.Symbols.empty());

        std::vector<UInt8> little(144, 0);
        little[0] = 0x7F;
        little[1] = 'E';
        little[2] = 'L';
        little[3] = 'F';
        little[4] = 1;
        little[5] = 1;
        little[6] = 1;
        const auto writeUInt16Le = [](std::vector<UInt8>& out, SizeType offset,
                                      UInt16 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>(value >> 8);
        };
        const auto writeUInt32Le = [](std::vector<UInt8>& out, SizeType offset,
                                      UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        writeUInt16Le(little, 16, 1);
        writeUInt16Le(little, 18, 3);
        writeUInt32Le(little, 20, 1);
        writeUInt32Le(little, 32, 64);
        writeUInt16Le(little, 40, 52);
        writeUInt16Le(little, 46, 40);
        writeUInt16Le(little, 48, 2);
        writeUInt16Le(little, 50, 1);
        const std::string names = std::string("\0.shstrtab\0", 12);
        for (SizeType index = 0; index < names.size(); ++index)
        {
            little[52 + index] = static_cast<UInt8>(names[index]);
        }
        writeUInt32Le(little, 64 + 40, 1);
        writeUInt32Le(little, 64 + 40 + 4, 3);
        writeUInt32Le(little, 64 + 40 + 16, 52);
        writeUInt32Le(little, 64 + 40 + 20, 12);
        writeUInt32Le(little, 64 + 40 + 32, 1);
        CHECK(ElfCodec::Parse(little.data(), little.size(), parsed));
        CHECK(!parsed.Is64 && !parsed.BigEndian);
        CHECK(parsed.Sections.size() == 2);
        CHECK(parsed.Sections[1].Name == ".shstrtab");
    }

    CHECK_SECTION("本体359 / ELF 非法输入");
    {
        const auto writeUInt16 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt16 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>(value >> 8);
        };
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        const auto writeUInt64 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt64 value)
        {
            for (SizeType index = 0; index < 8; ++index)
            {
                out[offset + index] =
                    static_cast<UInt8>((value >> (index * 8)) & 0xFF);
            }
        };
        std::vector<UInt8> good(376, 0);
        good[0] = 0x7F;
        good[1] = 'E';
        good[2] = 'L';
        good[3] = 'F';
        good[4] = 2;
        good[5] = 1;
        good[6] = 1;
        writeUInt16(good, 16, 2);
        writeUInt16(good, 18, 62);
        writeUInt32(good, 20, 1);
        writeUInt64(good, 40, 120);
        writeUInt16(good, 52, 64);
        writeUInt16(good, 58, 64);
        writeUInt16(good, 60, 4);
        writeUInt16(good, 62, 1);
        const std::string shstrtab =
            std::string("\0.shstrtab\0.strtab\0.symtab\0", 27);
        for (SizeType index = 0; index < shstrtab.size(); ++index)
        {
            good[64 + index] = static_cast<UInt8>(shstrtab[index]);
        }
        const std::string strtab = std::string("\0foo\0", 5);
        for (SizeType index = 0; index < strtab.size(); ++index)
        {
            good[91 + index] = static_cast<UInt8>(strtab[index]);
        }
        writeUInt64(good, 104, 0x401000);
        writeUInt64(good, 112, 4);
        const SizeType sht = 120;
        writeUInt32(good, sht + 64, 1);
        writeUInt32(good, sht + 64 + 4, 3);
        writeUInt64(good, sht + 64 + 24, 64);
        writeUInt64(good, sht + 64 + 32, 27);
        writeUInt64(good, sht + 64 + 48, 1);
        writeUInt32(good, sht + 128, 11);
        writeUInt32(good, sht + 128 + 4, 3);
        writeUInt64(good, sht + 128 + 24, 91);
        writeUInt64(good, sht + 128 + 32, 5);
        writeUInt32(good, sht + 192, 19);
        writeUInt32(good, sht + 192 + 4, 2);
        writeUInt64(good, sht + 192 + 24, 96);
        writeUInt64(good, sht + 192 + 32, 24);
        writeUInt32(good, sht + 192 + 40, 2);
        writeUInt32(good, sht + 192 + 44, 1);
        writeUInt64(good, sht + 192 + 48, 8);
        writeUInt64(good, sht + 192 + 56, 24);
        writeUInt32(good, 96, 1);
        good[100] = 0x12;

        ElfFile parsed;
        CHECK(!ElfCodec::Parse(nullptr, 64, parsed));
        CHECK(!ElfCodec::Parse(good.data(), 51, parsed));
        std::vector<UInt8> bad = good;
        bad[0] = 0;
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        bad[4] = 3;
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        bad[5] = 3;
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        bad[6] = 2;
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt32(bad, 20, 0);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt16(bad, 52, 40);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt64(bad, 40, 1000);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt16(bad, 62, 4);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt64(bad, sht + 64 + 24, 370);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt32(bad, sht + 64, 1000);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt32(bad, sht + 192 + 40, 9);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt64(bad, sht + 192 + 56, 10);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt64(bad, sht + 192 + 32, 23);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
        bad = good;
        writeUInt32(bad, 96, 100);
        CHECK(!ElfCodec::Parse(bad.data(), bad.size(), parsed));
    }
}
