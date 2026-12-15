#!/usr/bin/env bash
# ============================================================================
#  Examples/build.sh —— 编译并运行 ASL GUI 示例
#
#  用法（项目根目录或任意目录）：
#      ./Examples/build.sh
#
#  产物：
#      Examples/build/GuiShowcase.exe / GuiWidgets.exe / GuiAdvanced.exe /
#      GuiMetrics.exe / GuiAnalytics.exe / GuiTypography.exe /
#      GuiInteractive.exe
#      Examples/output/gui_dark.png / gui_hover.png / gui_focus.png /
#      gui_light.png / gui_widgets.png / gui_motion_0..2.png /
#      gui_advanced.png / gui_story_0..2.png / gui_metrics.png /
#      gui_analytics.png / gui_typography.png / gui_marquee.png /
#      index.html / widgets.html / advanced.html / metrics.html /
#      analytics.html / typography.html
#      gui_modern.png / modern.html（Opacity/关键帧/视觉状态/富文本链接/新图表）
#
#  High DPI：所有表面按 2x 物理像素出图（逻辑尺寸不变），默认界面字体
#  另按 192 DPI 栅格化，因此 PNG 尺寸是示例窗口的两倍、文本按设备分辨率抗锯齿。
# ============================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

find_clang()
{
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022" \
                "/c/Program Files (x86)/Microsoft Visual Studio/2019"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/Llvm/x64/bin/clang.exe 2>/dev/null | head -n 1)"
        if [ -n "${candidate}" ]; then
            echo "${candidate}"
            return 0
        fi
    done
    command -v clang 2>/dev/null || true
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

CLANG="$(find_clang)"
if [ -z "${CLANG}" ]; then
    echo "[examples] 未找到 clang，请安装 Visual Studio 的 C++ Clang 工具集" >&2
    exit 1
fi
MSVC_INCLUDE="$(find_msvc_include)"

FLAGS=(-std=c++20 -Wno-character-conversion -I"${ROOT}")
if [ -n "${MSVC_INCLUDE}" ]; then
    FLAGS+=(-I"${MSVC_INCLUDE}")
fi

OUTPUT_DIR="${ROOT}/Examples/build"
mkdir -p "${OUTPUT_DIR}"

echo "[examples] clang : ${CLANG}"
echo "[examples] 编译 GuiShowcase.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiShowcase.cpp" \
    -o "${OUTPUT_DIR}/GuiShowcase.exe"

echo "[examples] 编译 GuiWidgets.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiWidgets.cpp" \
    -o "${OUTPUT_DIR}/GuiWidgets.exe"

echo "[examples] 编译 GuiAdvanced.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiAdvanced.cpp" \
    -o "${OUTPUT_DIR}/GuiAdvanced.exe"

echo "[examples] 编译 GuiMetrics.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiMetrics.cpp" \
    -o "${OUTPUT_DIR}/GuiMetrics.exe"

echo "[examples] 编译 GuiAnalytics.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiAnalytics.cpp" \
    -o "${OUTPUT_DIR}/GuiAnalytics.exe"

echo "[examples] 编译 GuiTypography.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiTypography.cpp" \
    -o "${OUTPUT_DIR}/GuiTypography.exe"

echo "[examples] 编译 GuiInteractive.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiInteractive.cpp" \
    -o "${OUTPUT_DIR}/GuiInteractive.exe"

echo "[examples] 编译 GuiThemeMotion.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiThemeMotion.cpp" \
    -o "${OUTPUT_DIR}/GuiThemeMotion.exe"

echo "[examples] 编译 GuiShell.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiShell.cpp" \
    -o "${OUTPUT_DIR}/GuiShell.exe"

echo "[examples] 编译 GuiLoading.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiLoading.cpp" \
    -o "${OUTPUT_DIR}/GuiLoading.exe"

echo "[examples] 编译 GuiTable.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiTable.cpp" \
    -o "${OUTPUT_DIR}/GuiTable.exe"

echo "[examples] 编译 GuiChartsExtra.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiChartsExtra.cpp" \
    -o "${OUTPUT_DIR}/GuiChartsExtra.exe"

echo "[examples] 编译 GuiOverlays.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiOverlays.cpp" \
    -o "${OUTPUT_DIR}/GuiOverlays.exe"

echo "[examples] 编译 GuiSystemFontHardware.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiSystemFontHardware.cpp" \
    -o "${OUTPUT_DIR}/GuiSystemFontHardware.exe" -l d3d11 -l dxgi -l d3dcompiler

echo "[examples] 编译 GuiShapes.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiShapes.cpp" \
    -o "${OUTPUT_DIR}/GuiShapes.exe"

echo "[examples] 编译 GuiModern.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiModern.cpp" \
    -o "${OUTPUT_DIR}/GuiModern.exe"

echo "[examples] 编译 GuiXamlDemo.cpp"
"${CLANG}" "${FLAGS[@]}" -O2 -DNDEBUG \
    "${ROOT}/Examples/GuiXamlDemo.cpp" \
    -o "${OUTPUT_DIR}/GuiXamlDemo.exe"

echo "[examples] 运行"
cd "${ROOT}"
"${OUTPUT_DIR}/GuiShowcase.exe"
"${OUTPUT_DIR}/GuiWidgets.exe"
"${OUTPUT_DIR}/GuiAdvanced.exe"
"${OUTPUT_DIR}/GuiMetrics.exe"
"${OUTPUT_DIR}/GuiAnalytics.exe"
"${OUTPUT_DIR}/GuiTypography.exe"
"${OUTPUT_DIR}/GuiInteractive.exe"
"${OUTPUT_DIR}/GuiThemeMotion.exe"
"${OUTPUT_DIR}/GuiShell.exe"
"${OUTPUT_DIR}/GuiLoading.exe"
"${OUTPUT_DIR}/GuiTable.exe"
"${OUTPUT_DIR}/GuiChartsExtra.exe"
"${OUTPUT_DIR}/GuiOverlays.exe"
"${OUTPUT_DIR}/GuiSystemFontHardware.exe"
"${OUTPUT_DIR}/GuiShapes.exe"
"${OUTPUT_DIR}/GuiModern.exe"
echo "[examples] 完成：Examples/output/*.png 与各示例 HTML 画廊"
