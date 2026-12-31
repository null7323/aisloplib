#pragma once

// ============================================================================
//  Bridge/Core/BridgeError.h
//  跨语言桥接的统一状态码与错误对象
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 所有跨 ABI 边界的调用都返回 BridgeStatus，绝对不让 C++ 异常穿越 C ABI；
//  * 错误文本使用 UTF-8 / ASL::String，长度受调用方限制，避免跨语言缓冲区溢出；
//  * 状态码与 Python errno / .NET HRESULT / Node N-API 状态保持一一对应的语义，
//    具体映射见 Bridge/Python/PythonErrorMapper.h 等桥接适配器。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <string>
#include <utility>

namespace ASL::Bridge
{
    /// <summary>跨语言桥接状态码。</summary>
    enum class BridgeStatus : Int32
    {
        /// <summary>调用成功。</summary>
        Ok = 0,
        /// <summary>参数为空、数量不符或格式错误。</summary>
        InvalidArgument = 1,
        /// <summary>值类型与目标语言期望类型不匹配。</summary>
        TypeMismatch = 2,
        /// <summary>数值或长度超出允许范围。</summary>
        OutOfRange = 3,
        /// <summary>名字、句柄或符号不存在。</summary>
        NotFound = 4,
        /// <summary>同名函数或句柄已存在。</summary>
        AlreadyExists = 5,
        /// <summary>操作超时。</summary>
        Timeout = 6,
        /// <summary>权限或沙箱策略不允许本次操作。</summary>
        PermissionDenied = 7,
        /// <summary>目标语言或运行时不支持该操作。</summary>
        Unsupported = 8,
        /// <summary>目标语言抛出的运行时异常。</summary>
        RuntimeError = 9,
        /// <summary>调用被主动取消或中止。</summary>
        Aborted = 10,
        /// <summary>动态库加载失败。</summary>
        LibraryLoadFailed = 11,
        /// <summary>动态库中没有 requested 符号。</summary>
        SymbolNotFound = 12,
        /// <summary>超过输入字节或递归深度上限。</summary>
        LimitExceeded = 13,
        /// <summary>目标对象生命周期已结束或句柄失效。</summary>
        InvalidHandle = 14
    };

    /// <summary>把状态码转成稳定的英文标识，便于日志与跨语言错误映射。</summary>
    /// <param name="status">状态码。</param>
    /// <returns>不含空格的标识文本。</returns>
    [[nodiscard]] inline const char* StatusName(BridgeStatus status) noexcept
    {
        switch (status)
        {
        case BridgeStatus::Ok:                 return "Ok";
        case BridgeStatus::InvalidArgument:    return "InvalidArgument";
        case BridgeStatus::TypeMismatch:       return "TypeMismatch";
        case BridgeStatus::OutOfRange:         return "OutOfRange";
        case BridgeStatus::NotFound:           return "NotFound";
        case BridgeStatus::AlreadyExists:      return "AlreadyExists";
        case BridgeStatus::Timeout:            return "Timeout";
        case BridgeStatus::PermissionDenied:   return "PermissionDenied";
        case BridgeStatus::Unsupported:        return "Unsupported";
        case BridgeStatus::RuntimeError:       return "RuntimeError";
        case BridgeStatus::Aborted:            return "Aborted";
        case BridgeStatus::LibraryLoadFailed:  return "LibraryLoadFailed";
        case BridgeStatus::SymbolNotFound:     return "SymbolNotFound";
        case BridgeStatus::LimitExceeded:      return "LimitExceeded";
        case BridgeStatus::InvalidHandle:      return "InvalidHandle";
        default:                               return "Unknown";
        }
    }

    /// <summary>判断状态码是否表示成功。</summary>
    /// <param name="status">状态码。</param>
    /// <returns>为 Ok 返回 true。</returns>
    [[nodiscard]] inline bool IsOk(BridgeStatus status) noexcept
    {
        return status == BridgeStatus::Ok;
    }

    /// <summary>桥接错误：状态码 + 来源 + 可读描述。</summary>
    class BridgeError final
    {
    public:
        /// <summary>构造一个成功状态。</summary>
        BridgeError() noexcept : status(BridgeStatus::Ok) {}

        /// <summary>构造带描述的错误。</summary>
        /// <param name="code">错误状态码。</param>
        /// <param name="message">UTF-8 错误描述。</param>
        /// <param name="origin">发生错误的模块名，如 "Python" 或 "CAbi"。</param>
        BridgeError(BridgeStatus code, String message, String origin = String())
            : status(code), text(std::move(message)), source(std::move(origin))
        {}

        /// <summary>重置为成功状态并清空文本。</summary>
        void Clear() noexcept
        {
            status = BridgeStatus::Ok;
            text.Clear();
            source.Clear();
        }

        /// <summary>取得状态码。</summary>
        /// <returns>当前状态码。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status; }

        /// <summary>判断是否成功。</summary>
        /// <returns>状态码为 Ok 时返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return status == BridgeStatus::Ok; }

        /// <summary>取得错误描述文本。</summary>
        /// <returns>UTF-8 描述；成功时为空串。</returns>
        [[nodiscard]] const String& Message() const noexcept { return text; }

        /// <summary>取得错误来源模块名。</summary>
        /// <returns>来源标识；未提供时为空串。</returns>
        [[nodiscard]] const String& Origin() const noexcept { return source; }

        /// <summary>生成 "Source[StatusName]: message" 形式的可读文本。</summary>
        /// <returns>便于日志输出的完整描述。</returns>
        [[nodiscard]] String Format() const
        {
            StringBuilder builder;
            if (!source.IsEmpty())
            {
                builder.Append(source);
                builder.Append('[');
            }
            builder.Append(StatusName(status));
            if (!source.IsEmpty())
            {
                builder.Append(']');
            }
            if (!text.IsEmpty())
            {
                builder.Append(": ");
                builder.Append(text);
            }
            return builder.ToStringMove();
        }

        /// <summary>状态码字段。</summary>
        BridgeStatus status;
        /// <summary>错误描述文本。</summary>
        String text;
        /// <summary>错误来源标识。</summary>
        String source;
    };
}
