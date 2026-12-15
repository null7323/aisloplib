#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 267 轮 oracle：BVH 包围盒最近命中。

真值
----
对每条射线暴力遍历所有 AABB（slab 法），取参数 t 最小的命中；t 相同
（1e-5 内）取盒子下标较小者，与 C++ 的并列规则一致。距离是参数 t
（方向不归一化），由文档约定。

生成 tests/Round267Vectors.h，运行方式：
    python tools/round267_oracle.py
"""

from __future__ import annotations

INVALID = 0xFFFFFFFF
MAX_BOXES = 8
MAX_RAYS = 8


def valid(box):
    return all(box[0][axis] <= box[1][axis] for axis in range(3))


def hit_box(box, origin, direction, limit):
    if direction[0] == 0.0 and direction[1] == 0.0 and direction[2] == 0.0:
        return None   # 退化方向由 C++ 判为非法
    near = 0.0
    far = limit
    for axis in range(3):
        if direction[axis] == 0.0:
            if origin[axis] < box[0][axis] or origin[axis] > box[1][axis]:
                return None
            continue
        inverse = 1.0 / direction[axis]
        first = (box[0][axis] - origin[axis]) * inverse
        second = (box[1][axis] - origin[axis]) * inverse
        if first > second:
            first, second = second, first
        near = max(near, first)
        far = min(far, second)
        if near > far:
            return None
    return near


def nearest(boxes, origin, direction, limit):
    best = None
    for index, box in enumerate(boxes):
        t = hit_box(box, origin, direction, limit)
        if t is None:
            continue
        if best is None or t < best[1] - 1e-5 or (abs(t - best[1]) <= 1e-5 and index < best[0]):
            best = (index, t)
    return best


CASES = [
    ("two-x", [
        ((0, 0, 0), (1, 1, 1)),
        ((2, 2, 2), (3, 3, 3)),
    ], [
        ((0.5, 0.5, 0.5), (1, 0, 0)),
        ((-1.0, 0.5, 0.5), (1, 0, 0)),
        ((2.5, 0.5, 0.5), (1, 0, 0)),
        ((0.5, 2.0, 0.5), (0, 1, 0)),
        ((0.5, 0.5, 0.5), (0, 0, 0)),
    ]),
    ("three-overlap", [
        ((0, 0, 0), (2, 1, 1)),
        ((1, 0, 0), (3, 1, 1)),
        ((2, 0, 0), (4, 1, 1)),
    ], [
        ((-1, 0.5, 0.5), (1, 0, 0)),
        ((3.5, 0.5, 0.5), (-1, 0, 0)),
        ((1.5, 0.5, 0.5), (1, 0, 0)),
        ((1.5, 2.0, 0.5), (0, 1, 0)),
    ]),
    ("inside", [
        ((0, 0, 0), (2, 2, 2)),
        ((1, 1, 1), (3, 3, 3)),
    ], [
        ((1.5, 1.5, 1.5), (1, 0, 0)),
        ((2.5, 2.5, 2.5), (0, 0, -1)),
        ((1.5, 1.5, 1.5), (0, 0, 1)),
    ]),
    ("diagonal", [
        ((1, 1, 1), (2, 2, 2)),
        ((3, 3, 3), (4, 4, 4)),
    ], [
        ((0, 0, 0), (1, 1, 1)),
        ((0, 0, 0), (2, 2, 2)),
        ((0, 0, 0), (1, 1, 0)),
        ((-1, 0, 0), (1, 0, 0)),
    ]),
    ("parallel", [
        ((0, 0, 0), (1, 1, 1)),
        ((2, 0, 0), (3, 1, 1)),
    ], [
        ((0.5, 0.5, -1), (0, 0, 1)),
        ((2.5, 0.5, -1), (0, 0, 1)),
        ((-0.5, 0.5, 0), (0, 0, 1)),
        ((0.5, 0.5, 2), (0, 0, 1)),
    ]),
    ("grid8", [
        ((0, 0, 0), (1, 1, 1)),
        ((1, 0, 0), (2, 1, 1)),
        ((2, 0, 0), (3, 1, 1)),
        ((3, 0, 0), (4, 1, 1)),
        ((0, 1, 0), (1, 2, 1)),
        ((1, 1, 0), (2, 2, 1)),
        ((2, 1, 0), (3, 2, 1)),
        ((3, 1, 0), (4, 2, 1)),
    ], [
        ((-1, 0.5, 0.5), (1, 0, 0)),
        ((4, 0.5, 0.5), (-1, 0, 0)),
        ((-1, 1.5, 0.5), (2, 0, 0)),
        ((1.5, -1, 0.5), (0, 1, 0)),
        ((1.5, 1.5, 0.5), (0, 0, 1)),
        ((1.5, 2.5, 0.5), (0, 0, 1)),
    ]),
    ("negative-dir", [
        ((-3, -1, -1), (-2, 0, 0)),
    ], [
        ((0, -0.5, -0.5), (-1, 0, 0)),
        ((0, -0.5, -0.5), (1, 0, 0)),
        ((-2.5, -0.5, -0.5), (-1, 0, 0)),
    ]),
    ("empty", [], []),
    ("invalid-box", [((1, 0, 0), (0, 1, 1))], []),
]


def emit(values):
    return ", ".join(values)


def main():
    lines = []
    lines.append("// 由 tools/round267_oracle.py 生成，请勿手改。")
    lines.append("// 真值：逐盒子 slab 求交 + 最近 t（并列取小下标）。")
    lines.append("// 重新生成：python tools/round267_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round267Box final")
    lines.append("    {")
    lines.append("        float Min[3];")
    lines.append("        float Max[3];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round267Ray final")
    lines.append("    {")
    lines.append("        float Origin[3];")
    lines.append("        float Direction[3];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round267Case final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int BoxCount;")
    lines.append("        Round267Box Boxes[8];")
    lines.append("        int BuildOk;")
    lines.append("        unsigned int RayCount;")
    lines.append("        Round267Ray Rays[8];")
    lines.append("        unsigned int ExpectedIndex[8];")
    lines.append("        float ExpectedDistance[8];")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Round267Case Round267Cases[] = {")
    for name, boxes, rays in CASES:
        build_ok = 1 if boxes and all(valid(box) for box in boxes) else 0
        expected_index = []
        expected_distance = []
        if build_ok:
            for origin, direction in rays:
                hit = nearest(boxes, origin, direction, 1000.0)
                if hit is None:
                    expected_index.append(INVALID)
                    expected_distance.append(0.0)
                else:
                    expected_index.append(hit[0])
                    expected_distance.append(hit[1])
        box_lines = []
        for (minimum, maximum) in boxes:
            box_lines.append('            {{ {{ {0} }}, {{ {1} }} }},'.format(
                emit("%.9g" % value for value in minimum),
                emit("%.9g" % value for value in maximum)))
        padded_boxes = box_lines + ['            { { 0, 0, 0 }, { 0, 0, 0 } },'] * (MAX_BOXES - len(box_lines))
        ray_lines = []
        for origin, direction in rays:
            ray_lines.append('            {{ {{ {0} }}, {{ {1} }} }},'.format(
                emit("%.9g" % value for value in origin),
                emit("%.9g" % value for value in direction)))
        padded_rays = ray_lines + ['            { { 0, 0, 0 }, { 0, 0, 0 } },'] * (MAX_RAYS - len(ray_lines))
        lines.append('        {{ "{0}", {1}u, {{'.format(name, len(boxes)))
        lines.extend(padded_boxes)
        lines.append('        }}, {0}, {1}u, {{'.format(build_ok, len(rays) if build_ok else 0))
        lines.extend(padded_rays)
        lines.append('        }}, {{ {0} }}, {{ {1} }} }},'.format(
            emit(str(value) for value in (expected_index + [INVALID] * (MAX_RAYS - len(expected_index)))),
            emit("%.9g" % value for value in (expected_distance + [0.0] * (MAX_RAYS - len(expected_distance))))))
    lines.append("    };")
    lines.append("}")
    lines.append("")
    with open("tests/Round267Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("已生成 tests/Round267Vectors.h")


if __name__ == "__main__":
    main()
