// ASL/Net/LoadBalancerPick.h
// 负载均衡选择策略工具
#ifndef ASL_NET_LOADBALANCERPICK_H
#define ASL_NET_LOADBALANCERPICK_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>负载均衡选择策略工具。</summary>
    class LoadBalancerPick final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        LoadBalancerPick() = delete;

        /// <summary>按自增计数执行简单轮询选择。</summary>
        /// <param name="counter">自增请求计数。</param>
        /// <param name="count">后端数量。</param>
        /// <returns>选中的零基下标；count 为 0 返回 0。</returns>
        [[nodiscard]] static SizeType RoundRobin(UInt64 counter, SizeType count) noexcept
        {
            return count == 0 ? 0 : static_cast<SizeType>(counter % static_cast<UInt64>(count));
        }

        /// <summary>按权重比例选择后端（平滑加权轮询的最大权重法）。</summary>
        /// <param name="weights">各后端权重。</param>
        /// <param name="counter">自增轮次计数。</param>
        /// <returns>选中的后端下标；列表为空返回 0。</returns>
        [[nodiscard]] static SizeType WeightedRoundRobin(const Collections::List<SizeType>& weights, UInt64 counter) noexcept
        {
            if (weights.IsEmpty()) { return 0; }
            Collections::List<Int64> current;
            for (SizeType i = 0; i < weights.Count(); ++i) { current.Add(0); }
            SizeType best = 0;
            for (UInt64 step = 0; step <= counter; ++step)
            {
                Int64 total = 0;
                for (SizeType i = 0; i < weights.Count(); ++i)
                {
                    current[static_cast<Int32>(i)] += static_cast<Int64>(weights[i]);
                    total += static_cast<Int64>(weights[i]);
                }
                best = 0;
                for (SizeType i = 1; i < weights.Count(); ++i)
                {
                    if (current[static_cast<Int32>(i)] > current[static_cast<Int32>(best)]) { best = i; }
                }
                current[static_cast<Int32>(best)] -= total;
            }
            return best;
        }

        /// <summary>计算一致性哈希环上的键哈希。</summary>
        /// <param name="key">路由键文本。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashKey(StringView key) noexcept
        {
            UInt64 h = 0xcbf29ce484222325ull;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                h ^= static_cast<UInt64>(static_cast<unsigned char>(key[i]));
                h *= 0x100000001B3ull;
            }
            return h;
        }

        /// <summary>在有序哈希环上顺时针查找首个不小于键哈希的节点。</summary>
        /// <param name="ring">按升序排列的节点哈希。</param>
        /// <param name="keyHash">键哈希。</param>
        /// <returns>节点下标；环为空返回 0。</returns>
        [[nodiscard]] static SizeType ConsistentPick(const Collections::List<UInt64>& ring, UInt64 keyHash) noexcept
        {
            if (ring.IsEmpty()) { return 0; }
            for (SizeType i = 0; i < ring.Count(); ++i) { if (ring[i] >= keyHash) { return i; } }
            return ring.Count() - 1;
        }

        /// <summary>选择当前活跃连接数最少的后端。</summary>
        /// <param name="active">各后端活跃连接数。</param>
        /// <returns>最小负载下标；空列表返回 0。</returns>
        [[nodiscard]] static SizeType LeastConnections(const Collections::List<SizeType>& active) noexcept
        {
            if (active.IsEmpty()) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < active.Count(); ++i) { if (active[i] < active[best]) { best = i; } }
            return best;
        }

    };
}
#endif  // ASL_NET_LOADBALANCERPICK_H
