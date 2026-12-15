#pragma once

// ============================================================================
//  ASL/Diagnostics/StackTrace.h
//  调用栈捕获（对应 System.Diagnostics.StackTrace / StackFrame）
//
//  说明
//  --------------------------------------------------------------------------
//  * 这里只捕获"返回地址"，不做符号解析：把地址翻译成函数名需要读取 PDB /
//    DWARF，Windows 上是 DbgHelp（dbghelp.dll），Linux 上是 libbacktrace 或
//    -rdynamic + dladdr。为了不把链接依赖强加给使用者，默认只输出
//    "模块名 + 偏移"，需要符号时用 WithSymbols（POSIX 下用 dladdr 尽力解析）。
//  * 捕获深度上限固定（默认 64），避免在异常路径上分配内存。
//  * ToString 的输出与 .NET 的格式接近："   at module+0x1234"。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include <psapi.h>
#else
    #include <dlfcn.h>
    #include <execinfo.h>
#endif

namespace ASL::Diagnostics
{
    // ========================================================================
    //  StackFrame
    // ========================================================================
    /// <summary>类型 <c>StackFrame</c>：职责与用法见下列公开成员。</summary>
    class StackFrame
    {
    private:
        /// <summary>保存 <c>instructionAddress</c> 的状态；类型与取值范围见声明。</summary>
        void* instructionAddress;
        /// <summary>保存 <c>nativeOffset</c> 的状态；类型与取值范围见声明。</summary>
        Int32 nativeOffset;

    public:
        /// <summary>提供 <c>StackFrame</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StackFrame() noexcept
            : instructionAddress(nullptr)
            , nativeOffset(0)
        {}

        /// <summary>提供 <c>StackFrame</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StackFrame(void* address, Int32 offset = 0) noexcept
            : instructionAddress(address)
            , nativeOffset(offset)
        {}

        /// <summary>提供 <c>Address</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] void* Address() const noexcept
        {
            return instructionAddress;
        }

        /// <summary>相对所在模块基址的偏移（不可解析时为 0）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 GetNativeOffset() const noexcept
        {
            return nativeOffset;
        }

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return instructionAddress != nullptr;
        }

        /// <summary>所在模块的文件名（不含路径）；解析失败返回空串</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String GetModuleName() const
        {
#if defined(_WIN32)
            if (instructionAddress == nullptr)
            {
                return String();
            }
            HMODULE module = nullptr;
            if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                         GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                     static_cast<LPCSTR>(instructionAddress), &module) == 0 ||
                module == nullptr)
            {
                return String();
            }
            char path[MAX_PATH];
            DWORD length = ::GetModuleFileNameA(module, path, MAX_PATH);
            if (length == 0)
            {
                return String();
            }
            const char* name = path;
            for (DWORD i = 0; i < length; ++i)
            {
                if (path[i] == '\\' || path[i] == '/')
                {
                    name = path + i + 1;
                }
            }
            return String(name);
#else
            if (instructionAddress == nullptr)
            {
                return String();
            }
            Dl_info info{};
            if (::dladdr(instructionAddress, &info) == 0 || info.dli_fname == nullptr)
            {
                return String();
            }
            const char* name = info.dli_fname;
            for (const char* cursor = info.dli_fname; *cursor != '\0'; ++cursor)
            {
                if (*cursor == '/')
                {
                    name = cursor + 1;
                }
            }
            return String(name);
#endif
        }

        /// <summary>尽力解析的函数名（POSIX: dladdr；Windows 无符号表时返回空串）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String GetMethodName() const
        {
            if (instructionAddress == nullptr)
            {
                return String();
            }
#if defined(_WIN32)
            return String();
#else
            Dl_info info{};
            if (::dladdr(instructionAddress, &info) == 0 || info.dli_sname == nullptr)
            {
                return String();
            }
            return String(info.dli_sname);
#endif
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            char buffer[64];
            String module = GetModuleName();
            String method = GetMethodName();
            StringBuilder builder;
            builder.Append("   at ");
            if (!method.IsEmpty())
            {
                builder.Append(method.CStr(), method.Length());
                builder.Append(' ');
            }
            builder.Append(module.IsEmpty() ? "<unknown>" : module.CStr(),
                           module.IsEmpty() ? static_cast<SizeType>(9) : module.Length());
            std::snprintf(buffer, sizeof(buffer), "+0x%llx",
                          static_cast<unsigned long long>(nativeOffset));
            builder.Append(buffer);
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  StackTrace
    // ========================================================================
    /// <summary>类型 <c>StackTrace</c>：职责与用法见下列公开成员。</summary>
    class StackTrace
    {
    public:
        /// <summary>保存 <c>MaxFrames</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MaxFrames = 64;

    private:
        StackFrame frames[MaxFrames];
        /// <summary>保存 <c>frameCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType frameCount;

    public:
        /// <summary>skipFrames：跳过最近的若干帧（默认跳过 StackTrace 自身这一帧）</summary>
        /// <param name="skipFrames">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StackTrace(SizeType skipFrames = 1)
            : frameCount(0)
        {
            Capture(skipFrames + 1);
        }

        /// <summary>提供 <c>FrameCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType FrameCount() const noexcept
        {
            return frameCount;
        }

        /// <summary>获取 <c>GetFrame</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const StackFrame& GetFrame(SizeType index) const noexcept
        {
            static const StackFrame empty;
            return index < frameCount ? frames[index] : empty;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < frameCount; ++i)
            {
                builder.Append(frames[i].ToString());
                builder.Append('\n');
            }
            if (frameCount == 0)
            {
                builder.Append("<no frames>\n");
            }
            return builder.ToStringMove();
        }

    private:
        /// <summary>提供 <c>Capture</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="skip">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Capture(SizeType skip)
        {
#if defined(_WIN32)
            void* addresses[MaxFrames + 8];
            USHORT captured = ::RtlCaptureStackBackTrace(
                static_cast<DWORD>(skip), static_cast<DWORD>(MaxFrames + 8), addresses, nullptr);
            for (SizeType i = 0; i < captured && frameCount < MaxFrames; ++i)
            {
                frames[frameCount++] = StackFrame(addresses[i], OffsetOf(addresses[i]));
            }
#else
            void* addresses[MaxFrames + 8];
            int captured = ::backtrace(addresses, static_cast<int>(MaxFrames + 8));
            for (int i = static_cast<int>(skip); i < captured && frameCount < MaxFrames; ++i)
            {
                frames[frameCount++] = StackFrame(addresses[i], OffsetOf(addresses[i]));
            }
#endif
        }

        /// <summary>计算相对模块基址的偏移</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 OffsetOf(void* address) noexcept
        {
#if defined(_WIN32)
            HMODULE module = nullptr;
            if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                         GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                     static_cast<LPCSTR>(address), &module) == 0 ||
                module == nullptr)
            {
                return 0;
            }
            MODULEINFO info{};
            if (::GetModuleInformation(::GetCurrentProcess(), module, &info, sizeof(info)) == 0)
            {
                return 0;
            }
            return static_cast<Int32>(reinterpret_cast<Byte*>(address) -
                                      static_cast<Byte*>(info.lpBaseOfDll));
#else
            Dl_info info{};
            if (::dladdr(address, &info) == 0 || info.dli_fbase == nullptr)
            {
                return 0;
            }
            return static_cast<Int32>(reinterpret_cast<Byte*>(address) -
                                      static_cast<Byte*>(info.dli_fbase));
#endif
        }
    };
}  // namespace ASL::Diagnostics
