#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 192 批独立 oracle：股票交易 / 多数元素 / 加油站。

策略
----
1. 股票交易：用指数递归枚举所有非重叠交易区间（买点 < 卖点），冷却模式要求
   下一买点 >= 上一卖点 + 2，手续费模式每笔扣除 fee，与 C++ 的状态机 DP
   结构完全不同。
2. 多数元素：用字典精确计数，严格大于 n/2 或 n/3 直接判定，而不是投票法。
3. 加油站：逐起点模拟绕行一周；最少初始燃料取前缀净收益亏空的最大值，
   与 C++ 的贪心重置/单遍扫描互相独立。

生成 tests/Round192Vectors.h，运行方式：
    python tools/round192_oracle.py
"""

from __future__ import annotations

import random
from collections import Counter

UNREACHABLE_SIZE = 0xFFFFFFFFFFFFFFFF
INT64_MIN = -(1 << 63)
INT64_MAX = (1 << 63) - 1

MAX_PRICES = 32
MAX_MAJORITY = 32
MAX_GAS = 16


# ---------------------------------------------------------------------------
# 股票交易（指数枚举非重叠区间）
# ---------------------------------------------------------------------------

def best_stock(prices, max_count, cooldown_gap, fee):
    """枚举所有合法交易区间集合，返回最大收益（允许不交易）。"""
    n = len(prices)
    best = 0

    def walk(index, used, total):
        nonlocal best
        if total > best:
            best = total
        if index >= n:
            return
        # 不在 index 买入。
        walk(index + 1, used, total)
        if max_count is not None and used >= max_count:
            return
        # 在 index 买入、sell 卖出；下一次买入至少从 sell + gap 开始。
        for sell in range(index + 1, n):
            gain = prices[sell] - prices[index] - fee
            walk(sell + cooldown_gap, used + 1, total + gain)

    walk(0, 0, 0)
    return best


def stock_oracle(prices, k, fee):
    one = best_stock(prices, 1, 1, 0)
    unlimited = best_stock(prices, None, 1, 0)
    at_most_k = best_stock(prices, k, 1, 0)
    cooldown = best_stock(prices, None, 2, 0)
    fee_profit = best_stock(prices, None, 1, fee)
    return one, unlimited, at_most_k, cooldown, fee_profit


# ---------------------------------------------------------------------------
# 多数元素（字典计数）
# ---------------------------------------------------------------------------

def majority_oracle(data):
    n = len(data)
    counts = Counter(data)
    majority_value = 0
    has_majority = False
    for value, count in counts.items():
        if count * 2 > n:
            has_majority = True
            majority_value = value
            break
    third = sorted(value for value, count in counts.items() if count * 3 > n)
    return has_majority, majority_value, third


def majority_vote(data):
    """C++ 投票结构的等价镜像，用于交叉验证双候选实现。"""
    n = len(data)
    if n == 0:
        return False, 0, []
    candidate = data[0]
    balance = 0
    for value in data:
        if balance == 0:
            candidate = value
            balance = 1
        elif value == candidate:
            balance += 1
        else:
            balance -= 1
    has_majority = data.count(candidate) * 2 > n
    majority_value = candidate if has_majority else 0

    first = data[0]
    second = data[0]
    first_count = 0
    second_count = 0
    for value in data:
        if first_count > 0 and value == first:
            first_count += 1
        elif second_count > 0 and value == second:
            second_count += 1
        elif first_count == 0:
            first = value
            first_count = 1
        elif second_count == 0:
            second = value
            second_count = 1
        else:
            first_count -= 1
            second_count -= 1
    third = []
    threshold = n // 3
    if data.count(first) > threshold:
        third.append(first)
    if second != first and data.count(second) > threshold:
        third.append(second)
    third.sort()
    return has_majority, majority_value, third


# ---------------------------------------------------------------------------
# 加油站
# ---------------------------------------------------------------------------

def gas_valid_starts(gas, cost):
    n = len(gas)
    valid = []
    for start in range(n):
        tank = 0
        reachable = True
        for step in range(n):
            index = (start + step) % n
            tank += gas[index] - cost[index]
            if tank < 0:
                reachable = False
                break
        if reachable:
            valid.append(start)
    return valid


def gas_min_fuel(gas, cost):
    balance = 0
    deficit = 0
    for gain, spend in zip(gas, cost):
        balance += gain - spend
        if balance < deficit:
            deficit = balance
    return -deficit


def gas_greedy(gas, cost):
    """C++ 贪心结构的等价镜像，用于验证「返回最小可行起点」这一约定。"""
    n = len(gas)
    if n == 0:
        return None
    total = 0
    tank = 0
    start = 0
    for index in range(n):
        net = gas[index] - cost[index]
        total += net
        tank += net
        if tank < 0:
            start = index + 1
            tank = 0
    if total < 0 or start >= n:
        return None
    return start


# ---------------------------------------------------------------------------
# 模糊对拍
# ---------------------------------------------------------------------------

def fuzz():
    rng = random.Random(192192)
    failures = 0

    for _ in range(240):
        n = rng.randint(0, 9)
        prices = [rng.randint(-6, 12) for _ in range(n)]
        k = rng.randint(0, 4)
        fee = rng.randint(0, 3)
        one, unlimited, at_most_k, cooldown, fee_profit = stock_oracle(prices, k, fee)
        if one < 0 or unlimited < 0 or at_most_k < 0:
            failures += 1
        if one > unlimited or at_most_k > unlimited:
            failures += 1
        if cooldown > unlimited or fee_profit > unlimited:
            failures += 1
        if at_most_k > best_stock(prices, k + 1, 1, 0):
            failures += 1
        if unlimited != sum(max(0, prices[i] - prices[i - 1])
                            for i in range(1, n)):
            failures += 1
        if n >= 2 and best_stock(prices, 1, 1, 0) != max(
                [0] + [prices[sell] - prices[buy]
                       for buy in range(n) for sell in range(buy + 1, n)]):
            failures += 1

    for _ in range(240):
        n = rng.randint(0, 12)
        data = [rng.randint(-2, 2) for _ in range(n)]
        has_majority, value, third = majority_oracle(data)
        if majority_vote(data) != (has_majority, value, third):
            failures += 1
        counts = Counter(data)
        # 主要不变量：严格过半 / 严格过三分之一。
        if has_majority and counts[value] * 2 <= n:
            failures += 1
        if not has_majority and any(c * 2 > n for c in counts.values()):
            failures += 1
        expected = sorted(v for v, c in counts.items() if c * 3 > n)
        if third != expected:
            failures += 1
        if len(third) > 2 or third != sorted(third):
            failures += 1
        if has_majority and value not in third:
            failures += 1

    for _ in range(240):
        n = rng.randint(0, 8)
        gas = [rng.randint(-2, 7) for _ in range(n)]
        cost = [rng.randint(0, 7) for _ in range(n)]
        valid = gas_valid_starts(gas, cost)
        if valid and valid[0] != min(valid):
            failures += 1
        greedy = gas_greedy(gas, cost)
        expected_start = min(valid) if valid else None
        if greedy != expected_start:
            failures += 1
        fuel = gas_min_fuel(gas, cost)
        if fuel < 0:
            failures += 1
        # 用 fuel 从 0 号站出发必须能走完；少 1 升则不行（fuel > 0 时）。
        tank = fuel
        reachable = True
        for index in range(n):
            tank += gas[index] - cost[index]
            if tank < 0:
                reachable = False
                break
        if n > 0 and not reachable:
            failures += 1
        if fuel > 0:
            tank = fuel - 1
            reachable = True
            for index in range(n):
                tank += gas[index] - cost[index]
                if tank < 0:
                    reachable = False
                    break
            if reachable:
                failures += 1

    return failures


# ---------------------------------------------------------------------------
# 向量
# ---------------------------------------------------------------------------

STOCK_CASES = [
    ("classic", [7, 1, 5, 3, 6, 4], 2, 0),
    ("increasing", [1, 2, 3, 4, 5], 3, 0),
    ("decreasing", [7, 6, 4, 3, 1], 2, 0),
    ("single", [5], 1, 0),
    ("two", [1, 5], 1, 0),
    ("two-down", [5, 1], 1, 0),
    ("cooldown", [1, 2, 3, 0, 2], 2, 0),
    ("fee", [1, 3, 2, 8, 4, 9], 4, 2),
    ("big-fee", [1, 4, 2, 8, 4, 9], 4, 10),
    ("k-one", [3, 3, 5, 0, 0, 3, 1, 4], 1, 0),
    ("k-zero", [1, 5, 3, 8], 0, 0),
    ("flat", [2, 2, 2, 2], 2, 0),
    ("zeros", [0, 0, 0], 2, 0),
    ("empty", [], 2, 0),
    ("k-large", [1, 2, 3], 9, 0),
    ("wave", [2, -1, 2, -1, 2], 2, 0),
    ("negative", [-3, -1, -5], 1, 0),
    ("fee-tiny", [1, 3, 2, 8], 3, 1),
]

MAJORITY_CASES = [
    ("classic", [1, 2, 1, 1]),
    ("no-majority", [1, 1, 2, 2, 3]),
    ("three", [3, 2, 3]),
    ("single", [1]),
    ("empty", []),
    ("split-seven", [1, 1, 1, 2, 2, 3, 3]),
    ("heavy", [4, 4, 4, 4, 1, 2, 3]),
    ("negative", [-1, -1, -1, 2]),
    ("distinct", [1, 2, 3]),
    ("two-thirds", [1, 1, 2, 2]),
    ("no-third", [5, 5, 6, 6, 7, 7]),
    ("six", [1, 2, 1, 3, 1, 4]),
    ("both-third", [9, 9, 9, 1, 1, 1, 5, 5]),
    ("all-same", [8, 8, 8, 8]),
]

GAS_CASES = [
    ("classic", [1, 2, 3, 4, 5], [3, 4, 5, 1, 2]),
    ("unreachable", [2, 3, 4], [3, 4, 3]),
    ("wrap", [5, 1, 2, 3, 4], [4, 4, 1, 5, 1]),
    ("zeros", [0, 0, 0], [0, 0, 0]),
    ("single", [3], [3]),
    ("single-short", [2], [3]),
    ("prefix", [4, 5, 2, 6, 5, 3], [3, 3, 5, 4, 3, 4]),
    ("middle", [5, 8, 2, 8], [6, 5, 6, 6]),
    ("empty", [], []),
    ("start-zero-cost", [0, 1, 2], [0, 1, 2]),
    ("last", [1, 1, 1, 10], [1, 1, 1, 1]),
    ("negative", [-1, 5, 2], [1, 1, 1]),
]


def emit_array(values):
    return ", ".join(str(value) for value in values)


def main():
    failures = fuzz()
    if failures != 0:
        raise SystemExit(f"fuzz 对拍失败 {failures} 项")

    lines = []
    lines.append("// 由 tools/round192_oracle.py 生成，请勿手改。")
    lines.append("// 真值：股票交易用指数枚举非重叠交易区间；多数元素用字典计数；")
    lines.append("//       加油站用逐起点模拟 + 前缀亏空。")
    lines.append("// 重新生成：python tools/round192_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round192StockCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Prices[32];")
    lines.append("        unsigned int K;")
    lines.append("        long long Fee;")
    lines.append("        long long One;")
    lines.append("        long long Unlimited;")
    lines.append("        long long AtMostK;")
    lines.append("        long long Cooldown;")
    lines.append("        long long FeeProfit;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round192MajorityCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Data[32];")
    lines.append("        int HasMajority;")
    lines.append("        long long Majority;")
    lines.append("        unsigned int ThirdCount;")
    lines.append("        long long ThirdValues[2];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round192GasCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Gas[16];")
    lines.append("        long long Cost[16];")
    lines.append("        unsigned long long Start;")
    lines.append("        long long MinFuel;")
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round192StockCase Round192StockCases[] = {")
    for name, prices, k, fee in STOCK_CASES:
        if len(prices) > MAX_PRICES:
            raise SystemExit(f"{name} 价格序列过长")
        one, unlimited, at_most_k, cooldown, fee_profit = stock_oracle(prices, k, fee)
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}u, {4}, {5}, {6}, {7}, {8}, {9} }},'.format(
                name, len(prices), emit_array(prices), k, fee,
                one, unlimited, at_most_k, cooldown, fee_profit))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round192MajorityCase Round192MajorityCases[] = {")
    for name, data in MAJORITY_CASES:
        if len(data) > MAX_MAJORITY:
            raise SystemExit(f"{name} 序列过长")
        has_majority, value, third = majority_oracle(data)
        first = third[0] if len(third) >= 1 else 0
        second = third[1] if len(third) >= 2 else 0
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}, {4}, {5}u, {{ {6}, {7} }} }},'.format(
                name, len(data), emit_array(data), 1 if has_majority else 0,
                value, len(third), first, second))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round192GasCase Round192GasCases[] = {")
    for name, gas, cost in GAS_CASES:
        if len(gas) != len(cost):
            raise SystemExit(f"{name} 输入长度不一致")
        if len(gas) > MAX_GAS:
            raise SystemExit(f"{name} 站数过多")
        starts = gas_valid_starts(gas, cost)
        if starts:
            start_text = f"{min(starts)}ull"
        else:
            start_text = "18446744073709551615ull"
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {{ {3} }}, {4}, {5} }},'.format(
                name, len(gas), emit_array(gas), emit_array(cost),
                start_text, gas_min_fuel(gas, cost)))
    lines.append("    };")
    lines.append("}")
    lines.append("")

    with open("tests/Round192Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("fuzz: 0 失败")
    print("已生成 tests/Round192Vectors.h")


if __name__ == "__main__":
    main()
