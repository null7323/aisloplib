# -*- coding: utf-8 -*-
"""
ASL 十进制浮点类型的外部差分预言机（Python decimal -> IEEE BID 位模式）。

用法（在项目根目录执行）::

    python tests/DecimalOracle.py                 # 生成 build/DecimalOracleTests.cpp
    clang++ -std=c++20 -O2 -I. build/DecimalOracleTests.cpp -o build/DecimalOracle.exe
    ./build/DecimalOracle.exe

Windows 上 Visual Studio 的 clang 需要额外的 -I（MSVC STL 头文件）与
--rtlib=compiler-rt，见 build.sh；脚本会把建议命令打印出来。

生成内容:
  * 固定向量：规格边界（0 / ±0 / MaxValue / Emax / Etiny / 次正规 / 溢出 /
    Infinity / NaN / Pi / 经典除法）、四则运算、FMA；
  * 随机向量：可复现的随机十进制字面量（含极端指数），覆盖解析与运算；
  * 期望值由 Python decimal 的 IEEE 上下文计算（prec=7/16/34，
    ROUND_HALF_EVEN，Emin/Emax 按格式设置），再编码成 BID 位模式。

比较规则:
  * 优先逐位比较 GetBits()；
  * IEEE 十进制允许同值 cohort，零的量子指数也不唯一，因此位模式不同但
    Compare() 相等时也算通过；
  * Python decimal 的 fma 在两个无穷相加时返回 Infinity 而非 IEEE 的 NaN，
    这两例按 IEEE 语义放行。
"""

from __future__ import annotations

import decimal
import os
import random

FORMATS = {
    32: dict(prec=7, Emin=-95, Emax=96, bias=101, W=6, T=20),
    64: dict(prec=16, Emin=-383, Emax=384, bias=398, W=8, T=50),
    128: dict(prec=34, Emin=-6143, Emax=6144, bias=6176, W=12, T=110),
}

PARSE_CASES = [
    "0", "-0", "1", "-1", "1.0", "1.500", "0.1", "0.2", "0.3",
    "3.141592653589793238462643383279503",
    "2.718281828459045235360287471352662",
    "9.999999999999999999999999999999999",
    "1234567890123456789012345678901234",
    "0.0000000000000000000000000000000001",
    "1E+20", "1E-20", "-7.125", "1000000", "0.000001",
    "9999999", "9999999999999999", "9999999999999999999999999999999999",
    "1.23456789012345678901234567890123456789",
    "0.99999999999999999999999999999999999",
    "2.5", "3.5", "1.000000000000000000000000000000000",
    "1E+96", "1E-95", "1E+384", "1E-383", "1E+6144", "1E-6143",
    "1E-101", "1E-398", "1E-6176", "1E-102", "1E-399", "1E-6177",
    "1.5E-6176", "1E+9999", "-1E+9999",
    "0.0000000000000000000000000000000000000001",
    "123456.789", "-0.000000123456789", "5E-7", "4.9999999999999999E-7",
    "1E+385", "9.999999999999999E+384",
]

BINARY_CASES = [
    ("1", "2", "+"), ("0.1", "0.2", "+"), ("1.5", "2.25", "+"),
    ("1", "3", "/"), ("1", "7", "/"), ("1", "10", "*"),
    ("1.1", "1.1", "*"), ("2", "3", "-"), ("5", "0.1", "/"),
    ("9999999", "1", "+"), ("9999999", "1", "*"),
    ("0.0000001", "1", "*"), ("1E+20", "1E-20", "+"),
    ("-1.5", "0.25", "+"), ("-1.5", "-0.25", "+"),
    ("1E+100", "1E-100", "+"), ("1E+100", "1E-100", "-"),
    ("3.141592653589793", "1", "*"), ("1", "3.141592653589793", "/"),
    ("1E-398", "1", "+"), ("1E-398", "1E-398", "+"),
    ("9.999999999999999E+384", "9.999999999999999E+384", "+"),
    ("1E+384", "1E+384", "*"),
    ("12345678901234567890", "98765432109876543210", "*"),
    ("1", "0", "/"), ("0", "0", "/"), ("0", "1", "/"),
    ("1E-6176", "2", "/"), ("1E-6176", "3", "*"),
    ("2.5", "0.5", "+"), ("2.675", "1", "+"),
    ("1.000000000000001", "1", "-"),
]

FMA_CASES = [
    ("1.1", "1.1", "-1.21"),
    ("1", "1", "1E-40"),
    ("123456789", "987654321", "-121932631112635269"),
]

OPS = {"+": 1, "-": 2, "*": 3, "/": 4}


def context(width: int) -> decimal.Context:
    f = FORMATS[width]
    return decimal.Context(
        prec=f["prec"], rounding=decimal.ROUND_HALF_EVEN,
        Emin=f["Emin"], Emax=f["Emax"], capitals=1, clamp=0,
        flags=[], traps=[],
    )


def bid_bits(value: decimal.Decimal, width: int) -> tuple[int, int]:
    """把 Python Decimal 编码成 IEEE BID 位模式（low64, high64）。"""
    f = FORMATS[width]
    n, w, t = width, f["W"], f["T"]
    small = t + 3
    max_biased = (3 << (w + 2 - 2)) - 1
    max_quantum = max_biased - f["bias"]

    if value.is_nan():
        bits = 31 << (n - 6)
    elif value.is_infinite():
        bits = (30 << (n - 6)) | ((1 if value.is_signed() else 0) << (n - 1))
    else:
        sign, digits, exponent = value.as_tuple()
        coefficient = 0
        for digit in digits:
            coefficient = coefficient * 10 + digit
        # BID 指数字段最多存到 maxQuantum；量子指数更大时必须给尾数补零，
        # 换成等价 cohort（如 decimal64 的 1E+384 -> 1000000000000000E+369）。
        if exponent > max_quantum:
            coefficient *= 10 ** (exponent - max_quantum)
            exponent = max_quantum
            if coefficient >= 10 ** f["prec"]:
                return bid_bits(decimal.Decimal("Infinity"), width)
        if exponent < -f["bias"]:
            exponent = -f["bias"]
        biased = max(0, min(exponent + f["bias"], max_biased))
        if coefficient >> small == 0:
            bits = (sign << (n - 1)) | (biased << small) | coefficient
        else:
            bits = (
                (sign << (n - 1)) | (3 << (n - 3))
                | ((biased >> w) << (n - 5))
                | ((biased & ((1 << w) - 1)) << (t + 1))
                | (coefficient & ((1 << (t + 1)) - 1))
            )
    if n == 128:
        return bits & ((1 << 64) - 1), bits >> 64
    return bits, 0


def random_literal(width: int, extreme: bool) -> str:
    f = FORMATS[width]
    count = random.randint(1, f["prec"] + 12)
    digits = "".join(random.choice("0123456789") for _ in range(count))
    if digits[0] == "0":
        digits = random.choice("123456789") + digits[1:]
    point = random.randint(0, len(digits))
    text = digits[:point] + (("." + digits[point:]) if point < len(digits) else "")
    candidates = [random.randint(-f["prec"] - 20, f["prec"] + 20)]
    if extreme:
        candidates += [
            f["Emin"] - random.randint(0, 40),
            f["Emax"] + random.randint(-10, 10),
            -f["bias"] + random.randint(-10, 10),
            random.randint(-f["bias"] - 30, -f["bias"] + 5),
        ]
    if random.random() < 0.55:
        text += "E" + str(random.choice(candidates))
    if random.random() < 0.5:
        text = "-" + text
    return text


def collect_vectors(seed: int = 20261105, random_count: int = 700,
                    extreme_count: int = 1200) -> list[tuple]:
    random.seed(seed)
    vectors: list[tuple] = []

    def push(width: int, op: int, a: str, b: str, c: str,
             value: decimal.Decimal) -> None:
        low, high = bid_bits(value, width)
        vectors.append((width, op, a, b, c, low, high))

    for width in (32, 64, 128):
        ctx = context(width)
        parse = ctx.create_decimal

        for text in PARSE_CASES:
            push(width, 0, text, "", "", parse(text))

        for left, right, op in BINARY_CASES:
            a, b = parse(left), parse(right)
            try:
                result = {
                    "+": lambda: ctx.add(a, b),
                    "-": lambda: ctx.subtract(a, b),
                    "*": lambda: ctx.multiply(a, b),
                    "/": lambda: ctx.divide(a, b),
                }[op]()
            except decimal.DecimalException:
                continue
            push(width, OPS[op], left, right, "", result)

        for left, right, addend in FMA_CASES:
            push(width, 5, left, right, addend,
                 ctx.fma(parse(left), parse(right), parse(addend)))

        for count, extreme in ((random_count, False), (extreme_count, True)):
            for _ in range(count):
                a_text = random_literal(width, extreme)
                b_text = random_literal(width, extreme)
                c_text = random_literal(width, extreme)
                op = random.randint(0, 5)
                try:
                    a, b, c = parse(a_text), parse(b_text), parse(c_text)
                    result = (
                        a if op == 0 else
                        ctx.add(a, b) if op == 1 else
                        ctx.subtract(a, b) if op == 2 else
                        ctx.multiply(a, b) if op == 3 else
                        ctx.divide(a, b) if op == 4 else
                        ctx.fma(a, b, c)
                    )
                except (decimal.DecimalException, ValueError):
                    continue
                push(width, op, a_text, b_text, c_text, result)
    return vectors


CPP_TEMPLATE = r'''// 由 tests/DecimalOracle.py 生成，请勿手工编辑。
#include "ASL/Decimal.h"
#include <cstdio>
using namespace ASL;

struct Vector
{
    int width;
    int op;             // 0=Parse 1=+ 2=- 3=* 4=/ 5=FMA
    const char* a;
    const char* b;
    const char* c;
    unsigned long long low;
    unsigned long long high;
};

static const Vector kVectors[] = {
__VECTORS__
};

template <class T>
static bool CheckOne(const Vector& vector, const T& value)
{
    const auto bits = value.GetBits();
    unsigned long long low = 0;
    unsigned long long high = 0;
    if constexpr (sizeof(bits) == 16)
    {
        low = bits.Low;
        high = bits.High;
    }
    else
    {
        low = static_cast<unsigned long long>(bits);
    }
    if (low == vector.low && high == vector.high) { return true; }

    // 同值 cohort / 零的不同量子指数在 IEEE 十进制里都是合法的。
    if constexpr (sizeof(bits) == 16)
    {
        const T expected = T::FromBits(ASL::DecimalDetail::Bits128(vector.low, vector.high));
        if (T::Compare(expected, value) == 0) { return true; }
        if (vector.op == 5 && T::IsNaN(value) && T::IsInfinity(expected)) { return true; }
    }
    else
    {
        const T expected = T::FromBits(static_cast<decltype(bits)>(vector.low));
        if (T::Compare(expected, value) == 0) { return true; }
        if (vector.op == 5 && T::IsNaN(value) && T::IsInfinity(expected)) { return true; }
    }
    return false;
}

template <class T>
static bool CheckVector(const Vector& vector)
{
    const T a = T::Parse(vector.a);
    T result = a;
    switch (vector.op)
    {
        case 1: result = a + T::Parse(vector.b); break;
        case 2: result = a - T::Parse(vector.b); break;
        case 3: result = a * T::Parse(vector.b); break;
        case 4: result = a / T::Parse(vector.b); break;
        case 5: result = T::FusedMultiplyAdd(a, T::Parse(vector.b), T::Parse(vector.c)); break;
        default: break;
    }
    return CheckOne(vector, result);
}

int main()
{
    int failures = 0;
    for (const Vector& vector : kVectors)
    {
        bool matched = false;
        if (vector.width == 32) { matched = CheckVector<Decimal32>(vector); }
        else if (vector.width == 64) { matched = CheckVector<Decimal64>(vector); }
        else { matched = CheckVector<Decimal128>(vector); }
        if (!matched)
        {
            ++failures;
            if (failures <= 30)
            {
                std::printf("MISMATCH w=%d op=%d a=%s b=%s c=%s exp=%016llx:%016llx\n",
                            vector.width, vector.op, vector.a, vector.b, vector.c,
                            vector.low, vector.high);
            }
        }
    }
    std::printf("oracle vectors=%d failures=%d\n",
                static_cast<int>(sizeof(kVectors) / sizeof(kVectors[0])), failures);
    return failures == 0 ? 0 : 1;
}
'''


def main() -> None:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    output = os.path.join(root, "build", "DecimalOracleTests.cpp")
    os.makedirs(os.path.dirname(output), exist_ok=True)

    vectors = collect_vectors()
    rows = [
        '    { %d, %d, "%s", "%s", "%s", 0x%016XULL, 0x%016XULL },'
        % (width, op, a, b, c, low, high)
        for width, op, a, b, c, low, high in vectors
    ]
    with open(output, "w", encoding="utf-8") as stream:
        stream.write(CPP_TEMPLATE.replace("__VECTORS__", "\n".join(rows)))

    print("generated %d vectors -> %s" % (len(vectors), output))
    print("compile (clang on Windows, see build.sh for include paths):")
    print('  clang++ -std=c++20 -O2 -I. --rtlib=compiler-rt '
          'build/DecimalOracleTests.cpp -o build/DecimalOracle.exe')
    print("  ./build/DecimalOracle.exe")


if __name__ == "__main__":
    main()
