#pragma once

// ============================================================================
//  ASL/CodeDom/StructuredBufferGenerator.h
//  按 GPU 布局生成 HLSL / GLSL / WGSL 结构体声明（显式 padding + 类型映射）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  ParameterStructGenerator 负责主机端 C++ 镜像；本模块负责着色器端声明。
//  两者必须走同一套 ParameterLayout 规则，否则一边按 16 字节、一边按 4 字节
//  排布，GPU 读到的字段就会整体错位。这里从同一 LayoutBuilder 取偏移，生成
//  逐字节确定的源码，可与 Python oracle 对拍。
//
//  输出形态
//  * HLSL：cbuffer Name { float _pad0[N]; float3 origin; ... };
//  * GLSL：layout(std140/std430) uniform Name { ... };
//  * WGSL：struct Name { exposure: f32, _pad0: array<f32, 3>, ... };
//  所有 padding 都是 4 字节倍数，统一用 float 数组填补。
//
//  边界
//  --------------------------------------------------------------------------
//  空成员表生成只含收尾 padding 的合法声明；名字为空时用 "Params"。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Graphics/Compute/ParameterLayout.h"
#include "CodeBuilder.h"
#include "ParameterStructGenerator.h"

#include <string>

namespace ASL::CodeDom
{
    /// <summary>目标着色器语言（与 ComputeShaderLanguage 的取值一致）。</summary>
    enum class StructuredBufferLanguage : UInt8
    {
        /// <summary>HLSL cbuffer。</summary>
        Hlsl = 0,
        /// <summary>GLSL uniform block。</summary>
        Glsl = 1,
        /// <summary>WGSL struct。</summary>
        Wgsl = 2
    };

    /// <summary>着色器端结构体生成器。</summary>
    class StructuredBufferGenerator final
    {
    public:
        /// <summary>构造 <c>StructuredBufferGenerator</c>：按参数初始化实例。</summary>
        StructuredBufferGenerator() = delete;

        /// <summary>生成结构体声明。</summary>
        [[nodiscard]] static String Generate(StructuredBufferLanguage language,
                                              Graphics::Compute::ShaderLayout layout,
                                              StringView name, const StructMember* members,
                                              SizeType count)
        {
            using namespace Graphics::Compute;
            const String structName = (name.Length() == 0)
                ? String("Params") : String(name.Data(), name.Length());
            CodeWriter writer(String("\n"), 2);
            if (language == StructuredBufferLanguage::Hlsl)
            {
                writer.Line(String("cbuffer ") + structName);
            }
            else if (language == StructuredBufferLanguage::Glsl)
            {
                writer.Line(String("layout(")
                            + String(layout == ShaderLayout::Std140 ? "std140" : "std430")
                            + String(") uniform ") + structName);
            }
            else
            {
                writer.Line(String("struct ") + structName + String(" {"));
            }
            if (language != StructuredBufferLanguage::Wgsl)
            {
                writer.Line(String("{"));
            }

            LayoutBuilder builder(layout);
            UInt64 previousEnd = 0;
            UInt32 paddingIndex = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const ParameterType type = members[i].Type;
                const UInt64 offset = builder.Add(type);
                if (offset > previousEnd)
                {
                    const UInt64 words = (offset - previousEnd) / 4;
                    writer.Line(PaddingLine(language, paddingIndex++, words));
                }
                writer.Line(MemberLine(language, type, members[i].Name));
                const TypeLayout info = LayoutOf(type, layout);
                previousEnd = offset + info.Size;
            }
            const UInt64 size = builder.Size();
            if (size > previousEnd)
            {
                writer.Line(EndPaddingLine(language, (size - previousEnd) / 4));
            }
            writer.Line(String("};"));
            return writer.Text();
        }

    private:
        /// <summary>生成 padding 行。</summary>
        [[nodiscard]] static String PaddingLine(StructuredBufferLanguage language,
                                                  UInt32 index, UInt64 words)
        {
            const String number = Number(index);
            const String count = Number(words);
            if (language == StructuredBufferLanguage::Wgsl)
            {
                return String("  _pad") + number + String(": array<f32, ")
                    + count + String(">,");
            }
            return String("  float _pad") + number + String("[") + count + String("];");
        }

        /// <summary>生成收尾 padding 行。</summary>
        [[nodiscard]] static String EndPaddingLine(StructuredBufferLanguage language,
                                                     UInt64 words)
        {
            const String count = Number(words);
            if (language == StructuredBufferLanguage::Wgsl)
            {
                return String("  _padEnd: array<f32, ") + count + String(">,");
            }
            return String("  float _padEnd[") + count + String("];");
        }

        /// <summary>生成成员声明。</summary>
        [[nodiscard]] static String MemberLine(StructuredBufferLanguage language,
                                                Graphics::Compute::ParameterType type,
                                                const String& name)
        {
            using Graphics::Compute::ParameterType;
            if (language == StructuredBufferLanguage::Wgsl)
            {
                const char* wgsl = "f32";
                switch (type)
                {
                case ParameterType::Int32: wgsl = "i32"; break;
                case ParameterType::UInt32:
                case ParameterType::Bool: wgsl = "u32"; break;
                case ParameterType::Vec2: wgsl = "vec2<f32>"; break;
                case ParameterType::Vec3: wgsl = "vec3<f32>"; break;
                case ParameterType::Vec4: wgsl = "vec4<f32>"; break;
                case ParameterType::Mat3: wgsl = "mat3x3<f32>"; break;
                case ParameterType::Mat4: wgsl = "mat4x4<f32>"; break;
                default: break;
                }
                return String("  ") + name + String(": ") + String(wgsl) + String(",");
            }
            const bool hlsl = (language == StructuredBufferLanguage::Hlsl);
            const char* base = "float";
            switch (type)
            {
            case ParameterType::Int32: base = "int"; break;
            case ParameterType::UInt32:
            case ParameterType::Bool: base = hlsl ? "uint" : "uint"; break;
            case ParameterType::Vec2: base = hlsl ? "float2" : "vec2"; break;
            case ParameterType::Vec3: base = hlsl ? "float3" : "vec3"; break;
            case ParameterType::Vec4: base = hlsl ? "float4" : "vec4"; break;
            case ParameterType::Mat3: base = hlsl ? "float3x3" : "mat3"; break;
            case ParameterType::Mat4: base = hlsl ? "float4x4" : "mat4"; break;
            default: break;
            }
            return String("  ") + String(base) + String(" ") + name + String(";");
        }

        /// <summary>无符号整数转文本。</summary>
        [[nodiscard]] static String Number(UInt64 value)
        {
            return String(std::to_string(value).c_str());
        }
    };
}  // namespace ASL::CodeDom
