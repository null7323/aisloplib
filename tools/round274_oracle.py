#!/usr/bin/env python3
"""第 274 轮向量生成器。

1. 多项式：Python 逐项求值（Horner）与批量点求值；
2. 有序矩阵：排序后暴力查找 / 展平取第 k 小 / 负数计数。

生成 tests/Round274Vectors.h。
"""

import os
import random


def fmt_double(value):
    text = f"{value:.17g}"
    if "." not in text and "e" not in text and "E" not in text:
        text += ".0"
    return text


def c_int_array(values, pad_to):
    items = [str(int(v)) for v in values]
    items += ["0"] * (pad_to - len(values))
    return "{ " + ", ".join(items) + " }"


def c_double_array(values, pad_to):
    items = [fmt_double(v) for v in values]
    items += ["0.0"] * (pad_to - len(values))
    return "{ " + ", ".join(items) + " }"


def evaluate(coeffs, x):
    result = 0.0
    for value in reversed(coeffs):
        result = result * x + value
    return result


def write_vectors(path):
    rng = random.Random(20261207)

    poly_cases = [
        ("linear", [1.0, 2.0], 3.0),
        ("quadratic", [1.0, 2.0, 3.0], 2.0),
        ("cubic", [-1.0, 0.5, -2.0, 4.0], -1.5),
        ("degree7", [1.0, -1.0, 0.5, 2.0, -3.0, 0.25, 4.0, -0.5], 1.25),
        ("constant", [7.0], -3.0),
        ("zero", [0.0, 0.0, 0.0], 5.0),
        ("degree15", [rng.uniform(-2.0, 2.0) for _ in range(16)], 0.75),
    ]
    batch_cases = [
        ("sym", [1.0, 2.0, 3.0], [-2.0, -0.5, 0.5, 2.0]),
        ("degree9", [rng.uniform(-1.5, 1.5) for _ in range(10)],
         [rng.uniform(-2.0, 2.0) for _ in range(4)]),
        ("constant", [-4.0], [0.0, 1.0, 2.0, 3.0]),
    ]

    def ascending_matrix(rows, cols):
        base_row = sorted(rng.randint(-10, 10) for _ in range(rows))
        base_col = sorted(rng.randint(-10, 10) for _ in range(cols))
        return [base_row[i] + base_col[j] for i in range(rows) for j in range(cols)]

    search_cases = []
    for name, rows, cols in [("square", 4, 4), ("wide", 3, 5), ("tall", 5, 3)]:
        matrix = ascending_matrix(rows, cols)
        target = matrix[rng.randrange(len(matrix))]
        search_cases.append((name, rows, cols, matrix, target))
    matrix = ascending_matrix(4, 4)
    search_cases.append(("missing", 4, 4, matrix, 999))

    negative_cases = []
    for name, rows, cols in [("square", 4, 4), ("wide", 3, 5), ("tall", 5, 3)]:
        base_row = sorted([rng.randint(0, 10) for _ in range(rows)], reverse=True)
        base_col = sorted([rng.randint(0, 10) for _ in range(cols)], reverse=True)
        matrix = [-(base_row[i] + base_col[j]) for i in range(rows) for j in range(cols)]
        negative_cases.append((name, rows, cols, matrix))

    lines = []
    lines.append("// 由 tools/round274_oracle.py 生成，请勿手改。\n")
    lines.append("// 真值：Python 逐项求值 / 排序暴力。\n")
    lines.append("// 重新生成：python tools/round274_oracle.py\n")
    lines.append("#pragma once\n\n")
    lines.append("namespace ASL::Test\n{\n")
    lines.append("    struct Round274PolyCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        double Coeff[16];\n        double X;\n        double Expected;\n    };\n\n")
    lines.append("    struct Round274Poly4Case final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Count;\n")
    lines.append("        double Coeff[16];\n        double X[4];\n        double Expected[4];\n    };\n\n")
    lines.append("    struct Round274SearchCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Rows;\n        unsigned int Cols;\n")
    lines.append("        int Matrix[64];\n        int Target;\n        int ExpectedFound;\n")
    lines.append("        unsigned int K;\n        int ExpectedKth;\n    };\n\n")
    lines.append("    struct Round274NegativeCase final\n    {\n")
    lines.append("        const char* Name;\n        unsigned int Rows;\n        unsigned int Cols;\n")
    lines.append("        int Matrix[64];\n        long long Expected;\n    };\n\n")

    lines.append("    inline constexpr Round274PolyCase Round274PolyCases[] = {\n")
    for name, coeffs, x in poly_cases:
        lines.append(f'        {{ "{name}", {len(coeffs)}u, '
                     f'{c_double_array(coeffs, 16)}, {fmt_double(x)}, '
                     f'{fmt_double(evaluate(coeffs, x))} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round274Poly4Case Round274Poly4Cases[] = {\n")
    for name, coeffs, xs in batch_cases:
        expected = [evaluate(coeffs, x) for x in xs]
        lines.append(f'        {{ "{name}", {len(coeffs)}u, '
                     f'{c_double_array(coeffs, 16)}, '
                     f'{c_double_array(xs, 4)}, {c_double_array(expected, 4)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round274SearchCase Round274SearchCases[] = {\n")
    for name, rows, cols, matrix, target in search_cases:
        ordered = sorted(matrix)
        k = rng.randint(1, len(matrix))
        lines.append(f'        {{ "{name}", {rows}u, {cols}u, '
                     f'{c_int_array(matrix, 64)}, {target}, '
                     f'{1 if target in matrix else 0}, {k}u, {ordered[k - 1]} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round274NegativeCase Round274NegativeCases[] = {\n")
    for name, rows, cols, matrix in negative_cases:
        count = sum(1 for v in matrix if v < 0)
        lines.append(f'        {{ "{name}", {rows}u, {cols}u, '
                     f'{c_int_array(matrix, 64)}, {count} }},\n')
    lines.append("    };\n")
    lines.append("}  // namespace ASL::Test\n")

    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(lines))


if __name__ == "__main__":
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    target = os.path.join(root, "tests", "Round274Vectors.h")
    write_vectors(target)
    print("generated", target)
