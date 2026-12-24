#pragma once

// ============================================================================
//  ASL/CodeDom/JavaEmitter.h
//  Java POJO 代码生成 —— 私有字段 + 无参构造 + getter/setter 的类
//
//  生成内容
//  --------------------------------------------------------------------------
//  * 可选 package 声明（点分子段逐一校验）；
//  * 使用 List 类型时自动追加 <c>import java.util.List;</c>；
//  * 类注释（// 行）、私有字段、无参构造、按字段生成的 getter/setter
//    （boolean 字段 getter 以 is 开头，其余以 get 开头）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  包名/类名/字段名非法、字段缺类型或重名时返回 false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>Java 字段描述。</summary>
    struct JavaField final
    {
        /// <summary>字段类型（常用语言类型名或 Java 类型名）。</summary>
        String Type;
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>字段注释（// 行）。</summary>
        String Comment;
    };

    /// <summary>Java 类描述。</summary>
    struct JavaClass final
    {
        /// <summary>包名（可为空表示默认包，非空时用点分隔各段标识符）。</summary>
        String Package;
        /// <summary>类名。</summary>
        String Name;
        /// <summary>类注释。</summary>
        String Comment;
        /// <summary>字段列表。</summary>
        Collections::List<JavaField> Fields;
    };

    /// <summary>Java POJO 代码生成器。</summary>
    class JavaEmitter final
    {
    public:
        /// <summary>生成 Java 类源码。</summary>
        /// <param name="descriptor">类描述。</param>
        /// <param name="output">输出：生成的源码；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const JavaClass& descriptor, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!descriptor.Package.IsEmpty() &&
                !IsValidDottedName(StringView(descriptor.Package)))
            {
                return Fail(error, "invalid package name: ", descriptor.Package);
            }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                return Fail(error, "invalid class name: ", descriptor.Name);
            }
            bool needsList = false;
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const JavaField& field = descriptor.Fields[i];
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
                if (MapType(StringView(field.Type)).Contains(StringView("List<")))
                {
                    needsList = true;
                }
            }

            String text;
            if (!descriptor.Package.IsEmpty())
            {
                text.Append(String("package "));
                text.Append(descriptor.Package);
                text.Append(String(";\n\n"));
            }
            if (needsList)
            {
                text.Append(String("import java.util.List;\n\n"));
            }
            if (!descriptor.Comment.IsEmpty())
            {
                text.Append(String("// "));
                text.Append(descriptor.Comment);
                text.PushBack('\n');
            }
            text.Append(String("public class "));
            text.Append(descriptor.Name);
            text.Append(String(" {\n"));
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const JavaField& field = descriptor.Fields[i];
                if (!field.Comment.IsEmpty())
                {
                    text.Append(String("    // "));
                    text.Append(field.Comment);
                    text.PushBack('\n');
                }
                text.Append(String("    private "));
                text.Append(MapType(StringView(field.Type)));
                text.PushBack(' ');
                text.Append(field.Name);
                text.Append(String(";\n"));
            }
            if (!descriptor.Fields.IsEmpty()) { text.PushBack('\n'); }
            text.Append(String("    public "));
            text.Append(descriptor.Name);
            text.Append(String("() {\n    }\n"));
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const JavaField& field = descriptor.Fields[i];
                const String mapped = MapType(StringView(field.Type));
                const String suffix = Capitalize(StringView(field.Name));
                const bool booleanType = mapped == String("boolean");
                text.Append(String("\n    public "));
                text.Append(mapped);
                text.PushBack(' ');
                text.Append(booleanType ? String("is") : String("get"));
                text.Append(suffix);
                text.Append(String("() {\n        return "));
                text.Append(field.Name);
                text.Append(String(";\n    }\n\n    public void set"));
                text.Append(suffix);
                text.PushBack('(');
                text.Append(mapped);
                text.PushBack(' ');
                text.Append(field.Name);
                text.Append(String(") {\n        this."));
                text.Append(field.Name);
                text.Append(String(" = "));
                text.Append(field.Name);
                text.Append(String(";\n    }\n"));
            }
            text.Append(String("}\n"));
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 Java 类型。</summary>
        /// <param name="type">类型名（支持 "T[]" 列表后缀）。</param>
        /// <returns>Java 类型名。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            if (type.Length() > 2 && type[type.Length() - 2] == '[' &&
                type[type.Length() - 1] == ']')
            {
                return String("List<") + Boxed(MapType(
                    type.SubView(0, type.Length() - 2).Trim())) + String(">");
            }
            if (type == StringView("Int8") || type == StringView("Byte")) { return String("byte"); }
            if (type == StringView("Int16")) { return String("short"); }
            if (type == StringView("Int32")) { return String("int"); }
            if (type == StringView("Int64")) { return String("long"); }
            if (type == StringView("UInt8") || type == StringView("UInt16")) { return String("int"); }
            if (type == StringView("UInt32") || type == StringView("UInt64")) { return String("long"); }
            if (type == StringView("Float32")) { return String("float"); }
            if (type == StringView("Float64")) { return String("double"); }
            if (type == StringView("Boolean")) { return String("boolean"); }
            if (type == StringView("String") || type == StringView("DateTime")) { return String("String"); }
            if (type == StringView("Bytes")) { return String("byte[]"); }
            if (type == StringView("Object")) { return String("Object"); }
            return String(type);
        }

        /// <summary>判断是否为合法 Java 标识符（字母/下划线/美元符开头，后接字母/数字/下划线/美元符）。</summary>
        /// <param name="name">标识符文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidIdentifier(StringView name) noexcept
        {
            if (name.IsEmpty()) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                const char ch = name[i];
                const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                   ch == '_' || ch == '$';
                const bool digit = ch >= '0' && ch <= '9';
                if (i == 0 ? !alpha : !(alpha || digit)) { return false; }
            }
            return true;
        }

    private:
        /// <summary>把基本类型装箱为泛型参数可用类型。</summary>
        /// <param name="type">基本类型名。</param>
        /// <returns>装箱类型名；非基本类型原样返回。</returns>
        [[nodiscard]] static String Boxed(const String& type)
        {
            if (type == String("int")) { return String("Integer"); }
            if (type == String("long")) { return String("Long"); }
            if (type == String("short")) { return String("Short"); }
            if (type == String("byte")) { return String("Byte"); }
            if (type == String("float")) { return String("Float"); }
            if (type == String("double")) { return String("Double"); }
            if (type == String("boolean")) { return String("Boolean"); }
            if (type == String("char")) { return String("Character"); }
            return type;
        }

        /// <summary>判断点分名称每段是否均为合法标识符。</summary>
        /// <param name="name">点分名称。</param>
        /// <returns>全部段合法且非空返回 true。</returns>
        [[nodiscard]] static bool IsValidDottedName(StringView name) noexcept
        {
            if (name.IsEmpty()) { return false; }
            SizeType position = 0;
            while (position <= name.Length())
            {
                SizeType dot = position;
                while (dot < name.Length() && name[dot] != '.') { ++dot; }
                if (!IsValidIdentifier(name.SubView(position, dot - position))) { return false; }
                if (dot >= name.Length()) { break; }
                position = dot + 1;
            }
            return true;
        }

        /// <summary>首字母大写（ASCII）。</summary>
        /// <param name="name">名称。</param>
        /// <returns>首字母大写后的新文本。</returns>
        [[nodiscard]] static String Capitalize(StringView name)
        {
            String output(name);
            if (!output.IsEmpty() && output[0] >= 'a' && output[0] <= 'z')
            {
                output[0] = static_cast<char>(output[0] - 'a' + 'A');
            }
            return output;
        }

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
