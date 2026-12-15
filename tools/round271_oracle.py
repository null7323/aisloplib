#!/usr/bin/env python3
"""第 271 轮向量生成器。

覆盖四类真值，全部用 Python 独立重算（不复用 C++ 实现）：

1. 区间扫描四题：会议室 / 被覆盖区间 / 区间交集 / 视频拼接；
2. 一维卷积（标量语义，零填充、中心 size/2）；
3. 二维直接卷积与可分离卷积（可分离按横+纵两趟重算）；
4. 盒式模糊（按窗口裁边取平均）。

生成 tests/Round271Vectors.h。
"""

import os
import random

MAX_INTERVALS = 16          # 每个用例最多 16 个区间（32 个 int）
MAX_CONV = 32               # 卷积用例最多 32 个样本


def fmt_float(value):
    if abs(value) < 1e-12:
        return "0.0f"
    text = f"{value:.8g}"
    if "." not in text and "e" not in text and "E" not in text:
        text += ".0"
    return text + "f"


def fmt_int(value):
    return str(int(value))


def c_array(values, formatter, width, pad_to):
    items = [formatter(v) for v in values]
    items += ["0"] * (pad_to - len(values)) if formatter is fmt_int else ["0.0f"] * (pad_to - len(values))
    return "{ " + ", ".join(items) + " }"


# ---------------------------------------------------------------- 区间题真值

def min_meeting_rooms(intervals):
    events = []
    for start, end in intervals:
        if start > end:
            continue
        events.append((start, 1))
        events.append((end, -1))
    events.sort(key=lambda item: (item[0], item[1]))
    active = peak = 0
    for _, delta in events:
        active += delta
        peak = max(peak, active)
    return peak


def remove_covered(intervals):
    valid = [(s, e) for s, e in intervals if s <= e]
    valid.sort(key=lambda item: (item[0], -item[1]))
    remaining = 0
    max_end = None
    for _, end in valid:
        if max_end is None or end > max_end:
            remaining += 1
            max_end = end
    return remaining


def interval_intersections(first, second):
    i = j = 0
    result = []
    while i < len(first) and j < len(second):
        a = first[i]
        b = second[j]
        start = max(a[0], b[0])
        end = min(a[1], b[1])
        if start <= end:
            result.append((start, end))
        if a[1] < b[1]:
            i += 1
        elif a[1] > b[1]:
            j += 1
        else:
            i += 1
            j += 1
    return result


def video_stitching(clips, time):
    if time <= 0:
        return 0
    valid = sorted([(s, e) for s, e in clips if s <= e], key=lambda item: (item[0], -item[1]))
    current = 0
    index = 0
    used = 0
    while current < time:
        farthest = current
        while index < len(valid) and valid[index][0] <= current:
            farthest = max(farthest, valid[index][1])
            index += 1
        if farthest == current:
            return -1
        current = farthest
        used += 1
    return used


# ---------------------------------------------------------------- 卷积真值

def conv1d(values, kernel):
    center = len(kernel) // 2
    result = []
    for i in range(len(values)):
        total = 0.0
        for k, weight in enumerate(kernel):
            index = i + k - center
            if 0 <= index < len(values):
                total += values[index] * weight
        result.append(total)
    return result


def conv2d(values, width, height, kernel, kernel_width, kernel_height):
    center_x = kernel_width // 2
    center_y = kernel_height // 2
    result = [0.0] * (width * height)
    for y in range(height):
        for x in range(width):
            total = 0.0
            for ky in range(kernel_height):
                sy = y + ky - center_y
                if not (0 <= sy < height):
                    continue
                for kx in range(kernel_width):
                    sx = x + kx - center_x
                    if 0 <= sx < width:
                        total += values[sy * width + sx] * kernel[ky * kernel_width + kx]
            result[y * width + x] = total
    return result


def separable(values, width, height, row_kernel, column_kernel):
    horizontal = [0.0] * (width * height)
    for y in range(height):
        row = conv1d(values[y * width:(y + 1) * width], row_kernel)
        horizontal[y * width:(y + 1) * width] = row
    center_y = len(column_kernel) // 2
    result = [0.0] * (width * height)
    for y in range(height):
        for x in range(width):
            total = 0.0
            for t, weight in enumerate(column_kernel):
                sy = y + t - center_y
                if 0 <= sy < height:
                    total += horizontal[sy * width + x] * weight
            result[y * width + x] = total
    return result


def box_blur(values, width, height, radius):
    result = []
    for y in range(height):
        for x in range(width):
            top = max(0, y - radius)
            bottom = min(height - 1, y + radius)
            left = max(0, x - radius)
            right = min(width - 1, x + radius)
            total = 0.0
            for sy in range(top, bottom + 1):
                for sx in range(left, right + 1):
                    total += values[sy * width + sx]
            area = (bottom - top + 1) * (right - left + 1)
            result.append(total / area)
    return result


# ---------------------------------------------------------------- 向量输出

def interval_case(name, intervals, expected):
    flat = []
    for start, end in intervals:
        flat.extend([start, end])
    if len(flat) > MAX_INTERVALS * 2:
        raise ValueError(name)
    return (f'        {{ "{name}", {len(intervals)}u, '
            f'{c_array(flat, fmt_int, 0, MAX_INTERVALS * 2)}, {expected} }},\n')


def write_vectors(path):
    rng = random.Random(20261204)

    meeting_cases = [
        ("classic", [(0, 30), (5, 10), (15, 20)]),
        ("single", [(7, 10)]),
        ("touching", [(1, 2), (2, 3), (3, 4)]),
        ("nested", [(1, 10), (2, 3), (4, 5)]),
        ("duplicates", [(5, 8), (5, 8), (5, 8)]),
        ("disjoint", [(1, 2), (4, 5), (7, 8)]),
        ("invalid-skip", [(3, 2), (1, 5)]),
        ("empty", []),
    ]
    covered_cases = [
        ("classic", [(1, 4), (3, 6), (2, 8)]),
        ("contained", [(1, 4), (2, 3)]),
        ("equal", [(1, 2), (1, 2)]),
        ("chain", [(1, 4), (2, 8), (3, 6)]),
        ("none", [(1, 2), (3, 4), (5, 6)]),
        ("invalid-skip", [(5, 4), (1, 2)]),
        ("empty", []),
    ]
    video_cases = [
        ("classic", [(0, 2), (4, 6), (8, 10)], 10),
        ("gap", [(0, 1), (1, 2)], 5),
        ("two", [(0, 4), (2, 8)], 5),
        ("zero-time", [(0, 2)], 0),
        ("exact", [(0, 5)], 5),
        ("negative-start", [(-2, 3), (3, 6)], 5),
        ("impossible", [(1, 3)], 2),
        ("empty", [], 5),
    ]
    intersection_cases = [
        ("classic", [(0, 2), (5, 10)], [(1, 5), (8, 12)]),
        ("nested", [(1, 3), (5, 9)], [(2, 4), (6, 8)]),
        ("touching", [(1, 2)], [(2, 3)]),
        ("disjoint", [(1, 2)], [(5, 6)]),
        ("multi", [(0, 5), (10, 15)], [(2, 3), (3, 4), (12, 20)]),
        ("empty-first", [], [(1, 2)]),
        ("empty-second", [(1, 2)], []),
    ]

    conv1d_cases = [
        ("smooth", [1, 2, 3, 4, 5, 6, 7, 8], [1, 2, 1]),
        ("even-kernel", [1, 2, 3, 4, 5], [0.5, 0.5]),
        ("scale", [2, -1, 4, 0.5], [2]),
        ("single-input", [3], [1, 2, 3]),
        ("negative", [-1, 2, -3, 4], [-1, 0, 1]),
        ("empty", [], [1, 1]),
    ]
    conv2d_cases = [
        ("sum3", 3, 3, [1, 2, 3, 4, 5, 6, 7, 8, 9], 3, 3, [1] * 9),
        ("laplace", 4, 3, [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], 3, 3,
         [0, 1, 0, 1, -4, 1, 0, 1, 0]),
        ("1x1", 2, 2, [1, 2, 3, 4], 1, 1, [3]),
        ("row-kernel", 4, 2, [1, 2, 3, 4, 5, 6, 7, 8], 3, 1, [1, 2, 1]),
    ]
    separable_cases = [
        ("gauss3", 4, 3, [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], [1, 2, 1], [1, 0, -1]),
        ("even", 3, 3, [1, 0, -1, 2, 0, -2, 1, 0, -1], [0.5, 0.5], [1, -1]),
        ("identity", 3, 2, [1, 2, 3, 4, 5, 6], [1], [1]),
    ]
    box_cases = [
        ("radius1", 4, 4, [float(i) for i in range(16)], 1),
        ("radius0", 3, 3, [1, 2, 3, 4, 5, 6, 7, 8, 9], 0),
        ("radius-large", 3, 2, [1, 2, 3, 4, 5, 6], 5),
    ]

    # 随机补一条混合用例，扩大覆盖面（固定种子，结果可复现）。
    random_intervals = []
    for _ in range(rng.randint(3, 7)):
        start = rng.randint(-3, 10)
        end = start + rng.randint(0, 6)
        random_intervals.append((start, end))
    meeting_cases.append(("random", random_intervals))
    covered_cases.append(("random", random_intervals))
    video_cases.append(("random", random_intervals, 8))

    lines = []
    lines.append("// 由 tools/round271_oracle.py 生成，请勿手改。\n")
    lines.append("// 真值：Python 独立实现的区间扫描 / 卷积 / 盒式模糊。\n")
    lines.append("// 重新生成：python tools/round271_oracle.py\n")
    lines.append("#pragma once\n\n")
    lines.append("namespace ASL::Test\n{\n")

    lines.append("    struct Round271MeetingCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Intervals[32];\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round271CoveredCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Intervals[32];\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round271VideoCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        int Clips[32];\n        int Time;\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round271IntersectionCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int FirstCount;\n        int First[32];\n")
    lines.append("        unsigned int SecondCount;\n        int Second[32];\n")
    lines.append("        unsigned int ExpectedCount;\n        int Expected[32];\n    };\n\n")
    lines.append("    struct Round271Conv1DCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n        unsigned int KernelSize;\n")
    lines.append("        float Input[16];\n        float Kernel[8];\n        float Expected[16];\n    };\n\n")
    lines.append("    struct Round271Conv2DCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Width;\n        unsigned int Height;\n")
    lines.append("        unsigned int KernelWidth;\n        unsigned int KernelHeight;\n")
    lines.append("        float Input[32];\n        float Kernel[16];\n        float Expected[32];\n    };\n\n")
    lines.append("    struct Round271SeparableCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Width;\n        unsigned int Height;\n")
    lines.append("        unsigned int RowSize;\n        unsigned int ColumnSize;\n")
    lines.append("        float Input[32];\n        float RowKernel[8];\n        float ColumnKernel[8];\n")
    lines.append("        float Expected[32];\n    };\n\n")
    lines.append("    struct Round271BoxCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Width;\n        unsigned int Height;\n")
    lines.append("        unsigned int Radius;\n        float Input[32];\n        float Expected[32];\n    };\n\n")

    lines.append("    inline constexpr Round271MeetingCase Round271MeetingCases[] = {\n")
    for name, intervals in meeting_cases:
        lines.append(interval_case(name, intervals, min_meeting_rooms(intervals)))
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271CoveredCase Round271CoveredCases[] = {\n")
    for name, intervals in covered_cases:
        lines.append(interval_case(name, intervals, remove_covered(intervals)))
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271VideoCase Round271VideoCases[] = {\n")
    for name, clips, time in video_cases:
        flat = []
        for start, end in clips:
            flat.extend([start, end])
        lines.append(f'        {{ "{name}", {len(clips)}u, '
                     f'{c_array(flat, fmt_int, 0, 32)}, {time}, '
                     f'{video_stitching(clips, time)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271IntersectionCase Round271IntersectionCases[] = {\n")
    for name, first, second in intersection_cases:
        expected = interval_intersections(first, second)
        first_flat = [v for pair in first for v in pair]
        second_flat = [v for pair in second for v in pair]
        expected_flat = [v for pair in expected for v in pair]
        lines.append(f'        {{ "{name}", {len(first)}u, '
                     f'{c_array(first_flat, fmt_int, 0, 32)}, {len(second)}u, '
                     f'{c_array(second_flat, fmt_int, 0, 32)}, {len(expected)}u, '
                     f'{c_array(expected_flat, fmt_int, 0, 32)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271Conv1DCase Round271Conv1DCases[] = {\n")
    for name, values, kernel in conv1d_cases:
        expected = conv1d(values, kernel)
        lines.append(f'        {{ "{name}", {len(values)}u, {len(kernel)}u, '
                     f'{c_array(values, fmt_float, 0, 16)}, '
                     f'{c_array(kernel, fmt_float, 0, 8)}, '
                     f'{c_array(expected, fmt_float, 0, 16)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271Conv2DCase Round271Conv2DCases[] = {\n")
    for name, width, height, values, kw, kh, kernel in conv2d_cases:
        expected = conv2d(values, width, height, kernel, kw, kh)
        lines.append(f'        {{ "{name}", {width}u, {height}u, {kw}u, {kh}u, '
                     f'{c_array(values, fmt_float, 0, 32)}, '
                     f'{c_array(kernel, fmt_float, 0, 16)}, '
                     f'{c_array(expected, fmt_float, 0, 32)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271SeparableCase Round271SeparableCases[] = {\n")
    for name, width, height, values, row_kernel, column_kernel in separable_cases:
        expected = separable(values, width, height, row_kernel, column_kernel)
        lines.append(f'        {{ "{name}", {width}u, {height}u, {len(row_kernel)}u, '
                     f'{len(column_kernel)}u, '
                     f'{c_array(values, fmt_float, 0, 32)}, '
                     f'{c_array(row_kernel, fmt_float, 0, 8)}, '
                     f'{c_array(column_kernel, fmt_float, 0, 8)}, '
                     f'{c_array(expected, fmt_float, 0, 32)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round271BoxCase Round271BoxCases[] = {\n")
    for name, width, height, values, radius in box_cases:
        expected = box_blur(values, width, height, radius)
        lines.append(f'        {{ "{name}", {width}u, {height}u, {radius}u, '
                     f'{c_array(values, fmt_float, 0, 32)}, '
                     f'{c_array(expected, fmt_float, 0, 32)} }},\n')
    lines.append("    };\n")

    lines.append("}  // namespace ASL::Test\n")

    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(lines))


if __name__ == "__main__":
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    target = os.path.join(root, "tests", "Round271Vectors.h")
    write_vectors(target)
    print("generated", target)
