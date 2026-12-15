// ============================================================================
//  第 242 轮：参数结构体镜像生成（1 文件 / 2 生成器，本体 CodeDom）
//  oracle：tools/round242_oracle.py
//  生成文本用 FNV-1a 做位置敏感校验；另断言关键片段（alignas / offsetof）。
// ============================================================================
#include "../ASL/CodeDom/ParameterStructGenerator.h"

void TestRound242()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::ParameterStructGenerator;
    using CodeDom::StructMember;
    using Graphics::Compute::ShaderLayout;

    CHECK_SECTION("本体242 / 镜像结构体逐字节对拍");
    for (const auto& c : MirrorCases)
    {
        StructMember members[6];
        for (int i = 0; i < c.count; ++i)
        {
            members[i].Type = static_cast<Graphics::Compute::ParameterType>(c.types[i]);
            members[i].Name = String(c.names[i]);
        }
        const String text = ParameterStructGenerator::GenerateCppMirror(
            static_cast<ShaderLayout>(c.layout), StringView(c.name),
            members, static_cast<SizeType>(c.count));
        Int32 checksum = 0;
        UInt64 hash = 14695981039346656037ull;
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            checksum += static_cast<unsigned char>(text[i]);
            hash ^= static_cast<unsigned char>(text[i]);
            hash *= 1099511628211ull;
        }
        CHECK(static_cast<int>(text.Length()) == c.length);
        CHECK(checksum == c.checksum);
        CHECK(static_cast<UInt32>(hash) == static_cast<UInt32>(c.hash));
    }

    CHECK_SECTION("本体242 / 关键片段与偏移报告");
    {
        const StructMember members[2] = {
            {Graphics::Compute::ParameterType::Float, String("exposure")},
            {Graphics::Compute::ParameterType::Vec3, String("origin")}};
        const String mirror = ParameterStructGenerator::GenerateCppMirror(
            ShaderLayout::Std140, StringView("Params"), members, 2);
        CHECK(mirror.StartsWith(StringView("struct Params\n{\n")));
        CHECK(mirror.Contains(StringView("alignas(16) float origin[3];")));
        CHECK(mirror.Contains(StringView("static_assert(offsetof(Params, exposure) == 0")));
        CHECK(mirror.Contains(StringView("static_assert(offsetof(Params, origin) == 16")));
        CHECK(mirror.Contains(StringView("static_assert(sizeof(Params) == 32")));

        const String report = ParameterStructGenerator::GenerateOffsetReport(
            ShaderLayout::Std140, StringView("Params"), members, 2);
        CHECK(report == StringView(
            "Params: 32 bytes (layout std140)\n"
            "  exposure: offset 0, size 4, align 4\n"
            "  origin: offset 16, size 12, align 16\n"));

        // 空结构体也应合法
        const String empty = ParameterStructGenerator::GenerateCppMirror(
            ShaderLayout::Std140, StringView(), nullptr, 0);
        CHECK(empty.StartsWith(StringView("struct Params\n")));
        CHECK(empty.Contains(StringView("static_assert(sizeof(Params) == 0")));
    }
}
