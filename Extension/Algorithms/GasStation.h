#pragma once

// ============================================================================
//  Extension/Algorithms/GasStation.h
//  加油站：能否绕环路一周（贪心找起点）、从 0 号站出发的最少初始燃料
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这是「前缀和 + 贪心」的代表问题：每个站净收益 `gas[i] - cost[i]`，绕行一周
//  可行当且仅当总净收益非负，且从某个站开始所有前缀净收益都非负。库里
//  `Algorithms/MaxSubarray.h` 处理最大子段和，`Algorithms/StockTrading.h` 处理
//  交易状态机，都没有把「环形前缀约束」单独抽出来。本文件给出两个互补接口：
//    1. `CanCompleteCircuit`：在全环上找一个可行起点（存在则唯一）；
//    2. `MinimumInitialFuel`：固定从 0 号站出发时，最少需要带多少燃料，
//       即所有前缀亏空的最大值（不为负）。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `gas[i]` 与 `cost[i]` 都是该站的加油量与到下一站的耗油量，均按 `Int64`；
//  * 起点可以是任意站，绕行方向固定为下标递增（末站下一站是 0 号）；
//  * `CanCompleteCircuit` 在不可行时返回 `Unreachable`；
//  * `MinimumInitialFuel` 只从 0 号站出发，返回最大前缀亏空；
//    空输入返回 0，指针为空但 `count > 0` 返回 `InvalidFuel`；
//  * 允许 `gas` / `cost` 中出现负值，函数按算术和计算，不做物理合理性检查。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  净收益按 `Int64` 累加，调用方应保证总和落在 `Int64` 范围内；
//  本文件不做饱和处理。
//
//  复杂度
//  --------------------------------------------------------------------------
//  两个接口均为时间 O(n)、额外空间 O(1)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <limits>

namespace ASL::Algorithms
{
    /// <summary>加油站环行求解器。</summary>
    class GasStation final
    {
    public:
        /// <summary>无法完成环行时的起点哨兵。</summary>
        static constexpr SizeType Unreachable = ~static_cast<SizeType>(0);
        /// <summary>输入非法时的初始燃料哨兵。</summary>
        static constexpr Int64 InvalidFuel = -1;

        /// <summary>找出能绕环路一周的起点。</summary>
        /// <param name="gas">各站加油量。</param>
        /// <param name="cost">各站到下一站的耗油量。</param>
        /// <param name="count">站数。</param>
        /// <returns>可行起点下标；不可行或输入非法返回 `Unreachable`。</returns>
        [[nodiscard]] static SizeType CanCompleteCircuit(const Int64* gas, const Int64* cost,
                                                         SizeType count) noexcept
        {
            if (gas == nullptr || cost == nullptr || count == 0)
            {
                return Unreachable;
            }

            Int64 total = 0;
            Int64 tank = 0;
            SizeType start = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 net = gas[i] - cost[i];
                total += net;
                tank += net;
                // 从 start 到 i 已经走不通，任何更早的起点都同样走不通，
                // 把起点推到 i + 1 并把油箱清零。
                if (tank < 0)
                {
                    start = i + 1;
                    tank = 0;
                }
            }
            if (total < 0 || start >= count)
            {
                return Unreachable;
            }
            return start;
        }

        /// <summary>从 0 号站出发绕行一周所需的最少初始燃料。</summary>
        /// <param name="gas">各站加油量。</param>
        /// <param name="cost">各站到下一站的耗油量。</param>
        /// <param name="count">站数。</param>
        /// <returns>最大前缀亏空；空输入返回 0，输入非法返回 `InvalidFuel`。</returns>
        [[nodiscard]] static Int64 MinimumInitialFuel(const Int64* gas, const Int64* cost,
                                                      SizeType count) noexcept
        {
            if (count == 0)
            {
                return 0;
            }
            if (gas == nullptr || cost == nullptr)
            {
                return InvalidFuel;
            }

            Int64 balance = 0;
            Int64 deficit = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                balance += gas[i] - cost[i];
                if (balance < deficit)
                {
                    deficit = balance;
                }
            }
            return -deficit;
        }
    };
}  // namespace ASL::Algorithms
