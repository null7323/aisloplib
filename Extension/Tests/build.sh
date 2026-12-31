#!/usr/bin/env bash
# ============================================================================
#  Extension 独立测试构建脚本（不触碰主库 tests/ASL_Tests.cpp 与根 build.sh）
#  用法：cd Extension/Tests && ./build.sh [debug|release]
# ============================================================================
set -euo pipefail

MODE="${1:-release}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../.." && pwd)"

find_clang() {
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/Llvm/x64/bin/clang.exe 2>/dev/null | head -n 1)"
        if [ -n "${candidate}" ]; then echo "${candidate}"; return 0; fi
    done
    command -v clang 2>/dev/null || true
}
find_msvc_include() {
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/MSVC/*/include 2>/dev/null | sort -r | head -n 1)"
        if [ -n "${candidate}" ]; then echo "${candidate}"; return 0; fi
    done
    echo ""
}

CLANG="$(find_clang)"
MSVC_INCLUDE="$(find_msvc_include)"
[ -n "${CLANG}" ] || { echo "clang not found" >&2; exit 1; }

OPT="-O2"
[ "${MODE}" = "debug" ] && OPT="-O0 -g"

INC=(-I"${ROOT}")
[ -n "${MSVC_INCLUDE}" ] && INC+=("-I${MSVC_INCLUDE}")

mkdir -p "${ROOT}/build"
OUT="${ROOT}/build/ExtensionTests.exe"

BATCH_SOURCES=()
while IFS= read -r -d '' src; do
    BATCH_SOURCES+=("${src}")
done < <(find "${HERE}/Batches" -name '*.cpp' -print0 2>/dev/null | sort -z)

echo "[Extension/Tests] compiling ${OUT} (${#BATCH_SOURCES[@]} batch files)"
"${CLANG}" -std=c++20 ${OPT} -Wno-character-conversion "${INC[@]}" \
    --rtlib=compiler-rt -o "${OUT}" "${HERE}/ExtensionTests.cpp" \
    "${BATCH_SOURCES[@]}" \
    -Wl,/STACK:16777216 -lws2_32 -lpsapi -liphlpapi -lwinmm -ladvapi32 \
    -luser32 -lshell32 -lole32 -luuid -luserenv -lversion -lcrypt32

echo "[Extension/Tests] running"
"${OUT}"
