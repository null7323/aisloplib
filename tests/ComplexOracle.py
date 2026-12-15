#!/usr/bin/env python3
"""用 Python 标准库 cmath 生成复数反三角/双曲函数的真值表。

输出 tests/ComplexVectors.h：
    struct ComplexCase { double real; double imag; const char* op; double expectedReal; double expectedImag; };
"""
import cmath
import math
from pathlib import Path

INPUTS = [
    (0.0, 0.0),
    (1.0, 0.0),
    (-1.0, 0.0),
    (0.5, 0.5),
    (-0.5, 0.5),
    (2.0, 0.0),
    (-2.0, 0.0),
    (0.0, 1.0),
    (0.0, -1.0),
    (1.5, -2.5),
    (-3.0, 4.0),
]

OPERATIONS = ["asin", "acos", "atan", "sinh", "cosh", "tanh"]


def apply(op, value):
    return getattr(cmath, op)(value)


def main():
    rows = []
    skipped = 0
    for real, imag in INPUTS:
        value = complex(real, imag)
        for op in OPERATIONS:
            try:
                result = apply(op, value)
            except ValueError:
                # atan 在 z = ±i 处有极点，cmath 直接报域错误；真值不参与比较
                skipped += 1
                continue
            rows.append((real, imag, op, result.real, result.imag))

    lines = []
    lines.append("// 由 tests/ComplexOracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 3.13 标准库 cmath。")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct ComplexCase")
    lines.append("    {")
    lines.append("        double real;")
    lines.append("        double imag;")
    lines.append("        const char* op;")
    lines.append("        double expectedReal;")
    lines.append("        double expectedImag;")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr ComplexCase ComplexCases[] = {")
    for real, imag, op, expected_real, expected_imag in rows:
        lines.append('    { %.17g, %.17g, "%s", %.17g, %.17g },' % (
            real, imag, op, expected_real, expected_imag))
    lines.append("    };")
    lines.append("")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    output = Path(__file__).with_name("ComplexVectors.h")
    output.write_text("\n".join(lines), encoding="utf-8")
    print("complex vectors: %d cases -> %s" % (len(rows), output.name))


if __name__ == "__main__":
    main()
