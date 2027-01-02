#pragma once

// ============================================================================
//  ASL/Runtime/Exceptions.h
//  异常类型体系（对应 System 命名空间下的 Exception 家族）
//
//  设计要点：
//    * 根类型 Exception 继承 std::exception，所以既能被 catch (const
//      Exception&) 捕获，也能被现有的 catch (const std::exception&) 捕获，
//      与库外代码互操作不需要适配层；
//    * 只保存消息与 HResult，不保存调用栈——C++ 里可靠的栈回溯需要平台
//      相关 API，跨平台成本高于收益，需要时由调用方自行采集；
//    * 名字与 .NET 一一对应：ArgumentException /
//      ArgumentOutOfRangeException / InvalidOperationException /
//      FormatException / IndexOutOfRangeException / KeyNotFoundException /
//      NotSupportedException / IOException / TimeoutException /
//      ObjectDisposedException / OverflowException / DivideByZeroException /
//      OperationCanceledException / UriFormatException。
// ============================================================================

// 标记"本头文件正在解析"：String.h 末尾要靠它判断此刻能不能安全地
// 反向包含 Text/StringFormat.h（那里需要用到本文件定义的异常类型）。
// 若本文件是 TU 的第一个头，String.h 解析结束时异常类型还不完整，
// 反向包含会失败，所以那种情况留给后续的 Text/Text.h 完成包含。
#define ASL_EXCEPTIONS_IN_PROGRESS 1

#include "../Core/Types.h"
#include "../String.h"
#include "ThrowHelper.h"

#include <exception>
#include <utility>

namespace ASL::Runtime
{
    // ========================================================================
    //  Exception —— 所有 ASL 异常的基类
    // ========================================================================
    /// <summary>类型 <c>Exception</c>：职责与用法见下列公开成员。</summary>
    class Exception : public std::exception
    {
    private:
        /// <summary>保存 <c>message</c> 的状态；类型与取值范围见声明。</summary>
        String message;
        /// <summary>保存 <c>hresult</c> 的状态；类型与取值范围见声明。</summary>
        int hresult;

    public:
        /// <summary>提供 <c>Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Exception() noexcept
            : message(String("ASL exception"))
            , hresult(static_cast<int>(0x80131500u))
        {}

        /// <summary>提供 <c>Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Exception(String text) noexcept
            : message(std::move(text))
            , hresult(static_cast<int>(0x80131500u))
        {}

        /// <summary>提供 <c>Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Exception(String text, int result) noexcept
            : message(std::move(text))
            , hresult(result)
        {}

        /// <summary>构造 <c>Exception</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Exception&amp;</c>。</param>
        Exception(const Exception&) = default;
        /// <summary>构造 <c>Exception</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Exception&amp;&amp;</c>。</param>
        Exception(Exception&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Exception& operator=(const Exception&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Exception& operator=(Exception&&) noexcept = default;

        /// <summary>提供 <c>~Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Exception() override = default;

        /// <summary>提供 <c>Message</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Message() const noexcept
        {
            return message;
        }

        /// <summary>与 COM / .NET 对齐的 32 位错误码（默认 COR_E_EXCEPTION）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int HResult() const noexcept
        {
            return hresult;
        }

        /// <summary>提供 <c>what</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* what() const noexcept override
        {
            return message.CStr();
        }
    };

    // ========================================================================
    //  派生类型：构造函数只做转发，行为差异体现在类型本身
    // ========================================================================

    /// <summary>类型 <c>SystemException</c>：职责与用法见下列公开成员。</summary>
    class SystemException : public Exception
    {
    public:
        /// <summary>提供 <c>SystemException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SystemException() noexcept : Exception(String("System error")) {}
        /// <summary>提供 <c>SystemException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SystemException(String text) noexcept : Exception(std::move(text)) {}
    };

    /// <summary>内存不足（对应 System.OutOfMemoryException）</summary>
    class OutOfMemoryException : public SystemException
    {
    public:
        /// <summary>提供 <c>OutOfMemoryException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OutOfMemoryException() noexcept
            : SystemException(String("Insufficient memory"))
        {}

        /// <summary>提供 <c>OutOfMemoryException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit OutOfMemoryException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>ArgumentException</c>：职责与用法见下列公开成员。</summary>
    class ArgumentException : public SystemException
    {
    private:
        /// <summary>保存 <c>parameter</c> 的状态；类型与取值范围见声明。</summary>
        String parameter;

    public:
        /// <summary>提供 <c>ArgumentException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArgumentException() noexcept
            : SystemException(String("Invalid argument"))
        {}

        /// <summary>提供 <c>ArgumentException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArgumentException(String text) noexcept
            : SystemException(std::move(text))
        {}

        /// <summary>提供 <c>ArgumentException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="parameterName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArgumentException(String text, String parameterName) noexcept
            : SystemException(std::move(text))
            , parameter(std::move(parameterName))
        {}

        /// <summary>出错的参数名（可能为空）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ParameterName() const noexcept
        {
            return parameter;
        }
    };

    /// <summary>类型 <c>ArgumentNullException</c>：职责与用法见下列公开成员。</summary>
    class ArgumentNullException : public ArgumentException
    {
    public:
        /// <summary>提供 <c>ArgumentNullException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArgumentNullException() noexcept
            : ArgumentException(String("Value cannot be null"))
        {}

        /// <summary>提供 <c>ArgumentNullException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="parameterName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArgumentNullException(String parameterName) noexcept
            : ArgumentException(String("Value cannot be null: ") + parameterName, parameterName)
        {}
    };

    /// <summary>类型 <c>ArgumentOutOfRangeException</c>：职责与用法见下列公开成员。</summary>
    class ArgumentOutOfRangeException : public ArgumentException
    {
    public:
        /// <summary>提供 <c>ArgumentOutOfRangeException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArgumentOutOfRangeException() noexcept
            : ArgumentException(String("Argument out of range"))
        {}

        /// <summary>提供 <c>ArgumentOutOfRangeException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="parameterName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArgumentOutOfRangeException(String parameterName) noexcept
            : ArgumentException(String("Argument out of range: ") + parameterName, parameterName)
        {}
    };

    /// <summary>类型 <c>InvalidOperationException</c>：职责与用法见下列公开成员。</summary>
    class InvalidOperationException : public SystemException
    {
    public:
        /// <summary>提供 <c>InvalidOperationException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        InvalidOperationException() noexcept
            : SystemException(String("Operation is not valid for the current state"))
        {}

        /// <summary>提供 <c>InvalidOperationException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit InvalidOperationException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>NotSupportedException</c>：职责与用法见下列公开成员。</summary>
    class NotSupportedException : public SystemException
    {
    public:
        /// <summary>提供 <c>NotSupportedException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NotSupportedException() noexcept
            : SystemException(String("Operation is not supported"))
        {}

        /// <summary>提供 <c>NotSupportedException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit NotSupportedException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>FormatException</c>：职责与用法见下列公开成员。</summary>
    class FormatException : public SystemException
    {
    public:
        /// <summary>提供 <c>FormatException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        FormatException() noexcept
            : SystemException(String("Input string was not in a correct format"))
        {}

        /// <summary>提供 <c>FormatException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        explicit FormatException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>OverflowException</c>：职责与用法见下列公开成员。</summary>
    class OverflowException : public SystemException
    {
    public:
        /// <summary>提供 <c>OverflowException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OverflowException() noexcept
            : SystemException(String("Arithmetic operation resulted in an overflow"))
        {}

        /// <summary>提供 <c>OverflowException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit OverflowException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>
    /// System.ArithmeticException：算术、类型转换或转换操作出错的基类。
    /// MathF.Sign(NaN) / Math.Sign(NaN) 抛这个类型。
    /// </summary>
    class ArithmeticException : public SystemException
    {
    public:
        /// <summary>提供 <c>ArithmeticException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArithmeticException() noexcept
            : SystemException(String("Arithmetic operation resulted in an error"))
        {}

        /// <summary>提供 <c>ArithmeticException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArithmeticException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>DivideByZeroException</c>：职责与用法见下列公开成员。</summary>
    class DivideByZeroException : public SystemException
    {
    public:
        /// <summary>提供 <c>DivideByZeroException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DivideByZeroException() noexcept
            : SystemException(String("Attempted to divide by zero"))
        {}

        /// <summary>提供 <c>DivideByZeroException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DivideByZeroException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>IndexOutOfRangeException</c>：职责与用法见下列公开成员。</summary>
    class IndexOutOfRangeException : public SystemException
    {
    public:
        /// <summary>提供 <c>IndexOutOfRangeException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IndexOutOfRangeException() noexcept
            : SystemException(String("Index was outside the bounds of the array"))
        {}

        /// <summary>提供 <c>IndexOutOfRangeException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit IndexOutOfRangeException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>KeyNotFoundException</c>：职责与用法见下列公开成员。</summary>
    class KeyNotFoundException : public SystemException
    {
    public:
        /// <summary>提供 <c>KeyNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        KeyNotFoundException() noexcept
            : SystemException(String("The given key was not present in the dictionary"))
        {}

        /// <summary>提供 <c>KeyNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit KeyNotFoundException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>NullReferenceException</c>：职责与用法见下列公开成员。</summary>
    class NullReferenceException : public SystemException
    {
    public:
        /// <summary>提供 <c>NullReferenceException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NullReferenceException() noexcept
            : SystemException(String("Object reference not set to an instance of an object"))
        {}
    };

    /// <summary>类型 <c>ObjectDisposedException</c>：职责与用法见下列公开成员。</summary>
    class ObjectDisposedException : public InvalidOperationException
    {
    public:
        /// <summary>提供 <c>ObjectDisposedException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="objectName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ObjectDisposedException(String objectName) noexcept
            : InvalidOperationException(String("Cannot access a disposed object: ") + objectName)
        {}
    };

    /// <summary>类型 <c>TimeoutException</c>：职责与用法见下列公开成员。</summary>
    class TimeoutException : public SystemException
    {
    public:
        /// <summary>提供 <c>TimeoutException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TimeoutException() noexcept
            : SystemException(String("The operation has timed out"))
        {}

        /// <summary>提供 <c>TimeoutException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TimeoutException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>IOException</c>：职责与用法见下列公开成员。</summary>
    class IOException : public SystemException
    {
    public:
        /// <summary>提供 <c>IOException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IOException() noexcept
            : SystemException(String("An I/O error occurred"))
        {}

        /// <summary>提供 <c>IOException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit IOException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>OperationCanceledException</c>：职责与用法见下列公开成员。</summary>
    class OperationCanceledException : public SystemException
    {
    public:
        /// <summary>提供 <c>OperationCanceledException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OperationCanceledException() noexcept
            : SystemException(String("The operation was canceled"))
        {}

        /// <summary>提供 <c>OperationCanceledException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit OperationCanceledException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>UriFormatException</c>：职责与用法见下列公开成员。</summary>
    class UriFormatException : public FormatException
    {
    public:
        /// <summary>提供 <c>UriFormatException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UriFormatException() noexcept
            : FormatException(String("Invalid URI: the format of the URI could not be determined"))
        {}

        /// <summary>提供 <c>UriFormatException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UriFormatException(String text) noexcept
            : FormatException(std::move(text))
        {}
    };

    /// <summary>类型 <c>NotImplementedException</c>：职责与用法见下列公开成员。</summary>
    class NotImplementedException : public SystemException
    {
    public:
        /// <summary>提供 <c>NotImplementedException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NotImplementedException() noexcept
            : SystemException(String("The method or operation is not implemented"))
        {}

        /// <summary>提供 <c>NotImplementedException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit NotImplementedException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>InvalidCastException</c>：职责与用法见下列公开成员。</summary>
    class InvalidCastException : public SystemException
    {
    public:
        /// <summary>提供 <c>InvalidCastException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        InvalidCastException() noexcept
            : SystemException(String("Specified cast is not valid"))
        {}

        /// <summary>提供 <c>InvalidCastException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit InvalidCastException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>与 System.IO.InvalidDataException 对齐：数据损坏 / 校验失败</summary>
    class InvalidDataException : public SystemException
    {
    public:
        /// <summary>提供 <c>InvalidDataException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        InvalidDataException() noexcept
            : SystemException(String("The data is invalid"))
        {}

        /// <summary>提供 <c>InvalidDataException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit InvalidDataException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>EndOfStreamException</c>：职责与用法见下列公开成员。</summary>
    class EndOfStreamException : public IOException
    {
    public:
        /// <summary>提供 <c>EndOfStreamException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EndOfStreamException() noexcept
            : IOException(String("Attempted to read past the end of the stream"))
        {}

        /// <summary>提供 <c>EndOfStreamException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit EndOfStreamException(String text) noexcept
            : IOException(std::move(text))
        {}
    };

    /// <summary>类型 <c>UnauthorizedAccessException</c>：职责与用法见下列公开成员。</summary>
    class UnauthorizedAccessException : public SystemException
    {
    public:
        /// <summary>提供 <c>UnauthorizedAccessException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UnauthorizedAccessException() noexcept
            : SystemException(String("Access to the path is denied"))
        {}

        /// <summary>提供 <c>UnauthorizedAccessException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UnauthorizedAccessException(String text) noexcept
            : SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>FileNotFoundException</c>：职责与用法见下列公开成员。</summary>
    class FileNotFoundException : public IOException
    {
    public:
        /// <summary>提供 <c>FileNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FileNotFoundException() noexcept
            : IOException(String("Could not find file"))
        {}

        /// <summary>提供 <c>FileNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FileNotFoundException(String text) noexcept
            : IOException(std::move(text))
        {}
    };

    /// <summary>类型 <c>DirectoryNotFoundException</c>：职责与用法见下列公开成员。</summary>
    class DirectoryNotFoundException : public IOException
    {
    public:
        /// <summary>提供 <c>DirectoryNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DirectoryNotFoundException() noexcept
            : IOException(String("Could not find a part of the path"))
        {}

        /// <summary>提供 <c>DirectoryNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DirectoryNotFoundException(String text) noexcept
            : IOException(std::move(text))
        {}
    };

    /// <summary>类型 <c>DriveNotFoundException</c>：职责与用法见下列公开成员。</summary>
    class DriveNotFoundException : public IOException
    {
    public:
        /// <summary>提供 <c>DriveNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DriveNotFoundException() noexcept
            : IOException(String("Could not find the drive"))
        {}

        /// <summary>提供 <c>DriveNotFoundException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DriveNotFoundException(String text) noexcept
            : IOException(std::move(text))
        {}
    };

    /// <summary>类型 <c>PathTooLongException</c>：职责与用法见下列公开成员。</summary>
    class PathTooLongException : public IOException
    {
    public:
        /// <summary>提供 <c>PathTooLongException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PathTooLongException() noexcept
            : IOException(String("The specified path is too long"))
        {}

        /// <summary>提供 <c>PathTooLongException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PathTooLongException(String text) noexcept
            : IOException(std::move(text))
        {}
    };

    // ========================================================================
    //  ThrowHelpers —— 把"抛 ASL 异常"从热路径里挪出去（泛型核心见 ThrowHelper.h）
    //
    //  为什么必须 noinline
    //  -----------------------------------------------------------------------
    //  * 在容器越界检查、可空解引用、格式校验这些位置直接写 throw，编译器会把
    //    异常对象的构造、栈展开表（.pdata / LSDA）、以及可能的 String 拼接全部
    //    内联进每个调用点。一个被 200 处调用的 operator[] 会让这些代码重复 200
    //    份，代码尺寸和 icache 命中率都会被拖垮。
    //  * 把 throw 收敛到一个 ASL_NOINLINE 的冷函数里，热路径只剩一次比较 +
    //    一次 call；冷函数被集中到 .text 的尾部，不占用热路径的缓存行。
    //  * 这也是 .NET JIT 里 ThrowHelper.ThrowXxx 的同一个思路：抛出点与检查点
    //    分离，JIT 才能把正常路径排成顺序执行。
    // ========================================================================
    /// <summary>类型 <c>ThrowHelpers</c>：抛 ASL 异常体系的专用 noinline 函数集合。</summary>
    /// <remarks>继承零依赖核心 <see cref="ThrowHelper"/> 的泛型
    /// <c>Throw&lt;T&gt;</c>；本类新增的专用方法依赖本文件的异常类型定义。</remarks>
    class ThrowHelpers : public ThrowHelper
    {
    public:
        /// <summary>通用的不内联抛出：ThrowHelper::Throw&lt;ArgumentException&gt;(String("..."));</summary>
        template <typename TException, typename... TArguments>
        [[noreturn]] ASL_NOINLINE static void Throw(TArguments&&... arguments)
        {
            throw TException(std::forward<TArguments>(arguments)...);
        }

        /// <summary>函数 <c>ThrowException</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowException(const char* text)
        {
            throw Exception(String(text));
        }

        /// <summary>函数 <c>ThrowIndexOutOfRange</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowIndexOutOfRange()
        {
            throw IndexOutOfRangeException();
        }

        /// <summary>函数 <c>ThrowArgumentNull</c>：按参数完成对应操作。</summary>
        /// <param name="parameterName">输入参数 <c>parameterName</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowArgumentNull(const char* parameterName)
        {
            throw ArgumentNullException(String(parameterName));
        }

        /// <summary>函数 <c>ThrowArgumentOutOfRange</c>：按参数完成对应操作。</summary>
        /// <param name="parameterName">输入参数 <c>parameterName</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowArgumentOutOfRange(const char* parameterName)
        {
            throw ArgumentOutOfRangeException(String(parameterName));
        }

        /// <summary>函数 <c>ThrowArgument</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="parameterName">输入参数 <c>parameterName</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowArgument(const char* text, const char* parameterName)
        {
            throw ArgumentException(String(text), String(parameterName));
        }

        /// <summary>函数 <c>ThrowInvalidOperation</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowInvalidOperation(const char* text)
        {
            throw InvalidOperationException(String(text));
        }

        /// <summary>函数 <c>ThrowNotSupported</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowNotSupported(const char* text)
        {
            throw NotSupportedException(String(text));
        }

        /// <summary>函数 <c>ThrowOutOfMemory</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowOutOfMemory()
        {
            throw OutOfMemoryException();
        }

        /// <summary>函数 <c>ThrowObjectDisposed</c>：按参数完成对应操作。</summary>
        /// <param name="objectName">输入参数 <c>objectName</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowObjectDisposed(const char* objectName)
        {
            throw ObjectDisposedException(String(objectName));
        }

        /// <summary>函数 <c>ThrowKeyNotFound</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowKeyNotFound()
        {
            throw KeyNotFoundException();
        }

        /// <summary>函数 <c>ThrowFormat</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowFormat()
        {
            throw FormatException();
        }

        /// <summary>函数 <c>ThrowOverflow</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowOverflow()
        {
            throw OverflowException();
        }

        /// <summary>函数 <c>ThrowDivideByZero</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowDivideByZero()
        {
            throw DivideByZeroException();
        }

        /// <summary>函数 <c>ThrowNullReference</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowNullReference()
        {
            throw NullReferenceException();
        }

        /// <summary>函数 <c>ThrowTimeout</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowTimeout()
        {
            throw TimeoutException();
        }

        /// <summary>函数 <c>ThrowEndOfStream</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowEndOfStream()
        {
            throw EndOfStreamException();
        }

        /// <summary>函数 <c>ThrowFileNotFound</c>：按参数完成对应操作。</summary>
        /// <param name="path">输入参数 <c>path</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowFileNotFound(const String& path)
        {
            throw FileNotFoundException(String("File not found: ") + path);
        }

        /// <summary>函数 <c>ThrowDriveNotFound</c>：按参数完成对应操作。</summary>
        /// <param name="path">输入参数 <c>path</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowDriveNotFound(const String& path)
        {
            throw DriveNotFoundException(String("Drive not found: ") + path);
        }

        /// <summary>函数 <c>ThrowIOException</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowIOException(const char* text)
        {
            throw IOException(String(text));
        }

        /// <summary>函数 <c>ThrowInvalidData</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowInvalidData(const char* text)
        {
            throw InvalidDataException(String(text));
        }

        /// <summary>函数 <c>ThrowIo</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowIo(const char* text)
        {
            throw IOException(String(text));
        }

        /// <summary>函数 <c>ThrowNotImplemented</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[noreturn]] ASL_NOINLINE static void ThrowNotImplemented()
        {
            throw NotImplementedException();
        }
    };
}  // namespace ASL::Runtime

// ----------------------------------------------------------------------------
//  抛出宏：把类型名写得短一些
//      ASL_THROW(ArgumentException, String("bad"));
//      ASL_THROW(OverflowException);
//  展开目标始终是同一个 noinline 冷函数模板，因此调用点不会生成展开表。
// ----------------------------------------------------------------------------
//
//  这里刻意**不用** __VA_OPT__：它是 C++20 的新预处理特性，而 MSVC 的 cl.exe
//  默认仍走"传统预处理器"，遇到 __VA_OPT__ 会直接报 C3861（要加 /Zc:preprocessor
//  才行）。Throw 本身就是变参模板，参数原样转发即可，无参时展开成
//  `Throw<T>()`、有参时是 `Throw<T>(String("..."))`，两套预处理器都认。
#define ASL_THROW(type, ...)                                                 \
    ::ASL::Runtime::ThrowHelper::Throw<type>(__VA_ARGS__)

#undef ASL_EXCEPTIONS_IN_PROGRESS
