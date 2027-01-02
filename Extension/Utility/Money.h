#pragma once

// ============================================================================
//  Extension/Money.h
//  货币金额（Decimal 定点 + ISO 4217 币种 + 最小单位规则）
//
//  为什么不用 double
//  --------------------------------------------------------------------------
//  0.1 + 0.2 != 0.3 在账务里是事故。本模块把金额装在 System.Decimal
//  （96 位整数尾数 + scale）里，所有四则运算走十进制精确运算；再叠加
//  "每币种最小单位"（JPY 0 位、USD 2 位、KWD 3 位）做舍入与分摊，
//  保证「分」级别的守恒。
//
//  内容
//  --------------------------------------------------------------------------
//    Money                       —— 金额 + 币种；四则、比较、按最小单位舍入
//    Money::FromMinorUnits       —— 由"分"构造（支付网关常用整数金额）
//    Money::TryParse             —— "12.34 USD" / "USD 12.34" / "12.34USD"
//    Money::Format               —— 固定小数位 + 币种后缀
//    Money::Allocate             —— 按比例分摊，余数按最大余数法分给前几份，
//                                   分摊结果求和恒等于原金额（不丢分）
//    Money::MinorUnitDigits      —— 币种最小单位位数（内置零位/三位币种表）
//
//  约定
//  --------------------------------------------------------------------------
//  * 币种必须是 3 个 ASCII 字母，内部统一大写；不做汇率换算。
//  * 不同币种相加/比较直接抛 InvalidOperationException，不静默按数值合并。
//  * 舍入默认 AwayFromZero（账务惯例），可显式传 MidpointRounding::ToEven。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Decimal.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <vector>

namespace ASL::Utility
{
    /// <summary>带币种的货币金额。</summary>
    class Money final
    {
    private:
        /// <summary>金额（十进制定点）。</summary>
        Decimal amount_;
        /// <summary>币种（3 个大写字母）。</summary>
        String currency_;

        /// <summary>把币种规整为大写并校验。</summary>
        /// <param name="code">原始币种码。</param>
        /// <returns>大写币种码。</returns>
        [[nodiscard]] static String NormalizeCurrency(const String& code)
        {
            if (code.Length() != 3)
            {
                Runtime::ThrowHelpers::ThrowArgument("currency code must be 3 letters", "currency");
            }
            char buffer[4] = {0, 0, 0, 0};
            for (SizeType i = 0; i < 3; ++i)
            {
                char character = code[i];
                if (character >= 'a' && character <= 'z') { character = static_cast<char>(character - 'a' + 'A'); }
                if (character < 'A' || character > 'Z')
                {
                    Runtime::ThrowHelpers::ThrowArgument("currency code must be 3 letters", "currency");
                }
                buffer[i] = character;
            }
            return String(buffer);
        }

        /// <summary>构造 10^k 的 Decimal 因子。</summary>
        /// <param name="exponent">指数。</param>
        /// <returns>10^exponent。</returns>
        [[nodiscard]] static Decimal PowerOfTen(Int32 exponent)
        {
            Decimal result(1);
            for (Int32 i = 0; i < exponent; ++i) { result = Decimal::Multiply(result, Decimal(10)); }
            return result;
        }

        /// <summary>要求币种一致。</summary>
        /// <param name="other">另一个金额。</param>
        /// <param name="operation">报错用的操作名。</param>
        void RequireSameCurrency(const Money& other, const char* operation) const
        {
            if (!(currency_ == other.currency_))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(operation);
            }
        }

    public:
        /// <summary>构造零金额（空币种，不能参与运算）。</summary>
        Money() = default;

        /// <summary>由金额与币种构造。</summary>
        /// <param name="amount">金额。</param>
        /// <param name="currency">3 字母币种码。</param>
        Money(Decimal amount, const String& currency)
            : amount_(amount)
            , currency_(NormalizeCurrency(currency))
        {}

        /// <summary>币种最小单位位数：JPY/KRW 等为 0，KWD/BHD 等为 3，其余为 2。</summary>
        /// <param name="code">币种码（大小写不敏感）。</param>
        /// <returns>小数位数。</returns>
        [[nodiscard]] static Int32 MinorUnitDigits(const String& code) noexcept
        {
            const String upper = NormalizeCurrencyQuiet(code);
            static const char* const zeroDigits[] = {
                "BIF", "CLP", "DJF", "GNF", "ISK", "JPY", "KMF", "KRW", "PYG",
                "RWF", "UGX", "VND", "VUV", "XAF", "XOF", "XPF"};
            static const char* const threeDigits[] = {
                "BHD", "IQD", "JOD", "KWD", "LYD", "OMR", "TND"};
            for (const char* candidate : zeroDigits)
            {
                if (upper == String(candidate)) { return 0; }
            }
            for (const char* candidate : threeDigits)
            {
                if (upper == String(candidate)) { return 3; }
            }
            return 2;
        }

        /// <summary>安静版币种规整（非法输入原样返回，供查询用）。</summary>
        /// <param name="code">原始币种码。</param>
        /// <returns>大写币种码或原串。</returns>
        [[nodiscard]] static String NormalizeCurrencyQuiet(const String& code) noexcept
        {
            if (code.Length() != 3) { return code; }
            char buffer[4] = {0, 0, 0, 0};
            for (SizeType i = 0; i < 3; ++i)
            {
                char character = code[i];
                if (character >= 'a' && character <= 'z') { character = static_cast<char>(character - 'a' + 'A'); }
                buffer[i] = character;
            }
            return String(buffer);
        }

        /// <summary>由最小单位（分/日元/第纳尔）构造金额。</summary>
        /// <param name="units">最小单位数量。</param>
        /// <param name="currency">币种码。</param>
        /// <returns>金额。</returns>
        [[nodiscard]] static Money FromMinorUnits(Int64 units, const String& currency)
        {
            const Int32 digits = MinorUnitDigits(currency);
            const Decimal amount = Decimal::Divide(Decimal(units), PowerOfTen(digits));
            return Money(amount, currency);
        }

        /// <summary>是否为有效币种码（3 个字母）。</summary>
        /// <param name="code">币种码。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsValidCurrency(const String& code) noexcept
        {
            if (code.Length() != 3) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                char character = code[i];
                if (character >= 'a' && character <= 'z') { character = static_cast<char>(character - 'a' + 'A'); }
                if (character < 'A' || character > 'Z') { return false; }
            }
            return true;
        }

        /// <summary>解析 "12.34 USD" / "USD 12.34" / "12.34USD" / "-5 EUR"。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="result">输出金额。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, Money& result)
        {
            String trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            // 找到第一个 3 字母连续段作为币种，其余作为数字
            SizeType codeStart = InvalidIndex;
            for (SizeType i = 0; i + 2 < trimmed.Length();)
            {
                char character = trimmed[i];
                const bool alpha = (character >= 'A' && character <= 'Z') ||
                                   (character >= 'a' && character <= 'z');
                if (!alpha)
                {
                    ++i;
                    continue;
                }
                if ((i == 0 || !IsAlphaCharacter(trimmed[i - 1])) &&
                    IsAlphaCharacter(trimmed[i + 1]) && IsAlphaCharacter(trimmed[i + 2]) &&
                    (i + 3 >= trimmed.Length() || !IsAlphaCharacter(trimmed[i + 3])))
                {
                    codeStart = i;
                    break;
                }
                ++i;
            }
            if (codeStart == InvalidIndex) { return false; }
            const String code = trimmed.SubString(codeStart, 3);
            String numberPart;
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (i >= codeStart && i < codeStart + 3) { continue; }
                numberPart.PushBack(trimmed[i]);
            }
            numberPart = numberPart.Trim();
            if (numberPart.IsEmpty()) { return false; }
            Decimal amount;
            if (!Decimal::TryParse(numberPart, amount)) { return false; }
            result = Money(amount, code);
            return true;
        }

        /// <summary>金额。</summary>
        /// <returns>Decimal 金额。</returns>
        [[nodiscard]] const Decimal& Amount() const noexcept { return amount_; }

        /// <summary>币种码。</summary>
        /// <returns>3 字母币种。</returns>
        [[nodiscard]] const String& Currency() const noexcept { return currency_; }

        /// <summary>金额是否为零。</summary>
        /// <returns>为零时 true。</returns>
        [[nodiscard]] bool IsZero() const noexcept { return amount_.IsZero(); }

        /// <summary>按币种最小单位四舍五入。</summary>
        /// <param name="mode">中点舍入方式，默认远离零。</param>
        /// <returns>规整后的金额。</returns>
        [[nodiscard]] Money RoundToMinorUnits(
            MidpointRounding mode = MidpointRounding::AwayFromZero) const
        {
            const Int32 digits = MinorUnitDigits(currency_);
            return Money(Decimal::Round(amount_, digits, mode), currency_);
        }

        /// <summary>转成最小单位的整数（不足一个单位的部分先四舍五入）。</summary>
        /// <returns>最小单位数量。</returns>
        [[nodiscard]] Int64 ToMinorUnits() const
        {
            const Int32 digits = MinorUnitDigits(currency_);
            const Decimal scaled = Decimal::Multiply(
                Decimal::Round(amount_, digits, MidpointRounding::AwayFromZero),
                PowerOfTen(digits));
            const Decimal integer = Decimal::Round(scaled, 0, MidpointRounding::AwayFromZero);
            return integer.ToInt64();
        }

        /// <summary>"12.34 USD" 形式；固定到最小单位位数。</summary>
        /// <returns>文本表示。</returns>
        [[nodiscard]] String ToString() const
        {
            const Int32 digits = MinorUnitDigits(currency_);
            const Decimal rounded = Decimal::Round(amount_, digits,
                                                  MidpointRounding::AwayFromZero);
            String body = rounded.ToString();
            const SizeType dot = body.IndexOf('.');
            const SizeType fractionLength = dot == InvalidIndex
                                          ? 0 : body.Length() - dot - 1;
            if (digits > 0)
            {
                if (dot == InvalidIndex) { body.PushBack('.'); }
                for (SizeType i = fractionLength; i < static_cast<SizeType>(digits); ++i)
                {
                    body.PushBack('0');
                }
            }
            else if (dot != InvalidIndex)
            {
                body = body.SubString(0, dot);
            }
            return body + String(" ") + currency_;
        }

        /// <summary>加法（币种必须一致）。</summary>
        /// <param name="other">另一个金额。</param>
        /// <returns>和。</returns>
        [[nodiscard]] Money operator+(const Money& other) const
        {
            RequireSameCurrency(other, "cannot add money with different currencies");
            return Money(Decimal::Add(amount_, other.amount_), currency_);
        }

        /// <summary>减法（币种必须一致）。</summary>
        /// <param name="other">另一个金额。</param>
        /// <returns>差。</returns>
        [[nodiscard]] Money operator-(const Money& other) const
        {
            RequireSameCurrency(other, "cannot subtract money with different currencies");
            return Money(Decimal::Subtract(amount_, other.amount_), currency_);
        }

        /// <summary>取负。</summary>
        /// <returns>相反数。</returns>
        [[nodiscard]] Money operator-() const
        {
            return Money(Decimal::Negate(amount_), currency_);
        }

        /// <summary>乘系数。</summary>
        /// <param name="factor">系数。</param>
        /// <returns>积。</returns>
        [[nodiscard]] Money operator*(const Decimal& factor) const
        {
            return Money(Decimal::Multiply(amount_, factor), currency_);
        }

        /// <summary>除系数；除数为零抛异常。</summary>
        /// <param name="divisor">除数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] Money operator/(const Decimal& divisor) const
        {
            return Money(Decimal::Divide(amount_, divisor), currency_);
        }

        /// <summary>相等比较（币种一致且金额相等）。</summary>
        /// <param name="other">另一个金额。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] bool operator==(const Money& other) const noexcept
        {
            return currency_ == other.currency_ && amount_.Equals(other.amount_);
        }

        /// <summary>不等比较。</summary>
        /// <param name="other">另一个金额。</param>
        /// <returns>不等时 true。</returns>
        [[nodiscard]] bool operator!=(const Money& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>小于比较（币种必须一致）。</summary>
        /// <param name="other">另一个金额。</param>
        /// <returns>更小时 true。</returns>
        [[nodiscard]] bool operator<(const Money& other) const
        {
            RequireSameCurrency(other, "cannot compare money with different currencies");
            return Decimal::Compare(amount_, other.amount_) < 0;
        }

        /// <summary>
        /// 按比例分摊金额：结果各项之和恒等于原金额（最小单位级守恒），
        /// 余数按最大余数法分给前几份。
        /// </summary>
        /// <param name="total">待分摊金额。</param>
        /// <param name="ratios">比例（正整数，长度 ≥ 1）。</param>
        /// <returns>与 ratios 等长的分摊结果。</returns>
        [[nodiscard]] static Collections::List<Money> Allocate(
            const Money& total, const Collections::List<Int32>& ratios)
        {
            if (ratios.Count() == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("ratios");
            }
            Int64 sum = 0;
            for (SizeType i = 0; i < ratios.Count(); ++i)
            {
                if (ratios[i] <= 0)
                {
                    Runtime::ThrowHelpers::ThrowArgument("ratios must be positive", "ratios");
                }
                sum += static_cast<Int64>(ratios[i]);
            }
            const Int32 digits = MinorUnitDigits(total.Currency());
            const Decimal rounded = Decimal::Round(total.Amount(), digits,
                                                   MidpointRounding::AwayFromZero);
            const Int64 units = Money(rounded, total.Currency()).ToMinorUnits();

            const bool negative = units < 0;
            const UInt64 magnitude = negative
                                   ? static_cast<UInt64>(-(units + 1)) + 1
                                   : static_cast<UInt64>(units);
            std::vector<UInt64> shares(ratios.Count(), 0);
            std::vector<UInt64> remainders(ratios.Count(), 0);
            UInt64 distributed = 0;
            for (SizeType i = 0; i < ratios.Count(); ++i)
            {
                const UInt64 weighted = magnitude * static_cast<UInt64>(ratios[i]);
                shares[i] = weighted / static_cast<UInt64>(sum);
                remainders[i] = weighted % static_cast<UInt64>(sum);
                distributed += shares[i];
            }
            std::vector<SizeType> order(ratios.Count());
            for (SizeType i = 0; i < order.size(); ++i) { order[i] = i; }
            std::stable_sort(order.begin(), order.end(),
                             [&remainders](SizeType left, SizeType right)
                             { return remainders[left] > remainders[right]; });
            UInt64 leftover = magnitude - distributed;
            for (SizeType i = 0; i < order.size() && leftover > 0; ++i, --leftover)
            {
                ++shares[order[i]];
            }
            Collections::List<Money> result;
            for (SizeType i = 0; i < shares.size(); ++i)
            {
                const Int64 value = static_cast<Int64>(shares[i]);
                result.Add(Money::FromMinorUnits(negative ? -value : value, total.Currency()));
            }
            return result;
        }

        /// <summary>是否为 ASCII 字母。</summary>
        /// <param name="character">字符。</param>
        /// <returns>是字母时 true。</returns>
        [[nodiscard]] static bool IsAlphaCharacter(char character) noexcept
        {
            return (character >= 'A' && character <= 'Z') ||
                   (character >= 'a' && character <= 'z');
        }
    };
}
