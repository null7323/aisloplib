#pragma once

// ============================================================================
//  ASL/CodeDom/SourceGenerator.h
//  轻量 C++ 源码生成器：struct 声明 / 枚举转字符串 / 相等比较 / 前向声明
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  从 schema / 配置 / IDL 生成样板代码是大型工程里最常见的代码生成场景。
//  本文件给出四个确定性的生成函数，复用 `CodeDom/CodeBuilder.h` 里的
//  CodeWriter 负责缩进与行尾，不重复实现写入器。
//
//  设计要点
//  * 描述结构用值与名字对，生成结果完全由输入决定（可用于跨语言对拍）；
//  * 统一 LF 行尾、4 空格缩进、每行一条语句，末尾保留换行；
//  * 不引入文件 IO —— 生成结果以 String 返回，调用方决定写到哪里。
//
//  边界
//  --------------------------------------------------------------------------
//  空字段列表仍生成合法的空 struct / 恒为 true 的比较函数；名字为空时
//  生成前向声明直接跳过该项，避免产出非法的 "struct ;"。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "CodeBuilder.h"

#include <vector>

namespace ASL::CodeDom
{
    /// <summary>字段描述：类型与名字。</summary>
    struct FieldDescriptor final
    {
        /// <summary>字段类型。</summary>
        String Type;
        /// <summary>字段名。</summary>
        String Name;
    };

    /// <summary>结构体描述。</summary>
    struct StructDescriptor final
    {
        /// <summary>结构体名。</summary>
        String Name;
        /// <summary>字段列表。</summary>
        std::vector<FieldDescriptor> Fields;
    };

    /// <summary>枚举描述。</summary>
    struct EnumDescriptor final
    {
        /// <summary>枚举名。</summary>
        String Name;
        /// <summary>枚举值名列表。</summary>
        std::vector<String> Values;
    };

    /// <summary>确定性 C++ 源码片段生成器。</summary>
    class SourceGenerator final
    {
    public:
        /// <summary>构造 <c>SourceGenerator</c>：按参数初始化实例。</summary>
        SourceGenerator() = delete;

        /// <summary>生成 struct 声明（字段默认初始化为空）。</summary>
        [[nodiscard]] static String GenerateStruct(const StructDescriptor& descriptor)
        {
            CodeWriter writer(String("\n"), 4);
            writer.Line(String("struct ") + descriptor.Name);
            writer.Line(String("{"));
            writer.Indent();
            for (const FieldDescriptor& field : descriptor.Fields)
            {
                writer.Line(field.Type + String(" ") + field.Name + String("{};"));
            }
            writer.Unindent();
            writer.Line(String("};"));
            return writer.Text();
        }

        /// <summary>生成枚举值到 const char* 的映射函数。</summary>
        [[nodiscard]] static String GenerateEnumMapping(const EnumDescriptor& descriptor)
        {
            CodeWriter writer(String("\n"), 4);
            writer.OpenBlock(String("inline const char* ToString(") + descriptor.Name
                             + String(" value)"));
            writer.Line(String("switch (value)"));
            writer.OpenBlock(String());
            for (const String& value : descriptor.Values)
            {
                writer.Line(String("case ") + descriptor.Name + String("::") + value
                            + String(": return \"") + value + String("\";"));
            }
            writer.Line(String("default: return \"\";"));
            writer.CloseBlock();
            writer.CloseBlock();
            return writer.Text();
        }

        /// <summary>生成逐字段相等的 operator==。</summary>
        [[nodiscard]] static String GenerateEquality(const StructDescriptor& descriptor)
        {
            CodeWriter writer(String("\n"), 4);
            writer.OpenBlock(String("inline bool operator==(const ") + descriptor.Name
                             + String("& lhs, const ") + descriptor.Name + String("& rhs)"));
            String expression;
            for (const FieldDescriptor& field : descriptor.Fields)
            {
                if (!expression.IsEmpty()) { expression.Append(String(" && ")); }
                expression.Append(String("lhs."));
                expression.Append(field.Name);
                expression.Append(String(" == rhs."));
                expression.Append(field.Name);
            }
            if (expression.IsEmpty()) { expression.Append(String("true")); }
            writer.Line(String("return ") + expression + String(";"));
            writer.CloseBlock();
            return writer.Text();
        }

        /// <summary>生成一组 struct 前向声明。</summary>
        /// <param name="names">类型名列表；空名跳过。</param>
        [[nodiscard]] static String GenerateForwardDeclarations(const std::vector<String>& names)
        {
            CodeWriter writer(String("\n"), 4);
            for (const String& name : names)
            {
                if (name.IsEmpty()) { continue; }
                writer.Line(String("struct ") + name + String(";"));
            }
            return writer.Text();
        }
    };
}  // namespace ASL::CodeDom
