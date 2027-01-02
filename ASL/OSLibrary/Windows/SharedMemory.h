#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/OSLibrary/Windows/SharedMemory.h
//  命名 / 匿名共享内存（FileMapping + MapViewOfFile）薄封装
//
//  * Create / TryCreate：创建（或按名字复用）可读写映射并映射视图；
//  * Open：打开已存在的命名映射，可只读；
//  * Data / Size：视图指针与字节数；
//  * 析构自动 UnmapViewOfFile + CloseHandle，移动后源对象失效。
//  名字遵循 Win32 命名空间（"Local\\..." / "Global\\..."），UTF-8 入参。
// ============================================================================

#include "Internal/Api.h"
#include "Error.h"
#include "Handles.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <string>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>命名共享内存：创建/打开 + 映射视图。</summary>
    class SharedMemory final
    {
    private:
        UniqueHandle mapping;
        void* view = nullptr;
        SizeType size = 0;
        bool writable = true;

        explicit SharedMemory(UniqueHandle handle, void* mapped, SizeType bytes,
                              bool canWrite) noexcept
            : mapping(std::move(handle)), view(mapped), size(bytes), writable(canWrite)
        {}

        /// <summary>用 VirtualQuery 取视图的实际映射字节数（页对齐）。</summary>
        [[nodiscard]] static SizeType MappedSize(const void* mapped) noexcept
        {
            MEMORY_BASIC_INFORMATION info = {};
            if (::VirtualQuery(mapped, &info, sizeof(info)) == 0) { return 0; }
            return static_cast<SizeType>(info.RegionSize);
        }

    public:
        /// <summary>构造空对象。</summary>
        SharedMemory() noexcept = default;
        /// <summary>构造 <c>SharedMemory</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SharedMemory&amp;</c>。</param>
        SharedMemory(const SharedMemory&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SharedMemory&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SharedMemory& operator=(const SharedMemory&) = delete;

        /// <summary>移动构造：接管句柄与视图。</summary>
        /// <param name="other">源对象。</param>
        SharedMemory(SharedMemory&& other) noexcept
            : mapping(std::move(other.mapping)), view(other.view), size(other.size),
              writable(other.writable)
        {
            other.view = nullptr;
            other.size = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身。</returns>
        SharedMemory& operator=(SharedMemory&& other) noexcept
        {
            if (this != &other)
            {
                Unmap();
                mapping = std::move(other.mapping);
                view = other.view;
                size = other.size;
                writable = other.writable;
                other.view = nullptr;
                other.size = 0;
            }
            return *this;
        }

        /// <summary>析构：解除映射并关闭句柄。</summary>
        ~SharedMemory() { Unmap(); }

        /// <summary>解除视图映射（句柄保留）。</summary>
        void Unmap() noexcept
        {
            if (view != nullptr)
            {
                ::UnmapViewOfFile(view);
                view = nullptr;
            }
            size = 0;
        }

        /// <summary>是否持有有效映射。</summary>
        /// <returns>视图非空时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return view != nullptr; }
        /// <summary>是否持有有效映射。</summary>
        explicit operator bool() const noexcept { return IsValid(); }

        /// <summary>视图起始地址。</summary>
        /// <returns>可写字节指针；无效时 nullptr。</returns>
        [[nodiscard]] UInt8* Data() noexcept { return static_cast<UInt8*>(view); }
        /// <summary>视图起始地址（只读）。</summary>
        /// <returns>字节指针；无效时 nullptr。</returns>
        [[nodiscard]] const UInt8* Data() const noexcept
        {
            return static_cast<const UInt8*>(view);
        }

        /// <summary>视图字节数（创建时为请求值，打开时按页对齐）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size; }
        /// <summary>映射是否可写。</summary>
        /// <returns>可写返回 true。</returns>
        [[nodiscard]] bool IsWritable() const noexcept { return writable; }

        /// <summary>创建命名共享内存；失败抛 Win32Exception。</summary>
        /// <param name="name">名字（空串表示匿名映射）。</param>
        /// <param name="bytes">字节数，必须大于 0。</param>
        /// <returns>已映射的共享内存。</returns>
        [[nodiscard]] static SharedMemory Create(const String& name, SizeType bytes)
        {
            SharedMemory result = TryCreate(name, bytes);
            if (!result.IsValid())
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("CreateFileMapping", static_cast<UInt32>(::GetLastError()));
            }
            return result;
        }

        /// <summary>尝试创建命名共享内存；失败返回空对象。</summary>
        /// <param name="name">名字（空串表示匿名映射）。</param>
        /// <param name="bytes">字节数，必须大于 0。</param>
        /// <returns>已映射的共享内存；失败为空。</returns>
        [[nodiscard]] static SharedMemory TryCreate(const String& name, SizeType bytes) noexcept
        {
            if (bytes == 0) { return SharedMemory(); }
            const std::wstring wide = Internal::Widen(name);
            const HANDLE handle = ::CreateFileMappingW(
                INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                static_cast<DWORD>(static_cast<UInt64>(bytes) >> 32),
                static_cast<DWORD>(bytes & 0xFFFFFFFFu),
                wide.empty() ? nullptr : wide.c_str());
            if (handle == nullptr) { return SharedMemory(); }
            void* mapped = ::MapViewOfFile(handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
            if (mapped == nullptr)
            {
                ::CloseHandle(handle);
                return SharedMemory();
            }
            return SharedMemory(UniqueHandle(handle), mapped, bytes, true);
        }

        /// <summary>打开已存在的命名共享内存；失败返回空对象。</summary>
        /// <param name="name">名字。</param>
        /// <param name="bytes">期望字节数；0 表示按实际映射大小。</param>
        /// <param name="canWrite">是否请求写权限。</param>
        /// <returns>已映射的共享内存；失败为空。</returns>
        [[nodiscard]] static SharedMemory TryOpen(const String& name, SizeType bytes = 0,
                                                 bool canWrite = true) noexcept
        {
            if (name.IsEmpty()) { return SharedMemory(); }
            const std::wstring wide = Internal::Widen(name);
            const HANDLE handle = ::OpenFileMappingW(
                canWrite ? FILE_MAP_ALL_ACCESS : FILE_MAP_READ, 0, wide.c_str());
            if (handle == nullptr) { return SharedMemory(); }
            void* mapped = ::MapViewOfFile(handle, canWrite ? FILE_MAP_ALL_ACCESS : FILE_MAP_READ,
                                           0, 0, 0);
            if (mapped == nullptr)
            {
                ::CloseHandle(handle);
                return SharedMemory();
            }
            const SizeType actual = bytes != 0 ? bytes : MappedSize(mapped);
            return SharedMemory(UniqueHandle(handle), mapped, actual, canWrite);
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
