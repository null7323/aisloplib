#!/usr/bin/env bash
# 跨语言对照基准：ASL (C++20) / C# (.NET 11) / CPython 3.13
# 结果写入 bench/lang/results/*_result.txt，汇总表见 Docs/Benchmarks/LANGUAGES.md
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."

./build.sh langbench > bench/lang/results/asl_result.txt 2>&1
python bench/lang/python/lang_bench.py > bench/lang/results/python_result.txt
( cd bench/lang/csharp && dotnet run -c Release ) > bench/lang/results/csharp_result.txt 2>&1
for f in asl_result.txt csharp_result.txt; do
    grep -E 'ns/op|^sink=' "bench/lang/results/$f" > "bench/lang/results/$f.tmp" && mv "bench/lang/results/$f.tmp" "bench/lang/results/$f"
done
echo "== ASL =="; cat bench/lang/results/asl_result.txt
echo "== C# =="; cat bench/lang/results/csharp_result.txt
echo "== Python =="; cat bench/lang/results/python_result.txt
