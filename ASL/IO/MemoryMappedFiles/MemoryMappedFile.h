#pragma once

// ============================================================================
//  ASL/IO/MemoryMappedFiles/MemoryMappedFile.h
//  内存映射文件（对应 System.IO.MemoryMappedFiles）
//
//  能力
//  --------------------------------------------------------------------------
//    MemoryMappedFile::CreateFromFile      —— 映射一个已存在的文件
//    MemoryMappedFile::CreateNew           —— 新建（或截断）并映射
//    MemoryMappedFile::CreateOrOpen        —— 打开已有或新建，并把长度调到 capacity
//    CreateViewAccessor                    —— 得到按偏移随机读写的视图
//    CreateViewStream                       —— 得到可以当 Stream 用的视图
//
//  平台实现
//  --------------------------------------------------------------------------
//  * Windows：CreateFileW + CreateFileMappingW + MapViewOfFile，
//    内存屏障与刷新用 FlushViewOfFile；
//  * POSIX：open + ftruncate + mmap，刷新用 msync。
//
//  所有权模型（无共享指针）
//  --------------------------------------------------------------------------
//  * MemoryMappedFile 唯一持有内核句柄，只可移动、不可复制；
//  * 视图（Accessor / Stream）也唯一持有自己那段映射，只可移动；
//    视图不依赖 MemoryMappedFile 的存活 —— 操作系统保证已建立的映射在
//    句柄关闭后依然有效，因此映射对象可以先析构，视图照常读写；
//  * 需要在多个线程间共享同一段内存时，应当共享"视图对象"本身
//    （或仅仅共享它的 Pointer()），而不是复制底层句柄。
//
//  注意
//  --------------------------------------------------------------------------
//  * 写回时机由操作系统决定，需要确定性落盘时调用 Flush()。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../IO/Path.h"
#include "../../IO/Stream.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

#include <cstring>
#include <type_traits>
#include <utility>

#if defined(_WIN32)
    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"
#else
    #include <fcntl.h>
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <unistd.h>
#endif

namespace ASL::IO::MemoryMappedFiles
{
    // ========================================================================
    //  访问模式
    // ========================================================================
    /// <summary>类型 <c>MemoryMappedFileAccess</c>：职责与用法见下列公开成员。</summary>
    enum class MemoryMappedFileAccess : UInt8
    {
        /// <summary>枚举值 <c>ReadOnly</c>。</summary>
        ReadOnly = 0,
        /// <summary>枚举值 <c>ReadWrite</c>。</summary>
        ReadWrite = 1,
        /// <summary>枚举值 <c>CopyOnWrite</c>。</summary>
        CopyOnWrite = 2
    };

    namespace Implementation
    {
        /// <summary>执行 <c>ToWindowsProtect</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="access">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline DWORD ToWindowsProtect(MemoryMappedFileAccess access) noexcept
        {
#if defined(_WIN32)
            switch (access)
            {
            case MemoryMappedFileAccess::ReadOnly: return PAGE_READONLY;
            case MemoryMappedFileAccess::CopyOnWrite: return PAGE_WRITECOPY;
            default: return PAGE_READWRITE;
            }
#else
            (void)access;
            return 0;
#endif
        }

        /// <summary>执行 <c>ToWindowsFileAccess</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="access">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline DWORD ToWindowsFileAccess(MemoryMappedFileAccess access) noexcept
        {
#if defined(_WIN32)
            switch (access)
            {
            case MemoryMappedFileAccess::ReadOnly: return GENERIC_READ;
            case MemoryMappedFileAccess::CopyOnWrite: return GENERIC_READ;
            default: return GENERIC_READ | GENERIC_WRITE;
            }
#else
            (void)access;
            return 0;
#endif
        }

        /// <summary>执行 <c>ToWindowsViewAccess</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="access">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline DWORD ToWindowsViewAccess(MemoryMappedFileAccess access) noexcept
        {
#if defined(_WIN32)
            switch (access)
            {
            case MemoryMappedFileAccess::ReadOnly: return FILE_MAP_READ;
            case MemoryMappedFileAccess::CopyOnWrite: return FILE_MAP_COPY;
            default: return FILE_MAP_READ | FILE_MAP_WRITE;
            }
#else
            (void)access;
            return 0;
#endif
        }

        /// <summary>执行 <c>FlushView</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void FlushView(void* address, SizeType length) noexcept
        {
            if (address == nullptr || length == 0)
            {
                return;
            }
#if defined(_WIN32)
            ::FlushViewOfFile(address, length);
#else
            ::msync(address, length, MS_SYNC);
#endif
        }

        /// <summary>执行 <c>UnmapView</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void UnmapView(void* address, SizeType length) noexcept
        {
            if (address == nullptr || length == 0)
            {
                return;
            }
#if defined(_WIN32)
            ::UnmapViewOfFile(address);
#else
            ::munmap(address, length);
#endif
        }
    }  // namespace Implementation

    class MemoryMappedFile;

    // ========================================================================
    //  MemoryMappedViewAccessor —— 随机读写视图（可移动，不可复制）
    // ========================================================================
    class MemoryMappedViewAccessor
    {
    private:
        /// <summary>保存 <c>address</c> 的状态；类型与取值范围见声明。</summary>
        void* address;
        /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
        SizeType length;
        /// <summary>保存 <c>accessMode</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedFileAccess accessMode;

        /// <summary>字段 <c>MemoryMappedFile</c>：保存所属类型的状态。</summary>
        friend class MemoryMappedFile;

        /// <summary>函数 <c>MemoryMappedViewAccessor</c>：按参数完成对应操作。</summary>
        /// <param name="viewAddress">输入参数 <c>viewAddress</c>。</param>
        /// <param name="viewLength">输入参数 <c>viewLength</c>。</param>
        /// <param name="viewAccess">输入参数 <c>viewAccess</c>。</param>
        /// <returns>操作结果。</returns>
        MemoryMappedViewAccessor(void* viewAddress, SizeType viewLength,
                                 MemoryMappedFileAccess viewAccess) noexcept
            : address(viewAddress)
            , length(viewLength)
            , accessMode(viewAccess)
        {}

    public:
        /// <summary>提供 <c>MemoryMappedViewAccessor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MemoryMappedViewAccessor() noexcept
            : address(nullptr)
            , length(0)
            , accessMode(MemoryMappedFileAccess::ReadOnly)
        {}

        /// <summary>提供 <c>~MemoryMappedViewAccessor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~MemoryMappedViewAccessor()
        {
            Implementation::UnmapView(address, length);
        }

        /// <summary>函数 <c>MemoryMappedViewAccessor</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const MemoryMappedViewAccessor&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        MemoryMappedViewAccessor(const MemoryMappedViewAccessor&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedViewAccessor& operator=(const MemoryMappedViewAccessor&) = delete;

        /// <summary>提供 <c>MemoryMappedViewAccessor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MemoryMappedViewAccessor(MemoryMappedViewAccessor&& other) noexcept
            : address(other.address)
            , length(other.length)
            , accessMode(other.accessMode)
        {
            other.address = nullptr;
            other.length = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        MemoryMappedViewAccessor& operator=(MemoryMappedViewAccessor&& other) noexcept
        {
            if (this != &other)
            {
                Implementation::UnmapView(address, length);
                address = other.address;
                length = other.length;
                accessMode = other.accessMode;
                other.address = nullptr;
                other.length = 0;
            }
            return *this;
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return length;
        }

        /// <summary>提供 <c>Access</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryMappedFileAccess Access() const noexcept
        {
            return accessMode;
        }

        /// <summary>视图首地址（可直接交给别的 API，例如压缩库）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] void* Pointer() const noexcept
        {
            return address;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept
        {
            return accessMode != MemoryMappedFileAccess::ReadOnly;
        }

        template <typename T>
        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Read(Int64 position) const
        {
            static_assert(std::is_trivially_copyable_v<T>, "Read requires a trivial type");
            if (position < 0 || static_cast<UInt64>(position) + sizeof(T) > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            T value{};
            std::memcpy(&value, static_cast<const Byte*>(address) + position, sizeof(T));
            return value;
        }

        template <typename T>
        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(Int64 position, const T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>, "Write requires a trivial type");
            if (!CanWrite())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("View is read-only");
            }
            if (position < 0 || static_cast<UInt64>(position) + sizeof(T) > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            std::memcpy(static_cast<Byte*>(address) + position, &value, sizeof(T));
        }

        /// <summary>执行 <c>ReadByte</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Byte ReadByte(Int64 position) const
        {
            return Read<Byte>(position);
        }

        /// <summary>执行 <c>WriteByte</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteByte(Int64 position, Byte value)
        {
            Write<Byte>(position, value);
        }

        /// <summary>批量读：返回实际读取的元素个数（越界时截断）</summary>
        template <typename T>
        SizeType ReadArray(Int64 position, Collections::List<T>& destination, SizeType offset,
                       SizeType count) const
        {
            static_assert(std::is_trivially_copyable_v<T>, "ReadArray requires a trivial type");
            if (position < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            SizeType available = static_cast<SizeType>(length - static_cast<SizeType>(position)) / sizeof(T);
            SizeType take = count < available ? count : available;
            if (destination.Count() < offset + take)
            {
                destination.Resize(offset + take);
            }
            if (take > 0)
            {
                std::memcpy(destination.Data() + offset,
                            static_cast<const Byte*>(address) + position, take * sizeof(T));
            }
            return take;
        }

        template <typename T>
        /// <summary>执行 <c>WriteArray</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType WriteArray(Int64 position, const Collections::List<T>& source, SizeType offset, SizeType count)
        {
            static_assert(std::is_trivially_copyable_v<T>, "WriteArray requires a trivial type");
            if (!CanWrite())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("View is read-only");
            }
            if (position < 0 || offset > source.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            SizeType available = static_cast<SizeType>(length - static_cast<SizeType>(position)) / sizeof(T);
            SizeType take = count < available ? count : available;
            if (take > source.Count() - offset)
            {
                take = source.Count() - offset;
            }
            if (take > 0)
            {
                std::memcpy(static_cast<Byte*>(address) + position, source.Data() + offset,
                            take * sizeof(T));
            }
            return take;
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush() noexcept
        {
            Implementation::FlushView(address, length);
        }
    };

    // ========================================================================
    //  MemoryMappedViewStream —— 把视图当作 Stream（可移动，不可复制）
    // ========================================================================
    /// <summary>类型 <c>MemoryMappedViewStream</c>：职责与用法见下列公开成员。</summary>
    class MemoryMappedViewStream final : public Stream
    {
    private:
        /// <summary>保存 <c>view</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedViewAccessor view;
        /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
        SizeType position;

    public:
        /// <summary>提供 <c>MemoryMappedViewStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MemoryMappedViewStream() noexcept
            : view()
            , position(0)
        {}

        /// <summary>提供 <c>MemoryMappedViewStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mappedView">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit MemoryMappedViewStream(MemoryMappedViewAccessor&& mappedView) noexcept
            : view(std::move(mappedView))
            , position(0)
        {}

        /// <summary>构造 <c>MemoryMappedViewStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const MemoryMappedViewStream&amp;</c>。</param>
        MemoryMappedViewStream(const MemoryMappedViewStream&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedViewStream& operator=(const MemoryMappedViewStream&) = delete;

        /// <summary>构造 <c>MemoryMappedViewStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>MemoryMappedViewStream&amp;&amp;</c>。</param>
        MemoryMappedViewStream(MemoryMappedViewStream&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedViewStream& operator=(MemoryMappedViewStream&&) noexcept = default;

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return true;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return view.CanWrite();
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return true;
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return static_cast<Int64>(position);
        }

        /// <summary>设置 <c>SetPosition</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="newPosition">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SetPosition(Int64 newPosition) override
        {
            if (newPosition < 0 || static_cast<UInt64>(newPosition) > view.Capacity())
            {
                return false;
            }
            position = static_cast<SizeType>(newPosition);
            return true;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return static_cast<Int64>(view.Capacity());
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* destination, SizeType capacity) override
        {
            SizeType viewLength = view.Capacity();
            if (position >= viewLength || capacity == 0)
            {
                return 0;
            }
            SizeType available = viewLength - position;
            SizeType take = capacity < available ? capacity : available;
            std::memcpy(destination, static_cast<const Byte*>(view.Pointer()) + position, take);
            position += take;
            return static_cast<Int64>(take);
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (!view.CanWrite())
            {
                return -1;
            }
            SizeType viewLength = view.Capacity();
            if (position >= viewLength || length == 0)
            {
                return 0;
            }
            SizeType available = viewLength - position;
            SizeType take = length < available ? length : available;
            std::memcpy(static_cast<Byte*>(view.Pointer()) + position, buffer, take);
            position += take;
            return static_cast<Int64>(take);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            view.Flush();
            return true;
        }

        /// <summary>提供 <c>Seek</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="origin">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Seek(Int64 offset, int origin) override
        {
            Int64 base = 0;
            if (origin == 1)
            {
                base = static_cast<Int64>(position);
            }
            else if (origin == 2)
            {
                base = static_cast<Int64>(view.Capacity());
            }
            Int64 target = base + offset;
            if (target < 0 || static_cast<UInt64>(target) > view.Capacity())
            {
                return -1;
            }
            position = static_cast<SizeType>(target);
            return target;
        }

        /// <summary>底层视图（读写字节流之外还要按偏移随机访问时使用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryMappedViewAccessor& View() noexcept
        {
            return view;
        }
    };

    // ========================================================================
    //  MemoryMappedFile —— 唯一持有内核句柄（可移动，不可复制）
    // ========================================================================
    /// <summary>类型 <c>MemoryMappedFile</c>：职责与用法见下列公开成员。</summary>
    class MemoryMappedFile
    {
    private:
        /// <summary>保存 <c>capacity</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 capacity;
        /// <summary>保存 <c>accessMode</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedFileAccess accessMode;
        /// <summary>保存 <c>filePath</c> 的状态；类型与取值范围见声明。</summary>
        String filePath;

#if defined(_WIN32)
        HANDLE file;
        /// <summary>保存 <c>mapping</c> 的状态；类型与取值范围见声明。</summary>
        HANDLE mapping;
#else
        int fileDescriptor;
#endif

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
#if defined(_WIN32)
            if (mapping != nullptr)
            {
                ::CloseHandle(mapping);
                mapping = nullptr;
            }
            if (file != INVALID_HANDLE_VALUE)
            {
                ::CloseHandle(file);
                file = INVALID_HANDLE_VALUE;
            }
#else
            if (fileDescriptor >= 0)
            {
                ::close(fileDescriptor);
                fileDescriptor = -1;
            }
#endif
            capacity = 0;
        }

        /// <summary>提供 <c>AdjustFileLength</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AdjustFileLength(UInt64 newLength)
        {
#if defined(_WIN32)
            LARGE_INTEGER size{};
            size.QuadPart = static_cast<LONGLONG>(newLength);
            if (!::SetFilePointerEx(file, size, nullptr, FILE_BEGIN))
            {
                Runtime::ThrowHelpers::ThrowIOException("SetFilePointerEx failed");
            }
            if (!::SetEndOfFile(file))
            {
                Runtime::ThrowHelpers::ThrowIOException("SetEndOfFile failed");
            }
#else
            if (::ftruncate(fileDescriptor, static_cast<off_t>(newLength)) != 0)
            {
                Runtime::ThrowHelpers::ThrowIOException("ftruncate failed");
            }
#endif
        }

        /// <summary>建立一段视图：返回地址，mappedLength 回填实际长度</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <param name="mappedLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] void* MapView(Int64 offset, Int64 size, SizeType& mappedLength) const
        {
            if (!IsOpen())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Memory mapped file is closed");
            }
            UInt64 viewOffset = static_cast<UInt64>(offset);
            UInt64 viewSize = size > 0 ? static_cast<UInt64>(size) : (capacity - viewOffset);
            if (viewOffset >= capacity || viewSize == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("offset");
            }
            if (viewOffset + viewSize > capacity)
            {
                viewSize = capacity - viewOffset;
            }

#if defined(_WIN32)
            DWORD high = static_cast<DWORD>(viewOffset >> 32);
            DWORD low = static_cast<DWORD>(viewOffset & 0xFFFFFFFFull);
            void* address = ::MapViewOfFile(mapping, Implementation::ToWindowsViewAccess(accessMode),
                                            high, low, static_cast<SIZE_T>(viewSize));
            if (address == nullptr)
            {
                Runtime::ThrowHelpers::ThrowIOException("MapViewOfFile failed");
            }
#else
            int prot = PROT_READ;
            if (accessMode == MemoryMappedFileAccess::ReadWrite)
            {
                prot |= PROT_WRITE;
            }
            void* address = ::mmap(nullptr, static_cast<size_t>(viewSize), prot, MAP_SHARED,
                                   fileDescriptor, static_cast<off_t>(viewOffset));
            if (address == MAP_FAILED)
            {
                Runtime::ThrowHelpers::ThrowIOException("mmap failed");
            }
#endif
            mappedLength = static_cast<SizeType>(viewSize);
            return address;
        }

        /// <summary>建立内核对象（调用前已打开文件并设好长度）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CreateMapping()
        {
#if defined(_WIN32)
            mapping = ::CreateFileMappingW(file, nullptr, Implementation::ToWindowsProtect(accessMode),
                                           static_cast<DWORD>(capacity >> 32),
                                           static_cast<DWORD>(capacity & 0xFFFFFFFFull), nullptr);
            if (mapping == nullptr)
            {
                Runtime::ThrowHelpers::ThrowIOException("CreateFileMapping failed");
            }
#endif
        }

    public:
        /// <summary>提供 <c>MemoryMappedFile</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MemoryMappedFile() noexcept
#if defined(_WIN32)
            : capacity(0)
            , accessMode(MemoryMappedFileAccess::ReadWrite)
            , file(INVALID_HANDLE_VALUE)
            , mapping(nullptr)
#else
            : capacity(0)
            , accessMode(MemoryMappedFileAccess::ReadWrite)
            , fileDescriptor(-1)
#endif
        {}

        /// <summary>提供 <c>~MemoryMappedFile</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~MemoryMappedFile()
        {
            Close();
        }

        /// <summary>构造 <c>MemoryMappedFile</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const MemoryMappedFile&amp;</c>。</param>
        MemoryMappedFile(const MemoryMappedFile&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        MemoryMappedFile& operator=(const MemoryMappedFile&) = delete;

        /// <summary>提供 <c>MemoryMappedFile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MemoryMappedFile(MemoryMappedFile&& other) noexcept
            : capacity(other.capacity)
            , accessMode(other.accessMode)
            , filePath(std::move(other.filePath))
#if defined(_WIN32)
            , file(other.file)
            , mapping(other.mapping)
#else
            , fileDescriptor(other.fileDescriptor)
#endif
        {
#if defined(_WIN32)
            other.file = INVALID_HANDLE_VALUE;
            other.mapping = nullptr;
#else
            other.fileDescriptor = -1;
#endif
            other.capacity = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        MemoryMappedFile& operator=(MemoryMappedFile&& other) noexcept
        {
            if (this != &other)
            {
                Close();
                capacity = other.capacity;
                accessMode = other.accessMode;
                filePath = std::move(other.filePath);
#if defined(_WIN32)
                file = other.file;
                mapping = other.mapping;
                other.file = INVALID_HANDLE_VALUE;
                other.mapping = nullptr;
#else
                fileDescriptor = other.fileDescriptor;
                other.fileDescriptor = -1;
#endif
                other.capacity = 0;
            }
            return *this;
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Capacity() const noexcept
        {
            return static_cast<Int64>(capacity);
        }

        /// <summary>提供 <c>Access</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryMappedFileAccess Access() const noexcept
        {
            return accessMode;
        }

        /// <summary>提供 <c>Path</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Path() const noexcept
        {
            return filePath;
        }

        /// <summary>判断 <c>IsOpen</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
#if defined(_WIN32)
            return mapping != nullptr;
#else
            return fileDescriptor >= 0;
#endif
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept
        {
            Close();
        }

        // --------------------------------------------------------------------
        // 创建
        // --------------------------------------------------------------------
        /// <summary>映射已存在的文件；capacity 取文件当前长度</summary>
        [[nodiscard]] static MemoryMappedFile CreateFromFile(
            const String& path, MemoryMappedFileAccess access = MemoryMappedFileAccess::ReadWrite)
        {
            MemoryMappedFile result;
            result.filePath = path;
            result.accessMode = access;

#if defined(_WIN32)
            std::wstring widePath = IO::Implementation::ToNativePath(path);
            result.file = ::CreateFileW(widePath.c_str(), Implementation::ToWindowsFileAccess(access),
                                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
            if (result.file == INVALID_HANDLE_VALUE)
            {
                Runtime::ThrowHelpers::ThrowFileNotFound(path);
            }
            LARGE_INTEGER size{};
            if (!::GetFileSizeEx(result.file, &size) || size.QuadPart <= 0)
            {
                Runtime::ThrowHelpers::ThrowIOException("Cannot map an empty file");
            }
            result.capacity = static_cast<UInt64>(size.QuadPart);
#else
            int flags = access == MemoryMappedFileAccess::ReadOnly ? O_RDONLY : O_RDWR;
            result.fileDescriptor = ::open(path.CStr(), flags);
            if (result.fileDescriptor < 0)
            {
                Runtime::ThrowHelpers::ThrowFileNotFound(path);
            }
            struct stat info{};
            if (::fstat(result.fileDescriptor, &info) != 0 || info.st_size <= 0)
            {
                Runtime::ThrowHelpers::ThrowIOException("Cannot map an empty file");
            }
            result.capacity = static_cast<UInt64>(info.st_size);
#endif
            result.CreateMapping();
            return result;
        }

        /// <summary>新建（已存在则截断）并设置长度</summary>
        [[nodiscard]] static MemoryMappedFile CreateNew(
            const String& path, Int64 capacity,
            MemoryMappedFileAccess access = MemoryMappedFileAccess::ReadWrite)
        {
            if (capacity <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
            MemoryMappedFile result;
            result.filePath = path;
            result.accessMode = access;
            result.capacity = static_cast<UInt64>(capacity);

#if defined(_WIN32)
            std::wstring widePath = IO::Implementation::ToNativePath(path);
            result.file = ::CreateFileW(widePath.c_str(), Implementation::ToWindowsFileAccess(access),
                                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, CREATE_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
            if (result.file == INVALID_HANDLE_VALUE)
            {
                Runtime::ThrowHelpers::ThrowIOException("CreateFileW failed");
            }
            result.AdjustFileLength(result.capacity);
#else
            result.fileDescriptor = ::open(path.CStr(), O_RDWR | O_CREAT | O_TRUNC, 0644);
            if (result.fileDescriptor < 0)
            {
                Runtime::ThrowHelpers::ThrowIOException("open failed");
            }
            result.AdjustFileLength(result.capacity);
#endif
            result.CreateMapping();
            return result;
        }

        /// <summary>打开已有文件或新建；长度不足时扩展到 capacity</summary>
        [[nodiscard]] static MemoryMappedFile CreateOrOpen(
            const String& path, Int64 capacity,
            MemoryMappedFileAccess access = MemoryMappedFileAccess::ReadWrite)
        {
            if (capacity <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
            MemoryMappedFile result;
            result.filePath = path;
            result.accessMode = access;
            result.capacity = static_cast<UInt64>(capacity);

#if defined(_WIN32)
            std::wstring widePath = IO::Implementation::ToNativePath(path);
            result.file = ::CreateFileW(widePath.c_str(), Implementation::ToWindowsFileAccess(access),
                                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
            if (result.file == INVALID_HANDLE_VALUE)
            {
                Runtime::ThrowHelpers::ThrowIOException("CreateFileW failed");
            }
            LARGE_INTEGER size{};
            if (::GetFileSizeEx(result.file, &size) && size.QuadPart < capacity)
            {
                result.AdjustFileLength(result.capacity);
            }
            else if (size.QuadPart > 0)
            {
                result.capacity = static_cast<UInt64>(size.QuadPart);
            }
#else
            result.fileDescriptor = ::open(path.CStr(), O_RDWR | O_CREAT, 0644);
            if (result.fileDescriptor < 0)
            {
                Runtime::ThrowHelpers::ThrowIOException("open failed");
            }
            struct stat info{};
            if (::fstat(result.fileDescriptor, &info) == 0 &&
                static_cast<Int64>(info.st_size) < capacity)
            {
                result.AdjustFileLength(result.capacity);
            }
            else if (info.st_size > 0)
            {
                result.capacity = static_cast<UInt64>(info.st_size);
            }
#endif
            result.CreateMapping();
            return result;
        }

        // --------------------------------------------------------------------
        // 视图
        // --------------------------------------------------------------------
        /// <summary>构造并返回 <c>CreateViewAccessor</c> 描述的新实例或结果。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryMappedViewAccessor CreateViewAccessor(Int64 offset = 0, Int64 size = 0)
        {
            SizeType mappedLength = 0;
            void* address = MapView(offset, size, mappedLength);
            return MemoryMappedViewAccessor(address, mappedLength, accessMode);
        }

        /// <summary>构造并返回 <c>CreateViewStream</c> 描述的新实例或结果。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryMappedViewStream CreateViewStream(Int64 offset = 0, Int64 size = 0)
        {
            SizeType mappedLength = 0;
            void* address = MapView(offset, size, mappedLength);
            return MemoryMappedViewStream(MemoryMappedViewAccessor(address, mappedLength, accessMode));
        }
    };
}  // namespace ASL::IO::MemoryMappedFiles
