// ASL/Cryptography/LuhnCheck.h
// Luhn 校验位验证
#ifndef ASL_CRYPTOGRAPHY_LUHNCHECK_H
#define ASL_CRYPTOGRAPHY_LUHNCHECK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>Luhn 校验位验证工具。</summary>
    class LuhnCheck final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LuhnCheck() = delete;
        /// <summary>验证纯数字串是否满足 Luhn 模 10 校验。</summary>
        /// <param name="digits">数字串，不接受空白或其他字符。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView digits)
        {
            if (digits.IsEmpty()) { return false; }
            SizeType sum = 0;
            bool doubleNext = false;
            for (SizeType i = digits.Length(); i > 0; --i)
            {
                const char ch = digits[i - 1];
                if (ch < '0' || ch > '9') { return false; }
                SizeType d = static_cast<SizeType>(ch - '0');
                if (doubleNext)
                {
                    d *= 2;
                    if (d > 9) { d -= 9; }
                }
                sum += d;
                doubleNext = !doubleNext;
            }
            return (sum % 10) == 0;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_LUHNCHECK_H
