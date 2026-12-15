// ============================================================================
//  第 231 轮：计算着色器生成（1 文件 / 3 能力，本体 CodeDom）
//  oracle：tools/round231_oracle.py
//  用 FNV-1a 做位置敏感校验：纯字节和无法发现"两行顺序颠倒"这类错误。
// ============================================================================
#include "../ASL/CodeDom/ComputeShaderGenerator.h"

void TestRound231()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::ComputeShaderDescriptor;
    using CodeDom::ComputeShaderGenerator;
    using CodeDom::ComputeShaderLanguage;

    CHECK_SECTION("本体231 / 着色器源码对拍");
    for (const auto& c : CgCases)
    {
        ComputeShaderDescriptor descriptor;
        descriptor.Language = static_cast<ComputeShaderLanguage>(c.language);
        descriptor.KernelName = String(c.name);
        descriptor.GlobalX = static_cast<UInt32>(c.gx);
        descriptor.GlobalY = static_cast<UInt32>(c.gy);
        descriptor.GlobalZ = static_cast<UInt32>(c.gz);
        descriptor.LocalX = static_cast<UInt32>(c.lx);
        descriptor.LocalY = static_cast<UInt32>(c.ly);
        descriptor.LocalZ = static_cast<UInt32>(c.lz);
        descriptor.BindingCount = static_cast<UInt32>(c.bindings);
        descriptor.EmitBoundsCheck = (c.bounds != 0);

        const String output = ComputeShaderGenerator::Generate(descriptor);
        Int32 checksum = 0;
        Int32 lines = 0;
        UInt64 hash = 14695981039346656037ull;
        for (SizeType i = 0; i < output.Length(); ++i)
        {
            checksum += static_cast<unsigned char>(output[i]);
            if (output[i] == '\n') { ++lines; }
            hash ^= static_cast<unsigned char>(output[i]);
            hash *= 1099511628211ull;
        }
        CHECK(static_cast<int>(output.Length()) == c.length);
        CHECK(checksum == c.checksum);
        CHECK(lines == c.lineCount);
        CHECK(static_cast<UInt32>(hash) == static_cast<UInt32>(c.hash));
    }

    CHECK_SECTION("本体231 / 部件与语法约束");
    {
        CHECK(ComputeShaderGenerator::GenerateWorkgroupDeclaration(
                  ComputeShaderLanguage::Hlsl, 64, 1, 1) == StringView("[numthreads(64, 1, 1)]"));
        CHECK(ComputeShaderGenerator::GenerateWorkgroupDeclaration(
                  ComputeShaderLanguage::Glsl, 8, 8, 1)
              == StringView("layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;"));
        CHECK(ComputeShaderGenerator::GenerateWorkgroupDeclaration(
                  ComputeShaderLanguage::Wgsl, 256, 1, 1)
              == StringView("@compute @workgroup_size(256, 1, 1)"));
        CHECK(ComputeShaderGenerator::GenerateBoundsGuard(
                  ComputeShaderLanguage::Wgsl, 8, 4, 2)
              == StringView("if (tid.x >= 8u || tid.y >= 4u || tid.z >= 2u) { return; }"));

        ComputeShaderDescriptor glsl;
        glsl.Language = ComputeShaderLanguage::Glsl;
        glsl.LocalX = 32;
        const String text = ComputeShaderGenerator::Generate(glsl);
        // GLSL 要求 #version 是第一条指令（曾因顺序错误而生成非法源码）
        CHECK(text.StartsWith(StringView("#version 450\n")));

        ComputeShaderDescriptor hlsl;
        hlsl.KernelName = String("MyKernel");
        hlsl.GlobalX = 128;
        hlsl.EmitBoundsCheck = false;
        const String noGuard = ComputeShaderGenerator::Generate(hlsl);
        CHECK(!noGuard.Contains(StringView("return;")));
        CHECK(noGuard.Contains(StringView("void MyKernel(uint3 tid : SV_DispatchThreadID)")));
    }
}
