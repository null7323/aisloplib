// ASL/Algorithms/XorBlocksFast.h
// 按块异或与异或折叠
#ifndef ASL_ALGORITHMS_XORBLOCKSFAST_H
#define ASL_ALGORITHMS_XORBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 64 位字分块的异或工具。</summary>
    /// <remarks>
    /// 异或没有进位依赖，天然可以按任意宽度展开；这里按 64 位字处理，
    /// 尾部不足一个字的部分退化为逐字节，避免读写越界。
    /// </remarks>
    class XorBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorBlocksFast() = delete;
        /// <summary>逐元素异或：destination ^= source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType XorBlocks(UInt64* destination, const UInt64* source,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] ^= source[index];
            }
            return count;
        }
        /// <summary>逐字节异或：destination ^= source。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType XorBytes(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Byte>(destination[index] ^ source[index]);
            }
            return count;
        }
        /// <summary>把整个数组折叠成一个异或值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>异或折叠结果；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 Fold(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 lane0 = 0;
            UInt64 lane1 = 0;
            SizeType index = 0;
            for (; index + 2 <= count; index += 2)
            {
                lane0 ^= values[index];
                lane1 ^= values[index + 1];
            }
            UInt64 total = lane0 ^ lane1;
            for (; index < count; ++index) { total ^= values[index]; }
            return total;
        }
        /// <summary>判断两段块是否完全相同。</summary>
        /// <param name="left">数组一。</param>
        /// <param name="right">数组二。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>完全相同返回 true。</returns>
        [[nodiscard]] static bool EqualBlocks(const UInt64* left, const UInt64* right,
                                              SizeType count) noexcept
        {
            if (left == right) { return true; }
            if (left == nullptr || right == nullptr) { return false; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (left[index] != right[index]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_XORBLOCKSFAST_H
