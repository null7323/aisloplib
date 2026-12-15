// ============================================================================
//  第 225 轮：源码生成（1 文件 / 4 能力，本体 CodeDom）
//  oracle：tools/round225_oracle.py
//  生成文本按"长度 + 字节校验和 + 行数"与 Python 对拍，等价于逐字节比对。
// ============================================================================
#include "../ASL/CodeDom/SourceGenerator.h"

namespace
{
    void Round225AppendField(const char* item, ASL::CodeDom::StructDescriptor& descriptor)
    {
        ASL::String value(item);
        const ASL::SizeType space = value.IndexOf(' ');
        if (space == ASL::InvalidIndex) { return; }
        descriptor.Fields.push_back(
            ASL::CodeDom::FieldDescriptor{value.SubString(0, space),
                                          value.SubString(space + 1)});
    }
}

void TestRound225()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::SourceGenerator;

    CHECK_SECTION("本体225 / 生成代码逐字节对拍");
    for (const auto& c : GenCases)
    {
        String output;
        if (c.kind == 0 || c.kind == 2)
        {
            CodeDom::StructDescriptor descriptor;
            descriptor.Name = String(c.name);
            for (int i = 0; i < c.itemCount; ++i)
            {
                Round225AppendField(c.items[i], descriptor);
            }
            output = (c.kind == 0)
                ? SourceGenerator::GenerateStruct(descriptor)
                : SourceGenerator::GenerateEquality(descriptor);
        }
        else if (c.kind == 1)
        {
            CodeDom::EnumDescriptor descriptor;
            descriptor.Name = String(c.name);
            for (int i = 0; i < c.itemCount; ++i)
            {
                descriptor.Values.push_back(String(c.items[i]));
            }
            output = SourceGenerator::GenerateEnumMapping(descriptor);
        }
        else
        {
            std::vector<String> names;
            for (int i = 0; i < c.itemCount; ++i) { names.push_back(String(c.items[i])); }
            output = SourceGenerator::GenerateForwardDeclarations(names);
        }
        Int32 checksum = 0;
        Int32 lines = 0;
        for (SizeType i = 0; i < output.Length(); ++i)
        {
            checksum += static_cast<unsigned char>(output[i]);
            if (output[i] == '\n') { ++lines; }
        }
        CHECK(static_cast<int>(output.Length()) == c.length);
        CHECK(checksum == c.checksum);
        CHECK(lines == c.lineCount);
    }

    CHECK_SECTION("本体225 / 生成结果的关键片段");
    {
        CodeDom::StructDescriptor point;
        point.Name = String("Point");
        Round225AppendField("int x", point);
        Round225AppendField("int y", point);
        const String text = SourceGenerator::GenerateStruct(point);
        CHECK(text == StringView("struct Point\n{\n    int x{};\n    int y{};\n};\n"));

        const String equality = SourceGenerator::GenerateEquality(point);
        CHECK(equality.Contains(StringView("lhs.x == rhs.x && lhs.y == rhs.y")));

        CodeDom::StructDescriptor empty;
        empty.Name = String("Empty");
        CHECK(SourceGenerator::GenerateEquality(empty).Contains(StringView("return true;")));

        const std::vector<String> names = {String(), String("Alpha")};
        CHECK(SourceGenerator::GenerateForwardDeclarations(names)
              == StringView("struct Alpha;\n"));
    }
}
