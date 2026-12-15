#!/usr/bin/env python3
"""第 272 轮向量生成器。

1. 表达式：Python eval 独立求值（^ 先替换为 **，语义与 C++ 编译器一致）；
2. 数组扫描四题：最短无序子数组 / 最多分块 / 拼车 / 最少加油。

生成 tests/Round272Vectors.h。
"""

import heapq
import math
import os
import random


def fmt_double(value):
    return f"{value:.17g}"


def c_int_array(values, pad_to):
    items = [str(int(v)) for v in values]
    items += ["0"] * (pad_to - len(values))
    return "{ " + ", ".join(items) + " }"


def c_float_array(values, pad_to):
    items = []
    for v in values:
        text = f"{v:.17g}"
        if "." not in text and "e" not in text and "E" not in text:
            text += ".0"
        items.append(text)
    items += ["0.0"] * (pad_to - len(values))
    return "{ " + ", ".join(items) + " }"


# ---------------------------------------------------------------- 表达式

def eval_expression(text, x, y, z):
    python_text = text.replace("^", "**")
    return float(eval(python_text, {"__builtins__": {}}, {"x": x, "y": y, "z": z}))


# ---------------------------------------------------------------- 数组题

def shortest_unsorted(values):
    ordered = sorted(values)
    begin = 0
    while begin < len(values) and values[begin] == ordered[begin]:
        begin += 1
    if begin == len(values):
        return 0
    end = len(values)
    while end > begin and values[end - 1] == ordered[end - 1]:
        end -= 1
    return end - begin


def max_chunks(permutation):
    maximum = -1
    chunks = 0
    for i, value in enumerate(permutation):
        maximum = max(maximum, value)
        if maximum == i:
            chunks += 1
    return chunks


def car_pooling(trips, capacity):
    events = []
    for passengers, start, end in trips:
        if passengers <= 0 or start >= end:
            continue
        events.append((start, passengers))
        events.append((end, -passengers))
    events.sort(key=lambda item: (item[0], item[1]))
    current = 0
    for _, delta in events:
        current += delta
        if current > capacity:
            return 0
    return 1


def min_refuel(stations, start_fuel, target):
    if target <= 0:
        return 0
    if start_fuel < 0:
        return -1
    valid = sorted(
        [(pos, fuel) for pos, fuel in stations if 0 <= pos <= target and fuel > 0],
        key=lambda item: (item[0], -item[1]))
    reachable = []
    fuel = start_fuel
    index = 0
    stops = 0
    while fuel < target:
        while index < len(valid) and valid[index][0] <= fuel:
            heapq.heappush(reachable, -valid[index][1])
            index += 1
        if not reachable:
            return -1
        fuel += -heapq.heappop(reachable)
        stops += 1
    return stops


def write_vectors(path):
    rng = random.Random(20261205)

    expressions = [
        ("precedence", "1+2*3"),
        ("paren", "(1+2)*3"),
        ("unary-power", "-2^2"),
        ("power-right", "2^3^2"),
        ("vars", "x*y+z"),
        ("double-negative", "x - -y"),
        ("division", "x / (y + z)"),
        ("mixed", "x*(1+2)^2 - -y/z"),
        ("decimal", "0.5*x + 2.25"),
        ("nested", "((x+y)*(x-y))/(z+1)"),
        ("negative-exponent", "2^-2"),
        ("unary-var-power", "-x^2"),
        ("long-chain", "1+2*3-4/2+5^2"),
        ("redundant-parens", "(((x)))"),
    ]
    x_value = 2.5
    y_value = -1.25
    z_value = 3.0

    unsorted_cases = [
        ("classic", [2, 6, 4, 8, 10, 9, 15]),
        ("sorted", [1, 2, 3, 4]),
        ("reverse", [3, 2, 1]),
        ("single", [7]),
        ("duplicates", [1, 3, 2, 2, 2]),
        ("tail", [1, 2, 3, 5, 4]),
        ("head", [2, 1, 3, 4]),
        ("empty", []),
    ]
    random_values = [rng.randint(-5, 5) for _ in range(9)]
    unsorted_cases.append(("random", random_values))

    chunks_cases = [
        ("reverse", [4, 3, 2, 1, 0]),
        ("almost", [1, 0, 2, 3]),
        ("identity", [0, 1, 2, 3]),
        ("three", [2, 0, 1]),
        ("single", [0]),
        ("empty", []),
    ]
    random_permutation = list(range(7))
    rng.shuffle(random_permutation)
    chunks_cases.append(("random", random_permutation))

    car_cases = [
        ("classic-over", [(2, 1, 5), (3, 3, 7)], 4),
        ("classic-fit", [(2, 1, 5), (3, 3, 7)], 5),
        ("handoff", [(2, 1, 3), (2, 3, 5)], 2),
        ("overlap", [(1, 0, 2), (1, 1, 3), (1, 2, 4)], 2),
        ("empty", [], 10),
        ("zero-capacity", [(1, 0, 1)], 0),
    ]
    random_trips = []
    for _ in range(6):
        start = rng.randint(0, 8)
        end = start + rng.randint(1, 4)
        random_trips.append((rng.randint(1, 3), start, end))
    car_cases.append(("random", random_trips, rng.randint(2, 6)))

    refuel_cases = [
        ("classic", [(10, 60), (20, 30), (30, 30), (60, 40)], 10, 100),
        ("impossible", [(10, 60)], 10, 100),
        ("no-need", [(10, 60)], 100, 100),
        ("zero-target", [(10, 60)], 10, 0),
        ("single", [(10, 90)], 10, 100),
        ("behind", [(5, 100)], 10, 20),
        ("empty", [], 10, 20),
    ]
    random_stations = []
    for _ in range(7):
        random_stations.append((rng.randint(0, 40), rng.randint(1, 20)))
    refuel_cases.append(("random", random_stations, rng.randint(5, 20), rng.randint(20, 60)))

    lines = []
    lines.append("// 由 tools/round272_oracle.py 生成，请勿手改。\n")
    lines.append("// 真值：Python eval（表达式）+ 独立数组扫描实现。\n")
    lines.append("// 重新生成：python tools/round272_oracle.py\n")
    lines.append("#pragma once\n\n")
    lines.append("namespace ASL::Test\n{\n")

    lines.append("    struct Round272ExpressionCase final\n    {\n")
    lines.append("        const char* Name;\n        const char* Text;\n")
    lines.append("        double X;\n        double Y;\n        double Z;\n        double Expected;\n    };\n\n")
    lines.append("    struct Round272UnsortedCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Values[32];\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round272ChunksCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Values[32];\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round272CarCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Trips[48];\n        int Capacity;\n        int Expected;\n    };\n\n")
    lines.append("    struct Round272RefuelCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Stations[32];\n        int StartFuel;\n        int Target;\n")
    lines.append("        long long Expected;\n    };\n\n")

    lines.append("    inline constexpr Round272ExpressionCase Round272ExpressionCases[] = {\n")
    for name, text in expressions:
        expected = eval_expression(text, x_value, y_value, z_value)
        lines.append(f'        {{ "{name}", "{text}", {fmt_double(x_value)}, '
                     f'{fmt_double(y_value)}, {fmt_double(z_value)}, '
                     f'{fmt_double(expected)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round272UnsortedCase Round272UnsortedCases[] = {\n")
    for name, values in unsorted_cases:
        lines.append(f'        {{ "{name}", {len(values)}u, '
                     f'{c_int_array(values, 32)}, {shortest_unsorted(values)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round272ChunksCase Round272ChunksCases[] = {\n")
    for name, values in chunks_cases:
        lines.append(f'        {{ "{name}", {len(values)}u, '
                     f'{c_int_array(values, 32)}, {max_chunks(values)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round272CarCase Round272CarCases[] = {\n")
    for name, trips, capacity in car_cases:
        flat = [v for trip in trips for v in trip]
        lines.append(f'        {{ "{name}", {len(trips)}u, '
                     f'{c_int_array(flat, 48)}, {capacity}, '
                     f'{car_pooling(trips, capacity)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round272RefuelCase Round272RefuelCases[] = {\n")
    for name, stations, start_fuel, target in refuel_cases:
        flat = [v for station in stations for v in station]
        lines.append(f'        {{ "{name}", {len(stations)}u, '
                     f'{c_int_array(flat, 32)}, {start_fuel}, {target}, '
                     f'{min_refuel(stations, start_fuel, target)} }},\n')
    lines.append("    };\n")
    lines.append("}  // namespace ASL::Test\n")

    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(lines))


if __name__ == "__main__":
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    target = os.path.join(root, "tests", "Round272Vectors.h")
    write_vectors(target)
    print("generated", target)
