// ASL/Data/BucketStatsKernels.h
// 等宽分箱直方图与桶统计内核
#ifndef ASL_DATA_BUCKETSTATSKERNELS_H
#define ASL_DATA_BUCKETSTATSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>等宽分箱直方图与桶统计内核内核。</summary>
    class BucketStatsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BucketStatsKernels() = delete;
        /// <summary>按 [low,high) 等宽分箱统计。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="low">下界（含）。</param>
        /// <param name="high">上界（不含）。</param>
        /// <param name="counts">输出计数数组。</param>
        /// <param name="bins">桶数。</param>
        /// <returns>参数合法返回 true，越界值被忽略。</returns>
        static bool Histogram(const Int32* data, SizeType length, Int32 low, Int32 high, SizeType* counts, SizeType bins)
        {
            if (bins == 0 || high <= low) { return false; }
            for (SizeType i = 0; i < bins; ++i) { counts[i] = 0; }
            const Int64 span = static_cast<Int64>(high) - static_cast<Int64>(low);
            for (SizeType i = 0; i < length; ++i)
            {
                const Int64 offset = static_cast<Int64>(data[i]) - static_cast<Int64>(low);
                if (offset < 0 || offset >= span) { continue; }
                const SizeType bin = static_cast<SizeType>(offset * static_cast<Int64>(bins) / span);
                ++counts[bin];
            }
            return true;
        }
        /// <summary>返回计数最大的桶下标（并列取靠前）。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="bins">桶数。</param>
        /// <returns>桶下标，空数组返回 0。</returns>
        [[nodiscard]] static SizeType TopBucket(const SizeType* counts, SizeType bins) noexcept
        {
            if (bins == 0) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < bins; ++i)
            {
                if (counts[i] > counts[best]) { best = i; }
            }
            return best;
        }
        /// <summary>计算指定桶计数占全部样本的比例。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="bins">桶数。</param>
        /// <param name="bin">目标桶。</param>
        /// <returns>占比，总数或下标非法返回 0。</returns>
        [[nodiscard]] static double BucketMean(const SizeType* counts, SizeType bins, SizeType bin) noexcept
        {
            if (bin >= bins) { return 0.0; }
            SizeType total = 0;
            for (SizeType i = 0; i < bins; ++i) { total += counts[i]; }
            return (total == 0) ? 0.0 : static_cast<double>(counts[bin]) / static_cast<double>(total);
        }

        public:
        /// <summary>查表取 4 位值的十六进制小写字符。</summary>
        /// <param name="value">低 4 位有效的值。</param>
        /// <returns>对应十六进制字符。</returns>
        [[nodiscard]] static char LoHexDigit(UInt8 value) noexcept
        {
            static constexpr char kDigits[] = "0123456789abcdef"; return kDigits[value & 0x0Fu];
        }

        /// <summary>十六进制字符转 4 位值；非法字符返回 255。</summary>
        /// <param name="value">十六进制字符。</param>
        /// <returns>0 到 15 的值或 255。</returns>
        [[nodiscard]] static UInt8 FromHexDigit(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<UInt8>(value - '0'); }
            if (value >= 'a' && value <= 'f') { return static_cast<UInt8>(value - 'a' + 10); }
            if (value >= 'A' && value <= 'F') { return static_cast<UInt8>(value - 'A' + 10); }
            return 255u;
        }

        /// <summary>分支友好的十进制位数计算（按 10 的幂二分）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <returns>十进制位数，0 返回 1。</returns>
        [[nodiscard]] static SizeType DecimalDigits(UInt64 value) noexcept
        {
            if (value < 10ull) { return 1; }
            SizeType digits = 1;
            UInt64 threshold = 10ull;
            while (value >= threshold && threshold <= 10000000000000000000ull / 10ull)
            {
                ++digits;
                threshold *= 10ull;
            }
            return digits;
        }

        /// <summary>把无符号整数写成十进制字节序列（不写结尾空字符）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">缓冲区容量。</param>
        /// <returns>实际写入字符数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            const SizeType digits = DecimalDigits(value);
            if (digits > capacity) { return 0; }
            for (SizeType i = digits; i > 0; --i)
            {
                output[i - 1] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            }
            return digits;
        }

        /// <summary>解析十进制数字前缀，遇到非数字停止。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费的字符数。</returns>
        [[nodiscard]] static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            for (; index < length; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { break; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { break; }
                value = value * 10ull + digit;
            }
            return index;
        }

    };
}
#endif  // ASL_DATA_BUCKETSTATSKERNELS_H
