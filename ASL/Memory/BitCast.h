#pragma once

// ============================================================================
//  ASL/Memory/BitCast.h
//  合法的对象表示重解释（object representation reinterpretation）
//
//  设计要点：
//    * 全程使用 std::memcpy 逐字节复制对象表示，绝不使用 reinterpret_cast。
//      原因（三条约束同时成立才安全）：
//        1) 严格别名规则（strict aliasing）：reinterpret_cast<T*>(&u) 再解引用，
//           属于"用 T 的左值去访问 U 对象"，违反 [basic.lval] 的 UB；
//           memcpy 是标准明确允许的对象表示复制，不触碰别名规则。
//        2) 对齐：强转得到的地址可能不满足 alignof(T)，解引用在严格平台上是 UB；
//           memcpy 按字节访问，天然不要求对齐。
//        3) 对象表示：memcpy 原样搬运 sizeof(T) 个字节，保留 NaN payload、-0.0、
//           padding 位等"值语义之外"的位信息；而 static_cast 等数值转换
//           会改变值语义，不能用来做位型互转。
//    * 字节序依赖：ToBytes / TryFromBytes 暴露的是宿主字节序（native endian）
//      的原始字节，不做任何字节交换。跨机器 / 跨协议传输时请自行配合
//      Endianness::ToBigEndian / FromBigEndian 完成字节序转换。
//    * 仅适用于 trivially copyable 类型：所有入口均有 static_assert 把关。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstring>
#include <type_traits>

namespace ASL::Memory
{
    /// <summary>
    /// 合法的对象表示重解释工具：用 std::memcpy 代替 reinterpret_cast，
    /// 规避严格别名、未对齐访问与对象表示丢失三类 UB / 陷阱。
    /// </summary>
    /// <remarks>
    /// <para>为什么不用 reinterpret_cast：</para>
    /// <para>1. 严格别名：把 U* 强转为 T* 再解引用，是用 T 的左值访问 U 对象，
    /// 违反 [basic.lval]；优化器可据此做非法假设。memcpy 是标准允许的对象表示复制。</para>
    /// <para>2. 对齐：强转后的地址可能不满足 alignof(T)，解引用在严格平台上是 UB；
    /// memcpy 按字节访问，无对齐要求。</para>
    /// <para>3. 对象表示：memcpy 原样复制全部 sizeof(T) 字节，保留 NaN payload、-0.0、
    /// padding 等位级信息；数值转换（static_cast）改变值语义，无法做位型互转。</para>
    /// <para>字节序：ToBytes / TryFromBytes 产出 / 消费的是宿主字节序的原始字节，
    /// 不做字节交换；需要固定网络序时请配合 Endianness 手工转换。</para>
    /// </remarks>
    class BitCast final
    {
    public:
        /// <summary>同大小的两个类型之间重解释：按字节把 value 的对象表示复制为 To。</summary>
        /// <typeparam name="To">目标类型：必须与源类型大小相同且可平凡复制。</typeparam>
        /// <typeparam name="Source">源类型（由实参推导）：必须与 To 大小相同且可平凡复制。</typeparam>
        /// <param name="value">源对象。</param>
        /// <returns>按位重解释后的 To 值；NaN payload / -0.0 等位级信息原样保留。</returns>
        /// <remarks>
        /// <para>sizeof 不等或任一类型非 trivially copyable 时，static_assert 在编译期失败。</para>
        /// <para>形参名用 Source 而非 From，是为了避免与成员函数 From 同名而触发
        /// 编译器的 -Wmicrosoft-template-shadow 警告；公开 API 名仍为 From。</para>
        /// </remarks>
        template <typename To, typename Source>
        [[nodiscard]] static To From(const Source& value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<To>,
                          "BitCast::From requires a trivially copyable destination type.");
            static_assert(std::is_trivially_copyable_v<Source>,
                          "BitCast::From requires a trivially copyable source type.");
            static_assert(sizeof(To) == sizeof(Source),
                          "BitCast::From requires sizeof(To) == sizeof(Source).");

            To result{};
            std::memcpy(&result, &value, sizeof(To));
            return result;
        }

        /// <summary>把对象的完整对象表示导出为字节数组（宿主字节序）。</summary>
        /// <typeparam name="T">必须是 trivially copyable。</typeparam>
        /// <param name="value">源对象。</param>
        /// <returns>长度恰为 sizeof(T) 的字节数组，逐字节对应 value 的对象表示。</returns>
        /// <remarks>
        /// <para>用 memcpy 而非 reinterpret_cast：虽然通过字符类型（Byte）访问对象是别名规则
        /// 允许的特例，但强转指针的对齐与对象表示边界仍需谨慎；memcpy 是标准明确安全的
        /// 复制路径，不做字节交换，也不产生未对齐访问。</para>
        /// <para>字节序：导出的是宿主字节序（native endian），小端机上低位字节在前；
        /// 若要跨平台 / 网络传输，请自行使用 Endianness 做字节序转换。</para>
        /// </remarks>
        template <typename T>
        [[nodiscard]] static std::array<Byte, sizeof(T)> ToBytes(const T& value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "BitCast::ToBytes requires a trivially copyable type.");

            std::array<Byte, sizeof(T)> bytes{};
            std::memcpy(bytes.data(), &value, sizeof(T));
            return bytes;
        }

        /// <summary>从字节数组还原对象；长度不符或指针为空时返回 false，且不改写 result。</summary>
        /// <typeparam name="T">必须是 trivially copyable。</typeparam>
        /// <param name="bytes">宿主字节序的字节缓冲区，可为 nullptr（此时返回 false）。</param>
        /// <param name="length">缓冲区字节数，必须恰为 sizeof(T)。</param>
        /// <param name="result">成功时写入还原结果；失败时保持原值。</param>
        /// <returns>bytes 非空且 length 恰为 sizeof(T) 时返回 true，否则 false。</returns>
        /// <remarks>
        /// <para>用 memcpy 而非 reinterpret_cast：源缓冲区可能未对齐到 T，
        /// 强转后解引用会触发未对齐 UB，同时规避严格别名问题。</para>
        /// <para>字节序与 ToBytes 一致：按宿主字节序解释，不做字节交换。</para>
        /// </remarks>
        template <typename T>
        [[nodiscard]] static bool TryFromBytes(const Byte* bytes, SizeType length, T& result) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "BitCast::TryFromBytes requires a trivially copyable type.");

            if (bytes == nullptr || length != sizeof(T))
            {
                return false;
            }

            std::memcpy(&result, bytes, sizeof(T));
            return true;
        }

        /// <summary>IEEE 754 位型：把 float 的对象表示原样解释为 UInt32。</summary>
        /// <returns>与 value 位型完全一致的 UInt32。</returns>
        /// <remarks>
        /// <para>等价于 BitCast::From&lt;UInt32&gt;(value)，保留 -0.0 / NaN payload 等全部位信息。</para>
        /// <para>依赖 Float32 为 32 位 IEEE 754、UInt32 为 32 位无符号整数；现代 MSVC / Clang / GCC 目标均成立。</para>
        /// </remarks>
        [[nodiscard]] static UInt32 FloatToBits(Float32 value) noexcept
        {
            static_assert(sizeof(UInt32) == sizeof(Float32),
                          "FloatToBits requires a 32-bit IEEE 754 float.");
            return From<UInt32>(value);
        }

        /// <summary>IEEE 754 位型：把 UInt32 的对象表示原样解释为 float。</summary>
        /// <param name="bits">32 位 IEEE 754 位型（含 NaN / Inf）。</param>
        /// <returns>按位重解释得到的 Float32。</returns>
        /// <remarks>不做任何数值校验或规范化；NaN payload 与符号位原样保留。</remarks>
        [[nodiscard]] static Float32 BitsToFloat(UInt32 bits) noexcept
        {
            static_assert(sizeof(UInt32) == sizeof(Float32),
                          "BitsToFloat requires a 32-bit IEEE 754 float.");
            return From<Float32>(bits);
        }

        /// <summary>IEEE 754 位型：把 double 的对象表示原样解释为 UInt64。</summary>
        /// <returns>与 value 位型完全一致的 UInt64。</returns>
        /// <remarks>
        /// <para>等价于 BitCast::From&lt;UInt64&gt;(value)，保留 -0.0 / NaN payload 等全部位信息。</para>
        /// <para>依赖 Float64 为 64 位 IEEE 754、UInt64 为 64 位无符号整数。</para>
        /// </remarks>
        [[nodiscard]] static UInt64 DoubleToBits(Float64 value) noexcept
        {
            static_assert(sizeof(UInt64) == sizeof(Float64),
                          "DoubleToBits requires a 64-bit IEEE 754 double.");
            return From<UInt64>(value);
        }

        /// <summary>IEEE 754 位型：把 UInt64 的对象表示原样解释为 double。</summary>
        /// <param name="bits">64 位 IEEE 754 位型（含 NaN / Inf）。</param>
        /// <returns>按位重解释得到的 Float64。</returns>
        /// <remarks>不做任何数值校验或规范化；NaN payload 与符号位原样保留。</remarks>
        [[nodiscard]] static Float64 BitsToDouble(UInt64 bits) noexcept
        {
            static_assert(sizeof(UInt64) == sizeof(Float64),
                          "BitsToDouble requires a 64-bit IEEE 754 double.");
            return From<Float64>(bits);
        }
    };
}  // namespace ASL::Memory
