#pragma once

// ============================================================================
//  ASL/CodeDom/GraphQlEmitter.h
//  GraphQL SDL 代码生成 —— 输出对象/输入类型与枚举定义
//
//  生成内容
//  --------------------------------------------------------------------------
//  * 类型：可选三引号描述块，<c>type Name { ... }</c> 或 <c>input Name { ... }</c>；
//  * 字段：可选描述块、参数列表（<c>name: Type = default</c>）、返回类型与
//    非空标记 <c>!</c>；数组后缀 "T[]" 映射为 <c>[T]</c>；
//  * 枚举：可选描述块，成员每行一个。
//
//  失败语义
//  --------------------------------------------------------------------------
//  类型名/字段名/参数名/枚举值非法、缺少字段或字段/参数/枚举值重复时返回
//  false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>GraphQL 字段参数描述。</summary>
    struct GraphQlArgument final
    {
        /// <summary>参数名。</summary>
        String Name;
        /// <summary>参数类型（常用语言类型名或 GraphQL 类型名）。</summary>
        String Type;
        /// <summary>是否非空（追加 !）。</summary>
        bool NonNull = false;
        /// <summary>默认值源码文本；为空则不输出。</summary>
        String DefaultValue;
    };

    /// <summary>GraphQL 字段描述。</summary>
    struct GraphQlField final
    {
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>字段类型（支持 "T[]" 列表后缀）。</summary>
        String Type;
        /// <summary>是否非空（追加 !）。</summary>
        bool NonNull = false;
        /// <summary>字段描述。</summary>
        String Description;
        /// <summary>参数列表。</summary>
        Collections::List<GraphQlArgument> Arguments;
    };

    /// <summary>GraphQL 对象或输入类型描述。</summary>
    struct GraphQlType final
    {
        /// <summary>类型名。</summary>
        String Name;
        /// <summary>类型描述。</summary>
        String Description;
        /// <summary>为 true 时输出 input 定义，否则输出 type 定义。</summary>
        bool Input = false;
        /// <summary>字段列表（至少一个）。</summary>
        Collections::List<GraphQlField> Fields;
    };

    /// <summary>GraphQL 枚举描述。</summary>
    struct GraphQlEnum final
    {
        /// <summary>枚举名。</summary>
        String Name;
        /// <summary>枚举描述。</summary>
        String Description;
        /// <summary>枚举值列表（至少一个，均为合法标识符）。</summary>
        Collections::List<String> Values;
    };

    /// <summary>GraphQL SDL 代码生成器。</summary>
    class GraphQlEmitter final
    {
    public:
        /// <summary>生成 GraphQL 对象 / 输入类型定义。</summary>
        /// <param name="descriptor">类型描述。</param>
        /// <param name="output">输出：SDL 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const GraphQlType& descriptor, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                return Fail(error, "invalid type name: ", descriptor.Name);
            }
            if (descriptor.Fields.IsEmpty())
            {
                return Fail(error, "type requires at least one field: ", descriptor.Name);
            }
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const GraphQlField& field = descriptor.Fields[i];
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
                for (SizeType a = 0; a < field.Arguments.Count(); ++a)
                {
                    const GraphQlArgument& argument = field.Arguments[a];
                    if (!IsValidIdentifier(StringView(argument.Name)))
                    {
                        return Fail(error, "invalid argument name: ", argument.Name);
                    }
                    if (argument.Type.IsEmpty())
                    {
                        return Fail(error, "argument missing type: ", argument.Name);
                    }
                    for (SizeType b = 0; b < a; ++b)
                    {
                        if (field.Arguments[b].Name == argument.Name)
                        {
                            return Fail(error, "duplicate argument: ", argument.Name);
                        }
                    }
                }
            }

            String text;
            if (!descriptor.Description.IsEmpty())
            {
                text.Append(String("\"\"\""));
                text.Append(descriptor.Description);
                text.Append(String("\"\"\"\n"));
            }
            text.Append(descriptor.Input ? String("input ") : String("type "));
            text.Append(descriptor.Name);
            text.Append(String(" {\n"));
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const GraphQlField& field = descriptor.Fields[i];
                if (!field.Description.IsEmpty())
                {
                    text.Append(String("  \"\"\""));
                    text.Append(field.Description);
                    text.Append(String("\"\"\"\n"));
                }
                text.Append(String("  "));
                text.Append(field.Name);
                if (!field.Arguments.IsEmpty())
                {
                    text.PushBack('(');
                    for (SizeType a = 0; a < field.Arguments.Count(); ++a)
                    {
                        if (a > 0) { text.Append(String(", ")); }
                        const GraphQlArgument& argument = field.Arguments[a];
                        text.Append(argument.Name);
                        text.Append(String(": "));
                        text.Append(MapType(StringView(argument.Type)));
                        if (argument.NonNull) { text.PushBack('!'); }
                        if (!argument.DefaultValue.IsEmpty())
                        {
                            text.Append(String(" = "));
                            text.Append(argument.DefaultValue);
                        }
                    }
                    text.PushBack(')');
                }
                text.Append(String(": "));
                text.Append(MapType(StringView(field.Type)));
                if (field.NonNull) { text.PushBack('!'); }
                text.PushBack('\n');
            }
            text.Append(String("}\n"));
            output = std::move(text);
            return true;
        }

        /// <summary>生成 GraphQL 枚举定义。</summary>
        /// <param name="descriptor">枚举描述。</param>
        /// <param name="output">输出：SDL 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool EmitEnum(const GraphQlEnum& descriptor, String& output,
                                           String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                return Fail(error, "invalid enum name: ", descriptor.Name);
            }
            if (descriptor.Values.IsEmpty())
            {
                return Fail(error, "enum requires at least one value: ", descriptor.Name);
            }
            for (SizeType i = 0; i < descriptor.Values.Count(); ++i)
            {
                if (!IsValidIdentifier(StringView(descriptor.Values[i])))
                {
                    return Fail(error, "invalid enum value: ", descriptor.Values[i]);
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (descriptor.Values[j] == descriptor.Values[i])
                    {
                        return Fail(error, "duplicate enum value: ", descriptor.Values[i]);
                    }
                }
            }
            String text;
            if (!descriptor.Description.IsEmpty())
            {
                text.Append(String("\"\"\""));
                text.Append(descriptor.Description);
                text.Append(String("\"\"\"\n"));
            }
            text.Append(String("enum "));
            text.Append(descriptor.Name);
            text.Append(String(" {\n"));
            for (SizeType i = 0; i < descriptor.Values.Count(); ++i)
            {
                text.Append(String("  "));
                text.Append(descriptor.Values[i]);
                text.PushBack('\n');
            }
            text.Append(String("}\n"));
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 GraphQL 类型（不含非空标记）。</summary>
        /// <param name="type">类型名（支持 "T[]" 列表后缀）。</param>
        /// <returns>GraphQL 类型文本。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            if (type.Length() > 2 && type[type.Length() - 2] == '[' &&
                type[type.Length() - 1] == ']')
            {
                return String("[") + MapType(type.SubView(0, type.Length() - 2).Trim()) +
                       String("]");
            }
            if (type == StringView("Int8") || type == StringView("Int16") ||
                type == StringView("Int32") || type == StringView("Int64") ||
                type == StringView("UInt8") || type == StringView("UInt16") ||
                type == StringView("UInt32") || type == StringView("UInt64") ||
                type == StringView("Byte"))
            {
                return String("Int");
            }
            if (type == StringView("Float32") || type == StringView("Float64"))
            {
                return String("Float");
            }
            if (type == StringView("Boolean")) { return String("Boolean"); }
            if (type == StringView("String") || type == StringView("DateTime"))
            {
                return String("String");
            }
            if (type == StringView("ID")) { return String("ID"); }
            if (type == StringView("Object")) { return String("String"); }
            return String(type);
        }

        /// <summary>判断是否为合法 GraphQL 标识符（字母或下划线开头）。</summary>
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
