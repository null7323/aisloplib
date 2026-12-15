#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 265 轮 oracle：C 风格预处理器。

真值来源
--------
每个用例的期望输出由语义逐行手工推导（宏展开、条件分支、注释/字符串保护、
行续接、#include 内容），并在注释中写明关键推导；生成器只负责把源码与
期望转义成 C++ 字符串字面量，不对结果做任何再加工。

生成 tests/Round265Vectors.h，运行方式：
    python tools/round265_oracle.py
"""

from __future__ import annotations

import json

# (名字, 源码, 期望输出, 是否应成功)
CASES = [
    ("object",
     "#define N 42\nvalue = N;",
     "value = 42;\n", 1),
    ("nested-object",
     "#define A B\n#define B 7\nx A",
     "x 7\n", 1),
    ("function",
     "#define ADD(a,b) a+b\nsum = ADD(1,2);",
     "sum = 1+2;\n", 1),
    ("nested-call",
     "#define INC(x) (x+1)\n#define TWICE(x) INC(INC(x))\nTWICE(3)",
     "((3+1)+1)\n", 1),
    ("paren-args",
     "#define P(x,y) x-y\nP((1,2),3)",
     "(1,2)-3\n", 1),
    ("no-expand-literals",
     "#define X 9\ns = \"X\"; // X\n/* X */ X\nc = 'X';",
     "s = \"X\"; // X\n/* X */ 9\nc = 'X';\n", 1),
    ("ifdef",
     "#define F 1\n#ifdef F\nyes\n#else\nno\n#endif",
     "yes\n", 1),
    ("ifndef",
     "#ifndef F\nfirst\n#endif\n#define F 1\n#ifndef F\nsecond\n#endif",
     "first\n", 1),
    ("elif",
     "#define F 1\n#ifdef NOPE\na\n#elif defined(F)\nb\n#else\nc\n#endif",
     "b\n", 1),
    ("expr",
     "#define A 1\n#if defined(A) && !defined(B) && (1 || 0)\nok\n#endif",
     "ok\n", 1),
    ("defined-space",
     "#define A\n#if defined A\nok\n#endif",
     "ok\n", 1),
    ("undef",
     "#define X 1\nX\n#undef X\nX",
     "1\nX\n", 1),
    ("line-continuation",
     "#define LONG(a) a + \\\na\nLONG(2)",
     "2 + 2\n", 1),
    ("empty-body",
     "#define E\nx E y",
     "x  y\n", 1),
    ("include-define",
     "#include \"inc.h\"\nX",
     "5\n", 1),
    ("include-body",
     "#include \"body.h\"\nY",
     "from include\n3\n", 1),
    ("dead-branch-define",
     "#if 0\n#define HIDDEN 1\n#endif\nHIDDEN",
     "HIDDEN\n", 1),
    ("nested-condition",
     "#if 1\n#ifdef NOPE\na\n#else\nb\n#endif\n#endif",
     "b\n", 1),
    ("empty-source",
     "",
     "", 1),
    ("unknown-directive",
     "#foo bar\nx",
     "", 0),
    ("unterminated-if",
     "#if 1\nx",
     "", 0),
    ("arg-count",
     "#define ADD(a,b) a+b\nADD(1)",
     "", 0),
    ("recursive",
     "#define A A\nA",
     "", 0),
    ("missing-include",
     "#include \"nope.h\"\nx",
     "", 0),
    ("undef-missing-name",
     "#undef",
     "", 0),
]


def main():
    lines = []
    lines.append("// 由 tools/round265_oracle.py 生成，请勿手改。")
    lines.append("// 真值：逐用例手工推导预处理器输出（宏/条件/注释/续行/包含）。")
    lines.append("// 重新生成：python tools/round265_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round265Case final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Source;")
    lines.append("        const char* Expected;")
    lines.append("        int ExpectOk;")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Round265Case Round265Cases[] = {")
    for name, source, expected, ok in CASES:
        lines.append('        {{ {0}, {1}, {2}, {3} }},'.format(
            json.dumps(name), json.dumps(source), json.dumps(expected), ok))
    lines.append("    };")
    lines.append("}")
    lines.append("")
    with open("tests/Round265Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("已生成 tests/Round265Vectors.h")


if __name__ == "__main__":
    main()
