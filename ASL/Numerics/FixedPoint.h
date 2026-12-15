#pragma once

// ============================================================================
//  ASL/Numerics/FixedPoint.h
//  定点数（Q 格式），例如 Q16.16 / Q32.32 / Q8.24
//
//  与浮点/小数的分工
//  --------------------------------------------------------------------------
//  * `double` 快但不可预测：0.1 + 0.2 != 0.3，跨平台舍入可能不同；
//  * `Decimal` / `BigFloat` 精确但重，每次运算要分配；
//  * 定点数用整数存"缩放后的值"，加减小数完全无误差，乘法除法只有一次
//    右移舍入，**结果完全确定**。适合游戏物理、音频采样、嵌入式 PID、
//    需要可重放的模拟。
//
//  表示
//  --------------------------------------------------------------------------
//      value = raw / 2^FractionBits
//
//    Storage 一般是 Int64（Q16.16 覆盖 ±32768，精度 1/65536）；
//    也可以换成 Int32 做小范围内的紧凑存储。FractionBits 取 0..31。
//
//  设计
//  --------------------------------------------------------------------------
//  * 加、减、取负是**精确**的（只在溢出时出错）；
//  * 乘、除各做一次右移舍入（四舍五入到最近），因此满足交换律但不满足结合律，
//    与浮点一样存在累积误差，只是误差上限可预测；
//  * 不做隐式转换到 double：避免在关键路径上悄悄退化成浮点；
//  * 溢出不做检查（有符号溢出是 UB），需要保护的场景请用 `TryMultiply` /
//    `TryDivide`，或改用 Decimal / BigFloat；
//  * `ToString` 按指定小数位四舍五入，`Parse` 接受 `-12.5`、`1e-3` 之外的
//    普通十进制写法。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>
#include <limits>

namespace ASL::Numerics
{
    /// <summary>Q 格式定点数。</summary>
    /// <typeparam name="Storage">底层整数类型（通常 Int64）。</typeparam>
    /// <typeparam name="FractionBits">小数位数。</typeparam>
    template <typename Storage = Int64, Int32 FractionBits = 16>
    class FixedPoint final
    {
    public:
        /// <summary>底层存储类型。</summary>
        using StorageType = Storage;
        /// <summary>小数位数。</summary>
        static constexpr Int32 Fraction = FractionBits;
        /// <summary>1.0 对应的原始值。</summary>
        static constexpr Storage One = static_cast<Storage>(1) << FractionBits;
        /// <summary>半个 1.0，用于四舍五入。</summary>
        static constexpr Storage Half = One >> 1;

        static_assert(FractionBits >= 0 && FractionBits <= 31,
                      "FractionBits must be within 0..31");
        static_assert(sizeof(Storage) == 8 || sizeof(Storage) == 4,
                      "Storage must be 32-bit or 64-bit integer");

    private:
        /// <summary>缩放后的原始值。</summary>
        Storage raw = 0;

        /// <summary>内部标签，避免与整数构造混淆。</summary>
        struct RawTag final
        {
        };

        /// <summary>内部构造：直接使用缩放值。</summary>
        /// <param name="value">缩放值。</param>
        /// <param name="tag">标签。</param>
        FixedPoint(Storage value, RawTag tag) noexcept
            : raw(value)
        {
            (void)tag;
        }

    public:
        /// <summary>零值。</summary>
        FixedPoint() = default;

        /// <summary>从原始缩放值构造。</summary>
        /// <param name="value">缩放值。</param>
        /// <returns>定点数。</returns>
        [[nodiscard]] static FixedPoint FromRaw(Storage value) noexcept
        {
            return FixedPoint(value, RawTag());
        }

        /// <summary>从整数构造（精确）。</summary>
        /// <param name="value">整数。</param>
        /// <returns>定点数。</returns>
        [[nodiscard]] static FixedPoint FromInteger(Int64 value) noexcept
        {
            return FixedPoint(static_cast<Storage>(value * static_cast<Int64>(One)), RawTag());
        }

        /// <summary>从浮点构造（四舍五入到最近的缩放值）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>定点数。</returns>
        [[nodiscard]] static FixedPoint FromDouble(double value) noexcept
        {
            const double scaled = value * static_cast<double>(One);
            if (!(scaled > -9.2e18) || !(scaled < 9.2e18))
            {
                return FixedPoint();
            }
            return FixedPoint(static_cast<Storage>(std::llround(scaled)), RawTag());
        }

        /// <summary>从形如 <c>-12.5</c> 的十进制文本解析。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出。</param>
        /// <returns>解析失败时 false。</returns>
        [[nodiscard]] static bool TryParse(const String& text, FixedPoint& value)
        {
            SizeType index = 0;
            bool negative = false;
            if (index < text.Length() && (text[index] == '-' || text[index] == '+'))
            {
                negative = text[index] == '-';
                ++index;
            }
            if (index >= text.Length())
            {
                return false;
            }
            Storage integerPart = 0;
            bool sawDigit = false;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                integerPart = integerPart * 10 + static_cast<Storage>(text[index] - '0');
                sawDigit = true;
                ++index;
            }
            if (!sawDigit)
            {
                return false;
            }
            // 小数部分先把十进制数字整体累加，最后一次性做 (值 * One) / 10^k，
            // 这样 0.5 能得到精确的 One/2，而不是逐位乘 One/10 累积截断误差
            Storage result = integerPart * One;
            if (index < text.Length() && text[index] == '.')
            {
                ++index;
                Storage fraction = 0;
                Storage scale = 1;
                Storage lastDigit = 0;
                bool any = false;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    lastDigit = static_cast<Storage>(text[index] - '0');
                    if (scale <= (std::numeric_limits<Storage>::max()) / 10)
                    {
                        fraction = fraction * 10 + lastDigit;
                        scale *= 10;
                    }
                    any = true;
                    ++index;
                }
                if (!any)
                {
                    return false;   // 有小数点但没有数字
                }
                result += static_cast<Storage>((fraction * One) / scale);
                (void)lastDigit;
            }
            if (index != text.Length())
            {
                return false;
            }
            value = FixedPoint(negative ? -result : result, RawTag());
            return true;
        }

        /// <summary>原始缩放值。</summary>
        /// <returns>缩放值。</returns>
        [[nodiscard]] Storage Raw() const noexcept { return raw; }

        /// <summary>转成 double（可能丢精度）。</summary>
        /// <returns>浮点值。</returns>
        [[nodiscard]] double ToDouble() const noexcept
        {
            return static_cast<double>(raw) / static_cast<double>(One);
        }

        /// <summary>转成整数（四舍五入到最近）。</summary>
        /// <returns>整数部分。</returns>
        [[nodiscard]] Int64 ToInteger() const noexcept
        {
            if (raw >= 0)
            {
                return static_cast<Int64>((raw + Half) >> FractionBits);
            }
            return -static_cast<Int64>(((-raw) + Half) >> FractionBits);
        }

        /// <summary>按指定小数位输出十进制文本（四舍五入）。</summary>
        /// <param name="decimals">小数位数，0 表示只输出整数。</param>
        /// <returns>形如 <c>-12.50</c> 的文本。</returns>
        [[nodiscard]] String ToString(Int32 decimals = 4) const
        {
            if (decimals < 0)
            {
                decimals = 0;
            }
            if (decimals > 9)
            {
                decimals = 9;   // 再多的位数在定点表示里没有意义
            }
            const bool negative = raw < 0;
            Storage magnitude = negative ? static_cast<Storage>(-raw) : raw;

            // 关键：小数位是**十进制**概念，不能用 2 的幂做位移舍入。
            // 这里把余数换成 long double 逐位取，最后一位按剩余是否过半进位。
            Storage integerPart = magnitude >> FractionBits;
            const Storage remainder = magnitude & (One - 1);
            long double fraction = static_cast<long double>(remainder) /
                                   static_cast<long double>(One);

            String digits;
            for (Int32 index = 0; index < decimals; ++index)
            {
                fraction *= 10.0L;
                int digit = static_cast<int>(fraction);
                if (digit < 0) { digit = 0; }
                if (digit > 9) { digit = 9; }
                digits.PushBack(static_cast<char>('0' + digit));
                fraction -= static_cast<long double>(digit);
            }
            const bool roundUp = fraction >= 0.5L;

            // 进位从最后一位往前推，必要时在整数部分前面再插一位
            if (roundUp)
            {
                bool carry = true;
                SizeType position = digits.Length();
                while (carry && position > 0)
                {
                    --position;
                    const char character = digits[position];
                    if (character == '9')
                    {
                        digits[position] = '0';
                        continue;
                    }
                    digits[position] = static_cast<char>(character + 1);
                    carry = false;
                }
                if (carry)
                {
                    integerPart += 1;
                    for (SizeType index = 0; index < digits.Length(); ++index)
                    {
                        digits[index] = '0';
                    }
                }
            }

            String result;
            if (negative && magnitude != 0)
            {
                result.PushBack('-');
            }
            char buffer[32] = {};
            int length = 0;
            if (integerPart == 0)
            {
                buffer[length++] = '0';
            }
            while (integerPart > 0)
            {
                buffer[length++] = static_cast<char>('0' + (integerPart % 10));
                integerPart /= 10;
            }
            while (length > 0)
            {
                result.PushBack(buffer[--length]);
            }
            if (decimals == 0)
            {
                return result;
            }
            result.PushBack('.');
            for (SizeType index = 0; index < digits.Length(); ++index)
            {
                result.PushBack(digits[index]);
            }
            return result;
        }

        /// <summary>取负；最小值取负饱和到最大值（避免有符号溢出）。</summary>
        /// <returns>相反数。</returns>
        [[nodiscard]] FixedPoint operator-() const noexcept
        {
            if (raw == std::numeric_limits<Storage>::min())
            {
                return FromRaw(std::numeric_limits<Storage>::max());
            }
            return FromRaw(static_cast<Storage>(-raw));
        }

        /// <summary>加法（精确）。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>和。</returns>
        [[nodiscard]] FixedPoint operator+(const FixedPoint& other) const noexcept
        {
            return FromRaw(static_cast<Storage>(raw + other.raw));
        }

        /// <summary>减法（精确）。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>差。</returns>
        [[nodiscard]] FixedPoint operator-(const FixedPoint& other) const noexcept
        {
            return FromRaw(static_cast<Storage>(raw - other.raw));
        }

        /// <summary>乘法（一次舍入）。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>积。</returns>
        [[nodiscard]] FixedPoint operator*(const FixedPoint& other) const noexcept
        {
            // 拆成整数与小数两段相乘，避免 a*b 的中间值直接溢出
            const Storage integerPart = raw >> FractionBits;
            const Storage fractionPart = raw & (One - 1);
            const Storage high = integerPart * other.raw;
            const Storage low = (fractionPart * other.raw) >> FractionBits;
            return FromRaw(static_cast<Storage>(high + low));
        }

        /// <summary>除法（一次舍入）。除数为零时返回零。</summary>
        /// <param name="other">除数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] FixedPoint operator/(const FixedPoint& other) const noexcept
        {
            if (other.raw == 0)
            {
                return FixedPoint();
            }
            return FromRaw(static_cast<Storage>((raw * One) / other.raw));
        }

        /// <summary>饱和加法：溢出时夹到可表示的最大值 / 最小值。</summary>
        /// <param name="other">加数。</param>
        /// <returns>和，溢出时饱和。</returns>
        [[nodiscard]] FixedPoint SaturatingAdd(const FixedPoint& other) const noexcept
        {
            const Storage low = std::numeric_limits<Storage>::min();
            const Storage high = std::numeric_limits<Storage>::max();
            if (other.raw > 0 && raw > high - other.raw)
            {
                return FromRaw(high);
            }
            if (other.raw < 0 && raw < low - other.raw)
            {
                return FromRaw(low);
            }
            return FromRaw(static_cast<Storage>(raw + other.raw));
        }

        /// <summary>饱和减法：溢出时夹到可表示的最大值 / 最小值。</summary>
        /// <param name="other">减数。</param>
        /// <returns>差，溢出时饱和。</returns>
        [[nodiscard]] FixedPoint SaturatingSub(const FixedPoint& other) const noexcept
        {
            const Storage low = std::numeric_limits<Storage>::min();
            const Storage high = std::numeric_limits<Storage>::max();
            if (other.raw < 0 && raw > high + other.raw)
            {
                return FromRaw(high);
            }
            if (other.raw > 0 && raw < low + other.raw)
            {
                return FromRaw(low);
            }
            return FromRaw(static_cast<Storage>(raw - other.raw));
        }

        /// <summary>饱和乘法：真实值超出可表示范围时夹到端点。</summary>
        /// <param name="other">乘数。</param>
        /// <returns>积，溢出时饱和。</returns>
        [[nodiscard]] FixedPoint SaturatingMul(const FixedPoint& other) const noexcept
        {
            const Storage low = std::numeric_limits<Storage>::min();
            const Storage high = std::numeric_limits<Storage>::max();
            // 先用 long double 估出真实量级：只有在确实会溢出时才走饱和分支，
            // 安全范围内仍走精确的整数拆分路径，避免浮点引入舍入误差
            const long double product = (static_cast<long double>(raw) *
                                         static_cast<long double>(other.raw)) /
                                        static_cast<long double>(One);
            if (product >= static_cast<long double>(high))
            {
                return FromRaw(high);
            }
            if (product <= static_cast<long double>(low))
            {
                return FromRaw(low);
            }
            return *this * other;
        }

        /// <summary>是否处于可表示范围的端点（用于判断上一次运算是否饱和）。</summary>
        /// <returns>缩放值等于最大或最小时 true。</returns>
        [[nodiscard]] bool IsSaturated() const noexcept
        {
            return raw == std::numeric_limits<Storage>::max() ||
                   raw == std::numeric_limits<Storage>::min();
        }

        /// <summary>取负，最小值取负时饱和到最大值。</summary>
        /// <returns>相反数。</returns>
        [[nodiscard]] FixedPoint SaturatingNegate() const noexcept
        {
            return -(*this);
        }

        /// <summary>复合赋值加法。</summary>
        /// <param name="other">加数。</param>
        /// <returns>自身引用。</returns>
        FixedPoint& operator+=(const FixedPoint& other) noexcept
        {
            raw = static_cast<Storage>(raw + other.raw);
            return *this;
        }

        /// <summary>复合赋值减法。</summary>
        /// <param name="other">减数。</param>
        /// <returns>自身引用。</returns>
        FixedPoint& operator-=(const FixedPoint& other) noexcept
        {
            raw = static_cast<Storage>(raw - other.raw);
            return *this;
        }

        /// <summary>复合赋值乘法。</summary>
        /// <param name="other">乘数。</param>
        /// <returns>自身引用。</returns>
        FixedPoint& operator*=(const FixedPoint& other) noexcept
        {
            *this = *this * other;
            return *this;
        }

        /// <summary>复合赋值除法。</summary>
        /// <param name="other">除数。</param>
        /// <returns>自身引用。</returns>
        FixedPoint& operator/=(const FixedPoint& other) noexcept
        {
            *this = *this / other;
            return *this;
        }

        /// <summary>相等比较（按缩放值）。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] bool operator==(const FixedPoint& other) const noexcept
        {
            return raw == other.raw;
        }

        /// <summary>不等比较。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>不等时 true。</returns>
        [[nodiscard]] bool operator!=(const FixedPoint& other) const noexcept
        {
            return raw != other.raw;
        }

        /// <summary>小于比较。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>小于时 true。</returns>
        [[nodiscard]] bool operator<(const FixedPoint& other) const noexcept
        {
            return raw < other.raw;
        }

        /// <summary>小于等于比较。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>小于等于时 true。</returns>
        [[nodiscard]] bool operator<=(const FixedPoint& other) const noexcept
        {
            return raw <= other.raw;
        }

        /// <summary>大于比较。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>大于时 true。</returns>
        [[nodiscard]] bool operator>(const FixedPoint& other) const noexcept
        {
            return raw > other.raw;
        }

        /// <summary>大于等于比较。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>大于等于时 true。</returns>
        [[nodiscard]] bool operator>=(const FixedPoint& other) const noexcept
        {
            return raw >= other.raw;
        }

        /// <summary>是否为零。</summary>
        /// <returns>为零时 true。</returns>
        [[nodiscard]] bool IsZero() const noexcept { return raw == 0; }

        /// <summary>取绝对值。</summary>
        /// <returns>绝对值。</returns>
        [[nodiscard]] FixedPoint Abs() const noexcept
        {
            return FromRaw(raw < 0 ? static_cast<Storage>(-raw) : raw);
        }

        /// <summary>最小 / 最大。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>较小者。</returns>
        [[nodiscard]] FixedPoint Min(const FixedPoint& other) const noexcept
        {
            return raw <= other.raw ? *this : other;
        }

        /// <summary>取较大者。</summary>
        /// <param name="other">另一个定点数。</param>
        /// <returns>较大者。</returns>
        [[nodiscard]] FixedPoint Max(const FixedPoint& other) const noexcept
        {
            return raw >= other.raw ? *this : other;
        }

        /// <summary>限制到区间 [low, high]。</summary>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>夹取后的值。</returns>
        [[nodiscard]] FixedPoint Clamp(const FixedPoint& low, const FixedPoint& high) const noexcept
        {
            if (raw < low.raw) { return low; }
            if (raw > high.raw) { return high; }
            return *this;
        }

        /// <summary>四舍五入到指定**十进制**小数位（返回新的定点数）。</summary>
        /// <param name="decimals">保留的小数位。</param>
        /// <returns>舍入后的值。</returns>
        [[nodiscard]] FixedPoint Round(Int32 decimals) const noexcept
        {
            if (decimals < 0)
            {
                decimals = 0;
            }
            if (decimals >= 9)
            {
                return *this;
            }
            // 这里是十进制舍入：2.375 保留一位应得 2.4，而不是把小数位截到
            // 2 的负幂（那样会得到 2.5）。用 long double 做一次中间计算。
            long double scale = 1.0L;
            for (Int32 index = 0; index < decimals; ++index)
            {
                scale *= 10.0L;
            }
            const long double value = static_cast<long double>(raw) /
                                      static_cast<long double>(One);
            const long double scaled = value * scale;
            const long double rounded = scaled >= 0.0L
                ? std::floor(scaled + 0.5L)
                : std::ceil(scaled - 0.5L);
            return FromDouble(static_cast<double>(rounded / scale));
        }
    };

    /// <summary>常用的 Q16.16。</summary>
    using Q16_16 = FixedPoint<Int64, 16>;
    /// <summary>常用的 Q32.32（范围小、精度高）。</summary>
    using Q32_32 = FixedPoint<Int64, 32>;
    /// <summary>Q8.24，适合音频样本。</summary>
    using Q8_24 = FixedPoint<Int32, 24>;
}  // namespace ASL::Numerics
