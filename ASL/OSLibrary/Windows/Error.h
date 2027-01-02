#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Error.h
//  Win32 错误码 → 可读文本 / 异常
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 错误码统一用 UInt32 表示（Windows 侧是 DWORD），不引入 DWORD 类型；
//  2. 消息文本走 FormatMessageW，并按 Windows 的习惯去掉尾部 "\r\n"；
//  3. Win32Exception 同时携带原始错误码与 HRESULT——
//       后者按 HRESULT_FROM_WIN32 的规则合成，
//     这样它能和 .NET / COM 的错误处理无缝对接；
//  4. ThrowLastError / ThrowIfFalse 只在失败时构造异常，
//     成功路径上没有任何额外开销（不格式化字符串）。
//
//  用法
//  --------------------------------------------------------------------------
//      if (::CreateDirectoryW(path, nullptr) == 0)
//      {
//          ThrowLastError("CreateDirectory");
//      }
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  常见错误码
    // ========================================================================

    /// <summary>
    /// Win32 错误码（<c>GetLastError</c> 的取值）。
    /// </summary>
    /// <remarks>
    /// 只列常用的一部分；未列出的错误码可以直接用 <c>UInt32</c> 传给
    /// <c>Describe</c> / <c>Win32Exception</c>。数值取自 WinError.h，
    /// 不随 SDK 版本变化。
    /// </remarks>
    enum class Win32ErrorCode : UInt32
    {
        /// <summary>操作成功。</summary>
        Success = 0,
        /// <summary>找不到指定的文件。</summary>
        FileNotFound = 2,
        /// <summary>找不到指定的路径。</summary>
        PathNotFound = 3,
        /// <summary>拒绝访问。</summary>
        AccessDenied = 5,
        /// <summary>句柄无效。</summary>
        InvalidHandle = 6,
        /// <summary>存储空间不足，无法处理此命令。</summary>
        NotEnoughMemory = 8,
        /// <summary>驱动器无效。</summary>
        InvalidDrive = 15,
        /// <summary>写保护。</summary>
        WriteProtect = 19,
        /// <summary>设备未就绪。</summary>
        NotReady = 21,
        /// <summary>另一个程序正在使用此文件，进程无法访问。</summary>
        SharingViolation = 32,
        /// <summary>该进程无法访问此文件，因为另一进程已锁定文件的一部分。</summary>
        LockViolation = 33,
        /// <summary>到达文件结尾。</summary>
        HandleEof = 38,
        /// <summary>磁盘已满。</summary>
        DiskFull = 39,
        /// <summary>文件已存在。</summary>
        FileExists = 80,
        /// <summary>无法创建目录或文件。</summary>
        CannotMake = 82,
        /// <summary>参数错误。</summary>
        InvalidParameter = 87,
        /// <summary>管道已结束。</summary>
        BrokenPipe = 109,
        /// <summary>无法打开匿名管道。</summary>
        OpenFailed = 110,
        /// <summary>信号灯超时时间已到。</summary>
        SemaphoreTimeout = 121,
        /// <summary>传给系统调用的数据区域太小。</summary>
        InsufficientBuffer = 122,
        /// <summary>目录不是空的。</summary>
        DirectoryNotEmpty = 145,
        /// <summary>指定的路径无效。</summary>
        BadPathName = 161,
        /// <summary>等待的进程已经结束。</summary>
        ProcessAborted = 162,
        /// <summary>文件已存在（<c>ERROR_ALREADY_EXISTS</c>，创建语义下同样返回此码）。</summary>
        AlreadyExists = 183,
        /// <summary>文件名或扩展名太长。</summary>
        FilenameExceededRange = 206,
        /// <summary>环境变量未找到。</summary>
        EnvVarNotFound = 203,
        /// <summary>没有更多文件。</summary>
        NoMoreFiles = 18,
        /// <summary>句柄状态无效（<c>ERROR_INVALID_STATE</c>）。</summary>
        InvalidState = 5023,
    };

    /// <summary>把错误码转换成系统提供的可读文本。</summary>
    /// <param name="code">Win32 错误码。</param>
    /// <returns>本地化后的消息文本；系统没有对应描述时返回空串。</returns>
    [[nodiscard]] inline String Describe(UInt32 code)
    {
        if (code == 0)
        {
            // 与 Win32 的 ERROR_SUCCESS 语义一致；用固定英文常量而不是
            // FormatMessageW，是为了让返回值不随系统语言变化（便于断言）。
            return String("The operation completed successfully.");
        }

        wchar_t buffer[1024] = {};
        const DWORD length = ::FormatMessageW(
            FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            static_cast<DWORD>(code),
            // 0 = 按系统默认语言；与 .NET 的 Win32Exception 行为一致
            0,
            buffer,
            static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0])),
            nullptr);

        if (length == 0)
        {
            return String();
        }

        // FormatMessage 会在末尾附上 "\r\n"，.NET 的 Win32Exception.Message 同样会裁掉
        int textLength = static_cast<int>(length);
        while (textLength > 0 &&
               (buffer[textLength - 1] == L'\r' || buffer[textLength - 1] == L'\n' ||
                buffer[textLength - 1] == L' ' || buffer[textLength - 1] == L'.'))
        {
            --textLength;
        }
        return Internal::Narrow(buffer, textLength);
    }

    /// <summary>按 HRESULT_FROM_WIN32 的规则把 Win32 错误码合成 HRESULT。</summary>
    /// <param name="code">Win32 错误码。</param>
    /// <returns>32 位 HRESULT。</returns>
    [[nodiscard]] inline Int32 HResultFromWin32(UInt32 code) noexcept
    {
        if (code == 0)
        {
            return 0;
        }
        // FACILITY_WIN32 = 7；只保留低 16 位，避免 0x8007xxxx 与成功码混淆
        const UInt32 masked = (code & 0x0000FFFFu) | (7u << 16) | 0x80000000u;
        return static_cast<Int32>(masked);
    }

    // ========================================================================
    //  Win32Exception
    // ========================================================================

    /// <summary>
    /// Win32 API 调用失败时抛出的异常。
    /// </summary>
    /// <remarks>
    /// 消息形如 <c>CreateDirectory 失败：拒绝访问 (Win32 错误 5: 拒绝访问。)</c>，
    /// 同时保留原始错误码，方便调用方按码分支处理。
    /// </remarks>
    class Win32Exception : public Runtime::Exception
    {
    private:
        /// <summary>保存 <c>errorCode</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 errorCode;

        [[nodiscard]] static String BuildMessage(const char* operation, UInt32 code)
        {
            String result;
            if (operation != nullptr && *operation != '\0')
            {
                result += String(operation);
                result += " 失败：";
            }
            const String text = Describe(code);
            if (!text.IsEmpty())
            {
                result += text;
            }
            else
            {
                result += "未知的 Win32 错误";
            }
            result += " (Win32 错误 ";
            result += std::to_string(code).c_str();
            result += ")";
            return result;
        }

    public:
        /// <summary>用错误码构造异常。</summary>
        /// <param name="code">Win32 错误码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Win32Exception(UInt32 code)
            : Exception(BuildMessage(nullptr, code), HResultFromWin32(code))
            , errorCode(code)
        {}

        /// <summary>用"操作名 + 错误码"构造异常。</summary>
        /// <param name="operation">失败的操作名，例如 <c>"CreateDirectory"</c>。</param>
        /// <param name="code">Win32 错误码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Win32Exception(const char* operation, UInt32 code)
            : Exception(BuildMessage(operation, code), HResultFromWin32(code))
            , errorCode(code)
        {}

        /// <summary>原始 Win32 错误码。</summary>
        /// <returns>错误码。</returns>
        [[nodiscard]] UInt32 ErrorCode() const noexcept
        {
            return errorCode;
        }

        /// <summary>把错误码与枚举里的常见项比对。</summary>
        /// <param name="candidate">待比对的错误码。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] bool Is(Win32ErrorCode candidate) const noexcept
        {
            return errorCode == static_cast<UInt32>(candidate);
        }
    };

    // ========================================================================
    //  抛错辅助
    // ========================================================================

    /// <summary>读取当前线程的错误码。</summary>
    /// <returns>错误码。</returns>
    [[nodiscard]] inline UInt32 LastError() noexcept
    {
        return Internal::LastError();
    }

    /// <summary>用当前线程的错误码抛异常。</summary>
    /// <param name="operation">失败的操作名。</param>
    /// <returns>本函数不会返回。</returns>
    [[noreturn]] inline void ThrowLastError(const char* operation = nullptr)
    {
        Runtime::ThrowHelper::Throw<Win32Exception>(operation, Internal::LastError());
    }

    /// <summary>条件失败时用当前线程的错误码抛异常。</summary>
    /// <param name="succeeded">是否成功（Win32 侧通常是 <c>!= 0</c>）。</param>
    /// <param name="operation">失败的操作名。</param>
    inline void ThrowIfFalse(bool succeeded, const char* operation = nullptr)
    {
        if (!succeeded)
        {
            ThrowLastError(operation);
        }
    }

    /// <summary>成功标志为 0 时抛异常（<c>BOOL</c> 语义的显式版本）。</summary>
    /// <param name="result">Win32 返回值，0 表示失败。</param>
    /// <param name="operation">失败的操作名。</param>
    inline void ThrowIfZero(Int32 result, const char* operation = nullptr)
    {
        if (result == 0)
        {
            ThrowLastError(operation);
        }
    }

    /// <summary>指定错误码非 0 时抛异常。</summary>
    /// <param name="code">错误码。</param>
    /// <param name="operation">失败的操作名。</param>
    inline void ThrowIfError(UInt32 code, const char* operation = nullptr)
    {
        if (code != 0)
        {
            Runtime::ThrowHelper::Throw<Win32Exception>(operation, code);
        }
    }

    /// <summary>非 HRESULT 成功值时抛异常。</summary>
    /// <param name="result">HRESULT。</param>
    /// <param name="operation">失败的操作名。</param>
    inline void ThrowIfFailed(Int32 result, const char* operation = nullptr)
    {
        if (result < 0)
        {
            // HRESULT 也是 32 位；这里保留原始值，不做 Win32 反解，
            // 因为调用方通常关心的是「失败了」而不是「映射到哪个 Win32 码」。
            Runtime::ThrowHelper::Throw<Runtime::Exception>(
                String(operation != nullptr ? operation : "COM") + " 失败 (HRESULT 0x" +
                    std::to_string(static_cast<UInt32>(result)).c_str() + ")",
                result);
        }
    }
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
