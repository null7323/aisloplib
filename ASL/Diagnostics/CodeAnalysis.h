#pragma once

// ============================================================================
//  ASL/Diagnostics/CodeAnalysis.h
//  可空性 / 流分析标注（对应 System.Diagnostics.CodeAnalysis）
//
//  C++ 没有 .NET 的可空引用类型，也没有编译器消费这些标注的流分析；
//  这里把它们定义为空结构体，用途是**文档化契约**：
//
//      [[maybe_unused]] Diagnostics::CodeAnalysis::MaybeNullAttribute unused;
//
//  更实用的写法是配合自己的静态检查脚本或注释约定：
//      /// <remarks>可能返回 null：见 MaybeNull</remarks>
//      MaybeNullAttribute* Lookup(int key);
//
//  提供的类型
//  --------------------------------------------------------------------------
//    AllowNull / DisallowNull / MaybeNull / NotNull
//    MaybeNullWhen / NotNullWhen / NotNullIfNotNull
//    DoesNotReturn / DoesNotReturnIf
//    MemberNotNull / MemberNotNullWhen
//    StringSyntax / DynamicallyAccessedMembers / UnconditionalSuppressMessage
//    SuppressMessage / ExcludeFromCodeCoverage / Experimental
//    RequiresUnreferencedCode / SetsRequiredMembers
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Diagnostics::CodeAnalysis
{
    /// <summary>参数可以为 null（即使类型本身不允许）</summary>
    struct AllowNullAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "AllowNull";
    };

    /// <summary>参数不可以为 null（即使类型本身允许）</summary>
    struct DisallowNullAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "DisallowNull";
    };

    /// <summary>返回值可能为 null</summary>
    struct MaybeNullAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "MaybeNull";
    };

    /// <summary>返回值一定不为 null</summary>
    struct NotNullAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "NotNull";
    };

    /// <summary>当方法返回指定布尔值时，返回值可能为 null</summary>
    struct MaybeNullWhenAttribute
    {
        /// <summary>保存 <c>ReturnValue</c> 的状态；类型与取值范围见声明。</summary>
        bool ReturnValue;

        /// <summary>提供 <c>MaybeNullWhenAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="returnValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr MaybeNullWhenAttribute(bool returnValue) noexcept
            : ReturnValue(returnValue)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "MaybeNullWhen";
    };

    /// <summary>当方法返回指定布尔值时，返回值一定不为 null（TryGet 模式的常用标注）</summary>
    struct NotNullWhenAttribute
    {
        /// <summary>保存 <c>ReturnValue</c> 的状态；类型与取值范围见声明。</summary>
        bool ReturnValue;

        /// <summary>提供 <c>NotNullWhenAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="returnValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr NotNullWhenAttribute(bool returnValue) noexcept
            : ReturnValue(returnValue)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "NotNullWhen";
    };

    /// <summary>当指定参数不为 null 时，返回值也不为 null</summary>
    struct NotNullIfNotNullAttribute
    {
        /// <summary>保存 <c>ParameterName</c> 的状态；类型与取值范围见声明。</summary>
        const char* ParameterName;

        /// <summary>提供 <c>NotNullIfNotNullAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr NotNullIfNotNullAttribute(const char* name) noexcept
            : ParameterName(name)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "NotNullIfNotNull";
    };

    /// <summary>方法不会正常返回（总是抛异常或终止进程）</summary>
    struct DoesNotReturnAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "DoesNotReturn";
    };

    /// <summary>当条件为指定值时，方法不会正常返回</summary>
    struct DoesNotReturnIfAttribute
    {
        /// <summary>保存 <c>ParameterValue</c> 的状态；类型与取值范围见声明。</summary>
        bool ParameterValue;

        /// <summary>提供 <c>DoesNotReturnIfAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr DoesNotReturnIfAttribute(bool value) noexcept
            : ParameterValue(value)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "DoesNotReturnIf";
    };

    /// <summary>方法成功返回后，列出的成员一定不为 null</summary>
    struct MemberNotNullAttribute
    {
        /// <summary>保存 <c>Member</c> 的状态；类型与取值范围见声明。</summary>
        const char* Member;

        /// <summary>提供 <c>MemberNotNullAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="member">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr MemberNotNullAttribute(const char* member) noexcept
            : Member(member)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "MemberNotNull";
    };

    /// <summary>当返回值等于指定布尔值时，列出的成员不为 null</summary>
    struct MemberNotNullWhenAttribute
    {
        /// <summary>保存 <c>ReturnValue</c> 的状态；类型与取值范围见声明。</summary>
        bool ReturnValue;
        /// <summary>保存 <c>Member</c> 的状态；类型与取值范围见声明。</summary>
        const char* Member;

        /// <summary>提供 <c>MemberNotNullWhenAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="returnValue">其类型与用途由方法签名决定。</param>
        /// <param name="member">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr MemberNotNullWhenAttribute(bool returnValue, const char* member) noexcept
            : ReturnValue(returnValue)
            , Member(member)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "MemberNotNullWhen";
    };

    /// <summary>字符串参数的语法（例如 "regex"、"json"、"uri"）</summary>
    struct StringSyntaxAttribute
    {
        /// <summary>保存 <c>Syntax</c> 的状态；类型与取值范围见声明。</summary>
        const char* Syntax;

        /// <summary>提供 <c>StringSyntaxAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="syntax">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr StringSyntaxAttribute(const char* syntax) noexcept
            : Syntax(syntax)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "StringSyntax";
    };

    /// <summary>裁剪（trimming）标注：说明会通过反射访问哪些成员</summary>
    struct DynamicallyAccessedMembersAttribute
    {
        /// <summary>保存 <c>MemberTypes</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 MemberTypes;

        /// <summary>提供 <c>DynamicallyAccessedMembersAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="types">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr DynamicallyAccessedMembersAttribute(UInt32 types) noexcept
            : MemberTypes(types)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "DynamicallyAccessedMembers";
    };

    /// <summary>抑制某条静态分析警告（只作用于声明处）</summary>
    struct SuppressMessageAttribute
    {
        /// <summary>保存 <c>Category</c> 的状态；类型与取值范围见声明。</summary>
        const char* Category;
        /// <summary>保存 <c>CheckId</c> 的状态；类型与取值范围见声明。</summary>
        const char* CheckId;

        /// <summary>提供 <c>SuppressMessageAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="category">其类型与用途由方法签名决定。</param>
        /// <param name="checkId">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr SuppressMessageAttribute(const char* category, const char* checkId) noexcept
            : Category(category)
            , CheckId(checkId)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "SuppressMessage";
    };

    /// <summary>无条件抑制（不参与全局抑制列表）</summary>
    struct UnconditionalSuppressMessageAttribute
    {
        /// <summary>保存 <c>Category</c> 的状态；类型与取值范围见声明。</summary>
        const char* Category;
        /// <summary>保存 <c>CheckId</c> 的状态；类型与取值范围见声明。</summary>
        const char* CheckId;

        /// <summary>构造 <c>UnconditionalSuppressMessageAttribute</c>：按参数初始化实例。</summary>
        /// <param name="category">输入参数 <c>category</c>。</param>
        /// <param name="checkId">输入参数 <c>checkId</c>。</param>
        constexpr UnconditionalSuppressMessageAttribute(const char* category,
                                                        const char* checkId) noexcept
            : Category(category)
            , CheckId(checkId)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "UnconditionalSuppressMessage";
    };

    /// <summary>不纳入代码覆盖率统计</summary>
    struct ExcludeFromCodeCoverageAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "ExcludeFromCodeCoverage";
    };

    /// <summary>实验性 API：调用方需显式接受可能变更的风险</summary>
    struct ExperimentalAttribute
    {
        /// <summary>保存 <c>DiagnosticId</c> 的状态；类型与取值范围见声明。</summary>
        const char* DiagnosticId;
        /// <summary>保存 <c>Message</c> 的状态；类型与取值范围见声明。</summary>
        const char* Message;

        /// <summary>提供 <c>ExperimentalAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="diagnosticId">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr ExperimentalAttribute(const char* diagnosticId, const char* message) noexcept
            : DiagnosticId(diagnosticId)
            , Message(message)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "Experimental";
    };

    /// <summary>依赖反射/动态代码，裁剪后可能失效</summary>
    struct RequiresUnreferencedCodeAttribute
    {
        /// <summary>保存 <c>Message</c> 的状态；类型与取值范围见声明。</summary>
        const char* Message;

        /// <summary>提供 <c>RequiresUnreferencedCodeAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr RequiresUnreferencedCodeAttribute(const char* message) noexcept
            : Message(message)
        {}

        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "RequiresUnreferencedCode";
    };

    /// <summary>构造函数会设置 required 成员</summary>
    struct SetsRequiredMembersAttribute
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* Name = "SetsRequiredMembers";
    };
}  // namespace ASL::Diagnostics::CodeAnalysis
