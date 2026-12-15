#pragma once

// ============================================================================
//  ASL/Text/StringFormat.h
//  复合格式化 —— 对应 System.String.Format / StringBuilder.AppendFormat
//
//  为什么单独一个头
//  --------------------------------------------------------------------------
//  * 本文件定义 BasicString::Format 与 BasicStringBuilder::AppendFormat 的
//    类外实现，占位符写错时要抛 Runtime::FormatException；
//  * 而 Runtime/Exceptions.h 反过来包含 String.h（异常对象持有 String 消息），
//    所以 String.h 里不能包含异常头——把实现放在这里，分层才不会成环；
//  * ASL/Text/Text.h 与 ASL/ASL.h 都会包含本头，正常使用感知不到它的存在。
//
//  支持的语法（与 .NET 一致）
//  --------------------------------------------------------------------------
//      {index[,alignment][:spec]}
//      {{  }}                    —— 大括号转义
//
//  spec 支持的格式字符（InvariantCulture 口径）：
//      D / d    十进制，可带最小位数：D6 → 000042
//      X / x    十六进制，负数按类型位宽取补码：(-255).ToString("X") → FFFFFF01
//      F / f    定点，默认 2 位小数；整数的精度**只**是小数位数（(12).ToString("F4")
//               → 12.0000，不是 0012.0000）
//      N / n    定点 + 千位分隔，默认 2 位小数
//      E / e    科学计数，默认 6 位小数，P+1 位有效数字，指数 3 位（1.234500E+003）
//      G / g    常规：无精度时最短往返；有精度时按有效位数决定定点还是科学
//      P / p    百分比：精确乘 100（十进制移位，不经过 double）后按 N 输出并追加 " %"
//      R / r    同无格式（往返）
//
//  两条容易踩的 .NET 口径
//  --------------------------------------------------------------------------
//  * **舍入方向不统一**：整数格式是"半值远离零"（1250.ToString("G2") → 1.3E+03），
//    浮点格式是"半偶"（2.5.ToString("G1") → 2）。这里整数走 RoundDigitsHalfUp，
//    浮点交给 std::to_chars（它本身是正确舍入的）。
//  * **定点/科学的阈值**：默认格式不是"哪种写法更短就用哪个"（to_chars 的 general
//    是这么选的），而是按数量级判断 —— 指数在 [-4, max_digits10) 内用定点，
//    否则科学计数法。所以 double 的 1e16 是 10000000000000000，float 的 1e9 却是 1E+09。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 只覆盖 InvariantCulture：不处理区域设置的小数点 / 分组符 / 货币符号；
//  * 自定义格式串（如 "yyyy-MM-dd"、"0.00"）暂不支持，遇到未知格式字符时按
//    F 处理（不抛异常），以保证向前兼容。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 浮点位模式→文本一律走 std::to_chars：它是"最短往返"算法，与 .NET Core 3.0
//    起的 double.ToString() 口径一致（0.1+0.2 这类值不会打印出 0.30000000000000004
//    之外的多余数字），而且不需要 locale；
//  * 整数按位宽取无符号幅度（避免 INT64_MIN 取负溢出）；
//  * 所有拼接都直接写进调用方的 builder，不产生中间 String；
//  * 真值表由 tests/NumberFormatOracle.cs 生成（.NET 10 的 ToString），
//    1861 条用例覆盖整数/浮点 × 全部格式字符 × 精度与边界值。
// ============================================================================

#include "../String.h"
#include "../Runtime/Exceptions.h"

#include <charconv>
#include <cmath>
#include <cstring>
#include <limits>
#include <system_error>
#include <tuple>
#include <type_traits>

namespace ASL
{
    namespace FormatDetail
    {
        /// <summary>一个数值格式说明符：格式字符 + 精度。</summary>
        struct NumericSpec
        {
            /// <summary>字段 <c>code</c>：保存所属类型的状态。</summary>
            char code = '\0';        ///< 格式字符（D/X/F/N/E/G/P），0 表示未指定
            /// <summary>字段 <c>precision</c>：保存所属类型的状态。</summary>
            int precision = -1;      ///< 小数位 / 最少位数，-1 表示未指定
        };

        /// <summary>单个参数在占位符里携带的全部信息。</summary>
        struct Slot
        {
            /// <summary>字段 <c>hasAlignment</c>：保存所属类型的状态。</summary>
            bool hasAlignment = false;
            /// <summary>字段 <c>alignment</c>：保存所属类型的状态。</summary>
            int alignment = 0;       ///< 正数右对齐、负数左对齐（与 .NET 一致）
            /// <summary>字段 <c>numeric</c>：保存所属类型的状态。</summary>
            NumericSpec numeric;
        };

        /// <summary>判断是否是 ASCII 数字（不用 &lt;cctype&gt;，避免 locale 依赖）。</summary>
        inline bool IsAsciiDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        /// <summary>把一段 ASCII 追加到构建器（字符类型可能不是 char）。</summary>
        /// <remarks>
        /// CharT 就是 char 时直接整段追加（一次容量检查 + memcpy）；
        /// 只有宽字符才需要逐元素转换。
        /// </remarks>
        template <typename CharT, typename Traits>
        inline void AppendAscii(BasicStringBuilder<CharT, Traits>& builder, const char* text, SizeType length)
        {
            if constexpr (std::is_same_v<CharT, char>)
            {
                if (length != 0)
                {
                    builder.Append(text, length);
                }
            }
            else
            {
                CharT chunk[64];
                while (length > 0)
                {
                    const SizeType take = (length < 64) ? length : 64;
                    for (SizeType i = 0; i < take; ++i)
                    {
                        chunk[i] = static_cast<CharT>(static_cast<unsigned char>(text[i]));
                    }
                    builder.Append(chunk, take);
                    text += take;
                    length -= take;
                }
            }
        }

        /// <summary>
        /// 追加 count 个相同 ASCII 字符。
        ///
        /// 逐字符 <c>Append</c> 每次都要做一次容量检查与分支；这里先铺一块
        /// 32 字符的模板，再整段 <c>Append</c>，对齐填充与补零都走这条路径。
        /// </summary>
        template <typename CharT, typename Traits>
        inline void AppendAsciiRepeated(BasicStringBuilder<CharT, Traits>& builder, char value, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            CharT chunk[32];
            for (SizeType i = 0; i < 32; ++i)
            {
                chunk[i] = static_cast<CharT>(value);
            }
            while (count > 0)
            {
                const SizeType take = (count < 32) ? count : 32;
                builder.Append(chunk, take);
                count -= take;
            }
        }

        /// <summary>把无符号整数按指定进制追加，可选补零到最少位数。</summary>
        template <typename CharT, typename Traits>
        inline void AppendUnsigned(BasicStringBuilder<CharT, Traits>& builder, UInt64 value,
                                   unsigned radix, bool upperCase, int minDigits)
        {
            if (radix == 10)
            {
                // 十进制是绝对热点：直接交给 to_chars，省掉 %/÷ 循环与反转。
                char text[24];
                const auto result = std::to_chars(text, text + sizeof(text), value);
                const SizeType count = static_cast<SizeType>(result.ptr - text);
                if (minDigits > 0 && static_cast<SizeType>(minDigits) > count)
                {
                    AppendAsciiRepeated(builder, '0',
                                        static_cast<SizeType>(minDigits) - count);
                }
                AppendAscii(builder, text, count);
                return;
            }
            const char* alphabet = upperCase ? "0123456789ABCDEF" : "0123456789abcdef";
            char digits[72];
            SizeType count = 0;
            do
            {
                digits[count++] = alphabet[value % radix];
                value /= radix;
            } while (value != 0);
            while (static_cast<int>(count) < minDigits)
            {
                digits[count++] = '0';
            }
            // 反转成正常顺序后整段追加：一次容量检查 + 一次 memcpy，
            // 比"每位数一次 Append"少 count-1 次分支
            for (SizeType left = 0, right = count - 1; left < right; ++left, --right)
            {
                const char temporary = digits[left];
                digits[left] = digits[right];
                digits[right] = temporary;
            }
            AppendAscii(builder, digits, count);
        }

        /// <summary>
        /// 追加一段可能含指数的 ASCII 数字，并把指数改写成 .NET 的样子：
        /// 大写 E、指数至少 minExponentDigits 位（to_chars 只保证 2 位）。
        /// </summary>
        template <typename CharT, typename Traits>
        inline void AppendWithExponent(BasicStringBuilder<CharT, Traits>& builder, const char* text,
                                       SizeType length, bool upperCase, int minExponentDigits)
        {
            SizeType exponentAt = InvalidIndex;
            for (SizeType i = 0; i < length; ++i)
            {
                if (text[i] == 'e' || text[i] == 'E')
                {
                    exponentAt = i;
                    break;
                }
            }
            if (exponentAt == InvalidIndex)
            {
                AppendAscii(builder, text, length);
                return;
            }
            AppendAscii(builder, text, exponentAt);
            builder.Append(static_cast<CharT>(upperCase ? 'E' : 'e'));
            builder.Append(static_cast<CharT>(text[exponentAt + 1]));
            const SizeType digitsAt = exponentAt + 2;
            const SizeType digitCount = length - digitsAt;
            for (int i = static_cast<int>(digitCount); i < minExponentDigits; ++i)
            {
                builder.Append(static_cast<CharT>('0'));
            }
            AppendAscii(builder, text + digitsAt, digitCount);
        }

        /// <summary>追加定点数字并在整数部分插入千位分隔（N / P 共用）。</summary>
        template <typename CharT, typename Traits>
        inline void AppendGroupedFixed(BasicStringBuilder<CharT, Traits>& builder, const char* text,
                                       SizeType length)
        {
            SizeType cursor = 0;
            if (cursor < length && (text[cursor] == '-' || text[cursor] == '+'))
            {
                builder.Append(static_cast<CharT>(text[cursor]));
                ++cursor;
            }
            SizeType pointAt = InvalidIndex;
            for (SizeType i = cursor; i < length; ++i)
            {
                if (text[i] == '.')
                {
                    pointAt = i;
                    break;
                }
            }
            const SizeType integerEnd = (pointAt == InvalidIndex) ? length : pointAt;
            const SizeType integerCount = integerEnd - cursor;
            for (SizeType i = 0; i < integerCount; ++i)
            {
                builder.Append(static_cast<CharT>(text[cursor + i]));
                const SizeType remaining = integerCount - i;
                if (remaining > 1 && ((remaining - 1) % 3) == 0)
                {
                    builder.Append(static_cast<CharT>(','));
                }
            }
            if (pointAt != InvalidIndex)
            {
                AppendAscii(builder, text + pointAt, length - pointAt);
            }
        }

        // --------------------------------------------------------------------
        //  数字串 ↔ 文本的公共渲染器
        //    .NET 的整数格式化与浮点格式化规则并不相同（舍入方向、定点/科学的
        //    阈值、尾随零的处理），所以这里只提供"数字串 + 小数点位置"这一层的
        //    原语，两种口径各自调用它们拼出自己的语义。
        // --------------------------------------------------------------------

        /// <summary>无符号整数 → 十进制数字串（无符号、无补零），返回位数。</summary>
        inline SizeType DecimalDigits(UInt64 value, char* digits) noexcept
        {
            // to_chars 内部使用分块倒数与查表，比 %10 + 反转更快；
            // 输出仍是纯十进制数字，调用方的后续排版逻辑不变。
            const auto result = std::to_chars(digits, digits + 24, value);
            return static_cast<SizeType>(result.ptr - digits);
        }

        /// <summary>
        /// 定点渲染：<paramref name="digits"/> 的小数点位于第
        /// <paramref name="pointPos"/> 位数字之后（&lt;=0 表示前导零、&gt;=count 表示尾部补零）。
        /// 写出含符号的文本，返回长度。
        /// </summary>
        inline SizeType RenderFixed(char* out, bool negative, const char* digits,
                                    SizeType count, int pointPos) noexcept
        {
            SizeType written = 0;
            if (negative)
            {
                out[written++] = '-';
            }
            if (pointPos <= 0)
            {
                out[written++] = '0';
                out[written++] = '.';
                for (int i = 0; i < -pointPos; ++i)
                {
                    out[written++] = '0';
                }
                for (SizeType i = 0; i < count; ++i)
                {
                    out[written++] = digits[i];
                }
                return written;
            }
            const SizeType integerCount = static_cast<SizeType>(pointPos);
            if (integerCount >= count)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    out[written++] = digits[i];
                }
                for (SizeType i = count; i < integerCount; ++i)
                {
                    out[written++] = '0';
                }
                return written;
            }
            for (SizeType i = 0; i < integerCount; ++i)
            {
                out[written++] = digits[i];
            }
            out[written++] = '.';
            for (SizeType i = integerCount; i < count; ++i)
            {
                out[written++] = digits[i];
            }
            return written;
        }

        /// <summary>
        /// 科学计数法渲染：<c>[-]d[.ddd]E±ddd</c>，指数至少
        /// <paramref name="minExponentDigits"/> 位（.NET 的 E 是 3 位、G/默认是 2 位）。
        /// </summary>
        inline SizeType RenderScientific(char* out, bool negative, const char* digits, SizeType count,
                                         int exponent, bool upperCase, int minExponentDigits) noexcept
        {
            SizeType written = 0;
            if (negative)
            {
                out[written++] = '-';
            }
            out[written++] = digits[0];
            if (count > 1)
            {
                out[written++] = '.';
                for (SizeType i = 1; i < count; ++i)
                {
                    out[written++] = digits[i];
                }
            }
            out[written++] = upperCase ? 'E' : 'e';
            out[written++] = (exponent < 0) ? '-' : '+';
            char magnitude[8];
            SizeType magnitudeCount = 0;
            unsigned value = static_cast<unsigned>(exponent < 0 ? -exponent : exponent);
            do
            {
                magnitude[magnitudeCount++] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            } while (value != 0);
            for (int i = static_cast<int>(magnitudeCount); i < minExponentDigits; ++i)
            {
                out[written++] = '0';
            }
            for (SizeType i = magnitudeCount; i > 0; --i)
            {
                out[written++] = magnitude[i - 1];
            }
            return written;
        }

        /// <summary>
        /// 四舍五入到 <paramref name="significant"/> 位有效数字，**半值远离零**。
        /// 这是 .NET 整数格式的舍入方向；浮点走 <c>std::to_chars</c> 的半偶舍入，
        /// 两者确实不同（1250.ToString("G2") 是 1.3E+03，2.5.ToString("G1") 是 2）。
        /// </summary>
        /// <returns>是否因为全是 9 而进位多出一位（调用方需把指数加 1）。</returns>
        inline bool RoundDigitsHalfUp(char* digits, SizeType& count, SizeType significant) noexcept
        {
            if (significant == 0 || count <= significant)
            {
                return false;
            }
            const bool roundUp = digits[significant] >= '5';
            count = significant;
            if (!roundUp)
            {
                return false;
            }
            SizeType index = count;
            while (index > 0)
            {
                --index;
                if (digits[index] != '9')
                {
                    ++digits[index];
                    return false;
                }
                digits[index] = '0';
            }
            // 每一位都是 9：结果变成 1 后面跟 count 个 0，位数 +1
            digits[0] = '1';
            for (SizeType i = 1; i <= count; ++i)
            {
                digits[i] = '0';
            }
            ++count;
            return true;
        }

        /// <summary>去掉数字串尾部的 0（至少保留一位）。</summary>
        inline void StripTrailingZeros(const char* digits, SizeType& count) noexcept
        {
            while (count > 1 && digits[count - 1] == '0')
            {
                --count;
            }
        }

        /// <summary>
        /// 把定点文本的小数点向右移 <paramref name="places"/> 位（就地，长度不变）。
        /// P 格式的 ×100 靠它完成：<c>value * 100.0</c> 会二次舍入，1e307 以上还会溢出成 inf。
        /// </summary>
        inline void ShiftDecimalPointRight(char* text, SizeType length, SizeType places) noexcept
        {
            SizeType pointAt = InvalidIndex;
            for (SizeType i = 0; i < length; ++i)
            {
                if (text[i] == '.')
                {
                    pointAt = i;
                    break;
                }
            }
            if (pointAt == InvalidIndex || places == 0 || length - pointAt - 1 < places)
            {
                return;
            }
            // 抽掉小数点，再插到 places 位之后：中间的数字整体左移一位
            for (SizeType i = pointAt; i + 1 < length; ++i)
            {
                text[i] = text[i + 1];
            }
            const SizeType newPoint = pointAt + places;
            for (SizeType i = length - 1; i > newPoint; --i)
            {
                text[i] = text[i - 1];
            }
            text[newPoint] = '.';
        }

        /// <summary>去掉定点文本整数部分的前导 0（至少保留一位），返回新长度。</summary>
        inline SizeType NormalizeFixedText(char* text, SizeType length) noexcept
        {
            SizeType start = 0;
            if (start < length && (text[start] == '-' || text[start] == '+'))
            {
                ++start;
            }
            SizeType integerEnd = length;
            for (SizeType i = start; i < length; ++i)
            {
                if (text[i] == '.')
                {
                    integerEnd = i;
                    break;
                }
            }
            SizeType first = start;
            while (first + 1 < integerEnd && text[first] == '0')
            {
                ++first;
            }
            if (first == start)
            {
                return length;
            }
            SizeType written = start;
            for (SizeType i = first; i < length; ++i)
            {
                text[written++] = text[i];
            }
            return written;
        }

        /// <summary>
        /// 定点渲染到 <paramref name="buffer"/>，返回长度。
        ///
        /// <c>std::to_chars</c> 的定点形式会把数值整段铺开：double 最多 309 位整数 +
        /// 100 位小数，512 字节够用；但 long double（x86 80 位扩展精度）的指数能到
        /// 4932，缓冲区装不下。这种情况下**退化成科学计数法**——格式不同，但绝不越界写。
        /// </summary>
        template <typename Float>
        inline SizeType RenderFixedSafe(char* buffer, SizeType capacity, Float value, int precision,
                                        bool& usedScientific) noexcept
        {
            const auto result = std::to_chars(buffer, buffer + capacity, value,
                                              std::chars_format::fixed, precision);
            usedScientific = (result.ec != std::errc());
            if (usedScientific)
            {
                const auto fallback = std::to_chars(buffer, buffer + capacity, value,
                                                    std::chars_format::scientific);
                return static_cast<SizeType>(fallback.ptr - buffer);
            }
            return static_cast<SizeType>(result.ptr - buffer);
        }

        /// <summary>整数格式化（D / X / N / F / E / G / P 与默认）。</summary>
        template <typename CharT, typename Traits, typename Integer>
        inline void AppendInteger(BasicStringBuilder<CharT, Traits>& builder, Integer value,
                                  const NumericSpec& spec)
        {
            using Unsigned = std::make_unsigned_t<Integer>;
            const char code = (spec.code == 'd') ? 'D' : (spec.code == 'x' ? 'X' : spec.code);

            if (code == 'X')
            {
                // 负数按"该类型位宽"的补码输出：(-255).ToString("X") == "FFFFFF01"；
                // 大小写由原始格式字符决定（x 是小写）
                const Unsigned bits = static_cast<Unsigned>(value);
                AppendUnsigned(builder, static_cast<UInt64>(bits), 16, spec.code != 'x',
                               spec.precision < 0 ? 0 : spec.precision);
                return;
            }

            const bool negative = (value < 0);
            const Unsigned magnitude = negative
                ? static_cast<Unsigned>(Unsigned(0) - static_cast<Unsigned>(value))
                : static_cast<Unsigned>(value);

            // D 与默认：纯十进制，D 补零到 precision 位
            if (code == '\0' || code == 'D')
            {
                if (negative)
                {
                    builder.Append(static_cast<CharT>('-'));
                }
                AppendUnsigned(builder, static_cast<UInt64>(magnitude), 10, false,
                               spec.precision < 0 ? 0 : spec.precision);
                return;
            }

            char digits[128];
            SizeType count = DecimalDigits(static_cast<UInt64>(magnitude), digits);
            const bool isZero = (count == 1 && digits[0] == '0');
            const int exponent = static_cast<int>(count) - 1;

            // E / e：P+1 位有效数字的科学计数法，缺位补零（10.5 的 "E3" 是 1.050E+001）
            if (code == 'E' || code == 'e')
            {
                const SizeType significant =
                    static_cast<SizeType>((spec.precision < 0 ? 6 : spec.precision) + 1);
                int scaledExponent = exponent;
                if (RoundDigitsHalfUp(digits, count, significant))
                {
                    // 全 9 进位后多出的是一位尾随 0（999..9 → 1000..0），
                    // E 会补零到 significant 位，这里先截掉它
                    ++scaledExponent;
                    if (count > significant)
                    {
                        count = significant;
                    }
                }
                while (count < significant)
                {
                    digits[count++] = '0';
                }
                char text[192];
                const SizeType written = RenderScientific(text, negative, digits, count,
                                                          scaledExponent, code == 'E', 3);
                AppendAscii(builder, text, written);
                return;
            }

            // G / g：按有效位数；指数超出范围才用科学计数法
            if (code == 'G' || code == 'g')
            {
                if (spec.precision <= 0)
                {
                    // 无有效位数限制：整数本身就是最短往返形式
                    if (negative)
                    {
                        builder.Append(static_cast<CharT>('-'));
                    }
                    AppendAscii(builder, digits, count);
                    return;
                }
                const SizeType significant = static_cast<SizeType>(spec.precision);
                int scaledExponent = exponent;
                if (RoundDigitsHalfUp(digits, count, significant))
                {
                    ++scaledExponent;
                }
                StripTrailingZeros(digits, count);
                char text[192];
                SizeType written = 0;
                if (scaledExponent < static_cast<int>(significant))
                {
                    written = RenderFixed(text, negative, digits, count, scaledExponent + 1);
                }
                else
                {
                    written = RenderScientific(text, negative, digits, count, scaledExponent,
                                               code == 'G', 2);
                }
                AppendAscii(builder, text, written);
                return;
            }

            // F / N / P（以及未知格式字符：按 F 处理，与浮点路径一致）
            int pointPos = static_cast<int>(count);
            if (code == 'P' || code == 'p')
            {
                // ×100 在十进制上做：直接补两位整数位，零保持零
                if (!isZero)
                {
                    pointPos += 2;
                }
            }
            const int fraction = (spec.precision < 0) ? 2 : spec.precision;
            char text[192];
            SizeType written = RenderFixed(text, negative, digits, count, pointPos);
            if (fraction > 0)
            {
                text[written++] = '.';
                for (int i = 0; i < fraction; ++i)
                {
                    text[written++] = '0';
                }
            }
            if (code == 'N' || code == 'n' || code == 'P' || code == 'p')
            {
                AppendGroupedFixed(builder, text, written);
            }
            else
            {
                AppendAscii(builder, text, written);
            }
            if (code == 'P' || code == 'p')
            {
                AppendAscii(builder, " %", 2);
            }
        }

        /// <summary>浮点格式化（F / N / E / G / P / R 与最短往返默认）。</summary>
        template <typename CharT, typename Traits, typename Float>
        inline void AppendFloating(BasicStringBuilder<CharT, Traits>& builder, Float value,
                                   const NumericSpec& spec)
        {
            if (std::isnan(value))
            {
                AppendAscii(builder, "NaN", 3);
                return;
            }
            if (std::isinf(value))
            {
                if (value < 0)
                {
                    AppendAscii(builder, "-Infinity", 9);
                }
                else
                {
                    AppendAscii(builder, "Infinity", 8);
                }
                return;
            }

            char buffer[512];
            const char code = spec.code;

            // 默认 / R / G(无精度)：最短往返数字，再按 .NET 的阈值选定点或科学。
            // 不能直接采信 to_chars 的 general 形式——它按"哪种更短"选，
            // 而 .NET 是按数量级选（1e14 是 100000000000000，1e17 才是 1E+17）。
            if (code == '\0' || code == 'R' || code == 'r' ||
                ((code == 'G' || code == 'g') && spec.precision <= 0))
            {
                const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value,
                                                  std::chars_format::scientific);
                const SizeType rawLength = static_cast<SizeType>(result.ptr - buffer);

                char digits[32];
                SizeType count = 0;
                SizeType cursor = 0;
                bool negative = false;
                if (cursor < rawLength && buffer[cursor] == '-')
                {
                    negative = true;
                    ++cursor;
                }
                while (cursor < rawLength && buffer[cursor] != 'e' && buffer[cursor] != 'E')
                {
                    if (buffer[cursor] != '.')
                    {
                        digits[count++] = buffer[cursor];
                    }
                    ++cursor;
                }
                int exponent = 0;
                if (cursor < rawLength)
                {
                    ++cursor;   // 跳过 'e'
                    bool negativeExponent = false;
                    if (cursor < rawLength && (buffer[cursor] == '+' || buffer[cursor] == '-'))
                    {
                        negativeExponent = (buffer[cursor] == '-');
                        ++cursor;
                    }
                    while (cursor < rawLength)
                    {
                        exponent = exponent * 10 + static_cast<int>(buffer[cursor] - '0');
                        ++cursor;
                    }
                    if (negativeExponent)
                    {
                        exponent = -exponent;
                    }
                }
                StripTrailingZeros(digits, count);

                const bool upperCase = (code != 'g');
                char text[64];
                SizeType written = 0;
                // 阈值是 max_digits10（double 17、float 9）：超过就没法再"逐位写全"，
                // 只能转科学计数法。所以 float 的 1e9 是 1E+09，而 double 的 1e16
                // 还是 1000000000000000。
                const int fixedLimit = std::numeric_limits<Float>::max_digits10;
                if (exponent < -4 || exponent >= fixedLimit)
                {
                    written = RenderScientific(text, negative, digits, count, exponent, upperCase, 2);
                }
                else
                {
                    written = RenderFixed(text, negative, digits, count, exponent + 1);
                }
                AppendAscii(builder, text, written);
                return;
            }

            if (code == 'E' || code == 'e')
            {
                const int precision = (spec.precision < 0) ? 6 : spec.precision;
                const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value,
                                                  std::chars_format::scientific, precision);
                AppendWithExponent(builder, buffer, static_cast<SizeType>(result.ptr - buffer),
                                   code == 'E', 3);
                return;
            }

            if (code == 'G' || code == 'g')
            {
                const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value,
                                                  std::chars_format::general, spec.precision);
                AppendWithExponent(builder, buffer, static_cast<SizeType>(result.ptr - buffer),
                                   code == 'G', 2);
                return;
            }

            if (code == 'P' || code == 'p')
            {
                const int precision = (spec.precision < 0) ? 2 : spec.precision;
                // 先按 precision+2 位小数定点（to_chars 对精确值做正确舍入），
                // 再把小数点右移两位 —— 比 value*100 既准（无二次舍入）又不会溢出。
                bool scientific = false;
                SizeType length = RenderFixedSafe(buffer, sizeof(buffer), value, precision + 2, scientific);
                if (!scientific)
                {
                    ShiftDecimalPointRight(buffer, length, 2);
                    length = NormalizeFixedText(buffer, length);
                    // precision 为 0 时小数点右边已经没有数字，去掉悬空的小数点
                    if (length > 0 && buffer[length - 1] == '.')
                    {
                        --length;
                    }
                }
                AppendGroupedFixed(builder, buffer, length);
                AppendAscii(builder, " %", 2);
                return;
            }

            // F / N（以及未知字符的兜底：按 F 处理）
            const int precision = (spec.precision < 0) ? 2 : spec.precision;
            bool scientific = false;
            const SizeType length = RenderFixedSafe(buffer, sizeof(buffer), value, precision, scientific);
            if (scientific)
            {
                AppendWithExponent(builder, buffer, length, true, 3);
                return;
            }
            if (code == 'N' || code == 'n')
            {
                AppendGroupedFixed(builder, buffer, length);
            }
            else
            {
                AppendAscii(builder, buffer, length);
            }
        }

        /// <summary>解析 <c>:...</c> 之后的格式文本（只认单个字母 + 可选数字）。</summary>
        template <typename CharT, typename Traits>
        inline void ParseNumericSpec(BasicStringView<CharT, Traits> text, NumericSpec& spec) noexcept
        {
            if (text.IsEmpty())
            {
                return;
            }
            const CharT first = text[0];
            spec.code = static_cast<char>(first);
            spec.precision = -1;
            if (text.Length() <= 1)
            {
                return;
            }
            int precision = 0;
            for (SizeType i = 1; i < text.Length(); ++i)
            {
                const CharT digit = text[i];
                if (digit < static_cast<CharT>('0') || digit > static_cast<CharT>('9'))
                {
                    return;   // 自定义格式串（如 "yyyy-MM"）：保留 code，忽略其余
                }
                precision = precision * 10 + static_cast<int>(digit - static_cast<CharT>('0'));
                if (precision > 99)
                {
                    precision = 99;
                }
            }
            spec.precision = precision;
        }

        /// <summary>任意值 → 文本（按类型分流）。</summary>
        template <typename CharT, typename Traits, typename Value>
        inline void AppendValue(BasicStringBuilder<CharT, Traits>& builder, const Value& value,
                                const NumericSpec& spec)
        {
            using Bare = std::remove_cv_t<std::remove_reference_t<Value>>;
            if constexpr (std::is_same_v<Bare, bool>)
            {
                AppendAscii(builder, value ? "True" : "False", value ? 4 : 5);
            }
            else if constexpr (std::is_same_v<Bare, CharT>)
            {
                builder.Append(value);
            }
            else if constexpr (std::is_integral_v<Bare>)
            {
                AppendInteger(builder, value, spec);
            }
            else if constexpr (std::is_floating_point_v<Bare>)
            {
                AppendFloating(builder, value, spec);
            }
            else if constexpr (std::is_enum_v<Bare>)
            {
                AppendInteger(builder, static_cast<std::underlying_type_t<Bare>>(value), spec);
            }
            else if constexpr (std::is_same_v<Bare, BasicString<CharT, Traits>> ||
                               std::is_same_v<Bare, BasicStringView<CharT, Traits>>)
            {
                builder.Append(static_cast<BasicStringView<CharT, Traits>>(value));
            }
            else if constexpr (std::is_pointer_v<Bare> &&
                               std::is_same_v<std::remove_cv_t<std::remove_pointer_t<Bare>>, CharT>)
            {
                builder.Append(value);
            }
            else if constexpr (std::is_same_v<Bare, std::basic_string<CharT>>)
            {
                builder.Append(value.data(), value.size());
            }
            else
            {
                // 兜底：调用方类型自己的 ToString / Append
                builder.Append(value);
            }
        }

        /// <summary>按下标取参数并格式化（编译期递归展开）。</summary>
        template <SizeType Index = 0, typename CharT, typename Traits, typename Tuple>
        inline void AppendIndexed(BasicStringBuilder<CharT, Traits>& builder, SizeType wanted,
                                  const Tuple& values, const NumericSpec& spec)
        {
            if constexpr (std::tuple_size_v<Tuple> == 0)
            {
                // 没有参数却出现了占位符（例如 String::Format("{0}")）
                (void)builder;
                (void)wanted;
                (void)spec;
                ASL_THROW(Runtime::FormatException,
                          String("Index (zero based) must be greater than or equal to zero "
                                 "and less than the size of the argument list."));
            }
            else
            {
                if (wanted == Index)
                {
                    AppendValue(builder, std::get<Index>(values), spec);
                    return;
                }
                if constexpr (Index + 1 < std::tuple_size_v<Tuple>)
                {
                    AppendIndexed<Index + 1>(builder, wanted, values, spec);
                }
                else
                {
                    ASL_THROW(Runtime::FormatException,
                              String("Index (zero based) must be greater than or equal to zero "
                                     "and less than the size of the argument list."));
                }
            }
        }

        /// <summary>带对齐的单槽输出。</summary>
        template <typename CharT, typename Traits, typename Tuple>
        inline void AppendSlot(BasicStringBuilder<CharT, Traits>& builder, SizeType index,
                               const Tuple& values, const Slot& slot)
        {
            if (!slot.hasAlignment || slot.alignment == 0)
            {
                AppendIndexed(builder, index, values, slot.numeric);
                return;
            }
            BasicStringBuilder<CharT, Traits> scratch;
            AppendIndexed(scratch, index, values, slot.numeric);
            const SizeType width = static_cast<SizeType>(slot.alignment < 0 ? -slot.alignment : slot.alignment);
            const SizeType written = scratch.Length();
            const SizeType padding = (written < width) ? (width - written) : 0;
            if (slot.alignment > 0)
            {
                AppendAsciiRepeated(builder, ' ', padding);
                builder.Append(scratch.View());
            }
            else
            {
                builder.Append(scratch.View());
                AppendAsciiRepeated(builder, ' ', padding);
            }
        }

        /// <summary>复合格式串的解释器。</summary>
        template <typename CharT, typename Traits, typename... Args>
        inline void AppendComposite(BasicStringBuilder<CharT, Traits>& builder,
                                    BasicStringView<CharT, Traits> format, const Args&... args)
        {
            const std::tuple<const Args&...> values(args...);
            const SizeType length = format.Length();
            SizeType index = 0;
            while (index < length)
            {
                const CharT current = format[index];
                if (current == static_cast<CharT>('{'))
                {
                    if (index + 1 < length && format[index + 1] == static_cast<CharT>('{'))
                    {
                        builder.Append(current);
                        index += 2;
                        continue;
                    }
                    SizeType cursor = index + 1;
                    if (cursor >= length || !IsAsciiDigit(static_cast<char>(format[cursor])))
                    {
                        ASL_THROW(Runtime::FormatException,
                                  String("Input string was not in a correct format."));
                    }
                    SizeType itemIndex = 0;
                    while (cursor < length && IsAsciiDigit(static_cast<char>(format[cursor])))
                    {
                        itemIndex = itemIndex * 10 +
                                    static_cast<SizeType>(static_cast<char>(format[cursor]) - '0');
                        ++cursor;
                    }

                    Slot slot;
                    if (cursor < length && format[cursor] == static_cast<CharT>(','))
                    {
                        ++cursor;
                        bool negative = false;
                        if (cursor < length && format[cursor] == static_cast<CharT>('-'))
                        {
                            negative = true;
                            ++cursor;
                        }
                        if (cursor >= length || !IsAsciiDigit(static_cast<char>(format[cursor])))
                        {
                            ASL_THROW(Runtime::FormatException,
                                      String("Input string was not in a correct format."));
                        }
                        int alignment = 0;
                        while (cursor < length && IsAsciiDigit(static_cast<char>(format[cursor])))
                        {
                            alignment = alignment * 10 +
                                        static_cast<int>(static_cast<char>(format[cursor]) - '0');
                            ++cursor;
                        }
                        slot.hasAlignment = true;
                        slot.alignment = negative ? -alignment : alignment;
                    }

                    if (cursor < length && format[cursor] == static_cast<CharT>(':'))
                    {
                        const SizeType specStart = ++cursor;
                        while (cursor < length && format[cursor] != static_cast<CharT>('}'))
                        {
                            ++cursor;
                        }
                        ParseNumericSpec(format.SubView(specStart, cursor - specStart), slot.numeric);
                    }

                    if (cursor >= length || format[cursor] != static_cast<CharT>('}'))
                    {
                        ASL_THROW(Runtime::FormatException,
                                  String("Input string was not in a correct format."));
                    }
                    ++cursor;
                    if constexpr (sizeof...(Args) == 0)
                    {
                        // 只有"没有参数却出现占位符"才会实例化到这里。这里必须是
                        // 分支里唯一的一条语句：MSVC 的 C4702 会把 throw 之后的任何
                        // 语句判成不可达代码（包括 `index = cursor;`）。
                        (void)builder;
                        (void)itemIndex;
                        (void)slot;
                        (void)values;
                        ASL_THROW(Runtime::FormatException,
                                  String("Index (zero based) must be greater than or equal to zero "
                                         "and less than the size of the argument list."));
                    }
                    else
                    {
                        AppendSlot(builder, itemIndex, values, slot);
                        index = cursor;
                    }
                }
                else if (current == static_cast<CharT>('}'))
                {
                    if (index + 1 < length && format[index + 1] == static_cast<CharT>('}'))
                    {
                        builder.Append(current);
                        index += 2;
                        continue;
                    }
                    ASL_THROW(Runtime::FormatException,
                              String("Input string was not in a correct format."));
                }
                else
                {
                    const SizeType start = index;
                    while (index < length && format[index] != static_cast<CharT>('{') &&
                           format[index] != static_cast<CharT>('}'))
                    {
                        ++index;
                    }
                    builder.Append(format.Data() + start, index - start);
                }
            }
        }
    }  // namespace FormatDetail

    // ------------------------------------------------------------------------
    //  类外实现
    // ------------------------------------------------------------------------
    template <typename CharT, typename Traits>
    template <typename... Args>
    /// <summary>函数 <c>Format</c>：按参数完成对应操作。</summary>
    /// <param name="format">输入参数 <c>format</c>。</param>
    /// <param name="args">输入参数 <c>args</c>。</param>
    /// <returns>操作结果。</returns>
    BasicString<CharT, Traits> BasicString<CharT, Traits>::Format(ViewType format, const Args&... args)
    {
        BasicStringBuilder<CharT, Traits> builder(format.Length() + 16);
        FormatDetail::AppendComposite(builder, format, args...);
        return builder.ToStringMove();
    }

    template <typename CharT, typename Traits>
    template <typename... Args>
    /// <summary>函数 <c>AppendFormat</c>：按参数完成对应操作。</summary>
    /// <param name="format">输入参数 <c>format</c>。</param>
    /// <param name="args">输入参数 <c>args</c>。</param>
    /// <returns>操作结果。</returns>
    BasicStringBuilder<CharT, Traits>& BasicStringBuilder<CharT, Traits>::AppendFormat(
        ViewType format, const Args&... args)
    {
        FormatDetail::AppendComposite(*this, format, args...);
        return *this;
    }

}  // namespace ASL
