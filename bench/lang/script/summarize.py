#!/usr/bin/env python3
"""把各语言脚本基准的 RESULT/ERROR 行汇总成 Markdown 对照表。"""
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
RESULTS = HERE / "results"

CASE_ORDER = [
    "for_sum", "while_sum", "fib_rec", "nested_loop", "closure_counter",
    "switch_dispatch", "array_update", "object_update", "string_concat",
]

# (列名, 文件名, 语言列, 模式列)
SOURCES = [
    ("ASL 一般", "asl.tsv", "ASL", "general"),
    ("ASL 优化", "asl.tsv", "ASL", "optimized"),
    ("JavaScript", "javascript.tsv", "JavaScript", "native"),
    ("Python", "python.tsv", "Python", "native"),
    ("Lua", "lua.tsv", "Lua", "native"),
    ("C#", "csharp.tsv", "C#", "native"),
]


def load_tsv(name):
    data = {}
    errors = []
    path = RESULTS / name
    if not path.exists():
        return data, errors
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        parts = line.split("\t")
        if not parts:
            continue
        if parts[0] == "ERROR":
            errors.append(line)
        elif parts[0] == "RESULT" and len(parts) >= 6:
            # RESULT <lang> <mode> <case> <ms> <result>
            key = (parts[1], parts[2], parts[3])
            data[key] = (float(parts[4]), parts[5])
    return data, errors


def main():
    tables = {}
    all_errors = []
    for _, filename, lang, mode in SOURCES:
        if filename not in tables:
            tables[filename] = load_tsv(filename)[0]
    results = {}
    expected = {}
    for _, filename, lang, mode in SOURCES:
        data, errors = load_tsv(filename)
        all_errors.extend(errors)
        for case in CASE_ORDER:
            entry = data.get((lang, mode, case))
            if entry is None:
                continue
            results[(lang, mode, case)] = entry[0]
            expected.setdefault(case, entry[1])
    lines = []
    lines.append("| 用例 | " + " | ".join(col for col, *_ in SOURCES) + " |")
    lines.append("|---|" + "---:|" * len(SOURCES))
    for case in CASE_ORDER:
        cells = []
        for _, _, lang, mode in SOURCES:
            value = results.get((lang, mode, case))
            cells.append(f"{value:.3f} ms" if value is not None else "-")
        lines.append(f"| `{case}` | " + " | ".join(cells) + " |")
    # 以 ASL 优化为基准的各语言倍数
    lines.append("")
    lines.append("相对 ASL 优化的倍率（越大越慢）：")
    lines.append("")
    lines.append("| 用例 | " + " | ".join(col for col, *_ in SOURCES[1:]) + " |")
    lines.append("|---|" + "---:|" * (len(SOURCES) - 1))
    _, _, base_lang, base_mode = SOURCES[1]
    for case in CASE_ORDER:
        base = results.get((base_lang, base_mode, case))
        cells = []
        for _, _, lang, mode in SOURCES[1:]:
            value = results.get((lang, mode, case))
            if base and value is not None and base > 0:
                cells.append(f"{value / base:.2f}x")
            else:
                cells.append("-")
        lines.append(f"| `{case}` | " + " | ".join(cells) + " |")
    text = "\n".join(lines) + "\n"
    if all_errors:
        text += "\n错误行：\n\n" + "\n".join(f"- `{e}`" for e in all_errors) + "\n"
    (RESULTS / "summary.md").write_text(text, encoding="utf-8", newline="\n")
    print(text)
    # 结果一致性检查
    mismatches = []
    for case in CASE_ORDER:
        values = {v[1] for (l, m, c), v in
                  {(lang, mode, case): tables[fn].get((lang, mode, case))
                   for _, fn, lang, mode in SOURCES}.items() if v is not None}
        if len(values) > 1:
            mismatches.append((case, values))
    if mismatches:
        print("结果不一致：", mismatches)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
