// ASL/Algorithms/PrefixHashKernels.h
// 异或前缀指纹与区间快速比对内核
#ifndef ASL_ALGORITHMS_PREFIXHASHKERNELS_H
#define ASL_ALGORITHMS_PREFIXHASHKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>异或前缀指纹与区间快速比对内核内核。</summary>
    class PrefixHashKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixHashKernels() = delete;
        /// <summary>计算单个整数的雪崩指纹。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>64 位指纹。</returns>
        [[nodiscard]] static UInt64 ValueHash(Int32 value) noexcept
        {
            UInt64 x = static_cast<UInt64>(static_cast<UInt32>(value)) + 0x9E3779B97F4A7C15ull;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            return x ^ (x >> 31);
        }
        /// <summary>构建异或前缀指纹表。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="prefix">输出前缀表，长度需为 length+1。</param>
        /// <returns>无返回值。</returns>
        static void Build(const Int32* data, SizeType length, UInt64* prefix) noexcept
        {
            prefix[0] = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                prefix[i + 1] = prefix[i] ^ ValueHash(data[i]);
            }
        }
        /// <summary>获取闭开区间 [left,right) 的指纹。</summary>
        /// <param name="prefix">前缀表。</param>
        /// <param name="left">起始下标。</param>
        /// <param name="right">结束下标。</param>
        /// <returns>区间指纹。</returns>
        [[nodiscard]] static UInt64 RangeHash(const UInt64* prefix, SizeType left, SizeType right) noexcept
        {
            return prefix[right] ^ prefix[left];
        }
        /// <summary>逐元素确认两个等长区间是否相等。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="left">第一段起点。</param>
        /// <param name="right">第一段终点（不含）。</param>
        /// <param name="other">第二段起点。</param>
        /// <returns>两段相等返回 true。</returns>
        [[nodiscard]] static bool EqualRanges(const Int32* data, SizeType left, SizeType right, SizeType other) noexcept
        {
            const SizeType count = right - left;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[left + i] != data[other + i]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXHASHKERNELS_H
