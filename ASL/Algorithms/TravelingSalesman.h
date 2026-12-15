#pragma once

// ============================================================================
//  ASL/Algorithms/TravelingSalesman.h
//  旅行商问题：Held-Karp 精确解与最近邻启发式
//
//  背景
//  --------------------------------------------------------------------------
//  Held-Karp 用状态压缩动态规划在 O(2^n·n²) 时间、O(2^n·n) 空间内精确求解
//  小规模 TSP：mask 表示已访问城市集合，dp[mask][v] 为从起点出发遍历 mask
//  并停在 v 的最小代价。由于内存按 2^n·n 个双精度增长，本实现把城市数限制
//  在 16；更大规模请用最近邻 + 局部搜索或整数规划。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 距离矩阵必须为 n×n、有限且非负；不要求对称（支持有向 TSP）；
//  * 城市数 0 或超过 16 返回 false；1 个城市返回零代价自环；
//  * 路径为 [0, …, 0]，起点固定为 0，长度 = 城市数 + 1；
//  * 最近邻为启发式，不保证最优，只用于大实例的初始解。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>TSP 求解结果。</summary>
    struct TravelingSalesmanResult final
    {
        /// <summary>是否找到可行路径。</summary>
        bool Found = false;
        /// <summary>路径总代价。</summary>
        double Cost = 0.0;
        /// <summary>访问序列，起点与终点均为 0。</summary>
        std::vector<SizeType> Tour;
    };

    /// <summary>旅行商问题求解器。</summary>
    class TravelingSalesman final
    {
    public:
        /// <summary>精确解支持的最大城市数。</summary>
        static constexpr SizeType MaximumCities = 16;

        /// <summary>构造 <c>TravelingSalesman</c>：按参数初始化实例。</summary>
        TravelingSalesman() = delete;

        /// <summary>用 Held-Karp 精确求解。</summary>
        /// <param name="distance">n×n 距离矩阵，有限非负。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>输入合法时返回 true（无可行路径时 Found=false）。</returns>
        [[nodiscard]] static bool Solve(
            const std::vector<std::vector<double>>& distance,
            TravelingSalesmanResult& result)
        {
            result = TravelingSalesmanResult{};
            const SizeType cities = distance.size();
            if (cities == 0 || cities > MaximumCities)
            {
                return false;
            }
            for (const std::vector<double>& row : distance)
            {
                if (row.size() != cities)
                {
                    return false;
                }
                for (double value : row)
                {
                    if (!(value >= 0.0) || !std::isfinite(value))
                    {
                        return false;
                    }
                }
            }
            if (cities == 1)
            {
                result.Found = true;
                result.Cost = 0.0;
                result.Tour = {0, 0};
                return true;
            }
            const SizeType masks = static_cast<SizeType>(1) << cities;
            const double infinity = std::numeric_limits<double>::infinity();
            std::vector<double> best(masks * cities, infinity);
            std::vector<UInt32> parent(masks * cities, 0xFFFFFFFFu);
            best[cities] = 0.0;  // mask = {0}，停在 0
            for (SizeType mask = 1; mask < masks; ++mask)
            {
                if ((mask & 1u) == 0u)
                {
                    continue;
                }
                for (SizeType last = 0; last < cities; ++last)
                {
                    if ((mask & (static_cast<SizeType>(1) << last)) == 0u)
                    {
                        continue;
                    }
                    const double current = best[mask * cities + last];
                    if (!std::isfinite(current))
                    {
                        continue;
                    }
                    for (SizeType next = 0; next < cities; ++next)
                    {
                        if ((mask & (static_cast<SizeType>(1) << next)) != 0u)
                        {
                            continue;
                        }
                        const SizeType nextMask =
                            mask | (static_cast<SizeType>(1) << next);
                        const double candidate =
                            current + distance[last][next];
                        double& target = best[nextMask * cities + next];
                        if (candidate < target)
                        {
                            target = candidate;
                            parent[nextMask * cities + next] =
                                static_cast<UInt32>(last);
                        }
                    }
                }
            }
            const SizeType full = masks - 1;
            double total = infinity;
            SizeType lastCity = 0;
            for (SizeType city = 1; city < cities; ++city)
            {
                const double current = best[full * cities + city];
                if (!std::isfinite(current))
                {
                    continue;
                }
                const double candidate = current + distance[city][0];
                if (candidate < total)
                {
                    total = candidate;
                    lastCity = city;
                }
            }
            if (!std::isfinite(total))
            {
                return true;
            }
            std::vector<SizeType> reversed;
            SizeType mask = full;
            SizeType city = lastCity;
            while (true)
            {
                reversed.push_back(city);
                if (city == 0)
                {
                    break;
                }
                const UInt32 previous = parent[mask * cities + city];
                if (previous == 0xFFFFFFFFu)
                {
                    return false;
                }
                mask ^= static_cast<SizeType>(1) << city;
                city = static_cast<SizeType>(previous);
            }
            result.Tour.assign(reversed.rbegin(), reversed.rend());
            result.Tour.push_back(0);
            result.Cost = total;
            result.Found = true;
            return true;
        }

        /// <summary>用最近邻构造一条启发式路径。</summary>
        /// <param name="distance">n×n 距离矩阵，有限非负。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>输入合法时返回 true（无可行路径时 Found=false）。</returns>
        [[nodiscard]] static bool SolveNearestNeighbor(
            const std::vector<std::vector<double>>& distance,
            TravelingSalesmanResult& result)
        {
            result = TravelingSalesmanResult{};
            const SizeType cities = distance.size();
            if (cities == 0)
            {
                return false;
            }
            for (const std::vector<double>& row : distance)
            {
                if (row.size() != cities)
                {
                    return false;
                }
                for (double value : row)
                {
                    if (!(value >= 0.0) || !std::isfinite(value))
                    {
                        return false;
                    }
                }
            }
            if (cities == 1)
            {
                result.Found = true;
                result.Tour = {0, 0};
                return true;
            }
            std::vector<UInt8> visited(cities, 0);
            std::vector<SizeType> tour;
            tour.reserve(cities + 1);
            SizeType current = 0;
            visited[0] = 1;
            tour.push_back(0);
            double cost = 0.0;
            for (SizeType step = 1; step < cities; ++step)
            {
                SizeType choice = cities;
                double bestDistance = std::numeric_limits<double>::infinity();
                for (SizeType next = 0; next < cities; ++next)
                {
                    if (visited[next] != 0)
                    {
                        continue;
                    }
                    if (distance[current][next] < bestDistance)
                    {
                        bestDistance = distance[current][next];
                        choice = next;
                    }
                }
                if (choice == cities)
                {
                    return true;
                }
                visited[choice] = 1;
                cost += bestDistance;
                current = choice;
                tour.push_back(choice);
            }
            tour.push_back(0);
            cost += distance[current][0];
            result.Found = true;
            result.Cost = cost;
            result.Tour = std::move(tour);
            return true;
        }
    };
}  // namespace ASL::Algorithms
