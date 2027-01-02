#pragma once

// ============================================================================
//  ASL/Decimal.h
//  eXtension Class Library —— 十进制数值类型
//
//  对应 .NET 的四个十进制数值类型：
//    * Decimal     System.Decimal：96 位整数尾数 + 符号 + 0..28 的小数位数，
//                  没有 NaN / Infinity，溢出抛 OverflowException。
//    * Decimal32   System.Numerics.Decimal32  （IEEE 754-2019 decimal32，P=7）
//    * Decimal64   System.Numerics.Decimal64  （decimal64，P=16）
//    * Decimal128  System.Numerics.Decimal128 （decimal128，P=34）
//                  三者都用 IEEE 的 BID（Binary Integer Decimal）位模式，
//                  支持 ±0 / ±Infinity / NaN，采用 round-half-even。
//
//  实现要点
//  --------------------------------------------------------------------------
//  1. 全部运算都在一个 1024 位（32 × UInt32）的定点整数内核上做**精确**计算，
//     最后只舍入一次。加减法按较小指数对齐，乘除法用长除法同时拿到商和余数，
//     余数作为 sticky 参与银行家舍入——这是 IEEE 十进制浮点正确舍入的关键。
//  2. 1024 位是按最坏情形选定的：decimal128 的 FMA 中间结果最多
//     34 + 34 = 68 位尾数，加上指数对齐最多 150 位，合计 218 位十进制
//     （≈724 bit），留有余量。指数差过大时用「粘性位」封顶，不会为了对齐
//     去分配上万位的整数。
//  3. BID 位模式与 .NET / IEEE 完全兼容：GetBits / FromBits 出来的位串可以
//     直接与其他实现互操作；非法尾数（> 10^P - 1）按标准视为 0。IEEE 十进制
//     允许同值 cohort（1 = 1.0 = 1000000E-6），零的量子指数也可任选，因此
//     运算结果的位模式在「除零 / 乘零 / 有限数÷无穷」等场景可能与别的库不同，
//     但数值与符号完全一致；比较、哈希都按规范化后的数值处理。
//  4. 舍入只做一次：精度裁剪与次正规 clamp 合并成一次「除以 10^D 取整」，
//     避免双重舍入在次正规 FMA 上产生 1 ulp 偏差。
//  5. 不依赖 __int128，MSVC 的可移植后端与 clang 的原生后端走同一份代码。
// ============================================================================

#include "Core/Types.h"
#include "Runtime/Exceptions.h"
#include "String.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <type_traits>

namespace ASL
{
    // MidpointRounding 定义在 Core/Types.h（Math / MathF / Decimal 共用）
    namespace DecimalDetail
    {
        // ====================================================================
        //  BigUInt —— 定点宽度无符号整数（小端 limb，只实现十进制运算需要的部分）
        // ====================================================================
        /// <summary>类型 <c>BigUInt</c>：职责与用法见下列公开成员。</summary>
        struct BigUInt
        {
            /// <summary>字段 <c>LimbCount</c>：保存所属类型的状态。</summary>
            static constexpr int LimbCount = 32;                    // 1024 bit
            /// <summary>总位宽，固定为 1024。</summary>
            static constexpr int BitCount = LimbCount * 32;
            /// <summary>字段 <c>DigitCapacity</c>：保存所属类型的状态。</summary>
            static constexpr int DigitCapacity = 320;               // 10^308 < 2^1024

            /// <summary>字段 <c>limbs</c>：保存所属类型的状态。</summary>
            UInt32 limbs[LimbCount];

            /// <summary>零初始化构造，所有 limb 置 0。</summary>
            constexpr BigUInt() noexcept
                : limbs{}
            {}

            /// <summary>由一个 64 位整数构造大整数。</summary>
            /// <param name="value">要转换的非负整数，分别填入低两个 limb。</param>
            /// <returns>对应的 <c>BigUInt</c>。</returns>
            [[nodiscard]] static inline BigUInt FromUInt64(UInt64 value) noexcept
            {
                BigUInt result;
                result.limbs[0] = static_cast<UInt32>(value);
                result.limbs[1] = static_cast<UInt32>(value >> 32);
                return result;
            }

            /// <summary>判断所有 limb 是否都为 0。</summary>
            /// <returns>数值为零返回 true。</returns>
            [[nodiscard]] bool IsZero() const noexcept
            {
                for (int i = 0; i < LimbCount; ++i)
                {
                    if (limbs[i] != 0) { return false; }
                }
                return true;
            }

            /// <summary>判断最低位是否为 1，供银行家舍入判断奇偶。</summary>
            /// <returns>奇数返回 true。</returns>
            [[nodiscard]] bool IsOdd() const noexcept
            {
                return (limbs[0] & 1u) != 0u;
            }

            /// <summary>取低 64 位。</summary>
            /// <returns>由低两个 limb 拼成的 64 位值。</returns>
            [[nodiscard]] UInt64 LowUInt64() const noexcept
            {
                return static_cast<UInt64>(limbs[0]) | (static_cast<UInt64>(limbs[1]) << 32);
            }

            /// <summary>从最高 limb 向低位逐位比较两个大整数。</summary>
            /// <param name="left">左操作数。</param>
            /// <param name="right">右操作数。</param>
            /// <returns>left 较小返回 -1，相等返回 0，较大返回 1。</returns>
            [[nodiscard]] static int Compare(const BigUInt& left, const BigUInt& right) noexcept
            {
                for (int i = LimbCount - 1; i >= 0; --i)
                {
                    if (left.limbs[i] != right.limbs[i])
                    {
                        return left.limbs[i] < right.limbs[i] ? -1 : 1;
                    }
                }
                return 0;
            }

            /// <summary>逐 limb 带进位相加。</summary>
            /// <param name="left">左操作数。</param>
            /// <param name="right">右操作数。</param>
            /// <returns>两数之和；超出 1024 位的高位进位被丢弃。</returns>
            [[nodiscard]] static inline BigUInt Add(const BigUInt& left, const BigUInt& right) noexcept
            {
                BigUInt result;
                UInt64 carry = 0;
                for (int i = 0; i < LimbCount; ++i)
                {
                    const UInt64 sum = static_cast<UInt64>(left.limbs[i]) + right.limbs[i] + carry;
                    result.limbs[i] = static_cast<UInt32>(sum);
                    carry = sum >> 32;
                }
                return result;
            }

            /// <summary>要求 left &gt;= right</summary>
            /// <param name="left">被减数，须不小于 right。</param>
            /// <param name="right">减数。</param>
            /// <returns>差值 left - right；调用方须保证结果为非负。</returns>
            [[nodiscard]] static inline BigUInt Subtract(const BigUInt& left, const BigUInt& right) noexcept
            {
                BigUInt result;
                UInt64 borrow = 0;
                for (int i = 0; i < LimbCount; ++i)
                {
                    const UInt64 wide = static_cast<UInt64>(left.limbs[i]) - right.limbs[i] - borrow;
                    result.limbs[i] = static_cast<UInt32>(wide);
                    borrow = (wide >> 63) & 1u;
                }
                return result;
            }

            /// <summary>原地乘以一个 32 位因子。</summary>
            /// <param name="factor">乘数。</param>
            /// <remarks><para>结果原地写回；超出 1024 位的进位被丢弃。</para></remarks>
            void MultiplySmall(UInt32 factor) noexcept
            {
                UInt64 carry = 0;
                for (int i = 0; i < LimbCount; ++i)
                {
                    const UInt64 product = static_cast<UInt64>(limbs[i]) * factor + carry;
                    limbs[i] = static_cast<UInt32>(product);
                    carry = product >> 32;
                }
            }

            /// <summary>原地加上一个小整数，遇进位继续向高位传播。</summary>
            /// <param name="value">加数。</param>
            void AddSmall(UInt32 value) noexcept
            {
                UInt64 carry = value;
                for (int i = 0; i < LimbCount && carry != 0; ++i)
                {
                    const UInt64 sum = static_cast<UInt64>(limbs[i]) + carry;
                    limbs[i] = static_cast<UInt32>(sum);
                    carry = sum >> 32;
                }
            }

            /// <summary>原地除以小整数，返回余数</summary>
            /// <param name="divisor">除数，必须非零。</param>
            /// <returns>除法余数，范围 [0, divisor)。</returns>
            UInt32 DivideSmall(UInt32 divisor) noexcept
            {
                UInt64 remainder = 0;
                for (int i = LimbCount - 1; i >= 0; --i)
                {
                    const UInt64 current = (remainder << 32) | limbs[i];
                    limbs[i] = static_cast<UInt32>(current / divisor);
                    remainder = current % divisor;
                }
                return static_cast<UInt32>(remainder);
            }

            /// <summary>原地乘以 10 的 count 次方，逐次调用 <c>MultiplySmall(10)</c>。</summary>
            /// <param name="count">10 的指数，须非负；为 0 时不改变数值。</param>
            void MultiplyPow10(int count) noexcept
            {
                for (int i = 0; i < count; ++i)
                {
                    MultiplySmall(10);
                }
            }

            /// <summary>乘 10^count，一旦超出 384 位就返回 false</summary>
            /// <param name="count">10 的指数，须非负。</param>
            /// <returns>乘法成功返回 true；中途位宽接近上限则放弃并返回 false。</returns>
            [[nodiscard]] bool TryMultiplyPow10(int count) noexcept
            {
                for (int i = 0; i < count; ++i)
                {
                    const int top = BitLength();
                    if (top > BitCount - 4) { return false; }
                    MultiplySmall(10);
                }
                return true;
            }

            /// <summary>计算数值的二进制有效位长度。</summary>
            /// <returns>最高置位的下标加 1；零返回 0。</returns>
            [[nodiscard]] int BitLength() const noexcept
            {
                for (int i = LimbCount - 1; i >= 0; --i)
                {
                    if (limbs[i] == 0) { continue; }
                    UInt32 value = limbs[i];
                    int bits = 0;
                    while (value != 0) { ++bits; value >>= 1; }
                    return i * 32 + bits;
                }
                return 0;
            }

            /// <summary>读取指定下标处的一位。</summary>
            /// <param name="index">位下标，从 0 起；越界返回 false。</param>
            /// <returns>该位为 1 返回 true。</returns>
            [[nodiscard]] bool TestBit(int index) const noexcept
            {
                if (index < 0 || index >= BitCount) { return false; }
                return ((limbs[index / 32] >> (index % 32)) & 1u) != 0u;
            }

            /// <summary>把指定位置为 1。</summary>
            /// <param name="index">位下标，从 0 起；越界时忽略。</param>
            void SetBit(int index) noexcept
            {
                if (index < 0 || index >= BitCount) { return; }
                limbs[index / 32] |= (1u << (index % 32));
            }

            /// <summary>把指定位置为 0。</summary>
            /// <param name="index">位下标，从 0 起；越界时忽略。</param>
            void ClearBit(int index) noexcept
            {
                if (index < 0 || index >= BitCount) { return; }
                limbs[index / 32] &= ~(1u << (index % 32));
            }

            /// <summary>逻辑左移，跨 limb 搬运位。</summary>
            /// <param name="bits">移动位数；非正返回原值，不小于位宽返回零。</param>
            /// <returns>左移后的新数值。</returns>
            [[nodiscard]] BigUInt ShiftLeft(int bits) const noexcept
            {
                BigUInt result;
                if (bits <= 0) { return *this; }
                if (bits >= BitCount) { return result; }
                const int limbShift = bits / 32;
                const int bitShift = bits % 32;
                for (int i = LimbCount - 1; i >= limbShift; --i)
                {
                    UInt64 value = static_cast<UInt64>(limbs[i - limbShift]) << bitShift;
                    if (bitShift > 0 && i - limbShift - 1 >= 0)
                    {
                        value |= static_cast<UInt64>(limbs[i - limbShift - 1]) >> (32 - bitShift);
                    }
                    result.limbs[i] = static_cast<UInt32>(value);
                }
                return result;
            }

            /// <summary>逻辑右移，跨 limb 搬运位。</summary>
            /// <param name="bits">移动位数；非正返回原值，不小于位宽返回零。</param>
            /// <returns>右移后的新数值。</returns>
            [[nodiscard]] BigUInt ShiftRight(int bits) const noexcept
            {
                BigUInt result;
                if (bits <= 0) { return *this; }
                if (bits >= BitCount) { return result; }
                const int limbShift = bits / 32;
                const int bitShift = bits % 32;
                for (int i = 0; i + limbShift < LimbCount; ++i)
                {
                    UInt64 value = static_cast<UInt64>(limbs[i + limbShift]) >> bitShift;
                    if (bitShift > 0 && i + limbShift + 1 < LimbCount)
                    {
                        value |= static_cast<UInt64>(limbs[i + limbShift + 1]) << (32 - bitShift);
                    }
                    result.limbs[i] = static_cast<UInt32>(value);
                }
                return result;
            }

            /// <summary>读取 [position, position + count) 共 count 位；count 必须 &lt;= 64</summary>
            /// <param name="position">起始位下标。</param>
            /// <param name="count">读取位数，超过 64 时按 64 处理。</param>
            /// <returns>提取出的位，低位对齐到返回值的第 0 位。</returns>
            [[nodiscard]] UInt64 Extract(int position, int count) const noexcept
            {
                UInt64 result = 0;
                if (count > 64) { count = 64; }
                for (int i = 0; i < count; ++i)
                {
                    if (TestBit(position + i)) { result |= (1ull << i); }
                }
                return result;
            }

            /// <summary>读取任意宽度的位域（返回低位对齐的大整数）</summary>
            /// <param name="position">起始位下标。</param>
            /// <param name="count">位域宽度。</param>
            /// <returns>由这 count 位构成的大整数，低位对齐。</returns>
            [[nodiscard]] BigUInt ExtractField(int position, int count) const noexcept
            {
                BigUInt result = ShiftRight(position);
                for (int i = 0; i < LimbCount; ++i)
                {
                    const int remaining = count - i * 32;
                    if (remaining <= 0)
                    {
                        result.limbs[i] = 0;
                    }
                    else if (remaining < 32)
                    {
                        result.limbs[i] &= (1u << remaining) - 1u;
                    }
                }
                return result;
            }

            /// <summary>逐 limb 按位或，用于 BID 编码拼接字段。</summary>
            /// <param name="left">左操作数。</param>
            /// <param name="right">右操作数。</param>
            /// <returns>按位或的结果。</returns>
            [[nodiscard]] static BigUInt Or(const BigUInt& left, const BigUInt& right) noexcept
            {
                BigUInt result;
                for (int i = 0; i < LimbCount; ++i)
                {
                    result.limbs[i] = left.limbs[i] | right.limbs[i];
                }
                return result;
            }

            /// <summary>384 位截断乘法：调用方保证乘积放得下</summary>
            /// <param name="left">左乘数。</param>
            /// <param name="right">右乘数。</param>
            /// <returns>乘积；超出 1024 位的高位被截断。</returns>
            [[nodiscard]] static BigUInt Multiply(const BigUInt& left, const BigUInt& right) noexcept
            {
                BigUInt result;
                for (int i = 0; i < LimbCount; ++i)
                {
                    if (left.limbs[i] == 0) { continue; }
                    UInt64 carry = 0;
                    for (int j = 0; i + j < LimbCount; ++j)
                    {
                        const UInt64 current = static_cast<UInt64>(left.limbs[i]) * right.limbs[j]
                                             + result.limbs[i + j] + carry;
                        result.limbs[i + j] = static_cast<UInt32>(current);
                        carry = current >> 32;
                    }
                }
                return result;
            }

            /// <summary>逐位长除法，同时得到商与余数</summary>
            static void DivMod(const BigUInt& numerator, const BigUInt& denominator,
                               BigUInt& quotient, BigUInt& remainder)
            {
                quotient = BigUInt();
                remainder = BigUInt();
                if (denominator.IsZero())
                {
                    ASL_THROW(Runtime::DivideByZeroException, String("Decimal: division by zero."));
                }
                const int length = numerator.BitLength();
                for (int i = length - 1; i >= 0; --i)
                {
                    remainder = remainder.ShiftLeft(1);
                    if (numerator.TestBit(i)) { remainder.limbs[0] |= 1u; }
                    if (Compare(remainder, denominator) >= 0)
                    {
                        remainder = Subtract(remainder, denominator);
                        quotient.SetBit(i);
                    }
                }
            }

            /// <summary>转成十进制数字串（高位在前）；零返回单个 '0'</summary>
            /// <param name="output">接收数字的目标缓冲，不写入结尾的 null。</param>
            /// <param name="capacity">缓冲容量，写入位数不超过该值。</param>
            /// <returns>实际写出的数字个数，范围 [1, capacity]。</returns>
            [[nodiscard]] int ToDigits(char* output, int capacity) const noexcept
            {
                BigUInt copy = *this;
                char reversed[DigitCapacity];
                int count = 0;
                while (!copy.IsZero() && count < capacity && count < DigitCapacity)
                {
                    reversed[count++] = static_cast<char>('0' + copy.DivideSmall(10));
                }
                if (count == 0)
                {
                    output[0] = '0';
                    return 1;
                }
                for (int i = 0; i < count; ++i)
                {
                    output[i] = reversed[count - 1 - i];
                }
                return count;
            }

            /// <summary>由十进制数字串构造大整数。</summary>
            /// <param name="digits">数字字符数组，每元素应在 '0'..'9'。</param>
            /// <param name="count">要读取的字符数。</param>
            /// <returns>对应数值；出错行为由调用方保证输入合法。</returns>
            [[nodiscard]] static BigUInt FromDigits(const char* digits, int count) noexcept
            {
                BigUInt result;
                for (int i = 0; i < count; ++i)
                {
                    result.MultiplySmall(10);
                    result.AddSmall(static_cast<UInt32>(digits[i] - '0'));
                }
                return result;
            }
        };

        /// <summary>计算大整数的十进制位数。</summary>
        /// <param name="value">待测量的大整数。</param>
        /// <returns>十进制数字个数；零为 1。</returns>
        [[nodiscard]] inline int DigitCount(const BigUInt& value) noexcept
        {
            char buffer[BigUInt::DigitCapacity];
            return value.ToDigits(buffer, BigUInt::DigitCapacity);
        }

        /// <summary>计算 10 的 exponent 次方。</summary>
        /// <param name="exponent">非负指数。</param>
        /// <returns>值为 10^exponent 的大整数。</returns>
        [[nodiscard]] inline BigUInt Pow10(int exponent) noexcept
        {
            BigUInt result = BigUInt::FromUInt64(1);
            result.MultiplyPow10(exponent);
            return result;
        }

        // ====================================================================
        //  十进制舍入内核
        // ====================================================================

        /// <summary>
        /// 从右端丢弃 drop 位十进制数字（等价于除以 10^drop 后舍入到整数），
        /// 就地更新 digits / count / exponent。tail 表示数字串之后还有非零尾数。
        /// </summary>
        inline void DropRightDigits(char* digits, int& count, int& exponent, int drop,
                                    bool& tail, bool negative, MidpointRounding mode) noexcept
        {
            if (drop <= 0) { return; }

            const char firstFraction = (drop <= count) ? digits[count - drop] : '0';
            bool restNonzero = false;
            if (drop <= count)
            {
                for (int i = count - drop + 1; i < count; ++i)
                {
                    if (digits[i] != '0') { restNonzero = true; break; }
                }
            }
            else
            {
                for (int i = 0; i < count; ++i)
                {
                    if (digits[i] != '0') { restNonzero = true; break; }
                }
            }
            if (tail) { restNonzero = true; }
            const char lastKept = (drop < count) ? digits[count - drop - 1] : '0';
            const bool discarded = (firstFraction != '0') || restNonzero || tail;

            bool increment = false;
            switch (mode)
            {
                case MidpointRounding::ToEven:
                    if (firstFraction > '5') { increment = true; }
                    else if (firstFraction == '5')
                    {
                        if (restNonzero) { increment = true; }
                        else { increment = ((lastKept - '0') & 1) != 0; }
                    }
                    break;
                case MidpointRounding::AwayFromZero:
                    increment = (firstFraction >= '5');
                    break;
                case MidpointRounding::ToZero:
                    break;
                case MidpointRounding::ToNegativeInfinity:
                    increment = negative && discarded;
                    break;
                case MidpointRounding::ToPositiveInfinity:
                    increment = !negative && discarded;
                    break;
                default:
                    break;
            }

            const int keep = (drop < count) ? count - drop : 0;
            exponent += drop;
            if (keep == 0)
            {
                digits[0] = '0';
                count = 1;
            }
            else
            {
                count = keep;
            }

            if (increment)
            {
                int i = count - 1;
                while (i >= 0 && digits[i] == '9')
                {
                    digits[i] = '0';
                    --i;
                }
                if (i >= 0)
                {
                    digits[i] = static_cast<char>(digits[i] + 1);
                }
                else
                {
                    // 999...9 -> 100...0：保留位数不变，指数再进一位
                    digits[0] = '1';
                    for (int j = 1; j < count; ++j) { digits[j] = '0'; }
                    ++exponent;
                }
            }
            tail = false;
        }

        /// <summary>类型 <c>RoundedNumber</c>：职责与用法见下列公开成员。</summary>
        struct RoundedNumber
        {
            /// <summary>结果是否为负。</summary>
            bool negative = false;
            /// <summary>是否因超出可表示范围而上溢。</summary>
            bool overflow = false;
            /// <summary>舍入后的尾数。</summary>
            BigUInt coefficient;
            /// <summary>舍入后的十进制指数。</summary>
            int exponent = 0;
        };

        /// <summary>
        /// 把精确值 (-1)^negative * coefficient * 10^exponent 舍入成
        /// P 位有效数字、量子指数落在 [etiny, maxQuantum] 的规范形式。
        /// </summary>
        [[nodiscard]] inline RoundedNumber RoundExact(
            bool negative, BigUInt coefficient, int exponent, bool tail,
            int preferredExponent, int precision, int etiny, int maxQuantum,
            MidpointRounding mode = MidpointRounding::ToEven) noexcept
        {
            RoundedNumber result;
            result.negative = negative;

            char digits[BigUInt::DigitCapacity];
            int count = coefficient.ToDigits(digits, BigUInt::DigitCapacity);
            const bool isZero = (count == 1 && digits[0] == '0');

            // 只舍入一次：精度裁剪与次正规 clamp 都等价于「除以 10^D 后取整」，
            // 分两次做会产生双重舍入（次正规 FMA 的 1 ulp 误差就是这么来的）。
            const int precisionDrop = count - precision;
            const int subnormalDrop = etiny - exponent;
            const int drop = precisionDrop > subnormalDrop ? precisionDrop : subnormalDrop;
            if (drop > 0)
            {
                DropRightDigits(digits, count, exponent, drop, tail, negative, mode);
            }
            if (exponent > maxQuantum)
            {
                const int extra = exponent - maxQuantum;
                exponent = maxQuantum;
                if (isZero)
                {
                    // 零没有量级，指数直接夹到上限即可
                }
                else if (extra >= precision || count + extra > precision)
                {
                    result.overflow = true;
                    return result;
                }
                else
                {
                    for (int i = 0; i < extra; ++i) { digits[count + i] = '0'; }
                    count += extra;
                }
            }

            // 除法的理想指数：在不损失有效数字的前提下剥离尾随零。
            // 但不能把指数推过 maxQuantum —— BID 的指数字段最多只能存到
            // Emax-(P-1)，越界时正确的 cohort 是「填满 P 位尾数 + 指数封顶」
            // （例如 decimal32 的 1E+96 必须编码成 1000000E+90）。
            if (!isZero && preferredExponent > exponent)
            {
                while (exponent < preferredExponent && exponent < maxQuantum
                       && count > 1 && digits[count - 1] == '0')
                {
                    --count;
                    ++exponent;
                }
            }

            result.coefficient = BigUInt::FromDigits(digits, count);
            result.exponent = exponent;
            return result;
        }

        // ====================================================================
        //  十进制字面量解析（Decimal 与 IEEE 十进制共用）
        // ====================================================================
        /// <summary>类型 <c>NumberKind</c>：职责与用法见下列公开成员。</summary>
        enum class NumberKind : UInt8
        {
            /// <summary>枚举值 <c>Invalid</c>。</summary>
            Invalid,
            /// <summary>枚举值 <c>Finite</c>。</summary>
            Finite,
            /// <summary>枚举值 <c>NaN</c>。</summary>
            NaN,
            /// <summary>枚举值 <c>Infinity</c>。</summary>
            Infinity,
        };

        /// <summary>类型 <c>ParsedNumber</c>：职责与用法见下列公开成员。</summary>
        struct ParsedNumber
        {
            /// <summary>解析结果的类别（非法/有限/NaN/无穷）。</summary>
            NumberKind kind = NumberKind::Invalid;
            /// <summary>符号是否为负。</summary>
            bool negative = false;
            /// <summary>解析出的尾数（不含符号与指数）。</summary>
            BigUInt coefficient;
            /// <summary>十进制指数。</summary>
            int exponent = 0;
            /// <summary>字段 <c>tail</c>：保存所属类型的状态。</summary>
            bool tail = false;  // 超长有效数字被截断，且被截掉的部分非零
        };

        /// <summary>判断字符是否为 ASCII 数字。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>在 '0'..'9' 返回 true。</returns>
        [[nodiscard]] inline bool IsAsciiDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        /// <summary>判断是否为 ASCII 空白（空格、制表、换行、回车）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] inline bool IsAsciiSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\n' || value == '\r';
        }

        /// <summary>把 ASCII 小写字母转成大写，其余字符不变。</summary>
        /// <param name="value">待转换字符。</param>
        /// <returns>大写形式或非字母原值。</returns>
        [[nodiscard]] inline char ToUpperAscii(char value) noexcept
        {
            return (value >= 'a' && value <= 'z') ? static_cast<char>(value - 'a' + 'A') : value;
        }

        /// <summary>跳过字符串开头的空白。</summary>
        /// <param name="text">以 null 结尾的字符串，可为 null。</param>
        /// <returns>指向第一个非空白字符的指针；输入为 null 时返回 null。</returns>
        [[nodiscard]] inline const char* SkipSpaces(const char* text) noexcept
        {
            while (text != nullptr && IsAsciiSpace(*text)) { ++text; }
            return text;
        }

        /// <summary>忽略大小写匹配一个单词，成功时前移 text 指针。</summary>
        /// <param name="text">当前扫描位置，匹配成功后被推进到单词之后。</param>
        /// <param name="word">要匹配的 ASCII 单词（大写）。</param>
        /// <returns>匹配成功返回 true。</returns>
        [[nodiscard]] inline bool MatchWord(const char*& text, const char* word) noexcept
        {
            const char* p = text;
            const char* w = word;
            while (*w != '\0')
            {
                if (ToUpperAscii(*p) != *w) { return false; }
                ++p;
                ++w;
            }
            text = p;
            return true;
        }

        /// <summary>把十进制字符串解析为尾数与指数，支持符号、小数、指数及 NaN/Infinity。</summary>
        /// <param name="text">以 null 结尾的输入，可为 null。</param>
        /// <returns>解析结果；格式非法时 <c>kind</c> 为 <c>Invalid</c>。</returns>
        [[nodiscard]] inline ParsedNumber ParseNumber(const char* text) noexcept
        {
            ParsedNumber result;
            if (text == nullptr) { return result; }
            const char* p = SkipSpaces(text);

            bool negative = false;
            if (*p == '+' || *p == '-')
            {
                negative = (*p == '-');
                ++p;
            }

            if (MatchWord(p, "NAN"))
            {
                result.kind = NumberKind::NaN;
                result.negative = negative;
                return result;
            }
            if (MatchWord(p, "INFINITY") || MatchWord(p, "INF"))
            {
                result.kind = NumberKind::Infinity;
                result.negative = negative;
                return result;
            }

            BigUInt mantissa;
            int collected = 0;
            int fractional = 0;
            int extra = 0;
            bool anyDigit = false;
            bool tail = false;

            const auto collect = [&](char digit) noexcept
            {
                anyDigit = true;
                const UInt32 value = static_cast<UInt32>(digit - '0');
                if (collected == 0 && value == 0) { return; }   // 前导零不占位数
                if (collected < 100)
                {
                    mantissa.MultiplySmall(10);
                    mantissa.AddSmall(value);
                    ++collected;
                }
                else
                {
                    ++extra;
                    if (value != 0) { tail = true; }
                }
            };

            while (IsAsciiDigit(*p)) { collect(*p); ++p; }
            if (*p == '.')
            {
                ++p;
                while (IsAsciiDigit(*p))
                {
                    collect(*p);
                    ++fractional;
                    ++p;
                }
            }
            if (!anyDigit) { return result; }

            int explicitExponent = 0;
            if (*p == 'e' || *p == 'E')
            {
                ++p;
                bool exponentNegative = false;
                if (*p == '+' || *p == '-')
                {
                    exponentNegative = (*p == '-');
                    ++p;
                }
                int exponentDigits = 0;
                while (IsAsciiDigit(*p) && exponentDigits < 6)
                {
                    explicitExponent = explicitExponent * 10 + (*p - '0');
                    ++p;
                    ++exponentDigits;
                }
                if (!IsAsciiDigit(*p) && exponentDigits == 0) { return result; }
                while (IsAsciiDigit(*p)) { ++p; }   // 吃掉剩余指数数字
                if (exponentNegative) { explicitExponent = -explicitExponent; }
            }

            p = SkipSpaces(p);
            if (*p != '\0') { return result; }

            result.kind = NumberKind::Finite;
            result.negative = negative;
            result.coefficient = mantissa;
            result.exponent = explicitExponent + extra - fractional;
            result.tail = tail;
            return result;
        }

        // ====================================================================
        //  Decimal 的内部归约：把任意精确的「尾数 × 10^-scale」压回
        //  96 位尾数 + 0..28 的 scale（银行家舍入）
        // ====================================================================
        /// <summary>返回 96 位无符号尾数的最大值 2^96 - 1。</summary>
        /// <returns>全 3 个 limb 均为 0xFFFFFFFF 的大整数常量引用。</returns>
        [[nodiscard]] inline const BigUInt& DecimalMaxMagnitude() noexcept
        {
            static const BigUInt value = []() noexcept
            {
                BigUInt result;
                result.limbs[0] = 0xFFFFFFFFu;
                result.limbs[1] = 0xFFFFFFFFu;
                result.limbs[2] = 0xFFFFFFFFu;
                return result;
            }();
            return value;
        }

        /// <summary>把任意精度的尾数按银行家舍入压回 96 位、scale 不超过 28 的规范形式。</summary>
        /// <param name="magnitude">输入为精确尾数，输出为规整后的 96 位尾数。</param>
        /// <param name="scale">输入为 10 的负指数，输出为规整后 0..28 的 scale。</param>
        /// <param name="tail">输入表示数字串之后还有非零尾数，输出被清零。</param>
        /// <returns>能表示则返回 true；数值过大或过小无法容纳返回 false。</returns>
        [[nodiscard]] inline bool DecimalReduce(BigUInt& magnitude, int& scale, bool& tail) noexcept
        {
            while (scale > 28 || BigUInt::Compare(magnitude, DecimalMaxMagnitude()) > 0)
            {
                if (scale <= 0) { return false; }
                const bool stickyBefore = tail;
                const UInt32 remainder = magnitude.DivideSmall(10);
                if (remainder > 5 || (remainder == 5 && (stickyBefore || magnitude.IsOdd())))
                {
                    magnitude.AddSmall(1);
                }
                tail = stickyBefore || (remainder != 0);
                --scale;
            }
            return true;
        }

        /// <summary>
        /// 最短往返十进制字面量：0.1 -&gt; "0.1"，而不是 "0.10000000000000001"。
        /// 与 .NET 的 double -&gt; decimal 转换语义一致（先取能往返的最短表示）。
        /// </summary>
        /// <param name="value">要格式化的双精度值。</param>
        /// <param name="buffer">接收结果字符串的目标缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        inline void FormatShortest(Float64 value, char* buffer, SizeType capacity) noexcept
        {
            for (int precision = 1; precision <= 17; ++precision)
            {
                std::snprintf(buffer, capacity, "%.*g", precision, value);
                if (std::strtod(buffer, nullptr) == value) { return; }
            }
        }

        /// <summary>单精度版最短往返格式化，最多尝试 9 位有效数字。</summary>
        /// <param name="value">要格式化的单精度值。</param>
        /// <param name="buffer">接收结果字符串的目标缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        inline void FormatShortest(Float32 value, char* buffer, SizeType capacity) noexcept
        {
            for (int precision = 1; precision <= 9; ++precision)
            {
                std::snprintf(buffer, capacity, "%.*g", precision, static_cast<Float64>(value));
                if (std::strtof(buffer, nullptr) == value) { return; }
            }
        }

        /// <summary>除以 10^count 并按 mode 舍入（用于 Decimal::Round / Floor / Ceiling）</summary>
        inline void DecimalDividePow10(BigUInt& magnitude, int count, bool negative,
                                       MidpointRounding mode, bool& tail) noexcept
        {
            if (count <= 0) { return; }
            UInt32 remainders[64];
            if (count > 64) { count = 64; }
            for (int i = 0; i < count; ++i)
            {
                remainders[i] = magnitude.DivideSmall(10);
            }
            const char firstFraction = static_cast<char>('0' + remainders[count - 1]);
            bool restNonzero = tail;
            for (int i = 0; i < count - 1; ++i)
            {
                if (remainders[i] != 0) { restNonzero = true; break; }
            }
            const bool discarded = (firstFraction != '0') || restNonzero;
            bool increment = false;
            switch (mode)
            {
                case MidpointRounding::ToEven:
                    if (firstFraction > '5') { increment = true; }
                    else if (firstFraction == '5' && (restNonzero || magnitude.IsOdd())) { increment = true; }
                    break;
                case MidpointRounding::AwayFromZero:
                    increment = (firstFraction >= '5');
                    break;
                case MidpointRounding::ToZero:
                    break;
                case MidpointRounding::ToNegativeInfinity:
                    increment = negative && discarded;
                    break;
                case MidpointRounding::ToPositiveInfinity:
                    increment = !negative && discarded;
                    break;
                default:
                    break;
            }
            if (increment) { magnitude.AddSmall(1); }
            tail = false;
        }
    }  // namespace DecimalDetail

    // ========================================================================
    //  Decimal —— System.Decimal
    // ========================================================================
    /// <summary>类型 <c>Decimal</c>：职责与用法见下列公开成员。</summary>
    class Decimal final
    {
    private:
        /// <summary>96 位尾数的低 32 位。</summary>
        UInt32 lowPart = 0;
        /// <summary>96 位尾数的中 32 位。</summary>
        UInt32 middlePart = 0;
        /// <summary>96 位尾数的高 32 位。</summary>
        UInt32 highPart = 0;
        /// <summary>小数点右侧的位数，范围 0..28。</summary>
        UInt32 decimalScale = 0;
        /// <summary>符号位；零一律视为非负。</summary>
        bool negativeFlag = false;

        /// <summary>由三段尾数、scale 和符号直接构造，供内部规整后使用。</summary>
        /// <param name="low">尾数低 32 位。</param>
        /// <param name="middle">尾数中 32 位。</param>
        /// <param name="high">尾数高 32 位。</param>
        /// <param name="scale">小数位数，内部保证不超过 28。</param>
        /// <param name="negative">符号；为零时调用方已清零。</param>
        constexpr Decimal(UInt32 low, UInt32 middle, UInt32 high, UInt32 scale, bool negative) noexcept
            : lowPart(low)
            , middlePart(middle)
            , highPart(high)
            , decimalScale(scale)
            , negativeFlag(negative)
        {}

        /// <summary>把三段尾数拼成一个 96 位大整数。</summary>
        /// <returns>不含符号与 scale 的尾数绝对值。</returns>
        [[nodiscard]] DecimalDetail::BigUInt Magnitude() const noexcept
        {
            DecimalDetail::BigUInt result;
            result.limbs[0] = lowPart;
            result.limbs[1] = middlePart;
            result.limbs[2] = highPart;
            return result;
        }

        /// <summary>以有符号整数形式取小数位数。</summary>
        /// <returns>decimalScale 转成的 int，范围 0..28。</returns>
        [[nodiscard]] int ScaleValue() const noexcept
        {
            return static_cast<int>(decimalScale);
        }

        [[nodiscard]] static Decimal FromExact(DecimalDetail::BigUInt magnitude, int scale,
                                               bool negative, bool tail)
        {
            if (!DecimalDetail::DecimalReduce(magnitude, scale, tail))
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: value is too large or too small."));
            }
            return Decimal(magnitude.limbs[0], magnitude.limbs[1], magnitude.limbs[2],
                           static_cast<UInt32>(scale), negative && !magnitude.IsZero());
        }

    public:
        /// <summary>构造值为 0、scale 为 0 的 Decimal。</summary>
        constexpr Decimal() noexcept = default;

        template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
        /// <summary>由任意整型构造 Decimal，scale 为 0。</summary>
        /// <param name="value">整型值，符号被保留；超出 96 位的高位被截断。</param>
        Decimal(T value) noexcept
        {
            UInt64 magnitude = 0;
            if constexpr (std::is_signed_v<T>)
            {
                negativeFlag = value < 0;
                magnitude = negativeFlag ? (0ull - static_cast<UInt64>(value))
                                         : static_cast<UInt64>(value);
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            lowPart = static_cast<UInt32>(magnitude);
            middlePart = static_cast<UInt32>(magnitude >> 32);
        }

        /// <summary>由双精度构造，取能往返的最短十进制表示。</summary>
        /// <param name="value">有限浮点数；NaN 或无穷抛 <c>OverflowException</c>。</param>
        explicit Decimal(Float64 value)
        {
            if (std::isnan(value) || std::isinf(value))
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: cannot represent NaN or Infinity."));
            }
            char buffer[64];
            DecimalDetail::FormatShortest(value, buffer, sizeof(buffer));
            *this = Parse(buffer);
        }

        /// <summary>由单精度构造，语义同双精度重载。</summary>
        /// <param name="value">有限浮点数；NaN 或无穷抛 <c>OverflowException</c>。</param>
        explicit Decimal(Float32 value)
        {
            if (std::isnan(value) || std::isinf(value))
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: cannot represent NaN or Infinity."));
            }
            char buffer[64];
            DecimalDetail::FormatShortest(value, buffer, sizeof(buffer));
            *this = Parse(buffer);
        }

        /// <summary>与 .NET 的 new decimal(int lo, int mid, int hi, bool isNegative, byte scale) 对齐</summary>
        [[nodiscard]] static Decimal FromParts(Int32 low, Int32 middle, Int32 high,
                                               bool isNegative, Byte scale)
        {
            if (scale > 28)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException, String("Decimal: scale must be 0..28."));
            }
            return Decimal(static_cast<UInt32>(low), static_cast<UInt32>(middle),
                           static_cast<UInt32>(high), scale, isNegative);
        }

        /// <summary>由 .NET 兼容的四段 32 位位串还原 Decimal。</summary>
        /// <param name="bits">指向 4 个 Int32 的数组：三段尾数加标志字（高 16 位 scale，最高位符号）。</param>
        /// <returns>还原的 Decimal；bits 为 null 抛异常。</returns>
        [[nodiscard]] static Decimal FromBits(const Int32* bits)
        {
            if (bits == nullptr)
            {
                ASL_THROW(Runtime::ArgumentNullException, String("Decimal: bits is null."));
            }
            const UInt32 flags = static_cast<UInt32>(bits[3]);
            return Decimal(static_cast<UInt32>(bits[0]), static_cast<UInt32>(bits[1]),
                           static_cast<UInt32>(bits[2]), (flags >> 16) & 0xFFu,
                           (flags & 0x80000000u) != 0u);
        }

        /// <summary>把 Decimal 拆成 .NET 兼容的四段 32 位位串。</summary>
        /// <param name="destination">接收 4 个 Int32 的数组；为 null 时静默返回。</param>
        void GetBits(Int32* destination) const noexcept
        {
            if (destination == nullptr) { return; }
            destination[0] = static_cast<Int32>(lowPart);
            destination[1] = static_cast<Int32>(middlePart);
            destination[2] = static_cast<Int32>(highPart);
            destination[3] = static_cast<Int32>((decimalScale << 16)
                                              | (negativeFlag ? 0x80000000u : 0u));
        }

        /// <summary>获取小数位数（缩放因子）。</summary>
        /// <returns>0..28 的 scale。</returns>
        [[nodiscard]] Byte Scale() const noexcept { return static_cast<Byte>(decimalScale); }
        /// <summary>判断符号是否为负；零永远返回 false。</summary>
        /// <returns>负数为 true。</returns>
        [[nodiscard]] bool IsNegative() const noexcept { return negativeFlag; }
        /// <summary>判断三段尾数是否全为零。</summary>
        /// <returns>值为零返回 true。</returns>
        [[nodiscard]] bool IsZero() const noexcept { return (lowPart | middlePart | highPart) == 0; }
        /// <summary>获取数值符号。</summary>
        /// <returns>零返回 0，负数 -1，正数 1。</returns>
        [[nodiscard]] Int32 Sign() const noexcept { return IsZero() ? 0 : (negativeFlag ? -1 : 1); }
        /// <summary>判断数值是否为整数（小数部分全为零）。</summary>
        /// <returns>截断后与原值相等返回 true。</returns>
        [[nodiscard]] bool IsInteger() const noexcept
        {
            if (decimalScale == 0) { return true; }
            Decimal truncated = Truncate(*this);
            return Compare(*this, truncated) == 0;
        }

        // ---- 常量 ----
        /// <summary>零值。</summary>
        static const Decimal Zero;
        /// <summary>值 1。</summary>
        static const Decimal One;
        /// <summary>值 -1。</summary>
        static const Decimal MinusOne;
        /// <summary>可表示的最大正值。</summary>
        static const Decimal MaxValue;
        /// <summary>可表示的最小负值。</summary>
        static const Decimal MinValue;

        // ---- 解析 ----
        /// <summary>解析十进制字符串；失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">以 null 结尾的字符串，支持符号、小数与指数。</param>
        /// <returns>解析出的 Decimal。</returns>
        [[nodiscard]] static Decimal Parse(const char* text)
        {
            Decimal result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException, String("Decimal: invalid input string."));
            }
            return result;
        }

        /// <summary><c>Parse(const char*)</c> 的 String 重载。</summary>
        /// <param name="text">要解析的字符串。</param>
        /// <returns>解析出的 Decimal。</returns>
        [[nodiscard]] static Decimal Parse(const String& text) { return Parse(text.CStr()); }

        /// <summary>尝试解析字符串，失败不抛异常。</summary>
        /// <param name="text">以 null 结尾的输入，可为 null。</param>
        /// <param name="result">成功时写入解析结果，失败时被置为零。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool TryParse(const char* text, Decimal& result) noexcept
        {
            result = Decimal();
            const DecimalDetail::ParsedNumber parsed = DecimalDetail::ParseNumber(text);
            if (parsed.kind != DecimalDetail::NumberKind::Finite) { return false; }

            DecimalDetail::BigUInt magnitude = parsed.coefficient;
            int scale = -parsed.exponent;
            if (scale < 0)
            {
                const int shift = -scale;
                if (shift > 40 && !magnitude.IsZero()) { return false; }
                if (!magnitude.TryMultiplyPow10(shift)) { return false; }
                scale = 0;
            }
            if (scale > 200)
            {
                if (magnitude.IsZero()) { return true; }
                scale = 200;   // 连续除到零，最终仍是 0
            }
            bool tail = parsed.tail;
            if (!DecimalDetail::DecimalReduce(magnitude, scale, tail)) { return false; }
            result = Decimal(magnitude.limbs[0], magnitude.limbs[1], magnitude.limbs[2],
                             static_cast<UInt32>(scale), parsed.negative && !magnitude.IsZero());
            return true;
        }

        /// <summary><c>TryParse(const char*, Decimal&amp;)</c> 的 String 重载。</summary>
        /// <param name="text">要解析的字符串。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, Decimal& result) noexcept
        {
            return TryParse(text.CStr(), result);
        }

        /// <summary>解析十进制文本（视图版，零拷贝）。</summary>
        /// <param name="text">数值视图。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Decimal& result) noexcept
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析十进制文本（指针 + 长度核心）。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* data, SizeType length, Decimal& result) noexcept
        {
            if (data == nullptr)
            {
                return false;
            }
            // 复用已有实现：Decimal 的解析需要 '\\0' 结尾的缓冲以调用 strtod/手写扫描，
            // 这里只保证长度被尊重。
            const String temporary(data, length);
            return TryParse(temporary.CStr(), result);
        }

        /// <summary>解析十进制文本（视图版，失败抛 FormatException）。</summary>
        /// <param name="text">数值视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Decimal Parse(StringView text)
        {
            Decimal result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        // ---- 格式化与转换 ----
        /// <summary>按当前 scale 生成普通十进制字符串，不使用科学计数法。</summary>
        /// <returns>形如 "-12.34" 的字符串；零为 "0"。</returns>
        [[nodiscard]] String ToString() const
        {
            char buffer[64];
            const DecimalDetail::BigUInt magnitude = Magnitude();
            const int count = magnitude.ToDigits(buffer, 64);
            StringBuilder builder;
            if (negativeFlag && !magnitude.IsZero()) { builder.Append('-'); }
            const int scale = ScaleValue();
            if (scale == 0)
            {
                builder.Append(buffer, static_cast<SizeType>(count));
            }
            else if (count > scale)
            {
                builder.Append(buffer, static_cast<SizeType>(count - scale));
                builder.Append('.');
                builder.Append(buffer + count - scale, static_cast<SizeType>(scale));
            }
            else
            {
                builder.Append("0.");
                for (int i = count; i < scale; ++i) { builder.Append('0'); }
                builder.Append(buffer, static_cast<SizeType>(count));
            }
            return builder.ToStringMove();
        }

        /// <summary>转换为双精度，可能损失精度。</summary>
        /// <returns>最接近的 Float64 值。</returns>
        [[nodiscard]] Float64 ToDouble() const { return std::strtod(ToString().CStr(), nullptr); }
        /// <summary>转换为单精度，可能损失精度。</summary>
        /// <returns>最接近的 Float32 值。</returns>
        [[nodiscard]] Float32 ToSingle() const { return static_cast<Float32>(ToDouble()); }

        /// <summary>截断小数部分后转换为 64 位整数。</summary>
        /// <returns>整数值；超出 Int64 范围抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] Int64 ToInt64() const
        {
            DecimalDetail::BigUInt magnitude = Magnitude();
            for (UInt32 i = 0; i < decimalScale; ++i) { magnitude.DivideSmall(10); }
            const UInt64 value = magnitude.LowUInt64();
            if (!negativeFlag)
            {
                if (value > static_cast<UInt64>(std::numeric_limits<Int64>::max()))
                {
                    ASL_THROW(Runtime::OverflowException, String("Decimal: out of Int64 range."));
                }
                return static_cast<Int64>(value);
            }
            if (value > (static_cast<UInt64>(std::numeric_limits<Int64>::max()) + 1ull))
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: out of Int64 range."));
            }
            return -static_cast<Int64>(value);
        }

        /// <summary>截断小数部分后转换为 32 位整数。</summary>
        /// <returns>整数值；超出 Int32 范围抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] Int32 ToInt32() const
        {
            const Int64 value = ToInt64();
            if (value < std::numeric_limits<Int32>::min() || value > std::numeric_limits<Int32>::max())
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: out of Int32 range."));
            }
            return static_cast<Int32>(value);
        }

        /// <summary>截断小数部分后转换为无符号 64 位整数。</summary>
        /// <returns>整数值；负值或溢出抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] UInt64 ToUInt64() const
        {
            if (negativeFlag && !IsZero())
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: negative value."));
            }
            DecimalDetail::BigUInt magnitude = Magnitude();
            for (UInt32 i = 0; i < decimalScale; ++i) { magnitude.DivideSmall(10); }
            return magnitude.LowUInt64();
        }

        /// <summary>截断小数部分后转换为无符号 32 位整数。</summary>
        /// <returns>整数值；超出 UInt32 范围抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] UInt32 ToUInt32() const
        {
            const UInt64 value = ToUInt64();
            if (value > std::numeric_limits<UInt32>::max())
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: out of UInt32 range."));
            }
            return static_cast<UInt32>(value);
        }

        // ---- 四则运算 ----
        /// <summary>按较大 scale 对齐后精确相加，结果必要时按银行家舍入规整。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>和；溢出抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] static Decimal Add(Decimal left, Decimal right)
        {
            const int scale = left.ScaleValue() > right.ScaleValue()
                            ? left.ScaleValue() : right.ScaleValue();
            DecimalDetail::BigUInt a = left.Magnitude();
            DecimalDetail::BigUInt b = right.Magnitude();
            a.MultiplyPow10(scale - left.ScaleValue());
            b.MultiplyPow10(scale - right.ScaleValue());
            if (left.negativeFlag == right.negativeFlag)
            {
                return FromExact(DecimalDetail::BigUInt::Add(a, b), scale, left.negativeFlag, false);
            }
            const int order = DecimalDetail::BigUInt::Compare(a, b);
            if (order == 0) { return Decimal(); }
            const DecimalDetail::BigUInt difference = order > 0
                ? DecimalDetail::BigUInt::Subtract(a, b)
                : DecimalDetail::BigUInt::Subtract(b, a);
            return FromExact(difference, scale, order > 0 ? left.negativeFlag : right.negativeFlag, false);
        }

        /// <summary>精确相减，等价于加上 right 的相反数。</summary>
        /// <param name="left">被减数。</param>
        /// <param name="right">减数。</param>
        /// <returns>差值；溢出抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] static Decimal Subtract(Decimal left, Decimal right)
        {
            return Add(left, Negate(right));
        }

        /// <summary>精确相乘，scale 为两操作数 scale 之和，最后舍入一次。</summary>
        /// <param name="left">左乘数。</param>
        /// <param name="right">右乘数。</param>
        /// <returns>乘积；溢出抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] static Decimal Multiply(Decimal left, Decimal right)
        {
            const DecimalDetail::BigUInt product = DecimalDetail::BigUInt::Multiply(
                left.Magnitude(), right.Magnitude());
            return FromExact(product, left.ScaleValue() + right.ScaleValue(),
                             left.negativeFlag != right.negativeFlag, false);
        }

        /// <summary>与 .NET 的除法一致：结果去掉尾数末尾无意义的零并同步降低 scale</summary>
        /// <param name="value">要规整的值。</param>
        /// <returns>数值不变、尾数无尾随零的等价 Decimal。</returns>
        [[nodiscard]] static Decimal Normalize(Decimal value) noexcept
        {
            while (value.decimalScale > 0)
            {
                DecimalDetail::BigUInt magnitude = value.Magnitude();
                const UInt32 remainder = magnitude.DivideSmall(10);
                if (remainder != 0) { break; }
                value.lowPart = magnitude.limbs[0];
                value.middlePart = magnitude.limbs[1];
                value.highPart = magnitude.limbs[2];
                --value.decimalScale;
            }
            return value;
        }

        /// <summary>长除法求商并按银行家舍入，结果去掉尾随零。</summary>
        /// <param name="dividend">被除数。</param>
        /// <param name="divisor">除数，为零抛 <c>DivideByZeroException</c>。</param>
        /// <returns>商；溢出抛 <c>OverflowException</c>。</returns>
        [[nodiscard]] static Decimal Divide(Decimal dividend, Decimal divisor)
        {
            if (divisor.IsZero())
            {
                ASL_THROW(Runtime::DivideByZeroException, String("Decimal: division by zero."));
            }
            if (dividend.IsZero()) { return Decimal(); }
            const DecimalDetail::BigUInt a = dividend.Magnitude();
            const DecimalDetail::BigUInt b = divisor.Magnitude();
            const int digitsA = DecimalDetail::DigitCount(a);
            const int digitsB = DecimalDetail::DigitCount(b);
            const int shift = 29 + digitsB - digitsA;
            DecimalDetail::BigUInt numerator = a;
            numerator.MultiplyPow10(shift);
            DecimalDetail::BigUInt quotient;
            DecimalDetail::BigUInt remainder;
            DecimalDetail::BigUInt::DivMod(numerator, b, quotient, remainder);
            int scale = dividend.ScaleValue() - divisor.ScaleValue() + shift;
            if (scale < 0)
            {
                quotient.MultiplyPow10(-scale);
                scale = 0;
            }
            return Normalize(FromExact(quotient, scale,
                                       dividend.negativeFlag != divisor.negativeFlag,
                                       !remainder.IsZero()));
        }

        /// <summary>取余：被除数减去除数乘以截断后的商。</summary>
        /// <param name="dividend">被除数。</param>
        /// <param name="divisor">除数，为零抛 <c>DivideByZeroException</c>。</param>
        /// <returns>余数，符号与被除数一致。</returns>
        [[nodiscard]] static Decimal Remainder(Decimal dividend, Decimal divisor)
        {
            return Subtract(dividend, Multiply(Truncate(Divide(dividend, divisor)), divisor));
        }

        /// <summary>返回符号取反的副本，零的相反数仍为零。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>相反数。</returns>
        [[nodiscard]] static Decimal Negate(Decimal value) noexcept
        {
            value.negativeFlag = !value.negativeFlag;
            return value;
        }

        /// <summary>返回绝对值，清除符号位。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>非负的绝对值。</returns>
        [[nodiscard]] static Decimal Abs(Decimal value) noexcept
        {
            value.negativeFlag = false;
            return value;
        }

        /// <summary>向下取整：返回不大于该值的最大整数。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>scale 为 0 的整数值。</returns>
        [[nodiscard]] static Decimal Floor(Decimal value)
        {
            if (value.decimalScale == 0) { return value; }
            DecimalDetail::BigUInt magnitude = value.Magnitude();
            bool discarded = false;
            for (UInt32 i = 0; i < value.decimalScale; ++i)
            {
                if (magnitude.DivideSmall(10) != 0) { discarded = true; }
            }
            if (value.negativeFlag && discarded) { magnitude.AddSmall(1); }
            return Decimal(magnitude.limbs[0], magnitude.limbs[1], magnitude.limbs[2], 0,
                           value.negativeFlag && !magnitude.IsZero());
        }

        /// <summary>向上取整：返回不小于该值的最小整数。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>scale 为 0 的整数值。</returns>
        [[nodiscard]] static Decimal Ceiling(Decimal value)
        {
            if (value.decimalScale == 0) { return value; }
            DecimalDetail::BigUInt magnitude = value.Magnitude();
            bool discarded = false;
            for (UInt32 i = 0; i < value.decimalScale; ++i)
            {
                if (magnitude.DivideSmall(10) != 0) { discarded = true; }
            }
            if (!value.negativeFlag && discarded) { magnitude.AddSmall(1); }
            return Decimal(magnitude.limbs[0], magnitude.limbs[1], magnitude.limbs[2], 0,
                           value.negativeFlag && !magnitude.IsZero());
        }

        /// <summary>向零取整：直接丢弃小数部分，不做舍入。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>scale 为 0 的整数值。</returns>
        [[nodiscard]] static Decimal Truncate(Decimal value) noexcept
        {
            if (value.decimalScale == 0) { return value; }
            DecimalDetail::BigUInt magnitude = value.Magnitude();
            for (UInt32 i = 0; i < value.decimalScale; ++i) { magnitude.DivideSmall(10); }
            return Decimal(magnitude.limbs[0], magnitude.limbs[1], magnitude.limbs[2], 0,
                           value.negativeFlag && !magnitude.IsZero());
        }

        /// <summary>函数 <c>Round</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="decimals">输入参数 <c>decimals</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Decimal Round(Decimal value, int decimals,
                                           MidpointRounding mode = MidpointRounding::ToEven)
        {
            if (decimals < 0 || decimals > 28)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException, String("Decimal: decimals must be 0..28."));
            }
            const int scale = value.ScaleValue();
            DecimalDetail::BigUInt magnitude = value.Magnitude();
            bool tail = false;
            if (scale > decimals)
            {
                DecimalDetail::DecimalDividePow10(magnitude, scale - decimals,
                                                 value.negativeFlag, mode, tail);
            }
            else if (scale < decimals)
            {
                if (!magnitude.TryMultiplyPow10(decimals - scale))
                {
                    ASL_THROW(Runtime::OverflowException, String("Decimal: value is too large."));
                }
            }
            if (DecimalDetail::BigUInt::Compare(magnitude, DecimalDetail::DecimalMaxMagnitude()) > 0)
            {
                ASL_THROW(Runtime::OverflowException, String("Decimal: value is too large."));
            }
            return Decimal(magnitude.limbs[0], magnitude.limbs[1], magnitude.limbs[2],
                           static_cast<UInt32>(decimals),
                           value.negativeFlag && !magnitude.IsZero());
        }

        /// <summary>按银行家舍入取整到最近的整数。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>舍入后的整数。</returns>
        [[nodiscard]] static Decimal Round(Decimal value)
        {
            return Round(value, 0, MidpointRounding::ToEven);
        }

        // ---- 比较 / 杂项 ----
        /// <summary>数值比较，对齐 scale 后比较尾数，与 scale 差异无关。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>left 较小返回 -1，相等 0，较大 1。</returns>
        [[nodiscard]] static int Compare(Decimal left, Decimal right) noexcept
        {
            if (left.IsZero() && right.IsZero()) { return 0; }
            if (left.negativeFlag != right.negativeFlag)
            {
                return left.negativeFlag ? -1 : 1;
            }
            const int scale = left.ScaleValue() > right.ScaleValue()
                            ? left.ScaleValue() : right.ScaleValue();
            DecimalDetail::BigUInt a = left.Magnitude();
            DecimalDetail::BigUInt b = right.Magnitude();
            a.MultiplyPow10(scale - left.ScaleValue());
            b.MultiplyPow10(scale - right.ScaleValue());
            const int order = DecimalDetail::BigUInt::Compare(a, b);
            return left.negativeFlag ? -order : order;
        }

        /// <summary>按数值判断相等，忽略 scale 差异（1.0 等于 1.00）。</summary>
        /// <param name="other">要比较的 Decimal。</param>
        /// <returns>数值相等返回 true。</returns>
        [[nodiscard]] bool Equals(Decimal other) const noexcept { return Compare(*this, other) == 0; }

        /// <summary>计算与数值相等的哈希，规范掉尾随零使同值同哈希。</summary>
        /// <returns>与 <c>Equals</c> 一致的哈希值；零为 0。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            if (IsZero()) { return 0; }
            // 数值相等但 scale 不同（1.0 / 1.00 / 100e-2）必须哈希相同：
            // 先剥掉尾数末尾的零并同步降低 scale，得到唯一规范形式。
            char buffer[64];
            const DecimalDetail::BigUInt magnitude = Magnitude();
            int count = magnitude.ToDigits(buffer, 64);
            int scale = ScaleValue();
            while (scale > 0 && count > 1 && buffer[count - 1] == '0')
            {
                --count;
                --scale;
            }
            UInt64 hash = 1469598103934665603ull;
            for (int i = 0; i < count; ++i)
            {
                hash = (hash ^ static_cast<UInt64>(static_cast<unsigned char>(buffer[i]))) * 1099511628211ull;
            }
            hash = (hash ^ static_cast<UInt64>(scale)) * 1099511628211ull;
            if (negativeFlag) { hash ^= 0x9E3779B97F4A7C15ull; }
            return static_cast<SizeType>(hash ^ (hash >> 32));
        }

        /// <summary>返回两者中的较大值。</summary>
        /// <param name="left">候选值之一。</param>
        /// <param name="right">候选值之二。</param>
        /// <returns>数值较大的操作数；相等返回 left。</returns>
        [[nodiscard]] static Decimal Max(Decimal left, Decimal right) noexcept
        {
            return Compare(left, right) >= 0 ? left : right;
        }

        /// <summary>返回两者中的较小值。</summary>
        /// <param name="left">候选值之一。</param>
        /// <param name="right">候选值之二。</param>
        /// <returns>数值较小的操作数；相等返回 left。</returns>
        [[nodiscard]] static Decimal Min(Decimal left, Decimal right) noexcept
        {
            return Compare(left, right) <= 0 ? left : right;
        }

        /// <summary>把值限制在闭区间 [minimum, maximum] 内。</summary>
        /// <param name="value">待限制的值。</param>
        /// <param name="minimum">下界。</param>
        /// <param name="maximum">上界，小于下界时抛 <c>ArgumentException</c>。</param>
        /// <returns>区间内的值。</returns>
        [[nodiscard]] static Decimal Clamp(Decimal value, Decimal minimum, Decimal maximum)
        {
            if (Compare(minimum, maximum) > 0)
            {
                ASL_THROW(Runtime::ArgumentException, String("Decimal: minimum > maximum."));
            }
            return Min(Max(value, minimum), maximum);
        }

        /// <summary>取 value 的绝对值并赋予 sign 的符号。</summary>
        /// <param name="value">提供大小的值。</param>
        /// <param name="sign">提供符号的值；零被视为正号。</param>
        /// <returns>带目标符号的数值。</returns>
        [[nodiscard]] static Decimal CopySign(Decimal value, Decimal sign) noexcept
        {
            value.negativeFlag = sign.negativeFlag;
            return value;
        }

        /// <summary>显式转换为双精度，可能损失精度。</summary>
        /// <returns>最接近的 Float64 值。</returns>
        [[nodiscard]] explicit operator Float64() const { return ToDouble(); }
        /// <summary>显式转换为单精度，可能损失精度。</summary>
        /// <returns>最接近的 Float32 值。</returns>
        [[nodiscard]] explicit operator Float32() const { return ToSingle(); }
        /// <summary>显式转换为 32 位整数，截断小数并可能溢出。</summary>
        /// <returns>Int32 值。</returns>
        [[nodiscard]] explicit operator Int32() const { return ToInt32(); }
        /// <summary>显式转换为 64 位整数，截断小数并可能溢出。</summary>
        /// <returns>Int64 值。</returns>
        [[nodiscard]] explicit operator Int64() const { return ToInt64(); }
    };

    /// <summary>函数 <c>Decimal</c>：按参数完成对应操作。</summary>
    /// <param name="arg1">输入参数 <c>0</c>。</param>
    /// <param name="arg2">输入参数 <c>0</c>。</param>
    /// <param name="arg3">输入参数 <c>0</c>。</param>
    /// <param name="arg4">输入参数 <c>0</c>。</param>
    /// <param name="false">输入参数 <c>false</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Decimal Decimal::Zero = Decimal(0, 0, 0, 0, false);
    /// <summary>函数 <c>Decimal</c>：按参数完成对应操作。</summary>
    /// <param name="arg1">输入参数 <c>1</c>。</param>
    /// <param name="arg2">输入参数 <c>0</c>。</param>
    /// <param name="arg3">输入参数 <c>0</c>。</param>
    /// <param name="arg4">输入参数 <c>0</c>。</param>
    /// <param name="false">输入参数 <c>false</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Decimal Decimal::One = Decimal(1, 0, 0, 0, false);
    /// <summary>函数 <c>Decimal</c>：按参数完成对应操作。</summary>
    /// <param name="arg1">输入参数 <c>1</c>。</param>
    /// <param name="arg2">输入参数 <c>0</c>。</param>
    /// <param name="arg3">输入参数 <c>0</c>。</param>
    /// <param name="arg4">输入参数 <c>0</c>。</param>
    /// <param name="true">输入参数 <c>true</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Decimal Decimal::MinusOne = Decimal(1, 0, 0, 0, true);
    /// <summary>函数 <c>Decimal</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <param name="arg4">输入参数 <c>0</c>。</param>
    /// <param name="false">输入参数 <c>false</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Decimal Decimal::MaxValue = Decimal(0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0, false);
    /// <summary>函数 <c>Decimal</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <param name="arg4">输入参数 <c>0</c>。</param>
    /// <param name="true">输入参数 <c>true</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Decimal Decimal::MinValue = Decimal(0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0, true);

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator+(Decimal left, Decimal right) { return Decimal::Add(left, right); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator-(Decimal left, Decimal right) { return Decimal::Subtract(left, right); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator*(Decimal left, Decimal right) { return Decimal::Multiply(left, right); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator/(Decimal left, Decimal right) { return Decimal::Divide(left, right); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator%(Decimal left, Decimal right) { return Decimal::Remainder(left, right); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator-(Decimal value) noexcept { return Decimal::Negate(value); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator+(Decimal value) noexcept { return value; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator+=(Decimal& left, Decimal right) { left = left + right; return left; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator-=(Decimal& left, Decimal right) { left = left - right; return left; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator*=(Decimal& left, Decimal right) { left = left * right; return left; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator/=(Decimal& left, Decimal right) { left = left / right; return left; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator%=(Decimal& left, Decimal right) { left = left % right; return left; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator++(Decimal& value) { value = value + Decimal::One; return value; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Decimal& operator--(Decimal& value) { value = value - Decimal::One; return value; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="int">输入参数 <c>int</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator++(Decimal& value, int)
    {
        const Decimal previous = value;
        ++value;
        return previous;
    }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="int">输入参数 <c>int</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline Decimal operator--(Decimal& value, int)
    {
        const Decimal previous = value;
        --value;
        return previous;
    }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool operator==(Decimal left, Decimal right) noexcept { return Decimal::Compare(left, right) == 0; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool operator!=(Decimal left, Decimal right) noexcept { return !(left == right); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool operator<(Decimal left, Decimal right) noexcept { return Decimal::Compare(left, right) < 0; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool operator>(Decimal left, Decimal right) noexcept { return Decimal::Compare(left, right) > 0; }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool operator<=(Decimal left, Decimal right) noexcept { return !(right < left); }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool operator>=(Decimal left, Decimal right) noexcept { return !(left < right); }

    /// <summary>返回绝对值，等价于 <c>Decimal::Abs</c>。</summary>
    /// <param name="value">原始值。</param>
    /// <returns>非负的绝对值。</returns>
    [[nodiscard]] inline Decimal Abs(Decimal value) noexcept { return Decimal::Abs(value); }
    /// <summary>返回相反数，等价于 <c>Decimal::Negate</c>。</summary>
    /// <param name="value">原始值。</param>
    /// <returns>符号取反后的值。</returns>
    [[nodiscard]] inline Decimal Negate(Decimal value) noexcept { return Decimal::Negate(value); }
    /// <summary>返回数值符号。</summary>
    /// <param name="value">待判断的值。</param>
    /// <returns>负 -1、零 0、正 1。</returns>
    [[nodiscard]] inline Int32 Sign(Decimal value) noexcept { return value.Sign(); }
    /// <summary>把 Decimal 格式化为十进制字符串。</summary>
    /// <param name="value">要格式化的值。</param>
    /// <returns>普通十进制表示。</returns>
    [[nodiscard]] inline String ToString(Decimal value) { return value.ToString(); }

    namespace DecimalDetail
    {
        // ====================================================================
        //  十进制尾数 → 整数的共享内核
        // ====================================================================

        /// <summary>
        /// 把 <c>(尾数, 十进制指数)</c> 截断成整数部分（向零取整）。
        /// </summary>
        /// <param name="exponent">十进制指数（正数放大、负数缩小）。</param>
        /// <param name="magnitude">输入为尾数，输出为整数部分的绝对值。</param>
        /// <returns>放大过程超出内部位宽时返回 false。</returns>
        /// <remarks>
        /// 供 <c>Decimal32/64/128</c> 的 <c>ToInt64</c> / <c>ToUInt64</c> 共用，
        /// 取代「先 ToString 再 strtoll」那条要分配整串的路径。
        /// </remarks>
        [[nodiscard]] inline bool ToIntegerMagnitude(int exponent, BigUInt& magnitude) noexcept
        {
            if (exponent > 0)
            {
                return magnitude.TryMultiplyPow10(exponent);
            }
            // 负数指数：反复除以 10 取整；归零即可提前结束（尾数最多 34 位十进制）。
            for (int i = 0; i < -exponent && !magnitude.IsZero(); ++i)
            {
                magnitude.DivideSmall(10);
            }
            return true;
        }

        // ====================================================================
        //  IEEE 754-2019 十进制浮点的 BID 编码
        // ====================================================================
        /// <summary>类型 <c>Bits128</c>：职责与用法见下列公开成员。</summary>
        struct Bits128
        {
            /// <summary>128 位值的低 64 位。</summary>
            UInt64 Low = 0;
            /// <summary>128 位值的高 64 位。</summary>
            UInt64 High = 0;

            /// <summary>构造全零的 128 位值。</summary>
            constexpr Bits128() noexcept = default;
            /// <summary>由高低两半构造 128 位值。</summary>
            /// <param name="low">低 64 位。</param>
            /// <param name="high">高 64 位。</param>
            constexpr Bits128(UInt64 low, UInt64 high) noexcept : Low(low), High(high) {}

            /// <summary>比较两个 128 位值是否完全相等（低/高 64 位均相同）。</summary>
            /// <param name="left">左操作数。</param>
            /// <param name="right">右操作数。</param>
            /// <returns>相等返回 true。</returns>
            [[nodiscard]] friend constexpr bool operator==(Bits128 left, Bits128 right) noexcept
            {
                return left.Low == right.Low && left.High == right.High;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend constexpr bool operator!=(Bits128 left, Bits128 right) noexcept
            {
                return !(left == right);
            }
        };

        template <int Width> struct IeeeStorage;
        template <> struct IeeeStorage<32> { using Type = UInt32; };
        template <> struct IeeeStorage<64> { using Type = UInt64; };
        template <> struct IeeeStorage<128> { using Type = Bits128; };

        /// <summary>Width / Precision / Bias / 指数延续位 W / 尾数延续位 T</summary>
        template <int Width, int Precision, int Bias, int W, int T>
        struct IeeeTraits
        {
            /// <summary>别名 <c>Storage</c>：等价于声明中的目标类型。</summary>
            using Storage = typename IeeeStorage<Width>::Type;
            /// <summary>存储总位宽（32/64/128）。</summary>
            static constexpr int TotalBits = Width;
            /// <summary>十进制有效位数 P。</summary>
            static constexpr int Digits = Precision;
            /// <summary>指数偏置。</summary>
            static constexpr int BiasValue = Bias;
            /// <summary>指数字段的延续位数 W。</summary>
            static constexpr int ExpContinuation = W;
            /// <summary>尾数域的延续位数 T。</summary>
            static constexpr int Trail = T;
            /// <summary>指数总位数（W + 2）。</summary>
            static constexpr int ExponentBits = W + 2;
            /// <summary>小尾数形式的尾数位数（T + 3）。</summary>
            static constexpr int SmallCoefficientBits = T + 3;
            /// <summary>大尾数形式的尾数位数（T + 1）。</summary>
            static constexpr int LargeCoefficientBits = T + 1;
            /// <summary>最小量子指数，等于 -Bias。</summary>
            static constexpr int Etiny = -Bias;
            /// <summary>最大偏置指数。</summary>
            static constexpr int MaxBiasedExponent = (3 << (ExponentBits - 2)) - 1;
            /// <summary>最大量子指数。</summary>
            static constexpr int MaxQuantum = MaxBiasedExponent - Bias;
            /// <summary>最大指数。</summary>
            static constexpr int Emax = MaxQuantum + Digits - 1;
            // 指数对齐上限：FMA 的中间乘积最多 2P 位，较小量最多 2P 位。
            // 当指数差 > 3P+1 时较小量必定不足半个 ulp，可以用粘性位封顶；
            // 150 > 3*34+1 = 103，且 2P + 150 = 218 位十进制仍远小于 308。
            /// <summary>加减对齐时允许的最大指数差，超出用粘性位封顶。</summary>
            static constexpr int AlignCap = 150;
        };

        template <class Traits>
        /// <summary>类型 <c>IeeeCodec</c>：职责与用法见下列公开成员。</summary>
        struct IeeeCodec
        {
            /// <summary>别名 <c>Storage</c>：等价于声明中的目标类型。</summary>
            using Storage = typename Traits::Storage;

            /// <summary>把平台存储类型展开成内部大整数位模式。</summary>
            /// <param name="value">存储值（UInt32/UInt64/Bits128）。</param>
            /// <returns>低位对齐的位模式。</returns>
            [[nodiscard]] static BigUInt Unpack(Storage value) noexcept
            {
                BigUInt result;
                if constexpr (Traits::TotalBits == 128)
                {
                    result.limbs[0] = static_cast<UInt32>(value.Low);
                    result.limbs[1] = static_cast<UInt32>(value.Low >> 32);
                    result.limbs[2] = static_cast<UInt32>(value.High);
                    result.limbs[3] = static_cast<UInt32>(value.High >> 32);
                }
                else
                {
                    result = BigUInt::FromUInt64(static_cast<UInt64>(value));
                }
                return result;
            }

            /// <summary>把内部大整数位模式压缩成平台存储类型。</summary>
            /// <param name="value">低位对齐的位模式，只取低 Width 位。</param>
            /// <returns>对应的存储值。</returns>
            [[nodiscard]] static Storage Pack(const BigUInt& value) noexcept
            {
                if constexpr (Traits::TotalBits == 32)
                {
                    return static_cast<UInt32>(value.limbs[0]);
                }
                else if constexpr (Traits::TotalBits == 64)
                {
                    return static_cast<UInt64>(value.limbs[0])
                         | (static_cast<UInt64>(value.limbs[1]) << 32);
                }
                else
                {
                    const UInt64 low = static_cast<UInt64>(value.limbs[0])
                                     | (static_cast<UInt64>(value.limbs[1]) << 32);
                    const UInt64 high = static_cast<UInt64>(value.limbs[2])
                                      | (static_cast<UInt64>(value.limbs[3]) << 32);
                    return Bits128(low, high);
                }
            }
        };

        /// <summary>计算指定精度下最大合法尾数，即 10^precision - 1。</summary>
        /// <param name="precision">十进制有效位数。</param>
        /// <returns>允许的最大尾数。</returns>
        [[nodiscard]] inline BigUInt MaxCoefficientFor(int precision) noexcept
        {
            BigUInt value = Pow10(precision);
            return BigUInt::Subtract(value, BigUInt::FromUInt64(1));
        }

        /// <summary>类型 <c>Unpacked</c>：职责与用法见下列公开成员。</summary>
        struct Unpacked
        {
            /// <summary>符号是否为负。</summary>
            bool negative = false;
            /// <summary>是否为 NaN。</summary>
            bool nan = false;
            /// <summary>是否为无穷。</summary>
            bool infinity = false;
            /// <summary>是否为 signaling NaN。</summary>
            bool signaling = false;
            /// <summary>尾数（非规范值被当作 0）。</summary>
            BigUInt coefficient;
            /// <summary>十进制指数。</summary>
            int exponent = 0;
        };

        /// <summary>
        /// BID 组合域：
        ///   G0G1 != 11              → 指数高 2 位在组合域，尾数用 T+3 位（含隐含 0）
        ///   G0G1 == 11 且非 1111x  → 大尾数形式，指数高 2 位右移 2 位，隐含前缀 "100"
        ///   11110 / 11111           → Infinity / NaN
        /// </summary>
        template <class Traits>
        struct BidCodec
        {
            /// <summary>按 BID 编码规则解码位模式为符号、类别、尾数与指数。</summary>
            /// <param name="bits">待解码的位模式。</param>
            /// <returns>解出的字段；非规范尾数被当作 0。</returns>
            [[nodiscard]] static Unpacked Decode(const BigUInt& bits) noexcept
            {
                Unpacked result;
                result.negative = bits.TestBit(Traits::TotalBits - 1);
                const UInt64 combination = bits.Extract(Traits::TotalBits - 6, 5);
                if (combination >= 30)
                {
                    result.infinity = (combination == 30);
                    result.nan = (combination == 31);
                    result.signaling = result.nan && bits.TestBit(Traits::TotalBits - 7);
                    return result;
                }

                int biased = 0;
                if ((combination >> 3) != 3)
                {
                    biased = static_cast<int>(bits.Extract(Traits::SmallCoefficientBits,
                                                           Traits::ExponentBits));
                    result.coefficient = bits.ExtractField(0, Traits::SmallCoefficientBits);
                }
                else
                {
                    const int highBits = static_cast<int>((combination >> 1) & 3);
                    const int lowBits = static_cast<int>(bits.Extract(Traits::LargeCoefficientBits,
                                                                      Traits::ExpContinuation));
                    biased = (highBits << Traits::ExpContinuation) | lowBits;
                    result.coefficient = bits.ExtractField(0, Traits::LargeCoefficientBits);
                    result.coefficient.SetBit(Traits::SmallCoefficientBits);
                }
                result.exponent = biased - Traits::BiasValue;

                // 非规范尾数（> 10^P - 1）按 IEEE 规定当作 0
                if (BigUInt::Compare(result.coefficient, MaxCoefficientFor(Traits::Digits)) > 0)
                {
                    result.coefficient = BigUInt();
                    result.exponent = 0;
                }
                return result;
            }

            /// <summary>函数 <c>EncodeFinite</c>：按参数完成对应操作。</summary>
            /// <param name="negative">输入参数 <c>negative</c>。</param>
            /// <param name="coefficient">输入参数 <c>coefficient</c>。</param>
            /// <param name="exponent">输入参数 <c>exponent</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BigUInt EncodeFinite(bool negative, const BigUInt& coefficient,
                                                      int exponent) noexcept
            {
                int biased = exponent + Traits::BiasValue;
                if (biased < 0) { biased = 0; }
                if (biased > Traits::MaxBiasedExponent) { biased = Traits::MaxBiasedExponent; }

                BigUInt bits;
                if (coefficient.BitLength() <= Traits::SmallCoefficientBits)
                {
                    bits = BigUInt::FromUInt64(static_cast<UInt64>(biased))
                           .ShiftLeft(Traits::SmallCoefficientBits);
                    bits = BigUInt::Or(bits, coefficient);
                }
                else
                {
                    const UInt64 continuationMask = (1ull << Traits::ExpContinuation) - 1ull;
                    BigUInt parts = BigUInt::FromUInt64(3ull).ShiftLeft(Traits::TotalBits - 3);
                    parts = BigUInt::Or(parts, BigUInt::FromUInt64(
                        static_cast<UInt64>(biased >> Traits::ExpContinuation))
                        .ShiftLeft(Traits::TotalBits - 5));
                    parts = BigUInt::Or(parts, BigUInt::FromUInt64(
                        static_cast<UInt64>(biased) & continuationMask)
                        .ShiftLeft(Traits::LargeCoefficientBits));
                    parts = BigUInt::Or(parts, coefficient.ExtractField(0, Traits::LargeCoefficientBits));
                    bits = parts;
                }
                if (negative) { bits.SetBit(Traits::TotalBits - 1); }
                return bits;
            }

            /// <summary>函数 <c>EncodeSpecial</c>：按参数完成对应操作。</summary>
            /// <param name="combination">输入参数 <c>combination</c>。</param>
            /// <param name="negative">输入参数 <c>negative</c>。</param>
            /// <param name="signaling">输入参数 <c>signaling</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BigUInt EncodeSpecial(UInt64 combination, bool negative,
                                                       bool signaling) noexcept
            {
                BigUInt bits = BigUInt::FromUInt64(combination).ShiftLeft(Traits::TotalBits - 6);
                if (signaling) { bits.SetBit(Traits::TotalBits - 7); }
                if (negative) { bits.SetBit(Traits::TotalBits - 1); }
                return bits;
            }
        };

        /// <summary>类型 <c>SignedBig</c>：职责与用法见下列公开成员。</summary>
        struct SignedBig
        {
            /// <summary>符号是否为负。</summary>
            bool negative = false;
            /// <summary>尾数绝对值。</summary>
            BigUInt magnitude;
            /// <summary>十进制指数。</summary>
            int exponent = 0;
            /// <summary>表示更低位还有非零数字的粘滞标志。</summary>
            bool tail = false;
        };

        /// <summary>
        /// 精确求和（不进行舍入）。指数差超过 cap 时把较小量压成最低位的粘性 1，
        /// 既避免了上万位的中间整数，又能正确复现「极小量不足以改变舍入」。
        /// </summary>
        [[nodiscard]] inline SignedBig ExactSum(const SignedBig& left, const SignedBig& right,
                                                int cap) noexcept
        {
            if (left.magnitude.IsZero() && right.magnitude.IsZero())
            {
                return SignedBig{left.negative && right.negative, BigUInt(),
                                 left.exponent < right.exponent ? left.exponent : right.exponent, false};
            }
            // 零的量子指数没有数值意义：若把它当成"较大量"去封顶对齐，
            // 会把真正非零的较小量压成粘性位（0E-32 + 1E-397 会算出 1E-182）。
            // 这里把零的指数夹到非零操作数的 cap 邻域内，既保留 min(ea,eb)
            // 的理想指数语义，又不会触发错误的封顶分支。
            SignedBig leftAdjusted = left;
            SignedBig rightAdjusted = right;
            if (left.magnitude.IsZero() && !right.magnitude.IsZero())
            {
                if (left.exponent - right.exponent > cap) { leftAdjusted.exponent = right.exponent + cap; }
                else if (right.exponent - left.exponent > cap) { leftAdjusted.exponent = right.exponent - cap; }
            }
            else if (right.magnitude.IsZero() && !left.magnitude.IsZero())
            {
                if (right.exponent - left.exponent > cap) { rightAdjusted.exponent = left.exponent + cap; }
                else if (left.exponent - right.exponent > cap) { rightAdjusted.exponent = left.exponent - cap; }
            }
            const int base = leftAdjusted.exponent < rightAdjusted.exponent
                           ? leftAdjusted.exponent : rightAdjusted.exponent;
            const int deltaLeft = leftAdjusted.exponent - base;
            const int deltaRight = rightAdjusted.exponent - base;
            if (deltaLeft > cap || deltaRight > cap)
            {
                const bool leftLarger = leftAdjusted.exponent > rightAdjusted.exponent;
                const SignedBig& big = leftLarger ? leftAdjusted : rightAdjusted;
                const SignedBig& small = leftLarger ? rightAdjusted : leftAdjusted;
                BigUInt magnitude = big.magnitude;
                magnitude.MultiplyPow10(cap);
                if (big.negative == small.negative)
                {
                    magnitude.AddSmall(1);
                }
                else
                {
                    const BigUInt one = BigUInt::FromUInt64(1);
                    if (BigUInt::Compare(magnitude, one) > 0)
                    {
                        magnitude = BigUInt::Subtract(magnitude, one);
                    }
                }
                return SignedBig{big.negative, magnitude, big.exponent - cap, true};
            }

            BigUInt a = leftAdjusted.magnitude;
            BigUInt b = rightAdjusted.magnitude;
            a.MultiplyPow10(deltaLeft);
            b.MultiplyPow10(deltaRight);
            if (leftAdjusted.negative == rightAdjusted.negative)
            {
                return SignedBig{leftAdjusted.negative, BigUInt::Add(a, b), base,
                                 leftAdjusted.tail || rightAdjusted.tail};
            }
            const int order = BigUInt::Compare(a, b);
            if (order == 0)
            {
                return SignedBig{false, BigUInt(), base, false};
            }
            return SignedBig{order > 0 ? leftAdjusted.negative : rightAdjusted.negative,
                             order > 0 ? BigUInt::Subtract(a, b) : BigUInt::Subtract(b, a),
                             base, leftAdjusted.tail || rightAdjusted.tail};
        }

        // ====================================================================
        //  BasicDecimalIeee —— Decimal32 / Decimal64 / Decimal128 的公共实现
        // ====================================================================
        template <class Traits>
        /// <summary>类型 <c>BasicDecimalIeee</c>：职责与用法见下列公开成员。</summary>
        class BasicDecimalIeee
        {
        public:
            /// <summary>别名 <c>Storage</c>：等价于声明中的目标类型。</summary>
            using Storage = typename Traits::Storage;

        private:
            Storage raw{};

            explicit constexpr BasicDecimalIeee(Storage bits, bool /* tag */) noexcept
                : raw(bits)
            {}

            /// <summary>由内部位模式构造数值。</summary>
            /// <param name="bits">低位对齐的位模式。</param>
            /// <returns>对应的数值。</returns>
            [[nodiscard]] static BasicDecimalIeee FromBigBits(const BigUInt& bits) noexcept
            {
                return BasicDecimalIeee(IeeeCodec<Traits>::Pack(bits), true);
            }

            /// <summary>把存储值展开成内部位模式。</summary>
            /// <param name="bits">存储值。</param>
            /// <returns>对应的大整数位模式。</returns>
            [[nodiscard]] static BigUInt ToBigBits(Storage bits) noexcept
            {
                return IeeeCodec<Traits>::Unpack(bits);
            }

            /// <summary>解码当前值的各位字段。</summary>
            /// <returns>符号、类别、尾数与指数。</returns>
            [[nodiscard]] Unpacked Unpack() const noexcept
            {
                return BidCodec<Traits>::Decode(ToBigBits(raw));
            }

            [[nodiscard]] static BasicDecimalIeee MakeFinite(bool negative,
                                                             const BigUInt& coefficient,
                                                             int exponent) noexcept
            {
                return FromBigBits(BidCodec<Traits>::EncodeFinite(negative, coefficient, exponent));
            }

            /// <summary>构造指定符号的无穷。</summary>
            /// <param name="negative">true 为负无穷，false 为正无穷。</param>
            /// <returns>无穷值。</returns>
            [[nodiscard]] static BasicDecimalIeee MakeInfinity(bool negative) noexcept
            {
                return FromBigBits(BidCodec<Traits>::EncodeSpecial(30, negative, false));
            }

            /// <summary>构造一个安静 NaN。</summary>
            /// <returns>NaN 值。</returns>
            [[nodiscard]] static BasicDecimalIeee MakeNaN() noexcept
            {
                return FromBigBits(BidCodec<Traits>::EncodeSpecial(31, false, false));
            }

            /// <summary>构造带指定符号与量子指数的零。</summary>
            /// <param name="negative">零的符号。</param>
            /// <param name="exponent">量子指数。</param>
            /// <returns>零值。</returns>
            [[nodiscard]] static BasicDecimalIeee MakeZero(bool negative, int exponent) noexcept
            {
                return MakeFinite(negative, BigUInt(), exponent);
            }

            /// <summary>把舍入结果转成数值，溢出则变成无穷。</summary>
            /// <param name="rounded">舍入内核的输出。</param>
            /// <returns>对应的数值。</returns>
            [[nodiscard]] static BasicDecimalIeee FromRounded(const RoundedNumber& rounded) noexcept
            {
                if (rounded.overflow) { return MakeInfinity(rounded.negative); }
                return MakeFinite(rounded.negative, rounded.coefficient, rounded.exponent);
            }

            /// <summary>由 64 位整数构造，经精度规整。</summary>
            /// <param name="magnitude">绝对值。</param>
            /// <param name="negative">符号。</param>
            /// <returns>对应的有限数值。</returns>
            [[nodiscard]] static BasicDecimalIeee FromInteger(UInt64 magnitude, bool negative) noexcept
            {
                const RoundedNumber rounded = RoundExact(
                    negative, BigUInt::FromUInt64(magnitude), 0, false, 0,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                return FromRounded(rounded);
            }

            /// <summary>把解码结果转成精确求和可用的带符号大整数。</summary>
            /// <param name="value">已解码的字段。</param>
            /// <returns>带符号、尾数、指数形式；sticky 为 false。</returns>
            [[nodiscard]] static SignedBig ToSignedBig(const Unpacked& value) noexcept
            {
                return SignedBig{value.negative, value.coefficient, value.exponent, false};
            }

        public:
            /// <summary>构造值为 +0 的数值。</summary>
            constexpr BasicDecimalIeee() noexcept = default;

            template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
            /// <summary>由任意整型构造，按精度规整为有限值。</summary>
            /// <param name="value">整型值，符号被保留。</param>
            BasicDecimalIeee(T value) noexcept
            {
                UInt64 magnitude = 0;
                bool negative = false;
                if constexpr (std::is_signed_v<T>)
                {
                    negative = value < 0;
                    magnitude = negative ? (0ull - static_cast<UInt64>(value))
                                         : static_cast<UInt64>(value);
                }
                else
                {
                    magnitude = static_cast<UInt64>(value);
                }
                *this = FromInteger(magnitude, negative);
            }

            /// <summary>由双精度构造，NaN/无穷被保留为对应特殊值。</summary>
            /// <param name="value">有限或特殊的双精度值。</param>
            explicit BasicDecimalIeee(Float64 value) noexcept
            {
                if (std::isnan(value)) { *this = MakeNaN(); return; }
                if (std::isinf(value)) { *this = MakeInfinity(value < 0); return; }
                char buffer[64];
                DecimalDetail::FormatShortest(value, buffer, sizeof(buffer));
                (void)TryParse(buffer, *this);
            }

            /// <summary>由单精度构造，语义同双精度重载。</summary>
            /// <param name="value">有限或特殊的单精度值。</param>
            explicit BasicDecimalIeee(Float32 value) noexcept
            {
                if (std::isnan(value)) { *this = MakeNaN(); return; }
                if (std::isinf(value)) { *this = MakeInfinity(value < 0); return; }
                char buffer[64];
                DecimalDetail::FormatShortest(value, buffer, sizeof(buffer));
                (void)TryParse(buffer, *this);
            }

            /// <summary>由 96 位 Decimal 转换，经字符串往返做精度规整。</summary>
            /// <param name="value">源 Decimal 值。</param>
            explicit BasicDecimalIeee(const Decimal& value) noexcept
            {
                (void)TryParse(value.ToString().CStr(), *this);
            }

            /// <summary>由原始位模式构造，不做校验。</summary>
            /// <param name="bits">某种宽度（32/64/128）的 IEEE 位模式。</param>
            /// <returns>按该位模式解释的数值。</returns>
            [[nodiscard]] static constexpr BasicDecimalIeee FromBits(Storage bits) noexcept
            {
                return BasicDecimalIeee(bits, true);
            }

            /// <summary>取底层原始位模式。</summary>
            /// <returns>与 <c>FromBits</c> 互逆的存储值。</returns>
            [[nodiscard]] constexpr Storage GetBits() const noexcept { return raw; }

            // ---- 常量 ----
            /// <summary>正零。</summary>
            static const BasicDecimalIeee Zero;
            /// <summary>负零（符号位为 1 的零）。</summary>
            static const BasicDecimalIeee NegativeZero;
            /// <summary>值 1。</summary>
            static const BasicDecimalIeee One;
            /// <summary>值 -1。</summary>
            static const BasicDecimalIeee NegativeOne;
            /// <summary>安静 NaN。</summary>
            static const BasicDecimalIeee NaN;
            /// <summary>正无穷。</summary>
            static const BasicDecimalIeee PositiveInfinity;
            /// <summary>负无穷。</summary>
            static const BasicDecimalIeee NegativeInfinity;
            /// <summary>可表示的最大有限值。</summary>
            static const BasicDecimalIeee MaxValue;
            /// <summary>可表示的最小有限值（最负）。</summary>
            static const BasicDecimalIeee MinValue;
            /// <summary>最小正次正规数，即 10^Etiny。</summary>
            static const BasicDecimalIeee Epsilon;
            /// <summary>圆周率 π，按本类型精度截断。</summary>
            static const BasicDecimalIeee Pi;
            /// <summary>自然常数 e，按本类型精度截断。</summary>
            static const BasicDecimalIeee E;
            /// <summary>圆周率的两倍 τ，按本类型精度截断。</summary>
            static const BasicDecimalIeee Tau;

            // ---- 分类 ----
            /// <summary>判断是否为 NaN（含 signaling）。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>是 NaN 返回 true。</returns>
            [[nodiscard]] static bool IsNaN(BasicDecimalIeee value) noexcept { return value.Unpack().nan; }
            /// <summary>判断是否为无穷（正或负）。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>是无穷返回 true。</returns>
            [[nodiscard]] static bool IsInfinity(BasicDecimalIeee value) noexcept { return value.Unpack().infinity; }
            /// <summary>判断是否为有限数（非 NaN 非无穷）。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>有限数返回 true。</returns>
            [[nodiscard]] static bool IsFinite(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                return !unpacked.nan && !unpacked.infinity;
            }
            /// <summary>判断符号位是否为负，对零或 NaN 也看符号位。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>符号位为 1 返回 true。</returns>
            [[nodiscard]] static bool IsNegative(BasicDecimalIeee value) noexcept { return value.Unpack().negative; }
            /// <summary>判断是否为正无穷。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>正无穷返回 true。</returns>
            [[nodiscard]] static bool IsPositiveInfinity(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                return unpacked.infinity && !unpacked.negative;
            }
            /// <summary>判断是否为负无穷。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>负无穷返回 true。</returns>
            [[nodiscard]] static bool IsNegativeInfinity(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                return unpacked.infinity && unpacked.negative;
            }
            /// <summary>判断是否为零（含负零），NaN 与无穷不算。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>尾数为零的有限值返回 true。</returns>
            [[nodiscard]] static bool IsZero(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                return !unpacked.nan && !unpacked.infinity && unpacked.coefficient.IsZero();
            }
            /// <summary>判断是否为 signaling NaN。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>是 signaling NaN 返回 true。</returns>
            [[nodiscard]] static bool IsSignaling(BasicDecimalIeee value) noexcept
            {
                return value.Unpack().signaling;
            }
            /// <summary>判断是否为次正规数：使用最小量子指数且最高有效位不足。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>次正规返回 true；零、NaN、无穷均返回 false。</returns>
            [[nodiscard]] static bool IsSubnormal(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                if (unpacked.nan || unpacked.infinity || unpacked.coefficient.IsZero()) { return false; }
                return unpacked.exponent == Traits::Etiny
                    && BigUInt::Compare(unpacked.coefficient, Pow10(Traits::Digits - 1)) < 0;
            }
            /// <summary>判断是否为正规有限数（非零、非次正规）。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>正规数返回 true。</returns>
            [[nodiscard]] static bool IsNormal(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                return !unpacked.nan && !unpacked.infinity
                    && !unpacked.coefficient.IsZero() && !IsSubnormal(value);
            }
            /// <summary>判断数值是否为整数（尾数可被 10^-exponent 整除）。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>小数部分为零返回 true；NaN/无穷返回 false。</returns>
            [[nodiscard]] static bool IsInteger(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                if (unpacked.nan || unpacked.infinity) { return false; }
                if (unpacked.coefficient.IsZero() || unpacked.exponent >= 0) { return true; }
                BigUInt copy = unpacked.coefficient;
                bool fractional = false;
                for (int i = 0; i < -unpacked.exponent; ++i)
                {
                    if (copy.DivideSmall(10) != 0) { fractional = true; }
                }
                return !fractional;
            }
            /// <summary>返回数值符号。</summary>
            /// <param name="value">待判断的值。</param>
            /// <returns>负 -1，零或 NaN 为 0，正 1；无穷按其符号。</returns>
            [[nodiscard]] static Int32 Sign(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                if (unpacked.nan || unpacked.coefficient.IsZero()) { return 0; }
                return unpacked.negative ? -1 : 1;
            }
            /// <summary>返回以 10 为底的无偏指数（数值最高位对应的 10 的幂）。</summary>
            /// <param name="value">待查询的值。</param>
            /// <returns>指数；零或 NaN 返回 Int32 最小值，无穷返回最大值。</returns>
            [[nodiscard]] static Int32 ILogB(BasicDecimalIeee value) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                if (unpacked.nan || unpacked.coefficient.IsZero())
                {
                    return std::numeric_limits<Int32>::min();
                }
                if (unpacked.infinity) { return std::numeric_limits<Int32>::max(); }
                return unpacked.exponent + DecimalDetail::DigitCount(unpacked.coefficient) - 1;
            }
            /// <summary>取十进制量子指数（未偏置）。</summary>
            /// <param name="value">待查询的值。</param>
            /// <returns>指数；特殊值按其位模式解释。</returns>
            [[nodiscard]] static Int32 GetExponent(BasicDecimalIeee value) noexcept
            {
                return value.Unpack().exponent;
            }
            /// <summary>取尾数（不含符号与指数）。</summary>
            /// <param name="value">待查询的值。</param>
            /// <returns>尾数大整数。</returns>
            [[nodiscard]] static BigUInt GetCoefficient(const BasicDecimalIeee& value) noexcept
            {
                return value.Unpack().coefficient;
            }

            // ---- 位级工具 ----
            /// <summary>清除符号位返回绝对值，对 NaN 同样清符号。</summary>
            /// <param name="value">原始值。</param>
            /// <returns>非负的数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Abs(BasicDecimalIeee value) noexcept
            {
                BigUInt bits = ToBigBits(value.raw);
                bits.ClearBit(Traits::TotalBits - 1);
                return FromBigBits(bits);
            }
            /// <summary>翻转符号位返回相反数，对零产生负零。</summary>
            /// <param name="value">原始值。</param>
            /// <returns>符号取反的数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Negate(BasicDecimalIeee value) noexcept
            {
                BigUInt bits = ToBigBits(value.raw);
                const int signBit = Traits::TotalBits - 1;
                if (bits.TestBit(signBit)) { bits.ClearBit(signBit); }
                else { bits.SetBit(signBit); }
                return FromBigBits(bits);
            }
            /// <summary>函数 <c>CopySign</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="sign">输入参数 <c>sign</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee CopySign(BasicDecimalIeee value,
                                                           BasicDecimalIeee sign) noexcept
            {
                const Unpacked other = sign.Unpack();
                BigUInt bits = ToBigBits(value.raw);
                const int signBit = Traits::TotalBits - 1;
                if (other.negative) { bits.SetBit(signBit); }
                else { bits.ClearBit(signBit); }
                return FromBigBits(bits);
            }

            // ---- 比较：返回 -2 表示无序（NaN）----
            /// <summary>按 IEEE 规则比较两值，先按量级再按对齐后的尾数。</summary>
            /// <param name="left">左操作数。</param>
            /// <param name="right">右操作数。</param>
            /// <returns>小 -1、相等 0、大 1；任一为 NaN 返回 -2 表示无序。</returns>
            [[nodiscard]] static int Compare(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
            {
                const Unpacked a = left.Unpack();
                const Unpacked b = right.Unpack();
                if (a.nan || b.nan) { return -2; }
                if (a.infinity || b.infinity)
                {
                    if (a.infinity && b.infinity)
                    {
                        return a.negative == b.negative ? 0 : (a.negative ? -1 : 1);
                    }
                    if (a.infinity) { return a.negative ? -1 : 1; }
                    return b.negative ? 1 : -1;
                }
                if (a.coefficient.IsZero() && b.coefficient.IsZero()) { return 0; }
                if (a.negative != b.negative) { return a.negative ? -1 : 1; }
                if (!a.coefficient.IsZero() && !b.coefficient.IsZero())
                {
                    const int adjustedA = a.exponent + DecimalDetail::DigitCount(a.coefficient) - 1;
                    const int adjustedB = b.exponent + DecimalDetail::DigitCount(b.coefficient) - 1;
                    if (adjustedA != adjustedB)
                    {
                        const int larger = adjustedA > adjustedB ? 1 : -1;
                        return a.negative ? -larger : larger;
                    }
                }
                const int base = a.exponent < b.exponent ? a.exponent : b.exponent;
                BigUInt ca = a.coefficient;
                BigUInt cb = b.coefficient;
                ca.MultiplyPow10(a.exponent - base);
                cb.MultiplyPow10(b.exponent - base);
                const int order = BigUInt::Compare(ca, cb);
                return a.negative ? -order : order;
            }

            /// <summary>按数值判断相等，忽略同值 cohort（尾随零）差异。</summary>
            /// <param name="other">要比较的值。</param>
            /// <returns>数值相等返回 true；NaN 永不相等。</returns>
            [[nodiscard]] bool Equals(BasicDecimalIeee other) const noexcept
            {
                return Compare(*this, other) == 0;
            }

            /// <summary>计算数值哈希，同值 cohort 得到相同哈希。</summary>
            /// <returns>哈希值；NaN、无穷、零各有固定处理。</returns>
            [[nodiscard]] SizeType GetHashCode() const noexcept
            {
                const Unpacked unpacked = Unpack();
                UInt64 hash = 1469598103934665603ull;
                if (unpacked.nan) { return static_cast<SizeType>(hash); }
                if (unpacked.infinity)
                {
                    hash ^= unpacked.negative ? 0x5555555555555555ull : 0xAAAAAAAAAAAAAAAAull;
                    return static_cast<SizeType>(hash * 1099511628211ull);
                }
                if (unpacked.coefficient.IsZero()) { return 0; }
                char digits[BigUInt::DigitCapacity];
                int count = unpacked.coefficient.ToDigits(digits, BigUInt::DigitCapacity);
                int exponent = unpacked.exponent;
                // 去掉尾随零，让 1 / 1.0 / 1.00 这类同值 cohort 得到同一个哈希
                while (count > 1 && digits[count - 1] == '0') { --count; ++exponent; }
                for (int i = 0; i < count; ++i)
                {
                    hash = (hash ^ static_cast<UInt64>(static_cast<unsigned char>(digits[i])))
                           * 1099511628211ull;
                }
                hash = (hash ^ static_cast<UInt64>(static_cast<UInt32>(exponent + Traits::BiasValue)))
                       * 1099511628211ull;
                if (unpacked.negative) { hash ^= 0x9E3779B97F4A7C15ull; }
                return static_cast<SizeType>(hash ^ (hash >> 32));
            }

            // ---- 解析 / 格式化 ----
            /// <summary>解析十进制文本，支持 NaN/Infinity，按精度规整且不抛异常。</summary>
            /// <param name="text">以 null 结尾的输入，可为 null。</param>
            /// <param name="result">成功时写入结果，失败时置为零。</param>
            /// <returns>解析成功返回 true。</returns>
            [[nodiscard]] static bool TryParse(const char* text, BasicDecimalIeee& result) noexcept
            {
                result = BasicDecimalIeee();
                const ParsedNumber parsed = DecimalDetail::ParseNumber(text);
                switch (parsed.kind)
                {
                    case NumberKind::NaN:
                        result = MakeNaN();
                        return true;
                    case NumberKind::Infinity:
                        result = MakeInfinity(parsed.negative);
                        return true;
                    case NumberKind::Finite:
                        break;
                    default:
                        return false;
                }
                const RoundedNumber rounded = RoundExact(
                    parsed.negative, parsed.coefficient, parsed.exponent, parsed.tail,
                    parsed.exponent, Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                result = FromRounded(rounded);
                return true;
            }

            /// <summary><c>TryParse(const char*, ...)</c> 的 String 重载。</summary>
            /// <param name="text">要解析的字符串。</param>
            /// <param name="result">成功时写入结果。</param>
            /// <returns>解析成功返回 true。</returns>
            [[nodiscard]] static bool TryParse(const String& text, BasicDecimalIeee& result) noexcept
            {
                return TryParse(text.CStr(), result);
            }

            /// <summary>解析文本，失败抛 <c>FormatException</c>。</summary>
            /// <param name="text">以 null 结尾的输入。</param>
            /// <returns>解析出的数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Parse(const char* text)
            {
                BasicDecimalIeee result;
                if (!TryParse(text, result))
                {
                    ASL_THROW(Runtime::FormatException, String("Decimal: invalid input string."));
                }
                return result;
            }

            /// <summary><c>Parse(const char*)</c> 的 String 重载。</summary>
            /// <param name="text">要解析的字符串。</param>
            /// <returns>解析出的数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Parse(const String& text)
            {
                return Parse(text.CStr());
            }

            /// <summary>生成十进制字符串，极端量级用科学计数法。</summary>
            /// <returns>如 "NaN"、"Infinity"、"1.23E+30" 或普通小数。</returns>
            [[nodiscard]] String ToString() const
            {
                const Unpacked unpacked = Unpack();
                if (unpacked.nan) { return String("NaN"); }
                if (unpacked.infinity)
                {
                    return String(unpacked.negative ? "-Infinity" : "Infinity");
                }
                char digits[BigUInt::DigitCapacity];
                const int count = unpacked.coefficient.ToDigits(digits, BigUInt::DigitCapacity);
                const int adjusted = unpacked.exponent + count - 1;
                StringBuilder builder;
                if (unpacked.negative) { builder.Append('-'); }

                if (adjusted <= -7 || adjusted >= 21)
                {
                    int end = count;
                    while (end > 1 && digits[end - 1] == '0') { --end; }
                    builder.Append(digits[0]);
                    if (end > 1)
                    {
                        builder.Append('.');
                        builder.Append(digits + 1, static_cast<SizeType>(end - 1));
                    }
                    builder.Append('E');
                    if (adjusted >= 0) { builder.Append('+'); }
                    builder.Append(static_cast<Int32>(adjusted));
                }
                else if (unpacked.exponent >= 0)
                {
                    builder.Append(digits, static_cast<SizeType>(count));
                    for (int i = 0; i < unpacked.exponent; ++i) { builder.Append('0'); }
                }
                else
                {
                    const int point = count + unpacked.exponent;
                    if (point > 0)
                    {
                        builder.Append(digits, static_cast<SizeType>(point));
                        builder.Append('.');
                        builder.Append(digits + point, static_cast<SizeType>(count - point));
                    }
                    else
                    {
                        builder.Append("0.");
                        for (int i = 0; i < -point; ++i) { builder.Append('0'); }
                        builder.Append(digits, static_cast<SizeType>(count));
                    }
                }
                return builder.ToStringMove();
            }

            /// <summary>转换为双精度，保留 NaN/无穷语义。</summary>
            /// <returns>最接近的 Float64 值。</returns>
            [[nodiscard]] Float64 ToDouble() const
            {
                const Unpacked unpacked = Unpack();
                if (unpacked.nan) { return std::numeric_limits<Float64>::quiet_NaN(); }
                if (unpacked.infinity)
                {
                    return unpacked.negative ? -std::numeric_limits<Float64>::infinity()
                                            : std::numeric_limits<Float64>::infinity();
                }
                return std::strtod(ToString().CStr(), nullptr);
            }
            /// <summary>转换为单精度，可能损失精度。</summary>
            /// <returns>最接近的 Float32 值。</returns>
            [[nodiscard]] Float32 ToSingle() const { return static_cast<Float32>(ToDouble()); }
            /// <summary>转换为 96 位 Decimal，经字符串往返。</summary>
            /// <returns>对应的 Decimal；超出范围时抛 <c>FormatException</c>。</returns>
            [[nodiscard]] Decimal ToDecimal() const { return Decimal::Parse(ToString()); }
            /// <summary>向零截断转换为 64 位整数，溢出按饱和处理。</summary>
            /// <returns>整数值；NaN/无穷/零返回 0。</returns>
            [[nodiscard]] Int64 ToInt64() const
            {
                const Unpacked unpacked = Unpack();
                if (unpacked.nan || unpacked.infinity || unpacked.coefficient.IsZero()) { return 0; }
                // 直接对定点整数做乘/除，不再「转成字符串再 strtoll」：
                // 旧路径每次都要格式化整串（堆分配）再解析回来。
                DecimalDetail::BigUInt magnitude = unpacked.coefficient;
                if (!DecimalDetail::ToIntegerMagnitude(unpacked.exponent, magnitude))
                {
                    // 放大过程溢出（远超 64 位）→ 按饱和处理，与 strtoll 行为一致
                    return unpacked.negative ? (std::numeric_limits<Int64>::min)()
                                             : (std::numeric_limits<Int64>::max)();
                }

                const bool fits = magnitude.BitLength() <= 64;
                const UInt64 value = fits ? magnitude.LowUInt64() : 0;
                if (unpacked.negative)
                {
                    const UInt64 limit =
                        static_cast<UInt64>((std::numeric_limits<Int64>::max)()) + 1ull;
                    if (!fits || value > limit) { return (std::numeric_limits<Int64>::min)(); }
                    return static_cast<Int64>(0ull - value);
                }
                if (!fits || value > static_cast<UInt64>((std::numeric_limits<Int64>::max)()))
                {
                    return (std::numeric_limits<Int64>::max)();
                }
                return static_cast<Int64>(value);
            }
            /// <summary>向零截断转换为 32 位整数。</summary>
            /// <returns>Int32 值，由 <c>ToInt64</c> 截断而来。</returns>
            [[nodiscard]] Int32 ToInt32() const { return static_cast<Int32>(ToInt64()); }
            /// <summary>向零截断转换为无符号 64 位整数，溢出按饱和处理。</summary>
            /// <returns>整数值；负数、NaN、无穷、零返回 0。</returns>
            [[nodiscard]] UInt64 ToUInt64() const
            {
                const Unpacked unpacked = Unpack();
                if (unpacked.nan || unpacked.infinity || unpacked.negative
                    || unpacked.coefficient.IsZero())
                {
                    return 0;
                }
                // 同 ToInt64：定点乘除替代「格式化 + strtoull」。
                DecimalDetail::BigUInt magnitude = unpacked.coefficient;
                if (!DecimalDetail::ToIntegerMagnitude(unpacked.exponent, magnitude))
                {
                    return (std::numeric_limits<UInt64>::max)();
                }
                if (magnitude.BitLength() > 64) { return (std::numeric_limits<UInt64>::max)(); }
                return magnitude.LowUInt64();
            }

            /// <summary>显式转换为双精度。</summary>
            /// <returns>最接近的 Float64 值。</returns>
            [[nodiscard]] explicit operator Float64() const { return ToDouble(); }
            /// <summary>显式转换为单精度。</summary>
            /// <returns>最接近的 Float32 值。</returns>
            [[nodiscard]] explicit operator Float32() const { return ToSingle(); }
            /// <summary>显式转换为 96 位 Decimal。</summary>
            /// <returns>对应的 Decimal。</returns>
            [[nodiscard]] explicit operator Decimal() const { return ToDecimal(); }
            /// <summary>显式转换为 64 位整数。</summary>
            /// <returns>ToInt64 的结果。</returns>
            [[nodiscard]] explicit operator Int64() const { return ToInt64(); }

            // ---- 四则运算 ----
            /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Add(BasicDecimalIeee left,
                                                      BasicDecimalIeee right) noexcept
            {
                const Unpacked a = left.Unpack();
                const Unpacked b = right.Unpack();
                if (a.nan || b.nan) { return MakeNaN(); }
                if (a.infinity || b.infinity)
                {
                    if (a.infinity && b.infinity)
                    {
                        return a.negative == b.negative ? MakeInfinity(a.negative) : MakeNaN();
                    }
                    return MakeInfinity(a.infinity ? a.negative : b.negative);
                }
                if (a.coefficient.IsZero() && b.coefficient.IsZero())
                {
                    const int base = a.exponent < b.exponent ? a.exponent : b.exponent;
                    return MakeZero(a.negative && b.negative, base);
                }
                const SignedBig sum = ExactSum(ToSignedBig(a), ToSignedBig(b), Traits::AlignCap);
                const int preferred = a.exponent < b.exponent ? a.exponent : b.exponent;
                if (sum.magnitude.IsZero())
                {
                    return MakeZero(false, preferred);
                }
                const RoundedNumber rounded = RoundExact(
                    sum.negative, sum.magnitude, sum.exponent, sum.tail, preferred,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                return FromRounded(rounded);
            }

            /// <summary>函数 <c>Subtract</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Subtract(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                return Add(left, Negate(right));
            }

            /// <summary>函数 <c>Multiply</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Multiply(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                const Unpacked a = left.Unpack();
                const Unpacked b = right.Unpack();
                const bool negative = a.negative != b.negative;
                if (a.nan || b.nan) { return MakeNaN(); }
                if (a.infinity || b.infinity)
                {
                    if ((a.infinity && b.coefficient.IsZero() && !b.infinity)
                        || (b.infinity && a.coefficient.IsZero() && !a.infinity))
                    {
                        return MakeNaN();
                    }
                    return MakeInfinity(negative);
                }
                const int exponent = a.exponent + b.exponent;
                if (a.coefficient.IsZero() || b.coefficient.IsZero())
                {
                    return MakeZero(negative, exponent);
                }
                BigUInt product = BigUInt::Multiply(a.coefficient, b.coefficient);
                const RoundedNumber rounded = RoundExact(
                    negative, product, exponent, false, exponent,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                return FromRounded(rounded);
            }

            /// <summary>函数 <c>Divide</c>：按参数完成对应操作。</summary>
            /// <param name="dividend">输入参数 <c>dividend</c>。</param>
            /// <param name="divisor">输入参数 <c>divisor</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Divide(BasicDecimalIeee dividend,
                                                         BasicDecimalIeee divisor) noexcept
            {
                const Unpacked a = dividend.Unpack();
                const Unpacked b = divisor.Unpack();
                const bool negative = a.negative != b.negative;
                if (a.nan || b.nan) { return MakeNaN(); }
                if (a.infinity)
                {
                    return b.infinity ? MakeNaN() : MakeInfinity(negative);
                }
                if (b.infinity) { return MakeZero(negative, 0); }
                if (b.coefficient.IsZero())
                {
                    return a.coefficient.IsZero() ? MakeNaN() : MakeInfinity(negative);
                }
                if (a.coefficient.IsZero())
                {
                    return MakeZero(negative, a.exponent - b.exponent);
                }
                const int digitsA = DecimalDetail::DigitCount(a.coefficient);
                const int digitsB = DecimalDetail::DigitCount(b.coefficient);
                const int shift = Traits::Digits + 2 + digitsB - digitsA;
                BigUInt numerator = a.coefficient;
                numerator.MultiplyPow10(shift);
                BigUInt quotient;
                BigUInt remainder;
                BigUInt::DivMod(numerator, b.coefficient, quotient, remainder);
                const int exponent = a.exponent - b.exponent - shift;
                // Python / .NET 的除法 cohort：非精确商保留满 P 位（含尾随零），
                // 只有整除（余数为 0）才向理想指数剥离尾随零。
                const int preferred = remainder.IsZero()
                    ? (a.exponent - b.exponent) : (std::numeric_limits<Int32>::min() + 1);
                const RoundedNumber rounded = RoundExact(
                    negative, quotient, exponent, !remainder.IsZero(), preferred,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                return FromRounded(rounded);
            }

            /// <summary>函数 <c>Remainder</c>：按参数完成对应操作。</summary>
            /// <param name="dividend">输入参数 <c>dividend</c>。</param>
            /// <param name="divisor">输入参数 <c>divisor</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Remainder(BasicDecimalIeee dividend,
                                                            BasicDecimalIeee divisor) noexcept
            {
                return Subtract(dividend, Multiply(Truncate(Divide(dividend, divisor)), divisor));
            }

            /// <summary>融合乘加：乘积不先舍入，与加数精确求和后只舍入一次</summary>
            [[nodiscard]] static BasicDecimalIeee FusedMultiplyAdd(BasicDecimalIeee left,
                                                                    BasicDecimalIeee right,
                                                                    BasicDecimalIeee addend) noexcept
            {
                const Unpacked a = left.Unpack();
                const Unpacked b = right.Unpack();
                const Unpacked c = addend.Unpack();
                if (a.nan || b.nan || c.nan || a.infinity || b.infinity || c.infinity)
                {
                    return Add(Multiply(left, right), addend);
                }
                const bool productNegative = a.negative != b.negative;
                if (a.coefficient.IsZero() || b.coefficient.IsZero())
                {
                    return Add(MakeZero(productNegative, a.exponent + b.exponent), addend);
                }
                SignedBig product{productNegative,
                                  BigUInt::Multiply(a.coefficient, b.coefficient),
                                  a.exponent + b.exponent, false};
                const SignedBig sum = ExactSum(product, ToSignedBig(c), Traits::AlignCap);
                const int preferred = product.exponent < c.exponent ? product.exponent : c.exponent;
                if (sum.magnitude.IsZero()) { return MakeZero(false, preferred); }
                const RoundedNumber rounded = RoundExact(
                    sum.negative, sum.magnitude, sum.exponent, sum.tail, preferred,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                return FromRounded(rounded);
            }

            // ---- 取整 / 舍入 ----
            /// <summary>函数 <c>Round</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="digits">输入参数 <c>digits</c>。</param>
            /// <param name="mode">输入参数 <c>mode</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Round(BasicDecimalIeee value, int digits,
                                                        MidpointRounding mode) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                if (unpacked.nan || unpacked.infinity || unpacked.coefficient.IsZero())
                {
                    return value;
                }
                if (digits < -Traits::Digits - 40 || digits > Traits::Digits + 40)
                {
                    return value;
                }
                const int target = -digits;
                char buffer[BigUInt::DigitCapacity];
                int count = unpacked.coefficient.ToDigits(buffer, BigUInt::DigitCapacity);
                int exponent = unpacked.exponent;
                bool tail = false;
                if (exponent < target)
                {
                    DropRightDigits(buffer, count, exponent, target - exponent, tail,
                                    unpacked.negative, mode);
                }
                else if (exponent > target)
                {
                    int extra = exponent - target;
                    if (extra > BigUInt::DigitCapacity - count)
                    {
                        extra = BigUInt::DigitCapacity - count;
                    }
                    for (int i = 0; i < extra; ++i) { buffer[count + i] = '0'; }
                    count += extra;
                    exponent = target;
                }
                const BigUInt coefficient = BigUInt::FromDigits(buffer, count);
                const RoundedNumber rounded = RoundExact(
                    unpacked.negative, coefficient, exponent, false, target,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum, mode);
                return FromRounded(rounded);
            }

            /// <summary>按银行家舍入保留指定的小数位数。</summary>
            /// <param name="value">原始值。</param>
            /// <param name="digits">保留的小数位数，可为负表示对整数位舍入。</param>
            /// <returns>舍入后的值；NaN/无穷/零原样返回。</returns>
            [[nodiscard]] static BasicDecimalIeee Round(BasicDecimalIeee value, int digits) noexcept
            {
                return Round(value, digits, MidpointRounding::ToEven);
            }
            /// <summary>按银行家舍入取整到最近的整数。</summary>
            /// <param name="value">原始值。</param>
            /// <returns>整数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Round(BasicDecimalIeee value) noexcept
            {
                return Round(value, 0, MidpointRounding::ToEven);
            }
            /// <summary>函数 <c>Round</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="mode">输入参数 <c>mode</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Round(BasicDecimalIeee value,
                                                        MidpointRounding mode) noexcept
            {
                return Round(value, 0, mode);
            }
            /// <summary>向下取整到不大于该值的整数。</summary>
            /// <param name="value">原始值。</param>
            /// <returns>整数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Floor(BasicDecimalIeee value) noexcept
            {
                const MidpointRounding mode = IsNegative(value)
                    ? MidpointRounding::ToNegativeInfinity : MidpointRounding::ToZero;
                return Round(value, 0, mode);
            }
            /// <summary>向上取整到不小于该值的整数。</summary>
            /// <param name="value">原始值。</param>
            /// <returns>整数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Ceiling(BasicDecimalIeee value) noexcept
            {
                const MidpointRounding mode = IsNegative(value)
                    ? MidpointRounding::ToZero : MidpointRounding::ToPositiveInfinity;
                return Round(value, 0, mode);
            }
            /// <summary>向零截断丢弃小数部分。</summary>
            /// <param name="value">原始值。</param>
            /// <returns>整数值。</returns>
            [[nodiscard]] static BasicDecimalIeee Truncate(BasicDecimalIeee value) noexcept
            {
                return Round(value, 0, MidpointRounding::ToZero);
            }

            /// <summary>计算 value 乘以 10^exponent，即平移量子指数。</summary>
            /// <param name="value">原始值。</param>
            /// <param name="exponent">要加的指数，被夹到 [-20000, 20000]。</param>
            /// <returns>缩放后的值；NaN/无穷/零原样返回。</returns>
            [[nodiscard]] static BasicDecimalIeee ScaleB(BasicDecimalIeee value, int exponent) noexcept
            {
                const Unpacked unpacked = value.Unpack();
                if (unpacked.nan || unpacked.infinity || unpacked.coefficient.IsZero())
                {
                    return value;
                }
                if (exponent > 20000) { exponent = 20000; }
                if (exponent < -20000) { exponent = -20000; }
                const int result = unpacked.exponent + exponent;
                const RoundedNumber rounded = RoundExact(
                    unpacked.negative, unpacked.coefficient, result, false, result,
                    Traits::Digits, Traits::Etiny, Traits::MaxQuantum);
                return FromRounded(rounded);
            }

            /// <summary>函数 <c>Max</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Max(BasicDecimalIeee left,
                                                      BasicDecimalIeee right) noexcept
            {
                if (IsNaN(left) || IsNaN(right)) { return MakeNaN(); }
                return Compare(left, right) >= 0 ? left : right;
            }
            /// <summary>函数 <c>Min</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Min(BasicDecimalIeee left,
                                                      BasicDecimalIeee right) noexcept
            {
                if (IsNaN(left) || IsNaN(right)) { return MakeNaN(); }
                return Compare(left, right) <= 0 ? left : right;
            }
            /// <summary>函数 <c>Clamp</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="minimum">输入参数 <c>minimum</c>。</param>
            /// <param name="maximum">输入参数 <c>maximum</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee Clamp(BasicDecimalIeee value,
                                                        BasicDecimalIeee minimum,
                                                        BasicDecimalIeee maximum) noexcept
            {
                return Min(Max(value, minimum), maximum);
            }
            /// <summary>函数 <c>MaxMagnitude</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee MaxMagnitude(BasicDecimalIeee left,
                                                               BasicDecimalIeee right) noexcept
            {
                return Compare(Abs(left), Abs(right)) >= 0 ? Abs(left) : Abs(right);
            }
            /// <summary>函数 <c>MinMagnitude</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static BasicDecimalIeee MinMagnitude(BasicDecimalIeee left,
                                                               BasicDecimalIeee right) noexcept
            {
                return Compare(Abs(left), Abs(right)) <= 0 ? Abs(left) : Abs(right);
            }

            // ---- 运算符 ----
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator+(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                return Add(left, right);
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator-(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                return Subtract(left, right);
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator*(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                return Multiply(left, right);
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator/(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                return Divide(left, right);
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator%(BasicDecimalIeee left,
                                                           BasicDecimalIeee right) noexcept
            {
                return Remainder(left, right);
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator-(BasicDecimalIeee value) noexcept
            {
                return Negate(value);
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend BasicDecimalIeee operator+(BasicDecimalIeee value) noexcept
            {
                return value;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            friend BasicDecimalIeee& operator+=(BasicDecimalIeee& left,
                                               BasicDecimalIeee right) noexcept
            {
                left = left + right;
                return left;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            friend BasicDecimalIeee& operator-=(BasicDecimalIeee& left,
                                               BasicDecimalIeee right) noexcept
            {
                left = left - right;
                return left;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            friend BasicDecimalIeee& operator*=(BasicDecimalIeee& left,
                                               BasicDecimalIeee right) noexcept
            {
                left = left * right;
                return left;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            friend BasicDecimalIeee& operator/=(BasicDecimalIeee& left,
                                               BasicDecimalIeee right) noexcept
            {
                left = left / right;
                return left;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend bool operator==(BasicDecimalIeee left,
                                                 BasicDecimalIeee right) noexcept
            {
                return Compare(left, right) == 0;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend bool operator!=(BasicDecimalIeee left,
                                                 BasicDecimalIeee right) noexcept
            {
                return Compare(left, right) != 0;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend bool operator<(BasicDecimalIeee left,
                                                BasicDecimalIeee right) noexcept
            {
                return Compare(left, right) == -1;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend bool operator>(BasicDecimalIeee left,
                                                BasicDecimalIeee right) noexcept
            {
                return Compare(left, right) == 1;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend bool operator<=(BasicDecimalIeee left,
                                                 BasicDecimalIeee right) noexcept
            {
                const int order = Compare(left, right);
                return order == -1 || order == 0;
            }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] friend bool operator>=(BasicDecimalIeee left,
                                                 BasicDecimalIeee right) noexcept
            {
                const int order = Compare(left, right);
                return order == 1 || order == 0;
            }
        };

        template <class Traits>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Zero = BasicDecimalIeee<Traits>();
        template <class Traits>
        /// <summary>函数 <c>MakeZero</c>：按参数完成对应操作。</summary>
        /// <param name="true">输入参数 <c>true</c>。</param>
        /// <param name="arg2">输入参数 <c>0</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NegativeZero =
            BasicDecimalIeee<Traits>::MakeZero(true, 0);
        template <class Traits>
        /// <summary>函数 <c>MakeFinite</c>：按参数完成对应操作。</summary>
        /// <param name="false">输入参数 <c>false</c>。</param>
        /// <param name="arg2">输入参数 <c>BigUInt::FromUInt64(1)</c>。</param>
        /// <param name="arg3">输入参数 <c>0</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::One =
            BasicDecimalIeee<Traits>::MakeFinite(false, BigUInt::FromUInt64(1), 0);
        template <class Traits>
        /// <summary>函数 <c>MakeFinite</c>：按参数完成对应操作。</summary>
        /// <param name="true">输入参数 <c>true</c>。</param>
        /// <param name="arg2">输入参数 <c>BigUInt::FromUInt64(1)</c>。</param>
        /// <param name="arg3">输入参数 <c>0</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NegativeOne =
            BasicDecimalIeee<Traits>::MakeFinite(true, BigUInt::FromUInt64(1), 0);
        template <class Traits>
        /// <summary>函数 <c>MakeNaN</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NaN =
            BasicDecimalIeee<Traits>::MakeNaN();
        template <class Traits>
        /// <summary>函数 <c>MakeInfinity</c>：按参数完成对应操作。</summary>
        /// <param name="false">输入参数 <c>false</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::PositiveInfinity =
            BasicDecimalIeee<Traits>::MakeInfinity(false);
        template <class Traits>
        /// <summary>函数 <c>MakeInfinity</c>：按参数完成对应操作。</summary>
        /// <param name="true">输入参数 <c>true</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NegativeInfinity =
            BasicDecimalIeee<Traits>::MakeInfinity(true);
        template <class Traits>
        /// <summary>函数 <c>MakeFinite</c>：按参数完成对应操作。</summary>
        /// <param name="false">输入参数 <c>false</c>。</param>
        /// <param name="arg2">输入参数 <c>MaxCoefficientFor(Traits::Digits)</c>。</param>
        /// <param name="MaxQuantum">输入参数 <c>MaxQuantum</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::MaxValue =
            BasicDecimalIeee<Traits>::MakeFinite(false, MaxCoefficientFor(Traits::Digits),
                                                Traits::MaxQuantum);
        template <class Traits>
        /// <summary>函数 <c>MakeFinite</c>：按参数完成对应操作。</summary>
        /// <param name="true">输入参数 <c>true</c>。</param>
        /// <param name="arg2">输入参数 <c>MaxCoefficientFor(Traits::Digits)</c>。</param>
        /// <param name="MaxQuantum">输入参数 <c>MaxQuantum</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::MinValue =
            BasicDecimalIeee<Traits>::MakeFinite(true, MaxCoefficientFor(Traits::Digits),
                                                Traits::MaxQuantum);
        template <class Traits>
        /// <summary>函数 <c>MakeFinite</c>：按参数完成对应操作。</summary>
        /// <param name="false">输入参数 <c>false</c>。</param>
        /// <param name="arg2">输入参数 <c>BigUInt::FromUInt64(1)</c>。</param>
        /// <param name="Etiny">输入参数 <c>Etiny</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Epsilon =
            BasicDecimalIeee<Traits>::MakeFinite(false, BigUInt::FromUInt64(1), Traits::Etiny);
        template <class Traits>
        /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>"3.141592653589793238462643383279503"</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Pi =
            BasicDecimalIeee<Traits>::Parse("3.141592653589793238462643383279503");
        template <class Traits>
        /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>"2.718281828459045235360287471352662"</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::E =
            BasicDecimalIeee<Traits>::Parse("2.718281828459045235360287471352662");
        template <class Traits>
        /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>"6.283185307179586476925286766559006"</c>。</param>
        /// <returns>操作结果。</returns>
        inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Tau =
            BasicDecimalIeee<Traits>::Parse("6.283185307179586476925286766559006");

        /// <summary>别名 <c>Decimal32Traits</c>：等价于声明中的目标类型。</summary>
        using Decimal32Traits = IeeeTraits<32, 7, 101, 6, 20>;
        /// <summary>别名 <c>Decimal64Traits</c>：等价于声明中的目标类型。</summary>
        using Decimal64Traits = IeeeTraits<64, 16, 398, 8, 50>;
        /// <summary>别名 <c>Decimal128Traits</c>：等价于声明中的目标类型。</summary>
        using Decimal128Traits = IeeeTraits<128, 34, 6176, 12, 110>;
    }  // namespace DecimalDetail

    /// <summary>别名 <c>Decimal32</c>：等价于声明中的目标类型。</summary>
    using Decimal32 = DecimalDetail::BasicDecimalIeee<DecimalDetail::Decimal32Traits>;
    /// <summary>别名 <c>Decimal64</c>：等价于声明中的目标类型。</summary>
    using Decimal64 = DecimalDetail::BasicDecimalIeee<DecimalDetail::Decimal64Traits>;
    /// <summary>别名 <c>Decimal128</c>：等价于声明中的目标类型。</summary>
    using Decimal128 = DecimalDetail::BasicDecimalIeee<DecimalDetail::Decimal128Traits>;

    /// <summary>把 96 位 Decimal 转换为 decimal32（IEEE 754，7 位有效数字）。</summary>
    /// <param name="value">源 Decimal 值。</param>
    /// <returns>按 decimal32 精度规整后的值。</returns>
    [[nodiscard]] inline Decimal32 ToDecimal32(const Decimal& value) noexcept { return Decimal32(value); }
    /// <summary>把 96 位 Decimal 转换为 decimal64（16 位有效数字）。</summary>
    /// <param name="value">源 Decimal 值。</param>
    /// <returns>按 decimal64 精度规整后的值。</returns>
    [[nodiscard]] inline Decimal64 ToDecimal64(const Decimal& value) noexcept { return Decimal64(value); }
    /// <summary>把 96 位 Decimal 转换为 decimal128（34 位有效数字）。</summary>
    /// <param name="value">源 Decimal 值。</param>
    /// <returns>按 decimal128 精度规整后的值。</returns>
    [[nodiscard]] inline Decimal128 ToDecimal128(const Decimal& value) noexcept { return Decimal128(value); }

    template <class Traits>
    /// <summary>把 IEEE 十进制值格式化为字符串。</summary>
    /// <param name="value">要格式化的值。</param>
    /// <returns>十进制或科学计数法表示。</returns>
    [[nodiscard]] inline String ToString(const DecimalDetail::BasicDecimalIeee<Traits>& value)
    {
        return value.ToString();
    }

    template <class Traits>
    /// <summary>计算 IEEE 十进制值的数值哈希。</summary>
    /// <param name="value">待哈希的值。</param>
    /// <returns>与相等语义一致的哈希值。</returns>
    [[nodiscard]] inline SizeType HashOf(const DecimalDetail::BasicDecimalIeee<Traits>& value) noexcept
    {
        return value.GetHashCode();
    }

    /// <summary>计算 Decimal 的数值哈希。</summary>
    /// <param name="value">待哈希的值。</param>
    /// <returns>与相等语义一致的哈希值。</returns>
    [[nodiscard]] inline SizeType HashOf(Decimal value) noexcept { return value.GetHashCode(); }
}  // namespace ASL
