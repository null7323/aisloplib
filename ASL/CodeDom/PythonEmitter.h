#pragma once

// ============================================================================
//  ASL/CodeDom/PythonEmitter.h
//  Python dataclass 代码生成 —— 输出带类型注解与可选字段默认值的数据类
//
//  生成内容
//  --------------------------------------------------------------------------
//  * 固定导入头：dataclasses.dataclass 与 typing.{Any, List, Optional}；
//  * @dataclass 装饰的 class（可带单个基类），类注释输出为三引号文档串；
//  * 字段：<c>name: type</c>，注释以行尾 <c>#</c> 形式输出；
//    可选字段自动包装 Optional[...] 并追加 <c>= None</c>（显式 Default 优先）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  类名/基类/字段名非法、字段缺类型或重名时返回 false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>Python dataclass 字段描述。</summary>
    struct PythonField final
    {
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>字段类型（常用语言类型名或 Python 类型名）。</summary>
        String Type;
        /// <summary>显式默认值源码文本；为空且 Optional 为 true 时输出 None。</summary>
        String Default;
        /// <summary>字段注释（行尾 # 注释）。</summary>
        String Comment;
        /// <summary>是否包装为 Optional[T]。</summary>
        bool Optional = false;
    };

    /// <summary>Python dataclass 描述。</summary>
    struct PythonClass final
    {
        /// <summary>类名。</summary>
        String Name;
        /// <summary>类文档注释。</summary>
        String Comment;
        /// <summary>可选基类名（为空表示无基类）。</summary>
        String Base;
        /// <summary>字段列表。</summary>
        Collections::List<PythonField> Fields;
    };

    /// <summary>Python dataclass 代码生成器。</summary>
    class PythonEmitter final
    {
    public:
        /// <summary>生成 Python dataclass 源码。</summary>
        /// <param name="descriptor">数据类描述。</param>
        /// <param name="output">输出：生成的源码；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const PythonClass& descriptor, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(descriptor.Name)))
            {
                return Fail(error, "invalid class name: ", descriptor.Name);
            }
            if (!descriptor.Base.IsEmpty() &&
                !IsValidIdentifier(StringView(descriptor.Base)))
            {
                return Fail(error, "invalid base name: ", descriptor.Base);
            }
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const PythonField& field = descriptor.Fields[i];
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

            String text(
                "from dataclasses import dataclass\n"
                "from typing import Any, List, Optional\n"
                "\n"
                "\n"
                "@dataclass\n"
                "class ");
            text.Append(descriptor.Name);
            if (!descriptor.Base.IsEmpty())
            {
                text.PushBack('(');
                text.Append(descriptor.Base);
                text.PushBack(')');
            }
            text.Append(String(":\n"));
            if (!descriptor.Comment.IsEmpty())
            {
                text.Append(String("    \"\"\""));
                text.Append(descriptor.Comment);
                text.Append(String("\"\"\"\n"));
            }
            if (!descriptor.Comment.IsEmpty() && !descriptor.Fields.IsEmpty())
            {
                text.PushBack('\n');
            }
            if (descriptor.Fields.IsEmpty())
            {
                text.Append(String("    pass\n"));
            }
            for (SizeType i = 0; i < descriptor.Fields.Count(); ++i)
            {
                const PythonField& field = descriptor.Fields[i];
                text.Append(String("    "));
                text.Append(field.Name);
                text.Append(String(": "));
                String mapped = MapType(StringView(field.Type));
                if (field.Optional && !mapped.StartsWith(StringView("Optional[")))
                {
                    mapped = String("Optional[") + mapped + String("]");
                }
                text.Append(mapped);
                if (!field.Default.IsEmpty())
                {
                    text.Append(String(" = "));
                    text.Append(field.Default);
                }
                else if (field.Optional)
                {
                    text.Append(String(" = None"));
                }
                if (!field.Comment.IsEmpty())
                {
                    text.Append(String("  # "));
                    text.Append(field.Comment);
                }
                text.PushBack('\n');
            }
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 Python 类型注解。</summary>
        /// <param name="type">类型名（支持 "T[]" 列表后缀）。</param>
        /// <returns>Python 类型文本。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            if (type.Length() > 2 && type[type.Length() - 2] == '[' &&
                type[type.Length() - 1] == ']')
            {
                return String("List[") + MapType(type.SubView(0, type.Length() - 2).Trim()) +
                       String("]");
            }
            if (type == StringView("Int8") || type == StringView("Int16") ||
                type == StringView("Int32") || type == StringView("Int64") ||
                type == StringView("UInt8") || type == StringView("UInt16") ||
                type == StringView("UInt32") || type == StringView("UInt64") ||
                type == StringView("Byte"))
            {
                return String("int");
            }
            if (type == StringView("Float32") || type == StringView("Float64"))
            {
                return String("float");
            }
            if (type == StringView("Boolean")) { return String("bool"); }
            if (type == StringView("String") || type == StringView("DateTime"))
            {
                return String("str");
            }
            if (type == StringView("Bytes")) { return String("bytes"); }
            if (type == StringView("Object")) { return String("Any"); }
            return String(type);
        }

        /// <summary>判断是否为合法 Python 标识符（字母或下划线开头，后接字母/数字/下划线）。</summary>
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
