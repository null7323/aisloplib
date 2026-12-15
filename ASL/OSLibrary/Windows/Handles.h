#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Handles.h
//  Win32 句柄的 RAII 封装
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 句柄的公开表示是 <c>void*</c>（见 Internal/Api.h 的 <c>NativeHandle</c>），
//     所以本头文件不把 <c>HANDLE</c> 这个 typedef 带进用户代码；
//  2. 关闭方式由 traits 决定（CloseHandle / FindClose / RegCloseKey /
//     FreeLibrary），一个模板覆盖全部种类，不给每种句柄重复写一个类；
//  3. 只可移动、不可拷贝——句柄有唯一所有权；
//  4. 「有效」判定同时排除 <c>nullptr</c> 与 <c>INVALID_HANDLE_VALUE</c>：
//     Win32 里这两个都表示失败，但后者不是空指针，直接写 <c>if (h)</c> 会漏判。
//
//  用法
//  --------------------------------------------------------------------------
//      UniqueHandle process(::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,
//                                         0, pid));
//      if (!process)
//      {
//          ThrowLastError("OpenProcess");
//      }
//      DWORD code = 0;
//      ::GetExitCodeProcess(static_cast<HANDLE>(process.Get()), &code);
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

    #include <utility>

namespace ASL::OSLibrary::Windows
{
    /// <summary>
    /// <c>INVALID_HANDLE_VALUE</c> 的可移植表示（等于 <c>(void*)-1</c>）。
    /// </summary>
    /// <remarks>
    /// 不能写成 constexpr 变量：<c>reinterpret_cast</c> 不是常量表达式，
    /// 而 <c>(void*)-1</c> 在不同编译器下对 constexpr 的支持并不一致。
    /// 这是一个纯读取函数，会被内联成一条常量加载。
    /// 迁移后 <c>IntPtr</c> 已是指针类型，故先经 <c>NativeInteger</c> 中转再转成 <c>void*</c>。
    /// </remarks>
    /// <returns><c>INVALID_HANDLE_VALUE</c> 的值。</returns>
    [[nodiscard]] inline NativeHandle InvalidHandleValue() noexcept
    {
        return reinterpret_cast<NativeHandle>(reinterpret_cast<IntPtr>(static_cast<NativeInteger>(-1)));
    }

    // ========================================================================
    //  关闭策略
    // ========================================================================

    /// <summary>通用内核对象句柄（<c>CloseHandle</c>）。</summary>
    struct HandleTraits
    {
        /// <summary>句柄是否有效。</summary>
        /// <param name="handle">句柄。</param>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] static bool IsValid(NativeHandle handle) noexcept
        {
            return handle != nullptr && handle != InvalidHandleValue();
        }

        /// <summary>关闭句柄；无效句柄为空操作。</summary>
        /// <param name="handle">句柄。</param>
        static void Close(NativeHandle handle) noexcept
        {
            if (IsValid(handle))
            {
                ::CloseHandle(reinterpret_cast<HANDLE>(handle));
            }
        }
    };

    /// <summary>文件查找句柄（<c>FindClose</c>）。</summary>
    struct FindHandleTraits
    {
        /// <summary>句柄是否有效。</summary>
        /// <param name="handle">句柄。</param>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] static bool IsValid(NativeHandle handle) noexcept
        {
            return handle != nullptr && handle != InvalidHandleValue();
        }

        /// <summary>关闭句柄。</summary>
        /// <param name="handle">句柄。</param>
        static void Close(NativeHandle handle) noexcept
        {
            if (IsValid(handle))
            {
                ::FindClose(reinterpret_cast<HANDLE>(handle));
            }
        }
    };

    /// <summary>动态库句柄（<c>FreeLibrary</c>）。</summary>
    struct LibraryTraits
    {
        /// <summary>句柄是否有效。</summary>
        /// <param name="handle">句柄。</param>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] static bool IsValid(NativeHandle handle) noexcept
        {
            return handle != nullptr;
        }

        /// <summary>卸载动态库。</summary>
        /// <param name="handle">模块句柄。</param>
        static void Close(NativeHandle handle) noexcept
        {
            if (handle != nullptr)
            {
                ::FreeLibrary(reinterpret_cast<HMODULE>(handle));
            }
        }
    };

    /// <summary>注册表键句柄（<c>RegCloseKey</c>）。</summary>
    struct RegistryKeyTraits
    {
        /// <summary>句柄是否有效。</summary>
        /// <param name="handle">句柄。</param>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] static bool IsValid(NativeHandle handle) noexcept
        {
            return handle != nullptr && handle != InvalidHandleValue();
        }

        /// <summary>关闭注册表键。</summary>
        /// <param name="handle">键句柄。</param>
        static void Close(NativeHandle handle) noexcept
        {
            if (IsValid(handle))
            {
                ::RegCloseKey(static_cast<HKEY>(handle));
            }
        }
    };

    // ========================================================================
    //  UniqueHandleT
    // ========================================================================

    /// <summary>
    /// 独占所有权的句柄封装，关闭方式由 <typeparamref name="Traits"/> 决定。
    /// </summary>
    /// <typeparam name="Traits">提供 <c>Close</c> / <c>IsValid</c> 的策略类型。</typeparam>
    template <typename Traits>
    class UniqueHandleT
    {
    public:
        /// <summary>构造空句柄。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UniqueHandleT() noexcept = default;

        /// <summary>接管一个已存在的句柄（不增加引用计数）。</summary>
        /// <param name="handle">句柄；<c>nullptr</c> 表示空。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UniqueHandleT(NativeHandle handle) noexcept
            : value(handle)
        {}

        /// <summary>构造 <c>UniqueHandleT</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const UniqueHandleT&amp;</c>。</param>
        UniqueHandleT(const UniqueHandleT&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        UniqueHandleT& operator=(const UniqueHandleT&) = delete;

        /// <summary>移动构造：源对象交出所有权。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UniqueHandleT(UniqueHandleT&& other) noexcept
            : value(other.Release())
        {}

        /// <summary>移动赋值：先释放自身，再接管源对象。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        UniqueHandleT& operator=(UniqueHandleT&& other) noexcept
        {
            if (this != &other)
            {
                Reset(other.Release());
            }
            return *this;
        }

        /// <summary>析构时按策略关闭句柄。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~UniqueHandleT()
        {
            Traits::Close(value);
        }

        /// <summary>取原始句柄（不转移所有权）。</summary>
        /// <returns>原始句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept
        {
            return value;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return Traits::IsValid(value);
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return IsValid();
        }

        /// <summary>交出所有权，自身变为空。</summary>
        /// <returns>原始句柄。</returns>
        [[nodiscard]] NativeHandle Release() noexcept
        {
            NativeHandle previous = value;
            value = nullptr;
            return previous;
        }

        /// <summary>关闭当前句柄并接管新句柄。</summary>
        /// <param name="handle">新句柄，默认 <c>nullptr</c>（只关闭）。</param>
        void Reset(NativeHandle handle = nullptr) noexcept
        {
            if (value != handle)
            {
                Traits::Close(value);
            }
            value = handle;
        }

        /// <summary>与另一个封装交换内容。</summary>
        /// <param name="other">另一个封装。</param>
        void Swap(UniqueHandleT& other) noexcept
        {
            NativeHandle temporary = value;
            value = other.value;
            other.value = temporary;
        }

    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        NativeHandle value = nullptr;
    };

    /// <summary>通用内核对象句柄（文件 / 进程 / 线程 / 事件 / 管道…）。</summary>
    using UniqueHandle = UniqueHandleT<HandleTraits>;

    /// <summary>文件查找句柄（<c>FindFirstFileW</c> 的返回值）。</summary>
    using UniqueFindHandle = UniqueHandleT<FindHandleTraits>;

    /// <summary>动态库句柄（<c>LoadLibraryW</c> 的返回值）。</summary>
    using UniqueLibrary = UniqueHandleT<LibraryTraits>;

    /// <summary>注册表键句柄。</summary>
    using UniqueRegistryKey = UniqueHandleT<RegistryKeyTraits>;

    /// <summary>交换两个同策略的句柄封装。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <typeparam name="Traits">关闭策略。</typeparam>
    template <typename Traits>
    void Swap(UniqueHandleT<Traits>& left, UniqueHandleT<Traits>& right) noexcept
    {
        left.Swap(right);
    }
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
