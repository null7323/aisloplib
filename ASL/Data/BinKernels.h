// ASL/Data/BinKernels.h
// 等宽分箱统计内核
#ifndef ASL_DATA_BINKERNELS_H
#define ASL_DATA_BINKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>等宽分箱统计内核工具。</summary>
    class BinKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinKernels() = delete;
        /// <summary>计算值所在的等宽桶下标。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="minimum">区间下界（含）。</param>
        /// <param name="maximum">区间上界（含）。</param>
        /// <param name="bins">桶数量。</param>
        /// <returns>桶下标；越界或参数非法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType EqualWidthBinIndex(Int32 value, Int32 minimum,
                                                           Int32 maximum, SizeType bins) noexcept
        {
            if (bins == 0 || maximum < minimum || value < minimum || value > maximum)
            {
                return InvalidIndex;
            }
            const UInt64 span = static_cast<UInt64>(maximum) - static_cast<UInt64>(minimum) + 1u;
            const UInt64 offset = static_cast<UInt64>(value) - static_cast<UInt64>(minimum);
            SizeType bucket = static_cast<SizeType>(offset * bins / span);
            return bucket >= bins ? bins - 1 : bucket;
        }
        /// <summary>按等宽桶统计频数（越界值忽略）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minimum">区间下界。</param>
        /// <param name="maximum">区间上界。</param>
        /// <param name="bins">桶数量。</param>
        /// <param name="output">输出缓冲，长度至少 bins（先清零）。</param>
        /// <returns>落入区间内的元素个数。</returns>
        static SizeType Histogram(const Int32* data, SizeType count, Int32 minimum, Int32 maximum,
                                  SizeType bins, SizeType* output) noexcept
        {
            if (output == nullptr || bins == 0 || maximum < minimum) { return 0; }
            for (SizeType i = 0; i < bins; ++i) { output[i] = 0; }
            if (data == nullptr) { return 0; }
            SizeType inside = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType bucket = EqualWidthBinIndex(data[i], minimum, maximum, bins);
                if (bucket != InvalidIndex) { ++output[bucket]; ++inside; }
            }
            return inside;
        }
        /// <summary>计算包含式前缀累计频数。</summary>
        /// <param name="counts">桶计数。</param>
        /// <param name="bins">桶数量。</param>
        /// <param name="output">输出前缀数组。</param>
        /// <returns>输出桶数量。</returns>
        static SizeType Cumulative(const SizeType* counts, SizeType bins, SizeType* output) noexcept
        {
            if (counts == nullptr || output == nullptr) { return 0; }
            SizeType running = 0;
            for (SizeType i = 0; i < bins; ++i)
            {
                running += counts[i];
                output[i] = running;
            }
            return bins;
        }
        /// <summary>找出计数最大的桶（并列取最小下标）。</summary>
        /// <param name="counts">桶计数。</param>
        /// <param name="bins">桶数量。</param>
        /// <param name="index">输出桶下标。</param>
        /// <returns>存在非零计数返回 true。</returns>
        [[nodiscard]] static bool MostPopulated(const SizeType* counts, SizeType bins,
                                                  SizeType& index) noexcept
        {
            if (counts == nullptr || bins == 0) { return false; }
            SizeType best = 0, chosen = 0;
            bool found = false;
            for (SizeType i = 0; i < bins; ++i)
            {
                if (counts[i] > best) { best = counts[i]; chosen = i; found = true; }
            }
            if (found) { index = chosen; }
            return found;
        }
        /// <summary>清零桶计数数组。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="bins">桶数量。</param>
        /// <returns>清零元素个数。</returns>
        static SizeType ZeroBins(SizeType* counts, SizeType bins) noexcept
        {
            if (counts == nullptr) { return 0; }
            for (SizeType i = 0; i < bins; ++i) { counts[i] = 0; }
            return bins;
        }

        public:
        /// <summary>无分支最小值（算术选择，适合不可预测数据）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较小者。</returns>
        [[nodiscard]] static Int32 BlMin(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return right + (d & (d >> 31));
        }

        /// <summary>无分支最大值（算术选择）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较大者。</returns>
        [[nodiscard]] static Int32 BlMax(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return left - (d & (d >> 31));
        }

        /// <summary>无分支区间钳位（lower 不大于 upper）。</summary>
        /// <param name="value">待钳位值。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>钳位结果。</returns>
        [[nodiscard]] static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
        {
            return BlMin(BlMax(value, lower), upper);
        }

        /// <summary>无分支绝对值（INT32_MIN 按位返回其本身）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int32 BlAbs(Int32 value) noexcept
        {
            const Int32 mask = value >> 31; return (value ^ mask) - mask;
        }

        /// <summary>无分支符号函数：负数 -1，零 0，正数 1。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>符号值。</returns>
        [[nodiscard]] static Int32 BlSign(Int32 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

    };
}
#endif  // ASL_DATA_BINKERNELS_H
