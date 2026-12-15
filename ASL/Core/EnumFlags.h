#pragma once

// ============================================================================
//  ASL/Core/EnumFlags.h
//  EnumFlags<TEnum> —— 类型安全的位标志集合
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  裸枚举做位运算有两个问题：`~Flags::A` 的结果不是合法枚举值，
//  `Flags::A | Flags::B` 会退化成 int，于是 `if (value & Flags::A)` 这种
//  写法能编译但类型信息全丢；不同枚举之间还能意外互相赋值。
//  本类把位集合与单个枚举值分开，所有运算保持强类型。
//
//  用法
//  --------------------------------------------------------------------------
//      enum class Permission : UInt32 { Read = 1, Write = 2, Execute = 4 };
//      template <> struct ASL::EnumFlagsTraits<Permission>
//      { static constexpr UInt32 AllBits = 7; };
//
//      auto p = ASL::FlagsOf(Permission::Read, Permission::Write);
//      p.Set(Permission::Execute);
//      if (p.HasAll(FlagsOf(Permission::Read, Permission::Write))) { ... }
//      ASL_ASSERT? // 库内不使用断言宏，见 tests
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 全 constexpr / noexcept，零开销：对象就是一个 underlying_type；
//  * 不重载全局 `operator|(TEnum, TEnum)`，避免为任意枚举注入运算符；
//    改用 FlagsOf(...) 工厂；
//  * All() 的位集合由 EnumFlagsTraits<T>::AllBits 提供（默认全 1），
//    用户特化后可表达「只有低 3 位有效」这类约束；
//  * 无符号底层类型参与移位，避免有符号 UB；底层类型是有符号时先转换。
// ============================================================================

#include "Types.h"
#include "Traits.h"

#include <type_traits>

namespace ASL
{
    /// <summary>位标志的有效位集合；为自定义枚举特化以收紧 All()。</summary>
    template <typename TEnum>
    struct EnumFlagsTraits
    {
        /// <summary>别名 <c>Underlying</c>：等价于声明中的目标类型。</summary>
        using Underlying = std::underlying_type_t<TEnum>;
        static constexpr Underlying AllBits = static_cast<Underlying>(~Underlying(0));
    };

    /// <summary>类型安全的枚举位标志集合。</summary>
    /// <typeparam name="TEnum">枚举类型。</typeparam>
    template <typename TEnum>
    class EnumFlags final
    {
        static_assert(std::is_enum_v<TEnum>, "EnumFlags requires an enum type");

    public:
        /// <summary>底层整数类型（按无符号参与位运算）。</summary>
        using Underlying = std::underlying_type_t<TEnum>;
        /// <summary>别名 <c>Mask</c>：等价于声明中的目标类型。</summary>
        using Mask = std::make_unsigned_t<Underlying>;

    private:
        Mask bits = 0;

        [[nodiscard]] static constexpr Mask MaskOf(TEnum value) noexcept
        {
            return static_cast<Mask>(static_cast<Underlying>(value));
        }

    public:
        /// <summary>构造 <c>EnumFlags</c>：按参数初始化实例。</summary>
        constexpr EnumFlags() noexcept = default;
        /// <summary>构造 <c>EnumFlags</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        constexpr EnumFlags(TEnum value) noexcept : bits(MaskOf(value)) {}
        /// <summary>用底层位模式直接构造（不做枚举值映射）。</summary>
        /// <param name="raw">底层整数位模式。</param>
        constexpr explicit EnumFlags(Underlying raw) noexcept : bits(static_cast<Mask>(raw)) {}

        /// <summary>全部有效位（由 EnumFlagsTraits 决定）。</summary>
        [[nodiscard]] static constexpr EnumFlags All() noexcept
        {
            return EnumFlags(static_cast<Underlying>(EnumFlagsTraits<TEnum>::AllBits));
        }

        /// <summary>从底层整数位型构造（不额外校验是否超出有效位）。</summary>
        [[nodiscard]] static constexpr EnumFlags FromRaw(Underlying raw) noexcept
        {
            return EnumFlags(raw);
        }

        /// <summary>原始位型。</summary>
        [[nodiscard]] constexpr Underlying Raw() const noexcept
        {
            return static_cast<Underlying>(bits);
        }

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return bits == 0; }
        /// <summary>函数 <c>bool</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] explicit constexpr operator bool() const noexcept { return bits != 0; }

        /// <summary>包含 flag 的**全部**位（flag 为 0 时恒 true）。</summary>
        [[nodiscard]] constexpr bool Has(TEnum flag) const noexcept
        {
            const Mask mask = MaskOf(flag);
            return (bits & mask) == mask;
        }

        /// <summary>函数 <c>Has</c>：按参数完成对应操作。</summary>
        /// <param name="flags">输入参数 <c>flags</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool Has(EnumFlags flags) const noexcept
        {
            return (bits & flags.bits) == flags.bits;
        }

        /// <summary>函数 <c>HasAll</c>：按参数完成对应操作。</summary>
        /// <param name="flags">输入参数 <c>flags</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool HasAll(EnumFlags flags) const noexcept { return Has(flags); }

        /// <summary>与给定集合至少有一位重合。</summary>
        [[nodiscard]] constexpr bool HasAny(EnumFlags flags) const noexcept
        {
            return (bits & flags.bits) != 0;
        }

        /// <summary>函数 <c>Set</c>：按参数完成对应操作。</summary>
        /// <param name="flags">输入参数 <c>flags</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& Set(EnumFlags flags) noexcept
        {
            bits |= flags.bits;
            return *this;
        }

        /// <summary>函数 <c>Set</c>：按参数完成对应操作。</summary>
        /// <param name="flag">输入参数 <c>flag</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& Set(TEnum flag) noexcept
        {
            bits |= MaskOf(flag);
            return *this;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <param name="flags">输入参数 <c>flags</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& Clear(EnumFlags flags) noexcept
        {
            bits &= static_cast<Mask>(~flags.bits);
            return *this;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <param name="flag">输入参数 <c>flag</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& Clear(TEnum flag) noexcept
        {
            bits &= static_cast<Mask>(~MaskOf(flag));
            return *this;
        }

        /// <summary>函数 <c>Toggle</c>：按参数完成对应操作。</summary>
        /// <param name="flags">输入参数 <c>flags</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& Toggle(EnumFlags flags) noexcept
        {
            bits ^= flags.bits;
            return *this;
        }

        /// <summary>函数 <c>Toggle</c>：按参数完成对应操作。</summary>
        /// <param name="flag">输入参数 <c>flag</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& Toggle(TEnum flag) noexcept
        {
            bits ^= MaskOf(flag);
            return *this;
        }

        /// <summary>按布尔条件设置或清除。</summary>
        constexpr EnumFlags& Assign(EnumFlags flags, bool enabled) noexcept
        {
            return enabled ? Set(flags) : Clear(flags);
        }

        /// <summary>函数 <c>ClearAll</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& ClearAll() noexcept
        {
            bits = 0;
            return *this;
        }

        /// <summary>只保留有效位（EnumFlagsTraits 声明的位）。</summary>
        constexpr EnumFlags& Normalize() noexcept
        {
            bits &= static_cast<Mask>(EnumFlagsTraits<TEnum>::AllBits);
            return *this;
        }

        /// <summary>函数 <c>~</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr EnumFlags operator~() const noexcept
        {
            EnumFlags result;
            result.bits = static_cast<Mask>(~bits) &
                          static_cast<Mask>(EnumFlagsTraits<TEnum>::AllBits);
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr EnumFlags operator|(EnumFlags other) const noexcept
        {
            EnumFlags result = *this;
            result.bits |= other.bits;
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr EnumFlags operator&(EnumFlags other) const noexcept
        {
            EnumFlags result = *this;
            result.bits &= other.bits;
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr EnumFlags operator^(EnumFlags other) const noexcept
        {
            EnumFlags result = *this;
            result.bits ^= other.bits;
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& operator|=(EnumFlags other) noexcept { return Set(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& operator&=(EnumFlags other) noexcept
        {
            bits &= other.bits;
            return *this;
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& operator^=(EnumFlags other) noexcept { return Toggle(other); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& operator|=(TEnum value) noexcept { return Set(value); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& operator&=(TEnum value) noexcept
        {
            bits &= MaskOf(value);
            return *this;
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr EnumFlags& operator^=(TEnum value) noexcept { return Toggle(value); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator==(EnumFlags left, EnumFlags right) noexcept
        {
            return left.bits == right.bits;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator!=(EnumFlags left, EnumFlags right) noexcept
        {
            return left.bits != right.bits;
        }

        /// <summary>按有效位数量排序，便于放进有序容器。</summary>
        [[nodiscard]] friend constexpr bool operator<(EnumFlags left, EnumFlags right) noexcept
        {
            return left.bits < right.bits;
        }
    };

    /// <summary>把若干枚举位合成集合（不注入全局运算符）。</summary>
    template <typename TEnum, typename... TRest>
    [[nodiscard]] constexpr EnumFlags<TEnum> FlagsOf(TEnum first, TRest... rest) noexcept
    {
        EnumFlags<TEnum> result(first);
        ((result |= static_cast<TEnum>(rest)), ...);
        return result;
    }

    /// <summary>便捷判断：单个枚举值里是否含有 flag 的全部位。</summary>
    template <typename TEnum>
    [[nodiscard]] constexpr bool IsFlagSet(TEnum value, TEnum flag) noexcept
    {
        return EnumFlags<TEnum>(value).Has(flag);
    }
}
