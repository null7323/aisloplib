// ============================================================================
//  ASL/Algorithms/SieveFast.h
//  奇数位筛素数快速路径：只标记奇数倍 + 2 单独处理，减少一半内存与标记
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  素数表常用于哈希尺寸选择、数论算法与筛选基。偶数除 2 外都不是素数，
//  对全部整数建立布尔筛会浪费一半空间与遍历。本文件只为奇数建标记表，
//  从 p*p 起按 2p 步长标记，最后把 2 与未标记奇数收集到列表；另提供
//  小整数试除 IsPrime 供单点查询。
// ============================================================================
#ifndef ASL_ALGORITHMS_SIEVEFAST_H
#define ASL_ALGORITHMS_SIEVEFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>素数筛与试除判定工具。</summary>
    class SieveFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SieveFast() = delete;

        /// <summary>筛出所有不超过 limit 的素数（升序）。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <param name="primes">输出列表（调用前清空）。</param>
        /// <returns>写入的素数个数。</returns>
        static SizeType PrimesUpTo(SizeType limit,
                                    Collections::List<SizeType>& primes)
        {
            primes.Clear();
            if (limit < 2) { return 0; }
            primes.PushBack(2);
            if (limit == 2) { return 1; }
            const SizeType oddCount = (limit - 1) / 2;
            Collections::List<UInt8> composite;
            composite.Resize(oddCount);
            for (SizeType i = 0; i < oddCount; ++i) { composite[i] = 0; }
            for (SizeType value = 3; value <= limit / value; value += 2)
            {
                if (composite[(value - 3) / 2] != 0) { continue; }
                const SizeType square = value * value;
                for (SizeType multiple = square; multiple <= limit; multiple += value * 2)
                {
                    composite[(multiple - 3) / 2] = 1;
                }
            }
            for (SizeType i = 0; i < oddCount; ++i)
            {
                if (composite[i] == 0)
                {
                    primes.PushBack(i * 2 + 3);
                }
            }
            return primes.Count();
        }

        /// <summary>用试除法判断单个整数是否为素数。</summary>
        /// <param name="value">待判定整数。</param>
        /// <returns>value 为不小于 2 的素数返回 true。</returns>
        [[nodiscard]] static bool IsPrime(SizeType value) noexcept
        {
            if (value < 2) { return false; }
            if (value == 2 || value == 3) { return true; }
            if ((value & 1u) == 0) { return false; }
            for (SizeType divisor = 3; divisor <= value / divisor; divisor += 2)
            {
                if (value % divisor == 0) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SIEVEFAST_H
