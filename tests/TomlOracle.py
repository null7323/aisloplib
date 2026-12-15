#!/usr/bin/env python3
"""用 Python 标准库 tomllib（TOML 1.0 参考实现之一）生成 C++ 真值表。

输出 tests/TomlVectors.h：
    struct TomlCase { const char* document; const char* path; const char* type; const char* value; };

* path 用 '.' 连接，数组下标写成 "[i]"（例如 servers.[0].name）；
* value 的编码按类型区分：
    - string   → UTF-8 字节的十六进制
    - integer  → 十进制文本
    - float    → %.17g（可往返）
    - boolean  → true / false
    - datetime → YYYY-MM-DDTHH:MM:SS.nnnnnnnnn±oooo（本地日期/时间用零填充占位）
"""
import datetime as dt
import tomllib
from pathlib import Path

DOCUMENTS = [
    "\n".join([
        'title = "TOML Example"',
        'enabled = true',
        'count = 42',
        'big = 9_223_372_036_854_775_807',
        'ratio = 3.5',
        'neg_ratio = -1.25e-3',
        'hex_value = 0xDEADBEEF',
        'oct_value = 0o755',
        'bin_value = 0b1010',
        'negative = -17',
        'plus = +99',
        'inf_value = inf',
        'nan_value = -nan',
        'escaped = "line1\\nline2\\t\\"quoted\\" \\\\ back"',
        'unicode_escape = "\\u4e2d\\u6587 \\U0001F600"',
        "literal = 'C:\\Users\\null'",
        'multi_basic = """',
        'first',
        'second"""',
        "multi_literal = '''",
        "raw\\nnot-an-escape'''",
        'date_value = 1979-05-27',
        'time_value = 07:32:00.123456',
        'local_dt = 1979-05-27T07:32:00',
        'offset_dt = 1979-05-27T07:32:00Z',
        'offset_dt2 = 1979-05-27T00:32:00-07:00',
        '',
        '[database]',
        'server = "192.168.1.1"',
        'ports = [8001, 8001, 8002]',
        'connection_max = 5000',
        'enabled = true',
        'mixed = [1, "two", 3.0, [4, 5], { six = 6 }]',
        '',
        '[database.settings]',
        'timeout = 1.5',
        'retries = 3',
    ]),
    "\n".join([
        '[[products]]',
        'name = "Hammer"',
        'sku = 738594937',
        '',
        '[[products]]',
        'name = "Nail"',
        'sku = 284758393',
        'colors = ["gray"]',
        '',
        '[[products]]',
        'name = "Third"',
    ]),
    "\n".join([
        'point = { x = 1, y = 2 }',
        'nested = { a = { b = 3 }, c = [1, 2] }',
        'physical.color = "orange"',
        'physical.shape = "round"',
        '',
        '[servers.alpha]',
        'ip = "10.0.0.1"',
        'role = "frontend"',
        '',
        '[servers.beta]',
        'ip = "10.0.0.2"',
        'role = "backend"',
    ]),
    "\n".join([
        'empty = ""',
        'one_char = "a"',
        'quote_inside = "he said \\"hi\\""',
        'backslash = "back\\\\slash"',
        'tab_only = "\\t"',
        'multiline_leading_newline = """',
        'hello"""',
        'multiline_trailing = """hello',
        '"""',
        'multiline_quotes = """a""b"""',
        "literal_hash = '# not a comment'",
    ]),
    "\n".join([
        'zero = 0',
        'plus_zero = +0',
        'minus_zero = -0',
        'max_i64 = 9223372036854775807',
        'min_i64 = -9223372036854775808',
        'float_one = 1.0',
        'float_exp = 5e+22',
        'float_exp_neg = 1e-6',
        'float_frac = 0.000001',
        # 这类字面量曾在"第 5 个字节是 '-'"时被误判成日期
        'tight_exp = 1.5e-3',
        'tight_exp_upper = 2.25E-10',
    ]),
]


def canonical_datetime(value):
    if isinstance(value, dt.datetime):
        offset = 0
        if value.tzinfo is not None:
            offset = int(value.utcoffset().total_seconds() // 60)
        return ("%04d-%02d-%02dT%02d:%02d:%02d.%09d%+06d" % (
            value.year, value.month, value.day, value.hour, value.minute,
            value.second, value.microsecond * 1000, offset))
    if isinstance(value, dt.date):
        return "%04d-%02d-%02dT00:00:00.000000000+00000" % (
            value.year, value.month, value.day)
    if isinstance(value, dt.time):
        return "0000-00-00T%02d:%02d:%02d.%09d+00000" % (
            value.hour, value.minute, value.second, value.microsecond * 1000)
    raise TypeError(type(value))


def flatten(value, path, out):
    if isinstance(value, dict):
        for key, child in value.items():
            flatten(child, path + [key], out)
        return
    if isinstance(value, list):
        for index, child in enumerate(value):
            flatten(child, path + ["[%d]" % index], out)
        return
    out.append((path, value))


def encode(value):
    if isinstance(value, bool):
        return "boolean", "true" if value else "false"
    if isinstance(value, int):
        return "integer", str(value)
    if isinstance(value, float):
        return "float", "%.17g" % value
    if isinstance(value, str):
        return "string", value.encode("utf-8").hex()
    if isinstance(value, (dt.datetime, dt.date, dt.time)):
        return "datetime", canonical_datetime(value)
    raise TypeError(type(value))


def c_literal(text):
    parts = []
    for byte in text.encode("utf-8"):
        parts.append('"\\x%02x"' % byte)
    return " ".join(parts) if parts else '""'


def readable_literal(text):
    """把文档渲染成可读的 C++ 字面量（文档只含 ASCII）。"""
    out = ['"']
    for ch in text:
        if ch == '"':
            out.append('\\"')
        elif ch == '\\':
            out.append('\\\\')
        elif ch == '\n':
            out.append('\\n')
        elif ch == '\t':
            out.append('\\t')
        elif ch == '\r':
            out.append('\\r')
        elif ' ' <= ch <= '~':
            out.append(ch)
        else:
            out.append('\\x%02x' % ord(ch))
    out.append('"')
    return "".join(out)


def main():
    lines = []
    lines.append("// 由 tests/TomlOracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 3.13 标准库 tomllib（TOML 1.0）。")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    inline constexpr const char* TomlDocuments[] = {")
    for document in DOCUMENTS:
        lines.append("        %s," % readable_literal(document))
    lines.append("    };")
    lines.append("")
    lines.append("    struct TomlCase")
    lines.append("    {")
    lines.append("        int document;")
    lines.append("        const char* path;")
    lines.append("        const char* type;")
    lines.append("        const char* value;")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr TomlCase TomlCases[] = {")
    total = 0
    for index, document in enumerate(DOCUMENTS):
        parsed = tomllib.loads(document)
        flattened = []
        flatten(parsed, [], flattened)
        for path, value in flattened:
            kind, text = encode(value)
            path_text = ".".join(path)
            lines.append("    { %d, %s, %s, %s }," % (
                index, c_literal(path_text), c_literal(kind), c_literal(text)))
            total += 1
    lines.append("    };")
    lines.append("")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    output = Path(__file__).with_name("TomlVectors.h")
    output.write_text("\n".join(lines), encoding="utf-8")
    print("toml vectors: %d cases, %d documents -> %s" % (total, len(DOCUMENTS), output.name))


if __name__ == "__main__":
    main()
