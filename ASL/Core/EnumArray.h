#pragma once

// ============================================================================
//  ASL/Core/EnumArray.h
//  EnumArray<TEnum, T, N> —— 以枚举为键的编译期定长数组
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  `std::array<T, N>` 的下标是裸整数，用枚举做键时每次都要写
//  `static_cast<SizeType>(key)`，一旦枚举值不连续（协议字段、稀疏状态机）
//  就会静默错位；而 `Dictionary<TEnum, T>` 需要哈希、分配与运行时查找，
//  对 N 是编译期常量的场景是纯粹的浪费。
//
//  EnumArray 把「键 → 下标」的映射收敛到一个可特化的 traits：
//    * 默认映射：底层整数值即下标（适合 0..N-1 连续枚举）；
//    * 特化 ASL::EnumIndexTraits<TEnum> 可支持任意稀疏 / 非连续枚举，
//      包括不改变 sizeof 的纯编译期映射。
//
//  零开销保证
//  --------------------------------------------------------------------------
//  * 唯一成员是 std::array<T, N>，sizeof(EnumArray) == N * sizeof(T)；
//    operator[] 在优化后与直接数组下标完全同构，无边界检查、无分支；
//  * 全部查询接口 constexpr，可用作编译期常量表；
//  * 需边界检查时用 At（抛 ArgumentOutOfRange）或 TryGet（不抛）。
//
//  用法
//  --------------------------------------------------------------------------
//      enum class Channel : UInt8 { Red = 0, Green = 1, Blue = 2 };
//      constexpr EnumArray<Channel, int, 3> gains{ 2, 3, 4 };
//      static_assert(gains[Channel::Green] == 3);
//
//      // 稀疏枚举：
//      template <> struct ASL::EnumIndexTraits<OpCode>
//      {
//          static constexpr SizeType IndexOf(OpCode v) noexcept { ... }
//          static constexpr OpCode FromIndex(SizeType i) noexcept { ... }
//      };
// ============================================================================

#include "Types.h"
#include "../Runtime/Exceptions.h"

#include <array>
#include <type_traits>
#include <utility>

namespace ASL
{
    /// <summary>枚举 → 下标的映射策略；为稀疏枚举特化此类。</summary>
    /// <typeparam name="TEnum">枚举类型。</typeparam>
    template <typename TEnum>
    struct EnumIndexTraits
    {
        static_assert(std::is_enum_v<TEnum>, "EnumIndexTraits requires an enum type");

        /// <summary>别名 <c>Underlying</c>：等价于声明中的目标类型。</summary>
        using Underlying = std::underlying_type_t<TEnum>;

        /// <summary>枚举值映射到 [0, N) 的下标；越界时返回任意 >= N 的值由容器处理。</summary>
        [[nodiscard]] static constexpr SizeType IndexOf(TEnum value) noexcept
        {
            return static_cast<SizeType>(static_cast<Underlying>(value));
        }

        /// <summary>下标映射回枚举值（ForEach 遍历用）。</summary>
        [[nodiscard]] static constexpr TEnum FromIndex(SizeType index) noexcept
        {
            return static_cast<TEnum>(static_cast<Underlying>(index));
        }
    };

    /// <summary>以枚举为键的编译期定长数组（零开销）。</summary>
    /// <typeparam name="TEnum">枚举键类型。</typeparam>
    /// <typeparam name="T">元素类型，需可默认构造。</typeparam>
    /// <typeparam name="N">编译期容量。</typeparam>
    template <typename TEnum, typename T, SizeType N>
    class EnumArray final
    {
        static_assert(std::is_enum_v<TEnum>, "EnumArray requires an enum key type");
        static_assert(N > 0, "EnumArray extent must be positive");

    public:
        /// <summary>别名 <c>EnumType</c>：等价于声明中的目标类型。</summary>
        using EnumType  = TEnum;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>TraitsType</c>：等价于声明中的目标类型。</summary>
        using TraitsType = EnumIndexTraits<TEnum>;

        /// <summary>字段 <c>Extent</c>：保存所属类型的状态。</summary>
        static constexpr SizeType Extent = N;

    private:
        std::array<T, N> values{};

        [[nodiscard]] static constexpr SizeType IndexOf(TEnum key) noexcept
        {
            return TraitsType::IndexOf(key);
        }

    public:
        /// <summary>构造 <c>EnumArray</c>：按参数初始化实例。</summary>
        constexpr EnumArray() noexcept = default;

        /// <summary>用同一个初值填充所有槽位。</summary>
        constexpr explicit EnumArray(const T& initial)
        {
            Fill(initial);
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static constexpr SizeType Count() noexcept { return N; }
        /// <summary>函数 <c>Size</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static constexpr SizeType Size() noexcept { return N; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static constexpr bool IsEmpty() noexcept { return false; }

        /// <summary>函数 <c>Data</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr T* Data() noexcept { return values.data(); }
        /// <summary>函数 <c>Data</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const T* Data() const noexcept { return values.data(); }

        /// <summary>无边界检查的枚举下标访问（与裸数组同构）。调用方保证键有效。</summary>
        [[nodiscard]] constexpr T& operator[](TEnum key) noexcept
        {
            return values[IndexOf(key)];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const T& operator[](TEnum key) const noexcept
        {
            return values[IndexOf(key)];
        }

        /// <summary>带边界检查的访问；无效键抛 ArgumentOutOfRange。</summary>
        [[nodiscard]] T& At(TEnum key)
        {
            const SizeType index = IndexOf(key);
            if (index >= N)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("key");
            }
            return values[index];
        }

        /// <summary>函数 <c>At</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& At(TEnum key) const
        {
            const SizeType index = IndexOf(key);
            if (index >= N)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("key");
            }
            return values[index];
        }

        /// <summary>无异常访问；无效键返回 false 且不修改 output。</summary>
        [[nodiscard]] constexpr bool TryGet(TEnum key, T& output) const
            noexcept(std::is_nothrow_copy_assignable_v<T>)
        {
            const SizeType index = IndexOf(key);
            if (index >= N)
            {
                return false;
            }
            output = values[index];
            return true;
        }

        /// <summary>用同一个值填充全部槽位。</summary>
        constexpr void Fill(const T& value)
        {
            for (SizeType i = 0; i < N; ++i)
            {
                values[i] = value;
            }
        }

        /// <summary>按 (枚举键, 值) 升序下标遍历。</summary>
        template <typename Visitor>
        constexpr void ForEach(Visitor&& visitor) const
        {
            for (SizeType i = 0; i < N; ++i)
            {
                visitor(TraitsType::FromIndex(i), values[i]);
            }
        }

        /// <summary>按 (枚举键, 值) 升序下标遍历（可写）。</summary>
        template <typename Visitor>
        constexpr void ForEach(Visitor&& visitor)
        {
            for (SizeType i = 0; i < N; ++i)
            {
                visitor(TraitsType::FromIndex(i), values[i]);
            }
        }

        /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr void Swap(EnumArray& other)
            noexcept(std::is_nothrow_swappable_v<std::array<T, N>>)
        {
            values.swap(other.values);
        }

        // ---- STL 兼容（附加，非主接口） -----------------------------------
        /// <summary>函数 <c>size</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr SizeType size() const noexcept { return N; }
        /// <summary>函数 <c>empty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool empty() const noexcept { return false; }
        /// <summary>函数 <c>begin</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr T* begin() noexcept { return values.data(); }
        /// <summary>函数 <c>end</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr T* end() noexcept { return values.data() + N; }
        /// <summary>函数 <c>begin</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const T* begin() const noexcept { return values.data(); }
        /// <summary>函数 <c>end</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const T* end() const noexcept { return values.data() + N; }
        /// <summary>函数 <c>cbegin</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const T* cbegin() const noexcept { return values.data(); }
        /// <summary>函数 <c>cend</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const T* cend() const noexcept { return values.data() + N; }
    };

    /// <summary>交换两个枚举数组。</summary>
    template <typename TEnum, typename T, SizeType N>
    constexpr void Swap(EnumArray<TEnum, T, N>& left, EnumArray<TEnum, T, N>& right)
        noexcept(noexcept(left.Swap(right)))
    {
        left.Swap(right);
    }
}  // namespace ASL
