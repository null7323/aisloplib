#pragma once

#include "Types.h"

#include <cstdint>
#include <type_traits>

namespace ASL
{
    /// <summary>
    /// .NET System.IntPtr 风格的句柄值包装：非拥有、不负责释放资源。
    /// </summary>
    /// <remarks>
    /// ASL::IntPtr 是 void* 别名；本类内部保存 ASL::NativeInteger（地址宽度整数），
    /// 只在构造与 ToPointer 时和 void* 互转。指针与整数之间的 reinterpret_cast 不是
    /// 常量表达式，因此涉及互转的成员不是 constexpr；纯整数运算成员仍是 constexpr。
    /// </remarks>
    class NativeHandle final
    {
    private:
        NativeInteger value_ = 0;

    public:
        /// <summary>构造 <c>NativeHandle</c>：按参数初始化实例。</summary>
        constexpr NativeHandle() noexcept = default;

        /// <summary>构造 <c>NativeHandle</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        explicit NativeHandle(IntPtr value) noexcept
            : value_(reinterpret_cast<NativeInteger>(value))
        {
        }

        /// <summary>用 <c>nullptr</c> 构造空句柄（值为 0）。</summary>
        /// <param name="arg1">仅接受 <c>std::nullptr_t</c> 的占位参数。</param>
        template <typename T>
            requires std::is_same_v<T, std::nullptr_t>
        constexpr NativeHandle(T) noexcept
            : value_(0)
        {
        }

        /// <summary>用整数值构造句柄（显式转换，避免与指针隐式互转）。</summary>
        /// <param name="value">句柄数值，按 <c>NativeInteger</c> 宽度保存。</param>
        template <typename T>
            requires (std::is_integral_v<T> && !std::is_same_v<T, std::nullptr_t>)
        constexpr explicit NativeHandle(T value) noexcept
            : value_(static_cast<NativeInteger>(value))
        {
        }

        /// <summary>函数 <c>IntPtr</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        operator IntPtr() const noexcept
        {
            return reinterpret_cast<IntPtr>(value_);
        }

        /// <summary>函数 <c>ToPointer</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        IntPtr ToPointer() const noexcept
        {
            return reinterpret_cast<IntPtr>(value_);
        }

        /// <summary>函数 <c>ToInt64</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Int64 ToInt64() const noexcept
        {
            return static_cast<Int64>(value_);
        }

        /// <summary>函数 <c>IsZero</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool IsZero() const noexcept
        {
            return value_ == 0;
        }

        /// <summary>函数 <c>bool</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return value_ != 0;
        }

        /// <summary>函数 <c>Zero</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeHandle Zero() noexcept
        {
            return NativeHandle();
        }

        /// <summary>函数 <c>Size</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static SizeType Size() noexcept
        {
            return sizeof(IntPtr);
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeHandle Add(Int32 offset) const noexcept
        {
            return NativeHandle(value_ + static_cast<NativeInteger>(offset));
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeHandle Add(Int64 offset) const noexcept
        {
            return NativeHandle(value_ + static_cast<NativeInteger>(offset));
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeHandle Add(NativeHandle offset) const noexcept
        {
            return NativeHandle(value_ + offset.value_);
        }

        /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeHandle Subtract(Int32 offset) const noexcept
        {
            return NativeHandle(value_ - static_cast<NativeInteger>(offset));
        }

        /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeHandle Subtract(NativeHandle offset) const noexcept
        {
            return NativeHandle(value_ - offset.value_);
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeHandle Add(NativeHandle pointer, Int32 offset) noexcept
        {
            return pointer.Add(offset);
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeHandle Add(NativeHandle pointer, NativeHandle offset) noexcept
        {
            return pointer.Add(offset);
        }

        /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeHandle Subtract(NativeHandle pointer, Int32 offset) noexcept
        {
            return pointer.Subtract(offset);
        }

        /// <summary>函数 <c>ToInt64</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static Int64 ToInt64(NativeHandle value) noexcept
        {
            return value.ToInt64();
        }

        /// <summary>函数 <c>ToIntPtr</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static NativeHandle ToIntPtr(Int64 value) noexcept
        {
            return NativeHandle(static_cast<NativeInteger>(value));
        }

        /// <summary>函数 <c>Compare</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static Int32 Compare(NativeHandle left, NativeHandle right) noexcept
        {
            if (left.value_ < right.value_) { return -1; }
            if (left.value_ > right.value_) { return 1; }
            return 0;
        }

        /// <summary>函数 <c>GetHashCode</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr UInt64 GetHashCode() const noexcept
        {
            UInt64 bits = static_cast<UInt64>(value_);
            bits += 0x9E3779B97F4A7C15ULL;
            bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9ULL;
            bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EBULL;
            return bits ^ (bits >> 31);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const NativeHandle&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr bool operator==(const NativeHandle&) const noexcept = default;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const NativeHandle& other) const noexcept
        {
            return value_ < other.value_;
        }
    };

    /// <summary>.NET System.UIntPtr 风格的无符号句柄包装。</summary>
    class NativeUIntHandle final
    {
    private:
        NativeUnsignedInteger value_ = 0;

    public:
        /// <summary>构造 <c>NativeUIntHandle</c>：按参数初始化实例。</summary>
        constexpr NativeUIntHandle() noexcept = default;

        /// <summary>构造 <c>NativeUIntHandle</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        explicit NativeUIntHandle(UIntPtr value) noexcept
            : value_(reinterpret_cast<NativeUnsignedInteger>(value))
        {
        }

        /// <summary>用 <c>nullptr</c> 构造空的无符号句柄（值为 0）。</summary>
        /// <param name="arg1">仅接受 <c>std::nullptr_t</c> 的占位参数。</param>
        template <typename T>
            requires std::is_same_v<T, std::nullptr_t>
        constexpr NativeUIntHandle(T) noexcept
            : value_(0)
        {
        }

        /// <summary>用无符号整数值构造句柄（显式转换）。</summary>
        /// <param name="value">句柄数值，按 <c>NativeUnsignedInteger</c> 宽度保存。</param>
        template <typename T>
            requires (std::is_integral_v<T> && !std::is_same_v<T, std::nullptr_t>)
        constexpr explicit NativeUIntHandle(T value) noexcept
            : value_(static_cast<NativeUnsignedInteger>(value))
        {
        }

        /// <summary>函数 <c>UIntPtr</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        operator UIntPtr() const noexcept
        {
            return reinterpret_cast<UIntPtr>(value_);
        }

        /// <summary>函数 <c>ToPointer</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        UIntPtr ToPointer() const noexcept
        {
            return reinterpret_cast<UIntPtr>(value_);
        }

        /// <summary>函数 <c>ToUInt64</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr UInt64 ToUInt64() const noexcept
        {
            return static_cast<UInt64>(value_);
        }

        /// <summary>函数 <c>IsZero</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool IsZero() const noexcept
        {
            return value_ == 0;
        }

        /// <summary>函数 <c>bool</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return value_ != 0;
        }

        /// <summary>函数 <c>Zero</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeUIntHandle Zero() noexcept
        {
            return NativeUIntHandle();
        }

        /// <summary>函数 <c>Size</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static SizeType Size() noexcept
        {
            return sizeof(UIntPtr);
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeUIntHandle Add(Int32 offset) const noexcept
        {
            return NativeUIntHandle(value_ + static_cast<NativeUnsignedInteger>(offset));
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeUIntHandle Add(Int64 offset) const noexcept
        {
            return NativeUIntHandle(value_ + static_cast<NativeUnsignedInteger>(offset));
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeUIntHandle Add(NativeUIntHandle offset) const noexcept
        {
            return NativeUIntHandle(value_ + offset.value_);
        }

        /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeUIntHandle Subtract(Int32 offset) const noexcept
        {
            return NativeUIntHandle(value_ - static_cast<NativeUnsignedInteger>(offset));
        }

        /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr NativeUIntHandle Subtract(NativeUIntHandle offset) const noexcept
        {
            return NativeUIntHandle(value_ - offset.value_);
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeUIntHandle Add(NativeUIntHandle pointer, Int32 offset) noexcept
        {
            return pointer.Add(offset);
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeUIntHandle Add(NativeUIntHandle pointer, NativeUIntHandle offset) noexcept
        {
            return pointer.Add(offset);
        }

        /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static NativeUIntHandle Subtract(NativeUIntHandle pointer, Int32 offset) noexcept
        {
            return pointer.Subtract(offset);
        }

        /// <summary>函数 <c>ToUInt64</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static UInt64 ToUInt64(NativeUIntHandle value) noexcept
        {
            return value.ToUInt64();
        }

        /// <summary>函数 <c>ToUIntPtr</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static NativeUIntHandle ToUIntPtr(UInt64 value) noexcept
        {
            return NativeUIntHandle(static_cast<NativeUnsignedInteger>(value));
        }

        /// <summary>函数 <c>Compare</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr static Int32 Compare(NativeUIntHandle left, NativeUIntHandle right) noexcept
        {
            if (left.value_ < right.value_) { return -1; }
            if (left.value_ > right.value_) { return 1; }
            return 0;
        }

        /// <summary>函数 <c>GetHashCode</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr UInt64 GetHashCode() const noexcept
        {
            UInt64 bits = static_cast<UInt64>(value_);
            bits += 0x9E3779B97F4A7C15ULL;
            bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9ULL;
            bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EBULL;
            return bits ^ (bits >> 31);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const NativeUIntHandle&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr bool operator==(const NativeUIntHandle&) const noexcept = default;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const NativeUIntHandle& other) const noexcept
        {
            return value_ < other.value_;
        }
    };

    /// <summary>原生 void* 与句柄包装之间的互操作辅助。</summary>
    class NativeHandleExtensions final
    {
    public:
        /// <summary>函数 <c>Wrap</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static NativeHandle Wrap(IntPtr value) noexcept
        {
            return NativeHandle(value);
        }

        /// <summary>函数 <c>WrapUInt</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static NativeUIntHandle WrapUInt(UIntPtr value) noexcept
        {
            return NativeUIntHandle(value);
        }

        /// <summary>函数 <c>Unwrap</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static IntPtr Unwrap(NativeHandle value) noexcept
        {
            return value.ToPointer();
        }

        /// <summary>函数 <c>Unwrap</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static UIntPtr Unwrap(NativeUIntHandle value) noexcept
        {
            return value.ToPointer();
        }
    };
}  // namespace ASL
