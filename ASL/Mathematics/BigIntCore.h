#pragma once

// ============================================================================
//  ASL/Mathematics/BigIntCore.h
//  大整数内核：limb 层的全部基础算法
//
//  数据布局
//  --------------------------------------------------------------------------
//    * 小端 limb 序列：limbs[0] 是最低有效位
//    * 只表示“绝对值”（符号由上层 BigInt 单独保存，即符号-数值表示法）
//    * 高位零 limb 一律被裁剪（Trim），保证表示的唯一性
//
//  limb 宽度的选择
//  --------------------------------------------------------------------------
//    * 默认 32 位 limb + 64 位中间结果：所有编译器（含 MSVC cl.exe）原生支持
//      32x32->64 乘法与 64/32 除法，纯可移植。
//    * 若编译器提供 __int128（Clang / GCC）且用户定义了
//      ASL_BIGINT_USE_64BIT_LIMBS，则切换为 64 位 limb，乘法吞吐翻倍。
//      （MSVC 没有 128 位除法，因此绝不会走这条路）
//      注意：该模式下的估商会用到 128 位除法，需要编译器运行时提供
//      __udivti3（Linux 的 libgcc / compiler-rt 自带）。Windows 上用
//      clang-cl 风格链接 MSVC 运行库时链接不到它——这是该可选模式的
//      已知限制，默认的 32 位 limb 路径不受影响。
//
//  算法
//  --------------------------------------------------------------------------
//    * 加 / 减：O(n) 带进位 / 借位
//    * 乘：小数学校法 O(n·m)；超过阈值自动切换 Karatsuba O(n^1.585)
//    * 除：Knuth 算法 D（归一化 + 逐位估计 + 回退修正）
//    * 进制转换：按 10^9 分块做“乘加”，把 O(n²) 的常数压到 1/9
// ============================================================================

#include "../Collections/Span.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Traits.h"

#include <cstring>

namespace ASL::Mathematics::Implementation
{
    // ------------------------------------------------------------------------
    // limb 类型
    // ------------------------------------------------------------------------
#if ASL_HAS_INT128 && defined(ASL_BIGINT_USE_64BIT_LIMBS)
    /// <summary>别名 <c>Limb</c>：等价于声明中的目标类型。</summary>
    using Limb = UInt64;
    /// <summary>别名 <c>DoubleLimb</c>：等价于声明中的目标类型。</summary>
    using DoubleLimb = UInt128;
    /// <summary>保存 <c>LimbBits</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr SizeType LimbBits = 64;
#else
    /// <summary>别名 <c>Limb</c>：等价于声明中的目标类型。</summary>
    using Limb = UInt32;
    /// <summary>别名 <c>DoubleLimb</c>：等价于声明中的目标类型。</summary>
    using DoubleLimb = UInt64;
    /// <summary>保存 <c>LimbBits</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr SizeType LimbBits = 32;
#endif

    /// <summary>保存 <c>LimbBytes</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr SizeType LimbBytes = sizeof(Limb);
    /// <summary>保存 <c>LimbMaxValue</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr Limb LimbMaxValue = static_cast<Limb>(~static_cast<Limb>(0));
    /// <summary>保存 <c>LimbBase</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr DoubleLimb LimbBase = static_cast<DoubleLimb>(LimbMaxValue) + 1;

    /// <summary>别名 <c>LimbList</c>：等价于声明中的目标类型。</summary>
    using LimbList = Collections::List<Limb>;
    /// <summary>别名 <c>LimbSpan</c>：等价于声明中的目标类型。</summary>
    using LimbSpan = Collections::Span<const Limb>;

    /// <summary>十进制分块基数：每块 9 位，保证 10^9 能放进任意 limb</summary>
    inline constexpr Limb DecimalChunkBase = 1000000000;
    /// <summary>保存 <c>DecimalChunkDigits</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr int DecimalChunkDigits = 9;

    // ------------------------------------------------------------------------
    // 双精度 limb 运算
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>LimbMath</c>：职责与用法见下列公开成员。</summary>
    struct LimbMath
    {
        /// <summary>a * b -&gt; (high, low)</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Multiply(Limb a, Limb b, Limb& high, Limb& low) noexcept
        {
#if ASL_HAS_INT128 && defined(ASL_BIGINT_USE_64BIT_LIMBS)
            DoubleLimb product = static_cast<DoubleLimb>(a) * static_cast<DoubleLimb>(b);
            low = static_cast<Limb>(product);
            high = static_cast<Limb>(product >> LimbBits);
#else
            DoubleLimb product = static_cast<DoubleLimb>(a) * static_cast<DoubleLimb>(b);
            low = static_cast<Limb>(product & LimbMaxValue);
            high = static_cast<Limb>(product >> LimbBits);
#endif
        }

        /// <summary>(high, low) / divisor -&gt; 商；remainder 为余数。要求 high &lt; divisor</summary>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="divisor">其类型与用途由方法签名决定。</param>
        /// <param name="remainder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Limb Divide(Limb high, Limb low, Limb divisor, Limb& remainder) noexcept
        {
#if ASL_HAS_INT128 && defined(ASL_BIGINT_USE_64BIT_LIMBS)
            DoubleLimb dividend = (static_cast<DoubleLimb>(high) << LimbBits) | static_cast<DoubleLimb>(low);
            Limb quotient = static_cast<Limb>(dividend / divisor);
            remainder = static_cast<Limb>(dividend % divisor);
            return quotient;
#else
            DoubleLimb dividend = (static_cast<DoubleLimb>(high) << LimbBits) | static_cast<DoubleLimb>(low);
            Limb quotient = static_cast<Limb>(dividend / divisor);
            remainder = static_cast<Limb>(dividend % divisor);
            return quotient;
#endif
        }
    };

    // ------------------------------------------------------------------------
    // 内核
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>BigIntCore</c>：职责与用法见下列公开成员。</summary>
    struct BigIntCore
    {
        // ---- 规整化 ----

        /// <summary>去掉高位零 limb，保持表示的唯一性</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Trim(LimbList& value) noexcept
        {
            while (!value.IsEmpty() && value.Back() == 0)
            {
                value.PopBack();
            }
        }

        /// <summary>比较绝对值：返回 -1 / 0 / 1</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static int Compare(LimbSpan a, LimbSpan b) noexcept
        {
            if (a.Count() != b.Count())
            {
                return a.Count() < b.Count() ? -1 : 1;
            }
            for (SizeType i = a.Count(); i > 0; --i)
            {
                if (a[i - 1] != b[i - 1])
                {
                    return a[i - 1] < b[i - 1] ? -1 : 1;
                }
            }
            return 0;
        }

        /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsZero(LimbSpan value) noexcept
        {
            return value.IsEmpty();
        }

        /// <summary>有效比特数（0 返回 0）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static SizeType BitLength(LimbSpan value) noexcept
        {
            if (value.IsEmpty())
            {
                return 0;
            }
            return (value.Count() - 1) * LimbBits +
                   static_cast<SizeType>(LimbBits - BitOperations::CountLeadingZeros(value.Back()));
        }

        /// <summary>获取 <c>GetBit</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static bool GetBit(LimbSpan value, SizeType index) noexcept
        {
            SizeType limbIndex = index / LimbBits;
            if (limbIndex >= value.Count())
            {
                return false;
            }
            return ((value[limbIndex] >> (index % LimbBits)) & 1) != 0;
        }

        /// <summary>设置某一位（会按需扩容）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="bit">位索引或位掩码。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void SetBit(LimbList& value, SizeType index, bool bit) noexcept
        {
            SizeType limbIndex = index / LimbBits;
            if (limbIndex >= value.Count())
            {
                if (!bit)
                {
                    return;
                }
                value.Resize(limbIndex + 1);
            }
            Limb mask = static_cast<Limb>(1) << (index % LimbBits);
            if (bit)
            {
                value[limbIndex] |= mask;
            }
            else
            {
                value[limbIndex] &= static_cast<Limb>(~mask);
                Trim(value);
            }
        }

        // ---- 加 / 减 ----

        /// <summary>out = a + b（out 不可与 a / b 为同一对象）</summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void Add(LimbList& out, LimbSpan a, LimbSpan b)
        {
            SizeType maxLength = (a.Count() > b.Count()) ? a.Count() : b.Count();
            out.Clear();
            out.Resize(maxLength);

            Limb carry = 0;
            for (SizeType i = 0; i < maxLength; ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(carry);
                if (i < a.Count())
                {
                    sum += a[i];
                }
                if (i < b.Count())
                {
                    sum += b[i];
                }
                out[i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> LimbBits);
            }
            if (carry != 0)
            {
                out.PushBack(carry);
            }
            Trim(out);
        }

        /// <summary>out = a - b，要求 a &gt;= b</summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void Subtract(LimbList& out, LimbSpan a, LimbSpan b)
        {
            out.Clear();
            out.Resize(a.Count());

            Limb borrow = 0;
            for (SizeType i = 0; i < a.Count(); ++i)
            {
                DoubleLimb subtrahend = static_cast<DoubleLimb>((i < b.Count()) ? b[i] : 0) + borrow;
                DoubleLimb minuend = static_cast<DoubleLimb>(a[i]);

                if (minuend < subtrahend)
                {
                    out[i] = static_cast<Limb>(minuend + LimbBase - subtrahend);
                    borrow = 1;
                }
                else
                {
                    out[i] = static_cast<Limb>(minuend - subtrahend);
                    borrow = 0;
                }
            }
            Trim(out);
        }

        /// <summary>target += addend &lt;&lt; (offset 个 limb)</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="addend">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void AddAt(LimbList& target, SizeType offset, LimbSpan addend)
        {
            if (addend.IsEmpty())
            {
                return;
            }
            if (target.Count() < offset + addend.Count())
            {
                target.Resize(offset + addend.Count());
            }

            Limb carry = 0;
            for (SizeType i = 0; i < addend.Count(); ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(target[offset + i]) + addend[i] + carry;
                target[offset + i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> LimbBits);
            }

            SizeType position = offset + addend.Count();
            while (carry != 0 && position < target.Count())
            {
                DoubleLimb sum = static_cast<DoubleLimb>(target[position]) + carry;
                target[position] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> LimbBits);
                ++position;
            }
            if (carry != 0)
            {
                target.PushBack(carry);
            }
        }

        /// <summary>target -= subtrahend &lt;&lt; (offset 个 limb)，调用方保证不会下溢</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="subtrahend">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void SubtractAt(LimbList& target, SizeType offset, LimbSpan subtrahend)
        {
            if (subtrahend.IsEmpty())
            {
                return;
            }

            Limb borrow = 0;
            for (SizeType i = 0; i < subtrahend.Count(); ++i)
            {
                SizeType index = offset + i;
                DoubleLimb sub = static_cast<DoubleLimb>(subtrahend[i]) + borrow;
                DoubleLimb current = static_cast<DoubleLimb>(target[index]);

                if (current < sub)
                {
                    target[index] = static_cast<Limb>(current + LimbBase - sub);
                    borrow = 1;
                }
                else
                {
                    target[index] = static_cast<Limb>(current - sub);
                    borrow = 0;
                }
            }

            SizeType position = offset + subtrahend.Count();
            while (borrow != 0 && position < target.Count())
            {
                if (target[position] == 0)
                {
                    target[position] = LimbMaxValue;
                }
                else
                {
                    target[position] -= 1;
                    borrow = 0;
                }
                ++position;
            }
            Trim(target);
        }

        /// <summary>乘以一个小因子并加上一个小的加数：value = value * factor + addend</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="factor">其类型与用途由方法签名决定。</param>
        /// <param name="addend">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void MultiplyAddSmall(LimbList& value, Limb factor, Limb addend)
        {
            if (value.IsEmpty() && addend == 0)
            {
                return;
            }

            Limb carry = 0;
            for (SizeType i = 0; i < value.Count(); ++i)
            {
                Limb high;
                Limb low;
                LimbMath::Multiply(value[i], factor, high, low);
                DoubleLimb sum = static_cast<DoubleLimb>(low) + carry;
                value[i] = static_cast<Limb>(sum);
                carry = high + static_cast<Limb>(sum >> LimbBits);
            }
            if (carry != 0)
            {
                value.PushBack(carry);
            }

            // 加 addend
            if (addend != 0)
            {
                SizeType index = 0;
                Limb carryAdd = addend;
                while (carryAdd != 0)
                {
                    if (index == value.Count())
                    {
                        value.PushBack(0);
                    }
                    DoubleLimb sum = static_cast<DoubleLimb>(value[index]) + carryAdd;
                    value[index] = static_cast<Limb>(sum);
                    carryAdd = static_cast<Limb>(sum >> LimbBits);
                    ++index;
                }
            }
            Trim(value);
        }

        // ---- 乘 ----

        /// <summary>小数学校法（基线）：O(n·m)</summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void MultiplySchool(LimbList& out, LimbSpan a, LimbSpan b)
        {
            out.Clear();
            if (a.IsEmpty() || b.IsEmpty())
            {
                return;
            }

            out.Resize(a.Count() + b.Count());
            for (SizeType i = 0; i < a.Count(); ++i)
            {
                if (a[i] == 0)
                {
                    continue;
                }
                Limb carry = 0;
                for (SizeType j = 0; j < b.Count(); ++j)
                {
                    Limb high;
                    Limb low;
                    LimbMath::Multiply(a[i], b[j], high, low);

                    DoubleLimb sum = static_cast<DoubleLimb>(out[i + j]) + low + carry;
                    out[i + j] = static_cast<Limb>(sum);
                    carry = high + static_cast<Limb>(sum >> LimbBits);
                }
                out[i + b.Count()] = carry;
            }
            Trim(out);
        }

        /// <summary>
        /// 固定缓冲区乘法：结果写入调用方提供的 out（容量 outCapacity 个 limb），
        /// 超出部分直接截断（用于 FixedBigInt 的“定宽回绕”语义），全程无堆分配。
        /// 返回实际写入的有效 limb 数。
        /// </summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="outCapacity">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static SizeType MultiplyFixed(Limb* out, SizeType outCapacity, LimbSpan a, LimbSpan b) noexcept
        {
            if (out == nullptr || outCapacity == 0 || a.IsEmpty() || b.IsEmpty())
            {
                if (out != nullptr && outCapacity > 0)
                {
                    std::memset(static_cast<void*>(out), 0, outCapacity * LimbBytes);
                }
                return 0;
            }

            std::memset(static_cast<void*>(out), 0, outCapacity * LimbBytes);

            for (SizeType i = 0; i < a.Count(); ++i)
            {
                if (a[i] == 0)
                {
                    continue;
                }
                Limb carry = 0;
                for (SizeType j = 0; j < b.Count(); ++j)
                {
                    SizeType position = i + j;
                    if (position >= outCapacity)
                    {
                        break;
                    }
                    Limb high;
                    Limb low;
                    LimbMath::Multiply(a[i], b[j], high, low);

                    DoubleLimb sum = static_cast<DoubleLimb>(out[position]) + low + carry;
                    out[position] = static_cast<Limb>(sum);
                    carry = high + static_cast<Limb>(sum >> LimbBits);
                }
                SizeType finalPosition = i + b.Count();
                if (carry != 0 && finalPosition < outCapacity)
                {
                    out[finalPosition] = static_cast<Limb>(out[finalPosition] + carry);
                }
            }

            SizeType used = outCapacity;
            while (used > 0 && out[used - 1] == 0)
            {
                --used;
            }
            return used;
        }

        // ---- 除 ----
        //
        //  Knuth 算法 D（TAOCP Vol.2 §4.3.1），3.2 节的实现细节遵循
        //  Hacker's Delight 的 divmnu 版本：
        //    1. 归一化：把除数左移，使最高 limb 的最高位为 1，
        //       这样商位估计 qhat 的误差不超过 2；
        //    2. 逐位估计 qhat = (un[j+n], un[j+n-1]) / vn[n-1]，
        //       再用 vn[n-2] 做一次乘法比较修正；
        //    3. 乘减，若结果为负则回补一次除数（qhat 减 1）。
        //
        //  关键点：乘减必须用“双倍宽度 + 有符号差”完成，否则
        //  (productLow + carry) 超过一个 limb 时借位会丢，余数随之出错。
        // --------------------------------------------------------------------

        /// <summary>
        /// window[0 .. n] -= multiplier × value[0 .. n-1]
        /// 返回 true 表示结果为负（调用方需回补除数）
        /// </summary>
        /// <param name="window">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="multiplier">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static bool MultiplySubtract(Limb* window, LimbSpan value, Limb multiplier) noexcept
        {
            SizeType count = value.Count();
            if constexpr (LimbBits == 64)
            {
                // 64 位 limb 只在 ASL_HAS_INT128 时启用（见文件头），但 if constexpr 的
                // 分支即使不成立也要能解析，所以这里必须把引用 UInt128 的代码真正编译掉，
                // 否则 -DASL_NO_INT128=1 整个库都编不过。
#if !ASL_HAS_INT128
                (void)window;
                (void)value;
                (void)multiplier;
                return false;
#else
                UInt128 carry = 0;
                for (SizeType i = 0; i < count; ++i)
                {
                    UInt128 product = static_cast<UInt128>(multiplier) * static_cast<UInt128>(value[i]);
                    Int128 difference = static_cast<Int128>(window[i]) -
                                        static_cast<Int128>(static_cast<Limb>(product)) -
                                        static_cast<Int128>(carry);
                    window[i] = static_cast<Limb>(difference);
                    // difference 为负时右移得到 -1，等价于“多借 1 个 limb”
                    carry = static_cast<UInt128>(product >> LimbBits) -
                            static_cast<UInt128>(difference >> LimbBits);
                }
                Int128 top = static_cast<Int128>(window[count]) - static_cast<Int128>(carry);
                window[count] = static_cast<Limb>(top);
                return top < 0;
#endif
            }
            else
            {
                UInt64 carry = 0;
                for (SizeType i = 0; i < count; ++i)
                {
                    UInt64 product = static_cast<UInt64>(multiplier) * static_cast<UInt64>(value[i]);
                    Int64 difference = static_cast<Int64>(window[i]) -
                                       static_cast<Int64>(static_cast<Limb>(product)) -
                                       static_cast<Int64>(carry);
                    window[i] = static_cast<Limb>(difference);
                    carry = static_cast<UInt64>(product >> LimbBits) -
                            static_cast<UInt64>(difference >> LimbBits);
                }
                Int64 top = static_cast<Int64>(window[count]) - static_cast<Int64>(carry);
                window[count] = static_cast<Limb>(top);
                return top < 0;
            }
        }

        /// <summary>window[0 .. n] += value[0 .. n-1]（回补除数）</summary>
        /// <param name="window">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void MultiplyAddBack(Limb* window, LimbSpan value) noexcept
        {
            Limb carry = 0;
            SizeType count = value.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                DoubleLimb sum = static_cast<DoubleLimb>(window[i]) +
                                 static_cast<DoubleLimb>(value[i]) +
                                 static_cast<DoubleLimb>(carry);
                window[i] = static_cast<Limb>(sum);
                carry = static_cast<Limb>(sum >> LimbBits);
            }
            window[count] = static_cast<Limb>(window[count] + carry);   // 必然回绕到 0
        }

        /// <summary>
        /// 估商 + 修正（Knuth D3 的高精度形式）。
        ///
        /// 前置条件：un[index .. index+n] 与 vn 都已归一化，且
        /// un[index+n] &lt;= vn[n-1]（Knuth 的不变式）。
        ///
        /// 关键点：当 un[index+n] == vn[n-1] 时，两位除法的商恰好等于基数 b，
        /// 直接塞进一个 limb 会静默丢最高位（这就是曾经 `(p-1)² mod p` 出错的
        /// 根因）。Knuth 要求此时钳制到 b-1 并把“多出来的一个除数”退回到余数，
        /// 也就是 Hacker's Delight 里 `if (qhat &gt;= b)` 那一支。这里全程用
        /// DoubleLimb 承载商与余数，钳制后才缩回 Limb。
        /// </summary>
        static Limb EstimateQuotient(Limb* const un, const Limb* const vn,
                                     SizeType n, SizeType index) noexcept
        {
            DoubleLimb divisor = static_cast<DoubleLimb>(vn[n - 1]);
            DoubleLimb dividend = (static_cast<DoubleLimb>(un[index + n]) << LimbBits) |
                                  static_cast<DoubleLimb>(un[index + n - 1]);
            DoubleLimb quotient = dividend / divisor;
            DoubleLimb remainder = dividend - quotient * divisor;

            if (n < 2)
            {
                // 单 limb 除数没有 vn[n-2] 可用来修正，only 钳制
                return (quotient > static_cast<DoubleLimb>(LimbMaxValue))
                           ? LimbMaxValue
                           : static_cast<Limb>(quotient);
            }

            // 商的准确值至多比这里大 2；qhat >= b 或 qhat·vn[n-2] > rhat·b + u
            // 时回退，余数同步加上一个除数。余数加满一个 limb 即说明已到边界。
            while (quotient > static_cast<DoubleLimb>(LimbMaxValue) ||
                   quotient * static_cast<DoubleLimb>(vn[n - 2]) >
                       (remainder << LimbBits) + static_cast<DoubleLimb>(un[index + n - 2]))
            {
                --quotient;
                remainder += divisor;
                if (remainder >= LimbBase)
                {
                    break;
                }
            }
            return static_cast<Limb>(quotient);
        }

        /// <summary>
        /// 除法核心：调用方预先分配四块缓冲区
        ///   quotient  —— 长度 &gt;= m+1
        ///   remainder —— 长度 &gt;= n
        ///   unScratch —— 长度 &gt;= m+n+1
        ///   vnScratch —— 长度 &gt;= n
        /// 前置条件：divisor 非空且 dividend &gt; divisor（严格大于）
        /// </summary>
        static void DivideCore(Limb* quotient, Limb* remainder,
                               Limb* unScratch, Limb* vnScratch,
                               LimbSpan dividend, LimbSpan divisor) noexcept
        {
            SizeType n = divisor.Count();
            SizeType m = dividend.Count() - n;
            SizeType unCount = m + n + 1;

            SizeType shift = static_cast<SizeType>(BitOperations::CountLeadingZeros(divisor[n - 1]));

            std::memset(static_cast<void*>(unScratch), 0, unCount * LimbBytes);
            std::memcpy(static_cast<void*>(unScratch), static_cast<const void*>(dividend.Data()),
                        dividend.Count() * LimbBytes);
            if (shift != 0)
            {
                ShiftLeftBitsInPlace(unScratch, unCount, shift);
            }

            std::memcpy(static_cast<void*>(vnScratch), static_cast<const void*>(divisor.Data()),
                        n * LimbBytes);
            if (shift != 0)
            {
                ShiftLeftBitsInPlace(vnScratch, n, shift);
            }

            for (SizeType j = m + 1; j > 0; --j)
            {
                SizeType index = j - 1;
                Limb qhat = EstimateQuotient(unScratch, vnScratch, n, index);

                if (MultiplySubtract(unScratch + index, LimbSpan(vnScratch, n), qhat))
                {
                    --qhat;
                    MultiplyAddBack(unScratch + index, LimbSpan(vnScratch, n));
                }
                quotient[index] = qhat;
            }

            if (shift != 0)
            {
                ShiftRightBitsInPlace(unScratch, n, shift);
            }
            std::memcpy(static_cast<void*>(remainder), static_cast<const void*>(unScratch),
                        n * LimbBytes);
        }

        /// <summary>
        /// 固定缓冲区除法：被除数 a、除数 b，商写入 quotient、余数写入 remainder；
        /// 容量不足时静默截断。全程无堆分配（上限 512 个 limb）。
        /// </summary>
        static void DivideFixed(Limb* quotient, SizeType quotientCapacity,
                                Limb* remainder, SizeType remainderCapacity,
                                LimbSpan a, LimbSpan b) noexcept
        {
            if (quotient != nullptr && quotientCapacity > 0)
            {
                std::memset(static_cast<void*>(quotient), 0, quotientCapacity * LimbBytes);
            }
            if (remainder != nullptr && remainderCapacity > 0)
            {
                std::memset(static_cast<void*>(remainder), 0, remainderCapacity * LimbBytes);
            }
            if (b.IsEmpty() || a.IsEmpty() || quotientCapacity == 0 || remainderCapacity == 0)
            {
                return;
            }

            int comparison = Compare(a, b);
            if (comparison < 0)
            {
                SizeType copyCount = (a.Count() < remainderCapacity) ? a.Count() : remainderCapacity;
                std::memcpy(static_cast<void*>(remainder), static_cast<const void*>(a.Data()),
                            copyCount * LimbBytes);
                return;
            }
            if (comparison == 0)
            {
                quotient[0] = 1;
                return;
            }

            SizeType n = b.Count();
            SizeType m = a.Count() - n;
            if (n > 512 || m + n + 1 > 512)
            {
                // 超出栈缓冲上限：请改用动态 BigInt
                return;
            }

            Limb unScratch[512];
            Limb vnScratch[512];
            DivideCore(quotient, remainder, unScratch, vnScratch, a, b);
        }

        /// <summary>Karatsuba 阈值：低于此规模时，学校法的常数开销更小</summary>
        static constexpr SizeType KaratsubaThreshold = 32;

        /// <summary>乘法入口：自动在“学校法”与“Karatsuba”之间切换</summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void Multiply(LimbList& out, LimbSpan a, LimbSpan b)
        {
            if (a.IsEmpty() || b.IsEmpty())
            {
                out.Clear();
                return;
            }
            if (a.Count() < KaratsubaThreshold || b.Count() < KaratsubaThreshold)
            {
                MultiplySchool(out, a, b);
                return;
            }
            MultiplyKaratsuba(out, a, b);
        }

    private:
        /// <summary>
        /// Karatsuba：把 a = a1·B + a0，b = b1·B + b0，
        /// 用 3 次半长乘法（而非 4 次）得到结果
        /// </summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void MultiplyKaratsuba(LimbList& out, LimbSpan a, LimbSpan b)
        {
            SizeType size = (a.Count() > b.Count()) ? a.Count() : b.Count();
            SizeType half = (size + 1) / 2;

            LimbSpan aLow = SubSpanOf(a, 0, half);
            LimbSpan aHigh = SubSpanOf(a, half, a.Count() > half ? a.Count() - half : 0);
            LimbSpan bLow = SubSpanOf(b, 0, half);
            LimbSpan bHigh = SubSpanOf(b, half, b.Count() > half ? b.Count() - half : 0);

            LimbList z0;
            Multiply(z0, aLow, bLow);

            LimbList z2;
            Multiply(z2, aHigh, bHigh);

            LimbList aSum;
            Add(aSum, aLow, aHigh);
            LimbList bSum;
            Add(bSum, bLow, bHigh);

            LimbList z1;
            Multiply(z1, LimbSpan(aSum.Data(), aSum.Count()), LimbSpan(bSum.Data(), bSum.Count()));

            // z1 = (a0+a1)(b0+b1) - z0 - z2
            SubtractAt(z1, 0, LimbSpan(z0.Data(), z0.Count()));
            SubtractAt(z1, 0, LimbSpan(z2.Data(), z2.Count()));

            // out = z2·B^{2h} + z1·B^{h} + z0
            out.Clear();
            out.Resize(size * 2);
            AddAt(out, 0, LimbSpan(z0.Data(), z0.Count()));
            AddAt(out, half, LimbSpan(z1.Data(), z1.Count()));
            AddAt(out, half * 2, LimbSpan(z2.Data(), z2.Count()));
            Trim(out);
        }

    public:
        // ---- 除 ----

        /// <summary>out = dividend / divisor，remainderOut = dividend % divisor（divisor 必须非 0）</summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="remainderOut">其类型与用途由方法签名决定。</param>
        /// <param name="dividend">其类型与用途由方法签名决定。</param>
        /// <param name="divisor">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void Divide(LimbList& out, LimbList& remainderOut, LimbSpan dividend, LimbSpan divisor)
        {
            out.Clear();
            remainderOut.Clear();

            if (divisor.IsEmpty() || dividend.IsEmpty())
            {
                return;   // 除零：由上层判定
            }

            int comparison = Compare(dividend, divisor);
            if (comparison < 0)
            {
                remainderOut.Resize(dividend.Count());
                std::memcpy(static_cast<void*>(remainderOut.Data()),
                            static_cast<const void*>(dividend.Data()),
                            dividend.Count() * LimbBytes);
                return;
            }
            if (comparison == 0)
            {
                out.PushBack(1);
                return;
            }

            SizeType n = divisor.Count();
            SizeType m = dividend.Count() - n;

            LimbList unScratch;
            unScratch.Resize(m + n + 1);
            LimbList vnScratch;
            vnScratch.Resize(n);
            LimbList quotient;
            quotient.Resize(m + 1);
            remainderOut.Resize(n);

            DivideCore(quotient.Data(), remainderOut.Data(),
                       unScratch.Data(), vnScratch.Data(),
                       dividend, divisor);

            Trim(quotient);
            out.Resize(quotient.Count());
            std::memcpy(static_cast<void*>(out.Data()), static_cast<const void*>(quotient.Data()),
                        quotient.Count() * LimbBytes);
            Trim(remainderOut);
        }

        // ---- 移位 ----

        /// <summary>在已分配的 limb 数组内左移 bits 位（高位溢出丢弃）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void ShiftLeftBitsInPlace(Limb* data, SizeType count, SizeType bits) noexcept
        {
            if (bits == 0 || count == 0)
            {
                return;
            }
            SizeType limbShift = bits / LimbBits;
            SizeType bitShift = bits % LimbBits;

            if (limbShift >= count)
            {
                std::memset(static_cast<void*>(data), 0, count * LimbBytes);
                return;
            }

            if (bitShift == 0)
            {
                for (SizeType i = count - 1; i >= limbShift; --i)
                {
                    data[i] = data[i - limbShift];
                }
            }
            else
            {
                for (SizeType i = count - 1; i > limbShift; --i)
                {
                    data[i] = static_cast<Limb>((data[i - limbShift] << bitShift) |
                                                (data[i - limbShift - 1] >> (LimbBits - bitShift)));
                }
                data[limbShift] = static_cast<Limb>(data[0] << bitShift);
            }
            std::memset(static_cast<void*>(data), 0, limbShift * LimbBytes);
        }

        /// <summary>提供 <c>ShiftRightBitsInPlace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ShiftRightBitsInPlace(Limb* data, SizeType count, SizeType bits) noexcept
        {
            if (bits == 0 || count == 0)
            {
                return;
            }
            SizeType limbShift = bits / LimbBits;
            SizeType bitShift = bits % LimbBits;

            if (limbShift >= count)
            {
                std::memset(static_cast<void*>(data), 0, count * LimbBytes);
                return;
            }

            if (bitShift == 0)
            {
                for (SizeType i = 0; i + limbShift < count; ++i)
                {
                    data[i] = data[i + limbShift];
                }
            }
            else
            {
                for (SizeType i = 0; i + limbShift + 1 < count; ++i)
                {
                    data[i] = static_cast<Limb>((data[i + limbShift] >> bitShift) |
                                                (data[i + limbShift + 1] << (LimbBits - bitShift)));
                }
                data[count - limbShift - 1] = static_cast<Limb>(data[count - 1] >> bitShift);
            }
            std::memset(static_cast<void*>(data + (count - limbShift)), 0, limbShift * LimbBytes);
        }

        /// <summary>value &lt;&lt;= bits（会自动扩容）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ShiftLeft(LimbList& value, SizeType bits)
        {
            if (value.IsEmpty() || bits == 0)
            {
                return;
            }
            SizeType limbShift = bits / LimbBits;
            SizeType bitShift = bits % LimbBits;

            SizeType originalCount = value.Count();
            SizeType newCount = originalCount + limbShift + (bitShift != 0 ? 1 : 0);
            value.Resize(newCount);
            ShiftLeftBitsInPlace(value.Data(), newCount, bits);
            Trim(value);
        }

        /// <summary>value &gt;&gt;= bits（低位丢弃）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ShiftRight(LimbList& value, SizeType bits)
        {
            if (value.IsEmpty() || bits == 0)
            {
                return;
            }
            SizeType limbShift = bits / LimbBits;
            if (limbShift >= value.Count())
            {
                value.Clear();
                return;
            }
            ShiftRightBitsInPlace(value.Data(), value.Count(), bits);
            Trim(value);
        }

        // ---- 与机器整数互转 ----

        /// <summary>从输入构造或解析出 <c>FromUInt64</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void FromUInt64(LimbList& out, UInt64 value)
        {
            out.Clear();
            while (value != 0)
            {
                out.PushBack(static_cast<Limb>(value & LimbMaxValue));
                value >>= LimbBits;
            }
        }

        /// <summary>尝试转为 UInt64；放不下时返回 false</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool ToUInt64(LimbSpan value, UInt64& result)
        {
            if (value.Count() > (64 / LimbBits))
            {
                return false;
            }
            result = 0;
            for (SizeType i = value.Count(); i > 0; --i)
            {
                result = (result << LimbBits) | value[i - 1];
            }
            return true;
        }

        // ---- 十进制字符串互转 ----

        /// <summary>生成十进制表示（不含符号），字符写入 out（高位在前）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ToDecimal(LimbSpan value, Collections::List<char>& out)
        {
            out.Clear();
            if (value.IsEmpty())
            {
                out.PushBack('0');
                return;
            }

            LimbList remaining;
            remaining.Resize(value.Count());
            std::memcpy(remaining.Data(), value.Data(), value.Count() * LimbBytes);

            LimbList quotient;
            LimbList remainderPart;

            while (!remaining.IsEmpty())
            {
                Divide(quotient, remainderPart,
                       LimbSpan(remaining.Data(), remaining.Count()),
                       LimbSpan(&DecimalChunkBase, 1));

                UInt64 chunk = 0;
                if (!remainderPart.IsEmpty())
                {
                    chunk = remainderPart[0];
                }
                for (int digit = 0; digit < DecimalChunkDigits; ++digit)
                {
                    out.PushBack(static_cast<char>('0' + static_cast<int>(chunk % 10)));
                    chunk /= 10;
                }

                LimbList temp = std::move(quotient);
                remaining = std::move(temp);
            }

            // 去掉高位多余的 0，然后整体反转
            while (out.Count() > 1 && out.Back() == '0')
            {
                out.PopBack();
            }
            for (SizeType i = 0; i < out.Count() / 2; ++i)
            {
                char temp = out[i];
                out[i] = out[out.Count() - 1 - i];
                out[out.Count() - 1 - i] = temp;
            }
        }

        /// <summary>解析十进制字符串（可含前导 '+'/'-'，由调用方处理符号）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void FromDecimal(const char* text, SizeType length, LimbList& out)
        {
            out.Clear();
            if (text == nullptr || length == 0)
            {
                return;
            }

            SizeType index = 0;
            while (index < length)
            {
                SizeType chunkEnd = index;
                UInt64 chunk = 0;
                while (chunkEnd < length && chunkEnd < index + DecimalChunkDigits)
                {
                    char c = text[chunkEnd];
                    if (c < '0' || c > '9')
                    {
                        return;   // 非法字符：放弃解析
                    }
                    chunk = chunk * 10 + static_cast<UInt64>(c - '0');
                    ++chunkEnd;
                }
                SizeType digits = chunkEnd - index;
                // 关键：乘数必须是 10^(本块实际位数)，末块可能不足 9 位
                Limb power = 1;
                for (SizeType k = 0; k < digits; ++k)
                {
                    power *= 10;
                }
                MultiplyAddSmall(out, power, static_cast<Limb>(chunk));
                index += digits;
            }
            Trim(out);
        }

    private:
        /// <summary>取子视图（越界自动截断）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static LimbSpan SubSpanOf(LimbSpan source, SizeType offset, SizeType count) noexcept
        {
            if (offset >= source.Count())
            {
                return LimbSpan();
            }
            SizeType available = source.Count() - offset;
            SizeType actual = (count > available) ? available : count;
            return LimbSpan(source.Data() + offset, actual);
        }
    };

}  // namespace ASL::Mathematics::Implementation
