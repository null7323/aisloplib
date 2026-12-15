#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Debugger.h
//  调试器检测与交互：IsDebuggerPresent / CheckRemoteDebuggerPresent /
//  OutputDebugString（宽字符版）/ DebugBreak
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 与 Processes.h 一致：公开 API 不出现 Win32 类型；失败/异常路径
//     返回 false，不抛异常；
//  2. 反调试场景（授权保护 / 反作弊）与本库的调试输出场景（诊断）都在
//     这一个门面里，避免散落的 P/Invoke；
//  3. CheckRemoteDebuggerPresent 对别的进程查询需要
//     PROCESS_QUERY_INFORMATION 权限——失败返回 false 是常态。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "Error.h"
#include "Handles.h"
#include "Processes.h"
#include "Internal/Api.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>调试器检测与交互门面。</summary>
    class Debugger final
    {
    public:
        /// <summary>构造 <c>Debugger</c>：按参数初始化实例。</summary>
        Debugger() = delete;

        /// <summary>当前进程是否正被用户态调试器附加（IsDebuggerPresent）。</summary>
        /// <returns>被附加返回 true。</returns>
        [[nodiscard]] static bool IsDebuggerPresent() noexcept
        {
            return ::IsDebuggerPresent() != 0;
        }

        /// <summary>检查指定进程是否被调试器附加（CheckRemoteDebuggerPresent）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="debuggerPresent">输出：目标进程是否被调试。</param>
        /// <returns>查询是否成功（权限不足 / 进程不存在返回 false）。</returns>
        [[nodiscard]] static bool TryCheckRemoteDebuggerPresent(
            UInt32 processId, bool& debuggerPresent)
        {
            debuggerPresent = false;
            UniqueHandle process(reinterpret_cast<NativeHandle>(
                ::OpenProcess(0x0400u /* PROCESS_QUERY_INFORMATION */, false,
                              static_cast<DWORD>(processId))));
            if (!process.IsValid())
            {
                return false;
            }
            BOOL present = 0;
            if (::CheckRemoteDebuggerPresent(static_cast<HANDLE>(process.Get()),
                                             &present) == 0)
            {
                return false;
            }
            debuggerPresent = present != 0;
            return true;
        }

        /// <summary>向系统调试器发送诊断文本（OutputDebugStringW；无调试器时为空操作）。</summary>
        /// <param name="message">诊断文本。</param>
        static void OutputDebugMessage(const String& message)
        {
            // String 转 NUL 结尾宽字符串：预留 +1 的终结符空间
            const SizeType length = message.Length();
            std::vector<wchar_t> buffer(length + 1u, L'\0');
            for (SizeType i = 0; i < length; ++i)
            {
                // 窄字符直接提升（诊断文本约定为 ASCII / UTF-8 低字节）
                buffer[i] = static_cast<wchar_t>(static_cast<unsigned char>(message[i]));
            }
            ::OutputDebugStringW(buffer.data());
        }

        /// <summary>在当前进程触发断点异常（DebugBreak；无调试器时进程会崩溃，
        /// 调用前请先用 IsDebuggerPresent 判断）。</summary>
        static void Break() noexcept
        {
            ::DebugBreak();
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
