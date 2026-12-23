// ASL/Runtime/BitfieldKernels.h
// 位域提取与插入内核
#ifndef ASL_RUNTIME_BITFIELDKERNELS_H
#define ASL_RUNTIME_BITFIELDKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>位域提取与插入内核工具。</summary>
    class BitfieldKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitfieldKernels() = delete;
        /// <summary>生成低 width 位全为 1 的掩码。</summary>
        /// <param name="width">位数（0-64）。</param>
        /// <returns>掩码。</returns>
        [[nodiscard]] static UInt64 Mask(UInt8 width) noexcept
        {
            if (width == 0) { return 0; }
            if (width >= 64) { return ~0ull; }
            return (1ull << width) - 1ull;
        }
        /// <summary>从 64 位值中提取位域。</summary>
        /// <param name="value">源值。</param>
        /// <param name="offset">起始位偏移。</param>
        /// <param name="width">位宽。</param>
        /// <returns>提取结果（右对齐）。</returns>
        [[nodiscard]] static UInt64 Extract(UInt64 value, UInt8 offset, UInt8 width) noexcept
        {
            if (offset >= 64 || width == 0) { return 0; }
            const UInt8 actual = (width > 64u - offset) ? static_cast<UInt8>(64u - offset) : width;
            return (value >> offset) & Mask(actual);
        }
        /// <summary>把位域插入 64 位值（覆盖对应位）。</summary>
        /// <param name="base">基础值。</param>
        /// <param name="field">待插入值。</param>
        /// <param name="offset">起始位偏移。</param>
        /// <param name="width">位宽。</param>
        /// <returns>插入后的值。</returns>
        [[nodiscard]] static UInt64 Insert(UInt64 base, UInt64 field, UInt8 offset, UInt8 width) noexcept
        {
            if (offset >= 64) { return base; }
            const UInt8 actual = (width > 64u - offset) ? static_cast<UInt8>(64u - offset) : width;
            if (actual == 0) { return base; }
            const UInt64 mask = Mask(actual) << offset;
            return (base & ~mask) | ((field & Mask(actual)) << offset);
        }
        /// <summary>把位域按符号扩展为 64 位有符号整数。</summary>
        /// <param name="value">位域值。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>符号扩展结果。</returns>
        [[nodiscard]] static Int64 SignExtend(UInt64 value, UInt8 bits) noexcept
        {
            if (bits == 0) { return 0; }
            if (bits >= 64) { return static_cast<Int64>(value); }
            const UInt64 mask = Mask(bits);
            UInt64 narrowed = value & mask;
            if ((narrowed & (1ull << (bits - 1))) != 0) { narrowed |= ~mask; }
            return static_cast<Int64>(narrowed);
        }
        /// <summary>按掩码合并两个值：掩码位取 b，其余取 a。</summary>
        /// <param name="a">基础值。</param>
        /// <param name="b">覆盖值。</param>
        /// <param name="mask">选择掩码。</param>
        /// <returns>合并结果。</returns>
        [[nodiscard]] static UInt64 Merge(UInt64 a, UInt64 b, UInt64 mask) noexcept
        {
            return (a & ~mask) | (b & mask);
        }
    };
}
#endif  // ASL_RUNTIME_BITFIELDKERNELS_H
