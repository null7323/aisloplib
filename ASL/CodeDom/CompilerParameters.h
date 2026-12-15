#pragma once

// ============================================================================
//  ASL/CodeDom/CompilerParameters.h
//  编译参数与结果 —— 对应 System.CodeDom.Compiler 的
//  CompilerParameters / CompilerResults / CompilerError / ICodeCompiler
//
//  说明
//  --------------------------------------------------------------------------
//  本库**不做 C# 编译**：C++ 进程内没有可用的 C# 编译器，这一点与 .NET 在
//  无编译器的运行环境（如某些 AOT / 沙箱）一致。这里提供完整的数据契约，
//  以便上层代码按 .NET 的形态组织，实际编译交给外部工具链。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Convert.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::CodeDom
{
    // ========================================================================
    //  CompilerError
    // ========================================================================
    /// <summary>类型 <c>CompilerError</c>：职责与用法见下列公开成员。</summary>
    class CompilerError
    {
    public:
        /// <summary>提供 <c>CompilerError</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CompilerError() = default;

        /// <summary>构造 <c>CompilerError</c>：按参数初始化实例。</summary>
        /// <param name="file">输入参数 <c>file</c>。</param>
        /// <param name="line">输入参数 <c>line</c>。</param>
        /// <param name="column">输入参数 <c>column</c>。</param>
        /// <param name="number">输入参数 <c>number</c>。</param>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="warning">输入参数 <c>warning</c>。</param>
        CompilerError(String file, Int32 line, Int32 column, String number, String text,
                      bool warning = false)
            : fileName(std::move(file))
            , lineNumber(line)
            , columnNumber(column)
            , errorNumber(std::move(number))
            , errorText(std::move(text))
            , isWarning(warning)
        {}

        /// <summary>提供 <c>FileName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FileName() const noexcept { return fileName; }
        /// <summary>提供 <c>Line</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Line() const noexcept { return lineNumber; }
        /// <summary>提供 <c>Column</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Column() const noexcept { return columnNumber; }
        /// <summary>输出 <c>ErrorNumber</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ErrorNumber() const noexcept { return errorNumber; }
        /// <summary>输出 <c>ErrorText</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ErrorText() const noexcept { return errorText; }
        /// <summary>判断 <c>IsWarning</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsWarning() const noexcept { return isWarning; }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(fileName.IsEmpty() ? String("(compiler)") : fileName);
            builder.Append('(');
            builder.Append(Runtime::Convert::ToString(static_cast<Int64>(lineNumber)));
            builder.Append(',');
            builder.Append(Runtime::Convert::ToString(static_cast<Int64>(columnNumber)));
            builder.Append("): ");
            builder.Append(isWarning ? String("warning ") : String("error "));
            builder.Append(errorNumber);
            builder.Append(": ");
            builder.Append(errorText);
            return builder.ToStringMove();
        }

    private:
        /// <summary>保存 <c>fileName</c> 的状态；类型与取值范围见声明。</summary>
        String fileName;
        /// <summary>保存 <c>lineNumber</c> 的状态；类型与取值范围见声明。</summary>
        Int32 lineNumber = 0;
        /// <summary>保存 <c>columnNumber</c> 的状态；类型与取值范围见声明。</summary>
        Int32 columnNumber = 0;
        /// <summary>保存 <c>errorNumber</c> 的状态；类型与取值范围见声明。</summary>
        String errorNumber;
        /// <summary>保存 <c>errorText</c> 的状态；类型与取值范围见声明。</summary>
        String errorText;
        /// <summary>保存 <c>isWarning</c> 的状态；类型与取值范围见声明。</summary>
        bool isWarning = false;
    };

    // ========================================================================
    //  CompilerParameters
    // ========================================================================
    /// <summary>类型 <c>CompilerParameters</c>：职责与用法见下列公开成员。</summary>
    class CompilerParameters
    {
    public:
        /// <summary>提供 <c>CompilerParameters</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CompilerParameters() = default;

        /// <summary>提供 <c>CompilerParameters</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="assemblies">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CompilerParameters(Collections::List<String> assemblies)
            : referencedAssemblies(std::move(assemblies))
        {}

        /// <summary>提供 <c>OutputAssembly</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& OutputAssembly() const noexcept { return outputAssembly; }
        /// <summary>设置 <c>SetOutputAssembly</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetOutputAssembly(const String& value) { outputAssembly = value; }

        /// <summary>构造并返回 <c>GenerateExecutable</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool GenerateExecutable() const noexcept { return generateExecutable; }
        /// <summary>设置 <c>SetGenerateExecutable</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetGenerateExecutable(bool value) noexcept { generateExecutable = value; }

        /// <summary>构造并返回 <c>GenerateInMemory</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool GenerateInMemory() const noexcept { return generateInMemory; }
        /// <summary>设置 <c>SetGenerateInMemory</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetGenerateInMemory(bool value) noexcept { generateInMemory = value; }

        /// <summary>提供 <c>IncludeDebugInformation</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IncludeDebugInformation() const noexcept { return includeDebug; }
        /// <summary>设置 <c>SetIncludeDebugInformation</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIncludeDebugInformation(bool value) noexcept { includeDebug = value; }

        /// <summary>提供 <c>TreatWarningsAsErrors</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TreatWarningsAsErrors() const noexcept { return warningsAsErrors; }
        /// <summary>设置 <c>SetTreatWarningsAsErrors</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTreatWarningsAsErrors(bool value) noexcept { warningsAsErrors = value; }

        /// <summary>提供 <c>WarningLevel</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 WarningLevel() const noexcept { return warningLevel; }
        /// <summary>设置 <c>SetWarningLevel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetWarningLevel(Int32 value) noexcept { warningLevel = value; }

        /// <summary>提供 <c>CompilerOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& CompilerOptions() const noexcept { return options; }
        /// <summary>设置 <c>SetCompilerOptions</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCompilerOptions(const String& value) { options = value; }

        /// <summary>提供 <c>MainClass</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& MainClass() const noexcept { return mainClass; }
        /// <summary>设置 <c>SetMainClass</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetMainClass(const String& value) { mainClass = value; }

        /// <summary>提供 <c>ReferencedAssemblies</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<String>& ReferencedAssemblies() const noexcept
        {
            return referencedAssemblies;
        }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="assembly">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddReferencedAssembly(const String& assembly)
        {
            referencedAssemblies.PushBack(assembly);
        }

    private:
        /// <summary>保存 <c>outputAssembly</c> 的状态；类型与取值范围见声明。</summary>
        String outputAssembly;
        /// <summary>保存 <c>options</c> 的状态；类型与取值范围见声明。</summary>
        String options;
        /// <summary>保存 <c>mainClass</c> 的状态；类型与取值范围见声明。</summary>
        String mainClass;
        /// <summary>保存 <c>referencedAssemblies</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> referencedAssemblies;
        /// <summary>保存 <c>generateExecutable</c> 的状态；类型与取值范围见声明。</summary>
        bool generateExecutable = false;
        /// <summary>保存 <c>generateInMemory</c> 的状态；类型与取值范围见声明。</summary>
        bool generateInMemory = false;
        /// <summary>保存 <c>includeDebug</c> 的状态；类型与取值范围见声明。</summary>
        bool includeDebug = false;
        /// <summary>保存 <c>warningsAsErrors</c> 的状态；类型与取值范围见声明。</summary>
        bool warningsAsErrors = false;
        /// <summary>保存 <c>warningLevel</c> 的状态；类型与取值范围见声明。</summary>
        Int32 warningLevel = 4;
    };

    // ========================================================================
    //  CompilerResults
    // ========================================================================
    /// <summary>类型 <c>CompilerResults</c>：职责与用法见下列公开成员。</summary>
    class CompilerResults
    {
    public:
        /// <summary>提供 <c>CompilerResults</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CompilerResults() = default;

        /// <summary>提供 <c>PathToAssembly</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& PathToAssembly() const noexcept { return pathToAssembly; }
        /// <summary>设置 <c>SetPathToAssembly</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPathToAssembly(const String& value) { pathToAssembly = value; }

        /// <summary>提供 <c>NativeCompilerReturnValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 NativeCompilerReturnValue() const noexcept { return nativeReturnValue; }
        /// <summary>设置 <c>SetNativeCompilerReturnValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetNativeCompilerReturnValue(Int32 value) noexcept { nativeReturnValue = value; }

        /// <summary>提供 <c>Errors</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<CompilerError>& Errors() const noexcept
        {
            return errors;
        }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddError(const CompilerError& error) { errors.PushBack(error); }

        /// <summary>提供 <c>Output</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Output() const noexcept { return output; }
        /// <summary>设置 <c>SetOutput</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetOutput(const String& value) { output = value; }

        /// <summary>判断当前对象是否具有 <c>HasErrors</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasErrors() const
        {
            for (SizeType i = 0; i < errors.Count(); ++i)
            {
                if (!errors[i].IsWarning())
                {
                    return true;
                }
            }
            return false;
        }

    private:
        /// <summary>保存 <c>pathToAssembly</c> 的状态；类型与取值范围见声明。</summary>
        String pathToAssembly;
        /// <summary>保存 <c>output</c> 的状态；类型与取值范围见声明。</summary>
        String output;
        /// <summary>保存 <c>errors</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<CompilerError> errors;
        /// <summary>保存 <c>nativeReturnValue</c> 的状态；类型与取值范围见声明。</summary>
        Int32 nativeReturnValue = 0;
    };

    /// <summary>编译契约：本库没有内置实现（见文件头说明）</summary>
    class ICodeCompiler
    {
    public:
        /// <summary>提供 <c>~ICodeCompiler</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~ICodeCompiler() = default;

        /// <summary>函数 <c>CompileAssemblyFromSource</c>：按参数完成对应操作。</summary>
        /// <param name="parameters">输入参数 <c>parameters</c>。</param>
        /// <param name="sources">输入参数 <c>sources</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] virtual CompilerResults CompileAssemblyFromSource(
            const CompilerParameters& parameters,
            const Collections::List<String>& sources) = 0;
    };
}  // namespace ASL::CodeDom
