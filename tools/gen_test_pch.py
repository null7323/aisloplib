#!/usr/bin/env python3
"""从 tests/ASL_Tests.cpp 提取 include 列表，生成 tests/ASL_TestsPch.h。

用法：python tools/gen_test_pch.py
当测试新增头文件包含时运行一次，避免 PCH 与测试 TU 的头文件集合漂移。
"""
import pathlib

root = pathlib.Path(__file__).resolve().parent.parent
source = (root / "tests" / "ASL_Tests.cpp").read_text(encoding="utf-8")
lines = [
    line for line in source.splitlines()
    if line.lstrip().startswith('#include "') and line.rstrip().endswith('.h"')
]
header = (
    "// 自动生成：测试 TU 的预编译头清单（与 ASL_Tests.cpp 的 include 完全一致）。\n"
    "// 目的：把 692 个头文件的解析结果缓存成 PCH，改测试代码时不再重复解析。\n"
    "// 重新生成：python tools/gen_test_pch.py\n"
    "#pragma once\n" + "\n".join(lines) + "\n"
)
(root / "tests" / "ASL_TestsPch.h").write_text(header, encoding="utf-8")
print(f"includes={len(lines)}")
