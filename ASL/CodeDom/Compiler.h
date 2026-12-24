#pragma once

// ============================================================================
//  ASL/CodeDom/Compiler.h
//  CodeDOM 与 C# 代码生成 —— 对应 System.CodeDom.Compiler
//
//  内容
//  --------------------------------------------------------------------------
//    CodeCompileUnit / CodeNamespace / CodeTypeDeclaration
//    CodeMemberField / CodeMemberMethod / CodeMemberProperty
//    语句：赋值、表达式、返回、变量声明、if/else、for、while、foreach、片段
//    表达式：字面量、字段/属性引用、方法调用、二元运算、new、片段
//    CodeDomProvider / CSharpCodeProvider（生成 C# 源码）
//
//  说明
//  --------------------------------------------------------------------------
//  * 只做**代码生成**（DOM → 文本），不做编译；C++ 没有 C# 编译器可用，
//    这也是 .NET 的 CodeDom 在 Linux 上的处境类似之处；
//  * 生成的是合法的 C# 4+ 语法，用于生成 DTO、接口桩、代码片段。
//
//  用法
//  --------------------------------------------------------------------------
//      CodeCompileUnit unit;
//      CodeNamespace& ns = unit.AddNamespace("Demo");
//      CodeTypeDeclaration& type = ns.AddType("Person");
//      type.AddField("string", "Name");
//      CodeMemberMethod& greet = type.AddMethod("string", "Greet");
//      greet.AddStatement(CodeStatement::Return(
//          CodeExpression::Snippet("$\"Hello, {Name}\"")));
//
//      CSharpCodeProvider provider;
//      String source = provider.GenerateCodeFromCompileUnit(unit);
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Runtime/Convert.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Memory/Pointer.h"
#include "CompilerParameters.h"

#include <utility>

namespace ASL::CodeDom
{
    /// <summary>类型 <c>CodeDomException</c>：职责与用法见下列公开成员。</summary>
    class CodeDomException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>CodeDomException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CodeDomException(String text) noexcept : Runtime::SystemException(std::move(text)) {}
    };

    // ========================================================================
    //  CodeExpression
    // ========================================================================
    /// <summary>类型 <c>CodeExpression</c>：职责与用法见下列公开成员。</summary>
    class CodeExpression
    {
    public:
        /// <summary>提供 <c>~CodeExpression</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~CodeExpression() = default;
        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String Emit() const = 0;

        /// <summary>提供 <c>Snippet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Snippet(const String& text);
        /// <summary>提供 <c>Literal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Literal(Int64 value);
        /// <summary>提供 <c>Literal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Literal(double value);
        /// <summary>提供 <c>Literal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Literal(bool value);
        /// <summary>提供 <c>Literal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Literal(const String& value);
        /// <summary>提供 <c>Literal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Literal(const char* value);
        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Null();
        /// <summary>函数 <c>Field</c>：按参数完成对应操作。</summary>
        /// <param name="target">输入参数 <c>target</c>。</param>
        /// <param name="fieldName">输入参数 <c>fieldName</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Field(const String& target,
                                                                         const String& fieldName);
        /// <summary>函数 <c>Property</c>：按参数完成对应操作。</summary>
        /// <param name="target">输入参数 <c>target</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Property(const String& target,
                                                                           const String& name);
        /// <summary>函数 <c>Invoke</c>：按参数完成对应操作。</summary>
        /// <param name="target">输入参数 <c>target</c>。</param>
        /// <param name="methodName">输入参数 <c>methodName</c>。</param>
        /// <param name="arguments">输入参数 <c>arguments</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Invoke(
            const String& target, const String& methodName,
            const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments);
        /// <summary>函数 <c>Binary</c>：按参数完成对应操作。</summary>
        /// <param name="operation">输入参数 <c>operation</c>。</param>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> Binary(
            const String& operation, const Memory::SharedPointer<CodeExpression>& left,
            const Memory::SharedPointer<CodeExpression>& right);
        /// <summary>函数 <c>New</c>：按参数完成对应操作。</summary>
        /// <param name="typeName">输入参数 <c>typeName</c>。</param>
        /// <param name="arguments">输入参数 <c>arguments</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeExpression> New(
            const String& typeName,
            const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments);
    };

    namespace Implementation
    {
        /// <summary>类型 <c>SnippetExpression</c>：职责与用法见下列公开成员。</summary>
        class SnippetExpression : public CodeExpression
        {
        public:
            /// <summary>提供 <c>SnippetExpression</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit SnippetExpression(String text) : value(std::move(text)) {}
            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Emit() const override { return value; }

        private:
            /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
            String value;
        };

        /// <summary>类型 <c>LiteralExpression</c>：职责与用法见下列公开成员。</summary>
        class LiteralExpression : public CodeExpression
        {
        public:
            /// <summary>提供 <c>LiteralExpression</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit LiteralExpression(String text) : value(std::move(text)) {}
            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Emit() const override { return value; }

        private:
            /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
            String value;
        };

        /// <summary>类型 <c>ReferenceExpression</c>：职责与用法见下列公开成员。</summary>
        class ReferenceExpression : public CodeExpression
        {
        public:
            /// <summary>提供 <c>ReferenceExpression</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="targetValue">其类型与用途由方法签名决定。</param>
            /// <param name="memberValue">其类型与用途由方法签名决定。</param>
            /// <param name="separator">分隔符。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ReferenceExpression(String targetValue, String memberValue, const char* separator)
                : target(std::move(targetValue))
                , member(std::move(memberValue))
                , join(separator)
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Emit() const override
            {
                if (target.IsEmpty())
                {
                    return member;
                }
                return target + String(join) + member;
            }

        private:
            /// <summary>保存 <c>target</c> 的状态；类型与取值范围见声明。</summary>
            String target;
            /// <summary>保存 <c>member</c> 的状态；类型与取值范围见声明。</summary>
            String member;
            /// <summary>保存 <c>join</c> 的状态；类型与取值范围见声明。</summary>
            const char* join;
        };

        /// <summary>类型 <c>InvokeExpression</c>：职责与用法见下列公开成员。</summary>
        class InvokeExpression : public CodeExpression
        {
        public:
            /// <summary>函数 <c>InvokeExpression</c>：按参数完成对应操作。</summary>
            /// <param name="targetValue">输入参数 <c>targetValue</c>。</param>
            /// <param name="methodValue">输入参数 <c>methodValue</c>。</param>
            /// <param name="args">输入参数 <c>args</c>。</param>
            /// <returns>操作结果。</returns>
            InvokeExpression(String targetValue, String methodValue,
                             const Collections::List<Memory::SharedPointer<CodeExpression>>& args)
                : target(std::move(targetValue))
                , method(std::move(methodValue))
                , arguments(args)
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Emit() const override
            {
                StringBuilder builder;
                if (!target.IsEmpty())
                {
                    builder.Append(target);
                    builder.Append('.');
                }
                builder.Append(method);
                builder.Append('(');
                for (SizeType i = 0; i < arguments.Count(); ++i)
                {
                    if (i > 0)
                    {
                        builder.Append(", ");
                    }
                    builder.Append(arguments[i]->Emit());
                }
                builder.Append(')');
                return builder.ToStringMove();
            }

        private:
            /// <summary>保存 <c>target</c> 的状态；类型与取值范围见声明。</summary>
            String target;
            /// <summary>保存 <c>method</c> 的状态；类型与取值范围见声明。</summary>
            String method;
            /// <summary>保存 <c>arguments</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeExpression>> arguments;
        };

        /// <summary>类型 <c>BinaryExpression</c>：职责与用法见下列公开成员。</summary>
        class BinaryExpression : public CodeExpression
        {
        public:
            /// <summary>函数 <c>BinaryExpression</c>：按参数完成对应操作。</summary>
            /// <param name="operationValue">输入参数 <c>operationValue</c>。</param>
            /// <param name="leftValue">输入参数 <c>leftValue</c>。</param>
            /// <param name="rightValue">输入参数 <c>rightValue</c>。</param>
            /// <returns>操作结果。</returns>
            BinaryExpression(String operationValue,
                             Memory::SharedPointer<CodeExpression> leftValue,
                             Memory::SharedPointer<CodeExpression> rightValue)
                : operation(std::move(operationValue))
                , left(std::move(leftValue))
                , right(std::move(rightValue))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Emit() const override
            {
                return String("(") + left->Emit() + String(" ") + operation + String(" ") +
                       right->Emit() + String(")");
            }

        private:
            /// <summary>保存 <c>operation</c> 的状态；类型与取值范围见声明。</summary>
            String operation;
            /// <summary>保存 <c>left</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> left;
            /// <summary>保存 <c>right</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> right;
        };

        /// <summary>类型 <c>ObjectCreationExpression</c>：职责与用法见下列公开成员。</summary>
        class ObjectCreationExpression : public CodeExpression
        {
        public:
            /// <summary>函数 <c>ObjectCreationExpression</c>：按参数完成对应操作。</summary>
            /// <param name="typeValue">输入参数 <c>typeValue</c>。</param>
            /// <param name="args">输入参数 <c>args</c>。</param>
            /// <returns>操作结果。</returns>
            ObjectCreationExpression(String typeValue,
                                     const Collections::List<Memory::SharedPointer<CodeExpression>>& args)
                : typeName(std::move(typeValue))
                , arguments(args)
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Emit() const override
            {
                StringBuilder builder;
                builder.Append("new ");
                builder.Append(typeName);
                builder.Append('(');
                for (SizeType i = 0; i < arguments.Count(); ++i)
                {
                    if (i > 0)
                    {
                        builder.Append(", ");
                    }
                    builder.Append(arguments[i]->Emit());
                }
                builder.Append(')');
                return builder.ToStringMove();
            }

        private:
            /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
            String typeName;
            /// <summary>保存 <c>arguments</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeExpression>> arguments;
        };
    }  // namespace Implementation

    /// <summary>函数 <c>Snippet</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Snippet(const String& text)
    {
        return Memory::MakeShared<Implementation::SnippetExpression>(text);
    }

    /// <summary>函数 <c>Literal</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(Int64 value)
    {
        return Memory::MakeShared<Implementation::LiteralExpression>(
            Runtime::Convert::ToString(value));
    }

    /// <summary>函数 <c>Literal</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(double value)
    {
        return Memory::MakeShared<Implementation::LiteralExpression>(
            Runtime::Convert::ToString(value) + String("d"));
    }

    /// <summary>函数 <c>Literal</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(bool value)
    {
        return Memory::MakeShared<Implementation::LiteralExpression>(
            value ? String("true") : String("false"));
    }

    /// <summary>函数 <c>Literal</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(const String& value)
    {
        StringBuilder builder;
        builder.Append('"');
        for (SizeType i = 0; i < value.Length(); ++i)
        {
            const char character = value[i];
            switch (character)
            {
            case '\\': builder.Append("\\\\"); break;
            case '"':  builder.Append("\\\""); break;
            case '\n': builder.Append("\\n"); break;
            case '\r': builder.Append("\\r"); break;
            case '\t': builder.Append("\\t"); break;
            default:   builder.Append(character); break;
            }
        }
        builder.Append('"');
        return Memory::MakeShared<Implementation::LiteralExpression>(builder.ToString());
    }

    /// <summary>函数 <c>Literal</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(const char* value)
    {
        return Literal(String(value == nullptr ? "" : value));
    }

    /// <summary>函数 <c>Null</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Null()
    {
        return Memory::MakeShared<Implementation::LiteralExpression>(String("null"));
    }

    /// <summary>函数 <c>Field</c>：按参数完成对应操作。</summary>
    /// <param name="target">输入参数 <c>target</c>。</param>
    /// <param name="fieldName">输入参数 <c>fieldName</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Field(const String& target,
                                                                       const String& fieldName)
    {
        return Memory::MakeShared<Implementation::ReferenceExpression>(target, fieldName, ".");
    }

    /// <summary>函数 <c>Property</c>：按参数完成对应操作。</summary>
    /// <param name="target">输入参数 <c>target</c>。</param>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Property(const String& target,
                                                                          const String& name)
    {
        return Memory::MakeShared<Implementation::ReferenceExpression>(target, name, ".");
    }

    /// <summary>函数 <c>Invoke</c>：按参数完成对应操作。</summary>
    /// <param name="target">输入参数 <c>target</c>。</param>
    /// <param name="methodName">输入参数 <c>methodName</c>。</param>
    /// <param name="arguments">输入参数 <c>arguments</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Invoke(
        const String& target, const String& methodName,
        const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments)
    {
        return Memory::MakeShared<Implementation::InvokeExpression>(target, methodName, arguments);
    }

    /// <summary>函数 <c>Binary</c>：按参数完成对应操作。</summary>
    /// <param name="operation">输入参数 <c>operation</c>。</param>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::Binary(
        const String& operation, const Memory::SharedPointer<CodeExpression>& left,
        const Memory::SharedPointer<CodeExpression>& right)
    {
        return Memory::MakeShared<Implementation::BinaryExpression>(operation, left, right);
    }

    /// <summary>函数 <c>New</c>：按参数完成对应操作。</summary>
    /// <param name="typeName">输入参数 <c>typeName</c>。</param>
    /// <param name="arguments">输入参数 <c>arguments</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeExpression> CodeExpression::New(
        const String& typeName,
        const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments)
    {
        return Memory::MakeShared<Implementation::ObjectCreationExpression>(typeName, arguments);
    }

    // ========================================================================
    //  CodeStatement
    // ========================================================================
    /// <summary>类型 <c>CodeStatement</c>：职责与用法见下列公开成员。</summary>
    class CodeStatement
    {
    public:
        /// <summary>提供 <c>~CodeStatement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~CodeStatement() = default;

        /// <summary>生成一行或多行语句；indent 是当前缩进层级</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="indent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Emit(StringBuilder& builder, Int32 indent) const = 0;

        /// <summary>函数 <c>Expression</c>：按参数完成对应操作。</summary>
        /// <param name="expression">输入参数 <c>expression</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> Expression(
            const Memory::SharedPointer<CodeExpression>& expression);
        /// <summary>函数 <c>Assign</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> Assign(
            const Memory::SharedPointer<CodeExpression>& left,
            const Memory::SharedPointer<CodeExpression>& right);
        /// <summary>函数 <c>Return</c>：按参数完成对应操作。</summary>
        /// <param name="expression">输入参数 <c>expression</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> Return(
            const Memory::SharedPointer<CodeExpression>& expression);
        /// <summary>函数 <c>Declare</c>：按参数完成对应操作。</summary>
        /// <param name="typeName">输入参数 <c>typeName</c>。</param>
        /// <param name="variableName">输入参数 <c>variableName</c>。</param>
        /// <param name="initializer">输入参数 <c>initializer</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> Declare(
            const String& typeName, const String& variableName,
            /// <summary>保存 <c>initializer</c> 的状态；类型与取值范围见声明。</summary>
            const Memory::SharedPointer<CodeExpression>& initializer = Memory::SharedPointer<CodeExpression>());
        /// <summary>函数 <c>If</c>：按参数完成对应操作。</summary>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> If(
            const Memory::SharedPointer<CodeExpression>& condition,
            const Collections::List<Memory::SharedPointer<CodeStatement>>& trueStatements,
            const Collections::List<Memory::SharedPointer<CodeStatement>>& falseStatements =
                Collections::List<Memory::SharedPointer<CodeStatement>>());
        /// <summary>函数 <c>For</c>：按参数完成对应操作。</summary>
        /// <param name="initializer">输入参数 <c>initializer</c>。</param>
        /// <param name="condition">输入参数 <c>condition</c>。</param>
        /// <param name="increment">输入参数 <c>increment</c>。</param>
        /// <param name="statements">输入参数 <c>statements</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> For(
            const String& initializer, const Memory::SharedPointer<CodeExpression>& condition,
            const String& increment,
            const Collections::List<Memory::SharedPointer<CodeStatement>>& statements);
        /// <summary>函数 <c>ForEach</c>：按参数完成对应操作。</summary>
        /// <param name="typeName">输入参数 <c>typeName</c>。</param>
        /// <param name="variableName">输入参数 <c>variableName</c>。</param>
        /// <param name="collection">输入参数 <c>collection</c>。</param>
        /// <param name="statements">输入参数 <c>statements</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> ForEach(
            const String& typeName, const String& variableName, const String& collection,
            const Collections::List<Memory::SharedPointer<CodeStatement>>& statements);
        /// <summary>函数 <c>While</c>：按参数完成对应操作。</summary>
        /// <param name="condition">输入参数 <c>condition</c>。</param>
        /// <param name="statements">输入参数 <c>statements</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> While(
            const Memory::SharedPointer<CodeExpression>& condition,
            const Collections::List<Memory::SharedPointer<CodeStatement>>& statements);
        /// <summary>提供 <c>Snippet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<CodeStatement> Snippet(const String& text);
    };

    namespace Implementation
    {
        /// <summary>执行 <c>Indent</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void Indent(StringBuilder& builder, Int32 level)
        {
            for (Int32 i = 0; i < level; ++i)
            {
                builder.Append("    ");
            }
        }

        /// <summary>函数 <c>EmitBlock</c>：按参数完成对应操作。</summary>
        /// <param name="builder">输入参数 <c>builder</c>。</param>
        /// <param name="indent">输入参数 <c>indent</c>。</param>
        /// <param name="statements">输入参数 <c>statements</c>。</param>
        /// <returns>操作结果。</returns>
        inline void EmitBlock(StringBuilder& builder, Int32 indent,
                              const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
        {
            Indent(builder, indent);
            builder.Append("{\n");
            for (SizeType i = 0; i < statements.Count(); ++i)
            {
                statements[i]->Emit(builder, indent + 1);
            }
            Indent(builder, indent);
            builder.Append("}\n");
        }

        /// <summary>类型 <c>ExpressionStatement</c>：职责与用法见下列公开成员。</summary>
        class ExpressionStatement : public CodeStatement
        {
        public:
            /// <summary>提供 <c>ExpressionStatement</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit ExpressionStatement(Memory::SharedPointer<CodeExpression> value)
                : expression(std::move(value))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append(expression->Emit());
                builder.Append(";\n");
            }

        private:
            /// <summary>保存 <c>expression</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> expression;
        };

        /// <summary>类型 <c>AssignStatement</c>：职责与用法见下列公开成员。</summary>
        class AssignStatement : public CodeStatement
        {
        public:
            /// <summary>函数 <c>AssignStatement</c>：按参数完成对应操作。</summary>
            /// <param name="leftValue">输入参数 <c>leftValue</c>。</param>
            /// <param name="rightValue">输入参数 <c>rightValue</c>。</param>
            /// <returns>操作结果。</returns>
            AssignStatement(Memory::SharedPointer<CodeExpression> leftValue,
                            Memory::SharedPointer<CodeExpression> rightValue)
                : left(std::move(leftValue))
                , right(std::move(rightValue))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append(left->Emit());
                builder.Append(" = ");
                builder.Append(right->Emit());
                builder.Append(";\n");
            }

        private:
            /// <summary>保存 <c>left</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> left;
            /// <summary>保存 <c>right</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> right;
        };

        /// <summary>类型 <c>ReturnStatement</c>：职责与用法见下列公开成员。</summary>
        class ReturnStatement : public CodeStatement
        {
        public:
            /// <summary>提供 <c>ReturnStatement</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit ReturnStatement(Memory::SharedPointer<CodeExpression> value)
                : expression(std::move(value))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append("return");
                if (expression.Get() != nullptr)
                {
                    builder.Append(' ');
                    builder.Append(expression->Emit());
                }
                builder.Append(";\n");
            }

        private:
            /// <summary>保存 <c>expression</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> expression;
        };

        /// <summary>类型 <c>DeclarationStatement</c>：职责与用法见下列公开成员。</summary>
        class DeclarationStatement : public CodeStatement
        {
        public:
            /// <summary>函数 <c>DeclarationStatement</c>：按参数完成对应操作。</summary>
            /// <param name="typeValue">输入参数 <c>typeValue</c>。</param>
            /// <param name="nameValue">输入参数 <c>nameValue</c>。</param>
            /// <param name="initializerValue">输入参数 <c>initializerValue</c>。</param>
            /// <returns>操作结果。</returns>
            DeclarationStatement(String typeValue, String nameValue,
                                 Memory::SharedPointer<CodeExpression> initializerValue)
                : typeName(std::move(typeValue))
                , variableName(std::move(nameValue))
                , initializer(std::move(initializerValue))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append(typeName);
                builder.Append(' ');
                builder.Append(variableName);
                if (initializer.Get() != nullptr)
                {
                    builder.Append(" = ");
                    builder.Append(initializer->Emit());
                }
                builder.Append(";\n");
            }

        private:
            /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
            String typeName;
            /// <summary>保存 <c>variableName</c> 的状态；类型与取值范围见声明。</summary>
            String variableName;
            /// <summary>保存 <c>initializer</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> initializer;
        };

        /// <summary>类型 <c>IfStatement</c>：职责与用法见下列公开成员。</summary>
        class IfStatement : public CodeStatement
        {
        public:
            /// <summary>函数 <c>IfStatement</c>：按参数完成对应操作。</summary>
            /// <param name="conditionValue">输入参数 <c>conditionValue</c>。</param>
            /// <param name="trueValue">输入参数 <c>trueValue</c>。</param>
            /// <param name="falseValue">输入参数 <c>falseValue</c>。</param>
            /// <returns>操作结果。</returns>
            IfStatement(Memory::SharedPointer<CodeExpression> conditionValue,
                        Collections::List<Memory::SharedPointer<CodeStatement>> trueValue,
                        Collections::List<Memory::SharedPointer<CodeStatement>> falseValue)
                : condition(std::move(conditionValue))
                , trueStatements(std::move(trueValue))
                , falseStatements(std::move(falseValue))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append("if (");
                builder.Append(condition->Emit());
                builder.Append(")\n");
                EmitBlock(builder, indent, trueStatements);
                if (!falseStatements.IsEmpty())
                {
                    Indent(builder, indent);
                    builder.Append("else\n");
                    EmitBlock(builder, indent, falseStatements);
                }
            }

        private:
            /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> condition;
            /// <summary>保存 <c>trueStatements</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeStatement>> trueStatements;
            /// <summary>保存 <c>falseStatements</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeStatement>> falseStatements;
        };

        /// <summary>类型 <c>ForStatement</c>：职责与用法见下列公开成员。</summary>
        class ForStatement : public CodeStatement
        {
        public:
            /// <summary>函数 <c>ForStatement</c>：按参数完成对应操作。</summary>
            /// <param name="initializerValue">输入参数 <c>initializerValue</c>。</param>
            /// <param name="conditionValue">输入参数 <c>conditionValue</c>。</param>
            /// <param name="incrementValue">输入参数 <c>incrementValue</c>。</param>
            /// <param name="body">输入参数 <c>body</c>。</param>
            /// <returns>操作结果。</returns>
            ForStatement(String initializerValue, Memory::SharedPointer<CodeExpression> conditionValue,
                         String incrementValue,
                         Collections::List<Memory::SharedPointer<CodeStatement>> body)
                : initializer(std::move(initializerValue))
                , condition(std::move(conditionValue))
                , increment(std::move(incrementValue))
                , statements(std::move(body))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append("for (");
                builder.Append(initializer);
                builder.Append("; ");
                builder.Append(condition->Emit());
                builder.Append("; ");
                builder.Append(increment);
                builder.Append(")\n");
                EmitBlock(builder, indent, statements);
            }

        private:
            /// <summary>保存 <c>initializer</c> 的状态；类型与取值范围见声明。</summary>
            String initializer;
            /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> condition;
            /// <summary>保存 <c>increment</c> 的状态；类型与取值范围见声明。</summary>
            String increment;
            /// <summary>保存 <c>statements</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeStatement>> statements;
        };

        /// <summary>类型 <c>ForEachStatement</c>：职责与用法见下列公开成员。</summary>
        class ForEachStatement : public CodeStatement
        {
        public:
            /// <summary>函数 <c>ForEachStatement</c>：按参数完成对应操作。</summary>
            /// <param name="typeValue">输入参数 <c>typeValue</c>。</param>
            /// <param name="nameValue">输入参数 <c>nameValue</c>。</param>
            /// <param name="collectionValue">输入参数 <c>collectionValue</c>。</param>
            /// <param name="body">输入参数 <c>body</c>。</param>
            /// <returns>操作结果。</returns>
            ForEachStatement(String typeValue, String nameValue, String collectionValue,
                             Collections::List<Memory::SharedPointer<CodeStatement>> body)
                : typeName(std::move(typeValue))
                , variableName(std::move(nameValue))
                , collection(std::move(collectionValue))
                , statements(std::move(body))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append("foreach (");
                builder.Append(typeName);
                builder.Append(' ');
                builder.Append(variableName);
                builder.Append(" in ");
                builder.Append(collection);
                builder.Append(")\n");
                EmitBlock(builder, indent, statements);
            }

        private:
            /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
            String typeName;
            /// <summary>保存 <c>variableName</c> 的状态；类型与取值范围见声明。</summary>
            String variableName;
            /// <summary>保存 <c>collection</c> 的状态；类型与取值范围见声明。</summary>
            String collection;
            /// <summary>保存 <c>statements</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeStatement>> statements;
        };

        /// <summary>类型 <c>WhileStatement</c>：职责与用法见下列公开成员。</summary>
        class WhileStatement : public CodeStatement
        {
        public:
            /// <summary>函数 <c>WhileStatement</c>：按参数完成对应操作。</summary>
            /// <param name="conditionValue">输入参数 <c>conditionValue</c>。</param>
            /// <param name="body">输入参数 <c>body</c>。</param>
            /// <returns>操作结果。</returns>
            WhileStatement(Memory::SharedPointer<CodeExpression> conditionValue,
                           Collections::List<Memory::SharedPointer<CodeStatement>> body)
                : condition(std::move(conditionValue))
                , statements(std::move(body))
            {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                Indent(builder, indent);
                builder.Append("while (");
                builder.Append(condition->Emit());
                builder.Append(")\n");
                EmitBlock(builder, indent, statements);
            }

        private:
            /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<CodeExpression> condition;
            /// <summary>保存 <c>statements</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Memory::SharedPointer<CodeStatement>> statements;
        };

        /// <summary>类型 <c>SnippetStatement</c>：职责与用法见下列公开成员。</summary>
        class SnippetStatement : public CodeStatement
        {
        public:
            /// <summary>提供 <c>SnippetStatement</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit SnippetStatement(String text) : value(std::move(text)) {}

            /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="builder">其类型与用途由方法签名决定。</param>
            /// <param name="indent">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Emit(StringBuilder& builder, Int32 indent) const override
            {
                /// <summary>函数 <c>Indent</c>：按参数完成对应操作。</summary>
                /// <param name="builder">输入参数 <c>builder</c>。</param>
                /// <param name="indent">输入参数 <c>indent</c>。</param>
                /// <returns>操作结果。</returns>
                Indent(builder, indent);
                /// <summary>函数 <c>Append</c>：按参数完成对应操作。</summary>
                /// <param name="value">输入参数 <c>value</c>。</param>
                /// <returns>操作结果。</returns>
                builder.Append(value);
                /// <summary>函数 <c>Append</c>：按参数完成对应操作。</summary>
                /// <param name="arg1">输入参数 <c>'\n'</c>。</param>
                /// <returns>操作结果。</returns>
                builder.Append('\n');
            }

        private:
            /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
            String value;
        };
    }  // namespace Implementation

    /// <summary>函数 <c>Expression</c>：按参数完成对应操作。</summary>
    /// <param name="expression">输入参数 <c>expression</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::Expression(
        const Memory::SharedPointer<CodeExpression>& expression)
    {
        return Memory::MakeShared<Implementation::ExpressionStatement>(expression);
    }

    /// <summary>函数 <c>Assign</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::Assign(
        const Memory::SharedPointer<CodeExpression>& left,
        const Memory::SharedPointer<CodeExpression>& right)
    {
        return Memory::MakeShared<Implementation::AssignStatement>(left, right);
    }

    /// <summary>函数 <c>Return</c>：按参数完成对应操作。</summary>
    /// <param name="expression">输入参数 <c>expression</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::Return(
        const Memory::SharedPointer<CodeExpression>& expression)
    {
        return Memory::MakeShared<Implementation::ReturnStatement>(expression);
    }

    /// <summary>函数 <c>Declare</c>：按参数完成对应操作。</summary>
    /// <param name="typeName">输入参数 <c>typeName</c>。</param>
    /// <param name="variableName">输入参数 <c>variableName</c>。</param>
    /// <param name="initializer">输入参数 <c>initializer</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::Declare(
        const String& typeName, const String& variableName,
        const Memory::SharedPointer<CodeExpression>& initializer)
    {
        return Memory::MakeShared<Implementation::DeclarationStatement>(typeName, variableName,
                                                                        initializer);
    }

    /// <summary>函数 <c>If</c>：按参数完成对应操作。</summary>
    /// <param name="condition">输入参数 <c>condition</c>。</param>
    /// <param name="trueStatements">输入参数 <c>trueStatements</c>。</param>
    /// <param name="falseStatements">输入参数 <c>falseStatements</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::If(
        const Memory::SharedPointer<CodeExpression>& condition,
        const Collections::List<Memory::SharedPointer<CodeStatement>>& trueStatements,
        const Collections::List<Memory::SharedPointer<CodeStatement>>& falseStatements)
    {
        return Memory::MakeShared<Implementation::IfStatement>(condition, trueStatements,
                                                               falseStatements);
    }

    /// <summary>函数 <c>For</c>：按参数完成对应操作。</summary>
    /// <param name="initializer">输入参数 <c>initializer</c>。</param>
    /// <param name="condition">输入参数 <c>condition</c>。</param>
    /// <param name="increment">输入参数 <c>increment</c>。</param>
    /// <param name="statements">输入参数 <c>statements</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::For(
        const String& initializer, const Memory::SharedPointer<CodeExpression>& condition,
        const String& increment,
        const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
    {
        return Memory::MakeShared<Implementation::ForStatement>(initializer, condition, increment,
                                                                statements);
    }

    /// <summary>函数 <c>ForEach</c>：按参数完成对应操作。</summary>
    /// <param name="typeName">输入参数 <c>typeName</c>。</param>
    /// <param name="variableName">输入参数 <c>variableName</c>。</param>
    /// <param name="collection">输入参数 <c>collection</c>。</param>
    /// <param name="statements">输入参数 <c>statements</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::ForEach(
        const String& typeName, const String& variableName, const String& collection,
        const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
    {
        return Memory::MakeShared<Implementation::ForEachStatement>(typeName, variableName,
                                                                    collection, statements);
    }

    /// <summary>函数 <c>While</c>：按参数完成对应操作。</summary>
    /// <param name="condition">输入参数 <c>condition</c>。</param>
    /// <param name="statements">输入参数 <c>statements</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::While(
        const Memory::SharedPointer<CodeExpression>& condition,
        const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
    {
        return Memory::MakeShared<Implementation::WhileStatement>(condition, statements);
    }

    /// <summary>函数 <c>Snippet</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<CodeStatement> CodeStatement::Snippet(const String& text)
    {
        return Memory::MakeShared<Implementation::SnippetStatement>(text);
    }

    // ========================================================================
    //  CodeTypeMember
    // ========================================================================
    /// <summary>类型 <c>CodeTypeMember</c>：职责与用法见下列公开成员。</summary>
    class CodeTypeMember
    {
    public:
        /// <summary>提供 <c>~CodeTypeMember</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~CodeTypeMember() = default;

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return memberName; }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="indent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Emit(StringBuilder& builder, Int32 indent) const = 0;

    protected:
        /// <summary>提供 <c>CodeTypeMember</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CodeTypeMember(String name) : memberName(std::move(name)) {}

        /// <summary>保存 <c>memberName</c> 的状态；类型与取值范围见声明。</summary>
        String memberName;
    };

    /// <summary>类型 <c>CodeMemberField</c>：职责与用法见下列公开成员。</summary>
    class CodeMemberField : public CodeTypeMember
    {
    public:
        /// <summary>函数 <c>CodeMemberField</c>：按参数完成对应操作。</summary>
        /// <param name="typeValue">输入参数 <c>typeValue</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="initializerValue">输入参数 <c>initializerValue</c>。</param>
        /// <returns>操作结果。</returns>
        CodeMemberField(String typeValue, String name,
                        Memory::SharedPointer<CodeExpression> initializerValue = Memory::SharedPointer<CodeExpression>())
            : CodeTypeMember(std::move(name))
            , typeName(std::move(typeValue))
            , initializer(std::move(initializerValue))
        {}

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="indent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emit(StringBuilder& builder, Int32 indent) const override
        {
            Implementation::Indent(builder, indent);
            builder.Append("public ");
            builder.Append(typeName);
            builder.Append(' ');
            builder.Append(memberName);
            if (initializer.Get() != nullptr)
            {
                builder.Append(" = ");
                builder.Append(initializer->Emit());
            }
            builder.Append(";\n");
        }

    private:
        /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
        String typeName;
        /// <summary>保存 <c>initializer</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<CodeExpression> initializer;
    };

    /// <summary>类型 <c>CodeMemberProperty</c>：职责与用法见下列公开成员。</summary>
    class CodeMemberProperty : public CodeTypeMember
    {
    public:
        /// <summary>提供 <c>CodeMemberProperty</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="typeValue">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CodeMemberProperty(String typeValue, String name)
            : CodeTypeMember(std::move(name))
            , typeName(std::move(typeValue))
        {}

        /// <summary>判断当前对象是否具有 <c>HasGetter</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasGetter() const noexcept { return hasGetter; }
        /// <summary>判断当前对象是否具有 <c>HasSetter</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasSetter() const noexcept { return hasSetter; }

        /// <summary>设置 <c>SetAutoProperty</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAutoProperty(bool value) noexcept { autoProperty = value; }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="statement">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddGetStatement(const Memory::SharedPointer<CodeStatement>& statement)
        {
            getStatements.PushBack(statement);
            hasGetter = true;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="statement">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddSetStatement(const Memory::SharedPointer<CodeStatement>& statement)
        {
            setStatements.PushBack(statement);
            hasSetter = true;
        }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="indent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emit(StringBuilder& builder, Int32 indent) const override
        {
            Implementation::Indent(builder, indent);
            builder.Append("public ");
            builder.Append(typeName);
            builder.Append(' ');
            builder.Append(memberName);
            if (autoProperty && getStatements.IsEmpty() && setStatements.IsEmpty())
            {
                builder.Append(" { get; set; }\n");
                return;
            }
            builder.Append("\n");
            Implementation::Indent(builder, indent);
            builder.Append("{\n");
            if (hasGetter)
            {
                Implementation::Indent(builder, indent + 1);
                builder.Append("get\n");
                Implementation::EmitBlock(builder, indent + 1, getStatements);
            }
            if (hasSetter)
            {
                Implementation::Indent(builder, indent + 1);
                builder.Append("set\n");
                Implementation::EmitBlock(builder, indent + 1, setStatements);
            }
            Implementation::Indent(builder, indent);
            builder.Append("}\n");
        }

    private:
        /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
        String typeName;
        /// <summary>保存 <c>getStatements</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<CodeStatement>> getStatements;
        /// <summary>保存 <c>setStatements</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<CodeStatement>> setStatements;
        /// <summary>保存 <c>hasGetter</c> 的状态；类型与取值范围见声明。</summary>
        bool hasGetter = false;
        /// <summary>保存 <c>hasSetter</c> 的状态；类型与取值范围见声明。</summary>
        bool hasSetter = false;
        /// <summary>保存 <c>autoProperty</c> 的状态；类型与取值范围见声明。</summary>
        bool autoProperty = true;
    };

    /// <summary>类型 <c>CodeMemberMethod</c>：职责与用法见下列公开成员。</summary>
    class CodeMemberMethod : public CodeTypeMember
    {
    public:
        /// <summary>类型 <c>Parameter</c>：职责与用法见下列公开成员。</summary>
        struct Parameter
        {
            /// <summary>保存 <c>TypeName</c> 的状态；类型与取值范围见声明。</summary>
            String TypeName;
            /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
            String Name;
            /// <summary>保存 <c>IsOut</c> 的状态；类型与取值范围见声明。</summary>
            bool IsOut = false;
        };

        /// <summary>提供 <c>CodeMemberMethod</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="returnTypeValue">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CodeMemberMethod(String returnTypeValue, String name)
            : CodeTypeMember(std::move(name))
            , returnType(std::move(returnTypeValue))
        {}

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="isOut">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddParameter(const String& typeName, const String& name, bool isOut = false)
        {
            parameters.PushBack(Parameter{ typeName, name, isOut });
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="statement">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddStatement(const Memory::SharedPointer<CodeStatement>& statement)
        {
            statements.PushBack(statement);
        }

        /// <summary>设置 <c>SetComment</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetComment(const String& value) { comment = value; }
        /// <summary>设置 <c>SetIsStatic</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIsStatic(bool value) noexcept { isStatic = value; }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="indent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emit(StringBuilder& builder, Int32 indent) const override
        {
            if (!comment.IsEmpty())
            {
                Implementation::Indent(builder, indent);
                builder.Append("/// <summary>\n");
                Implementation::Indent(builder, indent);
                builder.Append("/// ");
                builder.Append(comment);
                builder.Append('\n');
                Implementation::Indent(builder, indent);
                builder.Append("/// </summary>\n");
            }
            Implementation::Indent(builder, indent);
            builder.Append("public ");
            if (isStatic)
            {
                builder.Append("static ");
            }
            builder.Append(returnType);
            builder.Append(' ');
            builder.Append(memberName);
            builder.Append('(');
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (i > 0)
                {
                    builder.Append(", ");
                }
                if (parameters[i].IsOut)
                {
                    builder.Append("out ");
                }
                builder.Append(parameters[i].TypeName);
                builder.Append(' ');
                builder.Append(parameters[i].Name);
            }
            builder.Append(")\n");
            Implementation::EmitBlock(builder, indent, statements);
        }

    private:
        /// <summary>保存 <c>returnType</c> 的状态；类型与取值范围见声明。</summary>
        String returnType;
        /// <summary>保存 <c>comment</c> 的状态；类型与取值范围见声明。</summary>
        String comment;
        /// <summary>保存 <c>parameters</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Parameter> parameters;
        /// <summary>保存 <c>statements</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<CodeStatement>> statements;
        /// <summary>保存 <c>isStatic</c> 的状态；类型与取值范围见声明。</summary>
        bool isStatic = false;
    };

    // ========================================================================
    //  CodeTypeDeclaration
    // ========================================================================
    /// <summary>类型 <c>CodeTypeKind</c>：职责与用法见下列公开成员。</summary>
    enum class CodeTypeKind : UInt8
    {
        /// <summary>枚举值 <c>Class</c>。</summary>
        Class = 0,
        /// <summary>枚举值 <c>Struct</c>。</summary>
        Struct,
        /// <summary>枚举值 <c>Interface</c>。</summary>
        Interface
    };

    /// <summary>类型 <c>CodeTypeDeclaration</c>：职责与用法见下列公开成员。</summary>
    class CodeTypeDeclaration
    {
    public:
        /// <summary>提供 <c>CodeTypeDeclaration</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CodeTypeDeclaration(String name) : typeName(std::move(name)) {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return typeName; }
        /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetName(const String& value) { typeName = value; }

        /// <summary>提供 <c>Kind</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] CodeTypeKind Kind() const noexcept { return kindValue; }
        /// <summary>设置 <c>SetKind</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetKind(CodeTypeKind value) noexcept { kindValue = value; }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="baseType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddBaseType(const String& baseType) { baseTypes.PushBack(baseType); }
        /// <summary>设置 <c>SetComment</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetComment(const String& value) { comment = value; }

        /// <summary>函数 <c>AddField</c>：按参数完成对应操作。</summary>
        /// <param name="type">输入参数 <c>type</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="initializer">输入参数 <c>initializer</c>。</param>
        /// <returns>操作结果。</returns>
        CodeMemberField& AddField(
            const String& type, const String& name,
            const Memory::SharedPointer<CodeExpression>& initializer =
                Memory::SharedPointer<CodeExpression>())
        {
            Memory::SharedPointer<CodeMemberField> field =
                Memory::MakeShared<CodeMemberField>(type, name, initializer);
            members.PushBack(field);
            return *field;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="returnType">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CodeMemberMethod& AddMethod(const String& returnType, const String& name)
        {
            Memory::SharedPointer<CodeMemberMethod> method =
                Memory::MakeShared<CodeMemberMethod>(returnType, name);
            members.PushBack(method);
            return *method;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CodeMemberProperty& AddProperty(const String& type, const String& name)
        {
            Memory::SharedPointer<CodeMemberProperty> property =
                Memory::MakeShared<CodeMemberProperty>(type, name);
            members.PushBack(property);
            return *property;
        }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="indent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emit(StringBuilder& builder, Int32 indent) const
        {
            if (!comment.IsEmpty())
            {
                Implementation::Indent(builder, indent);
                builder.Append("/// <summary>\n");
                Implementation::Indent(builder, indent);
                builder.Append("/// ");
                builder.Append(comment);
                builder.Append('\n');
                Implementation::Indent(builder, indent);
                builder.Append("/// </summary>\n");
            }
            Implementation::Indent(builder, indent);
            switch (kindValue)
            {
            case CodeTypeKind::Class:     builder.Append("public class "); break;
            case CodeTypeKind::Struct:    builder.Append("public struct "); break;
            case CodeTypeKind::Interface: builder.Append("public interface "); break;
            }
            builder.Append(typeName);
            if (!baseTypes.IsEmpty())
            {
                builder.Append(" : ");
                for (SizeType i = 0; i < baseTypes.Count(); ++i)
                {
                    if (i > 0)
                    {
                        builder.Append(", ");
                    }
                    builder.Append(baseTypes[i]);
                }
            }
            builder.Append("\n");
            Implementation::Indent(builder, indent);
            builder.Append("{\n");
            const SizeType membersCount = members.Count();
            for (SizeType i = 0; i < membersCount; ++i)
            {
                members[i]->Emit(builder, indent + 1);
                if (i + 1 < members.Count())
                {
                    builder.Append('\n');
                }
            }
            Implementation::Indent(builder, indent);
            builder.Append("}\n");
        }

    private:
        /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
        String typeName;
        /// <summary>保存 <c>comment</c> 的状态；类型与取值范围见声明。</summary>
        String comment;
        /// <summary>保存 <c>kindValue</c> 的状态；类型与取值范围见声明。</summary>
        CodeTypeKind kindValue = CodeTypeKind::Class;
        /// <summary>保存 <c>baseTypes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> baseTypes;
        /// <summary>保存 <c>members</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<CodeTypeMember>> members;
    };

    // ========================================================================
    //  CodeNamespace / CodeCompileUnit
    // ========================================================================
    /// <summary>类型 <c>CodeNamespace</c>：职责与用法见下列公开成员。</summary>
    class CodeNamespace
    {
    public:
        /// <summary>提供 <c>CodeNamespace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CodeNamespace(String name) : namespaceName(std::move(name)) {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return namespaceName; }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CodeTypeDeclaration& AddType(const String& name)
        {
            types.PushBack(CodeTypeDeclaration(name));
            return types[types.Count() - 1];
        }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emit(StringBuilder& builder) const
        {
            if (namespaceName.IsEmpty())
            {
                for (SizeType i = 0; i < types.Count(); ++i)
                {
                    types[i].Emit(builder, 0);
                    builder.Append('\n');
                }
                return;
            }
            builder.Append("namespace ");
            builder.Append(namespaceName);
            builder.Append("\n{\n");
            for (SizeType i = 0; i < types.Count(); ++i)
            {
                types[i].Emit(builder, 1);
                builder.Append('\n');
            }
            builder.Append("}\n");
        }

    private:
        /// <summary>保存 <c>namespaceName</c> 的状态；类型与取值范围见声明。</summary>
        String namespaceName;
        /// <summary>保存 <c>types</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<CodeTypeDeclaration> types;
    };

    /// <summary>类型 <c>CodeCompileUnit</c>：职责与用法见下列公开成员。</summary>
    class CodeCompileUnit
    {
    public:
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CodeNamespace& AddNamespace(const String& name)
        {
            namespaces.PushBack(CodeNamespace(name));
            return namespaces[namespaces.Count() - 1];
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddUsing(const String& name) { usings.PushBack(name); }
        /// <summary>设置 <c>SetComment</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetComment(const String& value) { comment = value; }

        /// <summary>提供 <c>Namespaces</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<CodeNamespace>& Namespaces() const noexcept
        {
            return namespaces;
        }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emit(StringBuilder& builder) const
        {
            if (!comment.IsEmpty())
            {
                builder.Append("// ");
                builder.Append(comment);
                builder.Append('\n');
            }
            for (SizeType i = 0; i < usings.Count(); ++i)
            {
                builder.Append("using ");
                builder.Append(usings[i]);
                builder.Append(";\n");
            }
            if (!usings.IsEmpty())
            {
                builder.Append('\n');
            }
            for (SizeType i = 0; i < namespaces.Count(); ++i)
            {
                namespaces[i].Emit(builder);
                if (i + 1 < namespaces.Count())
                {
                    builder.Append('\n');
                }
            }
        }

    private:
        /// <summary>保存 <c>comment</c> 的状态；类型与取值范围见声明。</summary>
        String comment;
        /// <summary>保存 <c>usings</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> usings;
        /// <summary>保存 <c>namespaces</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<CodeNamespace> namespaces;
    };

    // ========================================================================
    //  CodeDomProvider
    // ========================================================================
    /// <summary>类型 <c>CodeDomProvider</c>：职责与用法见下列公开成员。</summary>
    class CodeDomProvider
    {
    public:
        /// <summary>提供 <c>~CodeDomProvider</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~CodeDomProvider() = default;

        /// <summary>提供 <c>FileExtension</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String FileExtension() const = 0;
        /// <summary>提供 <c>LanguageName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String LanguageName() const = 0;
        /// <summary>构造并返回 <c>GenerateCodeFromCompileUnit</c> 描述的新实例或结果。</summary>
        /// <param name="unit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String GenerateCodeFromCompileUnit(const CodeCompileUnit& unit) const = 0;
    };

    /// <summary>类型 <c>CSharpCodeProvider</c>：职责与用法见下列公开成员。</summary>
    class CSharpCodeProvider : public CodeDomProvider
    {
    public:
        /// <summary>提供 <c>FileExtension</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String FileExtension() const override { return String(".cs"); }
        /// <summary>提供 <c>LanguageName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String LanguageName() const override { return String("C#"); }

        /// <summary>构造并返回 <c>GenerateCodeFromCompileUnit</c> 描述的新实例或结果。</summary>
        /// <param name="unit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GenerateCodeFromCompileUnit(const CodeCompileUnit& unit) const override
        {
            StringBuilder builder;
            unit.Emit(builder);
            return builder.ToStringMove();
        }
    };

}  // namespace ASL::CodeDom
