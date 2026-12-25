// ASL/Collections/BinarySearchBounds.h
// 二分查找边界（lower/upper bound）
#ifndef ASL_COLLECTIONS_BINARYSEARCHBOUNDS_H
#define ASL_COLLECTIONS_BINARYSEARCHBOUNDS_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>有序数组的边界二分查找。</summary>
    /// <remarks>
    /// 用"半开区间 + 无分支三目"的经典写法，循环内只有一次比较，
    /// 比"命中即返回"的版本更适合有大量重复键的数组。
    /// </remarks>
    class BinarySearchBounds final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchBounds() = delete;
        /// <summary>第一个不小于 value 的下标（下界）。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>下标（可能等于 count）。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>第一个大于 value 的下标（上界）。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>下标（可能等于 count）。</returns>
        [[nodiscard]] static SizeType UpperBound(const Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计 value 的出现次数。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int32* data, SizeType count,
                                                 Int32 value) noexcept
        {
            return UpperBound(data, count, value) - LowerBound(data, count, value);
        }
        /// <summary>判断 value 是否存在。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count, Int32 value) noexcept
        {
            const SizeType index = LowerBound(data, count, value);
            return index < count && data[index] == value;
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
#endif  // ASL_COLLECTIONS_BINARYSEARCHBOUNDS_H
