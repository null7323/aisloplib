// ASL/Runtime/BitsetPackKernels.h
// 布尔数组位图打包内核
#ifndef ASL_RUNTIME_BITSETPACKKERNELS_H
#define ASL_RUNTIME_BITSETPACKKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>布尔数组位图打包内核内核。</summary>
    class BitsetPackKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitsetPackKernels() = delete;
        /// <summary>把布尔数组按低位优先打包为字节。</summary>
        /// <param name="flags">布尔数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出字节数组，长度至少 (count+7)/8。</param>
        /// <returns>无返回值。</returns>
        static void Pack(const bool* flags, SizeType count, UInt8* output) noexcept
        {
            const SizeType bytes = (count + 7) / 8;
            for (SizeType i = 0; i < bytes; ++i) { output[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (flags[i]) { output[i / 8] |= static_cast<UInt8>(1u << (i % 8)); }
            }
        }
        /// <summary>把位图还原为布尔数组。</summary>
        /// <param name="packed">输入字节数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="flags">输出布尔数组。</param>
        /// <returns>无返回值。</returns>
        static void Unpack(const UInt8* packed, SizeType count, bool* flags) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                flags[i] = (packed[i / 8] & static_cast<UInt8>(1u << (i % 8))) != 0u;
            }
        }
        /// <summary>统计打包位图中真值数量。</summary>
        /// <param name="packed">输入字节数组。</param>
        /// <param name="count">有效位数。</param>
        /// <returns>真值数量。</returns>
        [[nodiscard]] static SizeType CountTrue(const UInt8* packed, SizeType count) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (packed[i / 8] & static_cast<UInt8>(1u << (i % 8))) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_RUNTIME_BITSETPACKKERNELS_H
