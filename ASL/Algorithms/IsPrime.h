// ASL/Algorithms/IsPrime.h
// 试除法素性判定
#ifndef ASL_ALGORITHMS_ISPRIME_H
#define ASL_ALGORITHMS_ISPRIME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>试除法素性判定工具。</summary>
    class IsPrime final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IsPrime() = delete;
        /// <summary>用试除法判定 32 位无符号整数是否为素数。</summary>
        /// <param name="value">待判定整数。</param>
        /// <returns>是素数返回 true。</returns>
        [[nodiscard]] static bool Check(UInt32 value)
        {
            if (value < 2) { return false; }
            if (value % 2u == 0) { return value == 2; }
            for (UInt32 divisor = 3; divisor <= value / divisor; divisor += 2)
            {
                if (value % divisor == 0) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_ISPRIME_H
