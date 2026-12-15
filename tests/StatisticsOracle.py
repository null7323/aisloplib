#!/usr/bin/env python3
"""用 Python 标准库生成统计与分布的真值表（tests/StatisticsVectors.h）。

* 均值 / 方差 / 标准差 / 中位数 直接用 statistics 模块（内部是精确有理数运算）；
* 分位数按 R type 7（(n−1)·q 线性插值）计算，与 numpy 默认口径一致；
* 偏度 / 峰度用调整（无偏）公式，与 Excel SKEW / KURT 一致；
* 分布的 pdf/cdf/分位数：正态用 statistics.NormalDist，指数/均匀按闭式直接算。
"""
import math
import statistics
from pathlib import Path

DATASETS = [
    [1.0, 2.0, 3.0, 4.0, 5.0],
    [2.5, 3.5, 3.5, 4.5, 5.0, 6.5, 7.5],
    [10.0, 12.0, 23.0, 23.0, 16.0, 23.0, 21.0, 16.0],
    [-3.2, 0.0, 0.5, 1.25, 9.5, 9.5, 12.75],
    [1e6, 1e6 + 1.0, 1e6 + 2.0, 1e6 + 3.0],
]

QUANTILES = [0.0, 0.1, 0.25, 0.5, 0.75, 0.9, 1.0]


def type7(values, q):
    ordered = sorted(values)
    position = (len(ordered) - 1) * q
    lower = int(math.floor(position))
    upper = int(math.ceil(position))
    if lower == upper:
        return ordered[lower]
    fraction = position - lower
    return ordered[lower] + (ordered[upper] - ordered[lower]) * fraction


def skewness(values):
    n = len(values)
    mean = statistics.fmean(values)
    m2 = sum((v - mean) ** 2 for v in values) / n
    m3 = sum((v - mean) ** 3 for v in values) / n
    g1 = m3 / (m2 ** 1.5)
    return g1 * math.sqrt(n * (n - 1.0)) / (n - 2.0)


def kurtosis(values):
    n = len(values)
    mean = statistics.fmean(values)
    m2 = sum((v - mean) ** 2 for v in values) / n
    m4 = sum((v - mean) ** 4 for v in values) / n
    g2 = m4 / (m2 * m2) - 3.0
    return ((n + 1.0) * g2 + 6.0) * (n - 1.0) / ((n - 2.0) * (n - 3.0))


def c_literal(text):
    parts = ['"\\x%02x"' % b for b in text.encode("utf-8")]
    return " ".join(parts) if parts else '""'


def main():
    lines = []
    lines.append("// 由 tests/StatisticsOracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 3.13 标准库 statistics（精确有理数）+ 闭式公式。")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")

    # 数据集
    lines.append("    inline constexpr double StatisticsDatasets[][8] = {")
    for values in DATASETS:
        padded = list(values) + [0.0] * (8 - len(values))
        lines.append("        { %s }," % ", ".join("%.17g" % v for v in padded))
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr int StatisticsDatasetSizes[] = { %s };"
                 % ", ".join(str(len(v)) for v in DATASETS))
    lines.append("")
    lines.append("    struct StatisticsCase")
    lines.append("    {")
    lines.append("        int dataset;")
    lines.append("        const char* op;")
    lines.append("        double argument;")
    lines.append("        double expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr StatisticsCase StatisticsCases[] = {")

    count = 0
    for index, values in enumerate(DATASETS):
        rows = [
            ("mean", 0.0, statistics.fmean(values)),
            ("variance.sample", 0.0, statistics.variance(values)),
            ("variance.population", 0.0, statistics.pvariance(values)),
            ("stdev.sample", 0.0, statistics.stdev(values)),
            ("stdev.population", 0.0, statistics.pstdev(values)),
            ("median", 0.0, statistics.median(values)),
            ("skewness", 0.0, skewness(values)),
            ("kurtosis", 0.0, kurtosis(values)),
        ]
        for q in QUANTILES:
            rows.append(("quantile", q, type7(values, q)))
        for op, argument, expected in rows:
            lines.append("    { %d, %s, %.17g, %.17g }," % (index, c_literal(op), argument, expected))
            count += 1
    lines.append("    };")
    lines.append("")

    # 分布
    normal = statistics.NormalDist(2.0, 3.0)
    distribution_rows = []

    for x in (-4.0, 0.0, 2.0, 5.0, 11.0):
        distribution_rows.append(("normal", "pdf", x, math.exp(-((x - 2.0) ** 2) / (2 * 9.0)) / (3.0 * math.sqrt(2 * math.pi))))
        distribution_rows.append(("normal", "cdf", x, normal.cdf(x)))
        distribution_rows.append(("normal", "survival", x, 1.0 - normal.cdf(x)))
    for p in (0.001, 0.025, 0.5, 0.975, 0.999):
        distribution_rows.append(("normal", "quantile", p, normal.inv_cdf(p)))

    rate = 1.5
    for x in (0.0, 0.5, 1.0, 2.5):
        distribution_rows.append(("exponential", "pdf", x, rate * math.exp(-rate * x)))
        distribution_rows.append(("exponential", "cdf", x, 1.0 - math.exp(-rate * x)))
        distribution_rows.append(("exponential", "survival", x, math.exp(-rate * x)))
    for p in (0.0, 0.25, 0.5, 0.9):
        distribution_rows.append(("exponential", "quantile", p, -math.log(1.0 - p) / rate))

    lower, upper = -1.0, 4.0
    for x in (-2.0, -1.0, 0.0, 1.5, 4.0, 5.0):
        inside = 1.0 if lower <= x <= upper else 0.0
        distribution_rows.append(("uniform", "pdf", x, inside / (upper - lower)))
        distribution_rows.append(("uniform", "cdf", x, min(1.0, max(0.0, (x - lower) / (upper - lower)))))
    for p in (0.0, 0.25, 0.5, 1.0):
        distribution_rows.append(("uniform", "quantile", p, lower + p * (upper - lower)))

    lines.append("    struct DistributionCase")
    lines.append("    {")
    lines.append("        const char* distribution;")
    lines.append("        const char* op;")
    lines.append("        double argument;")
    lines.append("        double expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr DistributionCase DistributionCases[] = {")
    for distribution, op, argument, expected in distribution_rows:
        lines.append("    { %s, %s, %.17g, %.17g }," % (
            c_literal(distribution), c_literal(op), argument, expected))
    lines.append("    };")
    lines.append("")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    output = Path(__file__).with_name("StatisticsVectors.h")
    output.write_text("\n".join(lines), encoding="utf-8")
    print("statistics vectors: %d dataset cases, %d distribution cases -> %s"
          % (count, len(distribution_rows), output.name))


if __name__ == "__main__":
    main()
