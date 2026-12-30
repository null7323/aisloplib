#!/usr/bin/env bash
# ASL Scripting 跨语言同写法基准：ASL、JavaScript (Node)、Python、Lua、C#
# 结果写入 bench/lang/script/results/*.tsv 与 summary.md
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../../.."
mkdir -p bench/lang/script/results

./build.sh scriptlangbench 2>&1 | grep -E '^(RESULT|ERROR)' > bench/lang/script/results/asl.tsv || true
node bench/lang/script/javascript/run.js | grep -E '^(RESULT|ERROR)' > bench/lang/script/results/javascript.tsv
python bench/lang/script/python/run.py | grep -E '^(RESULT|ERROR)' > bench/lang/script/results/python.tsv
lua bench/lang/script/lua/run.lua | grep -E '^(RESULT|ERROR)' > bench/lang/script/results/lua.tsv
CSHARP_DIR="bench/lang/script/csharp"
CSHARP_DLL="${CSHARP_DIR}/bin/Release/net11.0/ScriptLangBench.dll"
if [ ! -f "${CSHARP_DLL}" ]; then
    ( cd "${CSHARP_DIR}" && DOTNET_CLI_TELEMETRY_OPTOUT=1 dotnet build -c Release -v q --nologo >/dev/null )
fi
DOTNET_CLI_TELEMETRY_OPTOUT=1 dotnet "${CSHARP_DLL}" | grep -E '^(RESULT|ERROR)' > bench/lang/script/results/csharp.tsv

python bench/lang/script/summarize.py
