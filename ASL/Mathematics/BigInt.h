#pragma once

// ============================================================================
//  ASL/Mathematics/BigInt.h
//  任意精度整数
//
//  提供两个版本：
//
//   1) BigInt               —— 动态扩容版
//      精度只受内存限制；内部是“符号 + 绝对值 limb 序列”。
//      适合密码学、阶乘、任意进位计算。
//
//   2) FixedBigInt<Bits>    —— 位数写在模板参数里的定长版
//      采用 Bits 位二进制补码表示，算术在 2^Bits 上回绕（与硬件整数语义一致），
//      所有存储都在栈上，全程零堆分配。
//      适合 256 位哈希、椭圆曲线、编译器常量折叠等“宽度已知”的场景。
//
//  两者可以互相转换（ToBigInt / FromBigInt）。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Memory.h"
#include "../String.h"
#include "BigIntCore.h"

#include <cstring>
#include <string>

namespace ASL::Mathematics
{
    // ========================================================================
    //  BigInt —— 动态扩容的任意精度整数
    // ========================================================================
    /// <summary>类型 <c>BigInt</c>：职责与用法见下列公开成员。</summary>
    class BigInt final
    {
    public:
        /// <summary>别名 <c>Limb</c>：等价于声明中的目标类型。</summary>
        using Limb = Implementation::Limb;
        /// <summary>别名 <c>DoubleLimb</c>：等价于声明中的目标类型。</summary>
        using DoubleLimb = Implementation::DoubleLimb;

    private:
        Implementation::LimbList magnitude;   // 绝对值（小端）；空表示 0
        bool negative;                  // 仅当非零时有意义

        /// <summary>规整化符号：幅值为零时清除负号，保证零只有唯一表示。</summary>
        void Normalize() noexcept
        {
            if (magnitude.IsEmpty())
            {
                negative = false;
            }
        }

        /// <summary>取幅值的只读 limb 视图，供核心算法使用。</summary>
        /// <returns>覆盖幅值数据的 <c>LimbSpan</c>，零值对应空跨度。</returns>
        [[nodiscard]] Implementation::LimbSpan Span() const noexcept
        {
            return Implementation::LimbSpan(magnitude.Data(), magnitude.Count());
        }

        /// <summary>由绝对值与符号组装（自动规整化）</summary>
        /// <param name="magnitudeValue">小端 limb 序列表示的非负幅值，会被移动接管。</param>
        /// <param name="isNegative">符号位；幅值为零时会被规整为 false。</param>
        /// <returns>按符号/幅值表示构造的 <c>BigInt</c>。</returns>
        static BigInt Compose(Implementation::LimbList&& magnitudeValue, bool isNegative) noexcept
        {
            BigInt result;
            result.magnitude = std::move(magnitudeValue);
            result.negative = isNegative;
            result.Normalize();
            return result;
        }

        /// <summary>把符号/幅值展开为定长补码窗口，供位运算统一处理正负值。</summary>
        /// <param name="limbCount">窗口 limb 数；不足时正数高位补 0、负数补 1，超出则截断。</param>
        /// <param name="out">输出：写入长度为 <c>limbCount</c> 的补码 limb 序列。</param>
        void ToTwosComplement(SizeType limbCount, Implementation::LimbList& out) const
        {
            out.Clear();
            out.Resize(limbCount);

            if (!negative)
            {
                SizeType copyCount = (magnitude.Count() < limbCount) ? magnitude.Count() : limbCount;
                std::memcpy(out.Data(), magnitude.Data(), copyCount * Implementation::LimbBytes);
                return;
            }

            // 负数：先取反再加一
            for (SizeType i = 0; i < limbCount; ++i)
            {
                Limb source = (i < magnitude.Count()) ? magnitude[i] : 0;
                out[i] = static_cast<Limb>(~source);
            }
            Limb carry = 1;
            for (SizeType i = 0; i < limbCount && carry != 0; ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(out[i]) + carry;
                out[i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> Implementation::LimbBits);
            }
        }

        /// <summary>把定长补码窗口还原为符号/幅值表示，并裁剪多余的高位 limb。</summary>
        /// <param name="window">补码 limb 序列，按最高 limb 的符号位判正负；不可为空。</param>
        /// <returns>还原后的 <c>BigInt</c>，内部幅值不含前导零 limb。</returns>
        static BigInt FromTwosComplement(Implementation::LimbSpan window)
        {
            if (window.IsEmpty())
            {
                return BigInt();
            }
            bool isNegative = (window.Back() >> (Implementation::LimbBits - 1)) != 0;

            Implementation::LimbList magnitudeValue;
            magnitudeValue.Resize(window.Count());
            std::memcpy(magnitudeValue.Data(), window.Data(), window.Count() * Implementation::LimbBytes);

            if (isNegative)
            {
                for (SizeType i = 0; i < magnitudeValue.Count(); ++i)
                {
                    magnitudeValue[i] = static_cast<Limb>(~magnitudeValue[i]);
                }
                Limb carry = 1;
                for (SizeType i = 0; i < magnitudeValue.Count() && carry != 0; ++i)
                {
                    DoubleLimb sum = static_cast<DoubleLimb>(magnitudeValue[i]) + carry;
                    magnitudeValue[i] = static_cast<Limb>(sum);
                    carry = static_cast<Limb>(sum >> Implementation::LimbBits);
                }
                Implementation::BigIntCore::Trim(magnitudeValue);
            }
            else
            {
                Implementation::BigIntCore::Trim(magnitudeValue);
            }
            return Compose(std::move(magnitudeValue), isNegative);
        }

    public:
        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>默认构造为零：空幅值、负号为 false，这是零的唯一表示。</summary>
        BigInt() noexcept
            : magnitude()
            , negative(false)
        {}

        /// <summary>由 32 位有符号整数构造，按符号/幅值存储。</summary>
        /// <param name="value">任意 <c>int</c>；最小负值 <c>-2147483648</c> 的绝对值用无符号取反计算，不会溢出。</param>
        BigInt(int value)
            : magnitude()
            , negative(value < 0)
        {
            UInt64 absolute = negative ? (0ULL - static_cast<UInt64>(value)) : static_cast<UInt64>(value);
            Implementation::BigIntCore::FromUInt64(magnitude, absolute);
            Normalize();
        }

        /// <summary>由 32 位无符号整数构造，结果恒非负。</summary>
        /// <param name="value">任意 <c>unsigned int</c>，按原值存储。</param>
        BigInt(unsigned int value)
            : magnitude()
            , negative(false)
        {
            Implementation::BigIntCore::FromUInt64(magnitude, static_cast<UInt64>(value));
        }

        /// <summary>由 64 位有符号整数构造。</summary>
        /// <param name="value">任意 <c>Int64</c>；最小负值 <c>-2^63</c> 取绝对值时按无符号运算，安全表示。</param>
        BigInt(Int64 value)
            : magnitude()
            , negative(value < 0)
        {
            UInt64 absolute = negative ? (0ULL - static_cast<UInt64>(value)) : static_cast<UInt64>(value);
            Implementation::BigIntCore::FromUInt64(magnitude, absolute);
            Normalize();
        }

        /// <summary>由 64 位无符号整数构造，结果恒非负。</summary>
        /// <param name="value">任意 <c>UInt64</c>，按原值存储。</param>
        BigInt(UInt64 value)
            : magnitude()
            , negative(false)
        {
            Implementation::BigIntCore::FromUInt64(magnitude, value);
        }

        /// <summary>由十进制字符串构造（可带 '+' / '-'）</summary>
        /// <param name="text">以 NUL 结尾的十进制文本；为 null 或格式非法时按 <c>Parse</c> 规则置零。</param>
        explicit BigInt(const char* text)
            : magnitude()
            , negative(false)
        {
            Parse(text, *this);
        }

        /// <summary>由十进制字符串构造，语义同 <c>BigInt(const char*)</c>。</summary>
        /// <param name="text">十进制文本，可带前导符号；不保证 NUL 结尾，内部会先拷贝。</param>
        explicit BigInt(const String& text)
            : magnitude()
            , negative(false)
        {
            Parse(text, *this);
        }

        /// <summary>解析十进制字符串；失败返回 false（out 被置零）</summary>
        /// <param name="text">以 NUL 结尾的文本，可为 null（返回 false）；可选前导 '+'/'-'，其余必须全为数字，不接受空白。</param>
        /// <param name="out">输出：成功时写入解析值，失败或 null 时置零。</param>
        /// <returns>解析成功为 true；null、空串或含非数字字符为 false。</returns>
        static bool Parse(const char* text, BigInt& out)
        {
            out.magnitude.Clear();
            out.negative = false;
            if (text == nullptr)
            {
                return false;
            }

            SizeType length = 0;
            SizeType index = 0;
            bool isNegative = false;

            if (text[0] == '-')
            {
                isNegative = true;
                index = 1;
            }
            else if (text[0] == '+')
            {
                index = 1;
            }

            while (text[index + length] != '\0')
            {
                ++length;
            }
            if (length == 0)
            {
                return false;
            }

            // 逐字符校验：只接受十进制数字，避免 "12x45" 被当成 12 接受
            for (SizeType i = 0; i < length; ++i)
            {
                char character = text[index + i];
                if (character < '0' || character > '9')
                {
                    return false;
                }
            }

            Implementation::BigIntCore::FromDecimal(text + index, length, out.magnitude);
            out.negative = isNegative && !out.magnitude.IsEmpty();
            return true;
        }

        /// <summary>解析 <c>String</c> 中的十进制文本，语义同 C 字符串重载。</summary>
        /// <param name="text">待解析文本；内部先拷入带 NUL 的连续缓冲，不要求 NUL 结尾。</param>
        /// <param name="out">输出：成功时写入解析值，失败时置零。</param>
        /// <returns>解析成功为 true，格式非法为 false。</returns>
        static bool Parse(const String& text, BigInt& out)
        {
            // String 不保证以 '\0' 结尾，这里先拷到连续缓冲
            Collections::List<char> buffer;
            buffer.Resize(text.Length() + 1);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                buffer[i] = text[i];
            }
            buffer[text.Length()] = '\0';
            return Parse(buffer.Data(), out);
        }

        /// <summary>解析十进制文本并返回结果；失败时返回零而不报错。</summary>
        /// <param name="text">以 NUL 结尾的十进制文本，可为 null。</param>
        /// <returns>解析出的整数；null、空串或非法字符时返回 0。</returns>
        static BigInt Parse(const char* text)
        {
            BigInt result;
            Parse(text, result);
            return result;
        }

        // --------------------------------------------------------------------
        // 常量与属性
        // --------------------------------------------------------------------
        /// <summary>返回零值常量（空幅值、负号为 false）。</summary>
        /// <returns>新建的零值实例。</returns>
        static BigInt Zero()
        {
            return BigInt();
        }

        /// <summary>返回正一常量。</summary>
        /// <returns>幅值为 1、符号非负的实例。</returns>
        static BigInt One()
        {
            return BigInt(1);
        }

        /// <summary>判断幅值是否为空，即数值是否为零。</summary>
        /// <returns>值为零时 true；负号对结果无影响。</returns>
        [[nodiscard]] bool IsZero() const noexcept
        {
            return magnitude.IsEmpty();
        }

        /// <summary>判断是否恰为正一。</summary>
        /// <returns>仅当非负且幅值为单 limb 的 1 时为 true，<c>-1</c> 返回 false。</returns>
        [[nodiscard]] bool IsOne() const noexcept
        {
            return !negative && magnitude.Count() == 1 && magnitude[0] == 1;
        }

        /// <summary>判断最低有效位是否为 0；零按偶数处理。</summary>
        /// <returns>幅值为空或最低 limb 为偶数时 true，不受符号影响。</returns>
        [[nodiscard]] bool IsEven() const noexcept
        {
            return magnitude.IsEmpty() || (magnitude[0] & 1) == 0;
        }

        /// <summary>判断是否为奇数，等价于 <c>!IsEven()</c>。</summary>
        /// <returns>幅值最低位为 1 时 true；零返回 false。</returns>
        [[nodiscard]] bool IsOdd() const noexcept
        {
            return !IsEven();
        }

        /// <summary>返回数值符号。</summary>
        /// <returns>零返回 0，负数为 -1，正数为 1。</returns>
        [[nodiscard]] int Sign() const noexcept
        {
            if (magnitude.IsEmpty())
            {
                return 0;
            }
            return negative ? -1 : 1;
        }

        /// <summary>有效比特数（不含符号）</summary>
        /// <returns>幅值的最高置位加一；零返回 0，负数与同幅值正数结果相同。</returns>
        [[nodiscard]] SizeType BitLength() const noexcept
        {
            return Implementation::BigIntCore::BitLength(Span());
        }

        /// <summary>底层 limb 数（诊断 / 性能分析用）</summary>
        /// <returns>幅值占用的 limb 数量；零返回 0。</returns>
        [[nodiscard]] SizeType LimbCount() const noexcept
        {
            return magnitude.Count();
        }

        /// <summary>读取幅值中指定位置的比特（按绝对值，不含符号）。</summary>
        /// <param name="index">从 0 起的比特序号；越界返回 false。</param>
        /// <returns>该位为 1 时 true；负数按幅值取位，与补码位不同。</returns>
        [[nodiscard]] bool GetBit(SizeType index) const noexcept
        {
            return Implementation::BigIntCore::GetBit(Span(), index);
        }

        /// <summary>设置或清除幅值中指定位置的比特，必要时扩容并规整化。</summary>
        /// <param name="index">从 0 起的比特序号；中间未使用的位补 0。</param>
        /// <param name="value">true 置 1、false 清 0；清到全零时负号被清除。</param>
        void SetBit(SizeType index, bool value)
        {
            Implementation::BigIntCore::SetBit(magnitude, index, value);
            Normalize();
        }

        /// <summary>是否为 2 的幂</summary>
        /// <returns>仅当值为正且幅值恰有一个置位时 true；零与负数返回 false。</returns>
        [[nodiscard]] bool IsPowerOfTwo() const noexcept
        {
            if (IsZero() || negative)
            {
                return false;
            }
            int bitsSet = 0;
            const SizeType magnitudeCount = magnitude.Count();
            for (SizeType i = 0; i < magnitudeCount; ++i)
            {
                bitsSet += BitOperations::PopCount(magnitude[i]);
                if (bitsSet > 1)
                {
                    return false;
                }
            }
            return bitsSet == 1;
        }

        // --------------------------------------------------------------------
        // 一元运算
        // --------------------------------------------------------------------
        /// <summary>取绝对值：清除负号，幅值保持不变。</summary>
        /// <returns>非负副本；零仍为零。</returns>
        [[nodiscard]] BigInt Abs() const
        {
            BigInt result = *this;
            result.negative = false;
            return result;
        }

        /// <summary>取相反数：仅对非零值翻转符号。</summary>
        /// <returns>符号取反的副本；零取反仍为零。</returns>
        [[nodiscard]] BigInt Negate() const
        {
            BigInt result = *this;
            if (!result.magnitude.IsEmpty())
            {
                result.negative = !result.negative;
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator-() const
        {
            return Negate();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator+() const
        {
            return *this;
        }

        /// <summary>按位取反（补码语义：~x == -x - 1）</summary>
        [[nodiscard]] BigInt operator~() const
        {
            return -(BigInt(1) + *this);
        }

        // --------------------------------------------------------------------
        // 加减乘除
        // --------------------------------------------------------------------
        /// <summary>按符号/幅值规则相加：同号做幅值加法，异号转化为幅值相减。</summary>
        /// <param name="other">加数。</param>
        /// <returns>两数之和；无溢出概念，结果精度随幅值增长。</returns>
        [[nodiscard]] BigInt Add(const BigInt& other) const
        {
            if (negative == other.negative)
            {
                Implementation::LimbList result;
                Implementation::BigIntCore::Add(result, Span(), other.Span());
                return Compose(std::move(result), negative);
            }

            int comparison = Implementation::BigIntCore::Compare(Span(), other.Span());
            if (comparison == 0)
            {
                return BigInt();
            }
            if (comparison > 0)
            {
                Implementation::LimbList result;
                Implementation::BigIntCore::Subtract(result, Span(), other.Span());
                return Compose(std::move(result), negative);
            }
            Implementation::LimbList result;
            Implementation::BigIntCore::Subtract(result, other.Span(), Span());
            return Compose(std::move(result), other.negative);
        }

        /// <summary>减去给定值，等价于加上其相反数。</summary>
        /// <param name="other">减数。</param>
        /// <returns>本值减 <c>other</c> 的差。</returns>
        [[nodiscard]] BigInt Subtract(const BigInt& other) const
        {
            return Add(other.Negate());
        }

        /// <summary>相乘：幅值相乘、符号按异或确定，任一操作数为零则返回零。</summary>
        /// <param name="other">乘数。</param>
        /// <returns>精确乘积，不受机器字长限制。</returns>
        [[nodiscard]] BigInt Multiply(const BigInt& other) const
        {
            if (IsZero() || other.IsZero())
            {
                return BigInt();
            }
            Implementation::LimbList result;
            Implementation::BigIntCore::Multiply(result, Span(), other.Span());
            return Compose(std::move(result), negative != other.negative);
        }

        /// <summary>除法（向零截断）；除零返回 0</summary>
        /// <param name="other">除数；为零时不抛异常，直接返回零。</param>
        /// <returns>商的绝对值按幅值相除、小数部分截断，符号为两数符号异或。</returns>
        [[nodiscard]] BigInt Divide(const BigInt& other) const
        {
            if (other.IsZero())
            {
                return BigInt();
            }
            if (IsZero())
            {
                return BigInt();
            }
            Implementation::LimbList quotient;
            Implementation::LimbList remainder;
            Implementation::BigIntCore::Divide(quotient, remainder, Span(), other.Span());
            return Compose(std::move(quotient), negative != other.negative);
        }

        /// <summary>取模（符号跟随被除数，与 C# / C++ 一致）</summary>
        /// <param name="other">除数；为零时不抛异常，返回零。</param>
        /// <returns>余数满足 <c>被除数 = 商 × 除数 + 余数</c>，符号同被除数且绝对值小于除数。</returns>
        [[nodiscard]] BigInt Modulo(const BigInt& other) const
        {
            if (other.IsZero() || IsZero())
            {
                return BigInt();
            }
            Implementation::LimbList quotient;
            Implementation::LimbList remainder;
            Implementation::BigIntCore::Divide(quotient, remainder, Span(), other.Span());
            return Compose(std::move(remainder), negative);
        }

        /// <summary>一次除法同时得到商与余数，避免分别调用 <c>Divide</c> 和 <c>Modulo</c> 各算一遍。</summary>
        /// <param name="dividend">被除数。</param>
        /// <param name="divisor">除数；为零时两个输出均置零。</param>
        /// <param name="quotient">输出：向零截断的商，符号为两数符号异或。</param>
        /// <param name="remainder">输出：余数，符号跟随被除数。</param>
        static void DivRem(const BigInt& dividend, const BigInt& divisor, BigInt& quotient, BigInt& remainder)
        {
            if (divisor.IsZero())
            {
                quotient = BigInt();
                remainder = BigInt();
                return;
            }
            Implementation::LimbList quotientValue;
            Implementation::LimbList remainderValue;
            Implementation::BigIntCore::Divide(quotientValue, remainderValue, dividend.Span(), divisor.Span());
            quotient = Compose(std::move(quotientValue), dividend.negative != divisor.negative);
            remainder = Compose(std::move(remainderValue), dividend.negative);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator+(const BigInt& other) const { return Add(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator-(const BigInt& other) const { return Subtract(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator*(const BigInt& other) const { return Multiply(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator/(const BigInt& other) const { return Divide(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator%(const BigInt& other) const { return Modulo(other); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator+=(const BigInt& other) { *this = Add(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator-=(const BigInt& other) { *this = Subtract(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator*=(const BigInt& other) { *this = Multiply(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator/=(const BigInt& other) { *this = Divide(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator%=(const BigInt& other) { *this = Modulo(other); return *this; }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        BigInt& operator++() { *this = Add(BigInt(1)); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        BigInt& operator--() { *this = Subtract(BigInt(1)); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt operator++(int) { BigInt temp = *this; *this = Add(BigInt(1)); return temp; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt operator--(int) { BigInt temp = *this; *this = Subtract(BigInt(1)); return temp; }

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>按数值比较（先比符号，同号再比幅值），与补码宽度无关。</summary>
        /// <param name="lhs">左操作数。</param>
        /// <param name="rhs">右操作数。</param>
        /// <returns><c>lhs</c> 小于/等于/大于 <c>rhs</c> 时分别返回 -1/0/1。</returns>
        [[nodiscard]] static int Compare(const BigInt& lhs, const BigInt& rhs) noexcept
        {
            if (lhs.negative != rhs.negative)
            {
                return lhs.negative ? -1 : 1;
            }
            int comparison = Implementation::BigIntCore::Compare(lhs.Span(), rhs.Span());
            return lhs.negative ? -comparison : comparison;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const BigInt& other) const noexcept
        {
            return negative == other.negative && Implementation::BigIntCore::Compare(Span(), other.Span()) == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const BigInt& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const BigInt& other) const noexcept
        {
            return Compare(*this, other) < 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(const BigInt& other) const noexcept
        {
            return Compare(*this, other) <= 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(const BigInt& other) const noexcept
        {
            return Compare(*this, other) > 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(const BigInt& other) const noexcept
        {
            return Compare(*this, other) >= 0;
        }

        // --------------------------------------------------------------------
        // 移位与位运算（补码语义）
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator<<(SizeType bits) const
        {
            if (IsZero() || bits == 0)
            {
                return *this;
            }
            Implementation::LimbList result;
            result.Resize(magnitude.Count());
            std::memcpy(result.Data(), magnitude.Data(), magnitude.Count() * Implementation::LimbBytes);
            Implementation::BigIntCore::ShiftLeft(result, bits);
            return Compose(std::move(result), negative);
        }

        /// <summary>算术右移：负数向负无穷方向取整（与 .NET BigInteger 一致）</summary>
        [[nodiscard]] BigInt operator>>(SizeType bits) const
        {
            if (IsZero() || bits == 0)
            {
                return *this;
            }
            if (!negative)
            {
                Implementation::LimbList result;
                result.Resize(magnitude.Count());
                std::memcpy(result.Data(), magnitude.Data(), magnitude.Count() * Implementation::LimbBytes);
                Implementation::BigIntCore::ShiftRight(result, bits);
                return Compose(std::move(result), false);
            }

            // 负数：-( (|x| + 2^bits - 1) >> bits )
            Implementation::LimbList adjusted;
            adjusted.Resize(magnitude.Count());
            std::memcpy(adjusted.Data(), magnitude.Data(), magnitude.Count() * Implementation::LimbBytes);

            BigInt correction = (BigInt(1) << bits) - BigInt(1);
            Implementation::LimbList sum;
            Implementation::BigIntCore::Add(sum, Implementation::LimbSpan(adjusted.Data(), adjusted.Count()), correction.Span());
            Implementation::BigIntCore::ShiftRight(sum, bits);
            return Compose(std::move(sum), true);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator&(const BigInt& other) const
        {
            return BitwiseOperation(*this, other, 0);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator|(const BigInt& other) const
        {
            return BitwiseOperation(*this, other, 1);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigInt operator^(const BigInt& other) const
        {
            return BitwiseOperation(*this, other, 2);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator<<=(SizeType bits) { *this = *this << bits; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        BigInt& operator>>=(SizeType bits) { *this = *this >> bits; return *this; }

    private:
        /// <summary>位运算统一实现：先展成等长补码再做逐 limb 运算</summary>
        /// <param name="a">左操作数，按补码展开并用符号位扩展高位。</param>
        /// <param name="b">右操作数，展开到与 <c>a</c> 相同的窗口宽度。</param>
        /// <param name="operation">操作码：0 为按位与、1 为按位或、其余按按位异或处理。</param>
        /// <returns>逐 limb 运算后还原的 <c>BigInt</c>，负数遵循补码语义如 <c>~x == -x-1</c>。</returns>
        static BigInt BitwiseOperation(const BigInt& a, const BigInt& b, int operation)
        {
            SizeType window = ((a.BitLength() > b.BitLength()) ? a.BitLength() : b.BitLength()) / Implementation::LimbBits + 2;

            Implementation::LimbList left;
            Implementation::LimbList right;
            a.ToTwosComplement(window, left);
            b.ToTwosComplement(window, right);

            for (SizeType i = 0; i < window; ++i)
            {
                switch (operation)
                {
                    case 0: left[i] = static_cast<Limb>(left[i] & right[i]); break;
                    case 1: left[i] = static_cast<Limb>(left[i] | right[i]); break;
                    default: left[i] = static_cast<Limb>(left[i] ^ right[i]); break;
                }
            }
            return FromTwosComplement(Implementation::LimbSpan(left.Data(), left.Count()));
        }

    public:
        // --------------------------------------------------------------------
        // 数论
        // --------------------------------------------------------------------

        /// <summary>幂：base ^ exponent（exponent 必须非负）</summary>
        /// <param name="base">底数，可为负数；负底数配奇指数时结果为负。</param>
        /// <param name="exponent">无符号指数；为 0 时返回 1。</param>
        /// <returns>精确幂；采用快速幂，只需 O(log exponent) 次大整数乘法。</returns>
        [[nodiscard]] static BigInt Power(const BigInt& base, UInt32 exponent)
        {
            BigInt result = BigInt(1);
            BigInt current = base;
            while (exponent > 0)
            {
                if ((exponent & 1U) != 0)
                {
                    result = result.Multiply(current);
                }
                current = current.Multiply(current);
                exponent >>= 1;
            }
            return result;
        }

        /// <summary>模幂：(base ^ exponent) mod modulus —— RSA 的核心运算</summary>
        /// <param name="base">底数，先对模数取模。</param>
        /// <param name="exponent">非负指数；传负数会导致算术右移无法收敛。</param>
        /// <param name="modulus">模数；为零或一时返回 0。</param>
        /// <returns>位于 <c>[0, |modulus|)</c> 的模幂结果，全程对模数取模避免中间值膨胀。</returns>
        [[nodiscard]] static BigInt ModPower(const BigInt& base, const BigInt& exponent, const BigInt& modulus)
        {
            if (modulus.IsZero())
            {
                return BigInt();
            }
            if (modulus.IsOne())
            {
                return BigInt();
            }

            BigInt result = BigInt(1);
            BigInt current = base.Modulo(modulus);
            BigInt power = exponent;

            while (!power.IsZero())
            {
                if (!power.IsEven())
                {
                    result = result.Multiply(current).Modulo(modulus);
                }
                current = current.Multiply(current).Modulo(modulus);
                power = power >> 1;
            }
            return result;
        }

        /// <summary>最大公约数（欧几里得）</summary>
        /// <param name="a">第一个整数，内部取绝对值。</param>
        /// <param name="b">第二个整数，内部取绝对值。</param>
        /// <returns>非负的最大公约数；两数均为零时返回 0。</returns>
        [[nodiscard]] static BigInt GreatestCommonDivisor(const BigInt& a, const BigInt& b)
        {
            BigInt first = a.Abs();
            BigInt second = b.Abs();

            while (!second.IsZero())
            {
                BigInt remainder = first.Modulo(second);
                first = second;
                second = remainder;
            }
            return first;
        }

        /// <summary>扩展欧几里得：返回 gcd(a, b) 与系数 x, y 使 a·x + b·y = gcd</summary>
        /// <param name="a">第一个整数，可正可负。</param>
        /// <param name="b">第二个整数，可正可负。</param>
        /// <param name="x">输出：贝祖系数 x。</param>
        /// <param name="y">输出：贝祖系数 y。</param>
        /// <returns>最大公约数；<c>a</c> 为零时直接置 <c>x=0, y=1</c> 并返回 <c>b</c>。</returns>
        [[nodiscard]] static BigInt ExtendedGcd(const BigInt& a, const BigInt& b, BigInt& x, BigInt& y)
        {
            if (a.IsZero())
            {
                x = BigInt(0);
                y = BigInt(1);
                return b;
            }
            BigInt x1;
            BigInt y1;
            BigInt gcd = ExtendedGcd(b.Modulo(a), a, x1, y1);
            x = y1 - (b / a) * x1;
            y = x1;
            return gcd;
        }

        /// <summary>模逆元：a^{-1} mod modulus；不存在时返回 false</summary>
        /// <param name="value">待求逆的整数，先对模数取模。</param>
        /// <param name="modulus">模数，应为大于 1 的正整数；为零或互质性不满足时失败。</param>
        /// <param name="inverse">输出：位于 <c>[0, modulus)</c> 的逆元，仅成功时有效。</param>
        /// <returns>当 <c>gcd(value mod modulus, modulus) == 1</c> 时为 true，否则为 false。</returns>
        [[nodiscard]] static bool TryModularInverse(const BigInt& value, const BigInt& modulus, BigInt& inverse)
        {
            BigInt x;
            BigInt y;
            BigInt gcd = ExtendedGcd(value.Modulo(modulus), modulus, x, y);
            if (!gcd.IsOne())
            {
                return false;
            }
            inverse = x.Modulo(modulus);
            if (inverse.Sign() < 0)
            {
                inverse = inverse + modulus;
            }
            return true;
        }

        /// <summary>整数平方根；负数返回 false</summary>
        /// <param name="value">被开方数，须非负。</param>
        /// <param name="result">输出：向下取整的平方根 <c>⌊√value⌋</c>，失败时不保证有效。</param>
        /// <returns>非负时 true 并写出结果，负数时 false。</returns>
        /// <remarks>牛顿迭代，所需除法次数随比特数增长；零与一直接返回。</remarks>
        [[nodiscard]] static bool TrySquareRoot(const BigInt& value, BigInt& result)
        {
            if (value.Sign() < 0)
            {
                return false;
            }
            if (value.IsZero())
            {
                result = BigInt();
                return true;
            }
            if (value.IsOne())
            {
                result = BigInt(1);
                return true;
            }

            // 牛顿迭代：x₀ = 2^(⌈bitLength/2⌉) ≥ √value，之后单调下降。
            // 迭代式为 xₙ₊₁ = ⌊(xₙ + value/xₙ) / 2⌋，当 xₙ₊₁ ≥ xₙ 时已到位。
            SizeType bits = value.BitLength();
            BigInt x = BigInt(1) << ((bits / 2) + 1);

            while (true)
            {
                BigInt next = (x + value / x) >> 1;
                if (next >= x)
                {
                    break;
                }
                x = next;
            }

            // 收敛点必定是 ⌊√value⌋ 或 ⌊√value⌋+1，最多各校正一步。
            // 这里的循环保留成 while 只是为了表达“校正到不变量成立”，
            // 在正确的除法下每次至多执行一次。
            if (x.Multiply(x) > value)
            {
                x = x - BigInt(1);
            }
            BigInt successor = x + BigInt(1);
            if (successor.Multiply(successor) <= value)
            {
                x = successor;
            }

            result = x;
            return true;
        }

        /// <summary>Miller-Rabin 素性检测（对任意大小均使用固定基，实用强度 2^-128）</summary>
        /// <param name="rounds">检测轮数，默认 24；每轮换一个固定 witness，轮数越大误判率越低。</param>
        /// <returns>大于 1 且通过全部轮次时 true（仍可能是伪素数）；小于 2 或查出合数因子时 false。</returns>
        [[nodiscard]] bool IsProbablePrime(int rounds = 24) const
        {
            if (*this < BigInt(2))
            {
                return false;
            }
            static const int smallPrimes[] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };
            for (int prime : smallPrimes)
            {
                BigInt smallPrime(prime);
                if (*this == smallPrime)
                {
                    return true;
                }
                if (Modulo(smallPrime).IsZero())
                {
                    return false;
                }
            }

            // n - 1 = d * 2^s
            BigInt d = *this - BigInt(1);
            int s = 0;
            while (d.IsEven())
            {
                d = d >> 1;
                ++s;
            }

            for (int i = 0; i < rounds; ++i)
            {
                BigInt witness(static_cast<int>(smallPrimes[i % 12]) + i * 2 + 1);
                if (witness >= *this)
                {
                    witness = BigInt(2 + (i % 5));
                }
                BigInt x = ModPower(witness, d, *this);
                if (x.IsOne() || x == (*this - BigInt(1)))
                {
                    continue;
                }
                bool composite = true;
                for (int r = 1; r < s; ++r)
                {
                    x = x.Multiply(x).Modulo(*this);
                    if (x == (*this - BigInt(1)))
                    {
                        composite = false;
                        break;
                    }
                }
                if (composite)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>阶乘</summary>
        /// <param name="n">非负整数；0 与 1 的阶乘均为 1。</param>
        /// <returns><c>n!</c> 的精确值；幅值随 n 迅速增长，受可用内存限制。</returns>
        [[nodiscard]] static BigInt Factorial(UInt32 n)
        {
            BigInt result = BigInt(1);
            for (UInt32 i = 2; i <= n; ++i)
            {
                result = result.Multiply(BigInt(static_cast<unsigned int>(i)));
            }
            return result;
        }

        // --------------------------------------------------------------------
        // 转换
        // --------------------------------------------------------------------

        /// <summary>十进制字符串</summary>
        /// <returns>十进制文本，负数带前导 '-'，零写作 "0"。</returns>
        [[nodiscard]] String ToString() const
        {
            Collections::List<char> digits;
            Implementation::BigIntCore::ToDecimal(Span(), digits);

            if (negative && !(digits.Count() == 1 && digits[0] == '0'))
            {
                Collections::List<char> withSign;
                withSign.PushBack('-');
                for (SizeType i = 0; i < digits.Count(); ++i)
                {
                    withSign.PushBack(digits[i]);
                }
                return String(withSign.Data(), withSign.Count());
            }
            return String(digits.Data(), digits.Count());
        }

        /// <summary>把十进制表示转换为标准库字符串，便于与 STL 代码互操作。</summary>
        /// <returns>与 <c>ToString</c> 内容相同的 <c>std::string</c>。</returns>
        [[nodiscard]] std::string ToStdString() const
        {
            return ToString().ToStdString();
        }

        /// <summary>十六进制字符串（每 limb 固定 8/16 位，便于密码学调试）</summary>
        /// <returns>大写十六进制文本，高位补 0 被省略；零写作 "0"，负数带前导 '-'。</returns>
        [[nodiscard]] String ToHexString() const
        {
            static const char* hexDigits = "0123456789ABCDEF";
            Collections::List<char> output;

            if (magnitude.IsEmpty())
            {
                return String("0");
            }

            if (negative)
            {
                output.PushBack('-');
            }

            SizeType digitsPerLimb = Implementation::LimbBits / 4;
            bool leading = true;
            for (SizeType i = magnitude.Count(); i > 0; --i)
            {
                Limb value = magnitude[i - 1];
                for (SizeType j = digitsPerLimb; j > 0; --j)
                {
                    UInt32 nibble = static_cast<UInt32>((value >> ((j - 1) * 4)) & 0xF);
                    if (leading && nibble == 0)
                    {
                        continue;
                    }
                    leading = false;
                    output.PushBack(hexDigits[nibble]);
                }
            }
            if (output.IsEmpty())
            {
                output.PushBack('0');
            }
            return String(output.Data(), output.Count());
        }

        /// <summary>尝试转为 Int64；溢出返回 false</summary>
        /// <param name="result">输出：值在 <c>[-2^63, 2^63-1]</c> 内时写入对应整数，失败时不变。</param>
        /// <returns>幅值可由 64 位无符号表示且符号在目标范围内时为 true，否则为 false。</returns>
        [[nodiscard]] bool TryToInt64(Int64& result) const
        {
            UInt64 magnitudeValue = 0;
            if (!Implementation::BigIntCore::ToUInt64(Span(), magnitudeValue))
            {
                return false;
            }
            if (negative)
            {
                if (magnitudeValue > (1ULL << 63))
                {
                    return false;
                }
                result = static_cast<Int64>(0ULL - magnitudeValue);
            }
            else
            {
                if (magnitudeValue > (0x7FFFFFFFFFFFFFFFull))
                {
                    return false;
                }
                result = static_cast<Int64>(magnitudeValue);
            }
            return true;
        }

        /// <summary>转为 UInt64（截断到低 64 位）</summary>
        /// <returns>幅值的低 64 位；负数为该值的二进制取反加一，溢出被静默截断。</returns>
        [[nodiscard]] UInt64 ToUInt64Truncated() const
        {
            UInt64 result = 0;
            SizeType limit = (magnitude.Count() > (64 / Implementation::LimbBits)) ? (64 / Implementation::LimbBits) : magnitude.Count();
            for (SizeType i = limit; i > 0; --i)
            {
                result = (result << Implementation::LimbBits) | magnitude[i - 1];
            }
            return negative ? (0ULL - result) : result;
        }

        /// <summary>基于幅值 limb 字节计算哈希，供 <c>Hash</c> 特化使用。</summary>
        /// <returns>幅值字节流的哈希值；符号不参与，因此 <c>+x</c> 与 <c>-x</c> 哈希相同。</returns>
        [[nodiscard]] SizeType GetHash() const
        {
            return static_cast<SizeType>(Hashing::HashBytes(magnitude.Data(), magnitude.Count() * Implementation::LimbBytes));
        }
    };

    // ========================================================================
    //  FixedBigInt<Bits> —— 定宽（位数在模板参数里）的二进制补码整数
    //
    //  * 所有运算都在栈上完成，零堆分配
    //  * 算术在 2^Bits 上回绕（与 uint256 等类型语义一致）
    //  * 仅在需要字符串 / 与 BigInt 互转时才使用堆
    // ========================================================================
    template <SizeType Bits>
    /// <summary>类型 <c>FixedBigInt</c>：职责与用法见下列公开成员。</summary>
    class FixedBigInt
    {
        static_assert(Bits > 0, "Bits must be greater than zero.");

    public:
        /// <summary>别名 <c>Limb</c>：等价于声明中的目标类型。</summary>
        using Limb = Implementation::Limb;
        /// <summary>别名 <c>DoubleLimb</c>：等价于声明中的目标类型。</summary>
        using DoubleLimb = Implementation::DoubleLimb;

        /// <summary>模板参数给定的二进制宽度；所有算术在模 2^Bits 上进行。</summary>
        static constexpr SizeType BitWidth = Bits;
        /// <summary>容纳 Bits 位所需的 limb 数，向上取整。</summary>
        static constexpr SizeType LimbCount = (Bits + Implementation::LimbBits - 1) / Implementation::LimbBits;
        /// <summary>最高有效 limb 的下标。</summary>
        static constexpr SizeType TopLimbIndex = (Bits - 1) / Implementation::LimbBits;
        /// <summary>最高有效 limb 中最高有效位的下标（从 0 起）。</summary>
        static constexpr SizeType TopBitIndex = (Bits - 1) % Implementation::LimbBits;

    private:
        Limb limbs[LimbCount];

        /// <summary>清除 Bits 位以上的所有位，再按符号位扩展，维持补码不变式</summary>
        /// <remarks>对最高 limb 做掩码；符号位为 1 时用全 1 填充高位，使结果始终规范地落在 <c>[-2^(Bits-1), 2^(Bits-1)-1]</c>。</remarks>
        void MaskAndSignExtend() noexcept
        {
            constexpr SizeType bitsInTopLimb = TopBitIndex + 1;
            // 位移量取模：bitsInTopLimb == LimbBits 时会走到第一个分支，但三元表达式
            // 的另一个分支照样要被编译器求值，`1 << 64` 在 MSVC 上会报 C4293
            // （Shift count negative or too big）。模一下让它恒小于位宽。
            constexpr Limb topMask = (bitsInTopLimb >= Implementation::LimbBits)
                ? static_cast<Limb>(~static_cast<Limb>(0))
                : static_cast<Limb>((static_cast<Limb>(1) << (bitsInTopLimb % Implementation::LimbBits)) - 1);

            Limb top = static_cast<Limb>(limbs[TopLimbIndex] & topMask);
            bool isNegative = ((top >> TopBitIndex) & 1) != 0;

            if (isNegative)
            {
                Limb extension = static_cast<Limb>((~topMask) & static_cast<Limb>(~static_cast<Limb>(0)));
                top = static_cast<Limb>(top | extension);
            }
            limbs[TopLimbIndex] = top;
        }

        /// <summary>取绝对值与符号（结果写入 magnitude，返回有效 limb 数）</summary>
        /// <param name="magnitude">输出缓冲，容量须不小于 <c>LimbCount</c>；写入幅值的小端 limb 序列。</param>
        /// <param name="isNegative">输出：符号位为 1 时 true；幅值为零时被修正为 false。</param>
        /// <returns>幅值的有效 limb 数，前导零被裁去；零返回 0。</returns>
        SizeType Decompose(Limb* magnitude, bool& isNegative) const noexcept
        {
            isNegative = IsNegative();
            if (!isNegative)
            {
                std::memcpy(static_cast<void*>(magnitude), static_cast<const void*>(limbs), LimbCount * Implementation::LimbBytes);
                SizeType count = LimbCount;
                while (count > 0 && magnitude[count - 1] == 0)
                {
                    --count;
                }
                return count;
            }

            // 负：取反加一
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                magnitude[i] = static_cast<Limb>(~limbs[i]);
            }
            Limb carry = 1;
            for (SizeType i = 0; i < LimbCount && carry != 0; ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(magnitude[i]) + carry;
                magnitude[i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> Implementation::LimbBits);
            }
            SizeType count = LimbCount;
            while (count > 0 && magnitude[count - 1] == 0)
            {
                --count;
            }
            isNegative = count != 0;
            return count;
        }

        /// <summary>由绝对值与符号组装（超出 Bits 的部分自动截断 = 模 2^Bits 回绕）</summary>
        /// <param name="magnitude">小端幅值 limb 序列，可为空。</param>
        /// <param name="count">幅值中有效 limb 数；超过 <c>LimbCount</c> 时只取前 <c>LimbCount</c> 个。</param>
        /// <param name="isNegative">为 true 时对幅值取反加一转为补码。</param>
        void ComposeFrom(const Limb* magnitude, SizeType count, bool isNegative) noexcept
        {
            std::memset(static_cast<void*>(limbs), 0, LimbCount * Implementation::LimbBytes);
            SizeType copyCount = (count < LimbCount) ? count : LimbCount;
            for (SizeType i = 0; i < copyCount; ++i)
            {
                limbs[i] = magnitude[i];
            }

            if (isNegative)
            {
                for (SizeType i = 0; i < LimbCount; ++i)
                {
                    limbs[i] = static_cast<Limb>(~limbs[i]);
                }
                Limb carry = 1;
                for (SizeType i = 0; i < LimbCount && carry != 0; ++i)
                {
                    DoubleLimb sum = static_cast<DoubleLimb>(limbs[i]) + carry;
                    limbs[i] = static_cast<Limb>(sum);
                    carry = static_cast<Limb>(sum >> Implementation::LimbBits);
                }
            }
            MaskAndSignExtend();
        }

    public:
        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>默认构造为定宽零值，所有 limb 清零。</summary>
        FixedBigInt() noexcept
        {
            std::memset(static_cast<void*>(limbs), 0, LimbCount * Implementation::LimbBytes);
        }

        /// <summary>由 32 位有符号整数构造，结果按模 2^Bits 回绕。</summary>
        /// <param name="value">任意 <c>int</c>；超出可表示范围时高位被截断。</param>
        FixedBigInt(int value) noexcept
        {
            std::memset(static_cast<void*>(limbs), 0, LimbCount * Implementation::LimbBytes);
            bool isNegative = value < 0;
            UInt64 absolute = isNegative ? (0ULL - static_cast<UInt64>(value)) : static_cast<UInt64>(value);

            // 先写进临时缓冲：ComposeFrom 会清空 limbs，不能把 limbs 当作源
            Limb temporary[LimbCount];
            std::memset(static_cast<void*>(temporary), 0, LimbCount * Implementation::LimbBytes);

            SizeType index = 0;
            while (absolute != 0 && index < LimbCount)
            {
                temporary[index] = static_cast<Limb>(absolute & Implementation::LimbMaxValue);
                absolute >>= Implementation::LimbBits;
                ++index;
            }

            if (isNegative)
            {
                ComposeFrom(temporary, index, true);
            }
            else
            {
                std::memcpy(static_cast<void*>(limbs), static_cast<const void*>(temporary), LimbCount * Implementation::LimbBytes);
                MaskAndSignExtend();
            }
        }

        /// <summary>由 64 位无符号整数构造，结果按模 2^Bits 回绕。</summary>
        /// <param name="value">任意 <c>UInt64</c>；Bits 小于 64 时高位被截断。</param>
        FixedBigInt(UInt64 value) noexcept
        {
            std::memset(static_cast<void*>(limbs), 0, LimbCount * Implementation::LimbBytes);
            SizeType index = 0;
            while (value != 0 && index < LimbCount)
            {
                limbs[index] = static_cast<Limb>(value & Implementation::LimbMaxValue);
                value >>= Implementation::LimbBits;
                ++index;
            }
            MaskAndSignExtend();
        }

        /// <summary>由 BigInt 转换（超出 Bits 的部分截断，等价于模 2^Bits）</summary>
        /// <param name="value">任意精度整数，零直接得到定宽零值。</param>
        /// <returns>保留低 <c>Bits</c> 位的定宽值，高位按补码回绕丢弃。</returns>
        static FixedBigInt FromBigInt(const BigInt& value)
        {
            FixedBigInt result;
            if (value.Sign() == 0)
            {
                return result;
            }
            result.AssignFromBigInt(value);
            return result;
        }

        /// <summary>转为动态 BigInt</summary>
        /// <returns>数值相等的动态整数，按最高位还原符号；零返回 0。</returns>
        /// <remarks>当前实现经十进制字符串中转，故转换路径上会多一次格式化与解析开销。</remarks>
        [[nodiscard]] BigInt ToBigInt() const
        {
            Limb magnitudeBuffer[LimbCount];
            bool isNegative = false;
            SizeType count = Decompose(magnitudeBuffer, isNegative);

            BigInt result;
            Implementation::LimbList vectorValue;
            vectorValue.Resize(count);
            std::memcpy(vectorValue.Data(), magnitudeBuffer, count * Implementation::LimbBytes);

            // 借助公开接口组装：从十进制串重建（仅在转换路径上付出代价）
            Collections::List<char> digits;
            Implementation::BigIntCore::ToDecimal(Implementation::LimbSpan(vectorValue.Data(), vectorValue.Count()), digits);
            if (isNegative && digits.Count() > 0)
            {
                Collections::List<char> signedDigits;
                signedDigits.PushBack('-');
                for (SizeType i = 0; i < digits.Count(); ++i)
                {
                    signedDigits.PushBack(digits[i]);
                }
                digits = std::move(signedDigits);
            }
            BigInt parsed;
            BigInt::Parse(String(digits.Data(), digits.Count()), parsed);
            return parsed;
        }

    private:
        /// <summary>把动态整数按模 2^Bits 写入当前对象。</summary>
        /// <param name="value">源整数；内部经十进制字符串中转以复用精确解析。</param>
        void AssignFromBigInt(const BigInt& value)
        {
            // 通过十进制字符串做一次精确的中转（仅在跨类型转换时发生）
            String text = value.ToString();
            Collections::List<char> buffer;
            buffer.Resize(text.Length() + 1);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                buffer[i] = text[i];
            }
            buffer[text.Length()] = '\0';

            Implementation::LimbList parsed;
            SizeType start = (buffer[0] == '-') ? 1 : 0;
            bool isNegative = (buffer[0] == '-');
            Implementation::BigIntCore::FromDecimal(buffer.Data() + start, text.Length() - start, parsed);
            ComposeFrom(parsed.Data(), parsed.Count(), isNegative);
        }

    public:
        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>判断最高位（符号位）是否为 1。</summary>
        /// <returns>按补码表示为负数时 true，否则 false。</returns>
        [[nodiscard]] bool IsNegative() const noexcept
        {
            return ((limbs[TopLimbIndex] >> TopBitIndex) & 1) != 0;
        }

        /// <summary>判断所有 limb 是否全为零。</summary>
        /// <returns>定宽值为零时 true，否则 false。</returns>
        [[nodiscard]] bool IsZero() const noexcept
        {
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                if (limbs[i] != 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>返回定宽值的符号。</summary>
        /// <returns>零返回 0，最高位为 1 返回 -1，其余返回 1。</returns>
        [[nodiscard]] int Sign() const noexcept
        {
            if (IsZero())
            {
                return 0;
            }
            return IsNegative() ? -1 : 1;
        }

        /// <summary>读取底层小端 limb 数组的只读视图。</summary>
        /// <returns>指向内部数组的指针，元素个数由 <c>LimbCount</c> 给出，内容为补码表示。</returns>
        [[nodiscard]] const Limb* Data() const noexcept
        {
            return limbs;
        }

        /// <summary>提供底层小端 limb 数组的可写访问。</summary>
        /// <returns>指向内部数组的指针；直接修改后须自行维持补码不变式。</returns>
        [[nodiscard]] Limb* Data() noexcept
        {
            return limbs;
        }

        /// <summary>读取补码表示中指定位置的比特。</summary>
        /// <param name="index">从 0 起的比特序号；大于等于 <c>Bits</c> 时按符号位返回。</param>
        /// <returns>该位为 1 时 true；负数的高位按符号扩展返回 true。</returns>
        [[nodiscard]] bool GetBit(SizeType index) const noexcept
        {
            if (index >= Bits)
            {
                return IsNegative();
            }
            return ((limbs[index / Implementation::LimbBits] >> (index % Implementation::LimbBits)) & 1) != 0;
        }

        // --------------------------------------------------------------------
        // 算术（补码，自动回绕）
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator+(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;
            Limb carry = 0;
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(limbs[i]) + other.limbs[i] + carry;
                result.limbs[i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> Implementation::LimbBits);
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator-() const noexcept
        {
            FixedBigInt result;
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                result.limbs[i] = static_cast<Limb>(~limbs[i]);
            }
            Limb carry = 1;
            for (SizeType i = 0; i < LimbCount && carry != 0; ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(result.limbs[i]) + carry;
                result.limbs[i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> Implementation::LimbBits);
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator-(const FixedBigInt& other) const noexcept
        {
            return *this + (-other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator*(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;

            Limb magnitudeA[LimbCount];
            Limb magnitudeB[LimbCount];
            bool negativeA = false;
            bool negativeB = false;
            SizeType countA = Decompose(magnitudeA, negativeA);
            SizeType countB = other.Decompose(magnitudeB, negativeB);

            if (countA == 0 || countB == 0)
            {
                return result;
            }

            Limb product[LimbCount];
            SizeType used = Implementation::BigIntCore::MultiplyFixed(
                product, LimbCount,
                Implementation::LimbSpan(magnitudeA, countA),
                Implementation::LimbSpan(magnitudeB, countB));

            result.ComposeFrom(product, used, negativeA != negativeB);
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator/(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;

            Limb magnitudeA[LimbCount];
            Limb magnitudeB[LimbCount];
            bool negativeA = false;
            bool negativeB = false;
            SizeType countA = Decompose(magnitudeA, negativeA);
            SizeType countB = other.Decompose(magnitudeB, negativeB);

            if (countA == 0 || countB == 0)
            {
                return result;   // 除零：返回 0
            }

            Limb quotient[LimbCount];
            Limb remainder[LimbCount];
            Implementation::BigIntCore::DivideFixed(quotient, LimbCount, remainder, LimbCount,
                                            Implementation::LimbSpan(magnitudeA, countA),
                                            Implementation::LimbSpan(magnitudeB, countB));

            // 补码除法向零截断；MIN / -1 在定宽下回绕为 MIN
            result.ComposeFrom(quotient, LimbCount, negativeA != negativeB);
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator%(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;

            Limb magnitudeA[LimbCount];
            Limb magnitudeB[LimbCount];
            bool negativeA = false;
            bool negativeB = false;
            SizeType countA = Decompose(magnitudeA, negativeA);
            SizeType countB = other.Decompose(magnitudeB, negativeB);

            if (countA == 0 || countB == 0)
            {
                return result;
            }

            Limb quotient[LimbCount];
            Limb remainder[LimbCount];
            Implementation::BigIntCore::DivideFixed(quotient, LimbCount, remainder, LimbCount,
                                            Implementation::LimbSpan(magnitudeA, countA),
                                            Implementation::LimbSpan(magnitudeB, countB));

            result.ComposeFrom(remainder, LimbCount, negativeA);
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator<<(SizeType bits) const noexcept
        {
            FixedBigInt result = *this;
            if (bits == 0)
            {
                return result;
            }
            if (bits >= Bits)
            {
                std::memset(static_cast<void*>(result.limbs), 0, LimbCount * Implementation::LimbBytes);
                return result;
            }
            Implementation::BigIntCore::ShiftLeftBitsInPlace(result.limbs, LimbCount, bits);
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>算术右移（符号位填充）</summary>
        [[nodiscard]] FixedBigInt operator>>(SizeType bits) const noexcept
        {
            FixedBigInt result = *this;
            if (bits == 0)
            {
                return result;
            }
            bool isNegative = IsNegative();
            if (bits >= Bits)
            {
                std::memset(static_cast<void*>(result.limbs), 0, LimbCount * Implementation::LimbBytes);
                if (isNegative)
                {
                    for (SizeType i = 0; i < LimbCount; ++i)
                    {
                        result.limbs[i] = Implementation::LimbMaxValue;
                    }
                    result.MaskAndSignExtend();
                }
                return result;
            }

            Implementation::BigIntCore::ShiftRightBitsInPlace(result.limbs, LimbCount, bits);
            if (isNegative)
            {
                // 把空出来的高 bits 位填 1
                for (SizeType index = Bits - bits; index < Bits; ++index)
                {
                    result.limbs[index / Implementation::LimbBits] |=
                        static_cast<Limb>(static_cast<Limb>(1) << (index % Implementation::LimbBits));
                }
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator&(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                result.limbs[i] = static_cast<Limb>(limbs[i] & other.limbs[i]);
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator|(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                result.limbs[i] = static_cast<Limb>(limbs[i] | other.limbs[i]);
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator^(const FixedBigInt& other) const noexcept
        {
            FixedBigInt result;
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                result.limbs[i] = static_cast<Limb>(limbs[i] ^ other.limbs[i]);
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>~</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigInt operator~() const noexcept
        {
            FixedBigInt result;
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                result.limbs[i] = static_cast<Limb>(~limbs[i]);
            }
            result.MaskAndSignExtend();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator+=(const FixedBigInt& other) noexcept { *this = *this + other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator-=(const FixedBigInt& other) noexcept { *this = *this - other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator*=(const FixedBigInt& other) noexcept { *this = *this * other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator/=(const FixedBigInt& other) noexcept { *this = *this / other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator%=(const FixedBigInt& other) noexcept { *this = *this % other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator<<=(SizeType bits) noexcept { *this = *this << bits; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        FixedBigInt& operator>>=(SizeType bits) noexcept { *this = *this >> bits; return *this; }

        // --------------------------------------------------------------------
        // 比较（补码序：同号时按无符号 limb 比较即可）
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const FixedBigInt& other) const noexcept
        {
            for (SizeType i = 0; i < LimbCount; ++i)
            {
                if (limbs[i] != other.limbs[i])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const FixedBigInt& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const FixedBigInt& other) const noexcept
        {
            bool thisNegative = IsNegative();
            bool otherNegative = other.IsNegative();
            if (thisNegative != otherNegative)
            {
                return thisNegative;
            }
            for (SizeType i = LimbCount; i > 0; --i)
            {
                if (limbs[i - 1] != other.limbs[i - 1])
                {
                    return limbs[i - 1] < other.limbs[i - 1];
                }
            }
            return false;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(const FixedBigInt& other) const noexcept
        {
            return !(other < *this);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(const FixedBigInt& other) const noexcept
        {
            return other < *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(const FixedBigInt& other) const noexcept
        {
            return !(*this < other);
        }

        // --------------------------------------------------------------------
        // 字符串
        // --------------------------------------------------------------------
        /// <summary>先转为动态 <c>BigInt</c> 再输出十进制，按最高位还原数值符号。</summary>
        /// <returns>带符号十进制文本，零写作 "0"。</returns>
        [[nodiscard]] String ToString() const
        {
            return ToBigInt().ToString();
        }

        /// <summary>按底层补码 limb 输出大写十六进制，不附加负号。</summary>
        /// <returns>十六进制文本，前导零被省略；零写作 "0"，负数呈现为补码形式。</returns>
        [[nodiscard]] String ToHexString() const
        {
            static const char* hexDigits = "0123456789ABCDEF";
            Collections::List<char> output;
            SizeType digitsPerLimb = Implementation::LimbBits / 4;

            bool leading = true;
            for (SizeType i = LimbCount; i > 0; --i)
            {
                Limb value = limbs[i - 1];
                for (SizeType j = digitsPerLimb; j > 0; --j)
                {
                    UInt32 nibble = static_cast<UInt32>((value >> ((j - 1) * 4)) & 0xF);
                    if (leading && nibble == 0)
                    {
                        continue;
                    }
                    leading = false;
                    output.PushBack(hexDigits[nibble]);
                }
            }
            if (output.IsEmpty())
            {
                output.PushBack('0');
            }
            return String(output.Data(), output.Count());
        }
    };

    // ------------------------------------------------------------------------
    // 常用定宽别名
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>Int128Fixed</c>：等价于声明中的目标类型。</summary>
    using Int128Fixed = FixedBigInt<128>;
    /// <summary>别名 <c>Int256Fixed</c>：等价于声明中的目标类型。</summary>
    using Int256Fixed = FixedBigInt<256>;
    /// <summary>别名 <c>Int512Fixed</c>：等价于声明中的目标类型。</summary>
    using Int512Fixed = FixedBigInt<512>;


    // ------------------------------------------------------------------------
    // 与 .NET 对齐的别名：System.Numerics.BigInteger
    // 本库内部统一用 BigInt，别名只为让 C# 迁移过来的代码读起来更自然。
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>BigInteger</c>：等价于声明中的目标类型。</summary>
    using BigInteger = BigInt;
}  // namespace ASL::Mathematics

// ============================================================================
//  ASL::Hash 特化
// ============================================================================
namespace ASL
{
    template <>
    /// <summary>类型 <c>Hash</c>：职责与用法见下列公开成员。</summary>
    struct Hash<ASL::Mathematics::BigInt>
    {
        /// <summary>哈希函子，转发到 <c>BigInt::GetHash</c>。</summary>
        /// <param name="value">待哈希的整数。</param>
        /// <returns>由幅值字节计算的哈希值；正负同幅值得到相同哈希。</returns>
        [[nodiscard]] SizeType operator()(const ASL::Mathematics::BigInt& value) const noexcept
        {
            return value.GetHash();
        }
    };
}
