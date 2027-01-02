#pragma once

// ============================================================================
//  ASL/Runtime/InteropServices.h
//  与本机内存 / 非托管代码互操作（对应 System.Runtime.InteropServices）
//
//  提供
//  --------------------------------------------------------------------------
//    NativeMemory     —— 分配 / 释放 / 清零 / 拷贝 / 重分配（带对齐版本）
//    MemoryMarshal    —— Span 与字节视图互转、按 T 读写、引用提取
//    Marshal          —— HGlobal 分配、字符串封送、按偏移读写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  * 处理二进制协议时，"把结构体当成一段字节"是最自然的做法，但直接
//    `reinterpret_cast` 会踩对齐与严格别名；MemoryMarshal 用 memcpy 实现，
//    在 -O2 下同样会被优化成单条指令；
//  * 分配大块临时缓冲（例如图像解码）时，走 malloc 比 new[] 更贴近系统
//    分配器，也便于按页对齐；
//  * P/Invoke 风格的字符串封送在 Windows 上尤其常见。
//
//  Windows 上使用 _aligned_malloc / _aligned_free —— 注意这两者必须配对，
//  不能用 free() 释放对齐分配的内存。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "Exceptions.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Text/Encoding.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <new>
#include <type_traits>

#if defined(_WIN32)
    #include <malloc.h>
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#endif

namespace ASL::Runtime::InteropServices
{
    // ========================================================================
    //  NativeMemory
    // ========================================================================
    /// <summary>类型 <c>NativeMemory</c>：职责与用法见下列公开成员。</summary>
    class NativeMemory final
    {
    private:
        /// <summary>提供 <c>AllocateAligned</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <param name="alignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void* AllocateAligned(SizeType byteCount, SizeType alignment)
        {
#if defined(_WIN32)
            return _aligned_malloc(byteCount == 0 ? 1 : byteCount, alignment);
#else
            void* pointer = nullptr;
            if (posix_memalign(&pointer, alignment, byteCount == 0 ? 1 : byteCount) != 0)
            {
                return nullptr;
            }
            return pointer;
#endif
        }

        /// <summary>提供 <c>FreeAligned</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void FreeAligned(void* pointer) noexcept
        {
#if defined(_WIN32)
            _aligned_free(pointer);
#else
            std::free(pointer);
#endif
        }

    public:
        /// <summary>分配（未初始化）；失败返回 nullptr</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* Alloc(SizeType byteCount) noexcept
        {
            return std::malloc(byteCount == 0 ? 1 : byteCount);
        }

        /// <summary>分配并清零</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* AllocZeroed(SizeType byteCount) noexcept
        {
            return std::calloc(1, byteCount == 0 ? 1 : byteCount);
        }

        /// <summary>按 alignment 对齐分配（alignment 必须是 2 的幂）</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <param name="alignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* AlignedAlloc(SizeType byteCount, SizeType alignment) noexcept
        {
            if (alignment == 0 || (alignment & (alignment - 1)) != 0)
            {
                return nullptr;
            }
            return AllocateAligned(byteCount, alignment);
        }

        /// <summary>提供 <c>AlignedAllocZeroed</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <param name="alignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* AlignedAllocZeroed(SizeType byteCount, SizeType alignment) noexcept
        {
            void* pointer = AlignedAlloc(byteCount, alignment);
            if (pointer != nullptr)
            {
                std::memset(pointer, 0, byteCount);
            }
            return pointer;
        }

        /// <summary>提供 <c>Free</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Free(void* pointer) noexcept
        {
            std::free(pointer);
        }

        /// <summary>提供 <c>AlignedFree</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AlignedFree(void* pointer) noexcept
        {
            FreeAligned(pointer);
        }

        /// <summary>重分配；失败时原指针仍然有效（与 realloc 语义一致）</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* Realloc(void* pointer, SizeType byteCount) noexcept
        {
            return std::realloc(pointer, byteCount == 0 ? 1 : byteCount);
        }

        /// <summary>清零（不会被编译器优化掉）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Clear(void* destination, SizeType byteCount) noexcept
        {
            if (destination == nullptr)
            {
                return;
            }
#if defined(_WIN32)
            SecureZeroMemory(destination, byteCount);
#else
            volatile Byte* cursor = static_cast<volatile Byte*>(destination);
            for (SizeType i = 0; i < byteCount; ++i)
            {
                cursor[i] = 0;
            }
#endif
        }

        /// <summary>填充（按字节）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Fill(void* destination, SizeType byteCount, Byte value) noexcept
        {
            if (destination == nullptr)
            {
                return;
            }
            std::memset(destination, value, byteCount);
        }

        /// <summary>提供 <c>Copy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Copy(void* destination, const void* source, SizeType byteCount) noexcept
        {
            if (destination == nullptr || source == nullptr || byteCount == 0)
            {
                return;
            }
            std::memmove(destination, source, byteCount);
        }
    };

    // ========================================================================
    //  MemoryMarshal
    // ========================================================================
    /// <summary>类型 <c>MemoryMarshal</c>：职责与用法见下列公开成员。</summary>
    class MemoryMarshal final
    {
    public:
        template <typename T>
            /// <summary>函数 <c>requires</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>!std::is_const_v&lt;T&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            requires(!std::is_const_v<T>)
        /// <summary>Span&lt;T&gt; → 只读字节视图（不复制，长度是元素数 × sizeof(T)）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<const Byte> AsBytes(Collections::Span<T> source) noexcept
        {
            return Collections::Span<const Byte>(reinterpret_cast<const Byte*>(source.Data()),
                                                 source.Count() * sizeof(T));
        }

        template <typename T>
        /// <summary>函数 <c>AsBytes</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::Span<const Byte> AsBytes(
            const Collections::List<T>& source) noexcept
        {
            return Collections::Span<const Byte>(reinterpret_cast<const Byte*>(source.Data()),
                                                 source.Count() * sizeof(T));
        }

        template <typename T>
        /// <summary>可写字节视图</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<Byte> AsWritableBytes(Collections::Span<T> source) noexcept
        {
            return Collections::Span<Byte>(reinterpret_cast<Byte*>(source.Data()),
                                           source.Count() * sizeof(T));
        }

        template <typename TFrom, typename TTo>
        /// <summary>重新解释为另一种元素类型（要求字节数能被整除）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<TTo> Cast(Collections::Span<TFrom> source) noexcept
        {
            static_assert(std::is_trivially_copyable_v<TFrom> && std::is_trivially_copyable_v<TTo>,
                          "MemoryMarshal::Cast requires trivially copyable types");
            if (source.Count() * sizeof(TFrom) < sizeof(TTo))
            {
                return Collections::Span<TTo>();
            }
            SizeType count = source.Count() * sizeof(TFrom) / sizeof(TTo);
            return Collections::Span<TTo>(reinterpret_cast<TTo*>(source.Data()), count);
        }

        template <typename T>
        /// <summary>从字节视图读出一个 T（按值返回，避免对齐问题）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T Read(Collections::Span<const Byte> source) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "MemoryMarshal::Read requires a trivial type");
            T value{};
            std::memcpy(&value, source.Data(), sizeof(T));
            return value;
        }

        template <typename T>
        /// <summary>尝试完成 <c>TryRead</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryRead(Collections::Span<const Byte> source, T& value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "MemoryMarshal::TryRead requires a trivial type");
            if (source.Count() < sizeof(T) || source.Data() == nullptr)
            {
                return false;
            }
            std::memcpy(&value, source.Data(), sizeof(T));
            return true;
        }

        template <typename T>
        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Write(Collections::Span<Byte> destination, const T& value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "MemoryMarshal::Write requires a trivial type");
            if (destination.Count() < sizeof(T) || destination.Data() == nullptr)
            {
                return false;
            }
            std::memcpy(destination.Data(), &value, sizeof(T));
            return true;
        }

        template <typename T>
        /// <summary>取第一个元素的引用（.NET 里这是创建托管引用的唯一途径）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T& GetReference(Collections::Span<T> source) noexcept
        {
            return source[0];
        }

        template <typename T>
        /// <summary>获取 <c>GetReference</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static const T& GetReference(Collections::Span<const T> source) noexcept
        {
            return source[0];
        }

        template <typename T>
        /// <summary>取只读引用</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static const T& GetReference(const Collections::List<T>& source) noexcept
        {
            return source[0];
        }

        template <typename T>
        /// <summary>是否为"只含引用"的类型（用于判断能否直接按字节拷贝）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static constexpr bool IsReferenceOrContainsReferences() noexcept
        {
            return !std::is_trivially_copyable_v<T>;
        }
    };

    // ========================================================================
    //  Marshal
    // ========================================================================
    /// <summary>类型 <c>Marshal</c>：职责与用法见下列公开成员。</summary>
    class Marshal final
    {
    public:
        template <typename T>
        /// <summary>返回 <c>SizeOf</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static Int32 SizeOf() noexcept
        {
            return static_cast<Int32>(sizeof(T));
        }

        /// <summary>函数 <c>SizeOf</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const void*  structure</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Int32 SizeOf(const void* /*structure*/) noexcept
        {
            return 0;   // 无法在运行期推断结构体大小（C++ 没有类型元数据）
        }

        /// <summary>分配非托管内存（失败抛 OutOfMemory）</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static void* AllocHGlobal(SizeType byteCount)
        {
            void* pointer = NativeMemory::Alloc(byteCount);
            if (pointer == nullptr)
            {
                ThrowHelpers::ThrowOutOfMemory();
            }
            return pointer;
        }

        /// <summary>提供 <c>FreeHGlobal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void FreeHGlobal(void* pointer) noexcept
        {
            NativeMemory::Free(pointer);
        }

        /// <summary>提供 <c>Copy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Copy(const void* source, Int64 destination, Int64 length) noexcept
        {
            if (length <= 0)
            {
                return;
            }
            // IntPtr 现为 void*，不能由整数 static_cast 得到；先转地址宽度整数，再 reinterpret_cast 成指针。
            std::memcpy(reinterpret_cast<IntPtr>(static_cast<NativeInteger>(destination)), source,
                        static_cast<SizeType>(length));
        }

        // --------------------------------------------------------------------
        // 字符串封送
        // --------------------------------------------------------------------
        /// <summary>ANSI（本库统一按 UTF-8 处理，Windows 上不额外转码）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String PtrToStringAnsi(const char* source)
        {
            if (source == nullptr)
            {
                return String();
            }
            return String(source);
        }

        /// <summary>提供 <c>PtrToStringUTF8</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String PtrToStringUTF8(const char* source)
        {
            return PtrToStringAnsi(source);
        }

        /// <summary>从 UTF-16（宽字符）指针生成 String</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String PtrToStringUni(const char16_t* source, Int32 length = -1)
        {
            if (source == nullptr)
            {
                return String();
            }
            Collections::List<char16_t> units;
            for (Int32 i = 0; length < 0 ? source[i] != u'\0' : i < length; ++i)
            {
                units.PushBack(source[i]);
            }
            Collections::List<char> utf8;
            if (::ASL::Text::Utf8Codec::ConvertUtf16ToUtf8(
                    Collections::Span<const char16_t>(units.Data(), units.Count()), utf8) ==
                ::ASL::Text::ConversionResult::InvalidSequence)
            {
                return String();
            }
            return String(utf8.Data(), utf8.Count());
        }

        /// <summary>分配一块非托管内存并写入 UTF-8 字节（含结尾 NUL）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* StringToHGlobalAnsi(const String& value)
        {
            void* pointer = AllocHGlobal(value.Length() + 1);
            if (value.Length() > 0)
            {
                std::memcpy(pointer, value.Data(), value.Length());
            }
            static_cast<char*>(pointer)[value.Length()] = '\0';
            return pointer;
        }

        /// <summary>提供 <c>StringToHGlobalUTF8</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* StringToHGlobalUTF8(const String& value)
        {
            return StringToHGlobalAnsi(value);
        }

        // --------------------------------------------------------------------
        // 按偏移读写（等价于 Marshal.ReadInt32(IntPtr, int) 系列）
        // --------------------------------------------------------------------
        /// <summary>执行 <c>ReadByte</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Byte ReadByte(IntPtr address, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针解引用。
            auto base = reinterpret_cast<NativeInteger>(address);
            return *reinterpret_cast<const Byte*>(base + offset);
        }

        /// <summary>执行 <c>WriteByte</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteByte(IntPtr address, Byte value, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针解引用。
            auto base = reinterpret_cast<NativeInteger>(address);
            *reinterpret_cast<Byte*>(base + offset) = value;
        }

        /// <summary>执行 <c>ReadInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int16 ReadInt16(IntPtr address, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针读取。
            auto base = reinterpret_cast<NativeInteger>(address);
            Int16 value = 0;
            std::memcpy(&value, reinterpret_cast<const void*>(base + offset), sizeof(value));
            return value;
        }

        /// <summary>执行 <c>WriteInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt16(IntPtr address, Int16 value, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针写入。
            auto base = reinterpret_cast<NativeInteger>(address);
            std::memcpy(reinterpret_cast<void*>(base + offset), &value, sizeof(value));
        }

        /// <summary>执行 <c>ReadInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 ReadInt32(IntPtr address, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针读取。
            auto base = reinterpret_cast<NativeInteger>(address);
            Int32 value = 0;
            std::memcpy(&value, reinterpret_cast<const void*>(base + offset), sizeof(value));
            return value;
        }

        /// <summary>执行 <c>WriteInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt32(IntPtr address, Int32 value, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针写入。
            auto base = reinterpret_cast<NativeInteger>(address);
            std::memcpy(reinterpret_cast<void*>(base + offset), &value, sizeof(value));
        }

        /// <summary>执行 <c>ReadInt64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 ReadInt64(IntPtr address, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针读取。
            auto base = reinterpret_cast<NativeInteger>(address);
            Int64 value = 0;
            std::memcpy(&value, reinterpret_cast<const void*>(base + offset), sizeof(value));
            return value;
        }

        /// <summary>执行 <c>WriteInt64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt64(IntPtr address, Int64 value, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针写入。
            auto base = reinterpret_cast<NativeInteger>(address);
            std::memcpy(reinterpret_cast<void*>(base + offset), &value, sizeof(value));
        }

        /// <summary>执行 <c>ReadIntPtr</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IntPtr ReadIntPtr(IntPtr address, Int32 offset = 0) noexcept
        {
            // void* 不能做算术：先转整数地址，加偏移后再转回指针读取。
            auto base = reinterpret_cast<NativeInteger>(address);
            IntPtr value = 0;
            std::memcpy(&value, reinterpret_cast<const void*>(base + offset), sizeof(value));
            return value;
        }

        // --------------------------------------------------------------------
        // 最后一次原生错误码
        // --------------------------------------------------------------------
        /// <summary>获取 <c>GetLastSystemError</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Int32 GetLastSystemError() noexcept
        {
#if defined(_WIN32)
            return static_cast<Int32>(::GetLastError());
#else
            return errno;
#endif
        }

        /// <summary>设置 <c>SetLastSystemError</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetLastSystemError(Int32 error) noexcept
        {
#if defined(_WIN32)
            ::SetLastError(static_cast<DWORD>(error));
#else
            errno = error;
#endif
        }
    };
}  // namespace ASL::Runtime::InteropServices
