// ASL/Diagnostics/TallyKernels.h
// 定容键计数与 Top-K 统计内核
#ifndef ASL_DIAGNOSTICS_TALLYKERNELS_H
#define ASL_DIAGNOSTICS_TALLYKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>定容键计数与 Top-K 统计内核内核。</summary>
    class TallyKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TallyKernels() = delete;
        /// <summary>对指定桶计数加一。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="capacity">桶容量。</param>
        /// <param name="key">桶下标。</param>
        /// <returns>下标合法返回 true。</returns>
        static bool Record(UInt64* counts, SizeType capacity, UInt64 key)
        {
            if (key >= capacity) { return false; }
            ++counts[key];
            return true;
        }
        /// <summary>求所有桶计数之和。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="capacity">桶容量。</param>
        /// <returns>总计数。</returns>
        [[nodiscard]] static UInt64 Total(const UInt64* counts, SizeType capacity) noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < capacity; ++i) { total += counts[i]; }
            return total;
        }
        /// <summary>返回计数最大的桶下标（并列取靠前）。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="capacity">桶容量。</param>
        /// <returns>桶下标，空数组返回 0。</returns>
        [[nodiscard]] static SizeType TopKey(const UInt64* counts, SizeType capacity) noexcept
        {
            if (capacity == 0) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < capacity; ++i)
            {
                if (counts[i] > counts[best]) { best = i; }
            }
            return best;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_TALLYKERNELS_H
