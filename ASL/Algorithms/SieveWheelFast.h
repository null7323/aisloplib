// ASL/Algorithms/SieveWheelFast.h
// 6k±1 轮式素数筛
#ifndef ASL_ALGORITHMS_SIEVEWHEELFAST_H
#define ASL_ALGORITHMS_SIEVEWHEELFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>6k±1 轮式素数筛。</summary>
    /// <remarks>
    /// 只为 6k+5 与 6k+7 两个候选位建表（其余整数必被 2 或 3 整除），
    /// 空间约为朴素筛的三分之一；标记从 p*p 起按 6p 的步长推进。
    /// </remarks>
    class SieveWheelFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SieveWheelFast() = delete;
        /// <summary>所需位图长度（字节数）。</summary>
        /// <param name="limit">筛上界。</param>
        /// <returns>位图字节数。</returns>
        [[nodiscard]] static SizeType SlotCount(UInt32 limit) noexcept
        {
            return static_cast<SizeType>(limit / 3) + 4;
        }
        /// <summary>筛出不超过 limit 的全部素数。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="flags">工作位图，长度不小于 SlotCount(limit)。</param>
        /// <returns>写入的素数个数（不超过 capacity）。</returns>
        static SizeType Primes(UInt32 limit, UInt32* output, SizeType capacity, Byte* flags)
        {
            if (output == nullptr || flags == nullptr) { return 0; }
            SizeType written = 0;
            if (limit >= 2)
            {
                if (written >= capacity) { return written; }
                output[written++] = 2;
            }
            if (limit >= 3)
            {
                if (written >= capacity) { return written; }
                output[written++] = 3;
            }
            if (limit < 5) { return written; }
            const SizeType slots = BuildSieve(limit, flags);
            for (SizeType slot = 0; slot < slots; ++slot)
            {
                if (flags[slot] == 0) { continue; }
                if (written >= capacity) { break; }
                output[written++] = ValueOf(slot);
            }
            return written;
        }
        /// <summary>统计不超过 limit 的素数个数。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <param name="flags">工作位图，长度不小于 SlotCount(limit)。</param>
        /// <returns>素数个数。</returns>
        static SizeType Count(UInt32 limit, Byte* flags)
        {
            if (flags == nullptr) { return 0; }
            SizeType total = 0;
            if (limit >= 2) { ++total; }
            if (limit >= 3) { ++total; }
            if (limit < 5) { return total; }
            const SizeType slots = BuildSieve(limit, flags);
            for (SizeType slot = 0; slot < slots; ++slot)
            {
                total += flags[slot] != 0 ? 1u : 0u;
            }
            return total;
        }
        /// <summary>判断是否为素数（复用调用方位图）。</summary>
        /// <param name="value">待判断的数。</param>
        /// <param name="flags">工作位图，长度不小于 SlotCount(value)。</param>
        /// <returns>是素数返回 true。</returns>
        static bool IsPrime(UInt32 value, Byte* flags)
        {
            if (flags == nullptr || value < 2) { return false; }
            if (value == 2 || value == 3) { return true; }
            if (value % 2 == 0 || value % 3 == 0) { return false; }
            const SizeType slots = BuildSieve(value, flags);
            const SizeType slot = SlotOf(value);
            return slot < slots && flags[slot] != 0;
        }
    private:
        /// <summary>构造位图，返回有效槽数。</summary>
        /// <param name="limit">筛上界。</param>
        /// <param name="flags">位图。</param>
        /// <returns>有效槽数。</returns>
        static SizeType BuildSieve(UInt32 limit, Byte* flags)
        {
            const SizeType slots = SlotCount(limit);
            for (SizeType i = 0; i < slots; ++i) { flags[i] = 1; }
            for (SizeType slot = 0; slot < slots; ++slot)
            {
                const UInt32 prime = ValueOf(slot);
                if (static_cast<UInt64>(prime) * prime > limit)
                {
                    return SlotsUpTo(limit);
                }
                if (flags[slot] == 0) { continue; }
                // 只需划掉不小于 p*p 的奇数倍数；只有与 6 互质的倍数才是候选位。
                const UInt64 step = static_cast<UInt64>(prime) * 2ull;
                for (UInt64 value = static_cast<UInt64>(prime) * prime; value <= limit; value += step)
                {
                    const UInt32 residue = static_cast<UInt32>(value % 6ull);
                    if (residue == 1u || residue == 5u)
                    {
                        flags[SlotOf(static_cast<UInt32>(value))] = 0;
                    }
                }
            }
            return SlotsUpTo(limit);
        }
        /// <summary>槽位对应的数值。</summary>
        /// <param name="slot">槽位下标。</param>
        /// <returns>数值（6k+5 或 6k+7）。</returns>
        [[nodiscard]] static UInt32 ValueOf(SizeType slot) noexcept
        {
            return static_cast<UInt32>(6 * (slot / 2) + ((slot % 2 == 0) ? 5 : 7));
        }
        /// <summary>候选值对应的槽位。</summary>
        /// <param name="value">候选值（必须与 6 互质且 >= 5）。</param>
        /// <returns>槽位下标。</returns>
        [[nodiscard]] static SizeType SlotOf(UInt32 value) noexcept
        {
            if (value % 6u == 5u) { return static_cast<SizeType>((value - 5) / 6) * 2; }
            return static_cast<SizeType>((value - 7) / 6) * 2 + 1;
        }
        /// <summary>不超过 limit 的槽数。</summary>
        /// <param name="limit">上界。</param>
        /// <returns>槽数。</returns>
        [[nodiscard]] static SizeType SlotsUpTo(UInt32 limit) noexcept
        {
            UInt32 last = limit;
            while (last >= 5 && last % 6u != 1u && last % 6u != 5u) { --last; }
            if (last < 5) { return 0; }
            return SlotOf(last) + 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_SIEVEWHEELFAST_H
