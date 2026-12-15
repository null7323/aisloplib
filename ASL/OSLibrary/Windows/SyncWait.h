#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/SyncWait.h
//  等待多个内核对象的小封装
//
//  * WaitAny：返回首个触发对象在数组中的下标；超时/失败返回 -1；
//  * WaitAll：全部触发返回 true；
//  * WaitOne：单对象等待；
//  * 句柄数量遵循 Win32 上限（MAXIMUM_WAIT_OBJECTS = 64）。
// ============================================================================

#include "Internal/Api.h"
#include "Handles.h"
#include "../../Core/Types.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>等待静态门面。</summary>
    class Wait final
    {
    public:
        /// <summary>构造 <c>Wait</c>：按参数初始化实例。</summary>
        Wait() = delete;

        /// <summary>无限等待的毫秒数。</summary>
        static constexpr UInt32 Infinite = 0xFFFFFFFFu;
        /// <summary>WaitForMultipleObjects 的句柄上限。</summary>
        static constexpr SizeType MaximumObjects = 64;

        /// <summary>等待任意一个对象触发。</summary>
        /// <param name="handles">句柄数组。</param>
        /// <param name="count">句柄数量（1..64）。</param>
        /// <param name="timeoutMs">超时毫秒，<c>Infinite</c> 表示无限。</param>
        /// <returns>触发对象下标；超时或失败返回 -1。</returns>
        [[nodiscard]] static Int32 WaitAny(const NativeHandle* handles, SizeType count,
                                           UInt32 timeoutMs = Infinite) noexcept
        {
            if (handles == nullptr || count == 0 || count > MaximumObjects) { return -1; }
            const DWORD result = ::WaitForMultipleObjects(
                static_cast<DWORD>(count), reinterpret_cast<const HANDLE*>(handles),
                0, static_cast<DWORD>(timeoutMs));
            if (result >= WAIT_OBJECT_0 && result < WAIT_OBJECT_0 + count)
            {
                return static_cast<Int32>(result - WAIT_OBJECT_0);
            }
            return -1;
        }

        /// <summary>等待全部对象触发。</summary>
        /// <param name="handles">句柄数组。</param>
        /// <param name="count">句柄数量（1..64）。</param>
        /// <param name="timeoutMs">超时毫秒。</param>
        /// <returns>全部触发返回 true；超时或失败返回 false。</returns>
        [[nodiscard]] static bool WaitAll(const NativeHandle* handles, SizeType count,
                                          UInt32 timeoutMs = Infinite) noexcept
        {
            if (handles == nullptr || count == 0 || count > MaximumObjects) { return false; }
            const DWORD result = ::WaitForMultipleObjects(
                static_cast<DWORD>(count), reinterpret_cast<const HANDLE*>(handles),
                1, static_cast<DWORD>(timeoutMs));
            return result == WAIT_OBJECT_0;
        }

        /// <summary>等待单个对象。</summary>
        /// <param name="handle">句柄。</param>
        /// <param name="timeoutMs">超时毫秒。</param>
        /// <returns>触发返回 true；超时或失败返回 false。</returns>
        [[nodiscard]] static bool WaitOne(NativeHandle handle,
                                          UInt32 timeoutMs = Infinite) noexcept
        {
            return ::WaitForSingleObject(static_cast<HANDLE>(handle),
                                         static_cast<DWORD>(timeoutMs)) == WAIT_OBJECT_0;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
