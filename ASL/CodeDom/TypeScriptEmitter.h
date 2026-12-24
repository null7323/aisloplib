// ============================================================================
//  ASL/CodeDom/TypeScriptEmitter.h
//  TypeScript 接口生成器：把类型描述渲染成 .d.ts 风格的 interface
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CSharpEmitter 解决了 .NET 客户端，但 Web 前端更需要 TypeScript 类型：
//  fetch 回来的 JSON 没有类型就是 any，字段改名时编译器不会报错。本文件把
//  内部 schema 直接生成为 `export interface`，可选字段用 `?`、只读字段加
//  `readonly`，并保留中文注释，方便前端直接 import。
//
//  生成内容
//  --------------------------------------------------------------------------
//    * 可选 `export` 前缀与 2 空格缩进；
//    * 接口级块注释 `/** ... */` 与字段级行注释 `// ...`（在字段上方）；
//    * 字段：`readonly 名字?: 类型;`，顺序与输入一致；
//    * 类型映射：ASL 概念类型 → number/string/boolean 等，未知类型原样保留；
//    * 末尾空行固定为一个（便于把多个接口拼进同一文件）。
// ============================================================================
#ifndef ASL_CODEDOM_TYPESCRIPTEMITTER_H
#define ASL_CODEDOM_TYPESCRIPTEMITTER_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "CodeBuilder.h"

#include <utility>

namespace ASL::CodeDom
{
    /// <summary>TypeScript 字段描述。</summary>
    struct TypeScriptField
    {
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>类型（ASL 概念名或任意 TS 类型文本）。</summary>
        String Type;
        /// <summary>是否可选（输出 `?`）。</summary>
        bool Optional = false;
        /// <summary>是否只读（输出 `readonly`）。</summary>
        bool Readonly = false;
        /// <summary>字段注释（输出为上一行的 // 注释）。</summary>
        String Comment;
    };

    /// <summary>TypeScript 接口描述。</summary>
    struct TypeScriptInterface
    {
        /// <summary>接口名。</summary>
        String Name;
        /// <summary>接口注释（输出为 /** ... */）。</summary>
        String Comment;
        /// <summary>字段列表。</summary>
        Collections::List<TypeScriptField> Fields;
        /// <summary>是否加 export 前缀。</summary>
        bool Export = true;
    };

    /// <summary>TypeScript 接口生成器。</summary>
    class TypeScriptEmitter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TypeScriptEmitter() = delete;

        /// <summary>渲染一个接口。</summary>
        /// <param name="descriptor">接口描述。</param>
        /// <param name="output">输出文本；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Emit(const TypeScriptInterface& descriptor, String& output,
                         String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                SetNamedError(error, "接口名不是合法标识符：", descriptor.Name);
                return false;
            }
            for (SizeType index = 0; index < descriptor.Fields.Count(); ++index)
            {
                const TypeScriptField& field = descriptor.Fields[index];
                if (!IsValidIdentifier(StringView(field.Name)))
                {
                    SetNamedError(error, "字段名不是合法标识符：", field.Name);
                    return false;
                }
                if (field.Type.IsEmpty())
                {
                    SetNamedError(error, "字段缺少类型：", field.Name);
                    return false;
                }
                for (SizeType other = 0; other < index; ++other)
                {
                    if (descriptor.Fields[other].Name == field.Name)
                    {
                        SetNamedError(error, "字段名重复：", field.Name);
                        return false;
                    }
                }
            }

            CodeWriter writer(String("\n"), 2);
            if (!descriptor.Comment.IsEmpty())
            {
                writer.Line(String("/**"));
                String comment(" * ");
                AppendComment(comment, descriptor.Comment);
                writer.Line(comment);
                writer.Line(String(" */"));
            }
            String header;
            if (descriptor.Export) { header.Append("export "); }
            header.Append("interface ");
            header.Append(descriptor.Name);
            header.Append(" {");
            writer.Line(header);
            writer.Indent();
            for (SizeType index = 0; index < descriptor.Fields.Count(); ++index)
            {
                const TypeScriptField& field = descriptor.Fields[index];
                if (!field.Comment.IsEmpty())
                {
                    String comment("// ");
                    AppendComment(comment, field.Comment);
                    writer.Line(comment);
                }
                String line;
                if (field.Readonly) { line.Append("readonly "); }
                line.Append(field.Name);
                if (field.Optional) { line.PushBack('?'); }
                line.Append(": ");
                line.Append(MapType(StringView(field.Type)));
                line.PushBack(';');
                writer.Line(line);
            }
            writer.Unindent();
            writer.Line(String("}"));
            writer.BlankLine();
            output = writer.Text();
            return true;
        }

        /// <summary>ASL 概念类型映射为 TypeScript 类型。</summary>
        /// <param name="type">类型名（可带 [] 或 &lt;&gt; 后缀）。</param>
        /// <returns>映射后的类型；未知类型原样返回。</returns>
        static String MapType(StringView type)
        {
            const String name(type.Trim());
            // 保留数组后缀：Int32[] → number[]
            if (name.EndsWith(String("[]")))
            {
                const String inner(name.Data(), name.Length() - 2);
                String mapped = MapScalar(StringView(inner));
                mapped.Append("[]");
                return mapped;
            }
            return MapScalar(StringView(name));
        }

        /// <summary>是否为合法 TypeScript 标识符。</summary>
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
                    if (!letter && c != '_' && c != '$') { return false; }
                    continue;
                }
                if (!letter && !digit && c != '_' && c != '$') { return false; }
            }
            return true;
        }

    private:
        /// <summary>标量类型映射。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>TS 类型名。</returns>
        static String MapScalar(StringView type)
        {
            const String name(type.Trim());
            if (name == String("Int8") || name == String("UInt8") ||
                name == String("Int16") || name == String("UInt16") ||
                name == String("Int32") || name == String("UInt32") ||
                name == String("Int64") || name == String("UInt64") ||
                name == String("Float32") || name == String("Float64"))
            {
                return String("number");
            }
            if (name == String("Boolean")) { return String("boolean"); }
            if (name == String("String")) { return String("string"); }
            if (name == String("Bytes")) { return String("Uint8Array"); }
            if (name == String("DateTime")) { return String("Date"); }
            if (name == String("Object")) { return String("unknown"); }
            return name;
        }

        /// <summary>把注释文本压成单行（换行替换为空格）。</summary>
        /// <param name="target">目标文本。</param>
        /// <param name="value">原注释。</param>
        static void AppendComment(String& target, const String& value)
        {
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char c = value[index];
                if (c == '\n' || c == '\r')
                {
                    if (target.Length() > 0 && target[target.Length() - 1] == ' ') { continue; }
                    target.PushBack(' ');
                    continue;
                }
                target.PushBack(c);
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

#endif  // ASL_CODEDOM_TYPESCRIPTEMITTER_H
