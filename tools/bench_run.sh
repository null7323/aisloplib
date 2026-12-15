#!/usr/bin/env bash
# 编译并运行单个基准文件（不修改 build.sh 的模式表）
#   ./tools/bench_run.sh bench/ASL_HotSweepBenchmark.cpp [额外参数]
set -euo pipefail

find_clang()
{
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022" \
                "/c/Program Files (x86)/Microsoft Visual Studio/2019"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/Llvm/x64/bin/clang.exe 2>/dev/null | sort -r | head -n 1)"
        if [ -n "${candidate}" ]; then
            echo "${candidate}"
            return 0
        fi
    done
    echo ""
}

find_msvc_include()
{
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022" \
                "/c/Program Files (x86)/Microsoft Visual Studio/2019"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/MSVC/*/include 2>/dev/null | sort -r | head -n 1)"
        if [ -n "${candidate}" ]; then
            echo "${candidate}"
            return 0
        fi
    done
    echo ""
}

WORKDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CLANG="$(find_clang)"
[ -n "${CLANG}" ] || { echo "未找到 clang" >&2; exit 1; }
MSVC_INCLUDE="$(find_msvc_include)"

SOURCE="$1"
shift || true
NAME="$(basename "${SOURCE}" .cpp)"
OUTPUT="${WORKDIR}/build/${NAME}.exe"
mkdir -p "${WORKDIR}/build"

FLAGS=(-std=c++20 -O2 -DNDEBUG -Wno-character-conversion -I"${WORKDIR}")
[ -n "${MSVC_INCLUDE}" ] && FLAGS+=(-I"${MSVC_INCLUDE}")

# 判断依赖是否比产物新；clang 在 PCH 模式下可能只记裸文件名，
# 因此依次尝试工作区、tests、ASL 与 ASL/Gui。
dep_newer()
{
    local dep="$1" target="$2"
    local candidate
    for candidate in "$dep" "${WORKDIR}/$dep" "${WORKDIR}/tests/$dep" \
                     "${WORKDIR}/ASL/$dep" "${WORKDIR}/ASL/Gui/$dep"; do
        if [ -f "$candidate" ] && [ "$candidate" -nt "$target" ]; then
            return 0
        fi
    done
    return 1
}

DEP="${OUTPUT}.d"
STAMP="${OUTPUT}.stamp"
FLAGS_TEXT="${FLAGS[*]} $*"

# 增量：源码/头文件都没变且参数一致时跳过编译，直接把时间花在运行上。
# 用 clang 的 -MMD 依赖文件判断，不靠手写头文件清单。
needs_build=1
if [ -f "${OUTPUT}" ] && [ -f "${DEP}" ] && [ -f "${STAMP}" ] &&
   [ "$(cat "${STAMP}")" = "${FLAGS_TEXT}" ] && [ "${BENCH_FORCE:-0}" != "1" ]; then
    needs_build=0
    while IFS= read -r dep; do
        [ -z "${dep}" ] && continue
        case "${dep}" in *:) continue ;; esac
        if dep_newer "${dep}" "${OUTPUT}"; then needs_build=1; break; fi
    done < <(tr ' \\' '\n' < "${DEP}" | tr -d '\r')
fi

# 测试 TU 用预编译头：669 个头文件的解析结果只做一次，
# 之后改 .inl / 测试正文时编译从分钟级降到几十秒。
PCH="${WORKDIR}/build/ASL_Tests.pch"
PCH_HEADER="${WORKDIR}/tests/ASL_TestsPch.h"
PCH_DEP="${PCH}.d"
PCH_STAMP="${PCH}.stamp"
USE_PCH=0
if [ "${NAME}" = "ASL_Tests" ] && [ -f "${PCH_HEADER}" ]; then
    pch_fresh=1
    if [ ! -f "${PCH}" ] || [ ! -f "${PCH_DEP}" ] || [ ! -f "${PCH_STAMP}" ] ||
       [ "$(cat "${PCH_STAMP}")" != "${FLAGS_TEXT}" ]; then
        pch_fresh=0
    else
        while IFS= read -r dep; do
            [ -z "${dep}" ] && continue
            case "${dep}" in *:) continue ;; esac
            if dep_newer "${dep}" "${PCH}"; then pch_fresh=0; break; fi
        done < <(tr ' \\' '\n' < "${PCH_DEP}" | tr -d '\r')
    fi
    if [ "${pch_fresh}" = "0" ]; then
        echo "[bench_run] 构建预编译头（头文件有变化）"
        "${CLANG}" "${FLAGS[@]}" -x c++-header -MMD -MF "${PCH_DEP}" "${PCH_HEADER}" -o "${PCH}"
        printf '%s' "${FLAGS_TEXT}" > "${PCH_STAMP}"
    fi
    USE_PCH=1
    if [ "${pch_fresh}" = "0" ]; then needs_build=1; fi
fi

if [ "${needs_build}" = "1" ]; then
    echo "[bench_run] ${NAME}（编译）"
    PCH_FLAGS=()
    [ "${USE_PCH}" = "1" ] && PCH_FLAGS+=(-include-pch "${PCH}")
    EXTRA_ARGS=("$@")
    compile_once()
    {
        "${CLANG}" "${FLAGS[@]}" "${PCH_FLAGS[@]}" -MMD -MF "${DEP}" \
            "${EXTRA_ARGS[@]}" "${SOURCE}" -o "${OUTPUT}" -Wl,/STACK:16777216
    }
    # PCH 依赖可能漏掉间接头文件（例如新增模块头）；clang 会直接报 stale。
    # 命中该错误时重建一次 PCH 再重试，避免手动删缓存。
    if ! compile_once 2> "${OUTPUT}.err"; then
        if grep -q "precompiled header" "${OUTPUT}.err"; then
            echo "[bench_run] PCH 过期，重建后重试"
            rm -f "${PCH}" "${PCH_DEP}" "${PCH_STAMP}"
            "${CLANG}" "${FLAGS[@]}" -x c++-header -MMD -MF "${PCH_DEP}" \
                "${PCH_HEADER}" -o "${PCH}"
            printf '%s' "${FLAGS_TEXT}" > "${PCH_STAMP}"
            compile_once || { cat "${OUTPUT}.err" >&2; exit 1; }
        else
            cat "${OUTPUT}.err" >&2
            exit 1
        fi
    fi
    rm -f "${OUTPUT}.err"
    printf '%s' "${FLAGS_TEXT}" > "${STAMP}"
else
    echo "[bench_run] ${NAME}（未改动，跳过编译）"
fi
"${OUTPUT}"
