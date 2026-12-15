#pragma once

// ============================================================================
//  ASL/CodeDom/ParameterStructGenerator.h
//  按 GPU 布局生成 C++ 参数结构体镜像（显式 padding + offsetof 断言）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  主机端结构体与着色器 cbuffer 的偏移一旦不一致，错误只在 GPU 侧表现为"某个
//  字段永远是 0"，极难定位。本模块按 ParameterLayout 的规则生成 C++ 结构体：
//  * 用 alignas 保证成员起始对齐；
//  * 用显式 padding 数组补齐 std140 的间隙与尾部；
//  * 为每个成员生成 static_assert(offsetof(...))，编译期就能发现偏移漂移。
//  生成结果是纯文本，不依赖任何图形 API，可与 Python oracle 逐字节对拍。
//
//  边界
//  --------------------------------------------------------------------------
//  空成员表生成只含尾部补齐（或空）的合法结构体；名字为空时使用 "Params"。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Graphics/Compute/ParameterLayout.h"
#include "CodeBuilder.h"

#include <string>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>结构体成员描述。</summary>
    struct StructMember final
    {
        /// <summary>参数类型。</summary>
        Graphics::Compute::ParameterType Type =
            Graphics::Compute::ParameterType::Float;
        /// <summary>成员名。</summary>
        String Name;
    };

    /// <summary>参数结构体镜像生成器。</summary>
    class ParameterStructGenerator final
    {
    public:
        /// <summary>构造 <c>ParameterStructGenerator</c>：按参数初始化实例。</summary>
        ParameterStructGenerator() = delete;

        /// <summary>生成 C++ 镜像结构体与偏移断言。</summary>
        [[nodiscard]] static String GenerateCppMirror(
            Graphics::Compute::ShaderLayout layout, StringView name,
            const StructMember* members, SizeType count)
        {
            using namespace Graphics::Compute;
            const String structName = (name.Length() == 0)
                ? String("Params") : String(name.Data(), name.Length());
            CodeWriter writer(String("\n"), 4);
            writer.Line(String("struct ") + structName);
            writer.Line(String("{"));

            LayoutBuilder builder(layout);
            UInt64 previousEnd = 0;
            UInt32 paddingIndex = 0;
            std::vector<UInt64> offsets;
            offsets.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const ParameterType type = members[i].Type;
                const UInt64 offset = builder.Add(type);
                offsets.push_back(offset);
                if (offset > previousEnd)
                {
                    writer.Line(String("    unsigned char _pad") + Number(paddingIndex)
                                + String("[") + Number(offset - previousEnd) + String("];"));
                    ++paddingIndex;
                }
                const TypeLayout info = LayoutOf(type, layout);
                writer.Line(String("    alignas(") + Number(info.Alignment) + String(") ")
                            + String(BaseType(type)) + String(" ") + members[i].Name
                            + String(Suffix(type)) + String(";"));
                previousEnd = offset + info.Size;
            }
            const UInt64 size = builder.Size();
            if (size > previousEnd)
            {
                writer.Line(String("    unsigned char _padEnd[")
                            + Number(size - previousEnd) + String("];"));
            }
            writer.Line(String("};"));
            for (SizeType i = 0; i < count; ++i)
            {
                writer.Line(String("static_assert(offsetof(") + structName + String(", ")
                            + members[i].Name + String(") == ") + Number(offsets[i])
                            + String(", \"") + members[i].Name + String(" offset\");"));
            }
            writer.Line(String("static_assert(sizeof(") + structName + String(") == ")
                        + Number(size) + String(", \"") + structName + String(" size\");"));
            return writer.Text();
        }

        /// <summary>生成偏移报告（诊断用）。</summary>
        [[nodiscard]] static String GenerateOffsetReport(
            Graphics::Compute::ShaderLayout layout, StringView name,
            const StructMember* members, SizeType count)
        {
            using namespace Graphics::Compute;
            const String structName = (name.Length() == 0)
                ? String("Params") : String(name.Data(), name.Length());
            // 先把成员全部走一遍得到偏移与总大小，再写报告；
            // 否则表头会打印"还没加成员"的 0 字节（编写期踩过）。
            LayoutBuilder builder(layout);
            std::vector<UInt64> offsets;
            offsets.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                offsets.push_back(builder.Add(members[i].Type));
            }
            CodeWriter writer(String("\n"), 4);
            writer.Line(structName + String(": ") + Number(builder.Size())
                        + String(" bytes (layout ")
                        + String(layout == ShaderLayout::Std140 ? "std140"
                            : (layout == ShaderLayout::Std430 ? "std430" : "wgsl"))
                        + String(")"));
            for (SizeType i = 0; i < count; ++i)
            {
                const TypeLayout info = LayoutOf(members[i].Type, layout);
                writer.Line(String("  ") + members[i].Name + String(": offset ")
                            + Number(offsets[i]) + String(", size ") + Number(info.Size)
                            + String(", align ") + Number(info.Alignment));
            }
            return writer.Text();
        }

    private:
        /// <summary>标量基类型名。</summary>
        [[nodiscard]] static const char* BaseType(
            Graphics::Compute::ParameterType type) noexcept
        {
            using Graphics::Compute::ParameterType;
            switch (type)
            {
            case ParameterType::Int32: return "int32_t";
            case ParameterType::UInt32: return "uint32_t";
            case ParameterType::Bool: return "uint32_t";
            default: return "float";
            }
        }

        /// <summary>数组后缀。</summary>
        [[nodiscard]] static const char* Suffix(
            Graphics::Compute::ParameterType type) noexcept
        {
            using Graphics::Compute::ParameterType;
            switch (type)
            {
            case ParameterType::Vec2: return "[2]";
            case ParameterType::Vec3: return "[3]";
            case ParameterType::Vec4: return "[4]";
            case ParameterType::Mat3: return "[12]";
            case ParameterType::Mat4: return "[16]";
            default: return "";
            }
        }

        /// <summary>无符号整数转文本。</summary>
        [[nodiscard]] static String Number(UInt64 value)
        {
            return String(std::to_string(value).c_str());
        }
    };
}  // namespace ASL::CodeDom
