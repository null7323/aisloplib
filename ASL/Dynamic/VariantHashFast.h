// ============================================================================
//  ASL/Dynamic/VariantHashFast.h
//  动态标量哈希混合：按类型标签与位模式稳定混洗，无分配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Variant 字典与去重缓存需要为不同标量类型生成稳定且低碰撞的 32 位
//  哈希；if constexpr 类型分发与浮点位模式转换若散落各处容易不一致。
//  本文件提供 Bool/Int64/UInt64/Double/StringView 的固定哈希与带标签
//  混合入口，Double 按 IEEE 位模式读取，跨平台同表示下结果确定。
// ============================================================================
#ifndef ASL_DYNAMIC_VARIANTHASHFAST_H
#define ASL_DYNAMIC_VARIANTHASHFAST_H

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Dynamic
{
    /// <summary>动态标量值的稳定哈希计算与混合工具。</summary>
    class VariantHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantHashFast() = delete;

        /// <summary>混合两段 32 位值（32 位 finalizer 风格）。</summary>
        /// <param name="seed">累积种子。</param>
        /// <param name="part">新加入的 32 位片段。</param>
        /// <returns>混合后的种子。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 seed, UInt32 part) noexcept
        {
            UInt32 value = seed ^ (part + 0x9E3779B9u + (seed << 6) + (seed >> 2));
            value ^= value >> 16;
            value *= 0x85EBCA6Bu;
            value ^= value >> 13;
            value *= 0xC2B2AE35u;
            value ^= value >> 16;
            return value;
        }

        /// <summary>计算布尔值哈希。</summary>
        /// <param name="value">布尔值。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashBool(bool value) noexcept
        {
            return value ? 0x9E3779B9u : 0x85EBCA6Bu;
        }

        /// <summary>计算有符号 64 位整数哈希。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashInt64(Int64 value) noexcept
        {
            UInt64 bits = static_cast<UInt64>(value);
            if (value < 0) { bits ^= 0x9E3779B97F4A7C15ull; }
            return HashUInt64(bits);
        }

        /// <summary>计算无符号 64 位整数哈希。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashUInt64(UInt64 value) noexcept
        {
            return Combine(Combine(0u, static_cast<UInt32>(value)),
                           static_cast<UInt32>(value >> 32));
        }

        /// <summary>按 IEEE 754 位模式计算 double 哈希。</summary>
        /// <param name="value">输入浮点数。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashDouble(double value) noexcept
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return HashUInt64(bits);
        }

        /// <summary>按字节计算字符串视图哈希。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashString(StringView text) noexcept
        {
            UInt32 seed = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                seed ^= static_cast<UInt32>(static_cast<unsigned char>(text[i]));
                seed *= 16777619u;
            }
            return seed;
        }

        /// <summary>把类型标签与 64 位有效负载混合为带类型哈希。</summary>
        /// <param name="tag">类型标签。</param>
        /// <param name="bits">类型位模式或负载。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashTagged(UInt8 tag, UInt64 bits) noexcept
        {
            return Combine(Combine(0u, static_cast<UInt32>(tag)),
                           HashUInt64(bits));
        }
    };
}  // namespace ASL::Dynamic

#endif  // ASL_DYNAMIC_VARIANTHASHFAST_H
