// ============================================================================
//  第 257 轮：着色器结构体生成（1 文件 / 3 能力，本体 CodeDom）
//  oracle：tools/round257_oracle.py
//  与 ParameterStructGenerator 共用 ParameterLayout 规则，避免两端错位。
// ============================================================================
#include "../ASL/CodeDom/StructuredBufferGenerator.h"

void TestRound257()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::StructuredBufferGenerator;
    using CodeDom::StructuredBufferLanguage;
    using CodeDom::StructMember;
    using Graphics::Compute::ShaderLayout;

    CHECK_SECTION("本体257 / 源码逐字节对拍");
    for (const auto& c : Sb257Cases)
    {
        StructMember members[6];
        for (int i = 0; i < c.count; ++i)
        {
            members[i].Type = static_cast<Graphics::Compute::ParameterType>(c.types[i]);
            members[i].Name = String(c.names[i]);
        }
        const String text = StructuredBufferGenerator::Generate(
            static_cast<StructuredBufferLanguage>(c.language),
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

    CHECK_SECTION("本体257 / 三语言关键字与 padding");
    {
        const StructMember members[2] = {
            {Graphics::Compute::ParameterType::Float, String("exposure")},
            {Graphics::Compute::ParameterType::Vec3, String("origin")}};
        const String hlsl = StructuredBufferGenerator::Generate(
            StructuredBufferLanguage::Hlsl, ShaderLayout::Std140,
            StringView("Frame"), members, 2);
        CHECK(hlsl.StartsWith(StringView("cbuffer Frame\n{\n")));
        CHECK(hlsl.Contains(StringView("float _pad0[3];")));
        CHECK(hlsl.Contains(StringView("float3 origin;")));
        CHECK(hlsl.EndsWith(StringView("};\n")));

        const String glsl = StructuredBufferGenerator::Generate(
            StructuredBufferLanguage::Glsl, ShaderLayout::Std430,
            StringView("Block"), members, 2);
        CHECK(glsl.StartsWith(StringView("layout(std430) uniform Block\n{\n")));

        const String wgsl = StructuredBufferGenerator::Generate(
            StructuredBufferLanguage::Wgsl, ShaderLayout::Wgsl,
            StringView("Params"), members, 2);
        CHECK(wgsl.StartsWith(StringView("struct Params {\n")));
        CHECK(wgsl.Contains(StringView("_pad0: array<f32, 3>,")));
        CHECK(wgsl.Contains(StringView("origin: vec3<f32>,")));

        // 空成员表也生成合法声明
        const String empty = StructuredBufferGenerator::Generate(
            StructuredBufferLanguage::Hlsl, ShaderLayout::Std140,
            StringView(), nullptr, 0);
        CHECK(empty.StartsWith(StringView("cbuffer Params\n")));
        CHECK(empty.EndsWith(StringView("};\n")));
    }
}
