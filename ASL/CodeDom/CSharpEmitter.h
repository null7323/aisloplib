// ============================================================================
//  ASL/CodeDom/CSharpEmitter.h
//  C# DTO / 模型类生成器：把类型描述渲染成可直接编译的 C# 源码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CodeDom/ 下已有 C++ 侧源码生成（SourceGenerator）、参数结构体、计算着色器
//  与 UI 标记生成，但没有"跨语言"的发射器。把内部描述直接生成为 C# 模型类，
//  可以让 C++ 服务端与 .NET 客户端共用同一份 schema，避免手写 DTO 漂移。
//
//  生成内容
//  --------------------------------------------------------------------------
//    * using 段（可关）、命名空间（可空）、XML 文档注释（可空）；
//    * `public sealed class Name` + 自动属性 `{ get; set; }`，支持默认值；
//    * 值类型的可空标注（`int?`）；
//    * 可选的 `ToString()` 重写（用字符串插值 + nameof，便于日志排查）。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 只生成**数据载体**，不生成方法体、构造函数或特性，保持输出可预测；
//  * 所有校验（标识符、重复属性、空类型）在写入前完成，失败时输出保持不变；
//  * 行尾固定 LF、缩进固定 4 空格，方便与仓库其它生成器做文本对拍。
// ============================================================================
#ifndef ASL_CODEDOM_CSHARPEMITTER_H
#define ASL_CODEDOM_CSHARPEMITTER_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "CodeBuilder.h"

namespace ASL::CodeDom
{
    /// <summary>C# 自动属性描述。</summary>
    struct CSharpProperty
    {
        /// <summary>类型（可用 ASL 类型名，发射前会映射为 C# 类型）。</summary>
        String Type;
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>可选的初始化表达式；为空表示不写初始化。</summary>
        String DefaultValue;
        /// <summary>是否按值类型加可空后缀（类型本身已带 ? 时忽略）。</summary>
        bool Nullable = false;
    };

    /// <summary>C# 类描述。</summary>
    struct CSharpClassDescriptor
    {
        /// <summary>命名空间（可空；多级用点分隔）。</summary>
        String Namespace;
        /// <summary>类名。</summary>
        String Name;
        /// <summary>XML 文档摘要（可空）。</summary>
        String Summary;
        /// <summary>属性列表。</summary>
        Collections::List<CSharpProperty> Properties;
        /// <summary>是否生成 sealed。</summary>
        bool Sealed = true;
        /// <summary>是否生成 using 段。</summary>
        bool EmitUsings = true;
        /// <summary>是否生成 ToString() 重写。</summary>
        bool EmitToString = true;
    };

    /// <summary>C# 模型类发射器。</summary>
    class CSharpEmitter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CSharpEmitter() = delete;

        /// <summary>把类型描述渲染为 C# 源码。</summary>
        /// <param name="descriptor">类描述。</param>
        /// <param name="output">输出源码；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Emit(const CSharpClassDescriptor& descriptor, String& output,
                         String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                SetNamedError(error, "类名不是合法标识符：", descriptor.Name);
                return false;
            }
            if (!descriptor.Namespace.IsEmpty() &&
                !IsValidNamespace(StringView(descriptor.Namespace)))
            {
                SetNamedError(error, "命名空间不是合法标识符：", descriptor.Namespace);
                return false;
            }
            // 先做完整校验，避免生成半截代码
            for (SizeType index = 0; index < descriptor.Properties.Count(); ++index)
            {
                const CSharpProperty& property = descriptor.Properties[index];
                if (!IsValidIdentifier(StringView(property.Name)))
                {
                    SetNamedError(error, "属性名不是合法标识符：", property.Name);
                    return false;
                }
                if (property.Type.IsEmpty())
                {
                    SetNamedError(error, "属性缺少类型：", property.Name);
                    return false;
                }
                if (!IsValidType(StringView(property.Type)))
                {
                    SetNamedError(error, "属性类型含非法字符：", property.Type);
                    return false;
                }
                for (SizeType other = 0; other < index; ++other)
                {
                    if (descriptor.Properties[other].Name == property.Name)
                    {
                        SetNamedError(error, "属性名重复：", property.Name);
                        return false;
                    }
                }
            }

            CodeWriter writer(String("\n"), 4);
            if (descriptor.EmitUsings)
            {
                writer.Line(String("using System;"));
                writer.Line(String("using System.Collections.Generic;"));
                writer.BlankLine();
            }
            const bool hasNamespace = !descriptor.Namespace.IsEmpty();
            if (hasNamespace)
            {
                writer.Line(String("namespace ") + descriptor.Namespace);
                writer.Line(String("{"));
                writer.Indent();
            }
            if (!descriptor.Summary.IsEmpty())
            {
                String summary("/// <summary>");
                AppendXmlEscaped(summary, descriptor.Summary);
                summary.Append("</summary>");
                writer.Line(summary);
            }
            String header("public ");
            if (descriptor.Sealed) { header.Append("sealed "); }
            header.Append("class ");
            header.Append(descriptor.Name);
            writer.Line(header);
            writer.Line(String("{"));
            writer.Indent();
            for (SizeType index = 0; index < descriptor.Properties.Count(); ++index)
            {
                const CSharpProperty& property = descriptor.Properties[index];
                String type = MapType(StringView(property.Type));
                if (property.Nullable && IsValueType(StringView(type)) &&
                    !type.EndsWith(String("?")))
                {
                    type.PushBack('?');
                }
                String line("public ");
                line.Append(type);
                line.PushBack(' ');
                line.Append(property.Name);
                line.Append(" { get; set; }");
                if (!property.DefaultValue.IsEmpty())
                {
                    line.Append(" = ");
                    line.Append(property.DefaultValue);
                    line.PushBack(';');
                }
                writer.Line(line);
            }
            if (descriptor.EmitToString)
            {
                if (!descriptor.Properties.IsEmpty()) { writer.BlankLine(); }
                writer.Line(String("public override string ToString()"));
                writer.Line(String("{"));
                writer.Indent();
                String line("return $\"{nameof(");
                line.Append(descriptor.Name);
                line.Append(")}(");
                for (SizeType index = 0; index < descriptor.Properties.Count(); ++index)
                {
                    if (index > 0) { line.Append(", "); }
                    const String& name = descriptor.Properties[index].Name;
                    line.Append(name);
                    line.Append("={");
                    line.Append(name);
                    line.PushBack('}');
                }
                line.Append(")\";");
                writer.Line(line);
                writer.Unindent();
                writer.Line(String("}"));
            }
            writer.Unindent();
            writer.Line(String("}"));
            if (hasNamespace)
            {
                writer.Unindent();
                writer.Line(String("}"));
            }
            output = writer.Text();
            return true;
        }

        /// <summary>ASL 概念类型名映射为 C# 类型名。</summary>
        /// <param name="type">类型名（可带 ? 或 [] 后缀）。</param>
        /// <returns>映射后的类型名；未知类型原样返回。</returns>
        static String MapType(StringView type)
        {
            StringView body = type.Trim();
            String suffix;
            while (body.Length() > 0 && body.Data()[body.Length() - 1] == '?')
            {
                suffix.PushBack('?');
                body = StringView(body.Data(), body.Length() - 1);
            }
            const String name(body);
            String mapped(name);
            if (name == String("Int8")) { mapped = String("sbyte"); }
            else if (name == String("UInt8")) { mapped = String("byte"); }
            else if (name == String("Int16")) { mapped = String("short"); }
            else if (name == String("UInt16")) { mapped = String("ushort"); }
            else if (name == String("Int32")) { mapped = String("int"); }
            else if (name == String("UInt32")) { mapped = String("uint"); }
            else if (name == String("Int64")) { mapped = String("long"); }
            else if (name == String("UInt64")) { mapped = String("ulong"); }
            else if (name == String("Float32")) { mapped = String("float"); }
            else if (name == String("Float64")) { mapped = String("double"); }
            else if (name == String("Boolean")) { mapped = String("bool"); }
            else if (name == String("Char")) { mapped = String("char"); }
            else if (name == String("String")) { mapped = String("string"); }
            else if (name == String("Object")) { mapped = String("object"); }
            else if (name == String("Void")) { mapped = String("void"); }
            mapped.Append(suffix);
            return mapped;
        }

        /// <summary>是否为 C# 值类型（决定可空后缀是否合法）。</summary>
        /// <param name="type">映射后的类型名（可带 ?）。</param>
        /// <returns>值类型返回 true。</returns>
        static bool IsValueType(StringView type)
        {
            StringView body = type.Trim();
            if (body.Length() > 0 && body.Data()[body.Length() - 1] == '?')
            {
                body = StringView(body.Data(), body.Length() - 1);
            }
            const String name(body);
            return name == String("sbyte") || name == String("byte") ||
                   name == String("short") || name == String("ushort") ||
                   name == String("int") || name == String("uint") ||
                   name == String("long") || name == String("ulong") ||
                   name == String("float") || name == String("double") ||
                   name == String("bool") || name == String("char") ||
                   name == String("decimal") || name == String("DateTime") ||
                   name == String("Guid") || name == String("TimeSpan");
        }

        /// <summary>是否为合法 C# 标识符。</summary>
        /// <param name="name">名字。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidIdentifier(StringView name)
        {
            const StringView trimmed = name.Trim();
            if (trimmed.IsEmpty()) { return false; }
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char c = trimmed.Data()[index];
                const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = c >= '0' && c <= '9';
                if (index == 0)
                {
                    if (!letter && c != '_') { return false; }
                    continue;
                }
                if (!letter && !digit && c != '_') { return false; }
            }
            return true;
        }

        /// <summary>是否为合法命名空间（点分隔标识符）。</summary>
        /// <param name="name">命名空间。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidNamespace(StringView name)
        {
            const StringView trimmed = name.Trim();
            if (trimmed.IsEmpty()) { return false; }
            SizeType start = 0;
            while (start <= trimmed.Length())
            {
                SizeType end = start;
                while (end < trimmed.Length() && trimmed.Data()[end] != '.') { ++end; }
                if (!IsValidIdentifier(trimmed.SubString(start, end - start))) { return false; }
                if (end >= trimmed.Length()) { break; }
                start = end + 1;
            }
            return true;
        }

    private:
        /// <summary>校验类型文本（标识符 + 可选的泛型实参）。</summary>
        /// <param name="type">类型文本。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidType(StringView type)
        {
            StringView body = type.Trim();
            if (body.Length() > 0 && body.Data()[body.Length() - 1] == '?')
            {
                body = StringView(body.Data(), body.Length() - 1);
            }
            if (body.IsEmpty()) { return false; }
            for (SizeType index = 0; index < body.Length(); ++index)
            {
                const char c = body.Data()[index];
                const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = c >= '0' && c <= '9';
                if (!letter && !digit && c != '_' && c != '.' && c != '<' && c != '>' &&
                    c != ',' && c != '[' && c != ']' && c != ' ')
                {
                    return false;
                }
            }
            // 白名单校验后还要保证首字符是字母或下划线
            const char first = body.Data()[0];
            const bool firstLetter = (first >= 'a' && first <= 'z') ||
                                     (first >= 'A' && first <= 'Z');
            return firstLetter || first == '_';
        }

        /// <summary>把文本按 XML 文档注释规则转义。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">原文。</param>
        static void AppendXmlEscaped(String& text, const String& value)
        {
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char c = value[index];
                switch (c)
                {
                    case '&': text.Append("&amp;"); break;
                    case '<': text.Append("&lt;"); break;
                    case '>': text.Append("&gt;"); break;
                    case '\n':
                    case '\r': text.PushBack(' '); break;
                    default: text.PushBack(c); break;
                }
            }
        }

        /// <summary>设置带名字的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="name">名字。</param>
        static void SetNamedError(String* error, const char* prefix, const String& name)
        {
            if (error == nullptr) { return; }
            String text(prefix);
            text.Append(name);
            *error = std::move(text);
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_CSHARPEMITTER_H
