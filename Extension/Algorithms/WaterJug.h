#pragma once

// ============================================================================
//  Extension/Algorithms/WaterJug.h
//  两壶量水问题：BFS 求最少操作步数与操作序列
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  给定容量 A、B 的两个水壶与无限水源，用"装满 / 倒空 / 互倒"在其中一个壶里
//  量出目标水量。状态空间是 (A+1)×(B+1) 的二维网格，最短操作序列是 BFS 的
//  经典应用；库里没有针对该问题的状态编码与路径输出，本文件补齐。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 状态 `(a, b)` 满足 `0 ≤ a ≤ capacityA`、`0 ≤ b ≤ capacityB`；
//  * 目标可达的充要条件是 `target ≤ max(capacityA, capacityB)` 且
//    `target` 是 `gcd(capacityA, capacityB)` 的倍数（`target == 0` 恒可达）；
//  * 操作编码见 `WaterJugOperation`，`Solve` 输出的每一步都给出操作与**执行后**状态；
//  * 状态数上限 `MaxStates`，超过则放弃搜索（`MinSteps` 返回 `Invalid`、
//    `Solve` 返回 false），避免无界内存占用。
//
//  复杂度
//  --------------------------------------------------------------------------
//  时间 O(状态数) = O((A+1)(B+1))；空间 O(状态数)（父指针与操作数组）。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>水壶问题的单步操作。</summary>
    enum class WaterJugOperation : UInt8
    {
        /// <summary>把 A 壶装满。</summary>
        FillA = 0,
        /// <summary>把 B 壶装满。</summary>
        FillB = 1,
        /// <summary>倒空 A 壶。</summary>
        EmptyA = 2,
        /// <summary>倒空 B 壶。</summary>
        EmptyB = 3,
        /// <summary>把 A 倒入 B（直到 A 空或 B 满）。</summary>
        PourAToB = 4,
        /// <summary>把 B 倒入 A（直到 B 空或 A 满）。</summary>
        PourBToA = 5
    };

    /// <summary>一步操作及其执行后的状态。</summary>
    struct WaterJugStep final
    {
        /// <summary>本步操作。</summary>
        WaterJugOperation Operation = WaterJugOperation::FillA;
        /// <summary>执行后 A 壶的水量。</summary>
        UInt32 A = 0;
        /// <summary>执行后 B 壶的水量。</summary>
        UInt32 B = 0;
    };

    /// <summary>两壶量水求解器。</summary>
    class WaterJug final
    {
    public:
        /// <summary>不可达或搜索被放弃时返回的步数哨兵。</summary>
        static constexpr UInt32 Invalid = 0xFFFFFFFFu;
        /// <summary>状态数上限，超过则放弃 BFS。</summary>
        static constexpr UInt32 MaxStates = 2000000u;

        /// <summary>判断目标水量是否可量出（数论判据，O(log min(A,B))）。</summary>
        /// <param name="capacityA">A 壶容量。</param>
        /// <param name="capacityB">B 壶容量。</param>
        /// <param name="target">目标水量。</param>
        /// <returns>可量出返回 true。</returns>
        [[nodiscard]] static bool CanMeasure(UInt32 capacityA, UInt32 capacityB, UInt32 target) noexcept
        {
            if (target == 0)
            {
                return true;
            }
            if (target > capacityA && target > capacityB)
            {
                return false;
            }
            const UInt32 divisor = Gcd(capacityA, capacityB);
            return divisor != 0 && target % divisor == 0;
        }

        /// <summary>求量出目标水量的最少操作步数。</summary>
        /// <param name="capacityA">A 壶容量。</param>
        /// <param name="capacityB">B 壶容量。</param>
        /// <param name="target">目标水量。</param>
        /// <returns>最少步数；不可达或超出状态上限返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 MinSteps(UInt32 capacityA, UInt32 capacityB, UInt32 target)
        {
            if (target > capacityA && target > capacityB)
            {
                return Invalid;
            }
            std::vector<Int32> parent;
            std::vector<UInt8> operation;
            const Int64 goal = Search(capacityA, capacityB, target, parent, operation);
            if (goal < 0)
            {
                return Invalid;
            }
            UInt32 distance = 0;
            Int64 current = goal;
            while (parent[static_cast<SizeType>(current)] != -1)
            {
                current = parent[static_cast<SizeType>(current)];
                ++distance;
            }
            return distance;
        }

        /// <summary>求量出目标水量的一条最短操作序列。</summary>
        /// <param name="capacityA">A 壶容量。</param>
        /// <param name="capacityB">B 壶容量。</param>
        /// <param name="target">目标水量。</param>
        /// <param name="steps">输出缓冲，容量不足时只写前 `capacity` 步。</param>
        /// <param name="capacity">输出缓冲可容纳的步数。</param>
        /// <param name="count">输出实际写入的步数。</param>
        /// <returns>可达返回 true。</returns>
        [[nodiscard]] static bool Solve(UInt32 capacityA, UInt32 capacityB, UInt32 target,
                                        WaterJugStep* steps, SizeType capacity, SizeType& count)
        {
            count = 0;
            if (target > capacityA && target > capacityB)
            {
                return false;
            }
            std::vector<Int32> parent;
            std::vector<UInt8> operation;
            const Int64 goal = Search(capacityA, capacityB, target, parent, operation);
            if (goal < 0)
            {
                return false;
            }
            if (steps == nullptr)
            {
                return true;
            }
            const SizeType stride = static_cast<SizeType>(capacityB) + 1;
            std::vector<UInt32> path;
            path.reserve(32);
            Int64 current = goal;
            while (current != -1)
            {
                path.push_back(static_cast<UInt32>(current));
                current = parent[static_cast<SizeType>(current)];
            }
            std::reverse(path.begin(), path.end());
            for (SizeType i = 1; i < path.size() && count < capacity; ++i)
            {
                const UInt32 state = path[i];
                steps[count].Operation = static_cast<WaterJugOperation>(operation[state]);
                steps[count].A = static_cast<UInt32>(state / stride);
                steps[count].B = static_cast<UInt32>(state % stride);
                ++count;
            }
            return true;
        }

    private:
        /// <summary>欧几里得 gcd。</summary>
        [[nodiscard]] static UInt32 Gcd(UInt32 a, UInt32 b) noexcept
        {
            while (b != 0)
            {
                const UInt32 next = a % b;
                a = b;
                b = next;
            }
            return a;
        }

        /// <summary>从 (0,0) 出发做 BFS，返回目标状态线性下标或 -1。</summary>
        [[nodiscard]] static Int64 Search(UInt32 capacityA, UInt32 capacityB, UInt32 target,
                                          std::vector<Int32>& parent, std::vector<UInt8>& operation)
        {
            const SizeType stride = static_cast<SizeType>(capacityB) + 1;
            const UInt64 total = (static_cast<UInt64>(capacityA) + 1) * stride;
            if (total > MaxStates)
            {
                return -1;
            }
            const SizeType stateCount = static_cast<SizeType>(total);
            parent.assign(stateCount, -2);
            operation.assign(stateCount, 0);
            std::vector<UInt32> queue;
            queue.reserve(stateCount);

            parent[0] = -1;
            queue.push_back(0);
            if (target == 0)
            {
                return 0;
            }

            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const UInt32 state = queue[head];
                const UInt32 a = static_cast<UInt32>(state / stride);
                const UInt32 b = static_cast<UInt32>(state % stride);
                const UInt32 pourAToB = std::min(a, capacityB - b);
                const UInt32 pourBToA = std::min(b, capacityA - a);

                UInt32 nextA[6] = {capacityA, a, 0, a, a - pourAToB, a + pourBToA};
                UInt32 nextB[6] = {b, capacityB, b, 0, b + pourAToB, b - pourBToA};
                for (UInt8 k = 0; k < 6; ++k)
                {
                    const UInt32 nextState =
                        nextA[k] * static_cast<UInt32>(stride) + nextB[k];
                    if (parent[nextState] != -2)
                    {
                        continue;
                    }
                    parent[nextState] = static_cast<Int32>(state);
                    operation[nextState] = k;
                    if (nextA[k] == target || nextB[k] == target)
                    {
                        return static_cast<Int64>(nextState);
                    }
                    queue.push_back(nextState);
                }
            }
            return -1;
        }
    };
}  // namespace ASL::Algorithms
