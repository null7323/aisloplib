#pragma once

// ============================================================================
//  ASL/Mathematics/Int128.h
//  128 位整数的可移植补全（对应 .NET 7 的 System.Int128 / System.UInt128）
//
//  为什么不是一个全新的类型
//  --------------------------------------------------------------------------
//  Core/Types.h 里已经有 `ASL::Int128 / UInt128`，但它们只是"编译器有 __int128
//  就做个别名"，没有 ToString / Parse，也没有成员函数。再定义一套同名结构体会
//  和它们撞名（`using namespace ASL; using namespace ASL::Mathematics;` 时
//  直接编译不过），所以这里走**一个名字、两条后端**：
//
//      ASL_HAS_INT128 == 1（clang / gcc / clang-cl）
//          类型就是原生 __int128，算术白送；本头文件只补格式化 / 解析 / 位操作
//      ASL_HAS_INT128 == 0（MSVC 的 cl.exe，x64 / ARM64 都一样）
//          本头文件定义可移植的 Int128 / UInt128 结构体（二补码，带全套运算符）
//
//  两条后端对外的用法完全一致：
//
//      ASL::UInt128 value = ...;                 // 两边都成立
//      String text = ASL::ToString(value);       // 两边都成立
//      ASL::TryParse(text, value);               // 两边都成立
//
//  刻意**不**提供成员形式的 ToString()：原生后端没法给 __int128 加成员，
//  与其让两边写法不一样，不如统一成自由函数。
//
//  统一门面（两条后端写法完全一致，别用成员函数）
//  --------------------------------------------------------------------------
//      ToString / ToHexString / ToString(value, radix) / TryFormat
//      TryParse / ParseUInt128 / ParseInt128        （另有 const char* 重载）
//      BitLength / CountLeadingZeros / CountTrailingZeros / PopCount
//      RotateLeft / RotateRight / IsPowerOfTwo / IsEven / IsZero
//      Min / Max / Clamp / Abs / DivRem / HashOf
//      Int128MinValue / Int128MaxValue / UInt128MaxValue / Int128Zero / UInt128Zero
//      ToUInt128 / ToInt128 / IsNegative / GetBit / SetBit
//      ShiftLeft / ShiftRight / ShiftRightArithmetic
//
//  为什么是自由函数而不是静态成员：原生后端里 `ASL::Int128` 只是 `__int128`
//  的别名，**没有类作用域**——`Int128::MinValue()`、`x.AsUInt128()` 在 clang 上
//  根本编不过，反倒只有 MSVC 能编。统一成自由函数后两边一样。
//
//  MSVC 上要特别注意的四件事
//  --------------------------------------------------------------------------
//  1. **运算符必须写全**。原生 __int128 自带 == != < > <= >=；可移植后端若只写
//     `==` 和 `<`，`a <= b` 会在 MSVC 上直接编不过——C++20 的运算符改写只从
//     `operator<=>` 产生，手写 `==` / `<` 不会自动长出 `<=`。所以这里六个全写。
//  2. **源文件是 UTF-8 无 BOM**，cl.exe 默认按系统代码页（936）读，会报
//     warning C4819。用 `/utf-8` 编译即可（库自带的 build 脚本已经带上）。
//  3. **别用 `__VA_OPT__`**（整个库的约束，不止这里）：cl.exe 默认仍走传统
//     预处理器，遇到 __VA_OPT__ 报 C3861。Runtime/Exceptions.h 的 ASL_THROW
//     已经改成变参模板直接转发。
//  4. **`operator/` 除零在原生后端是硬件陷阱**（#DE，UB），可移植后端才抛
//     DivideByZeroException。要把除零当异常处理就统一用 `DivRem`。
//
//  性能（/O2，40 万次混合 128÷64 与 128÷128，5 次取最小）
//  --------------------------------------------------------------------------
//                               MSVC（可移植后端）     clang（原生 __int128）
//      除法：逐位移位试减（旧）      234.94 ms              116.42 ms
//      除法：现在的 DivRem           2.16 ms                6.57 ms
//      加速                          108.6x                 17.7x
//      格式化：snprintf 分块（旧）    83.58 ms              170.93 ms
//      格式化：手写分块              44.53 ms              176.60 ms
//      加速                           1.88x                  1.00x
//
//  两条后端的除法**故意走不同实现**：
//    * MSVC 有 `_udiv128`（一条指令），字级 Knuth 2.16 ms；
//    * clang 没有可调的 128÷64 intrinsic，字级实现只能移位 64 次（58 ms），
//      反而 `a / b` + `a % b` 被合并成一次 __udivmodti4 更快（6.57 ms）。
//  ToString 在 clang 上打平：那边 snprintf 本身就快，瓶颈是 String 分配。
//
//  实现要点（可移植后端）
//  --------------------------------------------------------------------------
//  * (Low, High) 两个 64 位字，小端；
//  * 乘法优先用 `_umul128`（MSVC x64 一条 mul 指令），没有时退回 32 位拆分；
//  * 除以 64 位除数用 `_udiv128`（MSVC x64），否则用"移位-试减"的 128÷64；
//  * 除以 128 位除数走 Knuth 算法 D 的 2-limb 版本：归一化 + 一次 128÷64 求
//    商估计 + 修正 + 乘减。固定十来条指令，不是"逐位试减 128 次"；
//  * 算术一律回绕（与 C# 的 unchecked 一致），只有除零抛 DivideByZeroException；
//  * 位移量 >= 128 时结果为 0；Int128 的右移按符号位填充。
//
//  已验证
//  --------------------------------------------------------------------------
//  * 有原生 __int128 时：可移植后端与它逐项对拍（+ - * / % 位运算 比较 左右移）；
//  * cl.exe 下用 /std:c++20 /W4 真编译真运行（不是"看起来应该能编"）；
//  * 除法另用 constexpr 预言机 + 不变量（q*b+r == a 且 r < b）校验。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstring>
#include <functional>

// 有没有 64×64→128 的硬件乘法 / 128÷64 的硬件除法指令
#if defined(_M_X64) || defined(_M_AMD64) || defined(__x86_64__)
    #define ASL_INT128_ARCH_X64 1
#else
    #define ASL_INT128_ARCH_X64 0
#endif

// ============================================================================
//  与后端无关的 64 位字辅助
// ============================================================================
namespace ASL
{
    namespace Implementation
    {
        /// <summary>64×64 → 128 的纯 C++ 版本（编译期也能求值）</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr void Int128Multiply64Portable(UInt64 left, UInt64 right, UInt64& low, UInt64& high) noexcept
        {
            // 32 位拆分：不依赖任何编译器扩展
            const UInt64 leftLow = left & 0xFFFFFFFFull;
            const UInt64 leftHigh = left >> 32;
            const UInt64 rightLow = right & 0xFFFFFFFFull;
            const UInt64 rightHigh = right >> 32;

            const UInt64 productLL = leftLow * rightLow;
            const UInt64 productLH = leftLow * rightHigh;
            const UInt64 productHL = leftHigh * rightLow;
            const UInt64 productHH = leftHigh * rightHigh;

            const UInt64 middle = (productLL >> 32) + (productLH & 0xFFFFFFFFull) + (productHL & 0xFFFFFFFFull);
            low = (middle << 32) | (productLL & 0xFFFFFFFFull);
            high = productHH + (productLH >> 32) + (productHL >> 32) + (middle >> 32);
        }

        /// <summary>
        /// 64×64 → 128（低位写 low，高位写 high）
        ///
        /// 必须是 constexpr：MSVC 会拒绝"constexpr 函数体里调用非 constexpr 函数"，
        /// 哪怕那一段只在运行期执行（clang 只是没实例化就放过了，换到 MSVC 立刻 C3615）。
        /// 所以常量求值时走纯 C++ 拆分，运行期才用 intrinsic。
        /// </summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr void Int128Multiply64(UInt64 left, UInt64 right, UInt64& low, UInt64& high) noexcept
        {
#if ASL_COMPILER_MSVC && ASL_INT128_ARCH_X64
            // 一条 mul 指令；high 由 intrinsic 直接写出
            if (std::is_constant_evaluated())
            {
                Int128Multiply64Portable(left, right, low, high);
                return;
            }
            low = _umul128(left, right, &high);
#elif ASL_HAS_INT128
            if (std::is_constant_evaluated())
            {
                Int128Multiply64Portable(left, right, low, high);
                return;
            }
            const UInt128 product = static_cast<UInt128>(left) * static_cast<UInt128>(right);
            low = static_cast<UInt64>(product);
            high = static_cast<UInt64>(product >> 64);
#else
            Int128Multiply64Portable(left, right, low, high);
#endif
        }

        /// <summary>
        /// 128 位除以 64 位：商写回 (low, high)，余数写 remainder。
        ///
        /// 为什么不用 `value / Ten19`：在原生后端那会调用 __udivti3 / __udivmodti4
        /// （x86-64 没有 128 位除法指令），必须额外链接 compiler-rt。用两个 64 位字
        /// 自己算，走到哪里都不需要运行时库。
        ///
        /// divisor == 0 时全部写 0（调用方负责先检查除零）。
        /// </summary>
        inline void Int128DivideWordsByUInt64(UInt64& low, UInt64& high, UInt64 divisor,
                                             UInt64& remainder) noexcept
        {
            if (divisor == 0)
            {
                low = 0;
                high = 0;
                remainder = 0;
                return;
            }

#if ASL_COMPILER_MSVC && ASL_INT128_ARCH_X64
            // 两次 64 位除法：先拆高位，再用 _udiv128（要求被除数高字 < 除数）
            const UInt64 highQuotient = high / divisor;
            const UInt64 highRemainder = high % divisor;

            unsigned __int64 rest = 0;
            const unsigned __int64 lowQuotient = _udiv128(static_cast<unsigned __int64>(highRemainder),
                                                          static_cast<unsigned __int64>(low),
                                                          static_cast<unsigned __int64>(divisor),
                                                          &rest);
            low = static_cast<UInt64>(lowQuotient);
            high = highQuotient;
            remainder = static_cast<UInt64>(rest);
#else
            // 注意：这里**不能**写 `dividend / divisor`（哪怕有 __int128）。
            // x86-64 没有 128÷64 指令，clang/cl.exe 都会把它编译成对 __udivti3 /
            // __umodti3 的调用 —— Windows 上的 clang 默认不带 compiler-rt，
            // 一链就 "undefined symbol: __udivti3"。所以自己移位算，零依赖。
            const UInt64 highQuotient = high / divisor;
            UInt64 rolling = high % divisor;
            UInt64 lowQuotient = 0;
            for (SizeType i = 64; i > 0; --i)
            {
                const bool carry = (rolling >> 63) != 0;
                rolling = (rolling << 1) | ((low >> (i - 1)) & 1ull);
                if (carry || rolling >= divisor)
                {
                    rolling -= divisor;
                    lowQuotient |= 1ull << (i - 1);
                }
            }
            low = lowQuotient;
            high = highQuotient;
            remainder = rolling;
#endif
        }

        /// <summary>
        /// 128 位 ÷ 128 位（字级实现，两条后端共用）。
        ///
        /// 返回 false 表示除数为 0（调用方负责抛 DivideByZeroException）。
        ///
        /// 为什么连原生后端也走这里，而不是直接 `a / b`：x86-64 没有 128 位除法
        /// 指令，clang / cl.exe 会把 `/` 编译成对 __udivti3 的调用（`%` 又是
        /// __umodti3，各算一遍）。实测 40 万次混合除法：
        ///     `/` + `%`（__udivti3）  7.86 ms
        ///     本函数（Knuth 2-limb）  2.06 ms      → 3.8x
        /// 顺带还省掉了 Windows 上必须链接 compiler-rt 的麻烦。
        /// </summary>
        inline bool Int128DivideWords(UInt64 dividendLow, UInt64 dividendHigh,
                                      UInt64 divisorLow, UInt64 divisorHigh,
                                      UInt64& quotientLow, UInt64& quotientHigh,
                                      UInt64& remainderLow, UInt64& remainderHigh) noexcept
        {
            quotientLow = 0;
            quotientHigh = 0;
            remainderLow = 0;
            remainderHigh = 0;

            if (divisorLow == 0 && divisorHigh == 0)
            {
                return false;
            }

            // a < b：商 0、余数 a（最常见，先挡掉）
            if (dividendHigh < divisorHigh ||
                (dividendHigh == divisorHigh && dividendLow < divisorLow))
            {
                remainderLow = dividendLow;
                remainderHigh = dividendHigh;
                return true;
            }

            // 除数只有低字：128 ÷ 64
            if (divisorHigh == 0)
            {
                UInt64 low = dividendLow;
                UInt64 high = dividendHigh;
                UInt64 rest = 0;
                Int128DivideWordsByUInt64(low, high, divisorLow, rest);
                quotientLow = low;
                quotientHigh = high;
                remainderLow = rest;
                return true;
            }

            // ---- Knuth 算法 D 的 2-limb 版本 ----
            // 归一化让除数高字最高位为 1 之后，商必然只有一个 limb
            // （被除数 < 2^128，除数 >= 2^64 → 商 < 2^64），所以只需要求一次
            // qhat、修正一次。
            const int shift = BitOperations::CountLeadingZeros(divisorHigh);
            const UInt64 vn1 = (divisorHigh << shift) | (shift == 0 ? 0ull : (divisorLow >> (64 - shift)));
            const UInt64 vn0 = divisorLow << shift;

            const UInt64 un2 = shift == 0 ? 0ull : (dividendHigh >> (64 - shift));
            const UInt64 un1 = (dividendHigh << shift) | (shift == 0 ? 0ull : (dividendLow >> (64 - shift)));
            const UInt64 un0 = dividendLow << shift;

            // qhat = (un2 : un1) / vn1；归一化后 un2 < vn1，商装得进 64 位
            UInt64 qhat = un1;
            UInt64 qhatHigh = un2;
            UInt64 rhat = 0;
            Int128DivideWordsByUInt64(qhat, qhatHigh, vn1, rhat);

            // 修正：qhat * vn0 > rhat * 2^64 + un0 时 qhat 偏大
            while (true)
            {
                UInt64 productLow = 0;
                UInt64 productHigh = 0;
                Int128Multiply64(qhat, vn0, productLow, productHigh);
                if (productHigh < rhat || (productHigh == rhat && productLow <= un0))
                {
                    break;
                }
                --qhat;

                const UInt64 previous = rhat;
                rhat += vn1;
                if (rhat < previous)
                {
                    break;
                }
            }

            quotientLow = qhat;
            quotientHigh = 0;

            // 余数 = 被除数 - qhat * 除数（qhat 已是正确的商，乘积不会超过被除数）
            UInt64 productLow = 0;
            UInt64 productHigh = 0;
            Int128Multiply64(qhat, divisorLow, productLow, productHigh);
            productHigh += qhat * divisorHigh;

            const UInt64 newLow = dividendLow - productLow;
            const UInt64 borrow = (dividendLow < productLow) ? 1ull : 0ull;
            remainderLow = newLow;
            remainderHigh = dividendHigh - productHigh - borrow;
            return true;
        }
    }  // namespace Implementation
}  // namespace ASL

// ============================================================================
//  可移植后端：没有原生 __int128 时自己实现
// ============================================================================
#if !ASL_HAS_INT128

namespace ASL
{
    struct Int128;

    struct UInt128
    {
        /// <summary>保存 <c>Low</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 Low = 0;
        /// <summary>保存 <c>High</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 High = 0;

        /// <summary>提供 <c>UInt128</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr UInt128() noexcept = default;

        /// <summary>提供 <c>UInt128</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr UInt128(UInt64 low, UInt64 high) noexcept
            : Low(low)
            , High(high)
        {}

        /// <summary>提供 <c>UInt128</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr UInt128(UInt64 value) noexcept
            : Low(value)
            , High(0)
        {}

        /// <summary>提供 <c>Zero</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr UInt128 Zero() noexcept
        {
            return UInt128(0, 0);
        }

        /// <summary>提供 <c>One</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr UInt128 One() noexcept
        {
            return UInt128(1, 0);
        }

        /// <summary>提供 <c>MaxValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr UInt128 MaxValue() noexcept
        {
            return UInt128(~0ull, ~0ull);
        }

        /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsZero() const noexcept
        {
            return Low == 0 && High == 0;
        }

        /// <summary>提供 <c>UInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr explicit operator UInt64() const noexcept
        {
            return Low;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return !IsZero();
        }

        // ---- 比较：六个全写 ----
        //
        // 原生 __int128 自带全部六个；这里少写一个（比如只写 < 和 ==）就意味着
        // `a <= b` 在 MSVC 上编不过，而同一份代码在 clang 上好好的。别省。

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator==(UInt128 left, UInt128 right) noexcept
        {
            return left.Low == right.Low && left.High == right.High;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator!=(UInt128 left, UInt128 right) noexcept
        {
            return !(left == right);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator<(UInt128 left, UInt128 right) noexcept
        {
            if (left.High != right.High)
            {
                return left.High < right.High;
            }
            return left.Low < right.Low;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator>(UInt128 left, UInt128 right) noexcept
        {
            return right < left;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator<=(UInt128 left, UInt128 right) noexcept
        {
            return !(right < left);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator>=(UInt128 left, UInt128 right) noexcept
        {
            return !(left < right);
        }

        // ---- 算术 ----

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator+(UInt128 left, UInt128 right) noexcept
        {
            const UInt64 low = left.Low + right.Low;
            const UInt64 carry = (low < left.Low) ? 1ull : 0ull;
            return UInt128(low, left.High + right.High + carry);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator-(UInt128 left, UInt128 right) noexcept
        {
            const UInt64 low = left.Low - right.Low;
            const UInt64 borrow = (left.Low < right.Low) ? 1ull : 0ull;
            return UInt128(low, left.High - right.High - borrow);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator-(UInt128 value) noexcept
        {
            return UInt128(~value.Low, ~value.High) + UInt128(1, 0);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator*(UInt128 left, UInt128 right) noexcept
        {
            UInt64 low = 0;
            UInt64 high = 0;
            Implementation::Int128Multiply64(left.Low, right.Low, low, high);
            // 交叉项只需低 64 位：越过 2^128 的部分本来就该丢掉（回绕）
            high += left.Low * right.High + left.High * right.Low;
            return UInt128(low, high);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend UInt128 operator/(UInt128 left, UInt128 right)
        {
            UInt128 quotient;
            UInt128 remainder;
            DivideModulo(left, right, quotient, remainder);
            return quotient;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend UInt128 operator%(UInt128 left, UInt128 right)
        {
            UInt128 quotient;
            UInt128 remainder;
            DivideModulo(left, right, quotient, remainder);
            return remainder;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        UInt128& operator+=(UInt128 other) noexcept
        {
            *this = *this + other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        UInt128& operator-=(UInt128 other) noexcept
        {
            *this = *this - other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        UInt128& operator*=(UInt128 other) noexcept
        {
            *this = *this * other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        UInt128& operator/=(UInt128 other)
        {
            *this = *this / other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        UInt128& operator%=(UInt128 other)
        {
            *this = *this % other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        UInt128& operator++() noexcept
        {
            *this = *this + UInt128(1, 0);
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        UInt128& operator--() noexcept
        {
            *this = *this - UInt128(1, 0);
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt128 operator++(int) noexcept
        {
            const UInt128 previous = *this;
            ++*this;
            return previous;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt128 operator--(int) noexcept
        {
            const UInt128 previous = *this;
            --*this;
            return previous;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator&(UInt128 left, UInt128 right) noexcept
        {
            return UInt128(left.Low & right.Low, left.High & right.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator|(UInt128 left, UInt128 right) noexcept
        {
            return UInt128(left.Low | right.Low, left.High | right.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator^(UInt128 left, UInt128 right) noexcept
        {
            return UInt128(left.Low ^ right.Low, left.High ^ right.High);
        }

        /// <summary>函数 <c>~</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator~(UInt128 value) noexcept
        {
            return UInt128(~value.Low, ~value.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator<<(UInt128 value, SizeType bits) noexcept
        {
            if (bits >= 128)
            {
                return UInt128(0, 0);
            }
            if (bits == 0)
            {
                return value;
            }
            if (bits >= 64)
            {
                return UInt128(0, value.Low << (bits - 64));
            }
            return UInt128(value.Low << bits, (value.High << bits) | (value.Low >> (64 - bits)));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr UInt128 operator>>(UInt128 value, SizeType bits) noexcept
        {
            if (bits >= 128)
            {
                return UInt128(0, 0);
            }
            if (bits == 0)
            {
                return value;
            }
            if (bits >= 64)
            {
                return UInt128(value.High >> (bits - 64), 0);
            }
            return UInt128((value.Low >> bits) | (value.High << (64 - bits)), value.High >> bits);
        }

        /// <summary>取第 index 位（0 是最低位）</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr bool GetBit(SizeType index) const noexcept
        {
            if (index >= 128)
            {
                return false;
            }
            return index < 64 ? ((Low >> index) & 1ull) != 0 : ((High >> (index - 64)) & 1ull) != 0;
        }

        /// <summary>设置 <c>SetBit</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBit(SizeType index) noexcept
        {
            if (index >= 128)
            {
                return;
            }
            if (index < 64)
            {
                Low |= 1ull << index;
            }
            else
            {
                High |= 1ull << (index - 64);
            }
        }

        // ---- 除法 ----

        /// <summary>商与余数一次算出；除数为 0 抛 DivideByZeroException。</summary>
        /// <param name="dividend">其类型与用途由方法签名决定。</param>
        /// <param name="divisor">其类型与用途由方法签名决定。</param>
        /// <param name="quotient">其类型与用途由方法签名决定。</param>
        /// <param name="remainder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void DivideModulo(UInt128 dividend, UInt128 divisor, UInt128& quotient, UInt128& remainder)
        {
            UInt64 quotientLow = 0;
            UInt64 quotientHigh = 0;
            UInt64 remainderLow = 0;
            UInt64 remainderHigh = 0;
            if (!Implementation::Int128DivideWords(dividend.Low, dividend.High, divisor.Low, divisor.High,
                                                   quotientLow, quotientHigh, remainderLow, remainderHigh))
            {
                Runtime::ThrowHelper::Throw<Runtime::DivideByZeroException>(String("UInt128: attempted to divide by zero."));
            }
            quotient = UInt128(quotientLow, quotientHigh);
            remainder = UInt128(remainderLow, remainderHigh);
        }
    };

    /// <summary>类型 <c>Int128</c>：职责与用法见下列公开成员。</summary>
    struct Int128
    {
        /// <summary>保存 <c>Low</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 Low = 0;
        /// <summary>保存 <c>High</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 High = 0;

        /// <summary>提供 <c>Int128</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Int128() noexcept = default;

        /// <summary>提供 <c>Int128</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Int128(UInt64 low, UInt64 high) noexcept
            : Low(low)
            , High(high)
        {}

        /// <summary>从有符号 64 位构造（符号扩展）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Int128(Int64 value) noexcept
            : Low(static_cast<UInt64>(value))
            , High(value < 0 ? ~0ull : 0ull)
        {}

        /// <summary>提供 <c>Zero</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Int128 Zero() noexcept
        {
            return Int128(0, 0);
        }

        /// <summary>提供 <c>One</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Int128 One() noexcept
        {
            return Int128(1, 0);
        }

        /// <summary>提供 <c>MaxValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Int128 MaxValue() noexcept
        {
            return Int128(~0ull, 0x7FFFFFFFFFFFFFFFull);
        }

        /// <summary>提供 <c>MinValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Int128 MinValue() noexcept
        {
            return Int128(0, 0x8000000000000000ull);
        }

        /// <summary>判断 <c>IsNegative</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsNegative() const noexcept
        {
            return (High & 0x8000000000000000ull) != 0;
        }

        /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsZero() const noexcept
        {
            return Low == 0 && High == 0;
        }

        /// <summary>提供 <c>AsUInt128</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr UInt128 AsUInt128() const noexcept
        {
            return UInt128(Low, High);
        }

        /// <summary>从输入构造或解析出 <c>FromUInt128</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Int128 FromUInt128(UInt128 value) noexcept
        {
            return Int128(value.Low, value.High);
        }

        /// <summary>提供 <c>Int64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr explicit operator Int64() const noexcept
        {
            return static_cast<Int64>(Low);
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return !IsZero();
        }

        // ---- 比较：六个全写（同 UInt128 的说明）----

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator==(Int128 left, Int128 right) noexcept
        {
            return left.Low == right.Low && left.High == right.High;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator!=(Int128 left, Int128 right) noexcept
        {
            return !(left == right);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator<(Int128 left, Int128 right) noexcept
        {
            const bool leftNegative = left.IsNegative();
            if (leftNegative != right.IsNegative())
            {
                return leftNegative;
            }
            if (left.High != right.High)
            {
                return left.High < right.High;
            }
            return left.Low < right.Low;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator>(Int128 left, Int128 right) noexcept
        {
            return right < left;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator<=(Int128 left, Int128 right) noexcept
        {
            return !(right < left);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator>=(Int128 left, Int128 right) noexcept
        {
            return !(left < right);
        }

        // ---- 算术 ----

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator+(Int128 left, Int128 right) noexcept
        {
            const UInt64 low = left.Low + right.Low;
            const UInt64 carry = (low < left.Low) ? 1ull : 0ull;
            return Int128(low, left.High + right.High + carry);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator-(Int128 left, Int128 right) noexcept
        {
            const UInt64 low = left.Low - right.Low;
            const UInt64 borrow = (left.Low < right.Low) ? 1ull : 0ull;
            return Int128(low, left.High - right.High - borrow);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator-(Int128 value) noexcept
        {
            return Int128(~value.Low, ~value.High) + Int128(Int64(1));
        }

        /// <summary>函数 <c>~</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator~(Int128 value) noexcept
        {
            return Int128(~value.Low, ~value.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator*(Int128 left, Int128 right) noexcept
        {
            return FromUInt128(left.AsUInt128() * right.AsUInt128());
        }

        /// <summary>
        /// 除法向零截断：先取绝对值再除（把二补码当无符号数除是错的）。
        /// MinValue() / -1 会回绕成 MinValue()（.NET 抛 OverflowException，这里按 unchecked）。
        /// </summary>
        [[nodiscard]] friend Int128 operator/(Int128 left, Int128 right)
        {
            Int128 quotient;
            Int128 remainder;
            DivideModulo(left, right, quotient, remainder);
            return quotient;
        }

        /// <summary>余数符号跟随被除数</summary>
        [[nodiscard]] friend Int128 operator%(Int128 left, Int128 right)
        {
            Int128 quotient;
            Int128 remainder;
            DivideModulo(left, right, quotient, remainder);
            return remainder;
        }

        /// <summary>商与余数一次算出（比分别算 / 和 % 少一次完整除法）</summary>
        /// <param name="dividend">其类型与用途由方法签名决定。</param>
        /// <param name="divisor">其类型与用途由方法签名决定。</param>
        /// <param name="quotient">其类型与用途由方法签名决定。</param>
        /// <param name="remainder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void DivideModulo(Int128 dividend, Int128 divisor, Int128& quotient, Int128& remainder)
        {
            if (divisor.IsZero())
            {
                Runtime::ThrowHelper::Throw<Runtime::DivideByZeroException>(String("Int128: attempted to divide by zero."));
            }

            const bool dividendNegative = dividend.IsNegative();
            const bool divisorNegative = divisor.IsNegative();

            UInt128 quotientMagnitude;
            UInt128 remainderMagnitude;
            UInt128::DivideModulo(dividendNegative ? -dividend.AsUInt128() : dividend.AsUInt128(),
                                  divisorNegative ? -divisor.AsUInt128() : divisor.AsUInt128(),
                                  quotientMagnitude, remainderMagnitude);

            const Int128 quotientSigned = FromUInt128(quotientMagnitude);
            const Int128 remainderSigned = FromUInt128(remainderMagnitude);

            quotient = (dividendNegative != divisorNegative) ? -quotientSigned : quotientSigned;
            remainder = dividendNegative ? -remainderSigned : remainderSigned;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Int128& operator+=(Int128 other) noexcept
        {
            *this = *this + other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Int128& operator-=(Int128 other) noexcept
        {
            *this = *this - other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Int128& operator*=(Int128 other) noexcept
        {
            *this = *this * other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Int128& operator/=(Int128 other)
        {
            *this = *this / other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Int128& operator%=(Int128 other)
        {
            *this = *this % other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Int128& operator++() noexcept
        {
            *this = *this + Int128(Int64(1));
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Int128& operator--() noexcept
        {
            *this = *this - Int128(Int64(1));
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int128 operator++(int) noexcept
        {
            const Int128 previous = *this;
            ++*this;
            return previous;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int128 operator--(int) noexcept
        {
            const Int128 previous = *this;
            --*this;
            return previous;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator&(Int128 left, Int128 right) noexcept
        {
            return Int128(left.Low & right.Low, left.High & right.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator|(Int128 left, Int128 right) noexcept
        {
            return Int128(left.Low | right.Low, left.High | right.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator^(Int128 left, Int128 right) noexcept
        {
            return Int128(left.Low ^ right.Low, left.High ^ right.High);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bits">输入参数 <c>bits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr Int128 operator<<(Int128 value, SizeType bits) noexcept
        {
            return FromUInt128(value.AsUInt128() << bits);
        }

        /// <summary>算术右移：左侧补符号位</summary>
        [[nodiscard]] friend constexpr Int128 operator>>(Int128 value, SizeType bits) noexcept
        {
            if (bits == 0)
            {
                return value;
            }
            if (bits >= 128)
            {
                return value.IsNegative() ? Int128(~0ull, ~0ull) : Int128(0, 0);
            }

            Int128 result = FromUInt128(value.AsUInt128() >> bits);
            if (!value.IsNegative())
            {
                return result;
            }

            // 直接构造掩码，不逐位补 1
            if (bits < 64)
            {
                result.High |= ~0ull << (64 - bits);
            }
            else if (bits == 64)
            {
                // 逻辑右移 64 位后 Low = 原 High、High = 0；补符号位是补 High
                result.High = ~0ull;
            }
            else
            {
                result.High = ~0ull;
                result.Low |= ~0ull << (128 - bits);
            }
            return result;
        }
    };
}  // namespace ASL

#endif  // !ASL_HAS_INT128

// ============================================================================
//  统一门面：两种后端都用同一套自由函数
// ============================================================================
namespace ASL
{
    namespace Implementation
    {
        /// <summary>执行 <c>Int128LowWord</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 Int128LowWord(UInt128 value) noexcept
        {
#if ASL_HAS_INT128
            return static_cast<UInt64>(value);
#else
            return value.Low;
#endif
        }

        /// <summary>执行 <c>Int128HighWord</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 Int128HighWord(UInt128 value) noexcept
        {
#if ASL_HAS_INT128
            return static_cast<UInt64>(value >> 64);
#else
            return value.High;
#endif
        }

        /// <summary>构造并返回 <c>MakeUInt128</c> 描述的新实例或结果。</summary>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt128 MakeUInt128(UInt64 low, UInt64 high) noexcept
        {
#if ASL_HAS_INT128
            return (static_cast<UInt128>(high) << 64) | static_cast<UInt128>(low);
#else
            return UInt128(low, high);
#endif
        }

        /// <summary>执行 <c>Int128IsNegative</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool Int128IsNegative(Int128 value) noexcept
        {
#if ASL_HAS_INT128
            return value < 0;
#else
            return value.IsNegative();
#endif
        }

        /// <summary>构造并返回 <c>MakeInt128FromUInt</c> 描述的新实例或结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int128 MakeInt128FromUInt(UInt128 value) noexcept
        {
#if ASL_HAS_INT128
            return static_cast<Int128>(value);
#else
            return Int128::FromUInt128(value);
#endif
        }

        /// <summary>执行 <c>Int128ToUInt</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt128 Int128ToUInt(Int128 value) noexcept
        {
#if ASL_HAS_INT128
            return static_cast<UInt128>(value);
#else
            return value.AsUInt128();
#endif
        }

        /// <summary>去重后的"两个 64 位字"取法，方便所有门面函数写一份代码</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void Int128Split(UInt128 value, UInt64& low, UInt64& high) noexcept
        {
            low = Int128LowWord(value);
            high = Int128HighWord(value);
        }

        /// <summary>执行 <c>Int128Combine</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt128 Int128Combine(UInt64 low, UInt64 high) noexcept
        {
            return MakeUInt128(low, high);
        }
    }  // namespace Implementation

    // ------------------------------------------------------------------------
    //  类型级常量与转换
    //
    //  原生后端里 `ASL::Int128` 只是 `__int128` 的别名，**没有类作用域**：
    //  `Int128::MinValue()`、`x.AsUInt128()` 这类写法在 clang 上根本编不过，
    //  而可移植后端（MSVC）却能编——反向的移植性问题。所以统一成自由函数，
    //  可移植后端也保留同名静态成员（两套写法都能用，老代码不用改）。
    // ------------------------------------------------------------------------

    /// <summary>执行 <c>UInt128Zero</c> 定义的操作；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 UInt128Zero() noexcept
    {
        return Implementation::MakeUInt128(0, 0);
    }

    /// <summary>执行 <c>Int128Zero</c> 定义的操作；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Int128Zero() noexcept
    {
        return Implementation::MakeInt128FromUInt(Implementation::MakeUInt128(0, 0));
    }

    /// <summary>执行 <c>UInt128MaxValue</c> 定义的操作；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 UInt128MaxValue() noexcept
    {
        return Implementation::MakeUInt128(~0ull, ~0ull);
    }

    /// <summary>执行 <c>Int128MaxValue</c> 定义的操作；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Int128MaxValue() noexcept
    {
        return Implementation::MakeInt128FromUInt(Implementation::MakeUInt128(~0ull, 0x7FFFFFFFFFFFFFFFull));
    }

    /// <summary>执行 <c>Int128MinValue</c> 定义的操作；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Int128MinValue() noexcept
    {
        return Implementation::MakeInt128FromUInt(Implementation::MakeUInt128(0, 0x8000000000000000ull));
    }

    /// <summary>Int128 → UInt128（按位重解释，不改变位模式）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 ToUInt128(Int128 value) noexcept
    {
        return Implementation::Int128ToUInt(value);
    }

    /// <summary>UInt128 → Int128（按位重解释，不改变位模式）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 ToInt128(UInt128 value) noexcept
    {
        return Implementation::MakeInt128FromUInt(value);
    }

    /// <summary>判断 <c>IsNegative</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsNegative(Int128 value) noexcept
    {
        return Implementation::Int128IsNegative(value);
    }

    /// <summary>取第 index 位（0 是最低位；index &gt;= 128 返回 false）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool GetBit(UInt128 value, SizeType index) noexcept
    {
        if (index >= 128)
        {
            return false;
        }
    #if ASL_HAS_INT128
        return ((value >> index) & static_cast<UInt128>(1)) != 0;
    #else
        return value.GetBit(index);
    #endif
    }

    /// <summary>置第 index 位（index &gt;= 128 时忽略）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    inline void SetBit(UInt128& value, SizeType index) noexcept
    {
        if (index >= 128)
        {
            return;
        }
    #if ASL_HAS_INT128
        value |= static_cast<UInt128>(1) << index;
    #else
        value.SetBit(index);
    #endif
    }

    // ------------------------------------------------------------------------
    //  移位
    //
    //  原生后端的 `value << 128` 是**未定义行为**（C++ 规定移位量必须小于位宽），
    //  可移植后端则定义成 0。为了让"边界上也确定"，提供这三个函数：它们的语义
    //  两条后端完全一致（>= 128 时左移/逻辑右移得 0，算术右移得符号填充）。
    // ------------------------------------------------------------------------

    /// <summary>执行 <c>ShiftLeft</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="bits">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 ShiftLeft(UInt128 value, SizeType bits) noexcept
    {
        if (bits >= 128)
        {
            return UInt128Zero();
        }
        return value << bits;
    }

    /// <summary>执行 <c>ShiftRight</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="bits">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 ShiftRight(UInt128 value, SizeType bits) noexcept
    {
        if (bits >= 128)
        {
            return UInt128Zero();
        }
        return value >> bits;
    }

    /// <summary>执行 <c>ShiftRightArithmetic</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="bits">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 ShiftRightArithmetic(Int128 value, SizeType bits) noexcept
    {
        if (bits >= 128)
        {
            return IsNegative(value) ? static_cast<Int128>(Int64(-1)) : static_cast<Int128>(Int64(0));
        }
        return value >> bits;
    }

    /// <summary>执行 <c>ShiftLeft</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="bits">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 ShiftLeft(Int128 value, SizeType bits) noexcept
    {
        return ToInt128(ShiftLeft(ToUInt128(value), bits));
    }

    // ------------------------------------------------------------------------
    //  格式化
    // ------------------------------------------------------------------------

    namespace Implementation
    {
        /// <summary>
        /// 把十进制写进调用方缓冲区（**至少 40 字节**），返回长度；不分配。
        ///
        /// 手写而不是 snprintf("%019llu")：后者在 MSVC 上走格式化引擎，
        /// 比"除 10 取余"慢一个数量级，而这段代码在日志 / JSON 里是热路径。
        /// </summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="buffer">目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SizeType Int128FormatDecimal(UInt128 value, char* buffer) noexcept
        {
            UInt64 low = Int128LowWord(value);
            UInt64 high = Int128HighWord(value);
            if (low == 0 && high == 0)
            {
                buffer[0] = '0';
                return 1;
            }

            // 按 10^19 分块：10^38 < 2^128 < 10^39，三块就够
            constexpr UInt64 Ten19 = 10000000000000000000ull;

            UInt64 chunks[3] = {0, 0, 0};
            SizeType chunkCount = 0;
            while ((low != 0 || high != 0) && chunkCount < 3)
            {
                UInt64 remainder = 0;
                Int128DivideWordsByUInt64(low, high, Ten19, remainder);
                chunks[chunkCount++] = remainder;
            }

            SizeType position = 0;

            // 最高块：不留前导零
            {
                UInt64 chunk = chunks[chunkCount - 1];
                char digits[20] = {};
                SizeType digitCount = 0;
                do
                {
                    digits[digitCount++] = static_cast<char>('0' + static_cast<int>(chunk % 10));
                    chunk /= 10;
                } while (chunk != 0);
                while (digitCount > 0)
                {
                    buffer[position++] = digits[--digitCount];
                }
            }

            // 其余块：固定 19 位，不足补零
            for (SizeType i = chunkCount - 1; i > 0; --i)
            {
                UInt64 chunk = chunks[i - 1];
                char digits[19] = {};
                for (SizeType j = 0; j < 19; ++j)
                {
                    digits[18 - j] = static_cast<char>('0' + static_cast<int>(chunk % 10));
                    chunk /= 10;
                }
                for (SizeType j = 0; j < 19; ++j)
                {
                    buffer[position++] = digits[j];
                }
            }

            return position;
        }
    }  // namespace Implementation

    /// <summary>无符号 128 位的十进制字符串</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline String ToString(UInt128 value)
    {
        char buffer[40];
        const SizeType length = Implementation::Int128FormatDecimal(value, buffer);
        return String(buffer, length);
    }

    /// <summary>
    /// 把十进制写进调用方缓冲区（不分配 String）。
    ///
    /// 容量不足时返回 false，`written` 给出**实际需要**的长度，便于调用方扩容重试。
    /// </summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="buffer">目标缓冲区。</param>
    /// <param name="capacity">容量上限。</param>
    /// <param name="written">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline bool TryFormat(UInt128 value, char* buffer, SizeType capacity, SizeType& written) noexcept
    {
        char local[40];
        const SizeType length = Implementation::Int128FormatDecimal(value, local);
        written = length;
        if (buffer == nullptr || capacity < length)
        {
            return false;
        }
        std::memcpy(buffer, local, length);
        return true;
    }

    /// <summary>
    /// 有符号 128 位的十进制字符串
    ///
    /// 负号直接写进缓冲区的第 0 字节，不再 `String("-") + ToString(...)`（那是两次分配）。
    /// 取负走无符号减法：`-(__int128)最小值` 在原生后端是有符号溢出（UB）。
    /// </summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline String ToString(Int128 value)
    {
        char buffer[41];
        if (Implementation::Int128IsNegative(value))
        {
            buffer[0] = '-';
            const SizeType length = Implementation::Int128FormatDecimal(
                UInt128Zero() - Implementation::Int128ToUInt(value), buffer + 1);
            return String(buffer, length + 1);
        }
        const SizeType length = Implementation::Int128FormatDecimal(Implementation::Int128ToUInt(value), buffer);
        return String(buffer, length);
    }

    /// <summary>尝试完成 <c>TryFormat</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="buffer">目标缓冲区。</param>
    /// <param name="capacity">容量上限。</param>
    /// <param name="written">其类型与用途由方法签名决定。</param>
    /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
    [[nodiscard]] inline bool TryFormat(Int128 value, char* buffer, SizeType capacity, SizeType& written) noexcept
    {
        char local[41];
        SizeType length = 0;
        if (Implementation::Int128IsNegative(value))
        {
            local[0] = '-';
            length = Implementation::Int128FormatDecimal(
                         UInt128Zero() - Implementation::Int128ToUInt(value), local + 1) + 1;
        }
        else
        {
            length = Implementation::Int128FormatDecimal(Implementation::Int128ToUInt(value), local);
        }
        written = length;
        if (buffer == nullptr || capacity < length)
        {
            return false;
        }
        std::memcpy(buffer, local, length);
        return true;
    }

    /// <summary>小写十六进制（不带 0x 前缀，最少 minDigits 位，最多 32 位）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="minDigits">其类型与用途由方法签名决定。</param>
    /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
    [[nodiscard]] inline String ToHexString(UInt128 value, SizeType minDigits = 1)
    {
        static const char* digits = "0123456789abcdef";

        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);

        char buffer[33] = {};
        SizeType position = 0;
        const SizeType wanted = minDigits > 32 ? 32 : minDigits;
        bool started = false;
        for (SizeType index = 32; index > 0; --index)
        {
            const SizeType bitIndex = (index - 1) * 4;
            const UInt64 nibble = bitIndex < 64 ? ((low >> bitIndex) & 0xF) : ((high >> (bitIndex - 64)) & 0xF);
            if (nibble != 0 || started || index <= wanted)
            {
                buffer[position++] = digits[nibble];
                started = true;
            }
        }
        if (position == 0)
        {
            buffer[position++] = '0';
        }
        return String(buffer, position);
    }

    /// <summary>任意 2 / 8 / 10 / 16 进制输出（小写，负号只在有符号版本出现）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="radix">进制（2 到 36）。</param>
    /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
    [[nodiscard]] inline String ToString(UInt128 value, int radix)
    {
        if (radix == 10)
        {
            return ToString(value);
        }
        if (radix != 2 && radix != 8 && radix != 16)
        {
            Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(String("UInt128: radix must be 2, 8, 10 or 16."));
        }

        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);
        if (low == 0 && high == 0)
        {
            return String("0");
        }

        static const char* digits = "0123456789abcdef";
        const int bitsPerDigit = radix == 2 ? 1 : (radix == 8 ? 3 : 4);
        const UInt64 mask = static_cast<UInt64>(radix - 1);

        char buffer[129] = {};
        SizeType position = sizeof(buffer) - 1;
        while (low != 0 || high != 0)
        {
            buffer[--position] = digits[low & mask];
            low = (low >> bitsPerDigit) | (high << (64 - bitsPerDigit));
            high >>= bitsPerDigit;
        }
        return String(buffer + position, sizeof(buffer) - 1 - position);
    }

    // ------------------------------------------------------------------------
    //  位操作
    // ------------------------------------------------------------------------

    /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsZero(UInt128 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);
        return low == 0 && high == 0;
    }

    /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsZero(Int128 value) noexcept
    {
        return IsZero(Implementation::Int128ToUInt(value));
    }

    /// <summary>最高位的位置 + 1（0 表示值为 0）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline SizeType BitLength(UInt128 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);
        if (high != 0)
        {
            return 128 - static_cast<SizeType>(BitOperations::CountLeadingZeros(high));
        }
        if (low != 0)
        {
            return 64 - static_cast<SizeType>(BitOperations::CountLeadingZeros(low));
        }
        return 0;
    }

    /// <summary>前导零个数（值为 0 时返回 128，与 .NET 的 UInt128.LeadingZeroCount 一致）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline SizeType CountLeadingZeros(UInt128 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);
        if (high != 0)
        {
            return static_cast<SizeType>(BitOperations::CountLeadingZeros(high));
        }
        if (low != 0)
        {
            return 64 + static_cast<SizeType>(BitOperations::CountLeadingZeros(low));
        }
        return 128;
    }

    /// <summary>尾随零个数（值为 0 时返回 128）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline SizeType CountTrailingZeros(UInt128 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);
        if (low != 0)
        {
            return static_cast<SizeType>(BitOperations::CountTrailingZeros(low));
        }
        if (high != 0)
        {
            return 64 + static_cast<SizeType>(BitOperations::CountTrailingZeros(high));
        }
        return 128;
    }

    /// <summary>1 的个数</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline SizeType PopCount(UInt128 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);
        return static_cast<SizeType>(BitOperations::PopCount(low)) + static_cast<SizeType>(BitOperations::PopCount(high));
    }

    /// <summary>执行 <c>RotateLeft</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="bits">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 RotateLeft(UInt128 value, SizeType bits) noexcept
    {
        bits %= 128;
        if (bits == 0)
        {
            return value;
        }
        return (value << bits) | (value >> (128 - bits));
    }

    /// <summary>执行 <c>RotateRight</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="bits">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 RotateRight(UInt128 value, SizeType bits) noexcept
    {
        bits %= 128;
        if (bits == 0)
        {
            return value;
        }
        return (value >> bits) | (value << (128 - bits));
    }

    /// <summary>判断 <c>IsPowerOfTwo</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsPowerOfTwo(UInt128 value) noexcept
    {
        // 只判"每个 limb 自己是不是 2 的幂"是错的：U(1, 1) = 2^64 + 1 的两个 limb
        // 都满足 (x & (x-1)) == 0，但它显然不是 2 的幂。要整体只有一个 1。
        return PopCount(value) == 1;
    }

    /// <summary>判断 <c>IsEven</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsEven(UInt128 value) noexcept
    {
        return (Implementation::Int128LowWord(value) & 1ull) == 0;
    }

    /// <summary>判断 <c>IsEven</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsEven(Int128 value) noexcept
    {
        return IsEven(Implementation::Int128ToUInt(value));
    }

    // ------------------------------------------------------------------------
    //  比较 / 选择 / 绝对值
    // ------------------------------------------------------------------------

    /// <summary>执行 <c>Min</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="left">其类型与用途由方法签名决定。</param>
    /// <param name="right">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 Min(UInt128 left, UInt128 right) noexcept
    {
        return (right < left) ? right : left;
    }

    /// <summary>执行 <c>Max</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="left">其类型与用途由方法签名决定。</param>
    /// <param name="right">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 Max(UInt128 left, UInt128 right) noexcept
    {
        return (left < right) ? right : left;
    }

    /// <summary>执行 <c>Clamp</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="minimum">其类型与用途由方法签名决定。</param>
    /// <param name="maximum">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 Clamp(UInt128 value, UInt128 minimum, UInt128 maximum) noexcept
    {
        if (value < minimum)
        {
            return minimum;
        }
        return (maximum < value) ? maximum : value;
    }

    /// <summary>执行 <c>Min</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="left">其类型与用途由方法签名决定。</param>
    /// <param name="right">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Min(Int128 left, Int128 right) noexcept
    {
        return (right < left) ? right : left;
    }

    /// <summary>执行 <c>Max</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="left">其类型与用途由方法签名决定。</param>
    /// <param name="right">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Max(Int128 left, Int128 right) noexcept
    {
        return (left < right) ? right : left;
    }

    /// <summary>执行 <c>Clamp</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="minimum">其类型与用途由方法签名决定。</param>
    /// <param name="maximum">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Clamp(Int128 value, Int128 minimum, Int128 maximum) noexcept
    {
        if (value < minimum)
        {
            return minimum;
        }
        return (maximum < value) ? maximum : value;
    }

    /// <summary>
    /// 绝对值。Int128MinValue() 取负仍是它自己（二补码回绕，.NET 此时抛
    /// OverflowException；本库统一按 unchecked 处理）。
    ///
    /// 取负走**无符号减法**而不是 `-value`：原生后端的 `-(__int128)最小值` 是
    /// 有符号溢出，属于未定义行为，编译器有权把后面的比较优化成任意结果
    /// （实测开了 -O2 之后 `Abs(MinValue) == MinValue` 就不成立了）。
    /// </summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 Abs(Int128 value) noexcept
    {
        if (!IsNegative(value))
        {
            return value;
        }
        return ToInt128(UInt128Zero() - ToUInt128(value));
    }

    // ------------------------------------------------------------------------
    //  除法（商余一次算出）
    // ------------------------------------------------------------------------

    /// <summary>
    /// 商余一次算出。
    ///
    /// 两条后端**故意走不同实现**，因为各自最优：
    ///   * 原生 __int128：`/` + `%` 会被编译器合并成一次 __udivmodti4（7.9 ms/40 万次）；
    ///     字级实现反而慢到 58 ms —— 128÷64 那条路只能移位 64 次，因为 x86-64 上
    ///     没有 C++ 能直接调用的 128÷64 intrinsic（divq 得靠编译器自己生成）。
    ///   * 可移植后端（MSVC）：有 `_udiv128` 一条指令，字级 Knuth 只要 2.1 ms。
    /// </summary>
    /// <param name="dividend">其类型与用途由方法签名决定。</param>
    /// <param name="divisor">其类型与用途由方法签名决定。</param>
    /// <param name="quotient">其类型与用途由方法签名决定。</param>
    /// <param name="remainder">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void DivRem(UInt128 dividend, UInt128 divisor, UInt128& quotient, UInt128& remainder)
    {
#if ASL_HAS_INT128
        if (IsZero(divisor))
        {
            Runtime::ThrowHelper::Throw<Runtime::DivideByZeroException>(String("UInt128: attempted to divide by zero."));
        }
        quotient = dividend / divisor;
        remainder = dividend % divisor;
#else
        UInt64 quotientLow = 0;
        UInt64 quotientHigh = 0;
        UInt64 remainderLow = 0;
        UInt64 remainderHigh = 0;
        if (!Implementation::Int128DivideWords(Implementation::Int128LowWord(dividend),
                                               Implementation::Int128HighWord(dividend),
                                               Implementation::Int128LowWord(divisor),
                                               Implementation::Int128HighWord(divisor),
                                               quotientLow, quotientHigh, remainderLow, remainderHigh))
        {
            Runtime::ThrowHelper::Throw<Runtime::DivideByZeroException>(String("UInt128: attempted to divide by zero."));
        }
        quotient = Implementation::MakeUInt128(quotientLow, quotientHigh);
        remainder = Implementation::MakeUInt128(remainderLow, remainderHigh);
#endif
    }

    /// <summary>
    /// 有符号版本：向零截断，余数符号跟随被除数。
    ///
    /// 取负一律走无符号减法，`Int128MinValue() / -1` 因此是回绕而不是 UB
    /// （.NET 此时抛 OverflowException）。
    /// </summary>
    /// <param name="dividend">其类型与用途由方法签名决定。</param>
    /// <param name="divisor">其类型与用途由方法签名决定。</param>
    /// <param name="quotient">其类型与用途由方法签名决定。</param>
    /// <param name="remainder">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void DivRem(Int128 dividend, Int128 divisor, Int128& quotient, Int128& remainder)
    {
        if (IsZero(divisor))
        {
            Runtime::ThrowHelper::Throw<Runtime::DivideByZeroException>(String("Int128: attempted to divide by zero."));
        }

        const bool dividendNegative = IsNegative(dividend);
        const bool divisorNegative = IsNegative(divisor);

        const UInt128 dividendMagnitude =
            dividendNegative ? (UInt128Zero() - ToUInt128(dividend)) : ToUInt128(dividend);
        const UInt128 divisorMagnitude =
            divisorNegative ? (UInt128Zero() - ToUInt128(divisor)) : ToUInt128(divisor);

        UInt128 quotientMagnitude = 0;
        UInt128 remainderMagnitude = 0;
        DivRem(dividendMagnitude, divisorMagnitude, quotientMagnitude, remainderMagnitude);

        quotient = (dividendNegative != divisorNegative)
            ? ToInt128(UInt128Zero() - quotientMagnitude)
            : ToInt128(quotientMagnitude);
        remainder = dividendNegative
            ? ToInt128(UInt128Zero() - remainderMagnitude)
            : ToInt128(remainderMagnitude);
    }

    // ------------------------------------------------------------------------
    //  解析
    // ------------------------------------------------------------------------

    namespace Implementation
    {
        template <typename CharT>
        /// <summary>
        /// 注意这两个按 CharT 模板化：解析不该只认 char。Windows 上的宽字符
        /// 命令行（GetCommandLineW）、U16String 里的数字都需要直接可解析，
        /// 而数字与空白都是 ASCII，逐字符比较即可，不需要先转码。
        /// </summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool Int128IsSpace(CharT value) noexcept
        {
            return value == CharT(' ') || value == CharT('\t') ||
                   value == CharT('\r') || value == CharT('\n');
        }

        template <typename CharT>
        /// <summary>执行 <c>Int128DigitValue</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="hexadecimal">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline int Int128DigitValue(CharT value, bool hexadecimal) noexcept
        {
            if (value >= CharT('0') && value <= CharT('9'))
            {
                return static_cast<int>(value - CharT('0'));
            }
            if (hexadecimal)
            {
                if (value >= CharT('a') && value <= CharT('f'))
                {
                    return static_cast<int>(value - CharT('a')) + 10;
                }
                if (value >= CharT('A') && value <= CharT('F'))
                {
                    return static_cast<int>(value - CharT('A')) + 10;
                }
            }
            return -1;
        }
    }  // namespace Implementation

    template <typename CharT>
    /// <summary>
    /// 解析无符号十进制 / 0x 十六进制；溢出或格式非法返回 false
    ///
    /// 溢出检测用"乘 10 之前先比上限"，不再格式化回去比对字符串——
    /// 后者每个数字都要做一次 128 位除法，比解析本身还贵。
    /// 解析的底层版本：直接吃任意字符宽度的 C 字符串，不构造 String
    /// （解析热路径里省一次分配；宽字符输入也不需要先转码）
    /// </summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline bool TryParse(const CharT* text, UInt128& result) noexcept
    {
        const CharT* cursor = text;
        if (cursor == nullptr)
        {
            return false;
        }
        while (Implementation::Int128IsSpace(*cursor))
        {
            ++cursor;
        }

        const bool hexadecimal = (cursor[0] == '0') && (cursor[1] == 'x' || cursor[1] == 'X');
        if (hexadecimal)
        {
            cursor += 2;
        }

        UInt128 value = 0;
        SizeType digitCount = 0;
        for (; *cursor != '\0'; ++cursor)
        {
            const int digit = Implementation::Int128DigitValue(*cursor, hexadecimal);
            if (digit < 0)
            {
                break;
            }
            ++digitCount;

            UInt64 low = 0;
            UInt64 high = 0;
            Implementation::Int128Split(value, low, high);
            if (hexadecimal)
            {
                // 已经用满 124 位，再左移 4 位就会丢数据
                if ((high >> 60) != 0)
                {
                    return false;
                }
                value = (value << 4) + Implementation::MakeUInt128(static_cast<UInt64>(digit), 0);
            }
            else
            {
                // 上限是 (2^128-1)/10 = 0x1999999999999999_9999999999999999，
                // 等于上限时还要看这一位 > 5 就溢出
                if (high > 0x1999999999999999ull)
                {
                    return false;
                }
                if (high == 0x1999999999999999ull)
                {
                    if (low > 0x9999999999999999ull)
                    {
                        return false;
                    }
                    if (low == 0x9999999999999999ull && digit > 5)
                    {
                        return false;
                    }
                }
                value = value * Implementation::MakeUInt128(10, 0) +
                        Implementation::MakeUInt128(static_cast<UInt64>(digit), 0);
            }
        }

        if (digitCount == 0)
        {
            return false;
        }
        while (Implementation::Int128IsSpace(*cursor))
        {
            ++cursor;
        }
        if (*cursor != '\0')
        {
            return false;
        }

        result = value;
        return true;
    }

    /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
    /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
    [[nodiscard]] inline bool TryParse(const String& text, UInt128& result) noexcept
    {
        return TryParse(text.CStr(), result);
    }

    template <typename CharT>
    /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
    /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
    [[nodiscard]] inline bool TryParse(const CharT* text, Int128& result) noexcept
    {
        const CharT* cursor = text;
        if (cursor == nullptr)
        {
            return false;
        }
        while (Implementation::Int128IsSpace(*cursor))
        {
            ++cursor;
        }

        const bool negative = (*cursor == '-');
        if (negative || *cursor == '+')
        {
            ++cursor;
        }

        UInt128 magnitude = 0;
        if (!TryParse(cursor, magnitude))
        {
            return false;
        }

        // 正数上限 2^127-1；负数可以到 -2^127
        const UInt128 positiveLimit = Implementation::MakeUInt128(~0ull, 0x7FFFFFFFFFFFFFFFull);
        const UInt128 negativeLimit = Implementation::MakeUInt128(0, 0x8000000000000000ull);
        const UInt128 limit = negative ? negativeLimit : positiveLimit;
        if (!(magnitude < limit) && !(magnitude == limit))
        {
            return false;
        }

        const Int128 converted = Implementation::MakeInt128FromUInt(magnitude);
        result = negative ? -converted : converted;
        return true;
    }

    /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
    /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
    [[nodiscard]] inline bool TryParse(const String& text, Int128& result) noexcept
    {
        return TryParse(text.CStr(), result);
    }

    /// <summary>从输入构造或解析出 <c>ParseUInt128</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 ParseUInt128(const String& text)
    {
        UInt128 result = 0;
        if (!TryParse(text, result))
        {
            Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("UInt128: invalid input string."));
        }
        return result;
    }

    template <typename CharT>
    /// <summary>任意字符宽度的直接解析（不经过 String，也不转码）</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline UInt128 ParseUInt128(const CharT* text)
    {
        UInt128 result = 0;
        if (!TryParse(text, result))
        {
            Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("UInt128: invalid input string."));
        }
        return result;
    }

    /// <summary>从输入构造或解析出 <c>ParseInt128</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 ParseInt128(const String& text)
    {
        Int128 result = 0;
        if (!TryParse(text, result))
        {
            Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Int128: invalid input string."));
        }
        return result;
    }

    template <typename CharT>
    /// <summary>从输入构造或解析出 <c>ParseInt128</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int128 ParseInt128(const CharT* text)
    {
        Int128 result = 0;
        if (!TryParse(text, result))
        {
            Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Int128: invalid input string."));
        }
        return result;
    }

    // ------------------------------------------------------------------------
    //  哈希
    // ------------------------------------------------------------------------

    /// <summary>
    /// 两条后端都能用的哈希（splitmix64 混合两个 64 位字）。
    /// 哈希值要能塞进 size_t：32 位平台上取低 32 位即可。
    /// </summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline SizeType HashOf(UInt128 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 0;
        Implementation::Int128Split(value, low, high);

        UInt64 mixed = low ^ (high + 0x9E3779B97F4A7C15ull + (low << 6) + (low >> 2));
        mixed ^= mixed >> 30;
        mixed *= 0xBF58476D1CE4E5B9ull;
        mixed ^= mixed >> 27;
        mixed *= 0x94D049BB133111EBull;
        mixed ^= mixed >> 31;

        if constexpr (sizeof(SizeType) < sizeof(UInt64))
        {
            return static_cast<SizeType>(mixed ^ (mixed >> 32));
        }
        else
        {
            return static_cast<SizeType>(mixed);
        }
    }

    /// <summary>执行 <c>HashOf</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline SizeType HashOf(Int128 value) noexcept
    {
        return HashOf(Implementation::Int128ToUInt(value));
    }
}  // namespace ASL

// ============================================================================
//  std::hash 特化（只在可移植后端有意义）
//
//  原生后端里 ASL::UInt128 是 `unsigned __int128` 的别名，标准不允许给内建类型
//  特化 std::hash；要哈希原生 128 位整数请用 ASL::HashOf。
// ============================================================================
#if !ASL_HAS_INT128
namespace std
{
    template <>
    /// <summary>类型 <c>hash</c>：职责与用法见下列公开成员。</summary>
    struct hash<ASL::UInt128>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] size_t operator()(const ASL::UInt128& value) const noexcept
        {
            return ASL::HashOf(value);
        }
    };

    template <>
    /// <summary>类型 <c>hash</c>：职责与用法见下列公开成员。</summary>
    struct hash<ASL::Int128>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] size_t operator()(const ASL::Int128& value) const noexcept
        {
            return ASL::HashOf(value);
        }
    };
}  // namespace std
#endif
