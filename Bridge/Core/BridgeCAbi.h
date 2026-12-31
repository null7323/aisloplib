#pragma once

// ============================================================================
//  Bridge/Core/BridgeCAbi.h
//  稳定 C ABI 边界（供 Python ctypes / .NET P/Invoke / Node / Lua / Rust / Go 调用）
//
//  为什么用 JSON 文本作为跨 ABI 载荷
//  --------------------------------------------------------------------------
//  C ABI 不能传递 std::string / std::vector / 异常，且各语言对 UTF-8、64 位
//  整数与结构对齐的处理存在差异。这里只暴露三种稳定形态：
//    1. 不透明运行时指针 ASLBridgeRuntime*；
//    2. 以 NUL 结尾、UTF-8 编码的 JSON 文本（入参 const char*，出参由宿主 malloc
//       分配并通过 ASLBridge_FreeString 释放）；
//    3. int32 状态码与不透明句柄 uint64。
//  任何 C++ 异常都被捕获并转换为状态码，绝不穿越 ABI 边界。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"
#include "BridgeError.h"
#include "BridgeRegistry.h"
#include "BridgeValue.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>

namespace ASL::Bridge
{
    /// <summary>C ABI 运行时上下文：持有注册表与最近一次错误。</summary>
    struct BridgeRuntime final
    {
        /// <summary>函数注册表。</summary>
        BridgeRegistry registry;
        /// <summary>最近一次调用的错误状态。</summary>
        BridgeError lastError;
        /// <summary>资源上限。</summary>
        BridgeLimits limits;
    };

    /// <summary>取得 C ABI 版本号（十进制 100 表示 1.00）。</summary>
    /// <returns>版本号。</returns>
    [[nodiscard]] inline Int32 BridgeAbiVersion() noexcept { return 100; }
}

extern "C"
{
    /// <summary>ABI 状态码：与 ASL::Bridge::BridgeStatus 数值一致。</summary>
    typedef std::int32_t ASLBridgeStatus;

    /// <summary>不透明桥接运行时指针。</summary>
    typedef struct ASLBridgeRuntimeTag ASLBridgeRuntime;

    /// <summary>返回 ABI 版本号。</summary>
    /// <returns>100 表示 1.00。</returns>
    inline ASLBridgeStatus ASLBridge_Version(void)
    {
        return ASL::Bridge::BridgeAbiVersion();
    }

    /// <summary>创建桥接运行时；失败返回 nullptr。</summary>
    /// <returns>不透明运行时指针。</returns>
    inline ASLBridgeRuntime* ASLBridge_RuntimeCreate(void)
    {
        try
        {
            return reinterpret_cast<ASLBridgeRuntime*>(new ASL::Bridge::BridgeRuntime());
        }
        catch (...)
        {
            return nullptr;
        }
    }

    /// <summary>销毁桥接运行时（nullptr 安全）。</summary>
    /// <param name="runtime">运行时指针。</param>
    inline void ASLBridge_RuntimeDestroy(ASLBridgeRuntime* runtime)
    {
        delete reinterpret_cast<ASL::Bridge::BridgeRuntime*>(runtime);
    }

    /// <summary>注册一个可由外部语言调用的函数。</summary>
    /// <param name="runtime">运行时指针。</param>
    /// <param name="name">函数名（UTF-8）。</param>
    /// <param name="minArity">最少参数个数。</param>
    /// <param name="maxArity">最多参数个数（0 表示不限）。</param>
    /// <param name="handler">C ABI 回调，签名 int32(const ASL::Bridge::BridgeValue*, size_t, ASL::Bridge::BridgeValue*)。</param>
    /// <returns>状态码；成功为 0。</returns>
    inline ASLBridgeStatus ASLBridge_Register(
        ASLBridgeRuntime* runtime, const char* name, std::int32_t minArity, std::int32_t maxArity,
        ASLBridgeStatus (*handler)(const ASL::Bridge::BridgeValue*, std::size_t,
                                   ASL::Bridge::BridgeValue*))
    {
        if (runtime == nullptr || name == nullptr || handler == nullptr || minArity < 0 ||
            maxArity < 0 || (maxArity != 0 && maxArity < minArity))
        {
            return static_cast<ASLBridgeStatus>(ASL::Bridge::BridgeStatus::InvalidArgument);
        }
        auto* rt = reinterpret_cast<ASL::Bridge::BridgeRuntime*>(runtime);
        ASL::Bridge::BridgeFunctionDescriptor desc(
            ASL::String(name), static_cast<std::size_t>(minArity),
            static_cast<std::size_t>(maxArity), ASL::Bridge::BridgeValueKind::Null,
            ASL::String());
        auto callback = [rt, handler](const ASL::Bridge::BridgeValue* args,
                                      std::size_t count) -> ASL::Bridge::BridgeValue
        {
            ASL::Bridge::BridgeValue result;
            const ASLBridgeStatus status = handler(args, count, &result);
            if (status != 0)
            {
                rt->lastError = ASL::Bridge::BridgeError(
                    static_cast<ASL::Bridge::BridgeStatus>(status),
                    ASL::String("handler returned a non-zero status"), ASL::String("CAbi"));
            }
            return result;
        };
        if (!rt->registry.Register(desc, std::move(callback), rt->lastError))
        {
            return static_cast<ASLBridgeStatus>(rt->lastError.Status());
        }
        return 0;
    }

    /// <summary>以 JSON 参数数组调用已注册函数，返回 JSON 结果（需 ASLBridge_FreeString 释放）。</summary>
    /// <param name="runtime">运行时指针。</param>
    /// <param name="name">函数名。</param>
    /// <param name="argsJson">JSON 数组文本。</param>
    /// <param name="outJson">输出：JSON 结果文本指针；失败时置为 nullptr。</param>
    /// <returns>状态码；成功为 0。</returns>
    inline ASLBridgeStatus ASLBridge_CallJson(ASLBridgeRuntime* runtime, const char* name,
                                              const char* argsJson, char** outJson)
    {
        if (outJson != nullptr) { *outJson = nullptr; }
        if (runtime == nullptr || name == nullptr || argsJson == nullptr || outJson == nullptr)
        {
            return static_cast<ASLBridgeStatus>(ASL::Bridge::BridgeStatus::InvalidArgument);
        }
        auto* rt = reinterpret_cast<ASL::Bridge::BridgeRuntime*>(runtime);
        try
        {
            const ASL::String result = rt->registry.InvokeJson(
                ASL::String(name), ASL::String(argsJson), rt->lastError);
            if (!rt->lastError.IsOk())
            {
                return static_cast<ASLBridgeStatus>(rt->lastError.Status());
            }
            const std::size_t length = result.Length();
            char* buffer = static_cast<char*>(std::malloc(length + 1u));
            if (buffer == nullptr)
            {
                rt->lastError = ASL::Bridge::BridgeError(
                    ASL::Bridge::BridgeStatus::LimitExceeded,
                    ASL::String("out of memory while allocating ABI result"),
                    ASL::String("CAbi"));
                return static_cast<ASLBridgeStatus>(rt->lastError.Status());
            }
            if (length != 0) { std::memcpy(buffer, result.Data(), length); }
            buffer[length] = '\0';
            *outJson = buffer;
            return 0;
        }
        catch (...)
        {
            rt->lastError = ASL::Bridge::BridgeError(
                ASL::Bridge::BridgeStatus::RuntimeError,
                ASL::String("unexpected exception in ASLBridge_CallJson"),
                ASL::String("CAbi"));
            return static_cast<ASLBridgeStatus>(rt->lastError.Status());
        }
    }

    /// <summary>取得最近一次错误的格式化文本（需 ASLBridge_FreeString 释放）。</summary>
    /// <param name="runtime">运行时指针。</param>
    /// <returns>错误文本或空串。</returns>
    inline char* ASLBridge_LastError(ASLBridgeRuntime* runtime)
    {
        if (runtime == nullptr) { return nullptr; }
        auto* rt = reinterpret_cast<ASL::Bridge::BridgeRuntime*>(runtime);
        const ASL::String text = rt->lastError.Format();
        char* buffer = static_cast<char*>(std::malloc(text.Length() + 1u));
        if (buffer == nullptr) { return nullptr; }
        if (!text.IsEmpty()) { std::memcpy(buffer, text.Data(), text.Length()); }
        buffer[text.Length()] = '\0';
        return buffer;
    }

    /// <summary>释放由 C ABI 分配的 UTF-8 字符串。</summary>
    /// <param name="text">字符串指针（nullptr 安全）。</param>
    inline void ASLBridge_FreeString(char* text) { std::free(text); }

    /// <summary>取得已注册函数数量。</summary>
    /// <param name="runtime">运行时指针。</param>
    /// <returns>函数个数；runtime 为空返回 0。</returns>
    inline std::int32_t ASLBridge_Count(ASLBridgeRuntime* runtime)
    {
        if (runtime == nullptr) { return 0; }
        return static_cast<std::int32_t>(
            reinterpret_cast<ASL::Bridge::BridgeRuntime*>(runtime)->registry.Count());
    }
}
