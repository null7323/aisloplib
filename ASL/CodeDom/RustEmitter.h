#pragma once

// ============================================================================
//  ASL/CodeDom/RustEmitter.h
//  Rust 结构体 / 枚举代码生成 —— 生成带文档注释与 derive 的 Rust 类型
//
//  生成内容
//  --------------------------------------------------------------------------
//  * 结构体：<c>#[derive(Debug, Clone, PartialEq)]</c> + <c>pub struct</c>，
//    字段可选 Option 包装，注释输出为 <c>///</c> 文档注释；
//  * 枚举：<c>#[derive(Debug, Clone, Copy, PartialEq, Eq)]</c> + <c>pub enum</c>，
//    变体注释输出为 <c>///</c> 文档注释。
//
//  失败语义
//  --------------------------------------------------------------------------
//  类型名/字段名/变体名非法、字段缺类型、字段或变体重名、空枚举时返回 false，
//  输出保持不变并在 error 写入原因。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>Rust 结构体字段描述。</summary>
    struct RustField final
    {
        /// <summary>字段名（snake_case）。</summary>
        String Name;
        /// <summary>字段类型（常用语言类型名或 Rust 类型名）。</summary>
        String Type;
        /// <summary>是否包装为 Option&lt;T&gt;。</summary>
        bool Optional = false;
        /// <summary>字段文档注释。</summary>
        String Comment;
    };

    /// <summary>Rust 枚举变体描述。</summary>
    struct RustVariant final
    {
        /// <summary>变体名（UpperCamelCase）。</summary>
        String Name;
        /// <summary>变体文档注释。</summary>
        String Comment;
    };

    /// <summary>Rust 类型描述（结构体或枚举）。</summary>
    struct RustType final
    {
        /// <summary>类型名。</summary>
        String Name;
        /// <summary>类型文档注释。</summary>
        String Comment;
        /// <summary>为 true 时按枚举生成，否则按结构体生成。</summary>
        bool IsEnum = false;
        /// <summary>结构体字段列表（IsEnum 为 false 时使用）。</summary>
        Collections::List<RustField> Fields;
        /// <summary>枚举变体列表（IsEnum 为 true 时使用）。</summary>
        Collections::List<RustVariant> Variants;
    };

    /// <summary>Rust 结构体 / 枚举代码生成器。</summary>
    class RustEmitter final
    {
    public:
        /// <summary>生成 Rust 类型定义。</summary>
        /// <param name="descriptor">类型描述。</param>
        /// <param name="output">输出：生成的源码；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const RustType& descriptor, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                return Fail(error, "invalid type name: ", descriptor.Name);
            }
            String text;
            if (descriptor.IsEnum)
            {
                if (descriptor.Variants.IsEmpty())
                {
                    return Fail(error, "enum requires at least one variant: ", descriptor.Name);
                }
                for (SizeType i = 0; i < descriptor.Variants.Count(); ++i)
                {
                    const RustVariant& variant = descriptor.Variants[i];
                    if (!IsValidIdentifier(StringView(variant.Name)))
                    {
                        return Fail(error, "invalid variant name: ", variant.Name);
                    }
                    for (SizeType j = 0; j < i; ++j)
                    {
                        if (descriptor.Variants[j].Name == variant.Name)
                        {
                            return Fail(error, "duplicate variant: ", variant.Name);
                        }
                    }
                }
                if (!descriptor.Comment.IsEmpty())
                {
                    text.Append(String("/// "));
                    text.Append(descriptor.Comment);
                    text.PushBack('\n');
                }
                text.Append(String("#[derive(Debug, Clone, Copy, PartialEq, Eq)]\n"));
                text.Append(String("pub enum "));
                text.Append(descriptor.Name);
                text.Append(String(" {\n"));
                for (SizeType i = 0; i < descriptor.Variants.Count(); ++i)
                {
                    const RustVariant& variant = descriptor.Variants[i];
                    if (!variant.Comment.IsEmpty())
                    {
                        text.Append(String("    /// "));
                        text.Append(variant.Comment);
                        text.PushBack('\n');
                    }
                    text.Append(String("    "));
                    text.Append(variant.Name);
                    text.Append(String(",\n"));
                }
                text.Append(String("}\n"));
            }
            else
            {
                for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
                {
                    const RustField& field = descriptor.Fields[i];
                    if (!IsValidIdentifier(StringView(field.Name)))
                    {
                        return Fail(error, "invalid field name: ", field.Name);
                    }
                    if (field.Type.IsEmpty())
                    {
                        return Fail(error, "field missing type: ", field.Name);
                    }
                    for (SizeType j = 0; j < i; ++j)
                    {
                        if (descriptor.Fields[j].Name == field.Name)
                        {
                            return Fail(error, "duplicate field: ", field.Name);
                        }
                    }
                }
                if (!descriptor.Comment.IsEmpty())
                {
                    text.Append(String("/// "));
                    text.Append(descriptor.Comment);
                    text.PushBack('\n');
                }
                text.Append(String("#[derive(Debug, Clone, PartialEq)]\n"));
                text.Append(String("pub struct "));
                text.Append(descriptor.Name);
                text.Append(String(" {\n"));
                for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
                {
                    const RustField& field = descriptor.Fields[i];
                    if (!field.Comment.IsEmpty())
                    {
                        text.Append(String("    /// "));
                        text.Append(field.Comment);
                        text.PushBack('\n');
                    }
                    text.Append(String("    pub "));
                    text.Append(field.Name);
                    text.Append(String(": "));
                    const String mapped = MapType(StringView(field.Type));
                    if (field.Optional)
                    {
                        text.Append(String("Option<"));
                        text.Append(mapped);
                        text.PushBack('>');
                    }
                    else
                    {
                        text.Append(mapped);
                    }
                    text.Append(String(",\n"));
                }
                text.Append(String("}\n"));
            }
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 Rust 类型。</summary>
        /// <param name="type">类型名（支持 "T[]" 切片后缀）。</param>
        /// <returns>Rust 类型名。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            if (type.Length() > 2 && type[type.Length() - 2] == '[' &&
                type[type.Length() - 1] == ']')
            {
                return String("Vec<") + MapType(type.SubView(0, type.Length() - 2).Trim()) +
                       String(">");
            }
            if (type == StringView("Int8")) { return String("i8"); }
            if (type == StringView("Int16")) { return String("i16"); }
            if (type == StringView("Int32")) { return String("i32"); }
            if (type == StringView("Int64")) { return String("i64"); }
            if (type == StringView("UInt8") || type == StringView("Byte")) { return String("u8"); }
            if (type == StringView("UInt16")) { return String("u16"); }
            if (type == StringView("UInt32")) { return String("u32"); }
            if (type == StringView("UInt64")) { return String("u64"); }
            if (type == StringView("Float32")) { return String("f32"); }
            if (type == StringView("Float64")) { return String("f64"); }
            if (type == StringView("Boolean")) { return String("bool"); }
            if (type == StringView("String") || type == StringView("DateTime")) { return String("String"); }
            if (type == StringView("Bytes")) { return String("Vec<u8>"); }
            if (type == StringView("Object")) { return String("serde_json::Value"); }
            return String(type);
        }

        /// <summary>判断是否为合法 Rust 标识符（字母或下划线开头，后接字母/数字/下划线）。</summary>
        /// <param name="name">标识符文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidIdentifier(StringView name) noexcept
        {
            if (name.IsEmpty()) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                const char ch = name[i];
                const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
                const bool digit = ch >= '0' && ch <= '9';
                if (i == 0 ? !alpha : !(alpha || digit)) { return false; }
            }
            return true;
        }

    private:
        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="prefix">消息前缀。</param>
        /// <param name="detail">细节文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* prefix, const String& detail)
        {
            if (error != nullptr)
            {
                String message(prefix);
                message.Append(detail);
                *error = std::move(message);
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom
