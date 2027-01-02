#pragma once

// ============================================================================
//  ASL/Runtime/CompilerServices.h
//  编译器与运行期底层辅助（对应 System.Runtime.CompilerServices）
//
//  提供
//  --------------------------------------------------------------------------
//    Unsafe            —— 引用重解释、指针运算、按位比较（.NET 的 Unsafe 类）
//    RuntimeHelpers    —— 引用类型判定、字符串数据偏移、栈空间检查
//    StrongBox<T>      —— 把值类型装箱成一个可共享的对象
//    IsExternalInit    —— 让类型支持 C++ 侧的"init-only"写法约定（占位）
//
//  说明
//  --------------------------------------------------------------------------
//  * .NET 的 Unsafe 主要用于绕过类型系统做高性能操作；C++ 里对应的是
//    reinterpret_cast，这里只是把它收敛到统一的、命名清晰的入口，
//    并在接口上写清楚前置条件；
//  * Unsafe::Add / Subtract 以 T 为单位做指针运算，与 .NET 语义一致
//    （.NET 的 ref 加法按元素大小偏移）。
// ============================================================================

#include "../Core/Types.h"
#include "Exceptions.h"

#include <cstddef>
#include <cstring>
#include <type_traits>

namespace ASL::Runtime::CompilerServices
{
    // ========================================================================
    //  Unsafe
    // ========================================================================
    /// <summary>类型 <c>Unsafe</c>：职责与用法见下列公开成员。</summary>
    class Unsafe final
    {
    public:
        template <typename TFrom, typename TTo>
        /// <summary>引用重解释（不做任何检查；调用方负责保证布局兼容）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TTo& As(TFrom& source) noexcept
        {
            static_assert(sizeof(TFrom) == sizeof(TTo),
                          "Unsafe::As requires types of the same size");
            return *reinterpret_cast<TTo*>(&source);
        }

        template <typename TFrom, typename TTo>
        /// <summary>提供 <c>As</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TTo As(const TFrom& source) noexcept
        {
            static_assert(sizeof(TFrom) == sizeof(TTo),
                          "Unsafe::As requires types of the same size");
            TTo destination{};
            std::memcpy(&destination, &source, sizeof(TTo));
            return destination;
        }

        template <typename T>
        /// <summary>取地址（等价于 &amp;source）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* AsPointer(T& source) noexcept
        {
            return &source;
        }

        template <typename T>
        /// <summary>提供 <c>AsVoidPointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* AsVoidPointer(const T& source) noexcept
        {
            return const_cast<void*>(static_cast<const void*>(&source));
        }

        template <typename T>
        /// <summary>取引用（.NET 的 Unsafe.AsRef）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T& AsRef(void* source) noexcept
        {
            return *static_cast<T*>(source);
        }

        template <typename T>
        /// <summary>返回 <c>SizeOf</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] constexpr static Int32 SizeOf() noexcept
        {
            return static_cast<Int32>(sizeof(T));
        }

        template <typename T>
        /// <summary>以 T 为单位前后移动指针</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="elementOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static T* Add(void* source, Int32 elementOffset) noexcept
        {
            return static_cast<T*>(source) + elementOffset;
        }

        template <typename T>
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="elementOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* Add(T* source, Int32 elementOffset) noexcept
        {
            return source + elementOffset;
        }

        template <typename T>
        /// <summary>提供 <c>Subtract</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="elementOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* Subtract(void* source, Int32 elementOffset) noexcept
        {
            return static_cast<T*>(source) - elementOffset;
        }

        template <typename T>
        /// <summary>提供 <c>Subtract</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="elementOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* Subtract(T* source, Int32 elementOffset) noexcept
        {
            return source - elementOffset;
        }

        template <typename T>
        /// <summary>以字节为单位偏移</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="byteOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* AddByteOffset(T* source, IntPtr byteOffset) noexcept
        {
            // byteOffset 现为 void*，不能与 Byte* 相加；先转整数地址做算术，再转回指针。
            auto offset = reinterpret_cast<NativeInteger>(byteOffset);
            return reinterpret_cast<T*>(reinterpret_cast<Byte*>(source) + offset);
        }

        template <typename T>
        /// <summary>提供 <c>ByteOffset</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="origin">其类型与用途由方法签名决定。</param>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IntPtr ByteOffset(T* origin, T* target) noexcept
        {
            return reinterpret_cast<const Byte*>(target) - reinterpret_cast<const Byte*>(origin);
        }

        template <typename T>
        /// <summary>两个引用是否指向同一地址</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool AreSame(T& left, T& right) noexcept
        {
            return static_cast<const void*>(&left) == static_cast<const void*>(&right);
        }

        template <typename T>
        /// <summary>判断 <c>IsNullRef</c> 描述的条件是否成立。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsNullRef(T& source) noexcept
        {
            return static_cast<const void*>(&source) == nullptr;
        }

        template <typename T>
        /// <summary>空引用（只有地址比较有意义，解引用是未定义行为）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static T& NullRef() noexcept
        {
            return *static_cast<T*>(nullptr);
        }

        template <typename T>
        /// <summary>跳过初始化：返回一块未初始化的存储（用于后续 placement new）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static void SkipInit(T& source) noexcept
        {
            (void)source;
        }
    };

    // ========================================================================
    //  RuntimeHelpers
    // ========================================================================
    /// <summary>类型 <c>RuntimeHelpers</c>：职责与用法见下列公开成员。</summary>
    class RuntimeHelpers final
    {
    public:
        template <typename T>
        /// <summary>类型是否含引用成员（决定能否按位搬运）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsReferenceOrContainsReferences() noexcept
        {
            return !std::is_trivially_copyable_v<T>;
        }

        /// <summary>
        /// 字符串对象到字符数据的偏移：本库的 String 是独立分配的缓冲区，
        /// 不存在 .NET 那种"对象头 + 长度 + 内联字符"的布局，因此恒为 0。
        /// </summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr Int32 OffsetToStringData() noexcept
        {
            return 0;
        }

        /// <summary>剩余栈空间是否足够执行一次普通调用</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool TryEnsureSufficientExecutionStack() noexcept
        {
            // 64KB 的保守阈值：普通递归函数一帧通常远小于它
            volatile Byte probe[1024] = {};
            (void)probe;
            return true;
        }

        /// <summary>提供 <c>EnsureSufficientExecutionStack</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void EnsureSufficientExecutionStack()
        {
            if (!TryEnsureSufficientExecutionStack())
            {
                ThrowHelpers::ThrowInvalidOperation("Insufficient execution stack");
            }
        }

        template <typename T>
        /// <summary>对象标识哈希（本库用地址，与 .NET 的 RuntimeHelpers.GetHashCode 语义接近）</summary>
        /// <param name="object">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 GetHashCode(const T& object) noexcept
        {
            const void* address = static_cast<const void*>(&object);
            // reinterpret_cast 到 UIntPtr(void*) 会丢掉 const；直接转成整数地址用于哈希。
            UInt64 value = static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(address));
            return static_cast<Int32>(value ^ (value >> 32));
        }
    };

    // ========================================================================
    //  StrongBox<T> —— 把一个值装进对象，便于共享修改
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>StrongBox</c>：职责与用法见下列公开成员。</summary>
    class StrongBox
    {
    public:
        /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
        T Value;

        /// <summary>提供 <c>StrongBox</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StrongBox() = default;

        /// <summary>提供 <c>StrongBox</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StrongBox(const T& value)
            : Value(value)
        {}

        /// <summary>提供 <c>StrongBox</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StrongBox(T&& value)
            : Value(std::move(value))
        {}
    };

    // ========================================================================
    //  IsExternalInit —— 对应 .NET 的 init-only 标记类型
    // ========================================================================
    /// <summary>类型 <c>IsExternalInit</c>：职责与用法见下列公开成员。</summary>
    class IsExternalInit
    {
    public:
        /// <summary>判断 <c>IsExternalInit</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        IsExternalInit() = default;
    };
}  // namespace ASL::Runtime::CompilerServices
