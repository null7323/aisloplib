#pragma once

// ============================================================================
//  ASL/CodeDom/ComputeShaderGenerator.h
//  从描述符生成 HLSL / GLSL / WGSL 计算着色器源码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  GPU 计算栈已有具体后端封装，但从"内核签名 + 线程网格"到着色器源码这一步
//  仍靠手写，重复且容易漏掉边界保护。本模块复用 CodeWriter 生成确定性文本：
//  同一输入永远得到同一输出，可与 Python oracle 逐字节对拍。
//  生成器不链接任何图形 API，纯 CPU 文本处理，因此在无 GPU 环境也能测试。
//
//  生成内容
//  * HLSL：numthreads、资源槽注释、入口函数、可选的DispatchThreadID边界保护；
//  * GLSL：#version 450、local_size 布局、SSBO 绑定、可选全局 ID 边界保护；
//  * WGSL：@compute / @workgroup_size、入口与可选 u32 边界保护。
//
//  边界
//  --------------------------------------------------------------------------
//  全局/局部维度为 0 时按原值输出（由上游 ComputeAbstractions 负责校验）；
//  空内核名生成各语言的默认入口名。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "CodeBuilder.h"

#include <string>

namespace ASL::CodeDom
{
    /// <summary>目标着色器语言。</summary>
    enum class ComputeShaderLanguage : UInt8
    {
        /// <summary>HLSL（D3D11/12）。</summary>
        Hlsl = 0,
        /// <summary>GLSL（Vulkan/OpenGL）。</summary>
        Glsl = 1,
        /// <summary>WGSL（WebGPU）。</summary>
        Wgsl = 2
    };

    /// <summary>计算着色器生成描述。</summary>
    struct ComputeShaderDescriptor final
    {
        /// <summary>目标语言。</summary>
        ComputeShaderLanguage Language = ComputeShaderLanguage::Hlsl;
        /// <summary>内核函数名（HLSL/WGSL 使用）。</summary>
        String KernelName;
        /// <summary>全局线程数 X/Y/Z。</summary>
        UInt32 GlobalX = 1;
        /// <summary>字段 <c>GlobalY</c>：保存所属类型的状态。</summary>
        UInt32 GlobalY = 1;
        /// <summary>字段 <c>GlobalZ</c>：保存所属类型的状态。</summary>
        UInt32 GlobalZ = 1;
        /// <summary>每组线程数 X/Y/Z。</summary>
        UInt32 LocalX = 1;
        /// <summary>字段 <c>LocalY</c>：保存所属类型的状态。</summary>
        UInt32 LocalY = 1;
        /// <summary>字段 <c>LocalZ</c>：保存所属类型的状态。</summary>
        UInt32 LocalZ = 1;
        /// <summary>绑定槽数量。</summary>
        UInt32 BindingCount = 0;
        /// <summary>是否发出边界保护。</summary>
        bool EmitBoundsCheck = true;
    };

    /// <summary>确定性计算着色器生成器。</summary>
    class ComputeShaderGenerator final
    {
    public:
        /// <summary>构造 <c>ComputeShaderGenerator</c>：按参数初始化实例。</summary>
        ComputeShaderGenerator() = delete;

        /// <summary>生成线程组声明（HLSL 的 numthreads / GLSL 的 layout / WGSL 的注解）。</summary>
        [[nodiscard]] static String GenerateWorkgroupDeclaration(ComputeShaderLanguage language,
                                                                  UInt32 localX, UInt32 localY,
                                                                  UInt32 localZ)
        {
            switch (language)
            {
            case ComputeShaderLanguage::Hlsl:
                return String("[numthreads(") + Number(localX) + String(", ")
                    + Number(localY) + String(", ") + Number(localZ) + String(")]");
            case ComputeShaderLanguage::Glsl:
                return String("layout(local_size_x = ") + Number(localX)
                    + String(", local_size_y = ") + Number(localY)
                    + String(", local_size_z = ") + Number(localZ) + String(") in;");
            default:
                return String("@compute @workgroup_size(") + Number(localX)
                    + String(", ") + Number(localY) + String(", ") + Number(localZ)
                    + String(")");
            }
        }

        /// <summary>生成边界保护语句（不含前导缩进）。</summary>
        [[nodiscard]] static String GenerateBoundsGuard(ComputeShaderLanguage language,
                                                         UInt32 globalX, UInt32 globalY,
                                                         UInt32 globalZ)
        {
            if (language == ComputeShaderLanguage::Glsl)
            {
                return String("if (gl_GlobalInvocationID.x >= ") + Number(globalX)
                    + String(" || gl_GlobalInvocationID.y >= ") + Number(globalY)
                    + String(" || gl_GlobalInvocationID.z >= ") + Number(globalZ)
                    + String(") { return; }");
            }
            if (language == ComputeShaderLanguage::Wgsl)
            {
                return String("if (tid.x >= ") + Number(globalX) + String("u || tid.y >= ")
                    + Number(globalY) + String("u || tid.z >= ") + Number(globalZ)
                    + String("u) { return; }");
            }
            return String("if (tid.x >= ") + Number(globalX) + String(" || tid.y >= ")
                + Number(globalY) + String(" || tid.z >= ") + Number(globalZ)
                + String(") { return; }");
        }

        /// <summary>生成完整计算着色器源码。</summary>
        [[nodiscard]] static String Generate(const ComputeShaderDescriptor& descriptor)
        {
            CodeWriter writer(String("\n"), 4);
            const String name = descriptor.KernelName.IsEmpty()
                ? String("ComputeKernel") : descriptor.KernelName;
            // GLSL 规定 #version 必须是第一条指令
            if (descriptor.Language == ComputeShaderLanguage::Glsl)
            {
                writer.Line(String("#version 450"));
            }
            writer.Line(GenerateWorkgroupDeclaration(descriptor.Language,
                                                      descriptor.LocalX,
                                                      descriptor.LocalY,
                                                      descriptor.LocalZ));
            if (descriptor.Language == ComputeShaderLanguage::Hlsl)
            {
                for (UInt32 slot = 0; slot < descriptor.BindingCount; ++slot)
                {
                    writer.Line(String("// slot ") + Number(slot) + String(": StructuredBuffer"));
                }
                writer.Line(String("void ") + name
                            + String("(uint3 tid : SV_DispatchThreadID)"));
                writer.Line(String("{"));
                if (descriptor.EmitBoundsCheck)
                {
                    writer.Line(String("    ") + GenerateBoundsGuard(
                        descriptor.Language, descriptor.GlobalX,
                        descriptor.GlobalY, descriptor.GlobalZ));
                }
                writer.Line(String("}"));
                return writer.Text();
            }
            if (descriptor.Language == ComputeShaderLanguage::Glsl)
            {
                for (UInt32 slot = 0; slot < descriptor.BindingCount; ++slot)
                {
                    const String index = Number(slot);
                    writer.Line(String("layout(std430, binding = ") + index
                                + String(") buffer Slot") + index
                                + String(" { uint data") + index + String("[]; };"));
                }
                writer.Line(String("void main()"));
                writer.Line(String("{"));
                if (descriptor.EmitBoundsCheck)
                {
                    writer.Line(String("    ") + GenerateBoundsGuard(
                        descriptor.Language, descriptor.GlobalX,
                        descriptor.GlobalY, descriptor.GlobalZ));
                }
                writer.Line(String("}"));
                return writer.Text();
            }
            // WGSL
            writer.Line(String("fn ") + name
                        + String("(@builtin(global_invocation_id) tid: vec3<u32>) {"));
            if (descriptor.EmitBoundsCheck)
            {
                writer.Line(String("    ") + GenerateBoundsGuard(
                    descriptor.Language, descriptor.GlobalX,
                    descriptor.GlobalY, descriptor.GlobalZ));
            }
            writer.Line(String("}"));
            return writer.Text();
        }

    private:
        /// <summary>整数转 String（避免依赖格式化设施）。</summary>
        [[nodiscard]] static String Number(UInt32 value)
        {
            return String(std::to_string(value).c_str());
        }
    };
}  // namespace ASL::CodeDom
